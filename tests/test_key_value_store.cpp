
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include "mini_lsm/sstable.hpp"
#include "mini_lsm/write_ahead_log.hpp"
#include "mini_lsm/key_value_store.hpp"
#include <fstream>
#include <vector>
using namespace std;
using mini_lsm::KeyValueStore;
using mini_lsm::SSTable;

// --------------------------------
// Test WAL Helper
// --------------------------------

filesystem::path create_test_wal(const string& test_name) {
    filesystem::path path =
        filesystem::temp_directory_path() / (test_name + ".wal");

    filesystem::remove(path);

    return path;
}

// --------------------------------
// Key Value Store Tests
// --------------------------------

TEST(KeyValueStoreTest, SetAndGet) {
    auto wal_path = create_test_wal("set_and_get");
    KeyValueStore store(wal_path);
    string value;

    store.set("name", "Manas");

    EXPECT_TRUE(store.get("name", value));
    EXPECT_EQ(value, "Manas");

    filesystem::remove(wal_path);
}

TEST(KeyValueStoreTest, GetMissingKey) {
    auto wal_path = create_test_wal("get_missing_key");
    KeyValueStore store(wal_path);
    string value;

    EXPECT_FALSE(store.get("missing", value));

    filesystem::remove(wal_path);
}

TEST(KeyValueStoreTest, UpdateExistingKey) {
    auto wal_path = create_test_wal("update_existing_key");
    KeyValueStore store(wal_path);
    string value;

    store.set("name", "Manas");
    store.set("name", "Charlie");

    EXPECT_TRUE(store.get("name", value));
    EXPECT_EQ(value, "Charlie");

    filesystem::remove(wal_path);
}

TEST(KeyValueStoreTest, DeleteExistingKey) {
    auto wal_path = create_test_wal("delete_existing_key");
    KeyValueStore store(wal_path);

    store.set("name", "Manas");

    EXPECT_TRUE(store.remove("name"));
    EXPECT_FALSE(store.exists("name"));

    filesystem::remove(wal_path);
}

TEST(KeyValueStoreTest, DeleteMissingKey) {
    auto wal_path = create_test_wal("delete_missing_key");
    KeyValueStore store(wal_path);

    EXPECT_FALSE(store.remove("missing"));

    filesystem::remove(wal_path);
}

TEST(KeyValueStoreTest, Exists) {
    auto wal_path = create_test_wal("exists");
    KeyValueStore store(wal_path);

    store.set("name", "Manas");

    EXPECT_TRUE(store.exists("name"));
    EXPECT_FALSE(store.exists("age"));

    filesystem::remove(wal_path);
}

TEST(KeyValueStoreTest, EmptyValue) {
    auto wal_path = create_test_wal("empty_value");
    KeyValueStore store(wal_path);
    string value;

    store.set("name", "");

    EXPECT_TRUE(store.get("name", value));
    EXPECT_EQ(value, "");

    filesystem::remove(wal_path);
}

// --------------------------------
// Write Ahead Log Tests
// --------------------------------

TEST(WriteAheadLogTest, AppendAndReplayRecords) {
    filesystem::path path = create_test_wal("wal_append_replay");

    {
        mini_lsm::WriteAheadLog wal(path);

        wal.append_set("name", "Manas");
        wal.append_set("city", "Chennai");
        wal.append_delete("name");
    }

    mini_lsm::WriteAheadLog wal(path);
    const auto records = wal.replay();

    ASSERT_EQ(records.size(), 3);

    EXPECT_EQ(records[0].operation, mini_lsm::Operation::SET);
    EXPECT_EQ(records[0].key, "name");
    EXPECT_EQ(records[0].value, "Manas");

    EXPECT_EQ(records[1].operation, mini_lsm::Operation::SET);
    EXPECT_EQ(records[1].key, "city");
    EXPECT_EQ(records[1].value, "Chennai");

    EXPECT_EQ(records[2].operation, mini_lsm::Operation::DELETE);
    EXPECT_EQ(records[2].key, "name");

    filesystem::remove(path);
}

// --------------------------------
// WAL Recovery Test
// --------------------------------

TEST(KeyValueStoreTest, RecoversDataAfterRestart) {
    filesystem::path wal_path = create_test_wal("recovery");

    {
        KeyValueStore store(wal_path);

        store.set("name", "Manas");
        store.set("language", "C++");
        store.set("age", "21");

        store.remove("age");
    }

    {
        KeyValueStore store(wal_path);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Manas");

        EXPECT_TRUE(store.get("language", value));
        EXPECT_EQ(value, "C++");

        EXPECT_FALSE(store.exists("age"));
    }

    filesystem::remove(wal_path);
}



#include "mini_lsm/sstable.hpp"

TEST(SSTableTest, WriteAndRead) {
    filesystem::path path =
        filesystem::temp_directory_path() / "test_sstable.wal";

    filesystem::remove(path);

    SSTable table(path);

    map<string, string> data;

    data["banana"] = "yellow";
    data["apple"] = "red";
    data["mango"] = "orange";

    table.write(data);

    string value;

    EXPECT_TRUE(table.get("apple", value));
    EXPECT_EQ(value, "red");

    EXPECT_TRUE(table.get("banana", value));
    EXPECT_EQ(value, "yellow");

    EXPECT_TRUE(table.get("mango", value));
    EXPECT_EQ(value, "orange");

    filesystem::remove(path);
}

TEST(SSTableTest, GetMissingKey) {
    filesystem::path path =
        filesystem::temp_directory_path() / "test_sstable_missing.wal";

    filesystem::remove(path);

    SSTable table(path);

    map<string, string> data;
    data["apple"] = "red";

    table.write(data);

    string value;

    EXPECT_FALSE(table.get("banana", value));

    filesystem::remove(path);
}


TEST(SSTableTest, StoresKeysInSortedOrder) {
    filesystem::path path = create_test_wal("sstable_sorted");

    SSTable table(path);

    map<string, string> data;

    data["mango"] = "orange";
    data["banana"] = "yellow";
    data["apple"] = "red";
    data["grape"] = "purple";

    table.write(data);

    ifstream file(path);

    ASSERT_TRUE(file.is_open());

    vector<string> keys;
    string key;
    string value;

    while (file >> key >> value) {
        keys.push_back(key);
    }

    vector<string> expected = {
        "apple", "banana", "grape", "mango"
    };

    EXPECT_EQ(keys, expected);

    filesystem::remove(path);
}


TEST(SSTableTest, OverwritesPreviousContents) {
    filesystem::path path = create_test_wal("sstable_overwrite");

    SSTable table(path);

    map<string, string> first_data;
    first_data["apple"] = "red";
    first_data["banana"] = "yellow";

    table.write(first_data);

    map<string, string> second_data;
    second_data["mango"] = "orange";

    table.write(second_data);

    string value;

    EXPECT_TRUE(table.get("mango", value));
    EXPECT_EQ(value, "orange");

    EXPECT_FALSE(table.get("apple", value));
    EXPECT_FALSE(table.get("banana", value));

    filesystem::remove(path);
}