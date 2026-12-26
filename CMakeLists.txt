cmake_minimum_required(VERSION 3.16)

project(SmartStore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(smartstore_core src/SmartStore.cpp)

target_include_directories(
    smartstore_core PUBLIC src
)

option(BUILD_GUI "Build Windows GUI" ON)

if(BUILD_GUI)

    add_executable(SmartStore WIN32
        src/main.cpp
    )

    target_link_libraries(SmartStore
        PRIVATE
        smartstore_core
        user32
        gdi32
        comctl32
    )

endif()

enable_testing()

add_executable(dsa_tests tests/test_dsa.cpp)

target_link_libraries(dsa_tests PRIVATE smartstore_core)

add_test(NAME DSA_Workflow COMMAND dsa_tests)