cmake_minimum_required(VERSION 3.16)
project(MiniC LANGUAGES CXX)

add_executable(minic main.cpp)
target_compile_features(minic PRIVATE cxx_std_20)
