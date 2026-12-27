// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/UI/WorldScreens.cpp
//  Description: Scene-local RML, retained screen materials and pointer picking on curved displays.
// =====================================================================================================================

#include "Engine/UI/WorldScreens.h"

#include "Engine/Assets/ResourceRegistry.h"
#include "Engine/Assets/TextureImporter.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/UI/ScreenMovie.h"
#include "Engine/Core/Log.h"
#include "Engine/Renderer/DocumentRenderer.h"
#include "Engine/Renderer/Renderer.h"

#include <RmlUi/Core.h>
#if defined(RM_ENABLE_ASSERTS)
#include <RmlUi/Core/BaseXMLParser.h>
#include <RmlUi/Core/FontEngineInterface.h>
#include <RmlUi/Core/StreamMemory.h>
#endif
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/intersect.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <format>
#include <functional>
#include <map>

namespace rm
{
namespace
{
namespace fs = std::filesystem;

bool safePath(std::string_view name)
{
    if (name.empty() || name.size() > 240 ||
        name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_./- ") !=
            std::string_view::npos ||
        name.front() == '/')
        return false;
    for (const auto& part : fs::path(name))
        if (part == "..")
            return false;
    return true;
}

class LocalFiles final : public Rml::FileInterface
{
public:
    fs::path root;
    // Mounted only for the duration of guest document work. Preserve separate
    // RmlUi cache keys and never fall back to opening files in the parent.
    LocalFiles* mounted = nullptr;
    std::string prefix;
#if defined(RM_ENABLE_ASSERTS)
    // Keep fingerprints only. A separate reader used by reload checks never mutates this collection.
    std::map<std::string, std::optional<size_t>> sources;
    bool watching = false;
    bool missing = false;

    static bool tracked(std::string_view name)
    {
        return name.ends_with(".rml") || name.ends_with(".rcss") || name.ends_with(".css") || name.ends_with(".rmlt") ||
               name.ends_with(".tpl") || name.ends_with(".jpg") || name.ends_with(".jpeg") || name.ends_with(".png");
    }
#endif
    Rml::FileHandle Open(const Rml::String& name) override
    {
        if (mounted)
        {
            if (!name.starts_with(mounted->prefix))
                return 0;
            return mounted->Open(name.substr(mounted->prefix.size()));
        }
        if (!safePath(name))
            return 0;
        std::error_code ec;
#if defined(RM_ENABLE_ASSERTS)
        if (watching && tracked(name))
            sources.try_emplace(name, std::nullopt);
#endif
        const auto file = fs::canonical(root / name, ec);
        if (ec || !safePath(file.lexically_relative(root).generic_string()) || !fs::is_regular_file(file, ec) ||
            fs::file_size(file, ec) > 8 * 1024 * 1024 || ec)
        {
#if defined(RM_ENABLE_ASSERTS)
            if (watching && tracked(name))
                missing = true;
#endif
            return 0;
        }
        FILE* handle = nullptr;
#ifdef _WIN32
        _wfopen_s(&handle, file.c_str(), L"rb");
#else
        handle = std::fopen(file.c_str(), "rb");
#endif
#if defined(RM_ENABLE_ASSERTS)
        if (watching && tracked(name))
        {
            if (!handle)
                missing = true;
            else if (!sources.at(name))
            {
                const auto length = fs::file_size(file, ec);
                if (!ec && length <= 8 * 1024 * 1024)
                {
                    std::string bytes(static_cast<size_t>(length), '\0');
                    if (std::fread(bytes.data(), 1, bytes.size(), handle) == bytes.size())
                        sources.at(name) = std::hash<std::string>{}(bytes);
                    std::rewind(handle);
                }
            }
        }
#endif
        return reinterpret_cast<Rml::FileHandle>(handle);
    }
    void Close(Rml::FileHandle file) override { std::fclose(reinterpret_cast<FILE*>(file)); }
    size_t Read(void* buffer, size_t size, Rml::FileHandle file) override
    {
        return std::fread(buffer, 1, size, reinterpret_cast<FILE*>(file));
    }
    bool Seek(Rml::FileHandle file, long offset, int origin) override
    {
        return std::fseek(reinterpret_cast<FILE*>(file), offset, origin) == 0;
    }
    size_t Tell(Rml::FileHandle file) override
    {
        return static_cast<size_t>(std::ftell(reinterpret_cast<FILE*>(file)));
    }
};

struct FileScope
{
    LocalFiles& owner;
    LocalFiles* previous;

