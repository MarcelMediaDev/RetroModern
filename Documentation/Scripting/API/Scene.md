# rm.scene

## rm.scene.find(name)

`rm.scene.find(name: string) -> GameObject | nil`

The first object with exactly this name, searching from the top of the hierarchy downwards, parents before their children. `nil` when there is none. Inactive objects are found too.

```lua
local door = rm.scene.find("Front Door")
if door then door.active = false end
```

## rm.scene.findByGuid(guid)

`rm.scene.findByGuid(guid: string) -> GameObject | nil`

The object with this GUID (the 32 hex digits of `gameObject.guid`), or `nil` when the text is not a GUID or no such object exists.

```lua
local same = rm.scene.findByGuid(self.gameObject.guid)
print(same == self.gameObject) --> true
```

## rm.scene.create(name)

`rm.scene.create(name: string) -> GameObject`

Makes an empty, active object at the origin with this name and no components besides its Transform. It starts with no parent (a top-level object). Use `addComponent` to give it what it needs, and `setParent` is not available to scripts yet, so for anything with a hierarchy clone a prepared object instead.

If the object should have a script, add the `"Script"` component; it needs a `script` property, which `setProperty` can set (`"Scripts/Lua/name.lua"`). It runs from the next frame.

```lua
local marker = rm.scene.create("Marker")
marker:addComponent("Light")
marker:getTransform().position = Vec3(0, 3, 0)
```

Scripts can make at most 1000 objects in one frame or fixed step (a clone counts every object it copies). More raises an error. The count starts again each frame.

## rm.scene.requestLoad(path, arrival)

`rm.scene.requestLoad(path: string, arrival?: integer) -> boolean`

Queues one scene change for Play or the standalone development player. Use a project-relative path under `Scenes/` ending in `.rmscene`, with forward slashes. Invalid path syntax raises an error. Missing files, paths resolving outside the project, disabled requests and a second request in the same frame return false.

```lua
local queued = rm.scene.requestLoad(self.destination)
self.destination = nil
if not queued then
    self.status:setProperty("UiText", "text", "Scene unavailable. Try again.")
end
```

A true result means the host has accepted the request. It loads the scene after the current callback returns. A malformed destination is logged and the current scene keeps running. A successful transition replaces the scene and its Lua state. See the TNRF front end for the fade and input choreography.

## rm.scene.arrival()

Read the optional integer sent to the new scene. It defaults to zero on direct entry and when omitted. For example, send `rm.scene.requestLoad("Scenes/Inn.rmscene", 2)` and choose the second entrance when `rm.scene.arrival() == 2`. This value lasts for the scene session.

## rm.scene.captureMouse(enabled)

Call `rm.scene.captureMouse(true)` for relative camera movement and `rm.scene.captureMouse(false)` to use the pointer again. The Game View still needs focus.

## In-game presentation

`rm.scene.setSmoothRendering(true)` requests filtered native-resolution rendering for inherited scenes in the standalone player, subject to the active render budget. Pass false to restore the default presentation. A saved **Game preset** or the editor preview takes priority. For example, a smooth camera flight can still be previewed in **PS1 Widescreen**. The setting does not edit preferences.

`rm.scene.setRenderBudget(height)` limits the internal scene height and disables shadow maps for this running scene. Use an integer from 240 to 4320 or pass 0 to restore the host settings. The renderer preserves the aspect ratio and any lower resolution already selected. The output window, UI and frame rate limit stay unchanged.

To keep soft shadows at a capped resolution, use `rm.scene.setRenderBudget(1080, 2048)`. The optional second argument selects a sun map size of 256, 512, 1024, 2048 or 4096 texels. Each shadowed spotlight uses half that resolution. A zero or omitted second argument keeps the original behaviour. Calling `rm.scene.setRenderBudget(0)` clears both overrides. Use `rm.scene.setRenderBudget(0, 1024)` for soft shadows at the host's scene resolution.

`rm.scene.setFog(Vec3(r, g, b), start, finish)` assigns distance fog to the running scene. Use finite non-negative components and distances with finish greater than start. `rm.scene.clearFog()` removes it.

## Lens focus

Use `rm.scene.setLensDefocus(amount)` during cinematic lighting to soften the entire camera image before UI. Pass a finite value from 0 (sharp) to 1 (full blur). Animate the amount back to 0 when the lens settles. The cue resets on scene changes and has no effect with cinematic lighting disabled.

```lua
function Shot:onStart()
    self.time = 0
    rm.scene.setCinematicLighting(1)
end

function Shot:onUpdate(dt)
    self.time = self.time + dt
    rm.scene.setLensDefocus(math.max(0, 1 - self.time / 0.6))
end
```

## Cinematic lighting

`rm.scene.setCinematicLighting(0.8)` blends in the scene post effect. Use a finite number between 0 and 1. The default of 0 preserves diffuse Standard and Wind lighting and the original water tint. Any positive value enables per-pixel highlights and local water reflections. The setting resets with the scene. The post effect adds glow, light haze, local contact shading, colour grading and screen-space reflections on water. The UI is drawn afterwards. Combine it with `rm.scene.setRenderBudget(1080, 2048)` to cap the scene height and retain soft shadows.

## rm.scene.setDesaturation(amount)

`rm.scene.setDesaturation(amount: number)` blends the world towards greyscale while keeping the HUD in colour. Pass a finite value between 0 (normal colour) and 1 (greyscale). The value persists until changed or the scene closes. A guest can change its own scene without affecting the host. This works independently of cinematic lighting.

```lua
rm.scene.setDesaturation(0.8)
-- Restore normal colour when the effect ends.
rm.scene.setDesaturation(0)
```

## Ground visibility

`rm.scene.setGroundMask(firstMaterial, secondMaterial, x, z, bytes)` selects up to two material GUIDs using the Standard or Water shader. Repeat one GUID for a single material. The first sample is at integer world coordinates x and z in metres, each within plus or minus 1,000,000. Supply exactly 4096 bytes, one per metre in 64 rows of increasing Z with X increasing across each row. Zero leaves the surface clear and 255 shades it fully. Samples outside the grid clamp to the nearest edge. Updates blend over 0.1 seconds. Send a complete grid on camera jumps. The mask is visual only and resets with the world.

```lua
local function shadeArea(materialGuid)
    local bytes = string.rep(string.char(180), 64 * 64)
    rm.scene.setGroundMask(materialGuid, materialGuid, -32, -32, bytes)
end

-- Call when the effect ends.
rm.scene.clearGroundMask()
```
