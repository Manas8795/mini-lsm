#include <sstream>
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
    string line;

    while (getline(file, line)) {

        stringstream input(line);

        string operation;
        string key;
        string value;

        input >> operation >> key;

        if (operation == "SET") {
            input >> value;
            keys.push_back(key);
        }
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

TEST(KeyValueStoreTest, TracksMemTableSize) {
    auto path = create_test_wal("memtable_size");

    KeyValueStore store(path);

    store.set("name", "Manas");

    EXPECT_EQ(store.get_memtable_size(), 9);

    filesystem::remove(path);
}

TEST(KeyValueStoreTest, UpdatesMemTableSize) {
    auto path = create_test_wal("memtable_update");

    KeyValueStore store(path);

    store.set("name", "Manas");
    store.set("name", "Charlie");

    EXPECT_EQ(store.get_memtable_size(), 11);

    filesystem::remove(path);
}

TEST(KeyValueStoreTest, ReducesMemTableSizeAfterDelete) {
    auto path = create_test_wal("memtable_delete");

    KeyValueStore store(path);

    store.set("name", "Manas");
    store.set("city", "Chennai");

    store.remove("name");

    EXPECT_EQ(store.get_memtable_size(), 11);

    filesystem::remove(path);
}
TEST(KeyValueStoreTest, ReadsFromSSTable) {
    auto wal_path = create_test_wal("sstable_read");

    auto sst_path = filesystem::temp_directory_path()
                    / "sstable_read_000001.sst";

    filesystem::remove(sst_path);

    {
        SSTable table(sst_path);

        map<string, string> data;
        data["name"] = "Manas";

        table.write(data);
    }

    {
        KeyValueStore store(wal_path);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Manas");
    }

    filesystem::remove(wal_path);
    filesystem::remove(sst_path);
}

TEST(KeyValueStoreTest, ReadsNewestValueFromMultipleSSTables) {
    auto wal_path = create_test_wal("sstable_latest");

    auto sst1 = filesystem::temp_directory_path()
                / "sstable_latest_000001.sst";

    auto sst2 = filesystem::temp_directory_path()
                / "sstable_latest_000002.sst";

    filesystem::remove(sst1);
    filesystem::remove(sst2);

    {
        SSTable table1(sst1);

        map<string, string> data1;
        data1["name"] = "OldValue";

        table1.write(data1);
    }

    {
        SSTable table2(sst2);

        map<string, string> data2;
        data2["name"] = "NewValue";

        table2.write(data2);
    }

    {
        KeyValueStore store(wal_path);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "NewValue");
    }

    filesystem::remove(wal_path);
    filesystem::remove(sst1);
    filesystem::remove(sst2);
}

TEST(KeyValueStoreTest, DeletesKeyFromSSTable) {
    auto wal_path = create_test_wal("sstable_delete");

    auto sst_path = filesystem::temp_directory_path()
                    / "sstable_delete_000001.sst";

    filesystem::remove(sst_path);

    {
        SSTable table(sst_path);

        map<string, string> data;
        data["name"] = "Manas";

        table.write(data);
    }

    {
        KeyValueStore store(wal_path);

        EXPECT_TRUE(store.exists("name"));
        EXPECT_TRUE(store.remove("name"));
        EXPECT_FALSE(store.exists("name"));
    }

    filesystem::remove(wal_path);
    filesystem::remove(sst_path);
}
TEST(KeyValueStoreTest, RecoversTombstonesAfterRestart) {
    auto wal_path = create_test_wal("sstable_tombstone");

    auto sst_path = filesystem::temp_directory_path()
                    / "sstable_tombstone_000001.sst";

    filesystem::remove(sst_path);

    {
        SSTable table(sst_path);

        map<string, string> data;
        data["name"] = "Manas";

        table.write(data);
    }

    // First database session
    {
        KeyValueStore store(wal_path);

        EXPECT_TRUE(store.remove("name"));
        EXPECT_FALSE(store.exists("name"));
    }

    // Restart database
    {
        KeyValueStore store(wal_path);

        EXPECT_FALSE(store.exists("name"));

        string value;
        EXPECT_FALSE(store.get("name", value));
    }

    filesystem::remove(wal_path);
    filesystem::remove(sst_path);
}

