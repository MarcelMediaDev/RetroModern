# Scripting (developer notes)

Project save erasure uses the same three-slot resolver as reads and writes. The script owns confirmation. Pass the original nonempty bytes and check the result before changing the book display.

## Scene colour

Each ScriptWorld keeps its own [desaturation amount](../Scripting/API/Scene.md#rmscenesetdesaturationamount). `applyPresentation` copies it to the frame after resolving the scene preset. Changing scenes creates a fresh world in normal colour. No preset or saved data changes.

## Scene changes

An accepted request carries a path and optional integer to the next ScriptWorld. Both hosts consume the two together. A zero-time update establishes the destination camera and presentation without replaying input. Only request relative mouse input while the active mode owns camera movement. Clear the request on maps and pause.

Phase 8.4.1 (the core), 8.4.2 (the gameplay API) and 8.4.3 (spawning, the player, log, reload). User guide: [User/Scripting](../User/Scripting/README.md). Reference of what scripts can call: [Scripting/API](../Scripting/API/README.md).

## Pieces

- `Engine/Scene/ScriptComponents.h`: `ScriptComponent { std::string script; ValueTable values; }`, registered in `SceneTypes.cpp` (category Scripting). `script` is a project-relative path such as `Scripts/Lua/door.lua` (or `door.rmgraph`), not a GUID: the asset database scans only `Assets`.
- `PropertyType::Table` (`TypeInfo.h`): `ValueTable` = `std::map<std::string, std::variant<bool, double, std::string>>`. Saved by `SceneSerializer` as a JSON object (entries must be boolean, number or string), checked by `checkProperty` (numbers finite). The generic Inspector row only shows the number of entries; the Script drawer edits it. `Script.values` is the only user.
- `Engine/Scripting/` (the only code that includes Lua and sol2; `rm_dep_lua` and `sol2::sol2` are linked privately into `rm_engine`):
  - `ScriptInfo.h`: public. `kScriptFolder`, `resolveScriptPath` (empty, absolute, `..`, outside `Scripts/Lua` or not `.lua` or `.rmgraph` fail) and `readScriptInfo` (runs a script's top level in a sandbox with an empty `rm` table and returns its declared `properties`, sorted by name; the editor uses it for the Inspector).
  - `ScriptSandbox` (internal): the Lua state. Opens base, coroutine, string, table, math and utf8 (the debug library is opened only to take `debug.traceback`, then removed), removes `dofile`/`loadfile`, replaces `print` (log category `Script`) and `require`. `require(name)` accepts letters, digits, `_`, `-` and dots only, maps dots to folders below `Scripts/Lua`, caches and detects cycles. A count hook every 10,000 VM instructions raises an error when a call has run over 250 ms (`startBudget()` before each protected call).
  - `ScriptApi` (internal): `bindScriptApi` adds `rm.scene`, `rm.time` and the `Vec3`, `Quat`, `Transform` and `GameObject` usertypes. `ScriptObject{context, Guid}` resolves through `Scene::findByGuid` on every use and throws `the object was destroyed`; so does `ScriptTransform`. Properties are read and set through `ComponentRegistry` (`toLua` / `fromLua` per `PropertyType`; `Table` is refused); after a set `TypeInfo::check` runs and the old value is put back with the reason if it fails, as the Inspector does. C++ exceptions thrown by bound functions become Lua errors.
  - `ScriptWorld`: the public class (no Lua types in its header). `update(dt)` walks the hierarchy depth-first (parents first), ends instances whose object is gone or whose script changed, creates instances for active objects with a script (`onCreate`), calls `onStart` on the new ones, then `onUpdate` on all started ones. `fixedUpdate(dt)` calls `onFixedUpdate`. Inactive objects keep their instance and get no callbacks. The destructor calls `onDestroy` on what is left. Each callback is a protected call with `debug.traceback` as message handler; an error is logged (`Script`, error level: callback, object name, message with file:line and traceback) and `disabled` is set, so only that instance stops. A script file that fails to load is reported once (cached) and its instances are created disabled, so nothing is retried each frame.
- An instance `self` is a table whose metatable `__index` is the module table, with `gameObject` and `properties` (the module's `properties` table with `ScriptComponent::values` overriding entries of the same type) set on it.
- `Editor/Application/PlayMode`: owns one `ScriptWorld` per session, made after the play copy with `EditorContext::projectRoot`; `update` runs it after the showcase logic and before the player controllers; `fixedUpdate` runs its fixed callbacks before the physics step; `stop` destroys it first, while the objects it works on still exist.
- `Editor/Inspector/ScriptDrawer`: the Script component's drawer. The picker lists `Scripts/Lua/**/*.lua` and `*.rmgraph`; choosing sets `script` and clears `values` in one `SetPropertiesCommand` (a `CommandGroup` for several objects). **New Script...** writes a template and chooses it. Settings rows exist for one inspected object (a table is replaced as a whole; a continuous edit merges into one undo step as for other properties). The info is cached by file modification time; a failure shows its message.

## Gameplay API (8.4.2)

- `ScriptWorld(scene, registry, projectRoot, ScriptServices{physics, audio})`: the services are plain pointers that must outlive the world; a null one makes the matching `rm.*` area raise `physics is not running` / `audio is not running`. `ScriptApiContext` (internal) carries them with the scene, registry, the frame's `const InputState*` and the times. `update(dt, input)` sets the input for that frame and the fixed steps after it.
- `ScriptGameplayApi.cpp` binds `rm.input`, `rm.physics` and `rm.audio` with `bindGameplayApi`; arguments are checked before the engine is called (finite numbers, rays with a direction and distance, volumes, bus and key names) and failures are Lua errors with a message that says what to change. Key and mouse names are `Engine/Input/InputNames` (`keyFromName`, `mouseButtonFromName`; case-insensitive; the tables are checked against `enumCount` by `static_assert`, so a new key must be named).
- Physics callbacks: `PlayMode::fixedUpdate` runs `ScriptWorld::fixedUpdate`, `PhysicsWorld::step`, then `ScriptWorld::physicsStepped()`, which walks `PhysicsWorld::events()` and calls `onTriggerEnter/Exit` and `onCollisionEnter/Exit` for both objects of each event (for a trigger event `first` is the trigger and `second` the mover). An instance is called only if it is started, works, is active in the hierarchy, and the other object is still alive.
- `ScriptEvents` (`rm.events`): listeners are stored with the owning instance's GUID (the instance whose callback was running when `on` was called, set by a `Scope` in `ScriptWorld::call`). `emit` snapshots the listener ids, skips removed or non-receiving owners, calls each with the traceback handler, and reports a failure through the world, which disables the owner and removes its listeners. Depth limit 8.
- Input capture: `EditorApplication` allows the Game View to capture the mouse for a play copy that has a player or a script (`PlayMode::wantsInput`), and passes the input state to `PlayMode::update` only while captured.
- A character with a PlayerController is set by `updatePlayerControllers` after the scripts every frame, which overrides `setCharacterInput` from scripts.

## Spawning, player, log and reload (8.4.3)

- `ScriptSpawnApi.cpp`: `rm.scene.create`, `GameObject:clone`, `addComponent`, `removeComponent`, added to the usertype and `rm.scene` by `bindSpawning` (called from `bindScriptApi`). A clone copies the subtree with `ComponentRegistry::copyComponents` (new GUIDs, `setParent(parent, false)` keeps local transforms), makes the root active and top-level, then applies the optional position and rotation. Editable shape and terrain data are shared with the original (the editor's Duplicate gives copies their own; scripts do not). `ScriptApiContext::spawned` counts new objects against `kMaxSpawnsPerFrame` (1000); `ScriptWorld::update` and `fixedUpdate` reset it. Objects made mid-frame are not in the frame's snapshot of scripted objects, so their instances start next update. Components that are Transform or scene-managed cannot be added or removed.
- `rm.player` (`ScriptGameplayApi.cpp`) finds the first active `PlayerControllerComponent` and reads `PlayerStateComponent` (yaw and pitch) for the look direction; it never writes. `rm.log` (`ScriptApi.cpp`) uses the `tostring` that exists when the API is bound, so a script replacing `tostring` does not change it.
- Prefabs: `PrefabLibrary` and `instantiatePrefab` exist but nothing in the editor or project loads prefabs, so spawning from a prefab is not offered; cloning a prepared object is the mechanism until prefabs are wired into the asset system.
- Editor: `Platform::openFileWithDefaultProgram` (SDL_OpenURL with a percent-encoded file URL) behind the Script drawer's **Open in Editor**; `PlayMode::reloadScripts` behind the **Reload Scripts** toolbar button. Neither the button nor the OS hand-over is tried by hand.

## Interaction callbacks (8.5)

- `ScriptWorld::setFocus` and `interact` (see [Interaction](Interaction.md)) call `onFocus`, `onUnfocus` and `onInteract` through `State::tell`, the shared "call a callback if the instance is started, enabled and active" helper that `meet` (physics callbacks) now uses too. `rm.interaction.target()` is in `ScriptGameplayApi.cpp` and reads `ScriptApiContext::focus`.

## Visual scripts (8.6)

A `.rmgraph` file in `Scripts/Lua` is compiled to Lua when it is loaded, so `resolveScriptPath`, `readScriptInfo` and `ScriptSandbox::run` accept both kinds and nothing else in the script world knows the difference. See [Visual scripting](VisualScripting.md).

## Limitations

- Without development reload, scripts are read once per `ScriptWorld`: a Play session, or after `PlayMode::reloadScripts()`, which replaces the world (the old one calls `onDestroy` first) and so loses all script state; the scene keeps what scripts did to it.
- One script per object; settings of a single object at a time in the Inspector.
- `RetroModernRuntime --project` runs scripts from the project. In both hosts `rm.scene.requestLoad` queues a validated scene path. A successful load replaces the active script world.
- No debugger, no breakpoints, no coroutine scheduler; coroutines exist in the language but the engine does not drive them.
- The time limit counts wall-clock time and is checked every 10,000 instructions, so a very slow C function called from a script is not interrupted.
- Output of `print` is the log's Info level; `rm.log.warn` and `error` give the other levels.
- Gameplay API tests: `Tests/Unit/Scripting/ScriptGameplayTests.cpp` (shared setup in `ScriptStage.h`, `Tests/TestSounds.h`), `Tests/Unit/Input/InputNamesTests.cpp`, and a Play session in `PlayModeTests.cpp`. Keys in the Game View and real audio output are not tried by hand.
- Scripts can read named controller button presses. Named actions, rebinding and script reparenting are still unavailable.
- Tested headless by `Tests/Unit/Scripting/ScriptWorldTests.cpp` (callback order, world end, inactive objects, an error disabling one instance, load failures, sandbox and `require`, path rules, settings and overrides, scene round trip, moving an object, finding and destroying, properties and their checks, the time limit, a changed script) and `Tests/Unit/Editor/PlayModeTests.cpp` (a script running on the play copy only, paused, ending on stop; no project). The Inspector drawer and the Console output have not been tried by hand.

## Development reload

Application routes project changes to the host and running guest. ScriptSandbox records input fingerprints including require dependencies. Without required modules only directly changed behavior files participate. Shared modules invalidate the entire script world conservatively. A fresh require cache and isolated environment stage the replacement. ScriptWorld validates callbacks, copies supported instance fields and prepares every candidate before swapping any lookup table. It retains the previous cache on failure. See [migration callbacks](../Scripting/API/Callbacks.md) for limitations. The explicit Editor Reload Scripts button still replaces the world.
