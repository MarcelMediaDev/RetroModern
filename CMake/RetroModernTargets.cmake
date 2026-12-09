# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        CMake/RetroModernTargets.cmake
#  Description: Defines rm_set_target_defaults(), the shared compiler settings (C++23, warnings as errors,
#               exhaustive enum switches, include paths) applied to every first-party target, and
#               rm_configure_executable(), the extra setup every engine executable needs.
# ======================================================================================================================

include_guard(GLOBAL)

# Applies the shared compile settings required for every first-party target.
function(rm_set_target_defaults target)
    target_compile_features(${target} PUBLIC cxx_std_23)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)

    target_compile_options(${target} PRIVATE
        /W4
        /WX
        /permissive-
        /utf-8
        /Zc:__cplusplus
        /Zc:preprocessor
        /external:anglebrackets
        /external:W0
        /we4062) # enumerator not handled in switch: keeps enum switches exhaustive

    target_compile_definitions(${target} PRIVATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN)

    get_target_property(targetType ${target} TYPE)
    if(targetType STREQUAL "EXECUTABLE")
        target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}")
    else()
        target_include_directories(${target} PUBLIC "${PROJECT_SOURCE_DIR}")
    endif()
endfunction()

# Prepares an executable that runs the engine: shared settings, discrete-GPU selection exports, and the engine
# shaders copied beside the executable on every build. The copy is its own always-run target so that editing only
# a shader still updates the deployed copy (a POST_BUILD step would only run when the executable relinks). The old
# copy is deleted first so removed or renamed shaders cannot linger.
function(rm_configure_executable target)
    rm_set_target_defaults(${target})
    target_sources(${target} PRIVATE "${PROJECT_SOURCE_DIR}/Engine/Platform/Windows/DiscreteGpuSelection.cpp")
    add_custom_target(${target}_shaders
        COMMAND ${CMAKE_COMMAND} -E rm -rf "$<TARGET_FILE_DIR:${target}>/Shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${RM_ENGINE_SHADER_DIR}" "$<TARGET_FILE_DIR:${target}>/Shaders"
        COMMENT "Copying engine shaders for ${target}"
        VERBATIM)
    add_dependencies(${target} ${target}_shaders)
endfunction()
