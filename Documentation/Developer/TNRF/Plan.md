# TNRF · Current direction

## First playable chapter · 17 December 2026

### Luma desktop

The default column contains Recycle Bin, Gander, Banter, RetroModern, League of Rejects, TNRF and Downloads. The remaining files live in Explorer, with saved moves taking precedence. The new desk icons and tray chevron are original procedural artwork. Postbox and Files start pinned. Drag from the desktop or Explorer to the bar to pin, right-click to unpin. Up to ten pins are stored per book in the optional pcPins preference. A direct scene preview keeps changes in memory. Verify folder launch, duplicate drops, restart and removing a pinned file.

### League of Rejects · client reviews

When checking the role reveal, watch the centre portraits and Lock In button as the gates part. The flare should be gone before the first gap opens. Finished effects move offscreen because a near-zero scale can leave a visible line on the monitor.

The match prompt gives Marcel 12 seconds to accept. Four clipped quarters of one original 64-frame arc texture follow the same clock as the timeout. At ten accepts the gates close, show his current position and open onto both teams. Draft input and the 30-second clock wait for the gates to clear. Reduced motion holds the position seal still. Check all five positions, late acceptance, decline, timeout and retry from the lobby. The preview starts in the flat with the party assembled. The main game still starts at the title.

Loot and Rejects own their launch timing. Worktop skips the generic startup timer for these two windows because changing the taskbar label replaces the desktop markup and restarts RmlUi animations. The launcher positions its download bar from elapsed patch time after each redraw. A 30 fps capture on the RTX 5080 checked both logos, sign-in, the windowed client, the full-monitor loading sequence and combat in [The High Street](HighStreet/README.md).

The approved Rejects Rising homepage, navigation and friends rail are in the project. The Scrap Pass displays example progress. Mode selection and the party lobby are approved and integrated. Champion selection and the separate match loading window are approved and integrated. Profile, Collection, Loot, Clash, Store, Patch Notes and the social controls are approved and integrated. The two alternative mode landing pages are promotional. The first match design step is [The High Street](HighStreet/README.md).

### Marcel’s phone

The phone keeps the 480-line device presentation. Opening a message, switching apps and unlocking happen on the handset. The player can revisit the same conversation or site without replaying the opening exchange. Recent apps use up to four local previews to avoid running multiple documents on the glass. Previews above 64 KiB fall back to the app icon. Personalisation and recent apps last for the visit. Shared mail and orders still use the selected book.

A 29-second in-world capture at 30 fps on the RTX 5080 checked a reply and notification, both weather locations, a Notes tick, photo swiping, Post to SlopTube, Worcester Wire, switching back to SlopTube, Control Centre, wallpaper, lock and swipe up. Scripted mouse and keyboard input exposed a banner timeout that dismissed the next browser visit. The second capture verified the fix. A physical controller and manual editor playthrough remain unchecked.

### Luma workstation

The taskbar occupies 48 pixels of the 720-pixel desktop. Search keeps its 236-pixel width with eight, nine or ten app icons. A ten-second runtime capture on the RTX 5080 at 30 fps used scripted input to search for Notepad, open Task Manager from the tray, minimise and restore it, switch to Task View and launch Y. The 360p presentation is unchanged.

A 27-second in-world runtime capture checked File Explorer selection, Gander tab-strip dragging, maximising, loading Worcester Wire, minimising and restoring, Studio, both Task Manager tabs, opening a note from Documents, the File menu, Banter and Postbox. This was scripted mouse and keyboard input at 30 fps. The chapter still uses the same 360p device presentation.

17 December 2026. The current desktop and Files share a simulated drive. Make a folder in Documents, write a note, save, drag it into the folder and open it again. The lock screen waits for a lift and a separate sign-in. Players returning with a pending story reply still reach the inbox shortcut directly.

