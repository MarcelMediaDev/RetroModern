// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/DebugView.glsl
//  Description: Debug view uniform block. Must match DebugUniforms and the DebugView values in
//               Backend/OpenGL/GLRenderer.cpp.
// =====================================================================================================================

const int kDebugViewWireframe = 1;
const int kDebugViewNormals = 2;
const int kDebugViewUvs = 3;
const int kDebugViewDepth = 4;
const int kDebugViewLightingOnly = 5;
const int kDebugViewShadows = 6;

layout(std140, binding = RM_UBO_DEBUG) uniform DebugData
{
    int uDebugView;
};
