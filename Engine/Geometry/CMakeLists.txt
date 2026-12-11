# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-10
#  File:        Engine/Geometry/CMakeLists.txt
#  Description: Adds the geometry module (polygon meshes, shape generators, triangulation) to the rm_engine library.
#               It depends only on Engine/Core and GLM, never on the renderer or scenes.
# ======================================================================================================================

target_sources(rm_engine PRIVATE
    Brush.h
    Brush.cpp
    ContentKey.h
    ContentKey.cpp
    FaceOps.h
    FaceOps.cpp
    Heightfield.h
    Heightfield.cpp
    GeometryLibrary.h
    GeometryLibrary.cpp
    Path.h
    Path.cpp
    PolyMesh.h
    PolyMesh.cpp
    Shapes.h
    Shapes.cpp
    Subdivide.h
    Subdivide.cpp
    TerrainLibrary.h
    TerrainLibrary.cpp
    Sweep.h
    Sweep.cpp
    Triangulate.h
    Triangulate.cpp
    Validate.h
    Validate.cpp)