A subsequent 20-second runtime capture on the RTX 5080 at 30 fps checked the revised startup with discrete display changes, delayed diagnostics, a stationary lock screen and swipe to sign in.

A scripted 49.7-second in-world Flat capture on the RTX 5080 at 30 fps exercised firmware, lock, swipe, sign-in, folder creation, Notepad and a file drag. A separate 11.6-second run used the desktop menu, F2, deletion and restore. A memory-backed book test checked reloading, deep copy, invalid moves, restoring an edited note and clearing created items. Editor Play Mode automation covers the keyboard path. Live mouse feel in the editor, a physical controller and laptop timings remain unverified.

Window 9 now runs Task Manager. The desktop, tray, taskbar context menu and Settings share one process list. Studio retains editing, saving and playtesting. Its former build queue and executable export are retired. Restart from Power with several apps running. Expect a clean desktop after login. Lock instead to retain the running apps.

A 36.6-second scripted runtime capture at 30 fps on the RTX 5080 opened Files and Studio, opened Task Manager from the taskbar, switched to Performance, ended Studio and restarted. Only Task Manager appeared when opened again. A memory-backed test covered restart, update and restart, shutdown and lock, including saved documents, wallpaper, drafts, browser tabs and Studio edits. Resource readings are simulated. Direct previews run without a selected book.

The studio, castle, library and Worcester film lead to **Chapter 1 · The Draw**. Explore the flat in first person. Reply to the group, acknowledge the delivery on the PC, then see the courier and answer George. This visit ends by choice. Returning to the title keeps the opening checkpoint. Web activity is optional and saved on interaction.

### Desk PC direction · 19 December 2026

The creator wants the desk PC and phone to behave like real hardware rather than a themed menu. The PC will also host a fictional five-a-side MOBA with its own client, played with the friend group and simulated players. These choices are agreed.

- **Power.** The PC starts fully off. Marcel presses the tower button. The tower and monitor LEDs, standby and wake, the backlight on black and the monitor's input and No signal badges sit on the physical objects, outside the desktop document. Shutdown reverses the sequence. The working OSD menu and the sounds are deferred. This pass is silent.
- **Models.** `Desk gear` in The Draw.glb is a single mesh with one material. The tower's three front fans are under the left of the desk and the power button is the 23 mm disc on top of the case. Add small project meshes for the LEDs and button rather than re-exporting the bedroom.
- **MOBA.** It is satire with an original name, roster, map and client, not League of Legends or its assets. The match renders live on the in-world monitor with the room still visible. The engine has no way to draw a scene camera onto an `rm.screen` surface, so this needs an approved engine proposal before work on the match starts. The first playable match is the full 5v5 map with three lanes and a jungle. The friends invite, queue, play and talk about the game on the phone.
- **Order.** Power and monitor pass, client shell, lobby and champion select, rendering proposal, match, persistence. The full map from the start makes the match and its bots the largest risk. Profile ten champions, minion waves and towers in the single Lua VM early.

- **MOBA shape.** The client is a Luma app built from RML pages. The match is its own RetroModern project, edited and tested on its own, and TNRF runs it as a guest world (see the 19 December decision in the engine architecture). Its live view appears on the monitor in a modern look while the room stays retro, and TNRF draws the client and the HUD as Luma pages over it. The match runs in the guest's Lua at a fixed 20 Hz on a 2D walkable grid with fog of war, with no physics engine. Champions, abilities and items are data. The engine work starts with a tiny test project running live on the monitor with input, before any MOBA content. Done so far: `Games/Spin` runs live in the Arcade window from `Spin test.exe` (checked by hand on 19 December). Input forwarding while that window is in front and messages between the two worlds work too (checked by hand the same day). Next is the client shell, which needs the game and studio names. Right-click moves and Q, W, E, R, D and F cast. Utility-scored bots fill the enemy team and the friends play as Marcel's team with voices from the group chat. Matches are tuned for 12 to 15 minutes. The first release has ten champions. The parody plays straight, with the jokes in names, lore and chat. The creator will supply the game and studio names. Build the client shell first.

