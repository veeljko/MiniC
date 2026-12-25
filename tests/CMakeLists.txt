find_package(Catch2 3 CONFIG REQUIRED)

add_executable(minic_tests smoke.cpp lexer.cpp parser.cpp)
target_compile_features(minic_tests PRIVATE cxx_std_20)
target_link_libraries(minic_tests PRIVATE minic_parser Catch2::Catch2WithMain)

include(Catch)
catch_discover_tests(minic_tests)
