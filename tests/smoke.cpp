#include <catch2/catch_test_macros.hpp>

TEST_CASE("The test target uses C++20 or newer")
{
    REQUIRE(__cplusplus >= 202002L);
}
