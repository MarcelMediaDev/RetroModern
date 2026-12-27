# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Application/CMakeLists.txt
#  Description: Adds the shared application lifecycle sources to the rm_engine library.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    HotReload.h
    Application.h
    Application.cpp
    GuestWorld.h
    GuestWorld.cpp
    ProjectWorld.h
    ProjectWorld.cpp
    RuntimeWork.h
    SurfaceScale.h
    ShowcaseScene.h
    ShowcaseScene.cpp)

# Debug/Dev builds read shaders from the source tree so edits hot reload without a build.
target_compile_definitions(rm_engine PRIVATE
    "$<$<NOT:$<CONFIG:Release>>:RM_SHADER_SOURCE_DIR=\"${RM_ENGINE_SHADER_DIR}\">")
