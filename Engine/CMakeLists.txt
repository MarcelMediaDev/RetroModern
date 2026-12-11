# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Engine/CMakeLists.txt
#  Description: Defines the engine libraries in dependency order: rm_core, rm_platform (Platform + Input),
#               rm_renderer and rm_engine. Runtime modules add their sources to rm_engine from their own folders.
# ======================================================================================================================

add_subdirectory(Core)
add_subdirectory(Platform)
add_subdirectory(Input)
add_subdirectory(Renderer)

add_library(rm_engine STATIC)
add_library(RetroModern::Engine ALIAS rm_engine)
rm_set_target_defaults(rm_engine)
target_link_libraries(rm_engine PUBLIC
    RetroModern::Core
    RetroModern::Platform
    RetroModern::Renderer
    EnTT::EnTT)

add_subdirectory(Application)
add_subdirectory(Assets)
add_subdirectory(Audio)
add_subdirectory(Gameplay)
add_subdirectory(Geometry)
add_subdirectory(Physics)
add_subdirectory(Scene)
add_subdirectory(Scripting)
add_subdirectory(Serialization)
add_subdirectory(UI)
