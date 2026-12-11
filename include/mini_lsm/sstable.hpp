#ifndef MINI_LSM_SSTABLE_HPP
#define MINI_LSM_SSTABLE_HPP

#include <map>
#include <set>
#include <string>
#include <filesystem>

using namespace std;

namespace mini_lsm {

class SSTable {
private:
    filesystem::path file_path;

public:
    explicit SSTable(const filesystem::path& path);

    // Write key-value records and tombstones
    void write(
        const map<string, string>& data,
        const set<string>& tombstones = {}
    );

    // Retrieve a value
    bool get(const string& key, string& value) const;

    // Check whether a key is marked as deleted
    bool is_deleted(const string& key) const;
};

}

#endif