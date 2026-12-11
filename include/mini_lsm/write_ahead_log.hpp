
#pragma once

#include <string>
#include <vector>
#include <filesystem>

using namespace std;

namespace mini_lsm {

    enum class Operation {
        SET,
        DELETE
    };

    struct LogRecord {
        Operation operation;
        string key;
        string value;
    };

    class WriteAheadLog {
    public:
        explicit WriteAheadLog(const filesystem::path& file_path);

        void append_set(const string& key, const string& value);
        void append_delete(const string& key);

        vector<LogRecord> replay() const;

        void checkpoint();

    private:
        filesystem::path file_path;
    };

}
