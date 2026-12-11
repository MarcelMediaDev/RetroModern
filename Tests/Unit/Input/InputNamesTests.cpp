// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-11
//  File:        Tests/Unit/Input/InputNamesTests.cpp
//  Description: Unit tests for the key and mouse button names.
// =====================================================================================================================

#include "Engine/Input/InputNames.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("Keys are found by name, ignoring case", "[input]")
{
    CHECK(rm::keyFromName("W") == rm::Key::W);
    CHECK(rm::keyFromName("w") == rm::Key::W);
    CHECK(rm::keyFromName("Space") == rm::Key::Space);
    CHECK(rm::keyFromName("LEFTSHIFT") == rm::Key::LeftShift);
    CHECK(rm::keyFromName("rightalt") == rm::Key::RightAlt);
    CHECK(rm::keyFromName("Num0") == rm::Key::Num0);
    CHECK(rm::keyFromName("F12") == rm::Key::F12);
    CHECK(rm::keyFromName("Escape") == rm::Key::Escape);
    CHECK(rm::keyFromName("PageDown") == rm::Key::PageDown);
    CHECK(rm::keyFromName("Up") == rm::Key::Up);
    CHECK(rm::keyFromName("Z") == rm::Key::Z);
}

TEST_CASE("Other text is not a key", "[input]")
{
    CHECK_FALSE(rm::keyFromName(""));
    CHECK_FALSE(rm::keyFromName("Unknown"));
    CHECK_FALSE(rm::keyFromName("Spacebar"));
    CHECK_FALSE(rm::keyFromName("WW"));
    CHECK_FALSE(rm::keyFromName("Left Shift"));
}

TEST_CASE("Mouse buttons are found by name, ignoring case", "[input]")
{
    CHECK(rm::mouseButtonFromName("Left") == rm::MouseButton::Left);
    CHECK(rm::mouseButtonFromName("right") == rm::MouseButton::Right);
    CHECK(rm::mouseButtonFromName("MIDDLE") == rm::MouseButton::Middle);
    CHECK(rm::mouseButtonFromName("x1") == rm::MouseButton::X1);
    CHECK(rm::mouseButtonFromName("X2") == rm::MouseButton::X2);
    CHECK_FALSE(rm::mouseButtonFromName("Fourth"));
    CHECK_FALSE(rm::mouseButtonFromName(""));
}