The power pass is in. The courier's last flash trips the PC during the reveal, so the player meets a dark tower and a sleeping monitor. Press the tower button to boot. The Windows Debug suite passed all 481 tests on 19 December. Play Mode sections cover the trip, the cold boot timeline, the input badge, shutdown from Power, the sleeping monitor and restarting from the tower. A Debug player run of Flat on the RTX 5080 imported Desk power.glb without warnings and showed the No signal card after the reveal. Manual checks remain for finding the button from the chair and standing, the look of the dark shells and amber LED at 240 lines, the screen light fade and gamepad use. Keyboard and mouse lighting stays on while the PC is off.

### Gander

Check the first launch and repeat launch separately. Browse a site and switch away before its photos arrive. Returning to the page should show the completed layout. Revisit the address, force a refresh, and check the same site on the handset for accidental PC loading controls. Restart the PC and check that Gander opens at Home without the previous tabs or warm cache.

The five service sites and SlopTube are active. The browser still carries all sites. Luma opens Y and SlopTube as independent desktop windows. The phone has these two apps plus Mild Panic, MealDealers and ParcelForceful. Use the existing web book for shared activity. Each app keeps its own navigation during the visit so the player can check a payment or follow a link without replacing a browser tab.

On 17 December 2026, a scripted Release Flat playthrough on an RTX 5080 exercised the desktop, launcher, overlapping windows, SlopTube playback, notifications, phone home screen, app switching and local search. At 1600 × 900 the renderer reported a 427 × 240 scene and a 1281 × 720 transfer during document use. The focused device detail setting is unchanged. Mock book checks covered card rejection, a single successful payment, tracking, proof of delivery and shared Y and SlopTube activity. The new PlayMode sections exercise window ownership, tab isolation and phone app history. Live controller feel, speaker sync and laptop performance still need hands-on checks.


On 17 December 2026, the isolated Flat renderer captured each service on a 1600 x 900 display at the existing device detail. Scripted traversal reached 440 desktop routes and 441 handset routes. The layout check reported decorative card rings outside the clipped card on mobile. The viewport remained 390 pixels wide and the rings were clipped correctly in the capture. The Windows Debug suite passed 481 tests. The desktop and handset checks used scripted input and mock books. Live controller feel and performance on other hardware remain untested.

To check persistence, place an order after thawing the card, confirm one debit and follow the courier. Check the statement and delivery proof in PC Files. Vote on a thread and reopen it on the other device. Submit a prayer, switch devices and view Prayer tracking. Confessions are private to the current tab. Both staff answers still unlock the incident memo.

The approved Y site is in the active project. At 1600 × 900, both Release Flat captures from Gander matched the approved PC and phone images byte for byte. Windows Debug passed all 479 tests including the public timeline on both devices. A separate mock book check covered bookmarks, poll, search, follow, mute and note ratings in both directions.

The approved Crumbs Club site is in the active project. Both Release Flat homepages matched their approved desktop and phone captures byte for byte. The Windows Debug suite passed all 479 tests, including a timed Dunk Test regression for duplicate bonus stamps.

The approved Rightmoan preview is in the active project. The Release Flat desktop capture on the RTX 5080 matched the preview byte for byte at 1600 × 900. A scripted check on both layouts exercised agent replies, viewing conflicts, favourites, comparisons and persistence. The Windows Debug suite passed all 479 tests including opening the second browser tab.

Check both layouts at the usual 480-line device detail. In a disposable book, freeze the card from the handset, check a declined purchase on the PC, then unfreeze, order once and follow tracking. After the knock use the front door to collect, then interact again to leave. Reopen the book and check the ledger, bookmarks and downloads. Try the Wire story, SlopTube clip and staff page in any order. None of these side paths should gate the delivery email, standing or leaving.

