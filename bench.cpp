// Measures how many commands per second the server can answer.
// Start ./server first, then run ./bench [port]
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>
using namespace std;

const int CLIENTS = 20;
const int COMMANDS_EACH = 5000;

atomic<bool> failed{false};

int connectTo(int port) {
    const int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in where{};
    where.sin_family = AF_INET;
    where.sin_port = htons(static_cast<uint16_t>(port));
    where.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(s, reinterpret_cast<sockaddr*>(&where), sizeof where) < 0) {
        close(s);
        return -1;
    }
    const int yes = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
    return s;
}

// Sends one command and waits for the complete answer.
bool ask(int s, const string& command, const string& expected) {
    if (send(s, command.data(), command.size(), 0) != static_cast<ssize_t>(command.size()))
        return false;
    string answer;
    char buffer[256];
    while (answer.empty() || answer.back() != '\n') {
        const ssize_t n = recv(s, buffer, sizeof buffer, 0);
        if (n <= 0) return false;
        answer.append(buffer, static_cast<size_t>(n));
    }
    return answer == expected;
}

void measure(const string& name, int port) {
    using Clock = chrono::steady_clock;
    vector<vector<double>> times(CLIENTS);
    vector<thread> threads;
    const auto begin = Clock::now();

    for (int c = 0; c < CLIENTS; c++) {
        threads.emplace_back([&, c] {
            const int s = connectTo(port);
            if (s < 0) {
                failed = true;
                return;
            }
            const string key = "bench" + to_string(c);
            const string command = name == "SET" ? "SET " + key + " hello\n" : "GET " + key + "\n";
            const string expected = name == "SET" ? "OK\n" : "hello\n";
            for (int i = 0; i < COMMANDS_EACH && !failed; i++) {
                const auto start = Clock::now();
                if (!ask(s, command, expected)) failed = true;
                times[c].push_back(chrono::duration<double, milli>(Clock::now() - start).count());
            }
            close(s);
        });
    }
    for (thread& t : threads) t.join();
    if (failed) return;

    const double seconds = chrono::duration<double>(Clock::now() - begin).count();
    vector<double> all;
    for (const auto& t : times) all.insert(all.end(), t.begin(), t.end());
    sort(all.begin(), all.end());
    printf("%s: %.0f per second, half within %.2f ms, 99%% within %.2f ms\n", name.c_str(),
           static_cast<double>(all.size()) / seconds, all[all.size() / 2], all[all.size() * 99 / 100]);
}

int main(int argc, char** argv) {
    const int port = argc > 1 ? atoi(argv[1]) : 6380;
    printf("%d clients, %d commands each\n", CLIENTS, COMMANDS_EACH);
    measure("SET", port);
    if (!failed) measure("GET", port);
    if (failed) {
        printf("failed: is the server running on port %d?\n", port);
        return 1;
    }
}
