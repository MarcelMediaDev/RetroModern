# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Assets/CMakeLists.txt
#  Description: Adds the resource registry, built-in resources, importers and the asset database to the rm_engine
#               library. stb_image, tinyobjloader and fastgltf stay private to this module.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    AssetDatabase.h
    AssetDatabase.cpp
    AssetImporter.h
    AssetImporter.cpp
    AssetMeta.h
    AudioImporter.h
    AudioImporter.cpp
    BuiltinResources.h
    BuiltinResources.cpp
    GltfImporter.h
    GltfImporter.cpp
    ImporterRegistry.h
    ImporterRegistry.cpp
    ObjImporter.h
    ObjImporter.cpp
    ResourceRegistry.h
    ResourceRegistry.cpp
    TextureImporter.h
    TextureImporter.cpp)

target_link_libraries(rm_engine PRIVATE rm_dep_stb tinyobjloader::tinyobjloader fastgltf::fastgltf)