On 17 December, an isolated Release Flat capture on the RTX 5080 used a 1600 × 900 window with the 427 × 240 scene and 360-line devices. Both Worcester Wire front pages matched the chosen images byte for byte. Checked the directory and all 15 sites on the PC and handset. Fixed the Rightmoan wordmark and desktop listing widths during review. Local script traversal reached 256 addresses per device, including alternate routes. Check Ctrl+L and search for “chip” to reach the individual MealDealers item. Verify that moving £5 to savings, reloading the book and withdrawing it leaves the total unchanged. SlopTube now has nine silent clips. Live gamepad feel and lower-end GPU performance remain separate checks.

Release checks on 16 December used the Flat renderer in an isolated scene copy. Desktop and mobile captures covered the directory, shops, news, conversation, banking, staff and entertainment pages. A local traversal reached 78 desktop and 79 phone routes. A 30 Hz input replay in the player ordered a chicken burger on the desktop, opened the tracker from Josh's handset message, walked to the front door, collected the order and registered a one-star rating. Check real controller feel and live sound separately. The original three short SlopTube loops have captions and no audio.

### Window to desk

JohnGregoryCourt and Flat share the bedroom meshes and the last portrait pose. The courier enters through the window and disappears at the curved display. ChapterReveal drives the hands, head and monitor light on both sides of the cut. Keep the two portrait lenses matched. Two extruded meshes sit between the camera and the face. The head leaves the frame at 5.55 seconds as the camera rounds the shoulder. At 6.25 seconds the player owns the camera, seated with both hands on the desk.

The view from the window places the printer chest behind the gaming chair. The bed fills the old wardrobe recess with a cabinet at its foot. Keep the lane to the left of the chair clear. From standing, aiming at the drawer takes priority over sitting. Check that interacting after standing returns to the seat. The bedroom door swings on approach. No chapter prompts or notification banners draw over exploration. Both device interfaces now render on their physical screens.

The 16 December capture used isolated copies of both scenes, the Release player renderer and offline audio on an RTX 5080 at 427 x 240 and 30 updates per second. Inspected the courier, portrait cut, title, camera move, seated desk, cup and stand from game frames. All 728 frames matched after applying the exterior visibility schedule to the new bedroom. Play Mode tests cover normal progression, skip, reseating, drawer, bed collision, phone, PC and the hallway route. The articulated mannequin is temporary. Recheck the feel of mouse and gamepad movement in the editor after changing its dimensions.

The close-up revision replaces the segmented headset with a padded band and runs the filament from reel to feeder to extruder. The title follows the portrait dolly. At 427 × 240 the main letter faces centred on pixel coordinates (213, 119.5) in frames 258, 293 and 310 of the revised 30 Hz window capture. During a sip, the typing hand gives way to a curled hand parented to the mug. The forearm follows that wrist and the coffee surface counter-rotates with the tilt. Play Mode checks the centre, both hand states, tilt, surface orientation and return to the desk.

### Heaven visibility check

Open Heaven, press Play and pause on the chamber around 26 seconds. Orbit in Scene View and toggle Game culling to see the front of the building disappear. Resume through the office cut at 82 seconds. The free camera can see portions of surviving ranges beyond the frustum. Chapter 1 also deactivates whole groups based on its windows and partition.

The hidden Release player on the RTX 5080 submitted 116,461 triangles at frame 520 and 47,204 at frame 1650 on the 20 Hz run. The observer using the game matrix matched both triangle counts and both whole-mesh rejection counts (116 and 189). Mean submitted triangles from 7 to 116 seconds fell from 133,830 to 105,748. Of 432 comparisons across the opening at 427 × 240, one pixel differed at each of frames 1240 and 1520. These measurements describe submissions and image comparisons, not frame rates on the laptop.

### Opening scene split

