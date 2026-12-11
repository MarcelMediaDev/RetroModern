# rm.physics

Asks the physics world questions and steers characters. It works while the game runs; the objects it sees are those that have a collision (a shape, a Collider, a terrain...) in the physics world, which is made when the game starts. Triggers are not hit by rays. For what happens when bodies touch, see the [callbacks](Callbacks.md).

Casts see the bodies as the last physics step left them, so a cast in the very first `onUpdate` (before the first step) finds nothing.

## Hits

`raycast` and `sphereCast` return `nil` when nothing was hit, otherwise a table:

| Field | Type | Meaning |
|---|---|---|
| `object` | [GameObject](GameObject.md) | The object that was hit |
| `point` | [Vec3](Vec3.md) | Where, in world space |
| `normal` | [Vec3](Vec3.md) | The direction the surface faces there |
| `distance` | number | Metres from the start along the direction (for a sphere cast, how far the sphere's centre moved) |

## rm.physics.raycast(origin, direction, maxDistance [, ignore])

`rm.physics.raycast(origin: Vec3, direction: Vec3, maxDistance: number, ignore?: GameObject) -> hit | nil`

The nearest solid along the ray. `direction` needs a length above zero (it is normalised for you), `maxDistance` must be above zero. `ignore` is an object the ray passes through (the shooter, for example).

## rm.physics.sphereCast(origin, direction, radius, maxDistance [, ignore])

`rm.physics.sphereCast(origin: Vec3, direction: Vec3, radius: number, maxDistance: number, ignore?: GameObject) -> hit | nil`

Sweeps a sphere of `radius` metres from `origin` along `direction` and returns the first solid it touches. `radius` must be above zero.

## rm.physics.setCharacterInput(object, wishVelocity [, jumpSpeed])

`rm.physics.setCharacterInput(object: GameObject, wishVelocity: Vec3, jumpSpeed?: number)`

Tells a character where to go: `wishVelocity` is the speed it walks at in world space, in metres per second (the vertical part is ignored; gravity is the character's own). A positive `jumpSpeed` makes it jump once, at that upward speed, if it stands on the ground when the next step starts. The walking input holds until it is set again; set it in `onFixedUpdate`, and pass `jumpSpeed` only in the step that should jump. The object needs a CharacterController component.

If the object also has a PlayerController, the controller sets the input every frame after the scripts have run, so it wins. Use one or the other for an object.

## rm.physics.getCharacterState(object)

`rm.physics.getCharacterState(object: GameObject) -> { onGround: boolean, velocity: Vec3 } | nil`

Whether the character stands on the ground and how fast it moves, as of the last physics step. `nil` until the character has been made by a physics step. The object needs a CharacterController component.

```lua
function Script:onFixedUpdate(dt)
    local forward = Vec3(0, 0, -1)
    local hit = rm.physics.raycast(self.gameObject:getTransform().position, forward, 2.0, self.gameObject)
    if hit == nil then
        rm.physics.setCharacterInput(self.gameObject, forward * 2.0)
    else
        rm.physics.setCharacterInput(self.gameObject, Vec3(0, 0, 0))
    end
end
```
