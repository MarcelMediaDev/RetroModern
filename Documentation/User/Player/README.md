# Player

## Overview

The **Player Controller** makes an object the player: while the game runs you walk it around with the keyboard, look with the mouse, run and jump. It can look out of the player's eyes (first person) or watch the player from behind (third person).

## What it's for

- Walking around your level to try it out as a player.
- First person games (exploring, shooters) and third person games (platformers, adventures).

## Beginner tutorial

1. Build some ground to stand on (**Create > Shapes > Box**, made wide and flat, or the starter ground).
2. Choose **Create > Player**. A player appears with a body, a camera at its eyes and the two components it needs, **Character Controller** and **Player Controller**. Lift it a little above the ground so it can land.
3. Make sure no other camera has **Primary** ticked, so the game is seen through the player's camera.
4. Press **Play** (Ctrl+P) and **click in the Game View**. The mouse disappears and now steers the player:
   - **W, A, S, D** walk, **Space** jumps, **Shift** sprints, and the **mouse** looks around.
   - **Esc** gives you the mouse back; press **Stop** (or Ctrl+P) to end the game.
5. Select the player and change **View** to **Third Person** in the Inspector, then play again.

## Step-by-step workflow

1. **Needs.** The object needs a **Character Controller** (it does the walking, climbing steps and falling) and a **Camera** somewhere below it in the hierarchy (it can be a child or deeper). The first active camera below the player is the one that moves. The Console warns once if one is missing.
2. **View.**
   - **First Person** looks through the camera where you placed it, which is the player's eyes. Put the camera at the height of the eyes (the Create menu puts it 20 cm below the top of the head). The player turns with the mouse.
   - **Third Person** puts the camera behind the player, **Camera Distance** metres away, orbiting a point **Camera Height** metres above the feet. It moves closer when a wall is in the way so you never look through it. The player turns towards where it walks, and the mouse turns the camera around it.
3. **Speeds.** **Walk Speed** and **Sprint Speed** are in metres per second. **Jump Height** is how high a jump reaches in metres; hold **Space** to jump again as soon as you land.
4. **Looking.** **Look Sensitivity** is the degrees turned for every pixel the mouse moves. **Look Down Limit** and **Look Up Limit** stop the view from flipping over (80 degrees by default).
5. When the game starts the player looks along its own -Z direction, so rotate the object in the Scene View to choose where it starts out facing.

## Example

A tall, slow explorer: **Walk Speed** 2.5, **Sprint Speed** 4, **Jump Height** 0.5, **View** First Person. A nimble platformer hero: **View** Third Person, **Walk Speed** 5, **Sprint Speed** 8, **Jump Height** 2 (raise the Character Controller's **Gravity** too if the jump feels floaty).

## Troubleshooting

- **Nothing happens when I click the Game View.** The game must be running, the scene must have an object with a Player Controller, and the Game View must show a camera. A hint at the bottom of the Game View says "Click here to control the player" when it is ready (a game with scripts but no player shows "Click here to use the keys and the mouse").
- **The player does not move.** It needs a **Character Controller** (the Console says if it is missing), and the player has to be above or on ground it can stand on.
- **The view does not turn.** The player needs a Camera below it, and the game must be seen through it: the camera needs **Primary** ticked and no other active primary camera may come first in the hierarchy.
- **Keys do nothing in the editor.** Click the Game View first so it has the keyboard; Esc takes you back out.

## Advanced details

- Movement is relative to where the player looks; diagonals are not faster than straight lines.
- Sprinting is Shift, held, and **E** uses what the player looks at (see [Interaction](../Interaction/README.md)). The keys and mouse are fixed for now. Scripts can read keys and the mouse too (see [Scripting](../Scripting/README.md)) but do not change the player's keys.
- The standalone player (`RetroModernRuntime.exe`) does not control the player yet: it has no project scene to run until packaging (Phase 10).
- Details for developers: [Developer/Player.md](../../Developer/Player.md).
