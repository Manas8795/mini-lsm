cmake_minimum_required(VERSION 3.20)

project(mini_lsm
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(mini_lsm
    src/main.cpp
)

target_include_directories(mini_lsm
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(mini_lsm PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()
