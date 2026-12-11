# Interaction

## Overview

An **Interactable** is an object the player can use: look at it, and a prompt such as "[E] Open" appears; press **E** and the object's script reacts. Doors, switches, pickups, levers and people to talk to are all Interactables; what happens is up to the script.

## What it's for

- Doors, buttons, chests, pickups and anything else the player "uses".
- Telling the player what pressing E will do, before they do it.

## Beginner tutorial

1. Make a player (**Create > Player**) and some ground, as in the [Player guide](../Player/README.md).
2. Create a box in front of the player (**Create > Shapes > Box**). Boxes have a collision on their own.
3. Select the box, choose **Add Component > Interactable** and set **Prompt** to `Open`.
4. Make a file `Scripts/Lua/door.lua` in your project with:

   ```lua
   local Script = {}

   function Script:onInteract(player)
       self.gameObject.active = false   -- the door "opens" by disappearing
   end

   return Script
   ```

5. Add a **Script** component to the box and set it to `Scripts/Lua/door.lua`.
6. Press **Play**, click in the Game View, walk up to the box and look at it. **[E] Open** appears near the bottom of the view (it is drawn by the game interface, see [UI](../UI/README.md)). Press **E**: the box disappears.

## Step-by-step workflow

1. **What can be used.** The player looks along a line from its eyes (the camera in first person, the point the camera orbits in third person). The first solid thing the line hits is the candidate. If it, or an object above it in the hierarchy, has an Interactable, that is the target. So an Interactable on a parent object works through the collisions of its children.
2. **Interactable settings.**
   - **Prompt** is the text shown, after "[E]".
   - **Max Distance** is how close the player must be, in metres, measured from the eyes to the spot being looked at (up to 10). The ring drawn on the floor around a selected Interactable shows it roughly.
   - **Enabled** off hides the prompt and ignores E. A script can switch it with `setProperty("Interactable", "enabled", false)`, for example for a locked door.
3. **Solid things in the way.** A wall between the player and the object blocks it. Triggers do not block the line and are never the target, so use a normal collision on the object itself.
4. **The script.** Define any of these on the object's script (see [Scripting callbacks](../../Scripting/API/Callbacks.md)):
   - `onFocus(self)`: the player started looking at the object (for example, to make it glow).
   - `onUnfocus(self)`: the player looked away, got too far, or the object was disabled.
   - `onInteract(self, interactor)`: the player pressed E. `interactor` is the player's object.
5. Other scripts can ask what the player is looking at with `rm.interaction.target()` (see [rm.interaction](../../Scripting/API/Interaction.md)).

## Example

A switch that turns a light on and off and changes its own prompt:

```lua
local Script = { properties = { lamp = "Lamp" } }

function Script:onStart()
    self.lamp = rm.scene.find(self.properties.lamp)
end

function Script:onInteract(player)
    local on = self.lamp:getProperty("Light", "intensity") == 0
    self.lamp:setProperty("Light", "intensity", on and 2.0 or 0.0)
    self.gameObject:setProperty("Interactable", "prompt", on and "Turn off" or "Turn on")
end

return Script
```

## Troubleshooting

- **No prompt appears.** The game must be running and you must have clicked in the Game View (the prompt shows while the game has your mouse). The object needs a collision (a Shape, a Collider or a mesh collider), the **Interactable** must be enabled and close enough, and nothing solid may be in front of it. A trigger collider is never hit.
- **The prompt shows but E does nothing.** The object needs a **Script** whose file defines `onInteract`. A script error appears in the Console and stops that script.
- **I can use it through a wall's edge / from too far.** Max Distance is measured to the surface you look at, not to the object's centre.
- **The prompt does not show in the exported game.** The prompt is part of the game interface, which the editor draws; the standalone runtime has no scene to run until Phase 10.
- **I want the prompt gone or somewhere else.** Turn **Interaction Prompt** off on the **Canvas** to hide it (then draw your own with a UI Text and `onFocus` / `onUnfocus`).

## Advanced details

- The key is **E** and cannot be changed yet (rebinding comes with the settings work in Phase 10).
- Interaction is checked every frame after the player has turned. Only one object is the target at a time.
- Hold-to-use, several use keys, gamepads and built-in actions (open, pick up) are not part of this system; scripts build them.
- Details for developers: [Developer/Interaction.md](../../Developer/Interaction.md).