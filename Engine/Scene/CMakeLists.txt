# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Scene/CMakeLists.txt
#  Description: Adds the scene and GameObject sources to the rm_engine library.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    Components.h
    Components.cpp
    GameObject.h
    GameObject.cpp
    Scene.h
    Scene.cpp)