TEST(KeyValueStoreTest, FlushesMemTableToSSTable) {
    auto wal_path = create_test_wal("flush_basic");

    KeyValueStore store(wal_path);

    store.set("name", "Manas");
    store.set("city", "Chennai");

    EXPECT_GT(store.get_memtable_size(), 0);

    store.flush_memtable();

    EXPECT_EQ(store.get_memtable_size(), 0);

    string value;

    EXPECT_TRUE(store.get("name", value));
    EXPECT_EQ(value, "Manas");

    EXPECT_TRUE(store.get("city", value));
    EXPECT_EQ(value, "Chennai");

    filesystem::remove(wal_path);
    filesystem::remove(
        filesystem::temp_directory_path() / "flush_basic_000001.sst"
    );
}
TEST(KeyValueStoreTest, FlushPreservesTombstones) {
    auto wal_path = create_test_wal("flush_tombstone");

    KeyValueStore store(wal_path);

    store.set("name", "Manas");
    store.remove("name");

    store.flush_memtable();

    EXPECT_FALSE(store.exists("name"));

    filesystem::remove(wal_path);
    filesystem::remove(
        filesystem::temp_directory_path() / "flush_tombstone_000001.sst"
    );
}
TEST(KeyValueStoreTest, ReadsFlushedDataAfterRestart) {
    auto wal_path = create_test_wal("flush_restart");

    {
        KeyValueStore store(wal_path);

        store.set("name", "Manas");
        store.flush_memtable();
    }

    {
        KeyValueStore store(wal_path);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Manas");
    }

    filesystem::remove(wal_path);
    filesystem::remove(
        filesystem::temp_directory_path() / "flush_restart_000001.sst"
    );
}


TEST(KeyValueStoreTest, FlushCheckpointsWAL) {
    auto wal_path = create_test_wal("flush_checkpoint");

    KeyValueStore store(wal_path);

    store.set("name", "Manas");
    store.set("city", "Chennai");

    store.flush_memtable();

    EXPECT_EQ(filesystem::file_size(wal_path), 0);

    filesystem::remove(wal_path);
    filesystem::remove(
        filesystem::temp_directory_path() /
        "flush_checkpoint_000001.sst"
    );
}


TEST(KeyValueStoreTest, CheckpointPreservesDataAfterRestart) {
    auto wal_path = create_test_wal("checkpoint_restart");

    {
        KeyValueStore store(wal_path);

        store.set("name", "Manas");
        store.set("city", "Chennai");

        store.flush_memtable();
    }

    {
        KeyValueStore store(wal_path);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Manas");

        EXPECT_TRUE(store.get("city", value));
        EXPECT_EQ(value, "Chennai");
    }

    filesystem::remove(wal_path);
    filesystem::remove(
        filesystem::temp_directory_path() /
        "checkpoint_restart_000001.sst"
    );
}

TEST(KeyValueStoreTest, AutomaticallyFlushesWhenMemTableLimitReached) {
    auto wal_path = create_test_wal("auto_flush");

    {
        // Set MemTable limit to 10 bytes
        KeyValueStore store(wal_path, 20);

        store.set("name", "Manas");

        // 4 + 5 = 9 bytes
        EXPECT_EQ(store.get_memtable_size(), 9);

        store.set("city", "Chennai");

        // The limit should trigger an automatic flush.
        EXPECT_EQ(store.get_memtable_size(), 0);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Manas");

        EXPECT_TRUE(store.get("city", value));
        EXPECT_EQ(value, "Chennai");
    }

    // Verify that the WAL was checkpointed.
    EXPECT_EQ(filesystem::file_size(wal_path), 0);

    // Clean up
    filesystem::remove(wal_path);
    filesystem::remove(
        filesystem::temp_directory_path() /
        "auto_flush_000001.sst"
    );
}

