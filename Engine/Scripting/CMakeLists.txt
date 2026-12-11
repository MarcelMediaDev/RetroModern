# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-11
#  File:        Engine/Scripting/CMakeLists.txt
#  Description: Adds the scripting module to the rm_engine library. Lua and sol2 stay private to this module.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    ScriptApi.h
    ScriptApi.cpp
    ScriptEvents.h
    ScriptEvents.cpp
    ScriptGameplayApi.cpp
    ScriptSpawnApi.cpp
    ScriptInfo.h
    ScriptSandbox.h
    ScriptSandbox.cpp
    ScriptWorld.h
    ScriptWorld.cpp
    VisualGraph.h
    VisualGraphCompiler.h
    VisualGraphCompiler.cpp
    VisualGraphNodes.h
    VisualGraphNodes.cpp)

target_link_libraries(rm_engine PRIVATE rm_dep_lua sol2::sol2)
