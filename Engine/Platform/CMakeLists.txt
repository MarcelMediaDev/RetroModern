# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Platform/CMakeLists.txt
#  Description: Builds the rm_platform static library (windowing, OpenGL context, OS events). The Input module
#               adds its sources to the same library.
# ======================================================================================================================

add_library(rm_platform STATIC)
add_library(RetroModern::Platform ALIAS rm_platform)

target_sources(rm_platform PRIVATE
    Platform.h
    Platform.cpp
    Window.h
    Window.cpp)

rm_set_target_defaults(rm_platform)

target_link_libraries(rm_platform
    PUBLIC
        RetroModern::Core
        glm::glm
    PRIVATE
        SDL3::SDL3)