Heaven and the six city locations are separate scene files. On the RTX 5080, the hidden Release player rendered the film at 427 × 240 with a 50 ms simulation step and reached Flat on frame 4299. Each edit camera was also rendered without starting scripts. One cold run measured 2.05 seconds importing 146 assets on opening Heaven. With these assets ready, the six city handoff updates took 18–44 ms. Loading each set on demand had taken up to 1,036 ms on the same test. These are single-run CPU timings, excluding final presentation. Check live music joins and low-end hardware separately.

### Flat visibility

The exterior film still uses Foregate. In Flat the adjoining units are grouped and inactive. The two window rectangles at Z = −0.118 m control the street and rain together. The study partition can hide the opposite opening and the study equipment. The desk and objects near the door stay separate. Keep the bounds in `Flat.lua` aligned with the model and the 640 × 360 walk camera when editing the layout or framing. Use Scene View's **Game culling** in Play and check the doorway, edge-on views of both windows and the turn back from the computer.

A Release player harness on the RTX 5080 compared 48 fixed views and 144 positions and angles sampled across the walkable area with the preceding geometry patch. All 192 pairs matched pixel for pixel at 427 × 240. Mean submitted triangles fell from 64,650 to 40,430 and draw calls from 87.9 to 54.4. These are submission counts. Laptop frame times still need a hardware run.

### Chapter playback

On the RTX 5080 the fixed-step Release player recording covers the window approach, chapter reveal, both chats, email, browser, arcade and walk to the kitchen. The 67.75-second clip decoded to 4,065 frames with stereo sound mixed by the engine offline. Check live sound and controller feel in both hosts. The five pedestrian groups were sampled from 10 to 240 Hz with a minimum centre spacing of 1.36 m on the fixed steps.

The previous specification, project snapshot and campaign regression are in the local archive **TNRF - Scattered Kingdom archive 2026-12-15.zip**. The later scenes and their scripts remain in the project for recovery. Their presence does not commit the game to a genre, story or progression system.

## The Divine Lottery · 215-second cut

The player can give the lottery machine an extra turn. Let the audience see the six winners before the manager reacts. Hold on the rule book so the audience can discover the loophole with the clerk. The result is binding. God’s decree gives the staff a way to challenge the winners’ conduct. Give each friend a guardian, then follow only Marcel’s cyan courier into Worcester. Keep every line in floating 3D type. Leave future intermissions for later.

