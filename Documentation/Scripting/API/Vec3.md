# Vec3

A position, direction, size or colour with three numbers. A `Vec3` is a value: assigning it copies it, and `local p = t.position; p.x = 5` changes only `p`.

## Vec3(x, y, z)

`Vec3() -> Vec3` and `Vec3(x: number, y: number, z: number) -> Vec3`

`Vec3()` is (0, 0, 0).

```lua
local up = Vec3(0, 1, 0)
```

## v.x, v.y, v.z

`v.x: number` (read and write), likewise `y` and `z`.

## Arithmetic

| Expression | Result |
|---|---|
| `a + b`, `a - b` | Vec3, per component |
| `a * b` | Vec3, per component |
| `a * n`, `n * a` | Vec3, every component times the number |
| `a / n` | Vec3, every component divided by the number |
| `-a` | Vec3, each component negated |
| `a == b` | boolean, all three components equal |
| `tostring(a)` | `Vec3(x, y, z)` |

## v:length()

`v:length() -> number`

The length of the vector.

## v:normalized()

`v:normalized() -> Vec3`

The same direction with length 1; (0, 0, 0) stays (0, 0, 0).

## v:dot(other)

`v:dot(other: Vec3) -> number`

The dot product: 1 for the same direction as unit vectors, 0 at right angles, -1 for opposite.

## v:cross(other)

`v:cross(other: Vec3) -> Vec3`

The vector at right angles to both (right-handed).

## v:distanceTo(other)

`v:distanceTo(other: Vec3) -> number`

The distance in metres between two points.

```lua
local door = rm.scene.find("Door"):getTransform().position
local here = self.gameObject:getTransform().position
if here:distanceTo(door) < 2.0 then print("close") end
```
