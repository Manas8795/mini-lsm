
#ifndef MINI_LSM_SSTABLE_HPP
#define MINI_LSM_SSTABLE_HPP

#include <map>
#include <string>
#include <filesystem>

using namespace std;

namespace mini_lsm {

class SSTable {
private:
    filesystem::path file_path;

public:
    explicit SSTable(const filesystem::path& path);

    void write(const map<string, string>& data);

    bool get(const string& key, string& value) const;
};

}

#endif
