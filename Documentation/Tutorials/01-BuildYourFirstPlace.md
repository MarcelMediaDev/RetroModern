# 01 - Build Your First Place

In about ten minutes you will make a small place: a platform with a ramp and stairs, a little house with a door, a fence and a road, and then a hill beside it. You need no earlier experience.

## 1. A project and some ground

1. Start RetroModern and choose **New Project**. Name it and create it.
2. The Scene View shows a card, "This scene is empty". Click **Add Ground**. A grass platform appears in front of you.
3. Hold the right mouse button and press W A S D to fly around it. Press F with the platform selected to look at it.

## 2. A ramp and stairs

1. In the **Shapes** panel click **Ramp**. Move the pointer over the platform; a ghost shows where it will go. Click to place it. Click again to place another, press Esc when done.
2. Click **Stairs** and place them beside the ramp.
3. Press Q to go back to selecting. Click the ramp, then press T and drag a handle to make it longer.
4. With the ramp selected, the Inspector shows **Surface Materials**. Set **Top** to **Wood Planks**.

## 3. A small house

1. Place four **Wall** shapes so they meet in a square. While placing, press `]` to turn the wall (15 degrees a press, six presses make a quarter turn).
2. Select the front wall. In the Inspector set **Opening** to **Door**. Another wall can have a **Window**.
3. Drag the **Brick** material from the Materials section of the Shapes panel onto a wall in the Scene View. Repeat for each wall.

## 4. A fence and a road

1. Choose **Create > Path > Fence**. Click the four corners of the platform; the fence builds as you go.
2. In the Inspector tick **Closed** so the last corner joins the first.
3. Choose **Create > Path > Road** and click a line of points across the platform. Drag a point to bend the road. Shift+click the road to add a point in between. Ctrl+click a point to remove it.

## 5. A hill

1. Choose **Create > Terrain > Small (64 m)**. Use **Raise** to drag out a hill and **Paint** with **Layer 3** for rock on top.
2. Select the road and drag its points onto the hill. **Follow the Ground** is on, so the road climbs it.

## 6. Save and come back

1. Press Ctrl+S.
2. Close the project and open it again from the welcome screen. Everything is where you left it.

If you get stuck, press the **?** button on the Scene View for the keys, or open `Projects/Sandbox` to see a finished example.

Next: read [World Building](../User/WorldBuilding/README.md) and [Terrain](../User/Terrain/README.md).