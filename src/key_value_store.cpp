
#include "mini_lsm/key_value_store.hpp"

#include <vector>

namespace mini_lsm {

KeyValueStore::KeyValueStore(const std::filesystem::path& wal_path)
    : wal_(wal_path) {

    vector<LogRecord> records = wal_.replay();

    for (const auto& record : records) {
        if (record.operation == Operation::SET) {
            data_[record.key] = record.value;
        }
        else if (record.operation == Operation::DELETE) {
            data_.erase(record.key);
        }
    }
}

void KeyValueStore::set(const std::string& key,
                        const std::string& value) {
    wal_.append_set(key, value);
    data_[key] = value;
}

bool KeyValueStore::get(const std::string& key,
                        std::string& value) const {
    auto it = data_.find(key);

    if (it == data_.end()) {
        return false;
    }

    value = it->second;
    return true;
}

bool KeyValueStore::remove(const std::string& key) {
    if (!exists(key)) {
        return false;
    }

    wal_.append_delete(key);
    data_.erase(key);

    return true;
}

bool KeyValueStore::exists(const std::string& key) const {
    return data_.find(key) != data_.end();
}

} // namespace mini_lsm