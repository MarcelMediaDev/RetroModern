// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Common/Object.glsl
//  Description: Per-draw uniform block (model and normal matrices). Must match ObjectUniforms in
//               Backend/OpenGL/GLRenderer.cpp.
// =====================================================================================================================

layout(std140, binding = RM_UBO_OBJECT) uniform ObjectData
{
    mat4 uModel;
    mat4 uNormalMatrix; // inverse-transpose of the model matrix's upper 3x3, stored as mat4 for std140
#ifdef RM_TEX_GROUND_MASK
    vec4 uGroundMask; // XZ origin, inverse extent and temporal blend
#endif
};
