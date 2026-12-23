# MiniC

MiniC is a programming language project written in C++20. The initial executable prints `Hello, World!`.

## Tested on Windows

- CMake 4.5.2
- GCC (g++) 13.1.0
- Ninja 1.13.2

## Build and run

Open PowerShell in the project directory with CMake, g++ and Ninja on PATH.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake --build build
.\build\minic.exe
```
