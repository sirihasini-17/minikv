// MiniKV: save a value under a name, then find it by that name.
// This file reads commands and prints answers. The storage is in store.h,
// and saving to disk is in datafile.h.
#include <cstdlib>
#include <iostream>
#include <string>

#include "datafile.h"
#include "store.h"
using namespace std;

void warnIfNotSaved(bool saved) {
    if (!saved) cout << "warning: could not save to disk\n";
}

int main(int argc, char** argv) {
    int maxKeys = 1000;
    if (argc > 1) maxKeys = atoi(argv[1]);  // for example: ./minikv 3
    if (maxKeys < 1) {
        cout << "the size limit must be a number, 1 or more\n";
        return 1;
    }

    Store store(maxKeys);
    DataFile file("minikv.db");
    if (!file.open(store)) {
        cout << "minikv.db is damaged or cannot be written\n";
        return 1;
    }

    string command, key, value;

    while (cin >> command) {
        if (command == "SET") {
            cin >> key >> value;
            string removed = store.set(key, value);
            bool saved = true;
            if (!removed.empty()) saved = file.saveDel(removed);
            warnIfNotSaved(file.saveSet(key, value) && saved);
            cout << "OK\n";
        } else if (command == "GET") {
            cin >> key;
            cout << store.get(key) << "\n";
        } else if (command == "DEL") {
            cin >> key;
            store.del(key);
            warnIfNotSaved(file.saveDel(key));
            cout << "OK\n";
        } else if (command == "COUNT") {
            cout << store.count() << "\n";
        } else if (command == "EXPIRE") {
            long long seconds;
            cin >> key;
            if (!(cin >> seconds)) {  // the user typed something that is not a number
                cin.clear();
                cin >> value;  // skip the bad word
                cout << "seconds must be a number\n";
            } else if (seconds < 1 || seconds > 1000000000) {
                cout << "seconds must be from 1 to 1000000000\n";
            } else if (store.expire(key, seconds)) {
                warnIfNotSaved(file.saveExpire(key, seconds));
                cout << "OK\n";
            } else {
                cout << "(nil)\n";
            }
        } else if (command == "TTL") {  // time to live: seconds left
            cin >> key;
            long long left = store.ttl(key);
            if (left == -2) cout << "(nil)\n";
            else if (left == -1) cout << "never expires\n";
            else cout << left << "\n";
        } else {
            cout << "unknown command\n";
        }
    }
}
