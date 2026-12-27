# Changelog

All notable changes to RetroModern are documented here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

- Crazy Wheel now reveals the result on the winning ticket itself. Ordinary number wins keep their printed payout. Boosts and bonus prizes replace the footer lettering. Profitable rounds show “YOU WON!” and the net profit in pounds above the ticket. The table feed keeps the round's return and net change.

- Crazy Wheel now displays the reel multiplier on its matching ticket. The chips float beside separate balance and total counters. The Live Chat button sits above aligned columns of names and messages. Audience wins scroll directly over the broadcast with the five highest amounts in raised gold lettering.

- Each Crazy Wheel session opens with a shuffled history containing all four bonus symbols. Saved spins appear first, and new results gradually replace the earlier studio spins.

- Crazy Wheel now draws a bonus on 20% of spins on average. The pay table shows the weighted chances. Existing locked spins keep their saved results.

- Crazy Wheel now has a compact toolbar, an optional results panel and a smaller countdown. When bets close, the chips stay on their tickets as the tray slides away. Debt365 groups the four expandable bonus guides, Theatre and Lobby in one sidebar on the right.
- Payday and Pink Slip show the action on the cabinets. The Vault highlights the winning safe in place. Blast Off offers three coloured pointers and keeps the chosen one visible during the flight. The payout strip shows the return and net change together.
- Crazy Wheel now has a live presenter, a studio theme and individual bonus scores in both Debt365 and the standalone show. Reel and wheel sounds follow the machinery. The speaker controls all three audio buses and returning to a tab skips missed announcements.
- On Marcel’s PC, join Crazy Wheel from the Debt365 home page thumbnail or **Live Casino**. Check recent results and bonus guides in the lobby. The preview plays muted and expands into the same round. Confirmed bets still settle while the tab is in the background, Gander is minimised or Marcel is away from the PC.
- Crazy Wheel saves up to 21 settled results per book alongside show credits, locked tickets and bonus choices. Fixed the payout mapping for wheel pockets 40–43.
- Guest games can display local interactive RmlUi documents on their own meshes using the host’s renderer. This keeps the three cabinet displays live inside Gander.

- Blast Off has a raised rocket and individually shaped letters on its wheel hub. Crazy Wheel also has a separate Dev tour that plays all four bonuses in table order.

- Crazy Wheel’s Blast Off doors now open onto a glass bridge above Earth. Follow the presenter to the launch button, pick Emerald, Aqua or Gold and fly past the giant prize wheel to see the result. Rockets and satellites cross the station skyline. The bridge lights reverse to guide her back into the studio.
- The presenter’s contact shadow blends with the floor as she walks across coloured inlays.

- Crazy Wheel’s Pink Slip presenter climbs the six steps, crosses the deck and drops the pearl into the called chute. A fitted waistband keeps her jacket and skirt joined through the turn. She raises the pearl between three fingertips and opens her hand over the rail. The camera frames the selected chute and follows the rebounds to the winning tray. The receipt shows its prize and any matching boost.
- The presenter finishes her return from The Vault before lifting the microphone and gesturing at the next round, including in shortened rehearsals.

- Crazy Wheel’s Vault now cuts straight to a wall of 108 safes. Pick one within eight seconds or let the show pick for you. The wall reveals the prize and any matching reel boosts the profit. The presenter steps into each shot as the cameras switch back to the wheel.

- Crazy Wheel’s presenter catches a peg, lifts it slightly and pulls down to spin. She walks heel to toe, passes a smaller microphone between hands and lifts the wired Payday remote from a fitted cradle in place of the extra button. The floor camera follows the whole trip. The Blender rehearsal uses the same poses as the game.

- Crazy Wheel now takes fictional show-credit bets. The animated table opens for 12 seconds, then the overhead reels and wheel settle the slip. The receipt separates returned credits from net change. Open Pay Table for pocket counts and prizes.

- Crazy Wheel opens each round with two mechanical overhead reels. Watch the symbol and multiplier lock in turn. A match multiplies the winning profit. Press 4 to watch the reels or 0 to follow the show.

- Crazy Wheel now opens in the full studio with the 48-pocket wheel and three animated cabinets. Press V to see the wheel, Pink Slip, The Vault and Payday together. Use 1–9 for individual shots, 0 for the broadcast or C to cycle the wheel cameras.

- PS1 Widescreen now renders at 640 × 360 instead of 427 × 240. PC and phone screens in those scenes still draw on a 480-line grid.

- From twenty minutes, High Street bots leave the side lanes and the jungle and group in mid, unless their base is under threat.

- The standalone player presents with a native OpenGL swap by default. If the window stays black, it logs the GPU and restarts with surface presentation. `--display native` and `--display surface` still force either path.

- Guest projects render at 1014 × 570 instead of 640 × 360, and the High Street HUD lays itself out for a 540-pixel screen while it runs inside TNRF, so the match is legible on the in-world monitor. High Street workers fan out around their target instead of queuing behind each other, ease apart at walking pace and keep 0.6 m of slack once they are fighting.

- High Street champion health bars react like League's. Lost health drains away in a pale trail after a short hold, each hit flashes the bar white, healing fills in smoothly, and marks divide the bar every 100 health with a taller mark every 1000.

- High Street champions use League's stats model. Every champion has armour and magic resist, and hits on champions are reduced by 100/(100+resist). Basic attacks, towers, workers and monsters deal physical damage. Mags Kettle, Volt, Pat and Lottie deal magic damage with their abilities, and Ignite deals true damage. Health, attack damage, armour, magic resist, attack speed and mana grow per level on League's curve. Ability ranks raise damage by 20% each (35% for R) and basic ability mana costs by 10. Starting health is a quarter lower, so level-one fights last about as long as before. The stats tooltip shows armour and magic resist.

- High Street lanes follow League's rules. Workers turn on a champion who strikes one of their champions within 8 m. Towers heat up by 40% per consecutive shot on the same champion, to at most +120%, and take 45%, 70% or 14% of a melee, ranged or siege worker's health per shot. Ranged champion attacks commit when the shot leaves and deal damage on arrival. Bots hold their attacks for the last hit while an opposing champion is watching. Sight reaches 17.5 m for champions and towers, 15.5 m for workers and 11.5 m for wards. Ranged workers now attack from 8.2 m and siege workers from 5.2 m.

- High Street orders behave like League. An idle champion now attacks anything that comes into reach, including the next worker after a kill. Chasing a target into fog or brush walks to where it was last seen and resumes the attack if it reappears. Attack-move chases its target before resuming the march. Units can be clicked anywhere on their body. Left-click no longer moves the champion. Hold Space to follow the champion, press Y to lock the camera and press H to stop.

- High Street matches play at League pace. Champions walk at 6 m/s instead of 8, with slower run cycles to match. Champion attacks are 1.4 times slower, and attack swings stretch with the attack interval. Ranged worker bolts fly at 12 m/s instead of 26. Workers have about half as much health again. Base cooldowns are now 8, 12, 11 and 80 seconds for Q, W, E and R, and 300 and 180 seconds for Flash and Ignite.

- Raised the High Street bottom-centre HUD and its inventory by 10 canvas pixels. Champion respawn delays now grow after minute 19 and cap at 50 seconds.

- High Street junglers patrol between clears instead of farming mid. Both teams reserve early lane visits for ganks and emergency defence.

- High Street minions close into tower range on both teams and avoid blocked first steps near the base.

- High Street minions can now retaliate against bots. Champions share movement, regeneration, respawn, kill recovery and attack reach tolerance. Bot spell cooldowns survive death, both sides can damage neutral monsters with spells, and automated purchases use the shop checkout.

- High Street now uses bronze and enamel HUD frames, segmented resource bars with compact labels and leather inventory slots. The minimap, ally strip and controls keep their existing positions. Match typography now pairs Cinzel headings and Spectral names with Source Sans 3 for stats and descriptions.

- High Street bots now earn levels from minions, camps and takedowns on the player XP curve. Both teams share nearby wave XP, use the same last-hit and structure rewards, and shop at the fountain or while dead.

- Added five situational lines per High Street champion, a cancellable recall sound and an arrival cue. Nearby battles bring in percussion and ranged minions and bot spells have stronger impact audio.

- High Street minions now strike with spade glints, crossbow bolts and arcing mortar shells. Minions attacking structures deal damage on contact after winding up.

- Removed persistent ground rings under High Street champions while keeping targeting, recall and spell indicators.

- High Street voices now have stereo room effects and individual champion mixes. Shortened shop cues, kept weapon sounds on third hits and timed Brockley's Q audio to the punches.

