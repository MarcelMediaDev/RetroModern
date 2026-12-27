// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Serialization/DeveloperBridge.cpp
//  Description: Validates the local protocol and inspects live worlds through engine APIs.
// =====================================================================================================================

#include "Engine/Serialization/DeveloperBridge.h"

#if defined(RM_ENABLE_ASSERTS)
#include "Engine/Application/Application.h"
#include "Engine/Application/HotReload.h"
#include "Engine/Assets/AssetDatabase.h"
#include "Engine/Assets/HeightmapIO.h"
#include "Engine/Core/FileSystem.h"
#include "Engine/Core/Guid.h"
#include "Engine/Scene/Components.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/RenderComponents.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/SceneRenderer.h"
#include "Engine/Scene/ScriptComponents.h"
#include "Engine/Serialization/JsonDocument.h"
#include <chrono>

#include <algorithm>
#include <format>
#include <stdexcept>

namespace rm
{
detail::Json inspectLiveComponents(const GameObject& object, const ComponentRegistry& registry);

namespace detail
{
namespace
{
// Reserve one scratch view for both hosts and all worlds. Never expose the previous scene's pixels as a target.
constexpr uint32_t kCameraView = 0x30000;
} // namespace

DeveloperBridge::DeveloperBridge()
    : m_sink(Log::addSink(
          [this](const LogMessage& message)
          {
              std::scoped_lock lock(m_mutex);
              if (m_logs.size() >= 128)
              {
                  m_logs.pop_front();
              }
              m_logs.push_back({message.level, std::string(message.category.substr(0, 64)),
                                std::string(message.text.substr(0, 2048))});
          }))
{
}

DeveloperBridge::~DeveloperBridge()
{
    Log::removeSink(m_sink);
}

void DeveloperBridge::poll(Application& app)
{
    m_pipe.poll([&](std::string_view request) { return dispatch(app, request); });
}

std::string DeveloperBridge::dispatch(Application& app, std::string_view request)
{
    Json reply = {{"version", 1}, {"id", nullptr}};
    const auto error = [&](std::string_view code, std::string_view message)
    {
        reply.erase("result");
        reply["error"] = {{"code", code}, {"message", message}};
        return reply.dump(-1, ' ', false, Json::error_handler_t::replace);
    };
    try
    {
        const auto limit = [](int depth, Json::parse_event_t, Json&)
        {
            if (depth > 12)
            {
                throw std::invalid_argument("excessive nesting");
            }
            return true;
        };
        if (request.size() > 65536)
        {
            return error("invalid_request", "Request exceeds 64 KiB");
        }
        const auto input = Json::parse(request, limit);
        if (!input.is_object() || !input.contains("id") || !input.at("id").is_string() ||
            input.at("id").get_ref<const std::string&>().size() > 96)
        {
            return error("invalid_request", "Expected a short string id");
        }
        reply["id"] = input.at("id");
        if (!input.at("version").is_number_integer() || input.at("version") != 1)
        {
            return error("version", "Expected version 1");
        }
        const auto method = input.at("method").get<std::string>();
        const auto params = input.value("params", Json::object());
        if (!params.is_object())
        {
            return error("invalid_params", "Expected an object");
        }
        static constexpr std::string_view methods[] = {"engine.get_status",
                                                       "engine.get_version",
                                                       "engine.get_capabilities",
                                                       "engine.get_logs",
                                                       "engine.get_errors",
                                                       "engine.get_profiler",
                                                       "engine.list_worlds",
                                                       "engine.list_scenes",
                                                       "engine.list_entities",
                                                       "engine.inspect_entity",
                                                       "engine.inspect_component",
                                                       "engine.inspect_resource",
                                                       "engine.list_scripts",
                                                       "engine.get_reload_history",
                                                       "engine.reload_all_changed",
                                                       "engine.reload_shader",
                                                       "engine.reload_script",
                                                       "engine.reload_module",
                                                       "engine.reload_ui",
                                                       "engine.reload_asset",
                                                       "engine.reload_configuration",
                                                       "engine.pause",
                                                       "engine.resume",
                                                       "engine.step_frame",
                                                       "engine.capture_screenshot",
                                                       "engine.list_render_targets",
                                                       "engine.list_cameras",
                                                       "engine.simulate_input",
                                                       "engine.set_reload_mode",
                                                       "engine.get_component_property"};
        if (std::ranges::find(methods, method) == std::end(methods))
        {
            return error("method", "Unsupported method");
        }
        auto& result = reply["result"];
        result = Json::object();
        if (method == "engine.get_capabilities")
        {
            result["methods"] = Json::array();
            for (auto name : methods)
            {
                result["methods"].push_back(name);
            }
        }
        else if (method == "engine.get_status" || method == "engine.get_version")
        {
            result = {{"host", app.m_desc.name},
                      {"protocol", 1},
                      {"frame", app.m_clock.frameIndex()},
                      {"updates", app.m_updates},
                      {"paused", app.m_paused},
                      {"automatic", app.m_reload->gate.automatic()},
                      {"lastCheck", app.m_reloadBatch},
                      {"project", app.m_projectReload != nullptr}};
        }
        else if (method == "engine.get_logs" || method == "engine.get_errors")
        {
            auto& entries = result["entries"] = Json::array();
            std::scoped_lock lock(m_mutex);
            for (const auto& item : m_logs)
            {
                if (method == "engine.get_logs" || item.level >= LogLevel::Error)
                {
                    entries.push_back(
                        {{"level", toString(item.level)}, {"category", item.category}, {"message", item.text}});
                }
            }
        }
        else if (method == "engine.set_reload_mode")
        {
            const bool automatic = params.at("automatic").get<bool>();
            app.m_reload->gate.automatic(automatic);
            if (app.m_projectReload)
            {
                app.m_projectReload->gate.automatic(automatic);
            }
            result["automatic"] = automatic;
        }
        else if (method == "engine.simulate_input")
        {
            const auto kind = params.at("kind").get<std::string>();
            if (kind != "reset" && !params.contains("x"))
            {
                return error("invalid_params", "Expected x");
            }
            if ((kind == "move" || kind == "wheel" || kind == "delta") && !params.contains("y"))
            {
                return error("invalid_params", "Expected y");
            }
            auto applied = m_simulation.apply(app.m_input.state(), kind, params.value("control", ""),
                                              params.value("x", 0.f), params.value("y", 0.f));
            if (!applied)
            {
                return error("invalid_input", applied.error().message);
            }
            // Deliver input transitions to exactly one update when the simulation is paused.
            if (app.m_paused)
            {
                app.m_step = true;
            }
            result = {{"frame", app.m_clock.frameIndex()}, {"update", app.m_updates + 1}};
        }
        else if (method == "engine.list_render_targets")
        {
            auto targets = app.renderer().captureTargets();
            std::erase(targets, std::format("output/{}", kCameraView));
            if (app.m_presentedSize.width)
            {
                targets.emplace_back("window");
            }
            result["targets"] = targets;
        }
        else if (method == "engine.capture_screenshot")
        {
            const auto target = params.value("target", "window");
            std::string selected = target == "output/131072" ? "guest" : "host";
            std::string cameraId;
            if (target == std::format("output/{}", kCameraView) ||
                (target != "camera" && (params.contains("camera") || params.contains("world"))))
            {
                return error("invalid_params", "Use target camera with a camera GUID and optional world");
            }
            CapturedFrame frame;
            if (target == "camera")
            {
                selected = params.value("world", "host");
                const auto id = Guid::parse(params.value("camera", ""));
                if (!id || (selected != "host" && selected != "guest"))
                {
                    return error("invalid_params", "Expected a camera GUID and world host or guest");
                }
                const auto world = app.liveWorld(selected == "guest");
                if (!world.scene || !world.resources)
                {
                    return error("not_found", "World unavailable");
                }
                const auto object = world.scene->findByGuid(*id);
                const auto* camera = object.isValid() ? object.tryGetComponent<CameraComponent>() : nullptr;
                if (!camera)
                {
                    return error("not_found", "No camera on this entity");
                }
                cameraId = id->toString();

                // Use separate draw storage. Passing no WorldScreens avoids changing the active pointer projection.
                SceneRenderer scene;
                FrameView view{.width = 1280,
                               .height = 720,
                               .clearColor = app.m_clearColor,
                               .settings = world.settings,
                               .output = FrameOutput::Texture,
                               .target = kCameraView};
                scene.buildFrame(*world.scene, *world.resources, view);
                view.camera = sceneCamera(*camera, object.getComponent<WorldTransformComponent>().matrix);
                app.renderer().render(view);
                auto capture = app.renderer().capture(std::format("output/{}", kCameraView));
                if (!capture)
                {
                    return error("capture_failed", capture.error().message);
                }
                frame = std::move(*capture);
            }
            else if (target == "window")
            {
                const auto size = app.m_presentedSize;
                if (!size.width || app.m_surfacePixels.size() != size_t{size.width} * size.height)
                {
                    return error("not_ready", "No presented surface. Choose an available output target.");
                }
                frame.width = size.width;
                frame.height = size.height;
                frame.pixels = app.m_surfacePixels;
            }
            else
            {
                auto capture = app.renderer().capture(target);
                if (!capture)
                {
                    return error("not_ready", capture.error().message);
                }
                frame = std::move(*capture);
            }
            const auto stamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                                   std::chrono::system_clock::now().time_since_epoch())
                                   .count();
            const auto path =
                app.platform().executableDirectory() / "Logs" / "Captures" / (Guid::generate().toString() + ".png");
            if (auto saved = saveCapture(path, frame); !saved)
            {
                return error("capture_failed", saved.error().message);
            }
            result = {{"path", pathToUtf8(path)},
                      {"width", frame.width},
                      {"height", frame.height},
                      {"target", target},
                      {"timestamp", stamp},
                      {"world", selected},
                      {"frame", app.m_clock.frameIndex() - (cameraId.empty() ? 1 : 0)}};
            if (!cameraId.empty())
            {
                result["camera"] = cameraId;
            }
        }
        else if (method == "engine.get_profiler")
        {
            const auto& stats = app.renderer().stats();
            result = {{"drawCalls", stats.drawCalls},       {"triangles", stats.triangles},
                      {"cpuMs", stats.cpuMilliseconds},     {"gpuMs", stats.gpuMilliseconds},
                      {"textureBytes", stats.textureBytes}, {"bufferBytes", stats.bufferBytes}};
        }
        else if (method == "engine.pause" || method == "engine.resume" || method == "engine.step_frame")
        {
            app.m_paused = method != "engine.resume";
            app.m_step = method == "engine.step_frame";
            result = {{"paused", app.m_paused}, {"nextUpdate", app.m_updates + (app.m_step ? 1 : 0)}};
        }
        else if (method == "engine.get_reload_history" || method.starts_with("engine.reload_"))
        {
            const auto previous = app.m_reloadBatch;
            const bool history = method == "engine.get_reload_history";
            if (!history)
            {
                if (method != "engine.reload_shader" && method != "engine.reload_all_changed" && !app.m_projectReload)
                {
                    return error("no_project", "No project loaded");
                }
                if (method == "engine.reload_all_changed")
                {
                    app.requestReload();
                }
                else if (method == "engine.reload_shader")
                {
                    app.m_reload->gate.request();
                }
                else
                {
                    app.m_projectReload->gate.request();
                }
                app.processReloads();
            }
            auto& checks = result["checks"] = Json::array();
            const auto count = app.m_history.size();
            const auto first = history ? (previous >= count ? previous - count + 1 : 1) : previous + 1;
            for (auto i = first; i <= app.m_reloadBatch; ++i)
            {
                const auto& check = app.m_history[i % count];
                checks.push_back({{"id", i},
                                  {"scope", check.project ? "project" : "shader"},
                                  {"applied", check.result.applied},
                                  {"failed", check.result.failed},
                                  {"ms", check.milliseconds}});
            }
        }
        else if (method == "engine.list_worlds" || method == "engine.list_scenes")
        {
            auto& worlds = result["worlds"] = Json::array();
            for (bool guest : {false, true})
            {
                const auto world = app.liveWorld(guest);
                if (world.scene)
                {
                    worlds.push_back({{"world", guest ? "guest" : "host"}, {"scene", world.name}});
                }
            }
        }
        else
        {
            const auto selected = params.value("world", "host");
            if (selected != "host" && selected != "guest")
            {
                return error("invalid_params", "Unknown world");
            }
            const auto world = app.liveWorld(selected == "guest");
            if (!world.scene)
            {
                return error("not_found", "World unavailable");
            }
            if (method == "engine.list_cameras")
            {
                auto& cameras = result["cameras"] = Json::array();
                const auto offset = params.value("offset", 0u);
                auto& registry = world.scene->registry();
                uint32_t index = 0;
                for (const auto entity : registry.view<IdComponent, MetadataComponent, CameraComponent>())
                {
                    if (index++ < offset)
                    {
                        continue;
                    }
                    if (cameras.size() >= 256)
                    {
                        result["nextOffset"] = index - 1;
                        break;
                    }
                    cameras.push_back({{"guid", registry.get<IdComponent>(entity).id.toString()},
                                       {"name", registry.get<MetadataComponent>(entity).name.substr(0, 256)},
                                       {"primary", registry.get<CameraComponent>(entity).primary}});
                }
            }
            else if (method == "engine.list_entities" || method == "engine.list_scripts")
            {
                auto& entities = result["entities"] = Json::array();
                const auto offset = params.value("offset", 0u);
                uint32_t index = 0;
                for (const auto entity : world.scene->registry().view<IdComponent, MetadataComponent>())
                {
                    auto& registry = world.scene->registry();
                    const auto* script = registry.try_get<ScriptComponent>(entity);
                    if (!script && method == "engine.list_scripts")
                    {
                        continue;
                    }
                    if (index++ < offset)
                    {
                        continue;
                    }
                    if (entities.size() >= 256)
                    {
                        result["nextOffset"] = index - 1;
                        break;
                    }
                    const auto& meta = registry.get<MetadataComponent>(entity);
                    entities.push_back({{"guid", registry.get<IdComponent>(entity).id.toString()},
                                        {"name", meta.name.substr(0, 256)},
                                        {"active", meta.active}});
                    if (script)
                    {
                        entities.back()["script"] = script->script;
                    }
                }
            }
            else
            {
                auto id = Guid::parse(params.at("guid").get<std::string>());
                if (!id)
                {
                    return error("invalid_params", "Invalid GUID");
                }
                if (method == "engine.inspect_resource")
                {
                    auto* record = world.assets ? world.assets->find(*id) : nullptr;
                    if (!record)
                    {
                        return error("not_found", "Unknown resource");
                    }
                    result = {
                        {"guid", record->id.toString()}, {"path", record->path}, {"contentHash", record->contentHash}};
                }
                else
                {
                    const auto object = world.scene->findByGuid(*id);
                    if (!object.isValid())
                    {
                        return error("not_found", "Unknown entity");
                    }
                    auto fields = inspectLiveComponents(object, *world.types);
                    if (method == "engine.inspect_component" || method == "engine.get_component_property")
                    {
                        const auto component = params.at("component").get<std::string>();
                        if (!fields.contains(component))
                        {
                            return error("not_found", "Unknown component");
                        }
                        if (method == "engine.get_component_property")
                        {
                            const auto property = params.at("property").get<std::string>();
                            if (!fields.at(component).contains(property))
                            {
                                return error("not_found", "Unknown property");
                            }
                            result["value"] = fields.at(component).at(property);
                        }
                        else
                        {
                            result["properties"] = fields.at(component);
                        }
                    }
                    else
                    {
                        result["components"] = std::move(fields);
                    }
                    result["guid"] = id->toString();
                }
            }
        }
        auto response = reply.dump(-1, ' ', false, Json::error_handler_t::replace);
        if (response.size() > 1048576)
        {
            return error("too_large", "Select a smaller result");
        }
        return response;
    }
    catch (const std::exception&)
    {
        return error("invalid_request", "Malformed JSON or invalid parameters");
    }
}
} // namespace detail
} // namespace rm
#endif
