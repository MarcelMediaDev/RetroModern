# Game interface (UI)

## Overview

The game interface is text, pictures, boxes and buttons drawn over the game: a score, a health bar, a menu, the "[E] Open" prompt. It is made of ordinary objects in the scene. A **Canvas** object is the root; objects below it with a **UI Rect** are placed on the screen and drawn by what else they have: a **UI Panel** (a box), **UI Image** (a picture), **UI Text** (words) or **UI Button** (a clickable box).

It is drawn after the game's image, at the real screen resolution, so it stays sharp even when the game itself is drawn at a low retro resolution.

## What it's for

- Heads-up displays: health, ammo, a crosshair, messages.
- Menus and buttons that call your scripts.
- The prompt that tells the player what pressing E does.

## Beginner tutorial

1. Choose **Create > UI > Text**. A **Canvas** with a **Text** below it appears in the Hierarchy and the text shows in the middle of the Game View.
2. Select the Text object. In the Inspector change **Text** to `Hello!`. Change **Size** to `16` for bigger letters.
3. In its **UI Rect**, set **Anchor X** to `0.5` and **Anchor Y** to `0` to stick it to the top middle, and **Y** to `10` to move it 10 pixels down.
4. Select the **Canvas** in the Hierarchy and choose **Create > UI > Button**. New elements are made below the selected interface object (or below a new canvas when none is selected), so with the Canvas selected the button sits next to the text. A button comes with a **Label** text below it.
5. Add a **Script** to the button with a file `Scripts/Lua/start.lua`:

   ```lua
   local Script = {}

   function Script:onClick()
       print("Clicked " .. self.gameObject.name)
   end

   return Script
   ```

6. Press **Play**. The button is there. Move the mouse over the Game View and onto the button (it lights up) and click. The Console shows `Clicked Button`.

## Step-by-step workflow

1. **Canvas.** Every interface hangs below a Canvas.
   - **Scale Mode** `Whole Pixels` draws each canvas pixel as a whole number of screen pixels (the largest that fits), which keeps the pixel-art look crisp. `Fit Screen` scales smoothly to any screen size.
   - **Reference Height** is how many canvas pixels tall the screen is (default 240). Everything below the canvas is measured in these pixels, so the interface looks the same on every screen size.
   - **Sort Order**: a canvas with a higher number is drawn over lower ones.
   - **Interaction Prompt**: shows the "[E] Open" prompt of what the player looks at. Turn it off on any canvas to hide it everywhere.
2. **UI Rect** places an element inside its parent (the canvas, or another element). The **Anchor** is the point of the parent the element is attached to (0 is the left or top, 1 the right or bottom, 0.5 the middle). The **Pivot** is the point of the element that sits there. **X** and **Y** then move it, in canvas pixels, with Y pointing down. **Width** and **Height** are its size. **Stretch** makes it fill its parent instead.
3. **UI Panel**: a coloured box. **Colour** and **Opacity** (0 is invisible).
4. **UI Image**: a picture from your project's textures, scaled to the rectangle. **Tint** is multiplied with the picture. **Smooth** blends the pixels when it is scaled; off keeps them square.
5. **UI Text**: **Text** (a new line starts a new line of text), **Font**, **Size**, **Colour**, **Opacity**, **Align** (left, centre or right in its rectangle) and **Shadow** (a dark copy behind the letters, so text stays readable on anything).
   - Empty **Font** draws with the built-in pixel font (letters, digits and punctuation of the basic alphabet). Its size is a multiple of 8: 8, 16, 24 and so on; other values are rounded to the nearest.
   - To use your own font, put a `.ttf` or `.otf` file in the project's `Assets` folder and drag it from the Asset Browser onto the **Font** field (or pick it in the list). **Size** is then the height of a line in canvas pixels, and it is drawn at exactly that size on the screen. Letters from Latin-1 (such as é, ü, ñ) are included when the font has them.
6. **UI Button**: a box that draws itself in its **Colour**, **Hover Colour** (while the mouse is over it) and **Pressed Colour** (while held). Put a Text below it for its label (**Create > UI > Button** does that). Clicking means pressing and releasing on the same button. It calls `onClick(self)` in a script on the same object. Switch **Interactable** off to fade it and ignore clicks.
7. **Order.** Elements are drawn in the order of the Hierarchy: a parent first, each child over the ones before it. Drag objects in the Hierarchy to reorder. An inactive object (and everything below it) is not drawn.
8. **Selecting.** In the editor, a selected element is outlined in the Game View.

## Example

A health display in the lower left corner, changed by a script:

1. **Create > UI > Panel**, rename it `Health`, set its UI Rect **Anchor** to `0` and `1` (bottom left), **Pivot** to `0` and `1`, **X** `8`, **Y** `-8`, **Width** `80`, **Height** `16`.
2. Create a **Text** below it with **Stretch** on and **Text** `100`.
3. A script on the Panel:

   ```lua
   local Script = {}

   function Script:onStart()
       self.label = self.gameObject:getChildren()[1]
       self.health = 100
   end

   function Script:onUpdate(dt)
       self.health = self.health - dt * 5
       self.label:setProperty("UiText", "text", tostring(math.floor(self.health)))
   end

   return Script
   ```

## Troubleshooting

- **Nothing shows.** An element needs a **UI Rect** and a **Canvas** above it. An object with a Panel, Image, Text or Button but no UI Rect is not drawn and the Console says so once. Check that it is active, that its size is not zero and that its **Opacity** is above 0.
- **An image does not show.** Its texture must be a project asset; the Console reports a texture that is missing. Import a `.png` or `.jpg` into `Assets` first.
- **My font is not used.** The file must be a TrueType or OpenType font that the Asset Browser lists without an error. A font that does not have a character draws a `?`; the built-in font has only the basic Latin letters, so use your own font for other languages.
- **Text looks blurry or uneven.** With **Fit Screen**, canvas pixels are not whole screen pixels. Use **Whole Pixels** for crisp pixel art.
- **The button does nothing.** It needs a **Script** on the same object with `onClick`; the game must be running and not paused, and the mouse must not be held by a player (**Esc** gives it back). Only buttons that are **Interactable** react.
- **Clicking the button also grabs the mouse.** It does not: a click on a button is the button's, not the player's.
- **The "[E]" prompt is not shown.** The game must hold the mouse, a **Canvas** must not have **Interaction Prompt** off, and the player must look at an object with an Interactable.

## Advanced details

- Colours are linear, like everywhere in the editor, and are encoded for the screen when drawn.
- The interface is not a part of the 3D scene: Transforms of its objects are ignored.
- There is no scripting API for the interface in this version. Scripts change it with `getProperty` / `setProperty` on the UI components (for example `setProperty("UiText", "text", "Hello")`) and `active`.
- Not yet available: layouts that arrange children automatically, scrolling lists, text input fields, keyboard or gamepad menus, animation and translations. While a player holds the mouse (it is hidden and steers the view), buttons cannot be clicked; **Esc** gives the mouse back.
- The standalone runtime does not show the interface until it can run a project scene (Phase 10).
- Details for developers: [Developer/UI.md](../../Developer/UI.md).