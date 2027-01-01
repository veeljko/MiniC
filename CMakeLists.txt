cmake_minimum_required(VERSION 3.16)
project(MiniC LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_package(magic_enum CONFIG REQUIRED)

add_library(minic_lexer STATIC
    src/lexer/lexer.cpp
    src/lexer/token/token.cpp
    src/lexer/consume/consume.cpp
)
target_compile_features(minic_lexer PUBLIC cxx_std_20)
target_include_directories(minic_lexer PUBLIC src)
target_link_libraries(minic_lexer PRIVATE magic_enum::magic_enum)
target_compile_definitions(minic_lexer PRIVATE MINIC_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src")

add_library(minic_parser STATIC src/parser/parser.cpp src/parser/ast/ast_printer.cpp)
target_link_libraries(minic_parser PUBLIC minic_lexer)
target_compile_definitions(minic_parser PRIVATE MINIC_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src")

add_library(minic_analysis STATIC
    src/analysis/name_resolver/name_resolver.cpp
    src/analysis/auto_resolver/auto_resolver.cpp
    src/analysis/function_resolver/function_resolver.cpp
    src/analysis/type_rules.cpp
    src/analysis/type_resolver/type_resolver.cpp
)
target_link_libraries(minic_analysis PUBLIC minic_parser)

add_executable(minic src/main.cpp)
# GCC 13 na Windows-u: bez ovoga -O3 pokvari throw; u main.cpp
target_compile_options(minic PRIVATE -fno-reorder-blocks-and-partition)
target_compile_definitions(minic PRIVATE MINIC_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(minic PRIVATE minic_analysis)

option(BUILD_TESTING "Build the MiniC tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
