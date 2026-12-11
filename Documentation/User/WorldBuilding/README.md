# World Building

## Overview

World building is how you make the places of your game inside RetroModern: floors, ramps, stairs, walls, roads and fences, and (see [Terrain](../Terrain/README.md)) hills and fields. You do not need to know any modelling. You pick a **shape**, click where it goes, and change its size with handles.

A **shape** is a ready-made piece such as a Box, Ramp, Stairs or Wall. Its **surfaces** (top, sides, bottom, trim) each have a **material**, which is the picture and colour painted on it. Every shape is measured in **metres**, and one texture picture covers one metre by default, so materials look the same size on small and big pieces.

## What it's for

- Blocking out a level quickly with shapes.
- Making rooms, buildings, bridges and platforms.
- Laying roads, walls, fences and boundaries along a line you click.
- Reshaping any shape like clay when a plain shape is not enough.

## Beginner tutorial

Follow [Build Your First Place](../../Tutorials/01-BuildYourFirstPlace.md). It takes about ten minutes.

## Step-by-step workflow

1. **Start.** In an empty scene the Scene View shows a card: **Add Ground** puts an 8 by 8 metre grass platform in front of the camera. The first time you pick a tool, a card in the top right corner says what it does; **Got it** hides it for good, and the bar at the bottom of the view always says how to use the active tool.
2. **Place shapes.** Open the **Shapes** panel, click a picture, then click in the Scene View. The shape sits on the surface under the pointer and snaps to a grid. `[` and `]` turn it. Keep clicking to place more; Esc stops. (This is the **Place** tool, key B.)
3. **Change a shape's size.** Select it and press T for the **Resize** tool: drag the handle on a face to move that face while the opposite one stays. Hold Ctrl to move in steps. Ramps and stairs also have a **slope** dot on their high end (it changes the slope in whole degrees, or 5 degrees with Ctrl), and stairs a dot on the lowest step: drag it to make the steps bigger or smaller, and as many steps as fit are made. The Inspector has the exact sizes and only shows the settings the shape uses (a wall has an opening, stairs have steps). Ramps and stairs show their **Slope** in degrees; changing it changes the height and keeps the length. Platforms and planes show **Detail** as Low, Medium or High; the exact face size is under **More settings**, which stays open or closed the way you left it.
4. **Give surfaces materials.** In the Inspector, **Surface Materials** names each surface after the shape (Slope, Opening, ...). Or drag a material from the Shapes panel (Materials) onto a surface in the Scene View to set just that surface. Your own pictures: drag an image from the Asset Browser onto a surface. Select a material in the Asset Browser to change its colour, image and sides (Ctrl+Z undoes a change). A material that came with an imported model cannot be changed, but **Make editable copy** next to it in the model's details makes one you can.
5. **Shape it like clay.** Press U for the **Brush** tool and drag over a shape to Raise, Smooth, Flatten or Inflate it (hold Ctrl to dig). The first stroke makes the shape **editable**. **Reset to Shape** in the Inspector brings the plain shape back.
6. **Push and pull faces.** Press G for the **Face** tool, click a face, and drag it. Shift+drag builds out a new section.
7. **Line things up.** The toolbar has **Snap**, **Surface** (the Move tool slides objects over what is under the pointer) and **Objects** (sides snap to nearby objects), and an **Arrange** menu to align and space objects evenly. End drops the selection onto the ground. **Repeat** (Y) makes a row or circle of copies.
8. **Roads, walls, fences.** Choose **Create > Path** and a kind. Click in the Scene View to add its points; drag a point to move it; Shift+click the line to add a point in between; Ctrl+click a point to delete it. See **Paths** below.
9. **Save.** File > Save Scene (Ctrl+S) saves the scene and any editable shapes and terrains next to it.

The **?** button on the Scene View toolbar lists every tool and its key.

## Example

The `Projects/Sandbox` sample project has a platform with a ramp, stairs, a curved ramp and an arch, a small house with a door and a window, a fence around the platform, a road, and a hilly terrain with a road that follows the ground. Open it with File > Open Project.

## Paths

A path is one object whose **child objects** are its points, so you can also select, move and delete points in the Hierarchy. The order in the Hierarchy is the order along the path. The Inspector shows the kind, width, height (walls, fences, boundaries), post spacing (fences), **Closed** (join the last point back to the first) and **Follow the Ground** (the path lies on the terrain and shapes under it; a shape counts when its top is at most 1 metre above the path, so a road passes under a bridge). A path with fewer than two points draws nothing. **Edit Points** switches to the Path tool (P).

## Troubleshooting

- **A shape does not appear where I click.** The Place tool puts shapes on the surface under the pointer; click on the ground or another shape, not on empty sky.
- **A key does nothing.** Tool keys only work while the pointer is over the Scene View and no Ctrl or Alt is held.
- **My road climbs over a small object standing on it.** With Follow the Ground on, shapes less than 1 metre above the road count as ground. Move the object off the road, or turn Follow the Ground off and place the points at the height you want.
- **Resizing a shape I brushed does nothing.** After the first brush stroke a shape is editable and no longer follows its sizes; use **Reset to Shape** to get a shape back (the edits can be undone).
- **The console says an editable shape is missing.** The `.rmgeo` file in `Assets/World` was removed; the object shows its plain shape until the file is back.

## Advanced details

- Shapes are generated from their settings; identical shapes share one mesh on the graphics card, so a hundred identical walls cost one mesh.
- Editable shapes can have up to 20,000 faces. Files: `Assets/World/Shape-<id>.rmgeo`. Details for developers: [Developer/WorldBuilding.md](../../Developer/WorldBuilding.md).
- Units: metres, Y is up, a shape's origin is the middle of its bottom.