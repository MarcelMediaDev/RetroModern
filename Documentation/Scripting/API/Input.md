# rm.input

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
