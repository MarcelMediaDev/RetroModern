# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Serialization/CMakeLists.txt
#  Description: Adds scene and project serialization to the rm_engine library. nlohmann/json stays private to this
#               module.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    AssetMetaSerializer.h
    AssetMetaSerializer.cpp
    BinaryArray.h
    GeometrySerializer.h
    GeometrySerializer.cpp
    DeveloperBridge.h
    DeveloperBridge.cpp
    JsonDocument.h
    JsonDocument.cpp
    MaterialSerializer.h
    MaterialSerializer.cpp
    ProjectSerializer.h
    ProjectSerializer.cpp
    SceneSerializer.h
    SceneSerializer.cpp
    TerrainSerializer.h
    TerrainSerializer.cpp
    VisualGraphSerializer.h
    VisualGraphSerializer.cpp)

target_link_libraries(rm_engine PRIVATE nlohmann_json::nlohmann_json)
