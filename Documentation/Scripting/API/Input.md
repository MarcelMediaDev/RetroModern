# rm.input

## rm.input.rightStick()

Read both axes with `local x, y = rm.input.rightStick()`. Apply a dead zone and multiply stick turn speed by elapsed seconds. Mouse deltas already represent displacement.

Reads the keys and the mouse. Scripts see the same input the player controller does: only while the Game View has captured it (click in the Game View; Esc gives it back). Without capture every function answers "nothing pressed". Named actions come later; for now keys are read by name.

**Key names** are not case sensitive: `A` to `Z`, `Num0` to `Num9`, `F1` to `F12`, `Escape`, `Enter`, `Tab`, `Backspace`, `Space`, `Minus`, `Equals`, `LeftBracket`, `RightBracket`, `Backslash`, `Semicolon`, `Apostrophe`, `Grave`, `Comma`, `Period`, `Slash`, `CapsLock`, `Insert`, `Delete`, `Home`, `End`, `PageUp`, `PageDown`, `Up`, `Down`, `Left`, `Right`, `LeftShift`, `RightShift`, `LeftCtrl`, `RightCtrl`, `LeftAlt`, `RightAlt`.

**Mouse button names:** `Left`, `Middle`, `Right`, `X1`, `X2`.

An unknown name raises an error that says so.

"Pressed" and "released" are true only in the frame the change happened. They are meant for `onUpdate`; in `onFixedUpdate` a press can be missed, because several frames can pass between two fixed steps, so read `isKeyDown` there.

## rm.input.isKeyDown(key)

`rm.input.isKeyDown(key: string) -> boolean`

Whether the key is held.

## rm.input.wasKeyPressed(key)

`rm.input.wasKeyPressed(key: string) -> boolean`

Whether the key went down this frame.

## rm.input.wasKeyReleased(key)

`rm.input.wasKeyReleased(key: string) -> boolean`

Whether the key went up this frame.

## rm.input.isMouseDown(button)

`rm.input.isMouseDown(button: string) -> boolean`

Whether the mouse button is held.

## rm.input.wasMousePressed(button), rm.input.wasMouseReleased(button)

`rm.input.wasMousePressed(button: string) -> boolean`
`rm.input.wasMouseReleased(button: string) -> boolean`

Whether the button went down, or up, this frame.

## rm.input.wasGamepadPressed(button)

`rm.input.wasGamepadPressed(button: string) -> boolean`

Reports a new press on the active controller. Names are case-insensitive and use button positions. `"South"` is Xbox A or PlayStation Cross. Menu buttons include `"East"`, `"Start"`, `"DpadLeft"` and `"DpadRight"`. Unknown names raise an error.

```lua
if rm.input.wasKeyPressed("Left") or rm.input.wasGamepadPressed("DpadLeft") then
    self:select(self.selected - 1)
end
```

## rm.input.pointer()

`rm.input.pointer() -> {x: number, y: number, aspect: number, down: boolean} | nil`

Reports the pointer over the rendered scene. Coordinates run from −1 to 1 with Y increasing upward. `aspect` is the aspect ratio of the rendered camera image, and `down` reports the primary button. Returns nil outside the image, including letterbox bars and the editor panels around the Game View. A Play session with relative mouse capture also returns nil.

The TNRF front end constructs its selection ray from these coordinates, the camera field of view and the camera rotation.

```lua
local pointer = rm.input.pointer and rm.input.pointer()
local halfHeight = math.tan(self.fov * 0.5)
if pointer then
    local direction = self.camera.rotation * Vec3(
        pointer.x * pointer.aspect * halfHeight, pointer.y * halfHeight, -1)
    -- Test the ray against the menu props starting at self.camera.position.
end
```

## rm.input.mouseDelta()

`rm.input.mouseDelta() -> number, number`

How far the mouse moved this frame, in pixels: `dx` (right is positive) and `dy` (down is positive).

## rm.input.mouseWheel()

`rm.input.mouseWheel() -> number, number`

How far the wheel turned this frame: horizontal, then vertical (away from you is positive).

```lua
function Script:onUpdate(dt)
    if rm.input.wasKeyPressed("Space") then
        print("jump")
    end
    local dx, dy = rm.input.mouseDelta()
    if rm.input.isMouseDown("Right") then
        self.gameObject:getTransform().rotation = Quat.fromEuler(0, -dx * 0.2, 0)
    end
end
```

## Continuous controller input

`local x, y = rm.input.leftStick()` reads both left-stick axes. Apply the desired dead zone in the game. `rm.input.isGamepadDown(name)` tests a held button using the same names as `wasGamepadPressed`.
