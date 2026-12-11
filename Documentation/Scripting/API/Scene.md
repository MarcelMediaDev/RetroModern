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