    FileScope(LocalFiles& files, LocalFiles* child)
        : owner(files), previous(files.mounted)
    {
        owner.mounted = child;
    }
    ~FileScope() { owner.mounted = previous; }
};

TextureData loadDocumentImage(std::string_view source)
{
    std::string bytes;
    if (!(source.ends_with(".png") || source.ends_with(".jpg") || source.ends_with(".jpeg")) ||
        !Rml::GetFileInterface()->LoadFile(std::string(source), bytes))
        return {};
    auto image = decodeImage(bytes, source, true, DocumentRenderer::kMaxDimension);
    if (!image)
    {
        RM_LOG_WARN("Screen", "{}", image.error().message);
        return {};
    }
    auto& rgba = image->pixels;
    const size_t stride = image->width * 4;
    for (size_t y = 0; y < image->height / 2; ++y)
        std::swap_ranges(rgba.data() + stride * y, rgba.data() + stride * (y + 1),
                         rgba.data() + stride * (image->height - 1 - y));
    for (size_t i = 0; i < rgba.size(); i += 4)
        for (size_t c = i; c < i + 3; ++c)
            rgba[c] = static_cast<uint8_t>((rgba[c] * rgba[i + 3] + 127) / 255);
    return std::move(*image);
}

class LocalSystem final : public Rml::SystemInterface
{
public:
#if defined(RM_ENABLE_ASSERTS)
    bool warned = false;
#endif
    bool LogMessage(Rml::Log::Type type, const Rml::String& message) override
    {
        if (type <= Rml::Log::LT_WARNING)
        {
#if defined(RM_ENABLE_ASSERTS)
            warned = true;
#endif
            RM_LOG_WARN("Screen", "{}", message);
        }
        return true;
    }
};

#if defined(RM_ENABLE_ASSERTS)
using SourceBank = std::map<std::string, std::string>;

class FragmentParser final : public Rml::BaseXMLParser
{
public:
    void HandleElementStart(const Rml::String& tag, const Rml::XMLAttributes&) override { tags.push_back(tag); }
    void HandleElementEnd(const Rml::String& tag) override
    {
        if (tags.empty() || tags.back() != tag)
            invalid = true;
        else
            tags.pop_back();
    }
    bool valid(const std::string& source)
    {
        const std::string wrapped = "<body>" + source + "</body>";
        Rml::StreamMemory stream(reinterpret_cast<const Rml::byte*>(wrapped.data()), wrapped.size());
        Parse(&stream);
        return !invalid && tags.empty();
    }

private:
    bool invalid = false;
    std::vector<std::string> tags;
};

bool fontFiles(LocalFiles& files, SourceBank& result)
{
    std::error_code ec;
    const auto directory = files.root / "Fonts";
    if (!fs::exists(directory, ec))
        return !ec;
    const auto canonical = fs::canonical(directory, ec);
    if (ec || !safePath(canonical.lexically_relative(files.root).generic_string()))
        return false;
    for (fs::directory_iterator it(directory, ec), end; !ec && it != end; it.increment(ec))
    {
        const auto& path = it->path();
        if (path.extension() != ".ttf" && path.extension() != ".otf")
            continue;
        const auto name = "Fonts/" + path.filename().string();
        std::string bytes;
        if (!files.LoadFile(name, bytes) || bytes.empty())
            return false;
        result.emplace(name, std::move(bytes));
    }
    return !ec;
}

// A nameless TrueType face can report a null family to RmlUi's default font engine.
// Require a bounded family record before asking FreeType to inspect the face.
bool hasFontFamily(std::string_view bytes)
{
    const auto word = [&](size_t pos) -> size_t
    {
        return (static_cast<uint8_t>(bytes[pos]) << 8) | static_cast<uint8_t>(bytes[pos + 1]);
    };
    const auto dword = [&](size_t pos) { return (word(pos) << 16) | word(pos + 2); };
    if (bytes.size() < 12 || word(4) > (bytes.size() - 12) / 16)
        return false;
    for (size_t i = 0; i < word(4); ++i)
    {
        const auto table = 12 + i * 16;
        if (bytes.substr(table, 4) != "name")
            continue;
        const auto offset = dword(table + 8);
        const auto length = dword(table + 12);
        if (length < 6 || offset + length > bytes.size() || word(offset + 2) > (length - 6) / 12)
            return false;
        for (size_t j = 0; j < word(offset + 2); ++j)
        {
            const auto entry = offset + 6 + j * 12;
            const auto id = word(entry + 6);
            const auto size = word(entry + 8);
            if ((id == 1 || id == 16) && size && word(offset + 4) + word(entry + 10) + size <= length)
                return true;
        }
    }
    return false;
}

bool registerFont(const std::string& bytes)
{
    if (!hasFontFamily(bytes))
        return false;
    return Rml::LoadFontFace(Rml::Span<const Rml::byte>(reinterpret_cast<const Rml::byte*>(bytes.data()), bytes.size()),
                             "", Rml::Style::FontStyle::Normal);
}

bool resetFonts(const SourceBank& fonts)
{
    // Provider registrations are immutable. No layout, rendering or Lua dispatch can intervene
    // before ReleaseFontResources invalidates handles and rebuilds text in every context.
    auto* engine = Rml::GetFontEngineInterface();
    engine->Shutdown();
    engine->Initialize();
    for (const auto& [name, bytes] : fonts)
    {
        if (!registerFont(bytes))
        {
            RM_LOG_ERROR("Screen", "Cannot register font {}", name);
            return false;
        }
    }
    return true;
}
#endif

struct Surface
{
    Guid id;
    std::string path;
    int w = 0, h = 0;
    std::string markup;
    struct Placement
    {
        std::string id;
        glm::vec2 offset;
        glm::vec2 scale;
    };
    std::vector<Placement> placements;
    std::string scrollId, revealId;
    float scrollTop = 0;
    Rml::Context* context = nullptr;
    Rml::Element* content = nullptr;
    bool pending = true, dirty = true, tried = false, held = false, showsView = false;
    MaterialHandle material;
    ScreenInput input;
    glm::mat4 world{1.f};
    Guid mesh;
    MeshGeometry shape;
    bool visible = false;
    double nextUpdate = 0.0;

