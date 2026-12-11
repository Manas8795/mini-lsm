
#include "mini_lsm/key_value_store.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <vector>

namespace mini_lsm {

KeyValueStore::KeyValueStore(
    const filesystem::path& wal_path,
    size_t memtable_limit
)
    : wal_(wal_path),
      max_memtable_size_(memtable_limit),
      wal_path_(wal_path),
      database_directory_(
          wal_path.has_parent_path()
              ? wal_path.parent_path()
              : filesystem::path(".")
      ) {

    discover_sstables();

    vector<LogRecord> records = wal_.replay();

    for (const auto& record : records) {

        if (record.operation == Operation::SET) {

            auto it = data_.find(record.key);

            if (it != data_.end()) {
                memtable_size_ -=
                    it->first.size() + it->second.size();
            }

            data_[record.key] = record.value;
            memtable_size_ +=
                record.key.size() + record.value.size();

            tombstones_.erase(record.key);
        }
        else if (record.operation == Operation::DELETE) {

            auto it = data_.find(record.key);

            if (it != data_.end()) {
                memtable_size_ -=
                    it->first.size() + it->second.size();

                data_.erase(it);
            }

            tombstones_.insert(record.key);
        }
    }
}


// --------------------------------
// SSTable Discovery
// --------------------------------

void KeyValueStore::discover_sstables() {

    string prefix = wal_path_.stem().string() + "_";

    for (const auto& entry :
         filesystem::directory_iterator(database_directory_)) {

        if (!entry.is_regular_file()) {
            continue;
        }

        string filename = entry.path().filename().string();

        if (filename.size() <= prefix.size() + 4) {
            continue;
        }

        if (filename.compare(0, prefix.size(), prefix) != 0) {
            continue;
        }

        if (entry.path().extension() != ".sst") {
            continue;
        }

        string id_string = filename.substr(
            prefix.size(),
            filename.size() - prefix.size() - 4
        );

        bool valid = !id_string.empty() &&
            all_of(
                id_string.begin(),
                id_string.end(),
                [](unsigned char c) {
                    return c >= '0' && c <= '9';
                }
            );

        if (!valid) {
            continue;
        }

        size_t id = stoull(id_string);

        sstable_files_.push_back(entry.path());

        next_sstable_id_ = max(next_sstable_id_, id + 1);
    }

    sort(sstable_files_.begin(), sstable_files_.end());
}


// --------------------------------
// SSTable Filename Generation
// --------------------------------

filesystem::path KeyValueStore::generate_sstable_path() {

    stringstream ss;

    ss << wal_path_.stem().string()
       << "_"
       << setw(6)
       << setfill('0')
       << next_sstable_id_
       << ".sst";

    filesystem::path path = database_directory_ / ss.str();

    while (filesystem::exists(path)) {

        next_sstable_id_++;

        stringstream next_ss;

        next_ss << wal_path_.stem().string()
                << "_"
                << setw(6)
                << setfill('0')
                << next_sstable_id_
                << ".sst";

        path = database_directory_ / next_ss.str();
    }

    next_sstable_id_++;

    return path;
}
// --------------------------------
// MEMTABLE FLUSH
// --------------------------------


void KeyValueStore::flush_memtable() {

    if (data_.empty() && tombstones_.empty()) {
        return;
    }

    // 1. Generate a unique SSTable path
    filesystem::path path = generate_sstable_path();

    // 2. Write and publish the SSTable
    SSTable table(path);
    table.write(data_, tombstones_);

    // 3. Register the successfully published SSTable
    sstable_files_.push_back(path);

    // 4. Checkpoint the WAL
    wal_.checkpoint();

    // 5. Clear the MemTable
    data_.clear();
    tombstones_.clear();
    memtable_size_ = 0;
}


// --------------------------------
// SET
// --------------------------------


void KeyValueStore::set(const string& key, const string& value) {

    // 1. Write to WAL first
    wal_.append_set(key, value);

    // 2. Update MemTable size
    auto it = data_.find(key);

    if (it != data_.end()) {
        memtable_size_ -= it->first.size() + it->second.size();
    }

    // 3. Update MemTable
    data_[key] = value;

    // 4. Remove any previous tombstone
    tombstones_.erase(key);

    // 5. Update MemTable size
    memtable_size_ += key.size() + value.size();

    // 6. Automatically flush when limit is reached
    if (memtable_size_ >= max_memtable_size_) {
        flush_memtable();
    }
}



// --------------------------------
// GET
// --------------------------------

bool KeyValueStore::get(
    const string& key,
    string& value
) const {

    // 1. Check tombstones
    if (tombstones_.find(key) != tombstones_.end()) {
        return false;
    }

    // 2. Check MemTable
    auto it = data_.find(key);

    if (it != data_.end()) {
        value = it->second;
        return true;
    }

    // 3. Search SSTables from newest to oldest
    for (auto it = sstable_files_.rbegin();
         it != sstable_files_.rend();
         ++it) {

        SSTable table(*it);

        if (table.get(key, value)) {
            return true;
        }
    }

    return false;
}


// --------------------------------
// DELETE
// --------------------------------

bool KeyValueStore::remove(const string& key) {

    if (!exists(key)) {
        return false;
    }

    wal_.append_delete(key);

    auto it = data_.find(key);

    if (it != data_.end()) {

        memtable_size_ -=
            it->first.size() + it->second.size();

        data_.erase(it);
    }

    tombstones_.insert(key);

    return true;
}


// --------------------------------
// EXISTS
// --------------------------------

bool KeyValueStore::exists(const string& key) const {

    string value;

    return get(key, value);
}


// --------------------------------
// MEMTABLE SIZE
// --------------------------------

size_t KeyValueStore::get_memtable_size() const {
    return memtable_size_;
}

} // namespace mini_lsm
