# MiniC

MiniC is a compiler project for a small C-like language, written in C++20.

## Requirements

Run the commands below in PowerShell from the repository root. Make sure
`g++`, `cmake` and `ninja` are on your PATH. Building the tests also requires
`conan`, which downloads Catch2 for you.

| Tool | Version tested on Windows x64 | Purpose |
| --- | --- | --- |
| GCC (MinGW-w64) | 13.1.0 | Compile C++20 code |
| CMake | 4.5.2 | Configure the build and run tests with CTest |
| Ninja | 1.13.2 | Build the executable and tests |
| Conan | 2.36.0 | Install dependencies |
| Catch2 | 3.8.1 | Define and run test cases |

## Build and run

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake --build build
.\build\minic.exe
```

After editing the source, repeat the last two commands.

## Run the tests

The following setup uses your default Conan profile. If it targets MSVC or
another compiler, add `-pr:a ./mingw.profile` to the first command to use
the bundled Windows x64 profile for GCC 13, C++20 and Ninja.

```powershell
conan install . -of build/deps --build=missing
cmake -S . -B build/tests -G Ninja --toolchain build/deps/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
```

Build the test executable and run CTest after each change.

```powershell
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```
