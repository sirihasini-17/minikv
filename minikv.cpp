// MiniKV: save a value under a name, then find it by that name.
// Day 2: a key can now have an expiry time, like an OTP.
#include <chrono>
#include <iostream>
#include <string>
#include <unordered_map>
using namespace std;

// What we store for each key.
struct Entry {
    string value;
    long long expiresAt;  // time in milliseconds, 0 means "never expires"
};

unordered_map<string, Entry> store;  // all saved keys

// Current time in milliseconds. steady_clock only moves forward, so changing
// the computer's clock cannot make keys expire early or late.
long long now() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

bool isExpired(const Entry& entry) {
    return entry.expiresAt != 0 && now() >= entry.expiresAt;
}

// Is this key saved and still valid? An expired key is deleted here,
// at the moment somebody asks for it.
bool exists(const string& key) {
    auto it = store.find(key);
    if (it == store.end()) return false;
    if (isExpired(it->second)) {
        store.erase(it);
        return false;
    }
    return true;
}

// Deletes every expired key, so that COUNT does not include them.
void removeExpired() {
    for (auto it = store.begin(); it != store.end();) {
        if (isExpired(it->second)) it = store.erase(it);
        else ++it;
    }
}

int main() {
    string command, key, value;

    while (cin >> command) {
        if (command == "SET") {
            cin >> key >> value;
            store[key] = Entry{value, 0};
            cout << "OK\n";
        } else if (command == "GET") {
            cin >> key;
            if (exists(key)) cout << store[key].value << "\n";
            else cout << "(nil)\n";
        } else if (command == "DEL") {
            cin >> key;
            store.erase(key);
            cout << "OK\n";
        } else if (command == "COUNT") {
            removeExpired();
            cout << store.size() << "\n";
        } else if (command == "EXPIRE") {
            long long seconds;
            cin >> key;
            if (!(cin >> seconds)) {  // the user typed something that is not a number
                cin.clear();
                cin >> value;  // skip the bad word
                cout << "seconds must be a number\n";
            } else if (seconds < 1 || seconds > 1000000000) {
                cout << "seconds must be from 1 to 1000000000\n";
            } else if (!exists(key)) {
                cout << "(nil)\n";
            } else {
                store[key].expiresAt = now() + seconds * 1000;
                cout << "OK\n";
            }
        } else if (command == "TTL") {  // time to live: seconds left
            cin >> key;
            if (!exists(key)) {
                cout << "(nil)\n";
            } else if (store[key].expiresAt == 0) {
                cout << "never expires\n";
            } else {
                long long left = store[key].expiresAt - now();
                cout << (left + 999) / 1000 << "\n";  // round up to whole seconds
            }
        } else {
            cout << "unknown command\n";
        }
    }
}
