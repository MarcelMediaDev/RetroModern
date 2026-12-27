# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/Renderer/CMakeLists.txt
#  Description: Builds the rm_renderer static library: the public renderer API and its OpenGL 4.5 backend.
# ======================================================================================================================

add_library(rm_renderer STATIC)
add_library(RetroModern::Renderer ALIAS rm_renderer)

target_sources(rm_renderer PRIVATE
    Camera.h
    Camera.cpp
    DocumentRenderer.h
    Primitives.h
    Primitives.cpp
    Renderer.h
    RenderPresets.h
    RenderPresets.cpp
    RenderTypes.h
    RetroColor.h
    RetroColor.cpp
    ShaderBindings.h
    ShadowFitting.h
    ShadowFitting.cpp
    Sky.h
    Sky.cpp
    UpscaleLayout.h
    UpscaleLayout.cpp
    Backend/OpenGL/GLFrameTimer.h
    Backend/OpenGL/GLFrameTimer.cpp
    Backend/OpenGL/GLDocumentRenderer.h
    Backend/OpenGL/GLDocumentRenderer.cpp
    Backend/OpenGL/GLObjects.h
    Backend/OpenGL/GLObjects.cpp
    Backend/OpenGL/GLRenderer.cpp
    Backend/OpenGL/GLShaderCompiler.h
    Backend/OpenGL/GLShaderCompiler.cpp
    Backend/OpenGL/GLShadowMaps.h
    Backend/OpenGL/GLShadowMaps.cpp
    Backend/OpenGL/GLUiPass.h
    Backend/OpenGL/GLUiPass.cpp)

rm_set_target_defaults(rm_renderer)

target_link_libraries(rm_renderer
    PUBLIC
        RetroModern::Core
        glm::glm
    PRIVATE
        RmlUi::Core
        glad::glad)

set(RM_ENGINE_SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Shaders" CACHE INTERNAL "Engine shader source directory")
