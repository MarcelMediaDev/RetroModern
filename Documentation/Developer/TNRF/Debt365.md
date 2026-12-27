# Debt365 and Crazy Wheel

**Chapter 1 · Marcel’s PC and phone.** Open **Gander** and enter `debt365.local` on either device. The fictional sportsbook opens on **Sports**. Crazy Wheel by Devolution Games is the only playable game on the site. It uses separate show credits and runs on the PC.

## Browse Debt365

| Section | What to try |
| --- | --- |
| **Sports** | Browse eight sports and switch between decimal and fractional odds. Pick one price to put it on the slip. Choosing another replaces it. |
| **In-Play** | Browse fictional matches in progress. Scores, clocks and prices are fixed snapshots. |
| **Slots** | Open any of six satirical previews. Choose **Try the reels** to cycle sample symbols. No stake or prize is involved. |
| **Live Casino** | Open the Crazy Wheel lobby at `debt365.local/live`. Check recent settled results or browse the four bonus guides. |
| **Help** | Read the site guide. The Crazy Wheel rules are also at `debt365.local/guide`. |

For a sample sports receipt, choose a price and select **£1**, **£5**, **£10** or **£25** on the slip. Choose **Print demo slip** to see the receipt. The pound amounts are illustrative. Sports selections, receipts and slot previews stay in the current tab. Closing it discards them. They never change Marcel’s bank balance, show credits or saved results.

## Watch the show

In the Dev build, open [TNRF](../../../Projects/TNRF/TNRF.rmproject), choose a book and reach the flat. For a session without a book, open [Flat](../../../Projects/TNRF/Scenes/Flat.rmscene) directly in the editor.

1. Power on Marcel’s PC and sign in.
2. Open **Gander** and visit `debt365.local`. The preview starts muted when the guest slot is free.
3. Select the Crazy Wheel thumbnail on the home page or join from **Live Casino**. The same broadcast expands inside Gander.
4. Choose **Theatre** to expand the picture and hide the address bar. **Standard** restores the previous layout. Select a bonus in the right sidebar to expand its guide. Gander’s tabs stay accessible in both modes.
5. Choose **Lobby** to leave the player while the round continues. Switching tabs or minimising Gander mutes the broadcast while the clock continues. The phone can browse the site, but only the PC can join the show.

Gander and the [standalone rehearsal](../../../Projects/TNRF/Games/CrazyWheel/CrazyWheel.rmproject) use the same wheel, studio and three cabinet documents. The [floor camera](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StudioFloor.png) shows the layout. The review stills below show earlier art and controls.

For an independent rehearsal run `Build\windows-dev\Runtime\RetroModernRuntime.exe --project Projects\TNRF\Games\CrazyWheel\CrazyWheel.rmproject` from the repository root. Watch a full round without input or place chips during the 12-second [opening shot](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/PresenterMaster.png). The director cuts to the [overhead reels](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StudioReelHold.png) until the symbol and multiplier lock, returns to the presenter for the pull and cuts to the [pointer](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StudioClose.png) for the final 3.65 seconds. Ordinary results return to the wide shot after a 1.65-second hold. Payday goes to the V floor camera. The Vault cuts straight from the pointer to the prize wall and back to the wheel. Pink Slip follows the host up the steps, cuts to her hand over the chute and follows the ball to the prize tray. Blast Off follows her onto a glass bridge to an orbital prize wheel.

| Input | Action |
| --- | --- |
| Left-click | Choose a chip and click a ticket to reserve credits. The rainbow buttons cover all four numbers or all four specials with one chip each. |
| Right-click | Remove up to one selected chip from a ticket or group. Right-click Undo or press Backspace to clear the slip. |
| Undo, Double | Undo one edit or double the entire slip. With a blank slip, Repeat restores the last non-empty one. |
| Speech bubble | Open or close the table feed of local round events. |
| Speaker | Mute or restore the presenter, music and effects together. |
| Eye | Hide the overlay. Click the picture to restore it. |
| History | Inspect up to eight recent results. The lower right shows 21 stops. On first join, a shuffled set of earlier studio spins fills unused spaces. The lobby and player share this sequence throughout the session. Each settled spin displaces the oldest one. Only real rounds get book numbers and enter the save. |
| Info | Open the pay table to inspect prizes and pocket counts. The countdown continues with the rules open. |
| H | Toggle clean view. Click anywhere in the clean view to bring the controls back. |
| V | Hold the floor view. Press again for the automatic broadcast. |
| C | Cycle automatic, wide and pointer close-up. From a studio insert, return to automatic. |
| 0 or 1 | Automatic broadcast or full wheel. |
| 2, 3, 4, 5 | Pink Slip, Payday, overhead monitor, The Vault. |
| 6 or 7 | Blast Off doors or glass bridge. Camera 7 also shows the deck between launches. |
| 8 or 9 | Studio cutaway or top view. These hide the lighting grid. The top view also hides the monitor. |

These cameras share one clock, one set of screens and one mechanical simulation. Switching cameras leaves the current spin, sound and document state intact. The cabinet animations update at up to 60 Hz. All four bonuses settle against the result shown on camera. The camera keys are rehearsal overrides. The viewer can pick a safe with a Vault ticket or a colour with a Blast Off ticket. The host operates the Payday remote. [Presenter.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Presenter.lua) animates the microphone, eyeline, blink, arm reach and follow-through. Her left hand catches a peg above centre on the left, lifts it about 3 cm and pulls it down past the axle height. Her palm tracks that peg through release. The wheel coasts counterclockwise as seen from the front. The presenter follows a continuous hip path with planted steps, heel landings and toe push-offs. She passes a 21 cm microphone between hands on the way to Payday and again on her return. The [audio cue sheet](CrazyWheelAudioPlan.md) describes the live presenter and the four bonus scores.

The five controls sit at the upper right. At lock, the chip tray slides away and the tickets settle into two translucent rows with each stake on its ticket. The matching ticket lights up and shows the reel multiplier across its lower edge. The receipt shows the return and net change for up to 2.8 seconds. The next betting window still follows the show clock.

[BonusOverlay.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/BonusOverlay.lua) draws timed prompts only for eligible viewers. Pick a safe on the Vault wall or choose one of the three coloured Blast Off triangles above the wallet. A missed choice uses the preselected fallback. The selected pointer stays visible through the flight. The Vault highlights the winning safe within its grid. Follow the Payday flip and the Pink Slip chute directly on the cabinets.