- High Street adds an adaptive original score, ambient sound, champion and combat cues, announcer calls and champion introductions. Updated spell buffering, HUD feedback, bot aiming, tower awareness and late siege pressure.

- Fixed friendly spell effects disappearing outside enemy sight, including Brockley’s Second Helpings and Sett Collapse trail.

- Brockley’s Night Shift telegraphs the target with a spreading fissure and rising stones. A burst of fractured basalt, cinders and dust marks the knock-up. Damage, healing and warning time are unchanged.

- Brockley now turns shoulder-first into Sett Collapse and plants his feet on recovery. Broken soil follows the actual dash distance and stones erupt on landing.

- Brockley’s Second Helpings sends dust across the slow radius and curls green leaves around him as he heals. The three healing ticks and slow strength are unchanged.

- Brockley’s Sett Upon now extends hooked knuckle claws across the three punches, with opaque painted trails and kicked-up grit. The thicker claws hold through contact for visibility at gameplay zoom, and the final strike follows the retimed glove pose. The cone still deals damage once per target.

- Replaced High Street’s oversized ward sweep with a ground-following team scanner. Spell hits now use small caster-coloured impacts across a wave, with separate wind-up and projectile trails.

- High Street now gives all ten champions distinct attack and spell effects. Minions, jungle monsters, recalls, crowd control, item use and crystal breaks also use the new lighting and particle effects.

- Added opt-in additive soft particles. High Street tower shots now light nearby surfaces as they charge, fly and land.

- High Street towers now charge in time with their attack and fire a coloured lance with a tracking trail and individual impact sparks.

- High Street opens with 15 seconds to shop at the fountain. Waves start at 00:25. Bots recall and heal on the pad, towers and workers attack more slowly, and workers deal less damage to the player. Improved lane regrouping, paths around towers and crystal animation.

- High Street now has layered jungle cliffs, textured trees and denser brush. Painted grass, clay, flagstones and slate blend across the lanes, jungle paths and base courtyards.

- Both High Street bases have new spawn arcades, gatehouses, banners and stone avenues that match their team’s defences. Lane entrances and walkable routes are unchanged.

- High Street’s Nexus now shatters during the endgame camera shot. Inhibitors leave a dark socket and reform just before they come back online.

- High Street has new humanoid lane workers, a street sweeper and a foreman for reinforced waves. Six camp and river creatures now have individual painted models and combat animations.

- High Street's 22 towers now wear team-coloured armour, fire from the sword crystal and collapse into rubble when destroyed.

- All ten High Street champions now use their painted models and individual animations for both players and bots, including spell casts, recalls, deaths and respawns.

- Sir Binlid now wears painted armour in High Street and has animated attacks, abilities, reactions, a full collapse and a fountain recovery.

- High Street shows movement paths, team portraits, live structures and four ally status plates on the new minimap. Three starter items and a next-buy guide bring the catalogue to 39 items, including boots, stackable potions and wards, five passive items and four active relics. The shop adds category filters, paging and inventory cooldowns. Inventory uses 1, 2, 3, 5, 6 and 7. The trinket stays on 4 and sweep moves to 8.

- High Street credits nested ingredients at checkout, dims completed recipe branches and counts duplicates separately. The shop supports double-click purchases, right-click inventory sales and multi-step undo.

- In High Street, selecting a recipe component keeps the full build visible. Double-click the same component to buy it.

- High Street recommendation cards now show finished items at every gold balance and deduct owned recipe components from the displayed price.

- High Street adds a searchable shop with champion recommendations, recipe links and 18 illustrated items. Each champion has unique passive and Q/W/E/R artwork.
- Moving champions no longer displace lane workers. Turrets prioritise champions who hit a defending champion in range.

- High Street now shows health, mana and level above every visible champion. Nearby bars stack to stay readable.

- All ten High Street champions start at level 1 with Q learned. W and E cost skill points and R unlocks at levels 6, 11 and 16.
- Bots group before Lord Dredge spawns, fight for the pit and regroup when outnumbered. A surviving attacker can take over when the monster loses its target.
- High Street sieges now reward keeping the worker wave alive. Exposed lanes get stronger sweepers, and Lord Dredge boosts structure damage for the team that takes it.
- High Street bots now focus vulnerable targets, kite between shots, wait for turret cover and coordinate lane rotations. Farm and assists affect levelling, and role builds use component prices. Outer turret protection wears off over nine minutes.
- High Street fades to greyscale on death and restores colour on respawn. The new scene desaturation setting leaves the HUD in colour.

- High Street now ends with a camera move to the fallen core and an animated victory or defeat crest. Returning to the client opens the latest result in Match History.
- Fixed guest projects losing outgoing messages before the host could read them.

- High Street fog follows playable terrain and water. Smooth material masking keeps walls, trees and characters clear during camera movement.
- High Street attacks and offensive casts now expose champions in brush only to opponents with sight in range. Walls still block vision.
- High Street adds team vision, fog, wards, sweeping and ten champion-specific combos. Press V to switch between quick cast and release aiming. Combat announcements now preload their serif font so the text fits between the portraits.

- All ten High Street champions now have individual Q, W, E and R abilities. Players and bots share projectile collisions, warning effects, interruptible windups and crowd control. Click an aimed spell to preview its reach or use its key to quick-cast.

- High Street announces champion takedowns, destroyed defences and major objectives at the top centre, prioritising personal kills and deaths. Recall now has an eight-second progress bar, lifting pose, orbiting lights, interruption feedback and a fountain landing. Space and Y both toggle camera follow.

- High Street now caps camera distance at 27 metres, down from 56. The closest view remains at 17 metres.

- High Street bots now use champion spells, clear camps, gank lanes and contest objectives. All ten champions have individual passives and updated models. Tab shows team kills, towers, items, objective timers and drakes. Player kills trigger animated streak banners. Five wheel notches cover the camera's full zoom range.

- High Street now takes the client draft into a ten-champion match. Standalone play opens a champion picker. Fight alongside lane bots, contest jungle objectives, buy equipment with P, recall with B and hold Tab for both teams. Break a lane, destroy its inhibitor and bring down both core towers to expose the enemy core.

- High Street now tracks moving targets through melee swings. Enemy bars mark the next hit's damage and turn gold in last-hit range. Hits have directional recoil and grouped coin sounds.

- Fixed a League of Rejects freeze after live Lua edits. The running High Street match keeps its HUD, camera and active minion wave through combat script reloads.

- Live reload now supports staged Lua listeners, transient jobs, desktop templates and font replacement. Failed multipart GPU uploads restore earlier slots. The Developer Bridge can capture a selected host or guest camera.

- Debug and Dev hosts can reload supported Lua behaviors, definition tables, RmlUi screens and resident resources. Use the local Developer Bridge with Tools/live.py to inspect scenes, step simulation, send test input and capture PNGs. See [Live development](Documentation/Developer/LiveDevelopment.md).

- Debug and Dev builds now watch the shader tree recursively. Saving identical content skips recompilation and replacing a shader with the same timestamp picks up new content.

- League of Rejects now has three fighting lanes of council workers, parking wardens and siege sweepers. Time last hits for gold, track CS and earn nearby XP. New attack animations, impact effects and audio cues mark each exchange.

- TNRF’s PC has a quieter desktop, smaller shortcuts and a more evenly spaced system tray. Drag apps, files and folders to the taskbar to pin them per save.

- Switched Loot sign-in accents to red and removed two stray lines from the shared champion frame. The Rejects splash lasts 2.6 seconds, DisplayPort 1 stays visible over the first 1.25 seconds of loading cards and completed cards hold for 1.5 seconds before gameplay.
- Removed the thin cyan line that remained over the champion portraits as the gates opened.
- Added a sweeping 12-second match acceptance dial, ten ready lights and a role reveal before champion select in League of Rejects.
- Fixed the Loot Games and League of Rejects splash replays and first-frame flashes. The client opens windowed, patch progress survives desktop refreshes and the match takes over the monitor after draft.
- Added Sir Binlid to The High Street practice arena with an animated Blender model, attack movement, six abilities, sparring targets, combat sounds, live HUD, minimap pings and a training scoreboard.
- Turned High Street guardians towards approaching enemies along each lane and angled the paired core guards outwards.
- Replaced The High Street's spiky brush with layered shrubs that fill both mid-lane river openings from wall to wall.
- Rebuilt The High Street's defences and banners. All six jungle camps now line up with their clearings, lights and walkable entrances.
- Trimmed The High Street's outer terrain and woodland to a diamond and limited camera panning to keep the cut edges out of view.

- The High Street now starts behind the home crystal. Both bases have gated walls, field towers alternate across the lanes and six inhibitors align with the gate towers, six camps have sheltered entrances and paired brush marks the mid crossing.

