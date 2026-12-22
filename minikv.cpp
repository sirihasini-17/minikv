// MiniKV, day 1: save a value under a name, then find it by that name.
#include <iostream>
#include <string>
#include <unordered_map>
using namespace std;

int main() {
    unordered_map<string, string> data;  // all saved keys and values
    string command, key, value;

    while (cin >> command) {
        if (command == "SET") {
            cin >> key >> value;
            data[key] = value;
            cout << "OK\n";
        } else if (command == "GET") {
            cin >> key;
            if (data.count(key)) cout << data[key] << "\n";
            else cout << "(nil)\n";
        } else if (command == "DEL") {
            cin >> key;
            data.erase(key);
            cout << "OK\n";
        } else if (command == "COUNT") {
            cout << data.size() << "\n";
        } else {
            cout << "unknown command\n";
        }
    }
}
