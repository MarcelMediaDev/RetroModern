# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        CMakeLists.txt
#  Description: Root build script. Bootstraps the vcpkg toolchain, declares the project and adds the engine,
#               runtime, editor and test subdirectories.
# ======================================================================================================================

cmake_minimum_required(VERSION 3.28)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    if(NOT DEFINED ENV{VCPKG_ROOT})
        message(FATAL_ERROR
            "VCPKG_ROOT is not set. Configure from a Visual Studio Developer prompt "
            "(\"x64 Native Tools Command Prompt for VS 2022\"), which provides the bundled vcpkg, "
            "or set VCPKG_ROOT to a vcpkg checkout.")
    endif()
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "vcpkg toolchain")
endif()

project(RetroModern VERSION 0.1.0 LANGUAGES C CXX)

if(NOT MSVC)
    message(FATAL_ERROR "RetroModern currently supports only the MSVC compiler on Windows.")
endif()

option(RM_BUILD_TESTS "Build the RetroModern test suite" ON)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/CMake")
include(RetroModernTargets)
include(RetroModernDependencies)

add_subdirectory(Engine)
add_subdirectory(Runtime)
add_subdirectory(Editor)

if(RM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif()
