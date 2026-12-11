# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-11
#  File:        Engine/Physics/CMakeLists.txt
#  Description: Adds the physics module to the rm_engine library. Jolt stays private to this module.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    CharacterControllers.h
    CharacterControllers.cpp
    PhysicsWorld.h
    PhysicsWorld.cpp)

target_link_libraries(rm_engine PRIVATE Jolt::Jolt)