- The High Street adds raised base approaches, layered jungle walls, brush, two river pits and 22 defence towers. Movement avoids the towers and pit rims.

- The High Street standalone arena now uses the supplied Paint layout for its three lanes, forest tracks, shallow river, team courtyards and click movement.

- All three High Street crossings now carry the lane texture across the river on level ground. Removed the raised paving and rock borders.

- The High Street prototype now runs through a forest with elemental bases, textured paths, animated river water and lit shrines. Jungle junctions let the courier switch lanes without returning to base.

- The High Street prototype opens centred on the courier with mid lane leading up and right. Blender and the runtime share the same perspective framing.

- Marcel can now browse match history, mastery, skins, Clash dates, patch notes and mode guides in League of Rejects. Store purchases, crafted skins and daily rewards share a simulated wallet for the current client session. The friends rail opens local chats and party controls.

- League of Rejects adds role filters, a timed draft and a separate match window on Marcel’s PC. Flip loading cards or close the window and reconnect from the minimised client. The preview ends at Return to Client.

- League of Rejects now has illustrated mode selection, five party banners, position swaps, live queue controls and a timed Match Found prompt.

- League of Rejects opens maximised on Marcel’s monitor with the Rejects Rising homepage, illustrated Spotlight stories, Scrap Pass reward previews, new navigation and a more readable friends list.

- Marcel’s PC has League of Rejects, a team battle game from Loot Games. The desktop shortcut and the Start menu open the Loot Client, which is its own app: an animated Loot Games splash floats over the desktop, then sign-in, then the patching launcher. Pressing Play greys it out for two and a half seconds, the Loot Client minimises to the taskbar, and League of Rejects starts as a separate window with its own taskbar button, a frameless logo splash and a fade-in client. The two close independently. Reopening the Loot Client skips sign-in, and its Play button then says Playing and brings League forward. Opening League directly goes through the Loot Client. The League client's top bar, friends panel and home screen are restyled in navy and gold with motion: a teal Play button with a passing shimmer and a hover glow, tabs and buttons that light up on hover, slowly drifting feature art with rising embers, feature text that slides in, and a pulsing glow on the selected event. The client has a League-style top bar, an event sidebar on the home page, a wallet and a friends list with portraits. From there it continues through mode select, a party lobby where friends join and chat, the queue, Match Found, a timed champion select against bots, and a loading screen. It has an original roster of ten champions, its own art and its own colour scheme. The match itself is not built yet.

- A project can run another RetroModern project live inside one of its documents. `rm.guest.start(name)` runs `Games/<name>` with its own scene, scripts and render settings, and `<img src="guest.view"/>` shows it. On Marcel’s PC, `Spin test.exe` opens a spinning-block test game in the Arcade window. While the host focuses it with `rm.guest.focus`, the guest gets the keys, the mouse buttons and the pointer over its image. Both worlds exchange plain-value messages with `rm.guest.send` and `rm.host.send`. In the Arcade window, A and D change Spin's speed, a click reverses it, R resets it, and the header shows the speed Spin reports.

- Marcel’s PC is now physical hardware. The courier’s flash cuts its power. Press the button on the tower to boot. The tower lights, the monitor’s amber standby LED, its backlight, the DisplayPort badge and the No signal card follow the power state. Shutting down reverses the sequence. Clicking the dark screen no longer starts the PC.

- Slimmed Marcel’s desktop taskbar and widened Search. Task View now sits beside Search, and the icons stay centred as Notepad and Task Manager open.

- Updated Marcel’s phone with swipe-to-unlock, app gestures, a recent apps carousel, Control Centre and more detailed Messages, Post, Photos, Weather and Notes. Gander now has phone-sized controls. Receiving a reply no longer sends the next browser visit back to Home.

- Integrated Gander’s tabs into its draggable title bar on Marcel’s PC. File Explorer has clickable folder paths and sortable columns. Notepad has File and Edit menus. Task Manager uses process and performance tabs. Window motion follows the taskbar and respects reduced motion.

- Replaced Build Tools with Task Manager. Inspect running apps, sort simulated resource readings, switch windows or end a task. Restarting the in-game PC now clears running apps and drafts while keeping saved files. Locking preserves the session.

- Added a shared desktop, File Explorer and Notepad to Marcel’s PC. Make folders, search, rename, drag, cut, copy, paste and restore items. Saved notes follow the selected book. The monitor now goes briefly black between firmware, Luma startup and the swipeable lock screen. Diagnostics and the spinner appear after separate delays.

- Added a boot sequence, lock screen, animated task view, Task Manager, personalisation, power controls and an optional Luma update to Marcel’s PC. Studio lets you draw a platform level, tune its physics, playtest and save.

- Gave Marcel’s Luma PC a desktop full of old projects, searchable notes, screenshots and playable archives. Desktop apps warm up on first launch and Gander reveals new pages in stages with instant return visits.

- Added Luma's desktop, app launcher, notifications and standalone Y and SlopTube windows. The phone now has local search, recent apps, widgets and dedicated Mild Panic, MealDealers, ParcelForceful, Y and SlopTube apps. The same accounts work in Gander and on both devices.

- Redesigned MealDealers, Mild Panic, ParcelForceful, MumsThreat and Divine Intervention Ltd on both in-world devices. Order food, manage a card, follow a delivery, join a local argument or ask Heaven for a receipt.

- A focused in-world RmlUi screen can play short local movies with sound, seeking, pause and volume control through `rm.screen.video`.

- Y replaces the Chatter feed on the PC and phone. Follow fictional accounts, read Community Notes, vote in Egon Musk’s poll and ask Gronk about the CyberBus.

- Crumbs Club adds six illustrated biscuits, a timed Dunk Test, Keith’s customer service desk and a rewards card shared by the phone and PC.

- Rightmoan now lists 15 homes for sale or rent. Browse galleries, compare saved places, ask agents questions, and book viewings from either device.

- Worcester Wire now serves its Late Edition on the PC and its pocket edition on the phone. Gander searches individual stories, listings, profiles, videos and job adverts. The other 14 sites have their own layouts, pictures and activities, including a shared savings pot and courier disputes.

- Chapter 1 adds Gander and 15 offline sites on the PC and phone. Follow stories, play clips, place a food order, collect it at the flat and save web activity with your book. Both devices support scrolling and keyboard selection through the new `rm.screen.scroll` binding.

- In-world screens retain up to 360 lines of detail in 240p scenes, even after lowering the phone or stepping away from the PC. This applies in Game View and the standalone player.

- The Chapter 1 desktop and apps use local HTML fragments and RmlUi stylesheets. Files opens fictional projects and shortcuts, previews pictures and sets the wallpaper. World screens support local PNG and JPEG images and the Lua binding `rm.screen.template`.

- Chapter 1 now has overlapping desktop windows, a taskbar and animated phone apps. The new `rm.screen.place` binding repositions document elements without recreating their contents.

- Added local RmlUi documents on interactive world meshes in Editor Play and Runtime. TNRF Chapter 1 now includes a handheld phone, two group chats, six phone apps and a desktop with three fictional websites.

- TNRF now carries the Worcester camera into the rebuilt bedroom for the Chapter 1 reveal. Start seated, lean towards the monitor, take a drink, get up and explore the flat.
- Centred The Draw during the portrait shot and refined the headset, printer feed and coffee grip.

- Fixed an animation jump that could put the picture ahead of the soundtrack after a scene change in the runtime and editor Play mode.

- Scene View now follows the game camera's culling by default during Play and Pause, including cutscenes. The Game culling toggle keeps a separate choice for editing.
- Large meshes skip off-camera index ranges in both the editor and standalone runtime.

- TNRF's opening now has seven individually editable scenes. Open Heaven to see the lottery chamber before Play, or start at any Worcester location with the corresponding music cue.

- Scene View now has a **Game culling** toggle to inspect the game camera's frustum and rejected mesh count from the free camera.
- Chapter 1 skips adjoining flats, street and rain when both windows are out of view, and equipment behind the study partition when hidden.

- Reduced submitted triangles in TNRF’s title, Heaven, Worcester and Chapter 1. Large scenery meshes now have smaller sections for camera culling. The PS1 Widescreen preset is unchanged.

