# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Runtime/CMakeLists.txt
#  Description: Builds RetroModernRuntime.exe, the standalone player. Links engine libraries only, never editor code.
# ======================================================================================================================

add_executable(RetroModernRuntime)

target_sources(RetroModernRuntime PRIVATE
    Application/Main.cpp
    Application/ProjectPlayer.cpp
    Application/ProjectPlayer.h
    Application/RuntimeApplication.h
    Application/RuntimeApplication.cpp)

rm_configure_executable(RetroModernRuntime)

target_link_libraries(RetroModernRuntime PRIVATE RetroModern::Engine)
