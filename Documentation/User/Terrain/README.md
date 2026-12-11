# Terrain

## Overview

**Terrain** is a large piece of ground you can raise into hills, dig into valleys and paint with different surfaces. It is made of a grid of points; each point has a height, and each square of the grid has one of four **layers** (a layer is a material such as Grass or Rock).

## What it's for

Outdoor spaces: fields, hills, paths over uneven ground. For floors, rooms and buildings use [shapes](../WorldBuilding/README.md) instead.

## Beginner tutorial

1. Choose **Create > Terrain > Medium (128 m)**. A flat green square appears and the **Terrain** tool turns on.
2. In the Scene View, hold the left mouse button and drag over the ground. It rises under the brush. Hold Ctrl while dragging to dig instead.
3. In **Tool Settings**, change **Size** and **Strength**. `[` and `]` also change the size.
4. Choose **Smooth** and drag over a rough spot to soften it.
5. Choose **Paint**, pick **Layer 3 (Rock)** and drag over the steep parts.
6. Press Ctrl+Z if you do not like a stroke; one drag is one undo step.

## Step-by-step workflow

- **Raise:** lifts the ground under the brush (Ctrl lowers it).
- **Smooth:** averages the heights so bumps even out.
- **Flatten:** pulls the ground toward one height. Ctrl+click on the ground picks the height; otherwise it levels to where your stroke began.
- **Set Height:** sets every point under the brush to the height you type.
- **Paint:** gives the squares under the brush one of the four layers. The four layers use the four materials in the **Surface Materials** component (Grass, Dirt, Rock, Sand to start with, shown as Layer 1 to 4); change a material there and every square of that layer changes.
- **Detail** (Inspector) sets how far apart the points are: 0.5, 1, 2 or 4 metres. Smaller is finer but heavier. **Reset to Flat** levels the whole terrain (undoable).
- **Roads over terrain:** make a road with **Create > Path > Road** and keep **Follow the Ground** on; editing the hills under it reshapes the road.

### Heightmaps

A **height image** is a greyscale picture where black is low and white is high. In the Inspector's **Height image** row set what black and white mean in metres, then **Import...** a PNG (8 or 16 bit) or a square RAW16 file. The picture decides how many points the terrain has; the size on the ground stays. **Export** writes `Exports/Terrain-<id>.png` and `.raw` into your project and prints the height range in the Console.

## Example

`Projects/Sandbox` contains a 64 metre terrain with three hills, a rock-painted summit and a road that follows the ground.

## Troubleshooting

- **The terrain is white or has holes for a moment after a big stroke.** Large edits are built a few pieces per frame; the old picture stays until the new one is ready.
- **Import says a point spacing is too large.** The picture would spread its points more than 16 m apart; use a bigger picture or a smaller terrain.
- **Objects fall through it when I play.** Terrain has no collision yet.
- **The terrain is missing after I opened the project.** The `.rmterrain` file in `Assets/World` was removed or damaged; the Console names it.

## Advanced details

- Up to 512 x 512 squares, points up to 16 m apart, heights within 2000 m either way.
- Not available yet: collision, joining several terrains, holes, noise and erosion brushes, smooth blending between layers (layers have hard edges).
- Files: `Assets/World/Terrain-<id>.rmterrain`. Developer details: [Developer/WorldBuilding.md](../../Developer/WorldBuilding.md).