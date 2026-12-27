# TNRF

**Playable opening · Worcester**

The title, library, Heaven, Worcester and Chapter 1 use **PS1 Widescreen** with stable geometry and textures. The 3D view runs at 640 × 360. Phone and desktop text draw on a 480-line grid.

The Worcester opening includes a reconstructed one-bedroom flat and the approach from the courtyard. [Location notes, Ordnance Survey and Environment Agency attribution](../../Documentation/Developer/TNRF/Prologue/Worcester.md) and [asset sources](../../Documentation/Developer/TNRF/Prologue/Assets.md) accompany the scene. Contains OS data © Crown copyright and database right 2026. © Environment Agency copyright and/or database right 2022. All rights reserved.

Press **F8** in the standalone game to see live frame timings. **F4** opens the Render CPU breakdown and switches back to the overview. While F4 is live, **F3** switches fine triangle filtering on or off for this session. **F6** inspects the slowest frame in the last six seconds. **F7** holds or resumes the numbers while the game keeps playing.

The laptop compatibility build starts **TNRF.exe** with fine triangle filtering enabled. Use F4 then F3 to compare filtering modes. The player uses native presentation and restarts with the compatibility window if the client area stays black. To force that window, run `TNRF.exe --display surface` from the extracted folder.

For the portable Windows ZIP, extract everything and run **TNRF.exe**. Keep the executable beside the TNRF and Shaders folders. Older packages start with **Play TNRF.cmd**. If the screen stays black, check `Logs/RetroModernRuntime.log` in the extracted folder for the graphics driver, asset import and title scene messages.

Open [TNRF.rmproject](TNRF.rmproject) from the RetroModern editor welcome screen, then press **Play** for Game View or **Run in Runtime** for a separate player window. Save a scene preset to use it outside the editor. To run the standalone build from the repository root after building the Debug preset, use:

```powershell
.\Build\windows-debug\Runtime\RetroModernRuntime.exe --project .\Projects\TNRF\TNRF.rmproject
```

After building windows-release, double-click [Play TNRF.cmd](Play%20TNRF.cmd). In the editor, click Game View for keyboard focus.

[Title](Scenes/Title.rmscene) contains the studio intro, castle and library. Press Enter or controller A to skip to the title. Select START, choose a book with Left or Right and confirm twice to open it and play the film. Mouse selection works directly on the 3D props. BACK, Backspace or controller B closes a book or returns to the castle.

[The Divine Lottery](Scenes/Heaven.rmscene) runs for **3 minutes 35 seconds**. After a seven-second quotation, six friends win a prize in Heaven that gives the staff cause to reread the rules. Marcel’s cyan courier leads the last 99 seconds through Worcester. The dialogue floats in the 3D scene and the score is [Divine Audit](Assets/Audio/Divine%20Audit.wav).

For a single shot, open its scene in the editor. The film runs through **Heaven → Severn → Foregate → KingCharlesHouse → Blackpole → DiglisBasin → JohnGregoryCourt → Flat**. Each scene has its own saved camera preview. Play starts at the beginning of the chosen location and carries on through the remaining shots.

**Try the crank** during the draw, between 35.3 and 39.75 seconds. Press **E**, **Xbox X** or **PlayStation Square** for an extra burst. The machine finishes the draw on its own if you just watch. The winners stay the same.

Press Enter, Space or controller A to skip the current sequence. Skipping the book flight starts the film. Skipping the film or reaching the flat starts **Chapter 1 · The Draw**. You can also open [Flat](Scenes/Flat.rmscene) directly in the editor.

Marcel starts at his desk. Let the camera settle or skip the 6.25-second reveal with **Enter / Space / A** after the first beat. Hold **W** or the right mouse button to lean closer. **E / A** facing the monitor opens the computer. Press **M / X** to drink, or look down at the mug and interact. Press **S**, **Space** or pull the left stick back to get up. The chair rolls out and the bedroom door opens as you approach. Use **E / A** to open the printer drawer, toggle the light switch or sit back down by the desk.

Walk with **WASD** or the left stick. Look with the mouse, arrow keys or right stick. Press **Tab / Y** for the phone. Left and Right switch chats. Choose a reply with Up and Down, then **Enter / A**. Use **Backspace / B** to put the phone away.

Reply in Taco Bell Advisory Group. From the chair, face the monitor and press **E / A** again. Open Postbox and sign for the delivery. Try the browser and Chip Run, then step away to see who has arrived. Check the phone again. Use the front door or hold **Backspace / B** while walking to return to the title. Chapter choices, messages and scores last for this visit.

### Crazy Wheel on the bedroom PC

1. In Chapter 1, switch on the tower beside Marcel’s desk and sign in.
2. Open **Gander** and click the **Debt365 · Crazy Wheel** strip above the shortcuts. You can also enter `debt365.local` in the address bar.
3. Watch the muted preview. A fresh visit joins a spin already in progress with no stake. Choose **Join live** to expand the same broadcast in Gander. When betting opens, select a chip and click a ticket. **Pay Table** explains the prizes.
4. Click **Lobby** or press **Home** to shrink the show back to its preview. The phone has the guide only.

**The show keeps running** when you switch tabs, minimise Gander or leave the PC. The sound mutes, confirmed bets settle and the show picks for you if a bonus timer runs out. Leaving Debt365, closing its last tab or Gander, or starting another game ends the broadcast. Returning with a locked ticket replays the same spin and any saved choice.

The initial 1,000 credits are fictional and separate from Marcel’s bank account. A book keeps the balance and up to 21 recent results. A direct Flat preview keeps them for that visit. Finish any active or suspended League match or close Spin to free the player for Crazy Wheel. See the [show controls and studio notes](../../Documentation/Developer/TNRF/Debt365.md).

Every valid book plays the opening. Previous progress stays intact. The old gameplay scenes are disconnected from the title.

To erase a book, open it and click the raised DELETE seal. Wait for SURE? and click it again. With keys or a controller press Down then Enter or A, wait, and repeat Down then Enter or A. Confirmation defaults to BACK. Backspace or B cancels. Deletion is permanent.