### Presenter

The [original concept](../../../Projects/TNRF/Games/CrazyWheel/Art/Concepts/04-Presenter.png) informed the [clay model](../../../Projects/TNRF/Games/CrazyWheel/Art/PresenterClay.blend) and the [painted portrait and wardrobe](../../../Projects/TNRF/Games/CrazyWheel/Art/PresenterPaint.png). The atlas was generated from that concept with OpenAI image generation. The Blender builders fit the face by landmark and unwrap the jacket, folded hem, hands and legs onto the same sheet. The [skin file](../../../Projects/TNRF/Games/CrazyWheel/Art/PresenterSkin.blend) packs its source image. The neck extends into the skull. Both sleeves meet the yoke and the limb rings share normals and UVs at rest.

[PresenterMotion.blend](../../../Projects/TNRF/Games/CrazyWheel/Art/PresenterMotion.blend) contains 726 frames at 30 fps. Play from frame 31 for the reach, 53 for the catch, 61 for the lift, 70 for the pull and 82 for the first frame after release. The walk starts near 388, the remote comes out of its cradle at 467 and the return starts near 646. The rigid object tracks come from the same transforms as the game. The neutral wheel and cabinet in this rehearsal serve as contact guides. Use the Dev project to judge the cabinet display, toss, floor shadows and payouts. Keep the earlier presenter builders as a separate study. The active mesh is StudioHost.glb. Three nested transparent ellipses under the presenter darken the actual floor using the existing window material pass. The contact shadow follows the support foot across different inlays. Check it in play mode from above. Its opacity varies with the camera angle.

### Bonus tour

Run `python -B Projects/TNRF/Games/CrazyWheel/Tests/BonusTour.py` from the repository root to stage the tour in `Build/CrazyWheelStudioPreview/BonusTour`. Point the Dev runtime at that folder's `CrazyWheel.rmproject`. The tour opens with Payday, then plays Pink Slip, The Vault and Blast Off before repeating. Each round starts with a five-credit chip and a four-second betting window. The reels, bonus outcomes and player choices use the regular game rules. Only the rehearsal copy of `Show.lua` forces the sequence.

### Blast Off

[The stationary hub](../../../Projects/TNRF/Games/CrazyWheel/Art/blast_hub.py) uses raised lettering, fins and a porthole over blue enamel. Its mesh uses a white corner of the backing texture for vertex-coloured pieces. Rebuild the stage and both Blender passes after changing these shapes.

When the wheel stops on sector 1, the presenter crosses the studio and [walks through the sliding doors](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/BlastEntry.png). The camera follows her along the [glass bridge](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/BlastBridge.png). The lights guide her towards the button. The lens rises over the rails to reveal the [station above Earth](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/BlastChosen.png), with two rockets banking past the dish and control tower. A 24.75 m wheel towers over the launch pad. Its 60 enamel sectors carry vertical numbers. Three jewel pointers sit across the crown, three sectors apart. The studio controller keeps the doors, button, lights, motor and camera on the same clock.

With a Blast Off ticket, [click Emerald, Aqua or Gold](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/BlastPick.png) once between 12.18 and 17.73 seconds after the main wheel stops. The show draws the dial stop and a fallback pointer independently at the start. It uses the fallback for a timeout or a spectator. The presenter [presses the launch button](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/BlastPress.png) at 20.73 seconds. The lens holds on her hand through the press, banks past the moving rim, crosses the hub and levels out on the chosen pointer through the last clicks. The [receipt](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/BlastWin.png) pays the value under that pointer at 28.93 seconds. Every pointer sees the same distribution of prizes. The mean remains 25×.

[LaunchRig.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/LaunchRig.lua) samples one continuous camera path at the current show time. Each key gives seconds, XYZ in metres, pitch and yaw in degrees, vertical field of view in radians, local roll in degrees and how far to follow the selected pointer. Cubic interpolation keeps the velocity continuous and respects the holds. A manual camera or script reload can rejoin the flight at any point.

The virtual stage opens directly onto the studio. Between 6.64 and 37.90 seconds the director moves the whole set, presenter and camera together by 80 m along +X. This clears the studio from the flight path without changing the view at the sill. Manual cameras leave the rig in studio coordinates. Two showers of curled foil frame the result.

The deck lights reverse as the camera tracks ahead of her [on the return](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/BlastBridgeBack.png). The doors reopen at 36.77 seconds. It swings towards the studio wheel as she [enters from the right](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/BlastWalkIn.png). Her walk continues across the front of the wheel without skipping a step. The camera reaches the main mark at 47.37 seconds, before the table opens at 48.42 seconds. Pink Slip keeps the entrance from behind the wheel.

[BlastReview.py](../../../Projects/TNRF/Games/CrazyWheel/Tests/BlastReview.py) plays three 1,923-frame rounds at 30 Hz and checks presenter and camera clearance through the doors, camera speed across the transfers, coverage of all four frame corners by the sky, the holds, button travel, the pointer angle, the receipt and the return. At 1280 × 720 on an RTX 5080, the flight travelled 13.47 m laterally across the virtual set. The review peaked at 552 draw calls and ended each round with 411,880,868 bytes of renderer buffers and textures. [BlastOffTest.lua](../../../Projects/TNRF/Games/CrazyWheel/Tests/BlastOffTest.lua) covers all 180 pointer and stop combinations, timeouts, long frames and reloads. The stage builder uses Pillow, NumPy and the local Georgia Bold and Arial Black fonts. Run the installer after exporting the studio and installing the betting table. The original studio studies keep their green screen. The [orbital model notes](../../../Projects/TNRF/Games/CrazyWheel/Art/Orbit.md) link to the current Blender files and paint guide.

### Pink Slip

Sector 10 triggers [PinkSlip.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/PinkSlip.lua). The show picks one of 13 feeds from left to right, plans the gravity arcs through the 19 staggered rows and shuffles the 15 tray values independently. Camera changes and script reloads keep the original draw. The host carries a 48 mm pearl in her left hand. The audience can watch without placing a ticket.

