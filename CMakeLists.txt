cmake_minimum_required(VERSION 3.16)
project(MiniC LANGUAGES CXX)

add_executable(minic src/main.cpp)
target_compile_features(minic PRIVATE cxx_std_20)

option(BUILD_TESTING "Build the MiniC tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
