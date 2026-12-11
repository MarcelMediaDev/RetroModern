# rm.player

Finds the player, the object with a Player Controller. Scripts can look at the player but do not drive it: its keys and mouse belong to the controller. Steering other characters is [rm.physics](Physics.md).

## rm.player.get()

`rm.player.get() -> GameObject | nil`

The first active object with a Player Controller, or `nil` when there is none.

## rm.player.lookDirection()

`rm.player.lookDirection() -> Vec3 | nil`

Where the player looks, as a unit vector: the player's turn and the up or down look, not the camera's position. In a third person view this is where the camera looks too. Before the player has moved (the controller starts working in the first frame) it is the way the object faces. `nil` when there is no player.

```lua
function Script:onUpdate(dt)
    local player = rm.player.get()
    if player == nil then return end
    local from = player:getTransform():worldPosition() + Vec3(0, 1.6, 0)
    local hit = rm.physics.raycast(from, rm.player.lookDirection(), 3.0, player)
    if hit then print("looking at " .. hit.object.name) end
end
```