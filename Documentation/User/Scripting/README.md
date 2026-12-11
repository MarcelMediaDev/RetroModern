# Scripting

## Overview

A **script** is a small Lua program that gives an object behaviour: move it, react to the game, change its settings. You write scripts in any text editor, attach one to an object with the **Script** component, and they run when you press **Play**.

## What it's for

- Moving, spinning or changing things while the game runs (a lift, a door, a light that flickers).
- Giving the same script different settings on different objects (a fast lift and a slow one).
- Looking things up in the scene by name and changing them.

This first version covers objects, transforms, component properties and time. Input, physics queries, audio and events arrive with the next part of scripting; the full list of what scripts can call is in [Scripting/API](../../Scripting/API/README.md).

## Beginner tutorial

1. Open a project (scripts live in the project's `Scripts/Lua` folder).
2. Select an object, choose **Add Component** and pick **Script**.
3. Click **New Script...**, type a name such as `Lift` and press Enter. The editor writes `Scripts/Lua/Lift.lua` from a template and picks it.
4. Press **Play** (Ctrl+P). The object rises, because the template moves it up by **speed** metres per second.
5. Press **Stop**. Open `Lift.lua` in your text editor, change `speed = 1.0` to `speed = 3.0`, save, and press Play again: the file is read each time you press Play.
6. Select the object again: the **Script** component now shows a **speed** field. Change it there to give this object its own speed without touching the file.

## Step-by-step workflow

1. **Write the script.** A script is a Lua file that returns a table with the functions the game calls:

   ```lua
   local Script = {
       properties = { speed = 1.0, label = "lift" },
   }

   function Script:onStart()
       print(self.properties.label .. " is ready")
   end

   function Script:onUpdate(dt)
       local transform = self.gameObject:getTransform()
       transform.position = transform.position + Vec3(0, self.properties.speed * dt, 0)
   end

   return Script
   ```

2. **The functions** are all optional and are called in this order: `onCreate`, `onStart` (once, before the first update), then every frame `onUpdate(dt)` and every physics step `onFixedUpdate(dt)` (`dt` is in seconds), and `onDestroy` when the object is destroyed, its script is changed, or you press Stop.
3. **`self`** is the script's own copy for this object. `self.gameObject` is the object, and `self.properties` holds its settings.
4. **Settings.** Everything in the script's `properties` table (true/false, numbers and text) appears in the Inspector under the Script component, with the value from the file until you change it there. A value typed in the Inspector belongs to that object and is saved with the scene.
5. **Share code** with `require("name")`, which loads `Scripts/Lua/name.lua` (use dots for folders: `require("lib.math")`).
6. **Print** with `print(...)`; it appears in the Console.

## Example

A light that flickers, with its own rate per object:

```lua
local Script = { properties = { rate = 8.0 } }

function Script:onUpdate(dt)
    local on = math.sin(rm.time.elapsed() * self.properties.rate) > 0
    self.gameObject:setProperty("Light", "intensity", on and 4.0 or 0.5)
end

return Script
```

## Troubleshooting

- **The Console shows `onUpdate of 'Lift' failed ...` with a file and line.** The script raised an error. That object stops getting callbacks for the rest of the game (everything else keeps running). Fix the line shown and press Play again.
- **The Inspector shows a red message under Script.** The file could not be read or has an error at its top level; the message gives the file and line. It is checked again when you save the file.
- **A script I changed has no effect.** Scripts are read when you press Play; stop and play again. Changing a script while the game runs is not supported yet.
- **"the object was destroyed".** A variable still holds an object that was destroyed. Check `object:isValid()` before using it.
- **"ran for more than 250 ms".** A callback looped for too long (for example `while true do end`) and was stopped.
- **`os`, `io` or `dofile` is nil.** Scripts run in a sandbox: they cannot touch files or run programs, and `require` only reads the `Scripts/Lua` folder.
- **Settings are not shown for several selected objects.** Select one object to edit its settings; the script itself can be set for all of them at once.

## Advanced details

- One script per object. The script is stored as a project-relative path (`Scripts/Lua/Lift.lua`), not an asset, so the Asset Browser does not list it.
- Setting a new script on an object clears that object's stored settings.
- Values of the wrong type (a number for a text setting) and settings the script no longer declares are ignored, and are kept in the scene until you change the script.
- Objects run in hierarchy order, top to bottom, parents before their children, so the order is the same every time.
- Inactive objects get no callbacks; they keep their script state and carry on when active again.
- Every callback has 250 milliseconds before it is stopped.
- The standalone player (`RetroModernRuntime.exe`) does not run scripts yet; that comes with packaging (Phase 10).
- Details for developers: [Developer/Scripting.md](../../Developer/Scripting.md).
