# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Assets/CMakeLists.txt
#  Description: Adds the resource registry and built-in resources to the rm_engine library.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    BuiltinResources.h
    BuiltinResources.cpp
    ResourceRegistry.h
    ResourceRegistry.cpp)
