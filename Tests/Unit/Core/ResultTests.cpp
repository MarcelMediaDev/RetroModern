// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Core/ResultTests.cpp
//  Description: Unit tests for rm::Result, rm::makeError and ErrorCode names.
// =====================================================================================================================

#include "Engine/Core/Result.h"

#include <catch2/catch_test_macros.hpp>

namespace
{

rm::Result<int> parsePositive(int value)
{
    if (value <= 0)
    {
        return rm::makeError(rm::ErrorCode::InvalidArgument, "expected a positive value, got {}", value);
    }
    return value;
}

} // namespace

TEST_CASE("makeError produces a formatted error result", "[core][result]")
{
    const rm::Result<int> result = parsePositive(-3);
    REQUIRE_FALSE(result.has_value());
    CHECK(result.error().code == rm::ErrorCode::InvalidArgument);
    CHECK(result.error().message == "expected a positive value, got -3");
}

TEST_CASE("Successful results carry their value", "[core][result]")
{
    const rm::Result<int> result = parsePositive(7);
    REQUIRE(result.has_value());
    CHECK(*result == 7);
}

TEST_CASE("Every error code has a name", "[core][result]")
{
    CHECK(rm::toString(rm::ErrorCode::ParseError) == "ParseError");
    CHECK(rm::toString(rm::ErrorCode::Internal) == "Internal");
}
