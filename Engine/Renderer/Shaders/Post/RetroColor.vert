// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Post/RetroColor.vert
//  Description: Screen-covering triangle, generated from gl_VertexID, for the retro colour pass.
// =====================================================================================================================

#version 450 core

const vec2 kCorners[3] = vec2[](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));

void main()
{
    gl_Position = vec4(kCorners[gl_VertexID], 0.0, 1.0);
}
