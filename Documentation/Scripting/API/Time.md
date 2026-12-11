# rm.time

## rm.time.delta()

`rm.time.delta() -> number`

Seconds the current frame lasted, the same as the `dt` of `onUpdate`.

## rm.time.fixedDelta()

`rm.time.fixedDelta() -> number`

Seconds of one fixed physics step, the same as the `dt` of `onFixedUpdate`. Zero until the first fixed step has run.

## rm.time.elapsed()

`rm.time.elapsed() -> number`

Seconds of game time since the game started: the sum of the frame times. It does not advance while the game is paused.

```lua
function Script:onUpdate(dt)
    local height = math.sin(rm.time.elapsed() * 2.0)
    self.gameObject:getTransform().position = Vec3(0, height, 0)
end
```
