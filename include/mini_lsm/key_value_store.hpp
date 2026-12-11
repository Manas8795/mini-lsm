#ifndef MINI_LSM_KEY_VALUE_STORE_HPP
#define MINI_LSM_KEY_VALUE_STORE_HPP
#include <set>
#include <map>
#include <string>
#include <filesystem>
#include <cstddef>
#include <vector>

#include "mini_lsm/write_ahead_log.hpp"
#include "mini_lsm/sstable.hpp"

using namespace std;

namespace mini_lsm {

class KeyValueStore {
private:
    map<string, string> data_;
    std::set<string> tombstones_;
    WriteAheadLog wal_;

    size_t memtable_size_ = 0;
    size_t max_memtable_size_;

    filesystem::path wal_path_;
    filesystem::path database_directory_;

    vector<filesystem::path> sstable_files_;
    size_t next_sstable_id_ = 1;

    void discover_sstables();
    filesystem::path generate_sstable_path();

public:
    explicit KeyValueStore(
        const filesystem::path& wal_path,
        size_t memtable_limit = 1024 * 1024
    );

    void set(const string& key, const string& value);

    bool get(const string& key, string& value) const;

    bool remove(const string& key);

    bool exists(const string& key) const;

    size_t get_memtable_size() const;
    void flush_memtable();
};

}

#endif