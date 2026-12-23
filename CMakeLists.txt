cmake_minimum_required(VERSION 3.16)
project(MiniC LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(minic src/main.cpp src/lexer/lexer.cpp src/lexer/token/token.cpp src/lexer/consume/consume.cpp)
target_compile_features(minic PRIVATE cxx_std_20)

option(BUILD_TESTING "Build the MiniC tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