| Time after wheel stop | Automatic coverage |
| --- | --- |
| 0.90 s | Cut to [the aisle](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/PinkStairs.png). The presenter enters frame. The marquee rises 56 cm to clear her reach. |
| 5.75 s | Cut to a fixed close-up for the chosen chute. The camera looks past the pillars at the ends of the board. |
| 9.90 s | [Her hand releases the ball](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/PinkRelease.png) at the feed centre, 2.49 m above the studio floor. The front camera takes over 190 ms later. |
| About 14 s | The last rebound takes the pearl into a collector. The first landing pays once. A close-up shows [the winning tray](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/PinkTray.png) and any reel boost. |
| 18.90 s | Cut to the wheel. She enters from the left and finishes her last step before the next betting window at 21.90 s. |

The clock skips the unseen walk at each cut. The scripted trajectory uses measured contact points on the 275 pins. It survives slow frames because each arc is sampled in show time. Each lit cell uses the same tray index as the credit ledger. The prize inventory totals 300×, giving a 20× mean for any landing tray before a matching boost.

### The Vault

On sector 31 the director holds the pointer for 0.90 seconds and cuts directly to the wall. The host takes her last steps into frame. The wall displays 108 prizes, closes its shutters and shuffles. With a stake on The Vault, click one symbol on the [cabinet](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/VaultPick.png) during the eight-second window. The first valid press locks the safe for the round. A press held over from the shuffle does nothing. The pay table, hidden HUD and camera overrides cannot select a safe accidentally. Press **0** for automatic coverage or **5** for the wall.

The clock below starts at the wheel stop. [Vault.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Vault.lua) keeps the presenter’s authored cue times, skipping 0.90–4.30 and 23.85–26.25 at the two cuts. Both entries start beyond the frame edge. No aisle shot plays between the wheel and the cabinet.

| Show time | Cue |
|---|---|
| 0.90 s | Cut to the wall. The presenter steps in from the left. |
| 3.10–5.10 s | Preview the prize stock. Each row has nine safes. |
| 5.10–6.60 s | Cover the prizes and shuffle. |
| 6.60–14.60 s | Pick on the screen mesh using its 1260 × 1512 UV surface. The timer sits beside the wall. |
| 14.60 s | Lock a preselected random safe for spectators or players who let time run out. |
| 15.60 s | Reveal the selected safe and settle once. [The result](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/VaultReceipt.png) includes any matching reel boost. |
| 20.45–22.70 s | Cut to the wheel. The presenter steps back into frame and bets reopen at her mark. |

The preview, hidden layout, cover symbols and fallback are drawn before the first cut. Hover, camera changes and script reloads never reroll a safe. Each valid pick earns its own base prize. The history records the winning safe, base and match. A spectator sees the reveal without receiving credits. [The art builder](../../../Projects/TNRF/Games/CrazyWheel/Art/vault_plates.py) generates the nine original enamel symbols, prize plates, crown and lighting layers. Pass `--stage` for an offline render under Build/CrazyWheelStudioPreview/VaultDisplay. Vault cues reuse the table and cabinet effects.

### Payday

The two Payday pockets start [the cabinet](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/PresenterFloor.png) even for spectators. The director holds the pointer for 0.90 seconds, then stays with the host in the floor shot. She [crosses to the booth](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/PresenterApproach.png) and lifts the wired handset from a two-point cradle on the apron. The only button is on the handset. The lead bows out from the ferrule and clears the coin well when she returns it. The sun locks at 4.20 seconds, the moon at 4.95. She presses at 6.65 seconds and the receipt opens at 7.90. She returns the handset to its cradle and reaches the wheel before betting reopens at 12.20.

[Payday.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Payday.lua) commits one of twelve prize pairs, the assignment of colours and a fair side as soon as the wheel stops. The token flies for 0.80 seconds, bounces twice and comes to rest with its winning face up. At 1.25 seconds from launch, the cabinet raises the winner and the table settles once. Camera changes and script reloads preserve the draw. A matched overhead multiplier applies to the profit only.

## Review the textured studio

Open [CrazyWheel-Studio-Finish.blend](../../../Projects/TNRF/Games/CrazyWheel/Art/CrazyWheel-Studio-Finish.blend) in Blender 5.2 for the standalone set. In **05 · The Vault**, follow the pleated velvet and lamp-lined brass rails around the back corner and up the curved joint onto the ceiling. The ceiling still has its own collection so the overhead cameras can see through it. **03 · Payday** frames the booth in a sun and moon alcove. In **06 · Blast Off**, a rocket marquee crowns the sliding doors. Each leaf carries half of the porthole.

### Rebuild the standalone studio finish

From the repository root, use Blender 5.2 and Python with Pillow. [studio_tailor.py](../../../Projects/TNRF/Games/CrazyWheel/Art/studio_tailor.py) reads `Art/CrazyWheel-Studio-Colour.blend` and three source sheets in the same folder, `StudioMetals.png`, `StudioVelvets.png` and `StudioLacquer.png`. It writes `Art/CrazyWheel-Studio-Finish.blend` and bakes the shared texture to `Assets/Textures/StudioFinish.png`. Save any hand edits to these outputs separately before rebuilding.

Run the builder, export both models from the same finished file, then install the materials into the existing Crazy Wheel rehearsal.

```powershell
$art = "Projects/TNRF/Games/CrazyWheel/Art"
$source = "$art/CrazyWheel-Studio-Finish.blend"
blender --background --factory-startup --python-exit-code 1 --python "$art/studio_tailor.py"
blender --background --factory-startup --python-exit-code 1 --python "$art/board_export.py" -- --studio --source $source
blender --background --factory-startup --python-exit-code 1 --python "$art/export.py" -- --source $source
python -B "$art/studio_finish_install.py"
```

The `Finish` UV layer maps mesh faces to the shared texture. [The installer](../../../Projects/TNRF/Games/CrazyWheel/Art/studio_finish_install.py) reads `StudioFinish.json` and `CrazyWheelFinish.json` under `Build/CrazyWheelStudioPreview`. Each records the mesh groups using the texture and a digest of its exported model. If a model has changed, repeat its export before installing. The installer keeps the existing scene and mesh IDs, including the separate live cabinet displays, reel lamps and sliding door prints.

### Original colour study

The review images below show the source study before the new walls, alcove and doors.

Open [CrazyWheel-Studio-Colour.blend](../../../Projects/TNRF/Games/CrazyWheel/Art/CrazyWheel-Studio-Colour.blend) in Blender 5.2. The scene selector starts on **04 · Pre-spin**. The approved wheel retains its materials, timing and pointer motion. The set uses 11 `StudioUV` sheets. Repeated mouldings share mesh data. Additional UV channels carry the continuous wall finish, floor inlays, door print and cabinet images across the relevant surfaces. All six images are packed, including one captured frame from each live display.

