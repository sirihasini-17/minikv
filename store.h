// The storage part of MiniKV. It never reads the keyboard or prints anything,
// so both the real program and the tests can use it.
#pragma once

#include <chrono>
#include <list>
#include <string>
#include <unordered_map>

// What we store for each key.
struct Entry {
    std::string value;
    long long expiresAt;  // time in milliseconds, 0 means "never expires"
    std::list<std::string>::iterator place;  // where this key is in the usage list
};

class Store {
public:
    // When the store is full, adding a key removes the least recently used one.
    explicit Store(int maxKeys = 1000) : maxKeys(maxKeys) {}

    // A copied store would still point into the old store's list, so forbid copying.
    Store(const Store&) = delete;
    Store& operator=(const Store&) = delete;

    void set(const std::string& key, const std::string& value) {
        auto it = entries.find(key);
        if (it != entries.end()) {  // the key is already here: replace its value
            it->second.value = value;
            it->second.expiresAt = 0;
            markUsed(it->second);
            return;
        }
        if (static_cast<int>(entries.size()) >= maxKeys) removeLeastRecent();
        usage.push_front(key);
        entries[key] = Entry{value, 0, usage.begin()};
    }

    // Is this key saved and still valid? An expired key is deleted here,
    // at the moment somebody asks for it.
    bool exists(const std::string& key) {
        auto it = entries.find(key);
        if (it == entries.end()) return false;
        if (isExpired(it->second)) {
            remove(it);
            return false;
        }
        return true;
    }

    // Returns the value, or "(nil)" if there is no such key.
    std::string get(const std::string& key) {
        if (!exists(key)) return "(nil)";
        Entry& entry = entries[key];
        markUsed(entry);
        return entry.value;
    }

    void del(const std::string& key) {
        auto it = entries.find(key);
        if (it != entries.end()) remove(it);
    }

    // Counts the keys, after deleting every expired one.
    int count() {
        for (auto it = entries.begin(); it != entries.end();) {
            if (isExpired(it->second)) it = remove(it);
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
    using Map = std::unordered_map<std::string, Entry>;

    int maxKeys;
    Map entries;
    std::list<std::string> usage;  // front = used most recently, back = least

    // Moves a key to the front of the usage list. Nothing is copied.
    void markUsed(Entry& entry) { usage.splice(usage.begin(), usage, entry.place); }

    // Removes a key from both the list and the map. Returns the next map position.
    Map::iterator remove(Map::iterator it) {
        usage.erase(it->second.place);
        return entries.erase(it);
    }

    void removeLeastRecent() {
        if (!usage.empty()) remove(entries.find(usage.back()));
    }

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