TEST(KeyValueStoreTest, HandlesMultipleAutomaticFlushes) {
    auto wal_path = create_test_wal("multiple_auto_flush");

    {
        // Small limit to trigger frequent flushes.
        KeyValueStore store(wal_path, 20);

        // First automatic flush: 9 + 9 = 18 bytes.
        store.set("name", "Manas");
        store.set("city", "Chennai");

        EXPECT_EQ(store.get_memtable_size(), 0);

        // Second automatic flush.
        store.set("name", "Charlie");
        store.set("city", "Bangalore");

        EXPECT_EQ(store.get_memtable_size(), 0);

        // Third automatic flush.
        store.set("language", "Cpp");
        store.set("country", "India");

        EXPECT_EQ(store.get_memtable_size(), 0);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Charlie");

        EXPECT_TRUE(store.get("city", value));
        EXPECT_EQ(value, "Bangalore");

        EXPECT_TRUE(store.get("language", value));
        EXPECT_EQ(value, "Cpp");

        EXPECT_TRUE(store.get("country", value));
        EXPECT_EQ(value, "India");
    }

    // Verify all three SSTables were created.
    EXPECT_TRUE(filesystem::exists(
        filesystem::temp_directory_path() /
        "multiple_auto_flush_000001.sst"
    ));

    EXPECT_TRUE(filesystem::exists(
        filesystem::temp_directory_path() /
        "multiple_auto_flush_000002.sst"
    ));

    EXPECT_TRUE(filesystem::exists(
        filesystem::temp_directory_path() /
        "multiple_auto_flush_000003.sst"
    ));

    // Cleanup
    filesystem::remove(wal_path);

    for (int i = 1; i <= 3; i++) {
        string filename =
            "multiple_auto_flush_00000" + to_string(i) + ".sst";

        filesystem::remove(
            filesystem::temp_directory_path() / filename
        );
    }
}

TEST(KeyValueStoreTest, RecoversAfterMultipleAutomaticFlushes) {
    auto wal_path = create_test_wal("auto_flush_recovery");

    {
        KeyValueStore store(wal_path, 20);

        // First automatic flush
        store.set("name", "Manas");
        store.set("city", "Chennai");

        // Second automatic flush, updating existing keys
        store.set("name", "Charlie");
        store.set("city", "Bangalore");

        // Third automatic flush
        store.set("language", "Cpp");
        store.set("country", "India");
    }

    // Simulate database restart
    {
        KeyValueStore store(wal_path, 20);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Charlie");

        EXPECT_TRUE(store.get("city", value));
        EXPECT_EQ(value, "Bangalore");

        EXPECT_TRUE(store.get("language", value));
        EXPECT_EQ(value, "Cpp");

        EXPECT_TRUE(store.get("country", value));
        EXPECT_EQ(value, "India");

        EXPECT_EQ(store.get_memtable_size(), 0);
    }

    // Cleanup
    filesystem::remove(wal_path);

    for (int i = 1; i <= 3; i++) {
        string filename =
            "auto_flush_recovery_00000" + to_string(i) + ".sst";

        filesystem::remove(
            filesystem::temp_directory_path() / filename
        );
    }
}


TEST(KeyValueStoreTest, AutomaticallyFlushesOversizedRecord) {
    auto wal_path = create_test_wal("oversized_record");

    {
        KeyValueStore store(wal_path, 10);

        store.set("username", "ManasAgrawal");

        EXPECT_EQ(store.get_memtable_size(), 0);

        string value;

        EXPECT_TRUE(store.get("username", value));
        EXPECT_EQ(value, "ManasAgrawal");
    }

    // Verify that the SSTable was created.
    EXPECT_TRUE(filesystem::exists(
        filesystem::temp_directory_path() /
        "oversized_record_000001.sst"
    ));

    // Verify WAL checkpointing.
    EXPECT_EQ(filesystem::file_size(wal_path), 0);

    filesystem::remove(wal_path);
    filesystem::remove(
        filesystem::temp_directory_path() /
        "oversized_record_000001.sst"
    );
}

