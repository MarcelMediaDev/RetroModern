# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-11
#  File:        Engine/UI/CMakeLists.txt
#  Description: Adds the interface module (layout, fonts, text and the buttons' mouse handling) to the rm_engine
#               library.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    PixelFont.cpp
    UiBuilder.h
    UiBuilder.cpp
    UiFont.h
    UiText.h
    UiText.cpp)