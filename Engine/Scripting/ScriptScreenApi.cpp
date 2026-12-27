// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-16
//  File:        Engine/Scripting/ScriptScreenApi.cpp
//  Description: Binds offline mesh documents to the existing scene sandbox.
// =====================================================================================================================

#include "Engine/Scene/GameObject.h"
#include "Engine/Scripting/ScriptApi.h"
#include "Engine/UI/WorldScreens.h"

namespace rm
{
void bindScreenApi(sol::state& lua, ScriptApiContext& context)
{
    sol::table root = lua["rm"];
    sol::table screen = lua.create_table();
    screen["open"] = [&context](const ScriptObject& o, const std::string& path, int w, int h)
    {
        (void)resolveScriptObject(o);
        return context.screens && context.screens->open(o.id, path, w, h);
    };
    screen["template"] = [&context](const std::string& path)
    { return context.screens ? context.screens->readTemplate(path) : std::string{}; };
#if defined(RM_ENABLE_ASSERTS)
    screen["templateRevision"] = [&context] { return context.screens ? context.screens->templateRevision() : 0u; };
#endif
    screen["show"] = [&context](const ScriptObject& o, std::string_view text)
    { return context.screens && context.screens->show(o.id, text); };
    screen["place"] = [&context](const ScriptObject& o, std::string_view id, float x, float y, float sx, float sy)
    { return context.screens && context.screens->place(o.id, id, {x, y}, {sx, sy}); };
    screen["scroll"] = [&context](const ScriptObject& o, std::string_view id, float delta, bool reset,
                                  std::string_view reveal)
    { return context.screens && context.screens->scroll(o.id, id, delta, reset, reveal); };
    screen["focus"] = [&context](const ScriptObject& o, bool enabled)
    {
        if (context.screens)
            context.screens->focus(o.id, enabled);
    };
    screen["input"] = [&context](const ScriptObject& o)
    {
        const ScreenInput* hit = context.screens ? context.screens->input(o.id) : nullptr;
        return std::make_tuple(hit ? hit->pixel.x : -1, hit ? hit->pixel.y : -1, hit && hit->click,
                               hit ? hit->action : std::string{});
    };
    screen["video"] = [&context](std::string_view path, float seconds, bool playing, float volume)
    { return context.screens ? context.screens->video(path, seconds, playing, volume, context.audio) : -1.f; };
    root["screen"] = screen;
}
} // namespace rm
