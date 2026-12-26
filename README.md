# MiniC

MiniC is a compiler project for a small C-like language, written in C++20.

## Requirements

Run the commands below in PowerShell from the repository root. Make sure
`g++`, `cmake`, `ninja` and `conan` are on your PATH. Conan installs
magic_enum for the lexer and Catch2 for the tests.

| Tool | Version tested on Windows x64 | Purpose |
| --- | --- | --- |
| GCC (MinGW-w64) | 13.1.0 | Compile C++20 code |
| CMake | 4.5.2 | Configure the build and run tests with CTest |
| Ninja | 1.13.2 | Build the executable and tests |
| Conan | 2.36.0 | Install dependencies |
| magic_enum | 0.9.7 | Print enum names |
| Catch2 | 3.8.1 | Define and run test cases |

## Build and run

```powershell
conan install . -of build/deps -pr:a ./mingw.profile --build=missing
cmake -S . -B build -G Ninja --toolchain build/deps/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\minic.exe examples/example1.mc
```

The executable reads standard input or a file supplied as its only argument
(`.\build\minic.exe program.mc`). The lexer writes tokens to `src/out/lexer_output.txt`.
A successful parse replaces `src/out/ast_output.txt`.
Semantic analysis writes scopes, function signatures, type checks and any semantic
error to `src/out/analysis_output.txt`. Run `.\build\minic.exe examples/example2.mc`
to see variable shadowing and function overloading. Errors also go to standard error.

## Run the tests

The bundled MinGW profile targets GCC 13, C++20 and Ninja on Windows x64.

```powershell
conan install . -of build/deps -pr:a ./mingw.profile --build=missing
cmake -S . -B build/tests -G Ninja --toolchain build/deps/conan_toolchain.cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
```

Build the test executable and run CTest after each change.

```powershell
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```
