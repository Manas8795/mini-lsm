#include "mini_lsm/key_value_store.hpp"

namespace mini_lsm {

void KeyValueStore::set(const std::string& key,
                        const std::string& value) {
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
    return data_.erase(key) > 0;
}

bool KeyValueStore::exists(const std::string& key) const {
    return data_.find(key) != data_.end();
}

} // namespace mini_lsm
