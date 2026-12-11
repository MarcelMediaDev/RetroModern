# Physics

## Overview

Physics makes objects behave like solid things while you play: they fall, land, slide, bounce and push each other. Nothing moves while you edit; the simulation starts when you press **Play** and everything goes back to where it was when you press **Stop**.

## What it's for

- Crates, barrels and balls that fall and roll when the game starts.
- Platforms and doors that move and push things out of their way.
- Ground, walls, ramps and terrain that are solid without any setup.

## Beginner tutorial

1. Add a platform: in an empty scene click **Add Ground** on the card in the Scene View.
2. Add a cube: in the **Shapes** panel click the box, then click above the platform to place it. Press W and drag it up a few metres.
3. In the **Inspector**, click **Add Component** and choose **Rigid Body**. Its **Motion** is **Moving**.
4. Press **Play** (Ctrl+P). The cube falls and lands on the platform.
5. Press **Stop**. The cube is back where you put it.

## Step-by-step workflow

1. **Solid world.** Shapes, editable shapes, paths and terrain are solid on their own: they collide exactly as they look. You do not add anything to them.
2. **Make something move.** Add a **Rigid Body** (**Add Component** in the Inspector) and pick a **Motion**:
   - **Static**: never moves. Use it for things that should stay put but need a Collider.
   - **Moving**: falls and is pushed around. Set its **Mass** in kilograms; heavy objects push light ones away. A moving shape collides as its outer hull (as if shrink-wrapped), so the inside of an arch or a hollow is filled in. A moving Sphere shape (the same size on every axis) collides as a perfectly round ball, so it rolls smoothly.
   - **Scripted**: follows its Transform and pushes moving objects out of its way, but nothing pushes it.
3. **Friction and bounce.** **Friction** 0 slides like ice, 1 grips like rubber. **Bounciness** 0 stops dead, 1 bounces back to the height it fell from.
4. **Simple solids.** Objects that are not shapes (models, cameras, empty objects) need a **Collider** component to collide: a **Box**, **Sphere** or **Capsule** (a cylinder with rounded ends). Click **Fit to Object** to size and centre it on what the object draws. Select the object to see the collider's outline in the Scene View. A Collider on a shape replaces the shape's own collision, which is cheaper for moving objects.
5. **Collide as the model itself.** Set the Collider's shape to **Mesh** to make a model collide as its own surface, including every part under it in the Hierarchy (parts with their own Rigid Body or Collider are left out). When the model is Static or Scripted it collides exactly as it looks: things can pass between a statue's legs or under its arms. When it is Moving it collides as its outer hull (as if shrink-wrapped), so those gaps are filled in. For a character that walks around, use a **Capsule**.
6. **Triggers.** Turn on **Is Trigger** on a Collider to make an invisible zone that blocks nothing but notices moving objects that enter and leave it. Triggers are always drawn in the Scene View as a translucent outline, so you can find them. A trigger follows its Transform and never moves by itself, whatever its Rigid Body says. It only notices **Moving** objects, not static or scripted ones. While playing, the Console lists each entering and leaving (for example `'Crate' entered trigger 'Door Zone'`). Scripts will be able to react to these in a later milestone.
7. **Characters.** Add a **Character Controller** (Physics) to an object to make it a character: an upright capsule that walks, slides along walls, climbs steps and slopes, falls and pushes crates, without tipping over. Its feet are at the object's origin, so place the object on the ground. Set **Radius** and **Height** (the capsule is drawn in the Scene View when the object is selected), **Step Height** (the tallest step it walks up), **Max Slope** (steeper ground it slides down), **Gravity** and **Push Strength**. The object's rotation and scale do not change the capsule. A character does not need a Rigid Body or Collider. It notices triggers like a moving object does. Nothing steers it yet: the player controllers (next milestone) and scripts will, so for now a character only stands and falls.
8. **Play.** Press **Play** to try it. Changes made while playing are thrown away on **Stop**.

## Example

A ball rolling down a ramp: place a **Ramp** shape, then place a **Sphere** shape at its top and give the sphere a **Rigid Body** (Moving, Friction 0.5). Press Play and the ball rolls down and off the end.

## Troubleshooting

- **The Console says an object "has a Rigid Body but nothing to collide as".** It is not a shape and has no Collider. Add a **Collider** and click **Fit to Object**.
- **A moving object falls through the ground.** Check that the ground is a shape, path or terrain, or has a Collider, and that it is active.
- **The Console says an object "has a Mesh collider but draws no mesh".** Neither it nor anything under it has a Mesh Renderer with a loaded mesh. Check the model's mesh, or pick another Collider shape.
- **Terrain with a Moving rigid body does not fall.** Terrain cannot move; it stays still and the Console says so once.
- **Objects rest slightly into the ground.** Resting bodies may sink up to 2 cm into what they rest on; this keeps stacks steady.

## Advanced details

- The simulation runs 60 times a second, whatever the frame rate; moving objects are drawn between their last two positions so motion stays smooth.
- Moving a Moving object's Transform from outside the simulation puts it there at rest.
- Objects scaled to zero on an axis do not collide. Spheres use the largest scale axis; capsules use the largest across and the height axis.
- The engine also tells game code when objects start and stop touching, and can ask what lies along a line (a ray) or a swept ball. Nothing in the editor uses these yet; the interaction system and scripts will.
- A character is not found by rays and does not trigger touch events, but it does enter and leave triggers. A crate lower than the character's step height is walked over instead of pushed.
- Not yet available: steering a character (player controllers) and scripts. They come in the next Phase 8 milestones (see `ROADMAP.md`). Details for developers: [Developer/Physics.md](../../Developer/Physics.md).
