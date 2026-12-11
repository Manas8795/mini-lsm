
#include "mini_lsm/sstable.hpp"

#include <fstream>
#include <stdexcept>
#include <system_error>

using namespace std;

namespace mini_lsm {

SSTable::SSTable(const filesystem::path& path)
    : file_path(path) {
}


// --------------------------------
// WRITE SSTABLE ATOMICALLY
// --------------------------------

void SSTable::write(
    const map<string, string>& data,
    const set<string>& tombstones
) {

    filesystem::path temp_path = file_path;
    temp_path += ".tmp";

    try {

        ofstream file(temp_path, ios::out | ios::trunc);

        if (!file.is_open()) {
            throw runtime_error("Could not open temporary SSTable file");
        }

        // Merge data and tombstones in sorted order
        auto data_it = data.begin();
        auto tombstone_it = tombstones.begin();

        while (data_it != data.end() ||
               tombstone_it != tombstones.end()) {

            if (tombstone_it == tombstones.end() ||
                (data_it != data.end() &&
                 data_it->first < *tombstone_it)) {

                file << "SET "
                     << data_it->first << " "
                     << data_it->second << '\n';

                ++data_it;
            }
            else {
                file << "DELETE "
                     << *tombstone_it << '\n';

                ++tombstone_it;
            }
        }

        file.flush();

        if (!file) {
            throw runtime_error("Could not write SSTable data");
        }

        file.close();

        if (!file) {
            throw runtime_error("Could not close temporary SSTable file");
        }

        // Preserve the existing overwrite behavior.
        if (filesystem::exists(file_path)) {
            filesystem::remove(file_path);
        }

        // Publish the completed file.
        filesystem::rename(temp_path, file_path);

    }
    catch (...) {

        error_code ec;
        filesystem::remove(temp_path, ec);

        throw;
    }
}


// --------------------------------
// GET VALUE
// --------------------------------

bool SSTable::get(
    const string& key,
    string& value
) const {

    ifstream file(file_path);

    if (!file.is_open()) {
        throw runtime_error("Could not open SSTable file");
    }

    string operation;
    string stored_key;
    string stored_value;

    while (file >> operation >> stored_key) {

        if (operation == "SET") {

            if (!(file >> stored_value)) {
                throw runtime_error("Invalid SSTable SET record");
            }

            if (stored_key == key) {
                value = stored_value;
                return true;
            }
        }
        else if (operation == "DELETE") {

            if (stored_key == key) {
                return false;
            }
        }
        else {
            throw runtime_error("Invalid SSTable record");
        }
    }

    return false;
}


// --------------------------------
// CHECK TOMBSTONE
// --------------------------------

bool SSTable::is_deleted(const string& key) const {

    ifstream file(file_path);

    if (!file.is_open()) {
        throw runtime_error("Could not open SSTable file");
    }

    string operation;
    string stored_key;
    string stored_value;

    bool deleted = false;

    while (file >> operation >> stored_key) {

        if (operation == "SET") {

            if (!(file >> stored_value)) {
                throw runtime_error("Invalid SSTable SET record");
            }

            if (stored_key == key) {
                deleted = false;
            }
        }
        else if (operation == "DELETE") {

            if (stored_key == key) {
                deleted = true;
            }
        }
        else {
            throw runtime_error("Invalid SSTable record");
        }
    }

    return deleted;
}

}
