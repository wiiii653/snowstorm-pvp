#include "snowstorm/core/Movement.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <limits>

TEST_CASE("Neutral and analog movement retain their magnitude", "[movement]")
{
    const auto neutral = snowstorm::clampMovement({});
    REQUIRE(neutral.x == 0.0F);
    REQUIRE(neutral.y == 0.0F);
    const auto analog = snowstorm::clampMovement({-0.25F, 0.5F});
    REQUIRE(analog.x == -0.25F);
    REQUIRE(analog.y == 0.5F);
}

TEST_CASE("Diagonal movement cannot exceed straight movement speed", "[movement]")
{
    const auto straight = snowstorm::clampMovement({1.0F, 0.0F});
    const auto diagonal = snowstorm::clampMovement({-1.0F, 1.0F});
    REQUIRE(std::hypot(diagonal.x, diagonal.y) == Catch::Approx(straight.x));
    REQUIRE(diagonal.x == Catch::Approx(-diagonal.y));
}

TEST_CASE("Non-finite movement is neutralized", "[movement]")
{
    for (const auto invalid : {std::numeric_limits<float>::infinity(),
                              -std::numeric_limits<float>::infinity(),
                              std::numeric_limits<float>::quiet_NaN()})
    {
        const auto x = snowstorm::clampMovement({invalid, 1.0F});
        const auto y = snowstorm::clampMovement({1.0F, invalid});
        REQUIRE(x.x == 0.0F);
        REQUIRE(x.y == 0.0F);
        REQUIRE(y.x == 0.0F);
        REQUIRE(y.y == 0.0F);
    }
}

TEST_CASE("Extreme finite movement normalizes without overflow", "[movement]")
{
    const auto result = snowstorm::clampMovement(
        {std::numeric_limits<float>::max(), std::numeric_limits<float>::max()});
    REQUIRE(std::hypot(result.x, result.y) == Catch::Approx(1.0F));
    REQUIRE(result.x > 0.0F);
    REQUIRE(result.x == result.y);
}
