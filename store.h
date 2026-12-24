// The storage part of MiniKV. It never reads the keyboard or prints anything,
// so both the real program and the tests can use it.
#pragma once

#include <chrono>
#include <string>
#include <unordered_map>

// What we store for each key.
struct Entry {
    std::string value;
    long long expiresAt;  // time in milliseconds, 0 means "never expires"
};

class Store {
public:
    void set(const std::string& key, const std::string& value) {
        entries[key] = Entry{value, 0};
    }

    // Is this key saved and still valid? An expired key is deleted here,
    // at the moment somebody asks for it.
    bool exists(const std::string& key) {
        auto it = entries.find(key);
        if (it == entries.end()) return false;
        if (isExpired(it->second)) {
            entries.erase(it);
            return false;
        }
        return true;
    }

    // Returns the value, or "(nil)" if there is no such key.
    std::string get(const std::string& key) {
        if (!exists(key)) return "(nil)";
        return entries[key].value;
    }

    void del(const std::string& key) { entries.erase(key); }

    // Counts the keys, after deleting every expired one.
    int count() {
        for (auto it = entries.begin(); it != entries.end();) {
            if (isExpired(it->second)) it = entries.erase(it);
            else ++it;
        }
        return static_cast<int>(entries.size());
    }

    // Returns false if there is no such key.
    bool expire(const std::string& key, long long seconds) {
        if (!exists(key)) return false;
        entries[key].expiresAt = now() + seconds * 1000;
        return true;
    }

    // Seconds left. -1 means "never expires", -2 means "no such key".
    long long ttl(const std::string& key) {
        if (!exists(key)) return -2;
        if (entries[key].expiresAt == 0) return -1;
        long long left = entries[key].expiresAt - now();
        return (left + 999) / 1000;  // round up to whole seconds
    }

private:
    std::unordered_map<std::string, Entry> entries;

    // Current time in milliseconds. steady_clock only moves forward, so changing
    // the computer's clock cannot make keys expire early or late.
    static long long now() {
        using namespace std::chrono;
        return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    }

    static bool isExpired(const Entry& entry) {
        return entry.expiresAt != 0 && now() >= entry.expiresAt;
    }
};