Review the [shot and sound timings](Authoring.md#foregate) in both hosts. Play once without touching the crank, then try **E** and the controller’s **West** button on separate runs during 35.30–39.75 s. Check that the burst leaves the result and timing unchanged. Test the same inputs outside the draw. Check skip during the draw and again during the street journey. Replay from the library and listen for a single start of *Divine Audit*.

## Playback checks

### Geometry pass · 16 December 2026

The Intel capture recorded 9,115 frames at 427 × 240 internally. Time inside scene drawing accounted for 71.7% of frame time and readback accounted for 22.5%. Submitted triangles tracked the CPU wall time in scene drawing closely across all three scenes. Driver waits can be included. The 2.51 s load into Foregate is a separate issue.

Simplified seven Blender exports offline with meshoptimizer 1.3.0. Kept detailed source models, texture files, original object IDs and material assignments. Partitioned large static sets into local draw bounds. The trade-off is more draws when a whole set is visible. Avoid flattening the child sections on export. Check fine lines on the train, small props, lettering and the gate against the original when changing reduction settings.

Release player harness on an RTX 5080, PS1 Widescreen, 0.05 s updates, sampled every fifth update. Compared 529 frame pairs at half-second intervals. Counts are mean submitted triangles in matched samples. The flat test used the starting camera.

| Scene or interval | Original | Optimised |
| --- | ---: | ---: |
| Title and library | 141,204 | 88,482 |
| Foregate including Heaven and Worcester | 320,154 | 146,009 |
| Court approach, 190 to 213.5 s | 928,585 | 345,506 |
| Flat, first 24 s | 438,266 | 73,826 |

The peak Foregate sample fell from 1,103,103 to 457,348 triangles. The peak draw count rose from 280 to 481. Reprofile on Intel at a fixed window size before estimating the change in FPS. A clean portable extraction with the patch completed a 1,600-frame standalone recording on the development desktop.

### Scene inheritance and runtime profiling · 16 December 2026

TNRF.rmproject v2 selects PS1 Widescreen. Leave Game preset on Inherit for new scenes. A named scene choice overrides the project. Use the updated editor and player together. See [runtime profiling](../ApplicationAndInput.md#profiling-the-standalone-player).

Applied the cumulative runtime patch to the original Chapter 1 portable archive. On an RTX 5080 at 1920 × 1080, five short captures totalled 8,812 frames at 427 × 240 internally. These covered the title, a copy of Foregate without its scene override, a seek to 123 seconds for the street, an F8 start and stop test, and a seek to 211 seconds for the Flat transition. The seeks changed only a disposable test script. During the street sample the median readback was 2.29 ms and median frame time was 3.34 ms. The first Flat frame took 159.33 ms, including 153.04 ms in scene transition work. Capture on the target laptop before choosing a general optimisation. Check warm transitions separately from first use.

### PS1 Widescreen patch · 16 December 2026

Applied the three replacement scenes to a fresh extraction of the Chapter 1 Windows playtest. The Release player harness used the packaged shaders and checked all 4,831 updates at 20 Hz through the title, library, film, phone, PC and return to the title. Every check reported 16:9, 240 lines, five-bit dithered colour and zero warp, snap and precision reduction. All seven focused checks passed in both Debug and Release.

### The Binding Draw · 215-second cut · 16 December 2026

In the revised 240p recording, five guardians fly through the open gates while Marcel’s courier stays for “Mind the step”. The courier then climbs towards the cathedral above “Some time later in Worcester...”. The editable Heaven take is *Heaven - Through the Gates.blend*. The 22.55-second review clip starts at 103.45 seconds.

The Blender 4.5.14 working copy has 25 camera marks and the score packed into the file. The Blender preview follows the unattended draw. In the player, a single press of E or West between 35.30 and 39.75 seconds works the lever and briefly speeds up the sampled ball motion. The motion data in DrawTracks.lua is a 30 Hz bake of 32 ball centres from a 240 Hz simulation. The curtain uses 20 overlapping, independently animated folds.

On an RTX 5080 the Release player returned to Title after the unattended run. All 430 half-second samples before return reported 240 lines, five colour bits and zero affine warp. The fixed-step recording pressed E at 36.4 seconds and decoded to 12,900 frames at 1280 × 720. Its audio was mixed separately. The complete Debug suite and targeted Release checks passed, including the two input paths, gate swing, permanent sign, book, letter and handoff. Check speaker playback in the editor separately.

A direct check of the stereo PCM samples in *Divine Audit* confirmed a duration of 215 seconds and silence from 43 to 44 s and 65.20 to 69.50 s. The last 99 seconds match *Divine Lottery* from 60 s onwards byte for byte. This checks the audio file only. Review the mix against the live shots in Game View and Runtime.

### Previous Divine Affairs cut · 184 seconds · 15 December 2026

Blender 4.5.14 built the palace, desks, office, stage and gates. The local **Heaven - Divine Affairs.blend** contains 24 camera marks, a 30 Hz performance preview and the packed score. The runtime uses the meshes in `Celestial Office.glb` and the tracks in `NightShift.lua`. The glass, wing shading, thunder flashes and Worcester handoff should be judged in the player. The final player has a smaller punch on “HE KNOWS.” to keep it inside the left edge.

On an RTX 5080, a Release player copy with isolated saves ran Foregate through the return to Title. All 368 half-second samples before the return reported 240 lines, five colour bits and zero affine warp. The two brief full-screen flashes during dialogue use a white panel. All dialogue is mesh lettering. The 60 Hz fixed-step recording decoded to 11,040 frames at 1280 × 720 with the score mixed separately. These frame counts check timing and framing. Live editor audio and sustained playback speed still need a listening and performance pass.

### Previous 159-second lottery cut · 15 December 2026

The Release player on an RTX 5080 reached Title again after 3,180 updates at 20 Hz. The PS1 Widescreen quotation used one draw. The 16.05-second frame used 37 draws and no UI quads. It matched the frame before vertex welding exactly. The celestial model went from 34,901,016 to 19,987,776 bytes. The desktop preview rendered 9,540 frames at a fixed 60 Hz step with audio added separately.

The offline PlayMode mixer matched the intended initial silence and the handoff into Worcester through 65 seconds. The maximum absolute difference in per-second stereo RMS from the source at 90 percent volume was below 0.0007. This checks playback without a sound device. All 148 script bindings, parent links and mesh, material and sound references resolved. The opening retains all 906 previous object IDs.

### Previous Night Shift cut · 15 December 2026

The winged eye carries the joke from the gate into the streets. The studio credit sits over the river at 13.14–16 s, before Starring. The 105 s score and all six cast credits retain their original timing. The angel leaves Marcel’s sign unobstructed and returns on the street side of the building.

On an RTX 5080 the Release player reached the title again in both smooth and PS1 Widescreen captures. The 240p frames at 1.55 and 4.55 s had 55 draws and zero UI quads. The full 60 Hz preview contains 6,300 rendered frames with Last Bus Home added separately. The smooth-render comparison at 87.05 s showed the white patches behind the board before the slab repair and continuous brickwork afterwards. Checked the end positions of all eight floors and the scene’s 68 script links.

### Previous Worcester revision · 15 December 2026

The Release editor launched the saved project in its own window. The Runtime log recorded Title, Foregate and the return to Title 105 seconds later. Editor Play also reached Foregate. An offline probe mixed the actual Last Bus Home source after the first PlayMode script update. Stereo RMS over the first three one-second blocks was 0.0199, 0.0559 and 0.0149. This checks the mixer independently of device volume.

A separate copy selected PS1 Widescreen for Foregate on an RTX 5080. The 6,300-frame capture at 60 fixed steps per second covers the whole opening. The reference MP4 pairs the rendered frames with the score separately. Check the postcode line, the Severn lettering and Foregate at 4, 11 and 17.5 seconds. Inspect the skyline, windows and curtains on the approach from 80 seconds. The long roof edges now project 43 mm beyond the brick faces. Thin railings and mullions can still cross individual pixels at 240p. Capture rate is independent of real-time frame rate.

### Route checks

- Start from Title. Check the studio sequence, castle flythrough, START and all three books.
- Open a new book and follow the full page flight. Verify the chapter reveal clears to a movable camera and the phone can be opened before using the PC.
- Reopen the same book. Skip the page flight and then skip the film. Check entry to the chapter, then use the front door to return to START.
- With an isolated legacy save, verify that playback leaves its bytes untouched. Test cancel and confirmed deletion on disposable data only.

An earlier fixed-step Release player run on the RTX 5080 loaded Title, Foregate, Title, Foregate and Title. It exercised natural completion, replay and skip. The only file in the isolated save directory was the selected book at marker 332.

## Optional widescreen preview · 15 December 2026

The Worcester intro inherits the viewport choice in Game View. To keep one look for a particular scene, open it with Play stopped, deselect all objects, choose **Game preset** in the Inspector and save. Use **Inherit** to clear that assignment.

A separate Release project copy assigned **PS1 Widescreen** to Foregate alone. All 210 sampled opening frames reported 240 lines, five bits per colour channel and zero affine mapping. The RTX 5080 capture of the station approach decoded at 1280 × 720 for 840 fixed steps at 60 Hz. This is a silent preview of a 427 × 240 render. The live editor showed the dithered Foregate shot with Inherit selected. Undo, reload and changes while playing have automated coverage.

## Title colour check · 15 December 2026

Keep cinematic lighting off for Title. Check the studio background, storm flight, castle, window approach and open books on the same route. In the Release player capture on an RTX 5080, 45 sampled 960×540 frames matched the RGB output of the shaders at `1745665` exactly. Both runs used the current player and project with isolated saves, 340 idle steps, one Enter step and 90 idle steps. The Worcester scenes keep their explicit lighting settings.

## Phase 2 - Devices

After the portrait, use Tab or North to raise the handset. Reply in Taco Bell Advisory Group. Left and right switch to Palmer Poo TV and back. Home or West opens the launcher. The phone also has Notes, Weather, Calculator, Clock and Settings. L locks the device. Tab puts it away. Messages continue arriving during desk use.

Look towards the monitor and press E or South. Use the dock or arrow keys and Enter. Postbox holds the lottery receipt once Marcel has replied. Sign, step away, then check George's question on the phone. Backspace or East returns through the PC views. The voice room simulates the call. Neither device contacts a service. The fictional websites, arcade and chat state reset when leaving the flat.

Ship Interfaces, including Lato Regular and Bold from [Google Fonts](https://github.com/google/fonts/tree/main/ofl/lato) and the bundled SIL OFL licence. The handset casing comes from the bedroom model. The rounded glass and mannequin grip are project meshes. Artwork in the local pages is built with RML and RCSS.

A 1280 x 720 capture at 30 updates per second on an RTX 5080 verified the chapter handoff, both chats, home screen, monitor, three websites, arcade, voice room, signed receipt and courier. This checks functionality. Performance on integrated graphics remains unmeasured.

### Window and app interactions

The desktop starts with RetroModern open and Postbox selected on the taskbar. Drag the title bar, double-click it to maximise or restore, or pull the lower-right grip to resize proportionally. The active taskbar button minimises its window. A second press restores it. Click the clock for notifications, the left menu for apps or the strip on the right to hide and restore windows. Home or West switches keyboard focus between an app and the taskbar. Backspace or East minimises an app, then leaves the PC. Step away keeps window positions and app state for the visit. The arcade pauses in the background.

On the phone, Home, West or the bottom bar returns to the launcher. Each app expands from its own icon and contracts back to it. The status area stays fixed. Check a rapid reversal, a message arriving on another page and switching between the two devices.

### After Hours desktop review

On 16 December 2026 the Windows x64 release capture used an RTX 5080, a hidden 1280 × 720 runtime window and scripted input at 30 frames per second. The 28 second clip covers the menu, picture preview, wallpaper change, Files project launch, Play, resizing and moving Studio, all three sites, Chip Run, Voice, the notification panel, Postbox and leaving the chair view. Capture cadence is fixed for review and does not measure throughput. The debug suite passed 478 tests, including the flat route, image limits and GPU texture orientation. Interactive editor review remains open.

### Device legibility

Keep the PC focused through the desk camera move and the phone through its lowering animation. The active mode alone consumes actions. A 1600 × 900 release capture compared the same desk and phone poses with 240, 480 and 720 transfer lines using the surface layout, GPU readback and CPU expansion. The 720-line option was too crisp for the intended look. The selected 360-line grid keeps visible pixel steps while making chat messages and desktop labels clearer than at 240p. A second capture compared 240, 360 and 480 lines. In that earlier pass the seated monitor reverted to 240p when the phone closed. Keep the monitor on the document grid whenever it is drawn. That grid is now 480 lines. The room now renders at 640 × 360. A seven-frame automated Release comparison on the development machine opened and closed the phone twice with a PC interaction in between. The three device views matched the approved captures byte for byte. The four seated views kept the finer document pass throughout. Laptop frame time remains unmeasured.
