# The Showcase project

`Projects/Showcase` is a small playable expo that uses the systems of the engine built so far (Phases 0 to 8). Open
`Projects/Showcase/Showcase.rmproject` in the editor and press Play.

The scene, assets and visual scripts are made by code, not by hand: the hidden test `[showcase]` in `Tests/Showcase`
writes `Assets`, `Scenes/Main.rmscene` and the `.rmgraph` files. Run `rm_tests '[showcase]'` to regenerate them, and change
the generator rather than the files. The Lua scripts in `Projects/Showcase/Scripts/Lua` are written by hand.

## Playing it

- **WASD** walk, **Shift** run, **Space** jump, **E** use or inspect, **Esc** frees the mouse so you can click the menu buttons.
- The menu row at the top teleports to the hub or one of the six pavilions. A teleport keeps the direction you were looking.
- Seven stars are hidden around the expo, one per pavilion and a last one on the monument in the hub. The HUD counts them.
- Every exhibit stone shows a title and a text when you look at it and press **E**.

## What is where

| Place | Shows | Roadmap |
|---|---|---|
| Land and hub | Sky, fog, sculpted and painted terrain, roads, fences, walls, hedges, trees and benches, the monument, the signposts | 2 to 4, 7 |
| Shape Gallery | Every shape in the library, surface materials, a platform with a tower of stairs, an arch to walk through | 7 |
| Light Court | Point, spot and directional lights, a spinning cube, textures and materials, a light puzzle that opens the star | 2 to 3, 8.4 |
| Physics Yard | Rigid bodies, triggers, spawners, pushers, a topple watcher, a ferry that carries the player, scripted bodies | 8.1, 8.4 |
| Audio Garden | 3D sound sources, three bells that make a puzzle, a jukebox, music and wind on their buses | 8.2, 8.4 |
| Lua Lab | Scripts with settings, doors, an elevator, events between scripts, a terminal, copies made by a script | 8.4, 8.5 |
| Visual Lab | Visual scripts (`.rmgraph`) for switches, counters, sounds and events | 8.6 |
| Player and HUD | First-person player with footsteps, canvas, panels, text and buttons, the interaction prompt | 8.3, 8.5, 8.7 |
| Models | OBJ and glTF models (stars, trees, key, crystal) and WAV and OGG sounds, imported with the asset pipeline | 6 |

## Reading it as a learning project

- `Scripts/Lua/*.lua` are small, commented examples of the script API. Start with `Door.lua`, `Pickup.lua` and `Spawner.lua`.
- `Scripts/Lua/*.rmgraph` are the visual scripts; open them with **Edit Visual Script** in the Script component.
- The Scene View toolbar has the render look switch between the Authentic PS1 and Modern Low-Poly looks.

## Limits

- The project has no TrueType font; the HUD uses the built-in pixel font.
- A project holds one scene and no prefabs yet, so everything lives in `Main.rmscene`.
- Scripts cannot turn the player, so a teleport cannot change where you look.
- `RetroModernRuntime.exe` cannot open a project yet; play it from the editor.
- Phase 9 (phones, computers, skeletal animation, sequencer) and Phase 10 (packaging, tutorials, autosave) do not exist yet,
  so they are not shown.
- Only the first 16 lights of a scene are used, so the pavilions share that budget.