    glm::ivec2 pick(const Camera& camera, glm::vec2 ndc, float aspect) const
    {
        if (!visible || shape.screenUvs.empty() || aspect <= 0)
            return {-1, -1};
        const auto inv = glm::inverse(camera.projectionMatrix(aspect) * camera.viewMatrix() * world);
        auto point = [&](float depth)
        {
            auto p = inv * glm::vec4(ndc, depth, 1.f);
            return glm::vec3(p) / p.w;
        };
        // Reverse Z uses near = 1 and far = 0.
        const auto origin = point(1.f);
        const auto direction = point(0.f) - origin;
        float closest = 1.f;
        glm::ivec2 pixel{-1, -1};
        const auto& idx = shape.indices;
        const auto& pos = shape.positions;
        for (size_t i = 0; i + 2 < idx.size(); i += 3)
        {
            auto a = idx[i], b = idx[i + 1], c = idx[i + 2];
            if (a >= pos.size() || b >= pos.size() || c >= pos.size())
                continue;
            glm::vec2 bc;
            float t;
            if (glm::intersectRayTriangle(origin, direction, pos[a], pos[b], pos[c], bc, t) && t >= 0.f && t < closest)
            {
                closest = t;
                const auto uv =
                    shape.screenUvs[a] * (1.f - bc.x - bc.y) + shape.screenUvs[b] * bc.x + shape.screenUvs[c] * bc.y;
                if (uv.x >= 0 && uv.y >= 0 && uv.x <= 1 && uv.y <= 1)
                    pixel = {std::min(w - 1, static_cast<int>(uv.x * w)),
                             std::min(h - 1, static_cast<int>((1.f - uv.y) * h))};
            }
        }
        return pixel;
    }
};
} // namespace

struct WorldScreens::State
{
    fs::path directory;
    LocalFiles files;
#if defined(RM_ENABLE_ASSERTS)
    SourceBank fonts;
    SourceBank fragments;
    uint32_t revision = 0;
#endif
    LocalSystem system;
    DocumentRenderer* target = nullptr;
    std::vector<Surface> surfaces;
    Camera view;
    Guid focused;
    std::optional<glm::vec2> viewPointer;
    std::unique_ptr<detail::ScreenMovie> movie;
    bool upload = false;
    inline static bool active = false; // One RmlUi host per process.
    State* parent = nullptr;
    State* child = nullptr;

