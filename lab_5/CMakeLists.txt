cmake_minimum_required(VERSION 3.20)
project(lab5_variant20 CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_ASAN "Build with AddressSanitizer" ON)

if(MSVC)
    set(LAB_WARNINGS /W4)
else()
    set(LAB_WARNINGS -Wall -Wextra -Wpedantic)
endif()

if(ENABLE_ASAN)
    if(MSVC)
        add_compile_options(/fsanitize=address)
    else()
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
endif()

add_library(warehouse_tree STATIC
    src/warehouse_item.cpp
    src/search_tree.cpp
    src/criterion.cpp
    src/selection.cpp
)
target_include_directories(warehouse_tree PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(warehouse_tree PRIVATE ${LAB_WARNINGS})

add_executable(lab_5 src/main.cpp)
target_link_libraries(lab_5 PRIVATE warehouse_tree)
target_compile_options(lab_5 PRIVATE ${LAB_WARNINGS})

include(FetchContent)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(test_warehouse_item tests/test_warehouse_item.cpp)
target_link_libraries(test_warehouse_item PRIVATE warehouse_tree GTest::gtest_main)
target_compile_options(test_warehouse_item PRIVATE ${LAB_WARNINGS})

add_executable(test_search_tree tests/test_search_tree.cpp)
target_link_libraries(test_search_tree PRIVATE warehouse_tree GTest::gtest_main)
target_compile_options(test_search_tree PRIVATE ${LAB_WARNINGS})

include(GoogleTest)
gtest_add_tests(TARGET test_warehouse_item SOURCES tests/test_warehouse_item.cpp)
gtest_add_tests(TARGET test_search_tree SOURCES tests/test_search_tree.cpp)
