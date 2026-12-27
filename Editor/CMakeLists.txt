# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Editor/CMakeLists.txt
#  Description: Builds RetroModernEditor.exe with the editor UI libraries (Dear ImGui, ImGuizmo, imgui-node-editor).
# ======================================================================================================================

add_executable(RetroModernEditor)

target_sources(RetroModernEditor PRIVATE
    Application/Main.cpp
    Application/EditorApplication.h
    Application/EditorApplication.cpp
    Application/EditorContext.h
    Application/PlayMode.h
    Application/PlayMode.cpp
    Assets/AssetCatalog.h
    Assets/AssetCatalog.cpp
    Assets/PaletteThumbnails.h
    Assets/PaletteThumbnails.cpp
    Assets/Thumbnails.h
    Assets/Thumbnails.cpp
    Commands/Command.h
    Commands/CommandGroup.h
    Commands/CommandGroup.cpp
    Commands/CommandHistory.h
    Commands/CommandHistory.cpp
    Commands/GeometryCommands.h
    Commands/GeometryCommands.cpp
    Commands/MaterialCommands.h
    Commands/MaterialCommands.cpp
    Commands/TerrainCommands.h
    Commands/TerrainCommands.cpp
    Commands/SceneCommands.h
    Commands/SceneCommands.cpp
    Diagnostics/LogBuffer.h
    Diagnostics/LogBuffer.cpp
    Inspector/InspectorDrawers.h
    Inspector/InspectorDrawers.cpp
    Inspector/InspectorRules.h
    Inspector/InspectorRules.cpp
    Inspector/ScriptDrawer.h
    Inspector/ScriptDrawer.cpp
    Inspector/PropertyEditor.h
    Inspector/PropertyEditor.cpp
    Panels/AssetBrowserPanel.h
    Panels/AssetBrowserPanel.cpp
    Panels/ConsolePanel.h
    Panels/ConsolePanel.cpp
    Panels/DiagnosticsPanel.h
    Panels/DiagnosticsPanel.cpp
    Panels/EditorPanel.h
    Panels/GraphCanvas.h
    Panels/GraphCanvas.cpp
    Panels/GraphPanel.h
    Panels/GraphPanel.cpp
    Panels/GameViewPanel.h
    Panels/GameViewPanel.cpp
    Panels/HierarchyPanel.h
    Panels/HierarchyPanel.cpp
    Panels/ShapesPanel.h
    Panels/ShapesPanel.cpp
    Panels/InspectorPanel.h
    Panels/InspectorPanel.cpp
    Panels/PanelRegistry.h
    Panels/PanelRegistry.cpp
    Panels/ViewFrame.h
    Panels/ViewFrame.cpp
    Panels/ToolSettingsPanel.h
    Panels/ToolSettingsPanel.cpp
    Panels/ViewportPanel.h
    Panels/ViewportPanel.cpp
    Project/Project.h
    Project/Project.cpp
    Project/RecentProjects.h
    Project/RecentProjects.cpp
    Scene/ObjectFactory.h
    Scene/ObjectFactory.cpp
    Scene/Arrange.h
    Scene/Arrange.cpp
    Scene/Duplicate.h
    Scene/Duplicate.cpp
    Scene/GeometryAssets.h
    Scene/GeometryAssets.cpp
    Scene/MaterialAssets.h
    Scene/MaterialAssets.cpp
    Scene/MaterialAssign.h
    Scene/MaterialAssign.cpp
    Scene/ModelObjects.h
    Scene/ModelObjects.cpp
    Scene/Selection.h
    Scene/Selection.cpp
    Application/EditorPreferences.h
    Application/EditorPreferences.cpp
    Tools/FaceTool.h
    Tools/FaceTool.cpp
    Tools/BrushTool.h
    Tools/BrushTool.cpp
    Tools/PathTool.h
    Tools/PathTool.cpp
    Tools/TerrainTool.h
    Tools/TerrainTool.cpp
    Tools/RepeatTool.h
    Tools/RepeatTool.cpp
    Tools/PlaceSettings.h
    Tools/PlaceTool.h
    Tools/PlaceTool.cpp
    Tools/ResizeTool.h
    Tools/ResizeTool.cpp
    Tools/ToolManager.h
    Tools/ToolManager.cpp
    Tools/TransformTools.h
    Tools/TransformTools.cpp
    Tools/ViewportTool.h
    Viewport/CameraMarker.h
    Viewport/CameraMarker.cpp
    Viewport/EditorCamera.h
    Viewport/EditorCamera.cpp
    Viewport/Gizmo.h
    Viewport/Gizmo.cpp
    Viewport/Overlay.h
    Viewport/Overlay.cpp
    Viewport/Picking.h
    Viewport/Picking.cpp
    UI/Dockspace.h
    UI/Dockspace.cpp
    UI/ImGuiLayer.h
    UI/ImGuiLayer.cpp
    UI/Theme.h
    UI/Theme.cpp
    UI/Widgets.h
    UI/Widgets.cpp
    UI/WelcomeScreen.h
    UI/WelcomeScreen.cpp
    UI/Workspaces.h
    UI/Workspaces.cpp)

rm_configure_executable(RetroModernEditor)
add_dependencies(RetroModernEditor RetroModernRuntime)

target_link_libraries(RetroModernEditor PRIVATE RetroModern::Engine imgui::imgui imguizmo::imguizmo
    unofficial::imgui-node-editor::imgui-node-editor)
