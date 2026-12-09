// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Tests/Unit/Core/GuidTests.cpp
//  Description: Unit tests for rm::Guid: validity, uniqueness, string format, round-trips and malformed input.
// =====================================================================================================================

#include "Engine/Core/Guid.h"

#include <catch2/catch_test_macros.hpp>

#include <unordered_set>

TEST_CASE("Default-constructed GUID is nil and invalid", "[core][guid]")
{
    const rm::Guid guid;
    CHECK_FALSE(guid.isValid());
    CHECK(guid.toString() == "00000000000000000000000000000000");
}

TEST_CASE("Generated GUIDs are valid and unique", "[core][guid]")
{
    std::unordered_set<rm::Guid> seen;
    for (int i = 0; i < 10000; ++i)
    {
        const rm::Guid guid = rm::Guid::generate();
        REQUIRE(guid.isValid());
        REQUIRE(seen.insert(guid).second);
    }
}

TEST_CASE("GUID string is 32 lowercase hex characters", "[core][guid]")
{
    const rm::Guid guid(0x0123456789abcdefULL, 0xfedcba9876543210ULL);
    CHECK(guid.toString() == "0123456789abcdeffedcba9876543210");
}

TEST_CASE("GUID survives a string round-trip", "[core][guid]")
{
    const rm::Guid original = rm::Guid::generate();
    const rm::Result<rm::Guid> parsed = rm::Guid::parse(original.toString());
    REQUIRE(parsed.has_value());
    CHECK(*parsed == original);
}

TEST_CASE("GUID parsing accepts uppercase hex", "[core][guid]")
{
    const rm::Result<rm::Guid> parsed = rm::Guid::parse("0123456789ABCDEFFEDCBA9876543210");
    REQUIRE(parsed.has_value());
    CHECK(*parsed == rm::Guid(0x0123456789abcdefULL, 0xfedcba9876543210ULL));
}

TEST_CASE("GUID parsing rejects malformed input", "[core][guid]")
{
    SECTION("too short")
    {
        const auto parsed = rm::Guid::parse("0123");
        REQUIRE_FALSE(parsed.has_value());
        CHECK(parsed.error().code == rm::ErrorCode::ParseError);
    }
    SECTION("non-hex character")
    {
        const auto parsed = rm::Guid::parse("0123456789abcdeffedcba987654321g");
        REQUIRE_FALSE(parsed.has_value());
        CHECK(parsed.error().code == rm::ErrorCode::ParseError);
    }
    SECTION("hyphenated UUID form")
    {
        CHECK_FALSE(rm::Guid::parse("01234567-89ab-cdef-fedc-ba9876543210").has_value());
    }
}
