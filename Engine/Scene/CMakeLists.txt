# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Scene/CMakeLists.txt
#  Description: Adds the scene and GameObject sources to the rm_engine library.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    AudioComponents.h
    InteractionComponents.h
    ComponentRegistry.h
    ComponentRegistry.cpp
    Components.h
    Components.cpp
    GameObject.h
    GameObject.cpp
    GeometryConversion.h
    GeometryConversion.cpp
    GeometrySystem.h
    GeometrySystem.cpp
    PhysicsComponents.h
    PlayerComponents.h
    PrefabLibrary.h
    PrefabLibrary.cpp
    RenderComponents.h
    Scene.h
    Scene.cpp
    SceneEnvironment.h
    SceneRenderer.h
    SceneRenderer.cpp
    SceneTypes.cpp
    ScriptComponents.h
    TypeInfo.h
    TypeInfo.cpp
    UiComponents.h
    WorldComponents.h)