| Shot | Review |
| --- | --- |
| [01 · Wheel](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourWheel.png) | Wheel at rest between the emerald and raspberry walls. |
| [02 · Pink Slip](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourDrop.png) | The screen sits behind 275 physical pins. The arrow and 15 bin labels have their own clear strips. |
| [03 · Payday](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourPayday.png) | Both coin faces sit on a single display inside the physical booth. |
| [04 · Pre-spin](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourReels.png) | Overhead reels and wheel pointer from the approved camera. |
| [05 · The Vault](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourVault.png) | A full-height 9 × 12 display replaces the clay safe doors. The star lamps, safe dial and marquee are modelled. |
| [06 · Blast Off](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourDoor.png) | One firework pattern spans the two closed leaves. |
| [07 · Screen](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourScreen.png) | Separate chroma room and launch button. |
| [08 · Stage](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourWide.png) | Full set and floor treatments. |
| [09 · Camera plan](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/ColourPlan.png) | Rear landing, presenter mark and camera stations. |

The presenter climbs six rises to a 0.972 m landing behind Pink Slip. [The access check](../../../Projects/TNRF/Games/CrazyWheel/Art/studio_access.py) tests foot support, a 1.75 m body envelope, reach over the top trim and initial ball clearance at all 13 positions. The studio exporter separates the lifting sign and telescoping posts from the case. Run [pink_ball.py](../../../Projects/TNRF/Games/CrazyWheel/Art/pink_ball.py) after that export and the presenter install to bind the sign, pearl and ten [finger poses](../../../Projects/TNRF/Games/CrazyWheel/Art/host_grips.py) to the scene. The pearl follows the wrist until release. Every 16 ms the hand opens one pose farther until it reaches the regular relaxed pose. Skipped frames select the current pose directly. [slip_plates.py](../../../Projects/TNRF/Games/CrazyWheel/Art/slip_plates.py) draws the drop display.

### Inspect the cabinets in isolation

From the repository root run `Build\windows-dev\Runtime\RetroModernRuntime.exe --project Build\CrazyWheelStudioPreview\Rehearsal\CrazyWheel.rmproject` after generating the review below. Press **C** or **left-click** to cycle through Pink Slip, The Vault and Payday. The three surfaces stay live together. [Boards.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Boards.lua) mounts [the cabinet document](../../../Projects/TNRF/Games/CrazyWheel/Interfaces/Boards/board.rml) on each mesh with `rm.screen`. It moves the drop cue and bin highlight, scans the Vault cells and pulses the coins. Pink Slip accepts a one-based chute from left to right. The rehearsal holds chute 7. All values are illustrative and have no effect on saves or credits.

The preview uses baked vertex colours for the surrounding scenery. The RmlUi artwork is generated locally and uses Lato from TNRF with its [licence](../../../Projects/TNRF/Games/CrazyWheel/Interfaces/Fonts/OFL.txt). Blender shows stills taken at 1.5 seconds. The [guest interface](../../Scripting/API/Guest.md) now supplies the guest’s own documents through the host renderer. The host’s desktop and phone use two slots and the guest’s three cabinet displays use another three.

### Reproduce the review

Use the x64 Visual Studio developer prompt at the repository root with the existing windows-dev build, Ninja, Blender and Python with NumPy available. [ScreenReview.py](../../../Projects/TNRF/Games/CrazyWheel/Tests/ScreenReview.py) uses the built Dev libraries to sample each document at four times in a hidden ProjectWorld. The final two commands capture the cabinet meshes and verify the camera inputs before writing the local review under Build.

```text
python -B Projects/TNRF/Games/CrazyWheel/Art/board_plates.py
python -B Projects/TNRF/Games/CrazyWheel/Tests/ScreenReview.py
blender --background --factory-startup --threads 8 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/studio_colour.py -- --check
blender --background --factory-startup --threads 8 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/board_export.py
python -B Projects/TNRF/Games/CrazyWheel/Tests/ScreenReview.py --models
python -B Projects/TNRF/Games/CrazyWheel/Tests/ScreenReview.py --preview
```

The [colour builder](../../../Projects/TNRF/Games/CrazyWheel/Art/studio_colour.py) reopens the saved file with `--check` and also refreshes all nine images with `--render`. Use `--validate` for an in-memory rebuild or `--draft` to render a smaller rebuild under Build. To create a new master from clay and updated cabinet captures, preserve the old master under a different name and run the builder without flags. It refuses to overwrite an existing study.

## Approved clay archive

Open [CrazyWheel-Studio-Stage.blend](../../../Projects/TNRF/Games/CrazyWheel/Art/CrazyWheel-Studio-Stage.blend) in Blender 5.2. It opens on **04 · Pre-spin**. Use the scene selector to change shots. The nine scenes share the same set and wheel. Only the plan shows the labels, host mark and camera positions. The [square room](../../../Projects/TNRF/Games/CrazyWheel/Art/CrazyWheel-Studio-Room.blend) and [curved backdrop](../../../Projects/TNRF/Games/CrazyWheel/Art/CrazyWheel-Studio-Clay.blend) remain available for comparison.

The revised overhead drawing places the wheel at the junction of three wings. The Vault and Pink Slip face inwards across the rear bay. Payday sits to camera left. The original plan shows a separate room behind the Blast Off doors. In the game those doors now open onto the glass bridge. The diagram marks the overhead support behind the wheel. Its arms carry the reel housing forward above the pointer. The plan marks a preliminary host position. In the game she stands 1.55 m left and 46 cm forward to reach the moving peg.

The layout and lenses are estimates from the supplied plan and stills. The latest Blender viewport sets the target for camera D. The lens is 25.765 mm, tilted 37.64° down. The monitor frame spans approximately 34% of the picture at the top and 29% at the bottom. The machine inserts use different aspect ratios to preserve the supplied framing.

