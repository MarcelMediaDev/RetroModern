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
    WorldScreens.h
    WorldScreens.cpp
    ScreenMovie.cpp
    ScreenMovie.h
    PixelFont.cpp
    UiBuilder.h
    UiBuilder.cpp
    UiFont.h
    UiText.h
    UiText.cpp)

target_link_libraries(rm_engine PRIVATE RmlUi::Core)
