# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Editor/CMakeLists.txt
#  Description: Builds RetroModernEditor.exe. Editor UI libraries (Dear ImGui, ImGuizmo) are linked here from
#               Phase 5 onwards.
# ======================================================================================================================

add_executable(RetroModernEditor)

target_sources(RetroModernEditor PRIVATE
    Application/Main.cpp
    Application/EditorApplication.h
    Application/EditorApplication.cpp
    Panels/EditorPanel.h
    Panels/PanelRegistry.h
    Panels/PanelRegistry.cpp
    Panels/ViewportPanel.h
    Panels/ViewportPanel.cpp
    Viewport/EditorCamera.h
    Viewport/EditorCamera.cpp
    UI/Dockspace.h
    UI/Dockspace.cpp
    UI/ImGuiLayer.h
    UI/ImGuiLayer.cpp
    UI/Theme.h
    UI/Theme.cpp)

rm_configure_executable(RetroModernEditor)

target_link_libraries(RetroModernEditor PRIVATE RetroModern::Engine imgui::imgui)
