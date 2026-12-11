# Transform

Where an object is, how it is turned and how big it is, relative to its parent (the same numbers as the Transform component in the Inspector). Get it with `object:getTransform()`. It refers to the object, so reading or writing it after the object was destroyed raises `the object was destroyed`.

## transform.position

`transform.position: Vec3` (read and write)

In metres, relative to the parent. Assign a new [Vec3](Vec3.md); changing a field of the value you read does not move the object.

```lua
local t = self.gameObject:getTransform()
t.position = t.position + Vec3(0, 1, 0)   -- one metre up
```

## transform.rotation

`transform.rotation: Quat` (read and write)

The turn relative to the parent. A written rotation is normalised; an all-zero one raises an error.

```lua
self.gameObject:getTransform().rotation = Quat.fromEuler(0, 90, 0)
```

## transform.scale

`transform.scale: Vec3` (read and write)

The size factor along each axis.

## transform:worldPosition()

`transform:worldPosition() -> Vec3`

Where the object is in the world, with its parents' transforms applied.

## transform:forward()

`transform:forward() -> Vec3`

The direction the object faces in the world (its -Z axis), as a length-1 vector.

```lua
local t = self.gameObject:getTransform()
t.position = t.position + t:forward() * 2.0 * dt
```
