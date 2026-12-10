
#include "mini_lsm/sstable.hpp"

#include <fstream>
#include <stdexcept>

using namespace std;

namespace mini_lsm {

SSTable::SSTable(const filesystem::path& path)
    : file_path(path) {
}

void SSTable::write(const map<string, string>& data) {
    ofstream file(file_path);

    if (!file.is_open()) {
        throw runtime_error("Could not open SSTable file");
    }

    for (const auto& entry : data) {
        file << entry.first << " " << entry.second << '\n';
    }

    file.flush();

    if (!file) {
        throw runtime_error("Could not write to SSTable file");
    }
}

bool SSTable::get(const string& key, string& value) const {
    ifstream file(file_path);

    if (!file.is_open()) {
        throw runtime_error("Could not open SSTable file");
    }

    string stored_key;
    string stored_value;

    while (file >> stored_key >> stored_value) {
        if (stored_key == key) {
            value = stored_value;
            return true;
        }
    }

    return false;
}

}