TEST(KeyValueStoreTest, UpdatesExistingKeyWithoutDoubleCountingSize) {
    auto wal_path = create_test_wal("update_near_limit");

    {
        KeyValueStore store(wal_path, 20);

        // Initial size: 4 + 5 = 9 bytes
        store.set("name", "Manas");

        EXPECT_EQ(store.get_memtable_size(), 9);

        // Updated size: 4 + 7 = 11 bytes
        // Previous value must not be counted.
        store.set("name", "Charlie");

        EXPECT_EQ(store.get_memtable_size(), 11);

        // Add another record: 4 + 5 = 9 bytes.
        // Total: 11 + 9 = 20 bytes.
        // This should trigger automatic flushing.
        store.set("city", "Delhi");

        EXPECT_EQ(store.get_memtable_size(), 0);

        // Verify the latest values.
        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Charlie");

        EXPECT_TRUE(store.get("city", value));
        EXPECT_EQ(value, "Delhi");
    }

    // Verify automatic SSTable creation.
    EXPECT_TRUE(filesystem::exists(
        filesystem::temp_directory_path() /
        "update_near_limit_000001.sst"
    ));

    // Verify WAL checkpointing.
    EXPECT_EQ(filesystem::file_size(wal_path), 0);

    // Cleanup.
    filesystem::remove(wal_path);

    filesystem::remove(
        filesystem::temp_directory_path() /
        "update_near_limit_000001.sst"
    );
}

TEST(KeyValueStoreTest, HandlesDeletionsBeforeAutomaticFlush) {
    auto wal_path = create_test_wal("delete_before_auto_flush");

    {
        KeyValueStore store(wal_path, 20);

        // Insert two records: 9 + 9 = 18 bytes.
        store.set("name", "Manas");
        store.set("city", "Delhi");

        EXPECT_EQ(store.get_memtable_size(), 18);

        // Delete name: size becomes 9 bytes.
        ASSERT_TRUE(store.remove("name"));

        EXPECT_EQ(store.get_memtable_size(), 9);
        EXPECT_FALSE(store.exists("name"));

        // country (7) + IN (2) = 9 bytes.
        // Total becomes 18 bytes.
        store.set("country", "IN");

        EXPECT_EQ(store.get_memtable_size(), 18);

        // x (1) + y (1) = 2 bytes.
        // Total becomes 20, triggering automatic flush.
        store.set("x", "y");

        EXPECT_EQ(store.get_memtable_size(), 0);

        // Verify the deleted key remains deleted after flushing.
        EXPECT_FALSE(store.exists("name"));

        string value;

        EXPECT_TRUE(store.get("city", value));
        EXPECT_EQ(value, "Delhi");

        EXPECT_TRUE(store.get("country", value));
        EXPECT_EQ(value, "IN");

        EXPECT_TRUE(store.get("x", value));
        EXPECT_EQ(value, "y");
    }

    EXPECT_TRUE(filesystem::exists(
        filesystem::temp_directory_path() /
        "delete_before_auto_flush_000001.sst"
    ));

    EXPECT_EQ(filesystem::file_size(wal_path), 0);

    filesystem::remove(wal_path);

    filesystem::remove(
        filesystem::temp_directory_path() /
        "delete_before_auto_flush_000001.sst"
    );
}

TEST(KeyValueStoreTest, ZeroByteLimitFlushesEveryWrite) {
    auto wal_path = create_test_wal("zero_byte_limit");

    {
        KeyValueStore store(wal_path, 0);

        // First write should immediately flush.
        store.set("name", "Manas");

        EXPECT_EQ(store.get_memtable_size(), 0);

        string value;

        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Manas");

        // Second write should create another SSTable.
        store.set("city", "Chennai");

        EXPECT_EQ(store.get_memtable_size(), 0);

        EXPECT_TRUE(store.get("city", value));
        EXPECT_EQ(value, "Chennai");

        // Verify the first value is still accessible.
        EXPECT_TRUE(store.get("name", value));
        EXPECT_EQ(value, "Manas");
    }

    // Both writes should have produced separate SSTables.
    EXPECT_TRUE(filesystem::exists(
        filesystem::temp_directory_path() /
        "zero_byte_limit_000001.sst"
    ));

    EXPECT_TRUE(filesystem::exists(
        filesystem::temp_directory_path() /
        "zero_byte_limit_000002.sst"
    ));

    // WAL should be checkpointed after each flush.
    EXPECT_EQ(filesystem::file_size(wal_path), 0);

    // Cleanup.
    filesystem::remove(wal_path);

    filesystem::remove(
        filesystem::temp_directory_path() /
        "zero_byte_limit_000001.sst"
    );

    filesystem::remove(
        filesystem::temp_directory_path() /
        "zero_byte_limit_000002.sst"
    );
}