- TNRF scenes now inherit PS1 Widescreen from the project. An explicit scene preset takes priority.
- The player supports optional native window presentation and low-resolution triangle filtering. F3 on the live F4 page compares filtered and regular drawing with the previous timings on screen.
- Restored surface presentation on laptop builds to prevent black windows on affected Windows systems. Fine triangle filtering remains on for laptop builds. Native presentation requires `--display native`.
- Reduced window readback for low-resolution nearest-filtered scenes without UI. The live monitor still uses the full window. Fine triangle filtering now rejects triangles entirely behind the camera, and the John Gregory Court cinematic skips hidden building sections on its fixed camera route.
- The Windows player now has a live performance monitor. F8 toggles the overlay, F4 breaks down CPU rendering, F6 inspects the slowest recent frame and F7 holds the display while play continues.
- Camera culling now checks all six frustum planes and skips sorting and uploading rejected draws when shadow maps are off.

- TNRF now saves PS1 Widescreen in Title, Foregate and Flat so the editor and Windows playtest keep the same 427 × 240 look through Chapter 1.
- The Worcester opening now leads into **Chapter 1 · The Draw**. Explore the flat, reply in two phone chats, use the desktop, browse three fictional sites and play Chip Run. Signing the delivery brings the guardian into the room. Return through the front door or hold Backspace or controller B while walking.
- Pedestrians follow separate lanes, slow before stopping and make room for other walkers throughout the Worcester opening.

- Five guardians now fly through the open gates. Marcel’s courier heads towards the cathedral as “Some time later in Worcester...” rises over the Severn.
- Rebuilt Heaven for TNRF’s Divine Lottery. The 215-second opening gives six friends a prize, the clerk a rule to reread and the player a chance to crank the lottery machine with **E**, **Xbox X** or **PlayStation Square**. The pearly gates swing open, the director’s door bursts open and a letter unfolds into a decree. Each speaker has distinct floating 3D lettering. The retimed *Divine Audit* score leads into the same 99 seconds in Worcester with Marcel’s courier. The letters of Starring assemble individually over Foregate Street.
- Separated the stone strip beside the John Gregory Court shrubs from the asphalt. Recessed the floor slabs that flickered behind Marcel’s sign and removed the five courtyard walkers.

- Added **Run in Runtime** beside Play. The standalone window opens the saved startup scene and uses the project's saved render choices.
- Fixed missing music when a script plays a sound in `onStart` during editor Play or a scene change.
- Raised Worcester lettering, a Foregate introduction and focus changes connect the cast credits. Separated coincident roof and brick edges at John Gregory Court and filtered distant textures in cinematic perspective views.

- TNRF now returns to the castle title after the Worcester film reaches the flat or is skipped. All valid books replay the opening and preserve existing checkpoints. The previous campaign remains available in the editor.
- Added PS1 Widescreen with stable perspective-correct textures and 15-bit dithered colour at 427 × 240. Game View now respects live preset choices during scripted cinematics. The Inspector can save a separate Game preset per scene for editor and player playback.
- Restored the original colours of the TNRF studio intro, castle and file picker. Scenes with cinematic lighting disabled keep their diffuse shading and original water reflections.
- Rebuilt John Gregory Court around mapped footprints, detailed flats and a recessed lobby. The opening now travels through a regular street window into a furnished one-bedroom flat.
- Added opt-in relief materials, opaque architectural glazing and transparent window panes. Existing materials retain their shader selection.

- Rebuilt the TNRF opening around the Severn, Foregate Street, King Charles House, Blackpole McDonald’s, Diglis and John Gregory Court. Five foreground wipes connect the camera moves. A continuous final shot rounds John Gregory Court and enters the furnished room from Sherriff Street. All six names appear on physical signs. Pedestrians choose paths and avoid traffic. The moving saloon has rolling wheels.
- Extended cinematic water reflections towards distant banks without increasing the ray sample limit.
- Refined cinematic lighting and post-processing with sky-tinted indirect light, softer highlights, atmospheric distance cues, closer contact shadows and softened joins between puddles and paving.
- Reworked the 105-second TNRF opening from the Severn to Marcel’s flat. Foregate Street is wider, with new vehicles and a moving three-car train. The station approach keeps both credits in a single take. Cathedral and Viaduct remain available as looping previews.

- Added opt-in cinematic lighting in Game View and Runtime. The Cathedral preview uses point-light haze, bloom, contact shading, grading and screen-space river reflections.

- Cinematic per-pixel lighting adds rough highlights to standard and wind materials and point light reflections to water. Soft shadows use a wider tent filter. Lua scenes can keep soft shadows at a capped render height.
- Added a standalone TNRF Cathedral lighting study for editor preview. The playable opening is unchanged.

- New TNRF books play Last Bus Home, a skippable 105-second Worcester sequence with a Shakespeare opening, six extruded credits, river and canal shots and an original piano score. Existing desktop and adventure checkpoints keep their previous entrances.

- Added measured FPS to the runtime title. Lua can erase a matching project save after confirmation.
- TNRF opens every book through the same page flight. The library uses physical controls throughout. Cutscenes use inline speaker colours and a clock inlay for the opening location.

- Restored project runtime statistics in the window title. The player now indexes sidecars once, imports assets on scene entry and shows its window after project startup.
- Added Lua scene arrival values, relative mouse requests and right stick input in Play and Runtime.
- Split TNRF into eleven scenes. Reworked the new-book sequence, Marcelâ€™s desk, Larkspur planting, HUD and free camera. Existing books retain their checkpoints.

- Reworked TNRFâ€™s castle entrance and library, added Marcelâ€™s playable midnight test session and extended the prologue with a flight and a bell challenge.
- Added water, wind and display effects to material import settings. Scripts can set an internal rendering budget for a running scene.

- Added three navigable tide gardens between the lake and monastery, with a carp that shows a way through from the current position.

- Fixed a black Windows editor window at startup by presenting the welcome screen and docked panels through a separate full-window render target.

- Fin B can visit Paper Harbour, earn two lanterns in either order and follow a crane across the water to the ferryman.

- George can now contest the Hardstuck King's decision with both captains, help him surrender and reunite with the others on the field.

- George can now enter the Bronze Catacombs after winning both toll seals, turn two sets of linked bridges and uncover the score hidden beneath the Rift.

- Fixed a black standalone window on Windows by presenting the GPU-rendered frame through an SDL window surface. The editor continues to use its existing display path.

- Portable Windows builds can launch a bundled game directly. Running `Name.exe` opens the adjacent `Name/Name.rmproject` when present. An explicit `--project` still takes priority.

- TNRF now has a six-character finale beneath Highcastle, a Developer encounter, a recorded call and festival epilogues.

- Marcel can repair the lift, restore the archive and face the Final Final FINAL Build on the Mountain of Eternal Delays in TNRF.

- Fin B can cross Stillwater, lead Pip home and meet the Overthinker in TNRF. The lake and monastery pair musical cues with visible timing.

- George can now command the three lanes of the Rift, recover two seals and face the Hardstuck King in TNRF.

- Added Soggy's Incognito route, the Royal Archives, VPN Catacombs, Cold Store and The Algorithm to TNRF. Returning to Highcastle now brings back lights and visitors from the journey.

- Replaced the shared Blanquette puzzle and guardian with Fin's clipping lawns, planting beds, Palm House and Grand Blanquette encounter.

- Added Clockwater to TNRF with two working towers, a steerable ferry, new music and a cinematic arrival at the drowned bus stop.

- Expanded Patterdale with tide-dependent paths, a lost passenger, a trolley-routing puzzle, a pumping station, a flood escape, a new Landlord encounter and local checkpoints.

- Added three local Lua save slots, held controller input, left-stick axes and play-time rendering and fog controls.
- Extended TNRF with a playable first pass from the library through the six reunions, final encounter and credits.

### Added

- Debt365 in Gander on PC and phone has eight sports, fictional in-play scores and six illustrated slot previews. Switch between decimal and fractional odds, pick a price and try a £1, £5, £10 or £25 demo slip. The receipt stays in that tab. Only Crazy Wheel uses show credits.

- TNRF's opening adds baked contact shadows, layered firs, moving river highlights and warm lights at the castle and in the library. The window now hides the room change on both flights.
- TNRF's storm flight and file select now use textured masonry, slate, foliage, oak and woven book covers.

- Play skips unused physics work and hidden Scene View preparation. Lua uses generational collection and reuses script traversal storage. Scene changes retain the audio device. The editor requests uncapped presentation.

- TNRF opens with a skippable 15-second studio and castle sequence. One camera flies through the window to three animated books in the same scene. Scripts can read the pointer position within the camera image in both hosts.

- TNRF eclipse title art, a dressed castle vista and an animated orrery file room with inspectable miniatures. Added a font-to-OBJ authoring tool for mesh lettering.

- TNRF title vista and living 3D file-select prototype. The standalone development player accepts `--project <file.rmproject>`, imports authored assets in read-only metadata mode and runs scripts, audio and UI. Both hosts support queued Lua scene changes.

