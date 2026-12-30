// Runs one line such as "SET Mom 98765" and returns the answer as text.
// The keyboard program and the network server both use this function.
#pragma once

#include <sstream>
#include <string>

#include "datafile.h"
#include "store.h"

inline std::string runCommand(const std::string& line, Store& store, DataFile& file) {
    const std::string notSaved = "warning: could not save to disk";
    std::istringstream words(line);
    std::string command, key;
    words >> command >> key;

    if (command == "COUNT") return std::to_string(store.count());

    const bool known = command == "SET" || command == "GET" || command == "DEL" ||
                       command == "EXPIRE" || command == "TTL";
    if (!known) return "unknown command";
    if (key.empty()) return command + " needs a key";

    if (command == "SET") {
        std::string value;
        std::getline(words >> std::ws, value);  // the rest of the line, spaces included
        if (value.empty()) return "SET needs a key and a value";
        const std::string removed = store.set(key, value);
        bool saved = true;
        if (!removed.empty()) saved = file.saveDel(removed);
        saved = file.saveSet(key, value) && saved;
        return saved ? "OK" : notSaved;
    }
    if (command == "GET") return store.get(key);
    if (command == "DEL") {
        store.del(key);
        return file.saveDel(key) ? "OK" : notSaved;
    }
    if (command == "EXPIRE") {
        long long seconds;
        if (!(words >> seconds)) return "seconds must be a number";
        if (seconds < 1 || seconds > 1000000000) return "seconds must be from 1 to 1000000000";
        if (!store.expire(key, seconds)) return "(nil)";
        return file.saveExpire(key, seconds) ? "OK" : notSaved;
    }

    // Only TTL is left.
    const long long left = store.ttl(key);
    if (left == -2) return "(nil)";
    if (left == -1) return "never expires";
    return std::to_string(left);
}
