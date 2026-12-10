
#ifndef MINI_LSM_KEY_VALUE_STORE_HPP
#define MINI_LSM_KEY_VALUE_STORE_HPP

#include <map>
#include <string>
#include <filesystem>

#include "mini_lsm/write_ahead_log.hpp"

namespace mini_lsm {

class KeyValueStore {
private:
    std::map<std::string, std::string> data_;
    WriteAheadLog wal_;

public:
    explicit KeyValueStore(const std::filesystem::path& wal_path);

    void set(const std::string& key, const std::string& value);

    bool get(const std::string& key, std::string& value) const;

    bool remove(const std::string& key);

    bool exists(const std::string& key) const;
};

} // namespace mini_lsm

#endif