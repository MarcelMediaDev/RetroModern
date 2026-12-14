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

`rm.scene.setSmoothRendering(true)` enables filtered native-resolution rendering in Game View and the project player, subject to the active render budget. Pass false to restore the selected presentation. The setting does not edit project preferences.

`rm.scene.setRenderBudget(height)` limits the internal scene height and disables shadow maps for this running scene. Use an integer from 240 to 4320 or pass 0 to restore the host settings. The renderer preserves the aspect ratio and any lower resolution already selected. The output window, UI and frame rate limit stay unchanged.

`rm.scene.setFog(Vec3(r, g, b), start, finish)` assigns distance fog to the running scene. Use finite non-negative components and distances with finish greater than start. `rm.scene.clearFog()` removes it.
