# GameObject

An object in the scene. A value of this type holds the object's GUID, so it stays safe when the object is destroyed: using it then raises `the object was destroyed`. Two values are equal (`==`) when they are the same object. `tostring(object)` gives `GameObject(Name)`.

## object.name

`object.name: string` (read and write)

The object's name, shown in the Hierarchy.

```lua
self.gameObject.name = "Opened " .. self.gameObject.name
```

## object.guid

`object.guid: string` (read only)

The object's GUID as 32 hex digits. It stays the same for the whole game and is what `rm.scene.findByGuid` takes.

## object.active

`object.active: boolean` (read and write)

Whether the object is active. An inactive object and everything below it is not drawn and gets no script callbacks.

```lua
rm.scene.find("Secret Room").active = true
```

## object:isValid()

`object:isValid() -> boolean`

False after the object was destroyed. The only call that does not raise an error then.

## object:getTransform()

`object:getTransform() -> Transform`

The object's [Transform](Transform.md). Raises an error for folders, which have none.

## object:getParent()

`object:getParent() -> GameObject | nil`

The object it is a child of, or `nil` at the top level.

## object:getChildren()

`object:getChildren() -> table`

A list (an ordinary Lua table from 1 up) of the direct children, in hierarchy order.

```lua
for _, child in ipairs(self.gameObject:getChildren()) do
    print(child.name)
end
```

## object:destroy()

`object:destroy()`

Destroys the object and everything below it. After the call every reference to it, including this one, raises `the object was destroyed`, and its own script gets `onDestroy` in the next frame.

## object:hasComponent(component)

`object:hasComponent(component: string) -> boolean`

Whether the object has the component. `component` is the component's name as scene files write it: `"Transform"`, `"Light"`, `"Camera"`, `"Collider"`, `"RigidBody"`, `"AudioSource"`, `"PlayerController"`, `"Script"` and so on. An unknown name raises an error.

## object:getProperty(component, property)

`object:getProperty(component: string, property: string) -> value`

Reads a property of one of the object's components, by the names the engine saves it under (the same as in scene files). The value is converted:

| Property type | Lua value |
|---|---|
| true/false | boolean |
| whole number, decimal number | number |
| 3D vector, colour | [Vec3](Vec3.md) (a colour is red, green, blue as x, y, z) |
| rotation | [Quat](Quat.md) |
| text | string |
| resource or object reference | GUID as a string, `""` for none |
| choice (enum) | the option's name, for example `"Spot"` |

Raises an error when the object lacks the component, the property does not exist, or the property holds named values (the Script component's settings).

```lua
local intensity = self.gameObject:getProperty("Light", "intensity")
```

## object:setProperty(component, property, value)

`object:setProperty(component: string, property: string, value)`

Sets a property, with the same conversions as `getProperty`; a choice is set by its name and a whole number is rounded. The component's rules are checked as in the Inspector: when the new value is not allowed (for example a negative light intensity) the old value is kept and an error is raised with the reason.

```lua
self.gameObject:setProperty("Light", "intensity", 2.5)
local ok, message = pcall(self.gameObject.setProperty, self.gameObject, "Light", "intensity", -1)
print(ok, message) --> false  (the reason)
```
