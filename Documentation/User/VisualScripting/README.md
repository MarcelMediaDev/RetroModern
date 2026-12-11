# Visual scripting

## Overview

A **visual script** is a graph of boxes (nodes) joined by lines. It does the same job as a Lua script, without typing code: when something happens (the game starts, a button is clicked, the player uses an object), the nodes after it run one after another.

A visual script is a file with the ending `.rmgraph` in the project's `Scripts/Lua` folder. You attach it with the same **Script** component as a Lua script, and the engine turns it into Lua when the game runs.

## What it's for

- Making simple behaviour (print a message, open a door, spawn something, play a sound) without learning Lua.
- Seeing what an object does as a picture.
- Learning how scripts are built before moving on to Lua: the **Lua** tab shows the code your graph becomes.

## Beginner tutorial

1. Open a project and select an object.
2. **Add Component** > **Script**, then click **New Visual Script...**, type a name (for example `Hello`) and press Enter.
3. The **Visual Script** window opens with a starter graph: **On Start** joined to **Print** ("Hello from a visual script").
4. Press **Play** (Ctrl+P). The Console shows the message. Press **Stop**.
5. In the Visual Script window, right-click an empty part of the canvas, type `branch` and click **Branch**. Drag from the little arrow on the right of **Print** to the arrow on the left of **Branch**: the line means "after Print, do Branch".
6. Press **Ctrl+S** (or **Save**), then **Play** again.

## Step-by-step workflow

### Nodes and lines

- **Right-click the canvas** to add a node. Type to search, or use the categories.
- **Arrows** (white) are the order things happen in. A node runs when the arrow into it is reached, then continues along its arrow out. Each arrow out can go to one place; use **Sequence** to do several things.
- **Circles** carry values (numbers, text, true/false, objects, vectors). Drag from a circle to another circle to connect them. An unconnected value input shows a small box where you can type a value; for inputs that take anything, the little button beside it switches between a number (`123`), text (`abc`) and true/false (`T/F`).
- Drag a node by its title to move it. Select and press **Delete**, or right-click, to remove nodes and lines. Right-click a line to delete it.
- **Show All** fits the whole graph in the window. Mouse wheel zooms; dragging the empty canvas pans.
- **Undo** and **Redo** (Ctrl+Z, Ctrl+Y or Ctrl+Shift+Z while the window is focused) step through your edits. **Save** is Ctrl+S. Play and **Reload Scripts** save an edited graph first.

### The nodes

| Category | Nodes |
|---|---|
| Events | On Start, On Update (gives the time since last frame), On Click, On Interact (gives who used it), On Trigger Enter / Exit (gives the other object), On Focus, On Unfocus |
| Flow | Branch (if), Sequence, For Loop (first to last, with index), While Loop |
| Variables | Get Variable, Set Variable |
| Values | Number, Text, True / False |
| Math | Math (add, subtract, multiply, divide, remainder, power, smaller, larger), Function (negate, abs, floor, ceil, round, square root, sin, cos), Random, Make Vector, Break Vector |
| Logic | Compare, And / Or, Not, Join Text |
| Objects | This Object, Player, Find Object, Is Valid, Get Property, Set Property, Clone Object, Destroy Object, Set Active |
| Audio | Play Sound (a sound asset's GUID), Play Audio Source (an object's Audio Source) |
| Debug | Print |

You can have several nodes for the same event; they all run, in the order of their node numbers. A node you have not joined to an event does nothing.

### Variables

The **Variables** tab lists the graph's variables: a name, a type (number, text, true/false) and a starting value. They appear in the **Script** component's settings like the `properties` of a Lua script, so each object can have its own value. **Get Variable** and **Set Variable** choose a variable from a list. Renaming a variable updates the nodes that use it.

### Problems

A graph with a problem (a line from a missing node, a loop of arrows that never ends, a variable that was removed) does not run. The Visual Script window shows a one-line summary under the canvas, the **Problems** tab (the **Lua** tab while there are none) lists them, the nodes with a problem have a red border, and the Console reports them once when you press Play.

## The Sandbox examples

The **Sandbox** project has a Player and five visual scripts to open and copy from (in `Scripts/Lua`). Press Play and look through the player's camera:

| Script | On object | What it shows |
|---|---|---|
| `Welcome` | the `Banner` text at the bottom | Puts a variable's text into the object's own text on **On Start**. |
| `Stopwatch` | the `Timer` text, top left | Adds the frame time to a variable on **On Update** and shows it with **Join**. |
| `ClickCounter` | the `Click Button`, top middle | **On Click** adds 1 and writes "Clicks: N" into another object found by name. Press **Esc** first to get the mouse back. |
| `Bobbing` | the brick `Bobbing Cube` | Remembers its start position, then moves up and down with **Sin** every frame. `speed` and `height` are settings. |
| `LampSwitch` | the wooden `Lamp Switch` | Walk up and press **E**: **On Interact** flips a true/false variable, turns the `Lamp` light on or off and writes "Lamp: ON/OFF" at the top right. |
## Common problems

- **Nothing happens on Play.** The graph needs an event node (such as **On Start**) with an arrow leading out of it, and the Script component must have the graph picked.
- **"The visual script has problems".** Open the **Problems** tab and fix the listed nodes (they have a red border).
- **A value is `0` or empty.** An unconnected value input uses the typed value shown in its box.
- **Error line numbers.** Lua errors in the Console count lines of the text shown in the **Lua** tab.

## Limitations

- No custom functions, no waiting or timers, and no events from one graph to another yet. For those, write a Lua script.
- One script per object: an object uses either a `.lua` file or a `.rmgraph`.
- Up to 4000 generated statements per graph.

## Related

- [Scripting](../Scripting/README.md) for Lua scripts and the properties/settings model.
- [Scripting API](../../Scripting/API/README.md)
