
#include "mini_lsm/write_ahead_log.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace mini_lsm {

    WriteAheadLog::WriteAheadLog(const filesystem::path& file_path)
        : file_path(file_path) {
    }

    // --------------------------------
    // APPEND SET
    // --------------------------------

    void WriteAheadLog::append_set(
        const string& key,
        const string& value
    ) {
        ofstream file(file_path, ios::app);

        if (!file.is_open()) {
            throw runtime_error("Could not open WAL file");
        }

        file << "SET " << key << " " << value << '\n';
        file.flush();

        if (!file) {
            throw runtime_error("Could not write to WAL file");
        }
    }

    // --------------------------------
    // APPEND DELETE
    // --------------------------------

    void WriteAheadLog::append_delete(const string& key) {
        ofstream file(file_path, ios::app);

        if (!file.is_open()) {
            throw runtime_error("Could not open WAL file");
        }

        file << "DELETE " << key << '\n';
        file.flush();

        if (!file) {
            throw runtime_error("Could not write to WAL file");
        }
    }

    // --------------------------------
    // REPLAY WAL
    // --------------------------------

    vector<LogRecord> WriteAheadLog::replay() const {
        ifstream file(file_path);
        vector<LogRecord> records;

        if (!file.is_open()) {
            if (filesystem::exists(file_path)) {
                throw runtime_error("Could not read WAL file");
            }

            return records;
        }

        string line;

        while (getline(file, line)) {
            stringstream input(line);

            string operation;
            string key;
            string value;

            if (!(input >> operation >> key)) {
                continue;
            }

            if (operation == "SET") {
                if (input >> value) {
                    records.push_back({
                        Operation::SET,
                        key,
                        value
                    });
                }
            }
            else if (operation == "DELETE") {
                records.push_back({
                    Operation::DELETE,
                    key,
                    ""
                });
            }
        }

        return records;
    }

    // --------------------------------
    // CHECKPOINT WAL
    // --------------------------------

    void WriteAheadLog::checkpoint() {

        ofstream file(
            file_path,
            ios::out | ios::trunc
        );

        if (!file.is_open()) {
            throw runtime_error("Could not open WAL for checkpoint");
        }

        file.flush();

        if (!file) {
            throw runtime_error("Could not checkpoint WAL");
        }

        file.close();

        if (!file) {
            throw runtime_error("Could not close WAL after checkpoint");
        }
    }

}
