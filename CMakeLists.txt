cmake_minimum_required(VERSION 4.3)
project(lab3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(lab3 main.cpp)
add_executable(lab3_benchmark benchmark.cpp)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT TARGET GTest::gtest_main)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.17.0
            URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(lab3_tests tests/QuickSortTest.cpp)
    target_include_directories(lab3_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(lab3_tests PRIVATE GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(lab3_tests)
endif()
