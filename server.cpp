// MiniKV over the network: many programs can use the same store at once.
// Needs Linux or Mac. On Windows, use WSL.
//
// One thread serves everybody. poll() sleeps until at least one client has sent
// something, then tells us which one, like a waiter watching many tables.
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "commands.h"
using namespace std;

const size_t MAX_BYTES = 64 * 1024;  // longest line, and most answers kept waiting

struct Client {
    int socket;
    string in;   // text received but not handled yet
    string out;  // answers not sent yet
};

volatile sig_atomic_t running = 1;
void stop(int) { running = 0; }

// With this, reading or writing never makes the whole server wait.
void makeNonBlocking(int socket) {
    fcntl(socket, F_SETFL, fcntl(socket, F_GETFL) | O_NONBLOCK);
}

bool shouldTryLater() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }

int openListener(const char* address, int port) {
    const int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) return -1;
    const int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);

    sockaddr_in where{};
    where.sin_family = AF_INET;
    where.sin_port = htons(static_cast<uint16_t>(port));
    if (inet_pton(AF_INET, address, &where.sin_addr) != 1 ||
        bind(listener, reinterpret_cast<sockaddr*>(&where), sizeof where) < 0 ||
        listen(listener, 128) < 0) {
        close(listener);
        return -1;
    }
    makeNonBlocking(listener);
    return listener;
}

// TCP is a stream of bytes, not of messages. One read can bring half a line or
// ten lines, so we collect the text and take out only the complete lines.
void runLines(Client& client, Store& store, DataFile& file) {
    size_t start = 0;
    while (client.out.size() < MAX_BYTES) {
        const size_t end = client.in.find('\n', start);
        if (end == string::npos) break;
        string line = client.in.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) client.out += runCommand(line, store, file) + "\n";
        start = end + 1;
    }
    client.in.erase(0, start);
}

// Sends as much as the network accepts now. Returns false if the client is gone.
bool sendAnswers(Client& client) {
    size_t sent = 0;
    while (sent < client.out.size()) {
        const ssize_t n = send(client.socket, client.out.data() + sent, client.out.size() - sent, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0 && !shouldTryLater()) return false;
        if (n < 0) break;
        sent += static_cast<size_t>(n);
    }
    client.out.erase(0, sent);
    return true;
}

// Returns false when the client should be disconnected.
bool serve(Client& client, Store& store, DataFile& file) {
    if (client.out.empty()) {
        char buffer[16 * 1024];
        const ssize_t n = recv(client.socket, buffer, sizeof buffer, 0);
        if (n == 0) return false;  // the client closed the connection
        if (n < 0) return shouldTryLater();
        client.in.append(buffer, static_cast<size_t>(n));
    }

    while (true) {
        if (!sendAnswers(client)) return false;
        if (!client.out.empty()) return true;  // continue when the network is free
        if (client.in.find('\n') == string::npos) return client.in.size() <= MAX_BYTES;
        runLines(client, store, file);
    }
}

int main(int argc, char** argv) {
    const int port = argc > 1 ? atoi(argv[1]) : 6380;
    const int maxKeys = argc > 2 ? atoi(argv[2]) : 1000;
    // 127.0.0.1 means "only this computer", because there is no password.
    const char* address = argc > 3 ? argv[3] : "127.0.0.1";
    if (port < 1 || port > 65535 || maxKeys < 1) {
        printf("usage: ./server [port] [size limit] [address]\n");
        return 1;
    }

    signal(SIGPIPE, SIG_IGN);  // a client that disappears must not stop the server
    struct sigaction action {};
    action.sa_handler = stop;
    sigaction(SIGINT, &action, nullptr);   // Ctrl+C
    sigaction(SIGTERM, &action, nullptr);  // docker stop

    // Take the port first: a second server then fails before touching the file.
    const int listener = openListener(address, port);
    if (listener < 0) {
        perror("cannot open the port");
        return 1;
    }

    Store store(maxKeys);
    DataFile file("minikv.db");
    if (!file.open(store)) {
        printf("minikv.db is damaged or cannot be written\n");
        return 1;
    }
    printf("MiniKV is listening on %s:%d\n", address, port);
    fflush(stdout);

    vector<Client> clients;
    while (running) {
        // Ask about the listener, then about every client in the same order.
        vector<pollfd> watch{{listener, POLLIN, 0}};
        for (const Client& client : clients) {
            const short want = client.out.empty() ? POLLIN : POLLOUT;
            watch.push_back({client.socket, want, 0});
        }
        if (poll(watch.data(), static_cast<nfds_t>(watch.size()), -1) < 0) {
            if (errno == EINTR) continue;
            perror("poll");
            break;
        }

        vector<Client> stillHere;
        for (size_t i = 0; i < clients.size(); i++) {
            const bool ready = watch[i + 1].revents != 0;
            if (ready && !serve(clients[i], store, file)) close(clients[i].socket);
            else stillHere.push_back(std::move(clients[i]));
        }
        clients = std::move(stillHere);

        if (watch[0].revents != 0) {
            const int socket = accept(listener, nullptr, nullptr);
            if (socket >= 0) {
                makeNonBlocking(socket);
                const int yes = 1;  // send short answers at once
                setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
                clients.push_back({socket, "", ""});
            }
        }
    }

    for (const Client& client : clients) close(client.socket);
    close(listener);
    printf("bye\n");
}
