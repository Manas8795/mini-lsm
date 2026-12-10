#include <iostream>
#include <sstream>
#include <string>

#include "mini_lsm/key_value_store.hpp"

using namespace std;

int main() {
    mini_lsm::KeyValueStore db("database.wal");

    string line;
    string command;
    string key;
    string value;

    cout << "Mini-LSM Database\n";
    cout << "Type EXIT to quit.\n";

    while (true) {
        cout << "mini-lsm> ";

        if (!getline(cin, line)) {
            break;
        }

        stringstream input(line);

        input >> command;

        if (command == "EXIT") {
            break;
        }

        if (command == "SET") {
            if (!(input >> key >> value)) {
                cout << "Usage: SET <key> <value>\n";
                continue;
            }

            db.set(key, value);
            cout << "OK\n";
        }
        else if (command == "GET") {
            if (!(input >> key)) {
                cout << "Usage: GET <key>\n";
                continue;
            }

            if (db.get(key, value)) {
                cout << value << '\n';
            }
            else {
                cout << "NOT FOUND\n";
            }
        }
        else if (command == "DELETE") {
            if (!(input >> key)) {
                cout << "Usage: DELETE <key>\n";
                continue;
            }

            if (db.remove(key)) {
                cout << "OK\n";
            }
            else {
                cout << "NOT FOUND\n";
            }
        }
        else if (command == "EXISTS") {
            if (!(input >> key)) {
                cout << "Usage: EXISTS <key>\n";
                continue;
            }

            cout << db.exists(key) << '\n';
        }
        else {
            cout << "Unknown command\n";
        }
    }

    cout << "Database closed.\n";

    return 0;
}