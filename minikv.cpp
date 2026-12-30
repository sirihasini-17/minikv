// MiniKV with the keyboard: type a command, get an answer.
// The network version is in server.cpp.
#include <cstdlib>
#include <iostream>
#include <string>

#include "commands.h"
using namespace std;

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

    string line;
    while (getline(cin, line)) {
        if (!line.empty()) cout << runCommand(line, store, file) << endl;
    }
}
