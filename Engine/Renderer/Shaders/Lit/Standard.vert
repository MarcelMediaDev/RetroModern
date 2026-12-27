// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Renderer/Shaders/Lit/Standard.vert
//  Description: Transforms vertices (with the retro vertex snapping and precision) and forwards world position,
//               normal, perspective-correct and affine texture coordinates and vertex colour. In
//               per-vertex lighting mode it also computes the light arriving at the vertex (shadows are applied
//               per pixel).
// =====================================================================================================================

#version 450 core

#include "Common/SurfaceVertex.glsl"
