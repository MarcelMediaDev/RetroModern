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
    Application/RuntimeMonitor.h
    Application/RuntimeMonitor.cpp
    Application/RuntimeProfile.h
    Application/RuntimeProfile.cpp
    Application/RuntimeApplication.h
    Application/RuntimeApplication.cpp)

rm_configure_executable(RetroModernRuntime)

option(RM_RUNTIME_LAPTOP_DEFAULTS "Default to fine triangle filtering in the player" OFF)
if(RM_RUNTIME_LAPTOP_DEFAULTS)
    target_compile_definitions(RetroModernRuntime PRIVATE RM_RUNTIME_LAPTOP_DEFAULTS=1)
endif()

target_link_libraries(RetroModernRuntime PRIVATE RetroModern::Engine)
