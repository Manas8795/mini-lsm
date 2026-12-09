#include <gtest/gtest.h>
#include <filesystem>
#include "mini_lsm/write_ahead_log.hpp"
#include "mini_lsm/key_value_store.hpp"

using mini_lsm::KeyValueStore;

TEST(KeyValueStoreTest, SetAndGet) {
    KeyValueStore store;
    std::string value;

    store.set("name", "Manas");

    EXPECT_TRUE(store.get("name", value));
    EXPECT_EQ(value, "Manas");
}

TEST(KeyValueStoreTest, GetMissingKey) {
    KeyValueStore store;
    std::string value;

    EXPECT_FALSE(store.get("missing", value));
}

TEST(KeyValueStoreTest, UpdateExistingKey) {
    KeyValueStore store;
    std::string value;

    store.set("name", "Manas");
    store.set("name", "Charlie");

    EXPECT_TRUE(store.get("name", value));
    EXPECT_EQ(value, "Charlie");
}

TEST(KeyValueStoreTest, DeleteExistingKey) {
    KeyValueStore store;

    store.set("name", "Manas");

    EXPECT_TRUE(store.remove("name"));
    EXPECT_FALSE(store.exists("name"));
}

TEST(KeyValueStoreTest, DeleteMissingKey) {
    KeyValueStore store;

    EXPECT_FALSE(store.remove("missing"));
}

TEST(KeyValueStoreTest, Exists) {
    KeyValueStore store;

    store.set("name", "Manas");

    EXPECT_TRUE(store.exists("name"));
    EXPECT_FALSE(store.exists("age"));
}

TEST(KeyValueStoreTest, EmptyValue) {
    KeyValueStore store;
    std::string value;

    store.set("name", "");

    EXPECT_TRUE(store.get("name", value));
    EXPECT_EQ(value, "");
}

TEST(WriteAheadLogTest, AppendAndReplayRecords) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / "mini_lsm_test_wal.log";

    std::filesystem::remove(path);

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

    std::filesystem::remove(path);
}
