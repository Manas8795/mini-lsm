#include <gtest/gtest.h>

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