| Scene | What to check |
| --- | --- |
| [01 · Wheel](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StageWheel.png) | Full dial, sprung pointer and presenter space on the left. |
| [02 · Pink Slip](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StageDrop.png) | The Vault enters at the left edge. The presenter route runs between the cabinets to the steps. |
| [03 · Payday](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StagePayday.png) | Two coin faces, the button and the vertical sign in front of the Vault. |
| [04 · Pre-spin](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StageReels.png) | Reel faces, both rows of lamps and the pointer centred below the monitor. |
| [05 · The Vault](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StageVault.png) | Angled cabinet with 21 safe doors. |
| [06 · Blast Off](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StageDoor.png) | Two sliding leaves, closed at rest. |
| [07 · Screen](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StageScreen.png) | Launch plinth and the sweep for the later chroma material. |
| [08 · Stage](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StageWide.png) | Overall rig and open sight lines with the ceiling hidden. |
| [09 · Camera plan](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/StagePlan.png) | Section through the walls with the fly rig hidden and its footprint marked. |

The machines are scenery at this stage. Only the wheel has a playback sequence. Scrub to frame 44 to check the clicker and 445 to see it settle. The test moves each door by its stored offset and restores it. There is no gameplay trigger yet.

Run the saved-file check from the repository root.

```text
blender --background --factory-startup --threads 8 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/studio_stage.py -- --check
```

Blender 5.2.3 reopened all nine shots without linked libraries. The check covers shared objects, mesh validity, rear cabinet clearance, the projected monitor frame and hub, the doorway at three heights and wheel motion at frames 1, 44 and 445. The wheel retains its 475 frames at 60 fps.

The [builder](../../../Projects/TNRF/Games/CrazyWheel/Art/studio_stage.py) assembles the original clay wheel and adjacent studio modules. Use `--validate` for an in-memory check, `--draft` for smaller images under `Build/CrazyWheelStudioPreview` or `--render` to refresh the full review from the saved file. Add `--insert` to render only camera D. With no flags the builder saves a new assembly and renders all nine views. It refuses to overwrite an existing model.

## Studio integration

[The scene](../../../Projects/TNRF/Games/CrazyWheel/Scenes/CrazyWheel.rmscene) keeps the original wheel, lights, sound sources and their object IDs. The temporary Sweep is inactive. [The studio exporter](../../../Projects/TNRF/Games/CrazyWheel/Art/board_export.py) combines the shared studio texture with soft lighting baked into the vertices. The three RmlUi quads and the porcelain, malachite and Blast Off prints keep their own materials. [The drum builder](../../../Projects/TNRF/Games/CrazyWheel/Art/drum_export.py) replaces the fixed example at export with two rotating drums and six groups of bulbs. The approved Blender master keeps its still composition.

[Reels.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Reels.lua) runs the 4.4 second opening. The left and right drums start at 0.16 and 0.28 seconds, catch at 2.28 and 3.18 seconds and settle over 0.22 seconds each. The camera cuts wide at 3.35 seconds. [ReelRig.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/ReelRig.lua) drives the pivots, 22 lamps and each drum’s motor, tick and catch sounds. Camera overrides never change the draw.

The two strips use independent uniform draws from eight symbols and ten multipliers ranging from 2× to 25×. The wheel pocket is drawn separately before the drums move. After the pointer settles, the matching symbol retains the displayed multiplier in `pair.factor`. Any other landing gives 1. [Bets.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Bets.lua) settles once against that actual pocket. [Broadcast.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Broadcast.lua) runs the canvas, input, chip flights, last 21 results and receipt.

[Show.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Show.lua) chooses a rehearsal pocket and duration. [Spin.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Spin.lua) accepts an explicit target for repeatable tests. It counts whole pitches, computes contact from the moving pin and returns the blade to vertical with a damped spring. The lift takes 0.28 seconds and the downward stroke takes another 0.40 seconds. The coast starts at the release velocity. The full spin takes 10–12 seconds. Pin releases drive a rolling bearing, six alternating clicks, a spring return and a final catch. If several pins pass in one update, the sound uses just the last release. The standalone balance lasts for the session. There is no link to saves or the bank.

### Rebuild and verify

For a preview of the overlay alone, run `python -B Projects/TNRF/Games/CrazyWheel/Art/broadcast_art.py`. The generator writes to `Build/CrazyWheelStudioPreview/OnAirArt`. The full table builder calls the same generator for the production sprites.

