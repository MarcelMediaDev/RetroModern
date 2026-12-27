# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        CMake/RetroModernDependencies.cmake
#  Description: Finds every third-party package from the vcpkg manifest and creates interface targets
#               for libraries that do not export one (Lua, stb, miniaudio).
# ======================================================================================================================

include_guard(GLOBAL)

# Every third-party library comes from the vcpkg manifest (vcpkg.json). Link each one PRIVATE to the
# single module that owns it; see .cursor/rules/architecture.mdc.

find_package(SDL3 CONFIG REQUIRED)
find_package(RmlUi CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(EnTT CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(imguizmo CONFIG REQUIRED)
find_package(unofficial-imgui-node-editor CONFIG REQUIRED)
find_package(Jolt CONFIG REQUIRED)
find_package(sol2 CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(fastgltf CONFIG REQUIRED)
find_package(tinyobjloader CONFIG REQUIRED)
find_package(Lua REQUIRED)
find_package(Stb REQUIRED)
find_path(MINIAUDIO_INCLUDE_DIR miniaudio.h REQUIRED)

if(RM_BUILD_TESTS)
    find_package(Catch2 3 CONFIG REQUIRED)
endif()

# Interface targets for libraries that do not export a CMake target.
add_library(rm_dep_lua INTERFACE)
target_include_directories(rm_dep_lua SYSTEM INTERFACE "${LUA_INCLUDE_DIR}")
target_link_libraries(rm_dep_lua INTERFACE ${LUA_LIBRARIES})

add_library(rm_dep_stb INTERFACE)
target_include_directories(rm_dep_stb SYSTEM INTERFACE "${Stb_INCLUDE_DIR}")

add_library(rm_dep_miniaudio INTERFACE)
target_include_directories(rm_dep_miniaudio SYSTEM INTERFACE "${MINIAUDIO_INCLUDE_DIR}")
