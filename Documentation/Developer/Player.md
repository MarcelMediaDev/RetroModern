# Player controllers (developer notes)

Phase 8.3. User guide: [User/Player](../User/Player/README.md).

## Pieces

- `Engine/Scene/PlayerComponents.h`: `PlayerControllerComponent` (view, walk, sprint, jump height, look sensitivity and limits, third person camera distance and height; saved like every component, registered in `SceneTypes.cpp` under Gameplay) and the runtime-only `PlayerStateComponent` (yaw, pitch, body yaw, camera distance, warnings), added to the running scene by the system.
- `Engine/Gameplay/PlayerControllers`: `PlayerInput` (move, look in mouse pixels, jump held, sprint) and `updatePlayerControllers(scene, physics, input, seconds)`. A free function, because everything it needs lives in components and the `PhysicsWorld`.
- `Window::setMouseCaptured` (SDL relative mouse mode): hides the cursor and reports only movement through `InputState::mouseDelta`.
- Editor: `GameViewPanel` takes the mouse on a click while the game runs with a player and gives it back on Esc, when the game stops or pauses, or when the panel is hidden; `EditorApplication::onUpdate` turns the keys and the mouse into a `PlayerInput` (W, A, S, D, Space, Shift) only while captured, and `PlayMode::update(dt, input)` passes it on. **Create > Player** (`createPlayerObject`) makes the object with its camera and a cylinder body.

## What a frame does

`PlayMode::update` calls `updatePlayerControllers` after the showcase logic and before the audio update; physics steps and interpolation follow, so the character moves on the next fixed step with the input set here.

1. Active players (the object and everything above it) with a `PlayerControllerComponent`. The first frame stores the yaw of the object's world -Z.
2. `yaw` turns left with negative mouse x (positive yaw is counter-clockwise seen from above, 0 looks along -Z); `pitch` is clamped to the limits. The wish velocity is `forward * move.y + right * move.x` from the yaw, capped at length 1, times the walk or sprint speed. `PhysicsWorld::setCharacterInput` gets it with a jump speed of `sqrt(2 * gravity * jumpHeight)` while jump is held (a character consumes the jump on every step it is on the ground, so holding jumps again on landing).
3. The body (the object's rotation) turns to the yaw in first person; in third person it turns towards the wish direction at 720 degrees per second and keeps its heading when there is no input. Only rotation is written, so the character is not teleported.
4. With the new rotation in the world matrices, the first active `CameraComponent` object below the player gets its world rotation `yaw * pitch`. In third person it is also placed `cameraDistance` behind the pivot (feet plus `cameraHeight`) along the view; a `PhysicsWorld::sphereCast` of radius 0.2 m from the pivot, ignoring the player, shortens the distance, at once when closer and easing back out (8 per second) when free. Local transforms are worked out from the parents' world matrices, so players and cameras can sit under other objects (a scaled or sheared parent would distort them).

## Limitations

- No crouch, head bob, ladders or swimming, no gamepad look, no rebindable keys (scripts, 8.4), no scripting access.
- The standalone runtime does not drive players yet; it would build a `PlayerInput` from its `Input` and call the same function once it has a scene to run (Phase 10).
- Third person has no collision with the camera against moving or character bodies other than what `sphereCast` sees (characters are invisible to it).
- Tested by `Tests/Unit/Gameplay/PlayerControllersTests.cpp` with scripted input (walking, sprinting, turning, pitch and its limit, jump height, third person camera offset, body turning, a wall pulling the camera in). The mouse capture, the key handling and the feel are not tested.