    uint32_t slotFor(uint32_t index) const
    {
        return parent ? DocumentRenderer::kSlotCount - 1 - index : index;
    }
    bool failed = false;
    ~State()
    {
        if (parent)
        {
            for (auto& surface : surfaces)
                if (surface.context)
                    Rml::RemoveContext(surface.context->GetName());
            parent->child = nullptr;
            return;
        }
        if (target)
        {
            Rml::Shutdown();
            if (movie)
                target->updateVideo({});
            target->setImageLoader(nullptr);
            active = false;
        }
    }

    Surface* get(Guid object)
    {
        for (auto& s : surfaces)
            if (s.id == object)
                return &s;
        return nullptr;
    }
    bool start(DocumentRenderer& renderer)
    {
        std::error_code ec;
#if defined(RM_ENABLE_ASSERTS)
        files.watching = true;
#endif
        files.root = fs::canonical(directory, ec);
        if (ec)
            return false;
        if (parent)
        {
            if (parent->failed || (!parent->target && !parent->start(renderer)) || parent->target != &renderer)
                return false;
            target = parent->target;
            return true;
        }
        if (active)
            return false;
        Rml::SetSystemInterface(&system);
        Rml::SetFileInterface(&files);
        Rml::SetRenderInterface(&renderer.interface());
        if (!Rml::Initialise())
            return false;
        active = true;
        target = &renderer;
        renderer.setImageLoader(loadDocumentImage);
#if defined(RM_ENABLE_ASSERTS)
        if (!fontFiles(files, fonts))
            RM_LOG_WARN("Screen", "Could not read all interface fonts");
        std::erase_if(fonts,
                      [](const auto& pair)
                      {
                          if (registerFont(pair.second))
                              return false;
                          RM_LOG_WARN("Screen", "Could not load {}", pair.first);
                          return true;
                      });
#else
        for (fs::directory_iterator it(files.root / "Fonts", ec), end; !ec && it != end; it.increment(ec))
        {
            auto& file = it->path();
            if (file.extension() == ".ttf" || file.extension() == ".otf")
                Rml::LoadFontFace("Fonts/" + file.filename().string());
        }
#endif
        return true;
    }
};

WorldScreens::WorldScreens(const fs::path& root)
    : m_state(std::make_unique<State>())
{
    if (!root.empty())
        m_state->directory = root / "Interfaces";
}
WorldScreens::~WorldScreens() = default;

void WorldScreens::shareSession(WorldScreens& parent)
{
    auto& state = *m_state;
    if (state.parent)
        return;
    state.parent = parent.m_state.get();
    state.parent->child = &state;
    state.files.prefix = "_guest/" + state.directory.parent_path().filename().string() + "/";
    if (state.surfaces.size() + state.parent->surfaces.size() > DocumentRenderer::kSlotCount)
    {
        state.failed = true;
        RM_LOG_ERROR("Screen", "Guest documents exceed the available surface slots");
    }
}

bool WorldScreens::open(Guid object, std::string path, int width, int height)
{
    auto& state = *m_state;
    constexpr auto maximum = static_cast<int>(DocumentRenderer::kMaxDimension);
    if (state.directory.empty() || !object.isValid() || !safePath(path) || !path.ends_with(".rml") || width < 1 ||
        width > maximum || height < 1 || height > maximum)
        return false;
    if (auto* s = state.get(object))
        return s->path == path && s->w == width && s->h == height;
    const auto* peer = state.parent ? state.parent : state.child;
    if (state.surfaces.size() + (peer ? peer->surfaces.size() : 0) >= DocumentRenderer::kSlotCount)
        return false;
    auto& s = state.surfaces.emplace_back();
    s.id = object;
    s.path = std::move(path);
    s.w = width;
    s.h = height;
    return true;
}
std::string WorldScreens::readTemplate(const std::string& path) const
{
    if (m_state->directory.empty() || !path.ends_with(".html") || !safePath(path))
        return {};
#if defined(RM_ENABLE_ASSERTS)
    if (const auto it = m_state->fragments.find(path); it != m_state->fragments.end())
        return it->second;
#endif
    LocalFiles reader;
    std::error_code ec;
    reader.root = fs::canonical(m_state->directory, ec);
    std::string result;
    if (ec || !reader.LoadFile(path, result) || result.size() > 262144)
        return {};
#if defined(RM_ENABLE_ASSERTS)
    m_state->fragments.emplace(path, result);
#endif
    return result;
}

#if defined(RM_ENABLE_ASSERTS)
uint32_t WorldScreens::templateRevision() const
{
    return m_state->revision;
}

uint32_t WorldScreens::reloadChanged(uint32_t& failed)
{
    auto& state = *m_state;
    if (!state.target)
        return 0;

    auto& owner = state.parent ? *state.parent : state;
    FileScope mount(owner.files, state.parent ? &state.files : nullptr);
    LocalFiles reader;
    reader.root = state.files.root;
    auto updated = state.files.sources;
    bool styles = false;
    bool templates = false;
    std::vector<std::string> documents, images;
    for (auto& [name, hash] : updated)
    {
        std::string bytes;
        std::optional<size_t> current;
        if (reader.LoadFile(name, bytes))
            current = std::hash<std::string>{}(bytes);
        if (hash == current)
            continue;
        hash = current;
        if (name.ends_with(".css") || name.ends_with(".rcss"))
            styles = true;
        else if (name.ends_with(".rml"))
            documents.push_back(name);
        else if (name.ends_with(".tpl") || name.ends_with(".rmlt"))
            templates = true;
        else
            images.push_back(name);
    }

    struct Candidate
    {
        Surface* surface;
        Rml::ElementDocument* document;
        Rml::Element* content;
        bool replace;
    };
    std::vector<Candidate> staged;
    const auto reject = [&](const std::string& name)
    {
        for (const auto& page : staged)
            if (page.document)
                page.surface->context->UnloadDocument(page.document);
        ++failed;
        RM_LOG_ERROR("Screen", "Rejected interface reload at {}. Existing surfaces retained.", name);
        return 0u;
    };

    SourceBank fonts;
    if (!state.parent && !fontFiles(reader, fonts))
        return reject("Fonts");
    for (const auto& [name, bytes] : state.fonts)
        if (!fonts.contains(name))
            return reject(name);
    const bool fontsChanged = fonts != state.fonts;
    SourceBank fragments;
    owner.system.warned = false;
    for (const auto& [name, previous] : state.fragments)
    {
        std::string bytes;
        if (!reader.LoadFile(name, bytes) || bytes.empty() || bytes.size() > 262144)
            return reject(name);
        if (bytes == previous)
            continue;
        if (!FragmentParser{}.valid(bytes) || owner.system.warned)
            return reject(name);
        fragments.emplace(name, std::move(bytes));
    }
    if (!styles && !templates && documents.empty() && images.empty() && !fontsChanged && fragments.empty())
        return 0;
    for (const auto& name : images)
        if (loadDocumentImage(state.files.prefix + name).pixels.empty())
            return reject(name);

    // The RmlUi cache is shared. Validate every consumer of shared styles in a hidden document
    // before changing any live document. A failed load must never replace the observed good bytes.
    Rml::Factory::ClearStyleSheetCache();
    Rml::Factory::ClearTemplateCache();
    state.files.missing = false;
    owner.system.warned = false;
    for (auto& s : state.surfaces)
    {
        const bool replace = templates || !s.content || std::ranges::find(documents, s.path) != documents.end();
        if (!s.context || (!styles && !replace))
            continue;
        auto* doc = s.context->LoadDocument(state.files.prefix + s.path);
        auto* content = doc ? doc->GetElementById("content") : nullptr;
        staged.push_back({&s, doc, content, replace});
        if (!content || owner.system.warned || state.files.missing)
            return reject(s.path);
    }

    if (fontsChanged)
    {
        if (!resetFonts(fonts))
        {
            if (!resetFonts(state.fonts))
                RM_LOG_ERROR("Screen", "Could not restore prior font faces");
            Rml::ReleaseFontResources();
            return reject("Fonts");
        }
        state.fonts.swap(fonts);
        Rml::ReleaseFontResources();
    }
    if (!fragments.empty())
    {
        for (auto& [name, source] : fragments)
            state.fragments.at(name).swap(source);
        ++state.revision;
    }
    for (const auto& page : staged)
    {
        auto& s = *page.surface;
        if (!page.replace)
        {
            s.context->UnloadDocument(page.document);
            s.content->GetOwnerDocument()->ReloadStyleSheet();
        }
        else
        {
            // Reparent live controls instead of reconstructing them from Lua markup. Their input,
            // animation, listeners and presentation transforms belong to the running application.
            auto* focused = s.context->GetFocusElement();
            if (s.content)
            {
                auto* previous = s.content->GetOwnerDocument();
                page.content->SetInnerRML("");
                while (auto* child = s.content->GetFirstChild())
                    page.content->AppendChild(s.content->RemoveChild(child));
                if (focused && focused->GetOwnerDocument() != page.document)
                    focused = nullptr;
                s.context->UnloadDocument(previous);
            }
            s.content = page.content;
            page.document->Show(Rml::ModalFlag::None, Rml::FocusFlag::None, Rml::ScrollFlag::None);
            if (focused)
                focused->Focus();
        }
        s.dirty = true;
    }
    for (const auto& name : images)
        Rml::ReleaseTexture(state.files.prefix + name);
    if (!images.empty() || fontsChanged)
        for (auto& s : state.surfaces)
            s.dirty = true;
    for (const auto& [name, hash] : updated)
        state.files.sources[name] = hash;
    const auto count = images.empty() && !fontsChanged && fragments.empty() ? staged.size() : state.surfaces.size();
    RM_LOG_INFO("Screen", "Refreshed {} live document surfaces", count);
    return static_cast<uint32_t>(count);
}
#endif

bool WorldScreens::show(Guid object, std::string_view markup)
{
    auto* s = m_state->get(object);
    if (!s || markup.size() > 262144)
        return false;
    if (s->markup != markup)
    {
        s->markup = markup;
        s->placements.clear();
        s->pending = true;
        s->showsView = markup.find("guest.view") != std::string_view::npos;
    }
    return true;
}
void WorldScreens::viewRendered()
{
    for (auto& s : m_state->surfaces)
        if (s.showsView)
            s.dirty = true;
}
bool WorldScreens::place(Guid object, std::string_view id, glm::vec2 offset, glm::vec2 scale)
{
    auto* s = m_state->get(object);
    if (!s || id.empty() || id.size() > 64 ||
        !(std::abs(offset.x) <= 8192 && std::abs(offset.y) <= 8192 && scale.x > 0 && scale.y > 0 && scale.x <= 16 &&
          scale.y <= 16))
    {
        return false;
    }

    // Multiple updates can precede a render, particularly in a hidden editor view.
    for (auto& item : s->placements)
    {
        if (item.id == id)
        {
            item.offset = offset;
            item.scale = scale;
            return true;
        }
    }
    if (s->placements.size() >= 32)
    {
        return false;
    }
    s->placements.push_back({std::string(id), offset, scale});
    return true;
}

bool WorldScreens::scroll(Guid object, std::string_view id, float delta, bool reset, std::string_view reveal)
{
    auto* s = m_state->get(object);
    if (!s || id.empty() || id.size() > 64 || reveal.size() > 64 || !std::isfinite(delta))
        return false;
    if (reset || s->scrollId != id)
        s->scrollTop = 0;
    s->scrollId = id;
    s->revealId = reveal;
    s->scrollTop = std::clamp(s->scrollTop + delta, 0.f, 100000.f);
    s->dirty = true;
    return true;
}

std::string_view WorldScreens::focusedMarkup() const
{
    const auto* s = m_state->get(m_state->focused);
    return s ? std::string_view(s->markup) : std::string_view{};
}
float WorldScreens::video(std::string_view path, float seconds, bool playing, float volume, AudioWorld* audio)
{
    auto& s = *m_state;
    auto* surface = s.get(s.focused);
    if (s.parent || !surface || s.directory.empty() || !std::isfinite(seconds) || !std::isfinite(volume) ||
        !path.ends_with(".avi") || !safePath(path))
        return -1.f;
    if (!s.movie)
    {
        s.movie = std::make_unique<detail::ScreenMovie>(
            [root = s.directory](const std::string& file, std::string& bytes)
            {
                LocalFiles files;
                std::error_code ec;
                files.root = fs::canonical(root, ec);
                return !ec && files.LoadFile(file, bytes);
            });
    }
    const float duration = s.movie->request(path, seconds);
    if (s.movie->changed())
        surface->dirty = s.upload = true;
    if (playing && duration > 0 && seconds < duration && audio)
        audio->screenTrack(s.movie->samples(), seconds, volume);
    return duration;
}

void WorldScreens::focus(Guid object, bool enabled)
{
    if (enabled && m_state->get(object))
        m_state->focused = object;
    else if (!enabled && m_state->focused == object)
        m_state->focused = {};
}
const ScreenInput* WorldScreens::input(Guid object) const
{
    auto* s = m_state->get(object);
    return s && m_state->focused == object ? &s->input : nullptr;
}

std::optional<glm::vec2> WorldScreens::viewPointer() const
{
    return m_state->viewPointer;
}

void WorldScreens::pointer(std::optional<glm::vec2> ndc, float aspect, bool down)
{
    m_state->viewPointer.reset();
    for (auto& s : m_state->surfaces)
    {
        s.input.action.clear();
        s.input.click = false;
        if (!s.content)
            continue;
        const bool active = ndc && m_state->focused == s.id;
        const auto pixel = active ? s.pick(m_state->view, *ndc, aspect) : glm::ivec2(-1);
        if (s.input.pixel != pixel)
        {
            s.input.pixel = pixel;
            if (pixel.x >= 0)
                s.context->ProcessMouseMove(pixel.x, pixel.y, 0);
            else
                s.context->ProcessMouseLeave();
            s.dirty = true;
        }
        if (s.showsView && pixel.x >= 0)
        {
            const Rml::Vector2f at{static_cast<float>(pixel.x), static_cast<float>(pixel.y)};
            if (auto* e = s.context->GetElementAtPoint(at);
                e && e->GetTagName() == "img" && e->GetAttribute<Rml::String>("src", "") == "guest.view")
            {
                const auto size = e->GetBox().GetSize(Rml::BoxArea::Content);
                const auto uv = (at - e->GetAbsoluteOffset(Rml::BoxArea::Content)) / size;
                if (size.x > 0 && size.y > 0 && uv.x >= 0 && uv.y >= 0 && uv.x <= 1 && uv.y <= 1)
                    m_state->viewPointer = glm::vec2(uv.x * 2.f - 1.f, 1.f - uv.y * 2.f);
            }
        }
        const bool held = active && down;
        if (held != s.held)
        {
            s.held = held;
            if (held && pixel.x >= 0)
            {
                s.input.click = true;
                for (auto* e = s.context->GetElementAtPoint({static_cast<float>(pixel.x), static_cast<float>(pixel.y)});
                     e; e = e->GetParentNode())
                {
                    s.input.action = e->GetAttribute<Rml::String>("data-action", "");
                    if (!s.input.action.empty())
                        break;
                }
                s.context->ProcessMouseButtonDown(0, 0);
            }
            else if (!held)
                s.context->ProcessMouseButtonUp(0, 0);
            s.dirty = true;
        }
    }
}

WorldScreens* WorldScreens::prepare(Renderer& renderer)
{
    auto& state = *m_state;
    if (state.surfaces.empty() || state.failed)
        return nullptr;
    auto& output = renderer.documents();
    if (!state.target && !state.start(output))
    {
        state.failed = true;
        RM_LOG_WARN("Screen", "Cannot start local document renderer");
        return nullptr;
    }
    auto& owner = state.parent ? *state.parent : state;
    FileScope mount(owner.files, state.parent ? &state.files : nullptr);
    if (state.upload)
    {
        output.updateVideo(state.movie->image());
        state.upload = false;
    }
    for (uint32_t index = 0; index < state.surfaces.size(); ++index)
    {
        const auto slot = state.slotFor(index);
        auto& s = state.surfaces[index];
        s.visible = false;
        if (!s.tried)
        {
            s.tried = true;
            s.context = Rml::CreateContext("screen" + std::to_string(slot), {s.w, s.h});
            auto* doc = s.context ? s.context->LoadDocument(state.files.prefix + s.path) : nullptr;
            s.content = doc ? doc->GetElementById("content") : nullptr;
            if (s.content)
                doc->Show();
            else
                RM_LOG_WARN("Screen", "Missing document or #content in {}", s.path);
        }
        if (!s.content)
            continue;
        if (s.pending)
        {
            s.content->SetInnerRML(s.markup);
            s.dirty = true;
            s.pending = false;
        }
        for (const auto& item : s.placements)
        {
            if (auto* element = s.content->GetElementById(item.id))
            {
                const auto transform = std::format("translate({:.3f}px, {:.3f}px) scale({:.5f}, {:.5f})", item.offset.x,
                                                   item.offset.y, item.scale.x, item.scale.y);
                if (element->SetProperty("transform", transform))
                {
                    s.dirty = true;
                }
            }
        }
        s.placements.clear();
        if (!s.dirty && s.nextUpdate > state.system.GetElapsedTime())
            continue;
        s.context->Update();
        // Replacing markup invalidates the element and its scroll position. Reacquire by ID.
        if (!s.scrollId.empty())
        {
            if (auto* region = s.content->GetElementById(s.scrollId))
            {
                region->SetScrollTop(s.scrollTop);
                if (!s.revealId.empty())
                {
                    if (auto* link = region->GetElementById(s.revealId))
                    {
                        // RmlUi skips overflow:hidden ancestors in ScrollIntoView. Scroll just the
                        // requested viewport, by the minimum amount needed for this control.
                        const float top = link->GetAbsoluteTop() - region->GetAbsoluteTop() - region->GetClientTop();
                        const float bottom = top + link->GetOffsetHeight() - region->GetClientHeight();
                        if (top < 0 || bottom > 0)
                            region->SetScrollTop(region->GetScrollTop() + std::min(top, std::max(0.f, bottom)));
                    }
                }
                s.scrollTop = region->GetScrollTop();
            }
            s.revealId.clear();
        }
        s.nextUpdate = state.system.GetElapsedTime() + s.context->GetNextUpdateDelay();
        if (output.begin(slot, s.w, s.h).isValid())
        {
            s.context->Render();
            output.end();
            s.material = output.material(slot);
            s.dirty = false;
        }
    }
    return this;
}
MaterialHandle WorldScreens::surface(Guid object, Guid mesh, const glm::mat4& world, const ResourceRegistry& resources,
                                     MaterialHandle fallback)
{
    auto* s = m_state->get(object);
    if (!s || !s->material.isValid())
        return fallback;
    s->visible = true;
    s->world = world;
    const auto* geometry = resources.findMeshGeometry(mesh);
    if (s->mesh != mesh || (geometry && geometry->revision != s->shape.revision))
    {
        s->mesh = mesh;
        s->shape = geometry && !geometry->screenUvs.empty() ? *geometry : MeshGeometry{};
        s->shape.revision = geometry ? geometry->revision : 0;
    }
    return s->material;
}
bool WorldScreens::hasCollectedSurface() const
{
    return std::ranges::any_of(m_state->surfaces, [](const auto& surface) { return surface.visible; });
}

void WorldScreens::camera(const Camera& view)
{
    m_state->view = view;
}
} // namespace rm