For a full rebuild, first [rebuild the standalone studio finish](#rebuild-the-standalone-studio-finish), then run the remaining steps from the repository root using the same Dev build and developer prompt. The engine supplies the wheel lights and reflections. Keep the scene's rotor metal parented to the rotor, with the hub, blade and housing independent.

```powershell
python -B Projects/TNRF/Games/CrazyWheel/Art/tickets.py
python -B Projects/TNRF/Games/CrazyWheel/Art/table_art.py
python -B Projects/TNRF/Games/CrazyWheel/Art/table.py
blender --background --factory-startup --threads 2 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/payday_coin.py
python -B Projects/TNRF/Games/CrazyWheel/Art/payday_plates.py
blender --background --factory-startup --threads 2 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/host_studio.py -- export
python -B Projects/TNRF/Games/CrazyWheel/Art/payday.py
blender --background --factory-startup --threads 2 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/pink_ball.py
python -B Projects/TNRF/Games/CrazyWheel/Art/slip_plates.py
python -B Projects/TNRF/Games/CrazyWheel/Art/blast_stage.py
python -B Projects/TNRF/Games/CrazyWheel/Art/orbital_model.py
blender --background --factory-startup --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/orbital_unwrap.py
blender --background --factory-startup --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/orbital_unwrap.py -- --skin
python -B Projects/TNRF/Games/CrazyWheel/Art/blast_install.py
python -B Projects/TNRF/Games/CrazyWheel/Art/broadcast_audio.py --check
lua Projects/TNRF/Games/CrazyWheel/Tests/BlastOffTest.lua
lua Projects/TNRF/Games/CrazyWheel/Tests/BetsTest.lua
lua Projects/TNRF/Games/CrazyWheel/Tests/SpinTest.lua
lua Projects/TNRF/Games/CrazyWheel/Tests/ReelsTest.lua
lua Projects/TNRF/Games/CrazyWheel/Tests/ShowTest.lua
lua Projects/TNRF/Games/CrazyWheel/Tests/PaydayTest.lua
lua Projects/TNRF/Games/CrazyWheel/Tests/VaultTest.lua
lua Projects/TNRF/Games/CrazyWheel/Tests/PinkSlipTest.lua
python -B Projects/TNRF/Games/CrazyWheel/Tests/StudioReview.py
lua Projects/TNRF/Games/CrazyWheel/Tests/PresenterPoses.lua
blender --background --factory-startup --threads 4 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/host_studio.py -- clay
blender --background --factory-startup --threads 4 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/host_studio.py -- skin
blender --background --factory-startup --threads 4 -noaudio --python-exit-code 1 --python Projects/TNRF/Games/CrazyWheel/Art/host_studio.py -- motion
python -B Projects/TNRF/Games/CrazyWheel/Tests/PaydayReview.py
python -B Projects/TNRF/Games/CrazyWheel/Tests/VaultReview.py
python -B Projects/TNRF/Games/CrazyWheel/Tests/PinkSlipReview.py
python -B Projects/TNRF/Games/CrazyWheel/Tests/BlastReview.py
```

Use Blender 5.2, Python with NumPy for the audio check and Lua 5.4. Running the audio script without `--check` creates missing clips. It preserves existing files unless explicitly passed `--replace`.

For an isolated reel export, use `--stage-reels` in place of `--studio` with `board_export.py`. This writes the model and its metadata under Build and skips the finish manifest. Use the full `--studio` export before running the finish installer. The audio builder also supports `--stage-reels`. Pass `--project` and a rehearsal project path to StudioReview to test an assembled copy before replacing the running scene.

The ticket and chip builders use local Pillow, NumPy, the original hub contours and the authoring machine’s Georgia, Arial and Lato fonts. They draw the artwork in `Build/CrazyWheelStudioPreview/BetArt`. Only the Lato font is needed at runtime and its licence is under Interfaces/Fonts. The original sound builders are for the separate rehearsal stages. Keep the installed broadcast WAVs and sidecars during art rebuilds. [table.py](../../../Projects/TNRF/Games/CrazyWheel/Art/table.py) installs the sprites into Assets/Table, adds the generated canvas and references alternative frames in a disabled gallery so the scene importer loads them. Its optional `--project` takes a project directory. Rebuild with the corresponding project closed and preserve changes to generated objects separately.

[PaydayReview.py](../../../Projects/TNRF/Games/CrazyWheel/Tests/PaydayReview.py) tests both physical faces with a 3× match and checks the catch, lift, downward stroke, continuous travel, foot lifts, return to the mark, flight, remote timing and receipt over four rounds. Space and clicks on both former launch targets must leave the show clock alone. [VaultReview.py](../../../Projects/TNRF/Games/CrazyWheel/Tests/VaultReview.py) checks both cuts, in-shot motion, a held click, a manual pick, a timeout and the boosted balance over four rounds. [PinkSlipReview.py](../../../Projects/TNRF/Games/CrazyWheel/Tests/PinkSlipReview.py) exercises the centre and both ends, measuring the rendered pearl position against the chute and the credited tray. [PinkSlipTest.lua](../../../Projects/TNRF/Games/CrazyWheel/Tests/PinkSlipTest.lua) checks every pin and tray, long frames and a reload in flight. The native reviews replace the draws only in disposable copies under Build. [PresenterPoses.lua](../../../Projects/TNRF/Games/CrazyWheel/Tests/PresenterPoses.lua) checks peg contact, microphone travel, handset travel and the pearl handoff at each chute. It also checks waist alignment, stair acceleration and planted feet at 30, 60 and 144 Hz. [PaydayTest.lua](../../../Projects/TNRF/Games/CrazyWheel/Tests/PaydayTest.lua) exercises every prize pair, side, assignment and remote timing at five frame rates.

The Lua tests cover all 2,304 wheel start and target pairs, all 80 reel pairs against all 48 pockets, reel timing at 10, 30, 60, 144 and 240 fps, a long frame, interrupted playback and simulated reloads. [StudioReview.py](../../../Projects/TNRF/Games/CrazyWheel/Tests/StudioReview.py) checks both wheels and both reel strips against their artwork builders and derives matches from the rendered rotations. A 1,350 frame run at 30 Hz checked two rounds, both independent catches, the stationary wheel hold, every camera, all three moving documents and stable renderer allocations. The 1280 × 720 run on an RTX 5080 measured median renderer times of 0.295 ms CPU and 0.241 ms GPU with audio output disabled. The review also clicks a group bet, the chip selector and a single ticket, opens the prize guide and compares both receipts to the visible stops. [BetsTest.lua](../../../Projects/TNRF/Games/CrazyWheel/Tests/BetsTest.lua) checks all 3,840 settlement combinations, refused edits, duplicate settlement and 3,000 consecutive rounds. Captures go to `Build/CrazyWheelStudioPreview/Live*.png`.

## Mechanical review

Use [CrazyWheel-Colour.blend](../../../Projects/TNRF/Games/CrazyWheel/Art/CrazyWheel-Colour.blend) as the approved Blender 5.2 source. Render frame 1 with the broadcast camera to check the [approved finish](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/Colour.png). Keep the red sunburst, enamel shields, pastel wedges, brass, nickel pegs and lit rim. The raised signs use editable materials. Preserve the per-object material assignments on shared meshes during export.

[CrazyWheel-Clay.blend](../../../Projects/TNRF/Games/CrazyWheel/Art/CrazyWheel-Clay.blend) preserves the white geometry. Both files play frames 1–475 at 60 fps. The pull starts at frame 25, releases at 61 and coasts to rest at 445. The test passes 64 pegs and lands on the raised 1 at sector 33. The 48 equal sectors are a spacing test. The sequence and frequency of each symbol do not establish the odds.

- [Front](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/Front.png) shows the 2.52 m housing, raised number plates and four types of bonus emblem. All 48 shields share a 1.037 m mounting radius. Numerals and emblems share a 74 mm design height. The centre sign and its 48 lamp studs stay upright while the pockets rotate.
- [Three-quarter](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/Quarter.png) shows the drum, stationary rim, floor stand and projecting pins.
- [Pointer contact](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/Contact.png) shows the blade deflecting on its own pivot. Its keys follow peg position and a damped return. The coils are static detail.
- [Number detail](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/Numbers.png) shows the approved shield and pointer finishes at frame 44.

[wheel.py](../../../Projects/TNRF/Games/CrazyWheel/Art/wheel.py) and its sibling modules build the original geometry. [figures.py](../../../Projects/TNRF/Games/CrazyWheel/Art/figures.py) and [hub.py](../../../Projects/TNRF/Games/CrazyWheel/Art/hub.py) draw the numerals and centre lettering from contours. The tapered bonus names use Georgia Bold, Georgia Bold Italic and Impact converted to meshes on the authoring machine. No external fonts are needed to open the files. The review lights and backdrop stay in the proof collection.

Run the builder in a separate working copy to preserve hand edits. Its full run saves both models. To reproduce the finish alone, put [study.py](../../../Projects/TNRF/Games/CrazyWheel/Art/study.py) beside a copy of the clay in a fresh folder and run `blender --background --factory-startup --threads 2 --python-exit-code 1 --python study.py` there.

## Art review

- [Broadcast and controls](../../../Projects/TNRF/Games/CrazyWheel/Art/Concepts/01-Broadcast.png) shows the original composition. The right sidebar holds the bonus guide, Theatre and Lobby.
- [Studio wide](../../../Projects/TNRF/Games/CrazyWheel/Art/Concepts/02-Studio.png) sets the lighting, costume and materials. Use its emerald and raspberry spiral walls, gold-trimmed bulbs and reflective white floor. Review the revised wheel lettering and hub in the mechanical study above.
- [Pointer insert](../../../Projects/TNRF/Games/CrazyWheel/Art/Concepts/03-Pointer.png) shows the translucent red clicker at a brass peg. For the model, anchor the bracket independently of the rotor.
- [Presenter expressions](../../../Projects/TNRF/Games/CrazyWheel/Art/Concepts/04-Presenter.png) sets the face, ponytail, uniform and acting range. Inspect microphone grip, skirt clearance and arm reach in clay before texturing.

The built-in image generator used the supplied stage and interface screenshots as references. See the [prompt set](../../../Projects/TNRF/Games/CrazyWheel/Art/Concepts/Prompts.txt). These images are art direction only. The exact wheel sequence, sector counts and bonus awards still need design and testing.

## Overlay

Click **Live Chat** at the top left to hide or show the simulated chat. Clicking the messages also folds them away. The speech bubble opens the local event feed. At settlement, the middle-left list scrolls nine fictional audience returns for this round in pounds. Only names and amounts appear. The first five amounts use gold lettering. These figures are show scenery. They use the winning multiplier and never touch the credit ledger or bank. Both overlays give way to the pay table and history panel.

The countdown sits above two printed ticket rows with chips, Undo and Double below. Two translucent counters show the balance and total bet. Chips sit directly over the picture. When betting closes, the two rows shrink with the chips still on the tickets. The matching ticket carries the reel boost below its stake chip. Ordinary number wins retain the printed payout. Reel boosts and bonus results use an opaque inset inside the same gold rim.

During bonuses the history rack moves out of the shot. Pink Slip lights the assigned chute among 13 lamps. Blast Off pairs its three coloured pointers with a timed selection. At settlement the winning number or bonus ticket takes centre stage with its final profit multiplier, including any matching reel boost. A placed chip stays on that ticket. The table feed records returned credits and signed net change for played rounds. [table.py](../../../Projects/TNRF/Games/CrazyWheel/Art/table.py) uses [table_metal.py](../../../Projects/TNRF/Games/CrazyWheel/Art/table_metal.py) to build the trim alongside the original chips and tickets.

| Row | Number | Number | Bonus | Bonus |
| --- | --- | --- | --- | --- |
| Top | 1 · cyan | 2 · yellow | Payday · coins | Pink Slip · envelope |
| Bottom | 5 · rose | 10 · lavender | The Vault · safe | Blast Off · rocket |

### One round

The initial balance is 1,000 fictional credits. All amounts use integer hundredths. The controls offer 0.10, 0.50, 1, 5, 25, 100 and 500 credits. Reservation deducts the entire edit from available credit or rejects the edit. Undo remembers the last 64 edits. An empty slip and less than 0.10 remaining enable a free refill. There are no purchases or cash-out.

| Duration | Broadcast |
| --- | --- |
| 12 s | Accept edits until the bell. The show runs for the same duration with or without bets. |
| 4.4 s | Lock the slip and reveal the boosted symbol and multiplier. |
| 10–12 s | Hold the pull in the wide shot, then cut to the last clicks at the pointer. |
| 7.9 s on Payday | Keep the slip locked through the host’s toss and the final bounce. |
| About 14 s on Pink Slip | Pay the occupied collector. Keep bets closed until the return at 21.9 s. |
| 15.6 s on The Vault | Reveal the selected safe and apply the reel match. Keep bets closed until the presenter returns at 22.7 s. |
| 28.93 s on Blast Off | Pay the selected colour. Keep bets closed until the presenter returns at 48.42 s. |
| 4.3 s | Hold the ordinary result. The winning ticket animates for 3.3 seconds. |

For both numbers and bonuses, “YOU WON!” appears above the ticket only when the return exceeds the entire round's stake. The gold amount shows the difference in pounds. The reveal leaves settlement and the credit ledger unchanged.

### Wheel and credits

| Ticket | Pockets of 48 | Profit per winning credit before a match |
| --- | ---: | ---: |
| 1 | 19 | 1 |
| 2 | 13 | 2 |
| 5 | 7 | 5 |
| 10 | 4 | 10 |
| Payday | 2 | 2–50, mean 12 |
| Pink Slip | 1 | 2–100, mean 20 |
| The Vault | 1 | 2–200, mean 20 |
| Blast Off | 1 | 5–100, mean 25 |

A winner gets its stake back once plus the stake times the listed profit times the matching reel multiplier. Net change subtracts the whole slip from this return. In the [Moon example](../../../Projects/TNRF/Games/CrazyWheel/Art/Review/PresenterMoon.png), a 5-credit stake, 30× face and 3× match return 5 + 5 × 30 × 3 = 455. Net change is +450.

Each new spin independently gives the bonus group a 20% chance. Payday has two of the five bonus pockets and lands 8% of the time. Pink Slip, The Vault and Blast Off each land 4% of the time. The remaining 80% is shared equally among 43 number pockets. The pay table rounds percentages to one decimal place. A locked round uses the pocket already saved with the book. These credits stay inside the show. The desktop ledger and wheel both score pockets 40–43 as Payday, 1, 2 and 1 respectively. Standalone history lasts for the session.

## Production order and reviews

| Step | Deliverable | Review before proceeding |
| --- | --- | --- |
| 1. Concept | The three frames above and an expression sheet for one original host. | Approve the broadcast composition and presenter. |
| 2. Mechanical prototype | White Blender wheel, separate stationary frame, hub, pegs and sprung flapper. Bring it into a standalone guest scene and prove it in a temporary Gander page. | Watch a full spin inside the flat. Read the final sector without enlarging the window. |
| 3. Studio | White stage and cashier windows, camera blocking, then clean UV islands, checker pass, painted textures and lighting. | Approve clay first. Review the textured wide and close-up at monitor resolution. |
| 4. Presenter | One human-proportioned clay model. Inspect the silhouette, hands, neck and shoes. Unwrap and paint to the mesh. Rig the jaw, brows, lids, fingers and jacket. | Approve clay, then skin, then a contact test with the spinning wheel. |
| 5. Playable broadcast | One complete ordinary round, host gestures, original audio, live controls, receipt, results history and saved credits. | Play ten rounds in standalone and embedded views. Verify every pointer stop, stake and receipt. |
| 6. Specials | Payday, The Vault, Pink Slip and Blast Off are playable. | Force each outcome in development and test timeouts, tab switching and resume. |
| 7. Website polish | Finish the Debt365 landing page, Gander search and icon, rules, history, inline player, volume and device transitions. | Test alongside Spin and League. Verify saves, power cycles, repeat visits, frame time and audio cleanup. |

### Animation and sound

Use the existing presenter rig for further acting passes. Check shoulder and waist joins at broadcast distance, alternate gestures and leave room between spoken lines.

Drive the wheel from one continuous angle and a single selected stop. During the pull, match the palm to the moving peg. After release, let it coast and slow into the chosen pocket. Animate flapper recoil and trigger mechanical sounds from crossed peg indices, including when several pass in a frame. Blend fast clicks into a rolling sound and separate them again as speed drops. Verify the pocket under the fixed pointer before revealing the result. Test at 30, 60 and 144 fps and with a deliberately long frame.

The guest master mutes the entire feed in the background. The live show continues to advance. The player’s speaker setting survives tab changes.

## RetroModern integration

### Browser and monitor

[NightWeb](../../../Projects/TNRF/Scripts/Lua/NightWeb.lua) keeps the existing numbered shortcuts and adds the Debt365 address. [DebtSite](../../../Projects/TNRF/Scripts/Lua/DebtSite.lua) supplies the site navigation, public search entries, live lobby and desktop player. The bonus paths `/payday`, `/pinkslip`, `/vault` and `/blastoff` open their guides. [DebtSports](../../../Projects/TNRF/Scripts/Lua/DebtSports.lua) supplies the fictional fixtures, prices and demo slip. Keep these interactions in the browser tab so they cannot reserve or settle a Crazy Wheel ticket. The desktop and phone share [debt.css](../../../Projects/TNRF/Interfaces/Desktop/debt.css).

The [guest view](../../Scripting/API/Guest.md) starts at the left edge and uses 1024 × 576 layout pixels in Standard or 1116 × 628 in Theatre. The remaining width holds the right sidebar. Only the expanded picture takes game input. Worktop places the active picture at the window's depth in monitor coordinates and uses the same rounded rectangle for input. The RmlUi cabinet displays need a runtime with guest document support.

[DebtShow](../../../Projects/TNRF/Scripts/Lua/DebtShow.lua) keeps one broadcast running across the preview and player. Switching tabs, minimising Gander or leaving the PC mutes the guest while the show clock continues. Confirmed bets settle and expired bonus timers use the automatic selection. Leaving the site, closing the last Debt365 tab or browser, or starting another guest releases the slot. An active or suspended League match or an open Spin session takes priority over a new preview.

### Site artwork

The original sprites in [Desktop/art](../../../Projects/TNRF/Interfaces/Desktop/art) are drawn deterministically with Pillow and NumPy. The generators use the project’s Lato and PT Serif fonts for lettering and require no external media.

| Generator | Artwork |
| --- | --- |
| [debt_pitch.py](../../../Projects/TNRF/Games/CrazyWheel/Art/debt_pitch.py) | Floodlit football stadium and ball |
| [debt_sports.py](../../../Projects/TNRF/Games/CrazyWheel/Art/debt_sports.py) | Sports icons, crests and slip |
| [debt_slots.py](../../../Projects/TNRF/Games/CrazyWheel/Art/debt_slots.py) | Six illustrated slot covers |
| [debt_prizes.py](../../../Projects/TNRF/Games/CrazyWheel/Art/debt_prizes.py) | Four bonus illustrations |
| [debt_studio.py](../../../Projects/TNRF/Games/CrazyWheel/Art/debt_studio.py) | Debt365 lettering, Crazy Wheel title, stage, tiles and navigation |

The older show stills use the project’s StudioClose, PresenterFloor, PinkRelease, VaultPick and BlastPick captures. The four ticket marks come from tickets 5–8.

### Book and replay

[DebtLedger](../../../Projects/TNRF/Scripts/Lua/DebtLedger.lua) owns the show balance in the optional WEB1 section managed by [WebBook](../../../Projects/TNRF/Scripts/Lua/WebBook.lua). Direct Flat previews keep it in memory. The ledger stores integer hundredths, separate from the bank. When betting closes it records the round, seed, stakes, wheel pocket, reel stops and bonus assignments. An accepted safe or pointer choice is saved separately. Settlement checks the return and resulting balance against the recorded choices before opening the next round. Repeated settlement messages for the previous round receive an acknowledgement without another credit.

[ShowSession](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/ShowSession.lua) joins a fresh broadcast mid-spin with zero stake. A saved locked ticket instead replays its seeded spin and restores the saved choice when the board opens. The replay uses the existing reservation. The desktop acknowledges reservations, choices and settlements. The optional `cwHistory` string keeps the latest 21 settled results per book. Older books build that history from new settlements.

The desktop homepage was visually reviewed in the running Flat with Crazy Wheel active. At 1280 × 720 the windowed monitor showed the navigation, eight categories, four fixture rows, the empty slip, four jackets and the playing thumbnail together.

**Pending in-game review.** On both devices, switch odds format, replace the selection, open a demo receipt and browse a slot preview. Check that a second tab starts with an empty slip and that the bank and show balances stay unchanged. On the PC, expand and shrink the same spin. Switch tabs or minimise Gander during a bonus and check silent settlement after timeout. Close the last tab during a locked round, reopen the show and reconcile the wallet and saved history. Check cabinet clicks at both window sizes and audio cleanup on launching League.
