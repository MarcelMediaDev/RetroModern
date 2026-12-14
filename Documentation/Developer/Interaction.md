# Interaction (developer notes)

Phase 8.5. User guide: [User/Interaction](../User/Interaction/README.md). Script API: [rm.interaction](../Scripting/API/Interaction.md).

## Pieces

- `Engine/Scene/InteractionComponents.h`: `InteractableComponent` (`prompt`, `maxDistance` 0.1 to 10, `enabled`), registered last in `SceneTypes.cpp` (category Gameplay) so the order of existing components in saved scenes does not change. Optional; older scenes load unchanged.
- `Engine/Gameplay/PlayerControllers`: `findPlayer(scene)`, `playerLookDirection(player)` and `playerEyes(player)`. `rm.player` and interaction share them. The eyes are the first active camera below the player in first person (its world position) and feet plus `cameraHeight` in third person, which is the point the third person camera orbits, so the look ray starts in the same place in both views.
- `Engine/Gameplay/Interaction`: `findInteractionTarget(scene, physics)` casts `PhysicsWorld::raycast(eyes, look, kInteractionReach = 10 m, ignore = player)`. Rays skip triggers. From the hit object it walks up the parents to the nearest `InteractableComponent`; that one decides: disabled, inactive or `hit.distance > maxDistance` gives no target (a disabled nearer one is not skipped for one further up, as the nearest thing in the way is what the player sees).
- `ScriptWorld::setFocus(target)` calls `onUnfocus` on the previous target and `onFocus` on the new one when the target changes (`ScriptApiContext::focus` is what `rm.interaction.target()` returns, after checking the object still exists); `ScriptWorld::interact(target, interactor)` calls `onInteract(self, interactor)`. Callbacks go through `State::tell`, which needs a started, enabled, active instance; an object without a script is a valid target and simply has no callbacks.
- `PlayMode::update`: after `updatePlayerControllers` (the player has turned for this frame) it finds the target, stores the prompt (`interactionPrompt()`), calls `setFocus`, and if `keys` (non-null only while the Game View holds the mouse) reports E pressed this frame it calls `interact`. A paused game does none of this.
- Prompt: the editor passes `PlayMode::interactionPrompt()` to `UiBuilder` while the mouse is held, which draws `[E] prompt` as game interface text (8.7, see [UI](UI.md)); a canvas can turn it off. Standalone project interaction and prompts remain part of the gameplay work. `ViewportPanel` draws a floor ring of `maxDistance` around a selected Interactable (a guide; the real test is eyes to hit point).

## Limitations

- The key is fixed to E; no hold-to-use, gamepad or several keys. Rebinding belongs to the input settings work (Phase 10).
- No built-in actions (open, pick up, toggle): scripts do them.
- Only the first active player interacts; there is no split screen.
- Shapes without collision data (for example a mesh renderer with no collider) are not hit by the ray.
- Tests: `Tests/Unit/Gameplay/InteractionTests.cpp` (nearest target, range and reach, away, disabled, inactive, blocked by solids but not triggers, nearer Interactable, parent Interactable through a child's collision, no player, eyes in both views, the three callbacks and `rm.interaction.target` with a script) and a Play session with E in `Tests/Unit/Editor/PlayModeTests.cpp`. The prompt, the ring and the feel are not tried by hand.