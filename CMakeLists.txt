cmake_minimum_required(VERSION 3.16)
project(MiniC LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(minic_lexer STATIC
    src/lexer/lexer.cpp
    src/lexer/token/token.cpp
    src/lexer/consume/consume.cpp
)
target_compile_features(minic_lexer PUBLIC cxx_std_20)
target_include_directories(minic_lexer PUBLIC src)

add_executable(minic src/main.cpp)
target_link_libraries(minic PRIVATE minic_lexer)

option(BUILD_TESTING "Build the MiniC tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
