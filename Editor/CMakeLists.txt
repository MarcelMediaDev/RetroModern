# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Editor/CMakeLists.txt
#  Description: Builds RetroModernEditor.exe with the editor UI libraries (Dear ImGui, ImGuizmo).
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
    Assets/Thumbnails.h
    Assets/Thumbnails.cpp
    Commands/Command.h
    Commands/CommandGroup.h
    Commands/CommandGroup.cpp
    Commands/CommandHistory.h
    Commands/CommandHistory.cpp
    Commands/SceneCommands.h
    Commands/SceneCommands.cpp
    Diagnostics/LogBuffer.h
    Diagnostics/LogBuffer.cpp
    Inspector/InspectorDrawers.h
    Inspector/InspectorDrawers.cpp
    Inspector/InspectorRules.h
    Inspector/InspectorRules.cpp
    Inspector/PropertyEditor.h
    Inspector/PropertyEditor.cpp
    Panels/AssetBrowserPanel.h
    Panels/AssetBrowserPanel.cpp
    Panels/ConsolePanel.h
    Panels/ConsolePanel.cpp
    Panels/DiagnosticsPanel.h
    Panels/DiagnosticsPanel.cpp
    Panels/EditorPanel.h
    Panels/GameViewPanel.h
    Panels/GameViewPanel.cpp
    Panels/HierarchyPanel.h
    Panels/HierarchyPanel.cpp
    Panels/InspectorPanel.h
    Panels/InspectorPanel.cpp
    Panels/PanelRegistry.h
    Panels/PanelRegistry.cpp
    Panels/ViewFrame.h
    Panels/ViewFrame.cpp
    Panels/ViewportPanel.h
    Panels/ViewportPanel.cpp
    Project/Project.h
    Project/Project.cpp
    Project/RecentProjects.h
    Project/RecentProjects.cpp
    Scene/ObjectFactory.h
    Scene/ObjectFactory.cpp
    Scene/Duplicate.h
    Scene/Duplicate.cpp
    Scene/ModelObjects.h
    Scene/ModelObjects.cpp
    Scene/Selection.h
    Scene/Selection.cpp
    Viewport/CameraMarker.h
    Viewport/CameraMarker.cpp
    Viewport/EditorCamera.h
    Viewport/EditorCamera.cpp
    Viewport/Gizmo.h
    Viewport/Gizmo.cpp
    Viewport/Picking.h
    Viewport/Picking.cpp
    UI/Dockspace.h
    UI/Dockspace.cpp
    UI/ImGuiLayer.h
    UI/ImGuiLayer.cpp
    UI/Theme.h
    UI/Theme.cpp
    UI/WelcomeScreen.h
    UI/WelcomeScreen.cpp
    UI/Workspaces.h
    UI/Workspaces.cpp)

rm_configure_executable(RetroModernEditor)

target_link_libraries(RetroModernEditor PRIVATE RetroModern::Engine imgui::imgui imguizmo::imguizmo)
