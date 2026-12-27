// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-09
//  File:        Engine/Assets/ResourceRegistry.h
//  Description: Maps the GUIDs that scenes and assets refer to onto the renderer's mesh, material and texture
//               handles, and keeps a CPU copy of each mesh's triangles for picking.
// =====================================================================================================================

#pragma once

#include "Engine/Assets/FontFace.h"
#include "Engine/Audio/AudioDecoder.h"
#include "Engine/Core/Guid.h"
#include "Engine/Core/Result.h"
#include "Engine/Renderer/RenderTypes.h"

#include <glm/vec3.hpp>

#include <cstdint>
#include <filesystem>
#include <unordered_map>
#include <vector>

namespace rm
{

// The triangles of a registered mesh in its own space, without normals, UVs or colours.
struct MeshGeometry
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> screenUvs; // retained on small meshes for world-space pointer picking
    std::vector<uint32_t> indices; // triangle list
    // Bounding box of the positions; both zero for an empty mesh.
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
    uint64_t revision = 0; // different every time a mesh is registered, so a reimported mesh is told apart
};

// An imported sound: where to read it from and what it is.
struct SoundResource
{
    std::filesystem::path file;
    AudioInfo info;
};

// An imported font: the bytes of its file.
struct FontResource
{
    FontData data;
};

// Scenes refer to meshes, materials, textures, sounds and fonts by GUID; this turns them into renderer handles (and
// sound files). Built-in resources are added by registerBuiltinResources(), project assets by the AssetDatabase.
class ResourceRegistry
{
public:
    // Fail if the GUID is nil or already registered, or the handle is invalid. `data` is the mesh the handle was
    // created from; its positions and indices are kept (see findMeshGeometry).
    [[nodiscard]] Result<void> addMesh(const Guid& id, MeshHandle mesh, const MeshData& data);
    [[nodiscard]] Result<void> addMaterial(const Guid& id, MaterialHandle material);
    [[nodiscard]] Result<void> addTexture(const Guid& id, TextureHandle texture);

    // Registers the sound under the GUID, replacing what was registered there (a sound imported again).
    void setSound(const Guid& id, SoundResource sound);
    // Registers the font under the GUID, replacing what was registered there (a font imported again).
    void setFont(const Guid& id, FontResource font);

    // Forgets whatever is registered under the GUID. The renderer resource itself stays allocated.
    void remove(const Guid& id);

    // Invalid handles when nothing is registered under the GUID.
    [[nodiscard]] MeshHandle findMesh(const Guid& id) const;
    [[nodiscard]] MaterialHandle findMaterial(const Guid& id) const;
    [[nodiscard]] TextureHandle findTexture(const Guid& id) const;
    // Null when no mesh is registered under the GUID.
    [[nodiscard]] const MeshGeometry* findMeshGeometry(const Guid& id) const;
    // Null when no sound is registered under the GUID.
    [[nodiscard]] const SoundResource* findSound(const Guid& id) const;
    // Null when no font is registered under the GUID.
    [[nodiscard]] const FontResource* findFont(const Guid& id) const;

private:
    struct MeshEntry
    {
        MeshHandle handle;
        MeshGeometry geometry;
    };

    std::unordered_map<Guid, MeshEntry> m_meshes;
    std::unordered_map<Guid, MaterialHandle> m_materials;
    std::unordered_map<Guid, TextureHandle> m_textures;
    std::unordered_map<Guid, SoundResource> m_sounds;
    std::unordered_map<Guid, FontResource> m_fonts;
    uint64_t m_meshRevisions = 0;
};

} // namespace rm
