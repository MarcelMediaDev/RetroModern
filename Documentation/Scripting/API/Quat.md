# Quat

A rotation. You rarely need its four numbers; make one with `Quat.fromEuler` and combine them by multiplying.

## Quat()

`Quat() -> Quat`

No rotation (the identity).

## Quat.fromEuler(x, y, z)

`Quat.fromEuler(x: number, y: number, z: number) -> Quat`

A rotation from angles in **degrees**: `x` pitches (looks up or down), `y` turns left and right (positive is anticlockwise seen from above), `z` rolls. Note that it is a function of `Quat`, not of a value: call it with a dot.

```lua
self.gameObject:getTransform().rotation = Quat.fromEuler(0, 45, 0)
```

## q:toEuler()

`q:toEuler() -> Vec3`

The angles in degrees as a [Vec3](Vec3.md) (x, y, z). A rotation can be written with more than one set of angles, so these may differ from the ones you made it from.

## q:inverse()

`q:inverse() -> Quat`

The rotation that undoes this one.

## q.x, q.y, q.z, q.w

`number` (read only). The four components of the quaternion.

## Arithmetic

| Expression | Result |
|---|---|
| `a * b` (both Quat) | Quat: `b` first, then `a` |
| `q * v` (Vec3) | Vec3: the vector turned by the rotation |
| `tostring(q)` | `Quat(x, y, z, w)` |

```lua
local t = self.gameObject:getTransform()
local step = Quat.fromEuler(0, 90 * dt, 0)
t.rotation = step * t.rotation          -- turn 90 degrees a second
local ahead = t.rotation * Vec3(0, 0, -1) -- the direction it faces
```