- [TNRF project scaffold](Projects/TNRF/README.md), design and technical assessment, implementation plan and Codex instructions. The startup scene contains a camera and sky only.

- Project-specific Cursor rules in `.cursor/rules/` covering architecture, C++ standards, CMake and dependencies, rendering, ECS and scenes, editor, assets, scripting, serialization, runtime systems, testing and documentation.
- `ENGINE_ARCHITECTURE.md`, `ROADMAP.md`, `README.md` and `CONTRIBUTING.md`.
- `.clang-format` and `.gitignore`.
- CMake build with presets (`windows-debug`, `windows-dev`, `windows-release`) and shared target settings (C++23, warnings as errors, exhaustive enum switches).
- vcpkg manifest with a pinned registry baseline for SDL3, glad, GLM, EnTT, Dear ImGui (docking), ImGuizmo, Jolt Physics, miniaudio, Lua 5.4, sol2, nlohmann/json, stb, fastgltf, tinyobjloader and Catch2.
- `rm_core` library: logging with categories and sinks, assertions, `rm::Result`/`rm::Error`, and 128-bit `rm::Guid`.
- Test suite (`rm_tests`) with unit tests for the core library and a smoke test for every third-party dependency.
- `Tools/check_includes.py`, which enforces module include boundaries as part of the test suite.
- Authorship header block (author, date, file path, description) at the top of every code file, defined in `.cursor/rules/file-headers.mdc`.
- Log file output: each executable writes `Logs/<name>.log` next to itself.
- Frame clock (with a clamp on long frames) and fixed-step accumulator for simulation updates.
- `rm_platform`: SDL3 window with an OpenGL 4.5 core context, event handling, gamepad hot-plug, and automatic selection of the dedicated NVIDIA/AMD GPU on laptops and hybrid systems.
- Input: keyboard, mouse and gamepad state, plus named actions and axes that can be bound to any of them.
- `rm_renderer`: OpenGL 4.5 backend with RAII GPU objects, shader loading with injected binding defines, mesh creation, reverse-Z depth and driver debug messages routed to the log.
- `rm_engine` and a shared `rm::Application` lifecycle used by both executables.
- `RetroModernRuntime` and `RetroModernEditor` executables. Both currently show a test triangle; the runtime toggles the background colour with Space (gamepad A/Cross) and quits with Escape (gamepad Back).
- Tests for timing, file logging, input state, action mapping, SDL event translation, shader preprocessing and (on a GPU) the renderer.
- 3D rendering: perspective camera with reverse-Z depth, depth testing and back-face culling.
- Built-in primitive meshes: cube, plane, sphere and cylinder, with normals and UVs.
- Shaders can use `#include "Common/File.glsl"`. A shader with an error is logged with its file and line and draws in magenta instead of stopping the program.
- The editor and runtime now show a primitive showcase (a floor, cube, sphere and cylinder seen by an orbiting camera).
- Materials (shader, base colour, optional texture, one- or two-sided) and textures created from pixel data.
- Colour-correct rendering: the scene is drawn in linear colour into an sRGB target with 32-bit floating-point depth, then shown in the window.
- Floor grid: a frame can request a smooth, endless-looking reference grid on the ground with minor and major lines that fade with distance (`FrameView::grid`). The showcase now shows a white floor with a grey grid.
- Procedural sky: a frame can request a physically based sky (`FrameView::sky`: sun direction, sun intensity, haze, exposure) with a blue gradient, sun glow, sun disc and red sunsets. Its sunlight and sky light light the scene, including light bounced off the ground.
- Lights: up to 16 directional, point and spot lights per frame (`FrameView::lights`), lit per pixel or per vertex for the PS1-era look (`FrameView::lightingMode`). New standard lit shader `Lit/Standard`. The showcase has a warm lamp and a circling spotlight; the runtime switches the lighting mode with L (gamepad X/Square).
- Shadows: a frame can request shadows from the sun and from up to 4 spot lights that have `castsShadows` set (`FrameView::shadows`: resolution, distance, soft or hard pixelated edges). Shadows stay crisp in per-vertex lighting mode. The showcase's sun and spotlight cast shadows; the runtime switches shadows with K (gamepad Y/Triangle).
- Debug views (`FrameView::debugView`): wireframe, normals, texture coordinates, depth, lighting only and shadows. The runtime cycles through them with Tab (gamepad right shoulder).
- Shader hot reload in Debug and Dev builds: the editor and runtime read shaders from `Engine/Renderer/Shaders` and rebuild any shader within half a second of one of its files being saved (`Renderer::reloadChangedShaders()`). A shader whose edit does not compile logs the error and keeps its previous version.
- Renderer statistics (`Renderer::stats()`): draw calls, triangles, shadow-map passes, CPU and per-pass GPU time, and texture and buffer memory. The runtime shows them in its window title.
- Render settings (`FrameView::settings`, `RenderSettings`): the scene can be drawn at a low internal resolution (for example 240 pixels tall) and scaled up to the window with sharp (nearest) or smooth (bilinear) pixels, optionally only by whole multiples (integer scaling), and kept at a fixed aspect ratio such as 4:3 with black bars. Textures can be sampled pixel-sharp (nearest), bilinear or trilinear. The runtime cycles the internal resolution with R (gamepad left shoulder), the upscaling with U and texture filtering with T. The showcase cube has a checker texture so the filtering is visible.
- Retro vertex effects (`RenderSettings::affineTextureMapping`, `vertexSnapPixels`, `vertexPrecision`): PS1-style affine texture warping (blendable from 0 to 1), vertices snapped to the internal pixel grid, and vertex positions rounded to a coarse step, which together give the classic jitter and wobble. The runtime switches affine mapping with A, cycles vertex snapping with V and switches vertex precision with P.
- Colour depth and dithering (`RenderSettings::colorBitsPerChannel`, `dithering`): the image can be reduced to fewer colours per channel (5 bits gives the PS1's 15-bit colour) with the PS1's 4x4 ordered dither pattern. A new frame pass, `RenderPass::Post`, runs while either is on. The runtime cycles the colour depth with C and switches dithering with D.
- Distance fog (`RenderSettings::fog`: colour, start, end, and how much of the sky it covers) on lit surfaces, the floor grid and the sky, and a depth precision effect (`RenderSettings::depthPrecision`) that lets nearby surfaces poke through each other like on low-precision hardware. Shaders opt in to the depth effect with `Common/RetroDepth.glsl` and `#ifdef RM_RETRO_DEPTH`; frames without it keep full-speed shaders. The runtime switches fog with F and cycles the depth precision with Z.
- Scenes (`Engine/Scene`): `rm::Scene` holds objects in an EnTT registry with GUID lookup; `rm::GameObject` adds, reads and removes components, renames, activates, reparents (keeping the world position) and destroys objects. Every object has an ID, name and active flag, a transform and a place in the hierarchy.
- Scenes are drawn: mesh renderer, camera and light components, a scene environment (sky and fog), `SceneRenderer` to build the frame from a scene, and a `ResourceRegistry` with built-in cube, plane, sphere, cylinder and default material under fixed GUIDs.
- Scene files (`rm.scene` v3, `.rmscene`; v1 and v2 files from before folders and prefabs also load): `saveScene`/`loadScene` write and read scenes as deterministic, readable JSON driven by the component registry. Loading reports errors with the file and JSON location and leaves the scene unchanged; unknown components are kept and saved back. Saving replaces the file atomically (`writeTextFileAtomically`).
- Runtime: **F5** saves the showcase scene to `Scenes/Showcase.rmscene` and **F9** loads it.
- Scene folders (`Scene::createFolder`): objects without a transform that group other objects; they sit at the root or in other folders.
- Several scenes can be drawn together (`SceneRenderer::buildFrame` with a list of scenes); the first scene provides the sky and fog.
- Editor interface (Dear ImGui): a themed main menu (**File â†’ Exit**, **View â†’ Reset Layout**) and a dock area whose layout is saved to `Settings/EditorLayout.ini`.
- Editor viewport panel showing the scene through an editor camera: right mouse button to look around with WASD/QE to fly, Alt + left mouse button to orbit, middle mouse button to pan, wheel to move closer. Panels can be closed and reopened from the View menu.
- Editor hierarchy panel and selection: click objects in the viewport or hierarchy to select them (outlined in the viewport), F or double-click to frame the selection, and a **Create** menu for empty objects, folders, primitives, lights and cameras.
- Editor undo and redo (**Edit â†’ Undo**, Ctrl+Z; **Redo**, Ctrl+Y or Ctrl+Shift+Z) for every scene change, with drags and typing undone in one step, and **Edit â†’ Delete** (Del) for the selected object.
- Editor inspector: the selected object's components with an editor for every property (checkboxes, drag fields, colours, rotations in degrees, text, drop-downs), generated from the component metadata. Changes that break a component's rules are refused with the reason shown. Components can be added and removed.
- Projects: new file format `rm.project` v1 (`.rmproject`: name and startup scene) and `Engine/Serialization/ProjectSerializer.h`. The editor now starts on a welcome screen with recent projects, **Open Project** (system file dialog) and **Create Project** (name and location; makes the standard folders and a first scene with the sample objects). **File â†’ Save Scene** (Ctrl+S) saves the project's scene; the title shows `*` for unsaved changes, and leaving a project or closing the window asks to save them.
- `Platform::showOpenFileDialog`, `showOpenFolderDialog` and `documentsDirectory`; `Application::onCloseRequested`; `pathToUtf8`/`pathFromUtf8`.
- Editor play mode: **Play / Stop** (Ctrl+P) and **Pause** (Ctrl+Shift+P) in the menu bar run the game on a copy of the scene, seen through the scene's camera; Stop discards everything that happened while playing. The showcase animation now runs only while playing. The inspector shows the running game's values read-only.
- Editor render preset switch in the viewport toolbar (Authentic PS1, Enhanced Retro, Modern Low-Poly), and `renderPresets()`, the list of presets with names and descriptions.
- Editor console panel (log messages with time, category, folded repeats, filters for messages, warnings and errors, text search, copy) and diagnostics panel (frame time graph, renderer statistics per pass, memory, scene object count, graphics card).
- Editor workspaces: **View â†’ Workspace** switches between World Building and Performance, each with its own panels and layout. Layouts are now saved per user in `%APPDATA%/RetroModern/Editor` instead of `Settings/EditorLayout.ini` beside the executable. **View â†’ Reset Layout** restores the current workspace's default.
- Asset database: opening a project in the editor finds the images in its `Assets` folder, gives each a GUID in a `.meta` file beside it (new format `rm.meta` version 1: GUID, importer, importer version, import settings, GUIDs of parts), imports PNG and JPEG images as textures, and logs broken, missing, copied and duplicate assets as warnings. `ImporterRegistry` and `IAssetImporter` let new formats be added as importers; `ResourceRegistry` now also holds textures (`addTexture`, `findTexture`) and can forget an entry (`remove`).
- Model import: OBJ (with MTL colours and textures) and glTF/GLB (node hierarchy, meshes per primitive, base colour materials and textures, double-sided materials) files in a project's `Assets` folder are imported when the project opens, with a `scale` import setting. Each mesh, material and texture of a model gets a GUID that its `.meta` file keeps, so references to them survive reopening the project. Placing models in a scene comes with the Asset Browser.
- Sound assets: WAV and OGG Vorbis files in a project's `Assets` folder get `.meta` files and are checked when the project opens; damaged or mislabelled files are reported as warnings. Their channels, sample rate and length are kept for the Asset Browser. Sounds are not played yet (Phase 8).
- Editor Asset Browser (World Building workspace, docked as a tab beside the Console): the project's assets by folder as tiles with thumbnails (images shown directly, models rendered once each, sounds labelled with their format and length), the selected asset's path, GUID, format and problems, and the meshes, materials and textures of a model. Drag a model into the Scene View to add its objects where the pointer is (on the surface under it, or on the ground) as one undo step; the objects do not stay linked to the model. Saved panel layouts are reset once so the new panel gets its place.
- Editor inspector: a Mesh Renderer's mesh and material are now chosen from a list of the built-in and imported ones, or by dragging a mesh or material from the Asset Browser onto the field.
- `Renderer::previewTexture(texture)`: a texture's native handle for showing it in the editor's UI (an undecoded view for sRGB textures, so the UI shows their stored colours).
- Asset hot reload in the editor: within half a second of a file in the project's `Assets` folder (or a file an asset uses, such as an MTL file, a texture or a glTF buffer) being added, changed or deleted, the affected assets are imported again. Their meshes, materials and textures keep their GUIDs, so objects in the scene show the new version at once; parts a model no longer has are dropped, new ones added, and a `.meta` file's changed settings take effect the same way. A file that no longer imports keeps its previous version and is reported once. The Asset Browser lists the files each asset uses (missing ones in red) and redraws model thumbnails.
- Missing-asset stand-ins: an object whose mesh is missing is drawn as a magenta checker cube, one whose material is missing with the magenta checker, with one warning per object (they used to be skipped), and both can still be picked in the Scene View. A model material whose texture file cannot be read shows the checker too. New built-ins `builtin::kErrorMesh`, `kErrorMaterial` and `kMissingTexture`; `drawnResources()` gives what a Mesh Renderer draws with.
- `Renderer::updateMesh`, `updateTexture` and `updateMaterial`: replace a resource's contents behind its existing handle (validated like the create functions; the old contents stay on failure).
- glTF files whose image files are missing now import without those textures instead of failing.
- The editor follows Windows' display scaling: text, spacing, panels, the gizmo and the selection outline are scaled by the display's scale (for example 150% or 200% on 4K screens), with sharp text, and update when the window moves to a monitor with another scale. `Window::displayScale()` returns that scale.
- Editor Scene View camera markers: every active camera is drawn as a small pyramid with its field of view and an up triangle, also while playing (so the showcase camera can be watched circling the scene); a selected camera also shows its whole view frustum, and clicking a marker selects its camera. `sceneCamera()` returns the view through a camera object, as the scene renderer uses it.
- Editor Scene View and Game View: the Scene View is the editing view (editor camera, grid, gizmos), the Game View shows the scene through its primary camera. Both work while playing: Play brings the Game View to the front, and the Scene View keeps its editor camera on the running game with the editing tools off. The Performance workspace shows both side by side, and the Diagnostics panel reports each view's timings separately. Saved panel layouts are reset once.
- Renderer output targets: `FrameView::target` selects a set of render targets, and `Renderer::outputTexture(target)` and `Renderer::stats(target)` return that target's texture and statistics (target 0 by default, so existing callers are unchanged).
- Editor inspector with several objects selected: shows the components they all have, dims values that differ, and applies a change, Remove or Add Component to all of them as one undo step. With nothing selected it edits the scene's sky and fog (each can be switched on and off). Lights show only the properties their type uses; cameras get an **Align with Scene View** button.
- Editor multi-selection: Ctrl+click and Shift+click in the viewport and hierarchy (Shift+click selects a range in the hierarchy), Edit â†’ Select All (Ctrl+A), Edit â†’ Duplicate (Ctrl+D), and Delete for every selected object, each as one undo step. One gizmo moves, rotates or scales all selected objects around the active (last selected) one; F frames them all.
- `Platform::userDataDirectory()`: the current user's settings folder for an application.
- Editor gizmos: move, rotate and scale the selected object in the viewport (toolbar or W/E/R), with world or local axes (X) and snapping (toolbar or hold Ctrl; steps set by right-clicking Snap). Each drag is one undo step.
- `TransformComponent::setLocalMatrix`, the inverse of `localMatrix()`. Reparenting now keeps an object's negative scale axes where possible instead of always mirroring along X.
- Copying objects between or within scenes: `serializeObjects` and `deserializeObjects` (rm.scene text without an environment; objects keep their GUIDs and parents).
- `GameObject::siblingIndex` and `setSiblingIndex` to read and change an object's place among its siblings.
- `ResourceRegistry::addMesh` now takes the mesh data and keeps its triangles (`findMeshGeometry`) for picking. **Breaking:** callers pass the `MeshData` as a third argument.
- Rendering into a texture: `FrameView::output = FrameOutput::Texture` and `Renderer::outputTexture()`. The renderer now sets the OpenGL state it relies on at the start of every frame.
- Engine hooks for native libraries: `Platform::setEventHook`, `Window::nativeWindow`/`nativeGLContext` and `Application::onRenderOverlay`.
- Prefabs (interim, until the asset database): `PrefabLibrary`, `instantiatePrefab`, `.rmprefab` files (`rm.prefab` v1). Scene files (`rm.scene` v3) store only the properties of prefab instances that differ from the prefab, so prefab changes reach instances when a scene is loaded.
- Component metadata: `ComponentRegistry` describes every component and the sky and fog settings (names, descriptions, categories, documentation links, typed properties with limits, defaults and enum names) and can add, read, write and validate them without knowing their C++ type.
- Render presets in `Engine/Renderer/RenderPresets.h`: `authenticPs1Preset()`, `enhancedRetroPreset()` and `modernLowPolyPreset()` return complete `RenderSettings` (fog and debug view left off). The runtime applies them with 1, 2 and 3.
- World building (Phase 7, in progress): 13 shapes you can make from a kind and a size (Box, Plane, Sphere, Cylinder, Wedge, Ramp, Curved Ramp, Stairs, Steps, Wall with a door, window or arch opening, Platform, Pillar and Arch) from the Create menu, with surface materials for top, sides, bottom and trim. A **Shapes** panel shows each kind as a picture; click one and then click in the Scene View to place it on the surface under the pointer (**Place** tool, shortcut B: snaps to a grid, [ and ] turn it in 15 degree steps, Escape stops). The Shape inspector shows only the settings the chosen kind uses (steps, opening, curve angle, sides, ...), and the **Resize** tool (T) puts a handle on each face of the selected shape: drag one to change that size while the opposite face stays put (Ctrl snaps), and the **Brush** tool (U) shapes a shape like clay with Raise, Smooth, Flatten and Inflate (a shape becomes editable on the first stroke; one undo step per drag). The **Face** tool (G) selects a flat face area and drags it to push or pull it, adds a new section (Shift, or Add new section), moves it by a typed distance and subdivides it. Building workflow: snap settings and the placing grid are remembered between sessions; the **Surface** snap lets the Move tool slide a selected object over the surfaces under the pointer (optionally standing on them); **Objects** snap makes the sides of what you move meet the sides of nearby objects and puts duplicates beside the original; **Arrange** aligns and evenly distributes objects; **Drop to ground** (End); and the **Repeat** tool (Y) makes copies along a line or around a circle with a live preview, as one undo step. Ten starter materials (Grass, Dirt, Sand, Rock, Concrete, Brick, Wood Planks, Roof Tiles, Metal, Water) with textures generated in code appear in the Shapes panel's Materials section and in the material pickers; drag one onto a surface in the Scene View to set just that surface. The Surface Materials inspector names the surfaces after the shape (Slope, Opening, ...). New shapes start as Concrete. Your own materials are `.rmmat` files (format `rm.material` v2: colour, image, both sides) in Assets/Materials: **New Material** in the Asset Browser makes one and edits it in place; dragging an image from the Asset Browser onto a surface makes a material from it and puts it there. The standalone runtime gets the starter materials too. Identical shapes share their meshes, and dragging a size does not grow GPU memory.
- World building, terrain and paths (Phase 7, built but not yet tried by hand in the editor): **Create â†’ Terrain** makes a sculptable square of ground (64 to 512 m, `rm.terrain` v1 `.rmterrain` files saved with the scene). The **Terrain** tool (N) raises, lowers, smooths, flattens, sets heights and paints four layers (Grass, Dirt, Rock, Sand to start with, hard-edged per cell); one drag is one undo step. The inspector changes the detail, resets to flat and imports and exports heightmaps (PNG, 16-bit RAW). Terrain is drawn in 32 x 32 cell chunks that rebuild only where edited, and the renderer now skips scene-pass draws outside the camera's view (the Diagnostics panel shows the culled count). **Create â†’ Path** makes a road, wall, fence or boundary through points you click with the **Path** tool (P; the points are child objects; drag, Shift+click inserts, Ctrl+click deletes); roads and others can follow the terrain. An empty scene offers **Add Ground** and **Add Terrain**, the **?** button on the Scene View lists tools and keys, there is a **Terrain** workspace, and tool shortcuts no longer fire while Ctrl is held (Ctrl+P and Ctrl+Y). `Projects/Sandbox` is a sample world, and guides are in `Documentation/User/WorldBuilding`, `Documentation/User/Terrain` and `Documentation/Tutorials/01-BuildYourFirstPlace.md`.
- Editable shapes: **Make Editable** on a Shape turns it into faces and corners saved in Assets/World/Shape-<id>.rmgeo (with Save Scene); **Reset to Shape** (undoable) brings the shape back. Duplicating an object gives the copy its own mesh. The standalone runtime does not draw editable meshes until it loads project assets (Phase 10).
- Scene View tools: Select, Move, Rotate and Scale are now tools with a hint bar at the bottom of the view and a Tool Settings panel; the undo history has a 256 MB memory budget.
- The `rm.geometry` file format (version 1) and a geometry importer for .rmgeo files, and a CPU-only Engine/Geometry module (polygon meshes, ear-clipping triangulation with metre-scaled texture coordinates, validation, profile sweeping).

- Ramps and stairs show their **Slope** in degrees in the Inspector; changing it changes the height and keeps the length. The Resize tool gives them a slope handle on their high end (whole degrees, 5 degrees with Ctrl), and stairs a handle on the lowest step that sets how many steps there are. Platforms and planes show **Detail** as Low, Medium or High, with the exact face size under **More settings**. More settings folds now stay open or closed between sessions.
- Physics (Jolt): **Rigid Body** (Static, Moving or Scripted, with mass, friction and bounciness) and **Collider** (box, sphere or capsule, with **Fit to Object**, or **Mesh**, which follows a model's own surface, exactly when still and shrink-wrapped when moving) components. Shapes, editable shapes, paths and terrain are solid without any setup; a moving Sphere shape rolls as a round ball. The simulation runs while playing, in the editor and the standalone player, and everything is back as it was on Stop. Selected colliders are outlined in the Scene View.
- Physics triggers and queries: **Is Trigger** on a Collider makes a zone that blocks nothing and reports the moving objects that enter and leave it (logged in the Console while playing, and always outlined in the Scene View). The engine lists enter and exit events for triggers and collisions each step, and can cast a ray or a ball along a line to find what it hits.
- Physics character controller: a **Character Controller** component makes an object an upright capsule that walks and slides along walls, climbs steps and slopes (steeper ground it slides down), falls, jumps and pushes moving objects, and enters and leaves triggers. Scenes gain this optional component; older scenes load unchanged. Nothing steers a character yet; that comes with the player controllers.
- Audio playback (miniaudio): an **Audio Source** component plays a WAV or OGG sound from its object while you play: volume, pitch, loop, play on start, 3D sound that fades between a minimum and maximum distance and comes from the side the object is on as heard from the primary camera, and a bus (Music, Effects, Voice) for separate volume control. Choose the sound in the Inspector or drag it from the Asset Browser; the Scene View shows the distances of a selected source. Scenes gain this optional component; older scenes load unchanged. Sounds play in the editor only for now, game code sets bus volumes, and the standalone player gets project sounds with packaging.
- Player controllers: a **Player Controller** component makes an object with a Character Controller the player. While you play, click the Game View to take the mouse, then W, A, S, D walk, Shift sprints, Space jumps and the mouse looks around (Esc gives the mouse back). **First Person** looks through the camera at the player's eyes; **Third Person** puts the camera behind the player, moves it closer when a wall is in the way and turns the body to face where it walks. **Create > Player** builds a player with a camera and a body. Scenes gain this optional component; older scenes load unchanged. The standalone player does not use it yet.
- Lua scripting (first part): a **Script** component runs a Lua file from the project's `Scripts/Lua` folder on an object while you play. A script returns a table of functions (`onCreate`, `onStart`, `onUpdate(dt)`, `onFixedUpdate(dt)`, `onDestroy`), can show settings in the Inspector that each object overrides (`properties`), and can find objects by name, move them, change their name and active state, destroy them and read and set component properties. **New Script...** in the Inspector writes a template. A script error appears in the Console with file and line and stops only that object's script; scripts cannot use files or programs and a callback that runs longer than 250 ms is stopped. Scenes gain this optional component and saved settings; older scenes load unchanged. Scripts are read when you press Play, and the standalone player does not run them yet. Input, physics, audio and events for scripts come with the next entries.
- Scripts can now react to the game (second part of scripting): `rm.input` reads keys and mouse buttons by name, mouse movement and the wheel; `rm.physics` casts rays and spheres and steers characters (`setCharacterInput`, `getCharacterState`); `rm.audio` plays and stops an object's Audio Source, plays one-shot sounds and sets bus volumes; `rm.events` sends named events between scripts. Scripts get `onTriggerEnter`, `onTriggerExit`, `onCollisionEnter` and `onCollisionExit` (each of the two objects hears about the other). The Game View now takes the keys and the mouse on a click for any game that has a script, not only one with a player, and shows a hint for it. Every function is described in `Documentation/Scripting/API/`.
- Scripts can now make things: `rm.scene.create(name)` makes an object, `object:clone(position, rotation)` copies a prepared object with its components and children (use it for bullets, pickups and enemies; a copy's script starts next frame), and `addComponent` / `removeComponent` change what an object has. A frame allows 1000 new objects. `rm.player.get()` and `rm.player.lookDirection()` read the player, and `rm.log.info/warn/error` write to the Console at their level. In the editor the Script component has an **Open in Editor** button, and the Play toolbar has **Reload Scripts**, which runs the changed script files without stopping the game (what scripts remembered is lost; the scene stays).
- Interaction (Phase 8.5): add an **Interactable** component to an object and the player can use it. Look at the object and a prompt such as "[E] Open" appears at the bottom of the Game View (while you hold the mouse); press **E** and the object's script gets `onInteract(self, player)`. `onFocus` and `onUnfocus` tell it when the player starts and stops looking at it, and `rm.interaction.target()` returns what the player is looking at. Prompt, how close the player must be (up to 10 m) and whether it is enabled are set in the Inspector or by scripts; walls block it, triggers do not. A selected Interactable shows its range as a ring on the floor. The prompt is drawn by the editor for now and is not in the standalone runtime until the game interface (8.7) exists. See `Documentation/User/Interaction/README.md`.
- Game interface (Phase 8.7): **Create > UI** makes a Canvas, Panel, Text, Image or Button. Elements are placed with a UI Rect (anchor, pivot, offset, size, or stretch to fill the parent) in canvas pixels, either in whole screen pixels per canvas pixel (crisp, retro) or scaled to fit the screen, and are drawn over the game at the real screen resolution. Text uses a built-in pixel font or any `.ttf` / `.otf` font in the project (drag it onto the Font field); buttons light up under the mouse and call `onClick(self)` in their script when clicked. The "[E] Open" prompt is now part of this interface (a canvas can turn it off) and replaces the old editor overlay. Selected elements are outlined in the Game View. See `Documentation/User/UI/README.md`. Not yet: automatic layouts, scrolling lists, text input, keyboard or gamepad menus, animation, and the interface in the standalone runtime (Phase 10).
- Visual scripting (Phase 8.6): **Script > New Visual Script...** makes a graph (a `.rmgraph` file in `Scripts/Lua`) and opens the new **Visual Script** window. Right-click the canvas to add nodes (events, branch, loops, variables, math, objects, sounds, print), drag from one circle or arrow to another to join them, and press Play: the graph runs like a Lua script on the same object. The **Lua** tab shows the code the graph becomes; a graph with a problem shows a **Problems** tab, red node borders and a Console message instead of running. Variables show up as the Script component's settings. Save with Ctrl+S; Play and Reload Scripts save for you. See `Documentation/User/VisualScripting`. The graph canvas uses the new vcpkg dependency imgui-node-editor.
- `Projects/Showcase`, a playable expo that shows the engine of Phases 0 to 8: a hub and six pavilions (shapes, lights, physics, audio, Lua, visual scripts) on sculpted terrain with roads, trees, a first-person player, a HUD with teleport buttons, seven stars to find and exhibit stones that explain what you see. Made by the hidden test `rm_tests [showcase]`; five headless play tests walk it. See `Documentation/User/Showcase`.
- The Sandbox project has a Player and five example visual scripts (`Welcome`, `Stopwatch`, `ClickCounter`, `Bobbing`, `LampSwitch`) that show text, a counter, a button, a moving cube and a switchable lamp on screen. See `Documentation/User/VisualScripting`.
- The first time you pick a Scene View tool, a card in the top right corner says what it does. **Got it** hides it for that tool, and the editor remembers this between sessions.

### Changed

- In the standalone Crazy Wheel studio, pleated velvet and illuminated brass rails curve from the walls behind The Vault onto the ceiling. Payday has a sun and moon alcove. A rocket marquee tops the Blast Off doors, which split a circular porthole as they open.
- Wording: the editor says shape instead of mesh (the editable shape's **Faces** row, model parts in the Asset Browser, save messages), **Height image** instead of heightmap, and the Face tool's **Subdivide** button is now **Split face**.
- Your own materials (`.rmmat`) now name their image by its GUID, so an image renamed or moved together with its `.meta` file stays on the material, and they can use an image that came with an imported model. Files are `rm.material` v2; older files load with their image found through its `.meta` file. Material edits in the Asset Browser can be undone, and a colour drag is saved once, when you let go, instead of on every frame. **Make editable copy** in a model's details turns one of its materials into a `.rmmat` you can change.
- New projects start with an empty scene, so the Scene View shows the starter card (Add Ground, Add Terrain) that the first tutorial begins with.
- A Curved Ramp now fills its size box like every other shape: Width and Length are the box its turn fills, centred on its origin, so the Resize handles and outline fit it. **Lane Width** replaces Inner Radius. Scene files become `rm.scene` v4 and prefabs `rm.prefab` v2; older curved ramps load as the box their turn filled and look the same.
- Paths with **Follow the Ground** now lie on shapes as well as terrain: a road drawn on a platform stays on it instead of sinking to the terrain below. A shape counts when its top is at most 1 m above the path, so a road passes under a bridge.
- `WindowDesc` sizes are now sizes at 100% display scaling: windows open at that size times the primary display's scale (at most 90% of the screen) and centred, so the editor and runtime no longer open small on high-DPI screens.
- The renderer takes one frame description per frame (`Renderer::render(FrameView)`) instead of separate `beginFrame`/`draw` calls; `Application::onRender` now fills in that frame.
- Vertices carry a normal and texture coordinates in addition to position and colour.
- Draw items name a material instead of a shader (`DrawItem{mesh, material, transform}`).
- Colours passed to the renderer (clear colour, material and vertex colours) are linear; convert display colours with `glm::convertSRGBToLinear`.
- The runtime's Space key (gamepad A/Cross) now switches the sky off and on instead of changing the background colour.
- Engine shaders are copied beside the executables on every build, so editing only a shader takes effect after rebuilding, and deleted shaders no longer linger.
- The lighting mode, shadows and debug view moved from `FrameView` into `FrameView::settings` (`frame.settings.lightingMode`, `frame.settings.shadows`, `frame.settings.debugView`).

- The runtime now starts with the Modern Low-Poly preset, and its other render keys change that preset's values.
- The editor and runtime now show the showcase as a scene (`ShowcaseScene`); the runtime's Space and F keys switch the scene's sky and fog.
- The editor no longer animates the showcase scene while editing; animation returns with play mode.
- The editor no longer opens the showcase directly; it is the starting scene of new projects. Showcase objects now have fixed GUIDs, so saved copies still animate.

### Removed

- The Phase 1 test triangle and its `Debug/VertexColor` shader, replaced by the primitive showcase.
- The `Debug/NormalShaded` shader, replaced by `Lit/Standard`.
- `PrimitiveShowcase`, replaced by `ShowcaseScene`.

### Fixed

- The editor forgot which panels were open (**View** menu) and the render look chosen in the Scene View every time it closed. Each workspace now reopens the panels you left open, and the chosen look is kept (for the editor, not per project).
- Looking straight down at a terrain with a terrain tool froze the editor: the ray test never ended. It now stops below the terrain's lowest point.
- With the Brush, Face, Path or Terrain tool active, the click that selected an object was also the tool's click: a brush stroked, a path gained a point. Selecting now only selects.
- Pressing on a selected object with the Move tool made it jump before the pointer moved. It now stays put until the pointer moves past the drag threshold.
- Subdividing a wall with a door, or an arch, filled the opening. Faces that are not convex are now split along their triangles.
- A placed Box (or any shape whose picture the Shapes panel had already drawn with the same settings) appeared in the Hierarchy but not in the views, and the Console reported "A mesh is already registered under GUID ...". The panel's pictures now use the editor's geometry system, so they share the scene's meshes instead of taking their GUIDs.
- The visual script node Play Sound used `worldPosition` as a property when no position was linked, which failed when the script ran. It now calls `worldPosition()`; the API documents of `GameObject` and `Player` show the same call.
- Create > Path > Road did nothing except log "Path.height is 0, below the minimum 0.05", and the Sandbox sample, whose roads had the same height, could not be opened. Roads now default to a valid height (roads do not use it).
- A road laid on a floor or a shape flickered against it, because its surface lay at the height of its points; it now lies 3 cm above them, as it already did on terrain.
- A Plane laid on a floor flickered against it (z-fighting) after sliding it over the surface or using Drop to Ground. The Plane is now a thin slab whose height is its thickness (5 cm by default), so its surface always lies above what it rests on.
- Editor gizmos could not be grabbed: the viewport's input area counted as hovered, which stops ImGuizmo from starting a drag. Dragging a handle now moves, rotates or scales the object.
- Clicking Play in a Debug editor build stopped with an ImGui assertion ("PopStyleColor too many times"), because the button's colour was restored based on the play state the click had just changed.
