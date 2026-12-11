# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Core/CMakeLists.txt
#  Description: Builds the rm_core static library and enables assertions in non-Release configurations.
# ======================================================================================================================

add_library(rm_core STATIC)
add_library(RetroModern::Core ALIAS rm_core)

target_sources(rm_core PRIVATE
    Assert.h
    Assert.cpp
    Base64.h
    Base64.cpp
    FileLogSink.h
    FileLogSink.cpp
    FileSystem.h
    FileSystem.cpp
    FrameClock.h
    FrameClock.cpp
    Guid.h
    Guid.cpp
    Log.h
    Log.cpp
    Result.h
    Result.cpp)

rm_set_target_defaults(rm_core)

target_compile_definitions(rm_core PUBLIC
    $<$<NOT:$<CONFIG:Release>>:RM_ENABLE_ASSERTS=1>)
