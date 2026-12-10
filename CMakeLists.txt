cmake_minimum_required(VERSION 3.20)

project(mini_lsm
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable sanitizers" ON)

if(ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )

    add_link_options(
        -fsanitize=address,undefined
    )
endif()

enable_testing()

find_package(GTest REQUIRED)

add_executable(mini_lsm
    src/main.cpp
    src/key_value_store.cpp
    src/write_ahead_log.cpp
    src/sstable.cpp
)

target_include_directories(mini_lsm
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_options(mini_lsm PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_executable(mini_lsm_tests
    tests/test_main.cpp
    tests/test_key_value_store.cpp
    src/key_value_store.cpp
    src/write_ahead_log.cpp
    src/sstable.cpp
)
target_include_directories(mini_lsm_tests
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(mini_lsm_tests
    PRIVATE
        GTest::gtest_main
)

target_compile_options(mini_lsm_tests PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

include(GoogleTest)

gtest_discover_tests(mini_lsm_tests)
