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
