# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Tests/CMakeLists.txt
#  Description: Builds the rm_tests Catch2 executable, registers its tests with CTest and adds the
#               include-boundary checks.
# ======================================================================================================================

include(Catch)

add_executable(rm_tests)

target_sources(rm_tests PRIVATE
    TestUtilities.h
    ${PROJECT_SOURCE_DIR}/Runtime/Application/RuntimeMonitor.cpp
    ${PROJECT_SOURCE_DIR}/Runtime/Application/RuntimeProfile.cpp
    Unit/RuntimeProfileTests.cpp
    Unit/Application/HotReloadTests.cpp
    Unit/Application/SurfaceScaleTests.cpp
    Unit/Assets/AssetDatabaseTests.cpp
    Unit/Assets/AudioImporterTests.cpp
    Unit/Assets/FontTests.cpp
    Unit/Assets/ModelImporterTests.cpp
    Unit/Audio/AudioWorldTests.cpp
    Unit/Core/FileTests.cpp
    Unit/Core/FrameClockTests.cpp
    Unit/Core/GuidTests.cpp
    Unit/Core/LogTests.cpp
    Unit/Core/ResultTests.cpp
    Unit/Editor/AssetCatalogTests.cpp
    Unit/Editor/CameraMarkerTests.cpp
    Unit/Editor/CommandTests.cpp
    Unit/Editor/EditableMeshTests.cpp
    Unit/Editor/EditorCameraTests.cpp
    Unit/Editor/EditorPreferencesTests.cpp
    Unit/Editor/GizmoTests.cpp
    Unit/Editor/InspectorTests.cpp
    Unit/Editor/LogBufferTests.cpp
    Unit/Editor/ModelObjectsTests.cpp
    Unit/Editor/ObjectFactoryTests.cpp
    Unit/Editor/PickingTests.cpp
    Unit/Editor/PlayModeTests.cpp
    Unit/Editor/ProjectTests.cpp
    Unit/Editor/SelectionTests.cpp
    Unit/Editor/ToolManagerTests.cpp
    Unit/Gameplay/InteractionTests.cpp
    Unit/Gameplay/PlayerControllersTests.cpp
    Showcase/ShowcaseAssets.cpp
    Showcase/ShowcaseHud.cpp
    Showcase/ShowcaseModels.cpp
    Showcase/ShowcasePlayTests.cpp
    Showcase/ShowcaseSounds.cpp
    Showcase/ShowcaseAudio.cpp
    Showcase/ShowcaseGraphs.cpp
    Showcase/ShowcaseLights.cpp
    Showcase/ShowcasePhysics.cpp
    Showcase/ShowcaseScripting.cpp
    Showcase/ShowcaseShapes.cpp
    Showcase/ShowcaseVisual.cpp
    Showcase/ShowcaseTests.cpp
    Showcase/ShowcaseWorld.cpp
    Unit/Scripting/ScriptGameplayTests.cpp
    Unit/Scripting/ScriptSceneTests.cpp
    Unit/Scripting/ScriptWorldTests.cpp
    Unit/Scripting/VisualGraphTests.cpp
    Unit/Geometry/GeometryTests.cpp
    Unit/Input/InputMapTests.cpp
    Unit/Input/InputNamesTests.cpp
    Unit/Input/InputStateTests.cpp
    Unit/Input/SdlInputTranslationTests.cpp
    Unit/Physics/PhysicsWorldTests.cpp
    Unit/Renderer/CameraTests.cpp
    Unit/Renderer/PrimitivesTests.cpp
    Unit/Renderer/RenderPresetsTests.cpp
    Unit/Renderer/RetroColorTests.cpp
    Unit/Renderer/ShaderPreprocessTests.cpp
    Unit/Renderer/ShadowFittingTests.cpp
    Unit/Renderer/SkyTests.cpp
    Unit/Renderer/UpscaleLayoutTests.cpp
    Unit/Scene/ComponentRegistryTests.cpp
    Unit/Scene/PrefabTests.cpp
    Unit/Scene/SceneRendererTests.cpp
    Unit/Scene/SceneTests.cpp
    Unit/Scene/WorldComponentTests.cpp
    Unit/Serialization/AssetMetaSerializerTests.cpp
    Unit/Serialization/GeometrySerializerTests.cpp
    Unit/Serialization/MaterialSerializerTests.cpp
    Unit/Serialization/PrefabSerializerTests.cpp
    Unit/Serialization/ProjectSerializerTests.cpp
    Unit/Serialization/SceneSerializerTests.cpp
    Unit/UI/UiBuilderTests.cpp
    Unit/UI/ScreenMovieTests.cpp
    Unit/UI/UiTextTests.cpp
    Renderer/RendererGpuTests.cpp
    Dependencies/ThirdPartyImplementations.cpp
    Dependencies/ThirdPartySmokeTests.cpp)

# Editor logic that does not draw UI is compiled into the tests directly (the editor itself is an executable).
target_sources(rm_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/Editor/Application/EditorPreferences.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Application/PlayMode.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Assets/AssetCatalog.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Assets/Thumbnails.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Commands/CommandGroup.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Commands/CommandHistory.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Commands/GeometryCommands.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Commands/SceneCommands.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Diagnostics/LogBuffer.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Inspector/InspectorRules.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Project/Project.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Project/RecentProjects.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Scene/Arrange.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Scene/Duplicate.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Scene/GeometryAssets.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Scene/ModelObjects.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Scene/ObjectFactory.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Scene/Selection.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Tools/ToolManager.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Tools/TransformTools.cpp
    ${PROJECT_SOURCE_DIR}/Editor/UI/Theme.cpp
    ${PROJECT_SOURCE_DIR}/Editor/UI/Widgets.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Viewport/CameraMarker.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Viewport/EditorCamera.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Viewport/Gizmo.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Viewport/Overlay.cpp
    ${PROJECT_SOURCE_DIR}/Editor/Viewport/Picking.cpp)

rm_set_target_defaults(rm_tests)

target_compile_definitions(rm_tests PRIVATE
    RM_TEST_SHADER_DIR="${RM_ENGINE_SHADER_DIR}"
    RM_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Data"
    RM_SANDBOX_PROJECT_DIR="${PROJECT_SOURCE_DIR}/Projects/Sandbox"
    RM_SHOWCASE_PROJECT_DIR="${PROJECT_SOURCE_DIR}/Projects/Showcase")

target_link_libraries(rm_tests PRIVATE
    RetroModern::Engine
    RmlUi::Core
    Catch2::Catch2WithMain
    SDL3::SDL3
    glad::glad
    glm::glm
    EnTT::EnTT
    imgui::imgui
    imguizmo::imguizmo
    Jolt::Jolt
    rm_dep_lua
    sol2::sol2
    nlohmann_json::nlohmann_json
    rm_dep_stb
    rm_dep_miniaudio
    fastgltf::fastgltf
    tinyobjloader::tinyobjloader)

catch_discover_tests(rm_tests DISCOVERY_MODE PRE_TEST)

find_package(Python3 COMPONENTS Interpreter REQUIRED)

add_test(NAME IncludeBoundaries
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/Tools/check_includes.py" --root "${PROJECT_SOURCE_DIR}")
add_test(NAME IncludeBoundariesSelfTest
    COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/Tools/check_includes.py" --self-test)
