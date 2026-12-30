// Keeps the data on disk, so it is still there after the program closes.
//
// The file works like a diary: every change is added as one line at the end.
//   SET Mom 98765
//   EXPIREAT otp 1767100000000     (time in milliseconds since 1970)
//   DEL Mom
// At startup we read the diary from the top and repeat every step.
#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "store.h"

class DataFile {
public:
    explicit DataFile(const std::string& path) : path(path) {}

    // Loads the file into the store, then opens it for new changes.
    // Returns false if the file is damaged or cannot be written.
    bool open(Store& store) { return load(store) && rewrite(store); }

    // Each of these adds one line. They return false if saving failed.
    bool saveSet(const std::string& key, const std::string& value) {
        return addLine("SET " + key + " " + value);
    }
    bool saveDel(const std::string& key) { return addLine("DEL " + key); }
    bool saveExpire(const std::string& key, long long seconds) {
        return addLine("EXPIREAT " + key + " " + std::to_string(clockTime() + seconds * 1000));
    }

private:
    std::string path;
    std::ofstream out;

    // The store uses steady_clock, but that restarts when the computer does.
    // A saved time must still make sense tomorrow, so here we use the real clock.
    static long long clockTime() {
        using namespace std::chrono;
        return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
    }

    bool addLine(const std::string& line) {
        out << line << "\n" << std::flush;  // flush: hand it over now, do not wait
        return out.good();
    }

    bool load(Store& store) {
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            // No newline at the end means we crashed while writing this line.
            if (in.eof()) break;

            std::istringstream words(line);
            std::string command, key, value;
            long long time;
            words >> command >> key;
            if (command == "SET" && std::getline(words >> std::ws, value)) {
                store.set(key, value);
            } else if (command == "DEL" && !key.empty()) {
                store.del(key);
            } else if (command == "EXPIREAT" && words >> time) {
                long long left = time - clockTime();
                if (left > 0) store.expireMs(key, left);
                else store.del(key);  // it expired while the program was closed
            } else {
                return false;  // damaged: stop, and leave the file as it is
            }
        }
        return true;
    }

    // Replaces the diary with a short one that holds only the current keys.
    // Without this the file would grow forever. We write a new file first and
    // then swap it in, so a crash halfway cannot destroy the old one.
    bool rewrite(Store& store) {
        const std::string temporary = path + ".tmp";
        out.open(temporary, std::ios::trunc);
        for (const SavedKey& k : store.all()) {
            saveSet(k.key, k.value);
            if (k.msLeft >= 0) {
                addLine("EXPIREAT " + k.key + " " + std::to_string(clockTime() + k.msLeft));
            }
        }
        const bool written = out.good();
        out.close();
        if (!written) return false;

        std::error_code problem;
        std::filesystem::rename(temporary, path, problem);
        if (problem) return false;

        out.open(path, std::ios::app);
        return out.good();
    }
};
