# MiniC

MiniC is a programming language project written in C++20.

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

## Tests

These commands use your default Conan profile for 64-bit MinGW GCC 13, Ninja and C++20.
Install Conan 2 (tested with 2.36.0) and make sure the conan command is on PATH.
Run these commands from the repository root to build Catch2 3.8.1 and run the tests.

```powershell
conan install . -of build/deps --build=missing
cmake -S . -B build/tests -G Ninja --toolchain build/deps/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```

After editing a test, repeat the last two commands.
To use the bundled Windows profile, add `-pr:a ./mingw.profile` to the Conan command.
