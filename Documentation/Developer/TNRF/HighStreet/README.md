# The High Street

### Forest and terrain

The two original generated texture sheets are `Assets/Underwood.png` for the projected forest UVs and `Art/Surface.png` for terrain materials. The latter feeds `Art/paint.py`, which bakes Vale at 24 pixels per metre in 128-row strips. Its 6144-square texture costs 144 MiB at RGBA8 before mipmaps. The grass, clay, cobble and slate blend follows lane centres, bank distance, camp positions and circular structure footprints. Leave the Vale and Water material identifiers intact for fog.

Run Blender from the arena directory with `-b --factory-startup -P Art/woodland.py -- legacy` to capture the original grove triangles from the **same HighStreet.blend used for Arena.glb**. The previous meshes must match exactly. With the same command ending in `-- game`, build Woodland.blend and Underwood.glb from escarpment.py and canopy.py. The optional `-- stone` preview omits foliage and does not export game assets. Rebuild with `-- game` afterwards. The original groves script supplies the contour and planting positions. Brush shares the existing vision footprints.

The return shrines and gatehouses share the warder enamel atlas. Run Blender in background factory mode with `-P Art/court.py` to build the clay review, projected UVs, painted model and original council triangle list. Then run `python Art/court_install.py` to strip the old grove and council faces from Arena.glb batches and attach the new forest and six architecture batches. The installer checks that all legacy architecture and foliage was found before writing the replacements. Keep the original Arena.glb as the source for this step. The actor installer also calls it after the defence split. The courtyard inlays are baked by `Art/paint.py` into Vale so they receive ground fog. That script also regenerates navigation and bank data, so compare these in a staging directory for art-only changes.

Both bases share the painted crystal meshes in `Assets/Vault.glb`. Run `Art/reliquary.py` in Blender with `-- clay` from factory startup, then `-- grid`, `-- skin` and `-- motion` from the preceding Clay, Grid and Skin files in Art/Reliquary. Run `python Art/relic_install.py` from the arena project to refresh the scene and Lua tracks. The original fort controls the light. Separate stone platforms remain after destruction. Vault plays the inhibitor collapse backwards during the final 1.3 seconds of the rebuild timer. The Nexus uses the endgame clock because match time freezes on victory or defeat.



The standalone [arena project](../../../../Projects/TNRF/Games/HighStreet/HighStreet.rmproject) opens a champion picker. Click a portrait or press Enter for Sir Binlid. On Marcelâ€™s PC the client minimises after draft. The monitor goes black, shows DisplayPort 1, then fills with loading cards. The embedded arena waits for playArena with ten champion IDs in team order. Marcel occupies slot three. Home returns to the reconnect screen and Backspace leaves the session.

For a launch regression check, double-click the desktop shortcut after a cold boot. Watch the Loot logo through the first 0.17 seconds, sign in, let the update notification expire during patching and press Play. Both logos should appear once. The login, launcher and client should fade in without a bright first frame. Check that the homepage stays visible when the controls appear and that the taskbar disappears only at match handoff.



## Match pacing and team calls

All nine bot plates show team-coloured health, blue mana and a gold level beside the bar. Board stacks them around the player and hides them on death or loss of vision. BotSpells projects regeneration without mutating combat state. Art/match.py generates the plate children and Tests/MatchTest.lua checks crowding, visibility and values.

Bots wait near the first turret for the opening wave. Ranged bots reposition during recovery and allies prefer wounded enemies under pressure. A turret needs a worker in firing range before bots follow it in. Outer turret damage reduction starts at 55% and wears off by nine minutes. Deeper structures lose their opening protection by minute 22. The exposed core takes 35% damage before minute 20, rising to full damage by minute 28. Inner, inhibitor and core towers retain 15%, 25% and 30% protection respectively.

Each team checks lane pressure once per second. A revealed threat inside the base pulls back the jungler, support and mid. A deep breach can pull everyone back unless the team is already racing the enemy base. An escorted push can rally reinforcements after ten minutes or earlier with a deep wave or Lord Dredge. Temporary assignments expire and the bots recover their original lanes. From twenty minutes, unless the base is under threat, both teams leave the side lanes and the jungle and group in mid with the leading allied wave.

Teams assemble 22 seconds before Lord Dredge spawns. They count allies and visible opponents at the pit and entrance before committing. An emergency at an inhibitor takes priority. If the tank falls, a recent attacker within reach can take over. The winning team deals 35% extra champion damage and 85% extra worker damage against structures for 180 seconds. When no allied wave remains, the defenders regain 76% protection against champions after three seconds.

All champions return after six seconds plus one second per minute through minute ten, then another 1.5 seconds per minute thereafter, rounded down and capped at 50 seconds. The arena loses colour over 0.32 seconds and regains it over 0.45 seconds on respawn or the last core hit. The HUD keeps its colours.

Run Art/simulate.lua from the repository root with Lua 5.4 to measure a fixed roster at 30 Hz. Set HIGHSTREET_STEP to change the step in seconds. Set HIGHSTREET_PUSH=1 for repeated mid attack-move orders instead of an idle player. These controls measure match flow and stalls. Neither estimates human win rates. Compare runs at the same cadence.

### Match fairness checks

All champions walk at 6 m/s before modifiers, regenerate 3 HP/s outside the fountain and recover 90 HP on a champion kill if alive. Workers can retaliate against either side for 2.35 seconds and require sight to acquire a champion. Towers check the nearest eligible champion after aggression and wave priority. Neutral camps accept spell hits from both teams despite their team tag.

Bots automatically spend one point per level in QWEQQRQWQWRWWEEREE order. Death clears the cast, shield and passive stacks while keeping spell cooldown deadlines. Bot purchases use the shop checkout and stat caps. Build choices still differ from human item and spell choices.

The 15 Hz attack-move control without purchases or spell casts lost 7-75 at 22:24. Two additional 15 Hz controls kept both mids at spawn and exchanged the entire draft between teams. The side with Hedge, Kettle, Warden and Lollipop led 65-43 as red and 62-27 as blue at the 40-minute cut-off. Neither control destroyed a core. These are diagnostic runs only. Repeat with active mid players before tuning champion balance.

### Previous level-one match checks

With the default draft and an idle player, matches ended at 30m 28s at 15 Hz, 24m 18s at 30 Hz and 29m 12s at 60 Hz. The 30 Hz attack-move run lasted 29m 59s. Both sides damaged Lord Dredge in each run. The simulation samples whether both teams have living bots within 16 metres of the active pit once per second. This measures proximity, not direct combat time. All four runs were defeats for the team with the scripted player. Test additional drafts with human players before treating this as a balance benchmark.

### Earlier baseline on 20 December 2026

At 30 Hz with an idle player, five-minute kills fell from 22 to 7 and the first tower moved from 2m 13s to 3m 40s. The core fell at 13m 27s compared with 17m 53s before the changes. At 60 Hz the revised match ended at 16m 13s. The 30 Hz mid push ended at 13m 36s. All three controls lost before Lord Dredge spawned. Check the late game separately with an active player. The embedded Dev test on a GeForce RTX 5080 used a staged death and confirmed the map desaturated while the interface retained its colours.

## Match results

Destroying a core freezes the match clock, hides the HUD and moves the camera to the fallen core. Its model vanishes at 1.06 seconds. A winged crest and metallic victory or defeat lettering take its place. The scoreboard is only available during play. The finale layers use the existing PT Serif Bold asset and original shapes baked by Art/finale.py via Art/match.py.

The embedded arena sends arenaResult once as the lettering lands. Enter or controller South returns to Match History with the latest result selected. Leaving early adds no result. The standalone arena stays on the crest.

The client keeps up to six played matches until the in-game PC restarts. Sample matches fill unused rows. Check both endings with Tab held and verify the correct result in the client. Repeat after stepping away from the monitor during the finish.

## Equipment and supplies

P opens the shop. The three All Items pages contain 39 items. For the first three minutes without equipment, the starting row suggests a champion-specific 450 gold starter. Carry one starter at a time. The next purchase strip guides you through a major component, Work Boots and the finished item. Select a different finished item to change the plan. Use the wheel or page controls, category filters and slash search. The left rail switches between Parts and Field supplies. A slot holds up to three potions of one type or two wards of one type. Selling removes one. Consumable use and successful active equipment use clear trade history. The inventory compacts on removal so check the hotkey badges.

Press 1, 2, 3, 5, 6 or 7 for the corresponding inventory slot. Aim purchased wards at clear ground within eight metres. Both potion types restore resources over 12 seconds and share a 15-second cooldown. Purchased stealth wards share the two-camera limit. A single control ward reveals enemy wards. Use 4 for the free trinket and 8 for the sweeper.

Gear.lua applies one pair of boots, five passive effects and four active effects. Cooldowns follow item IDs across sales and slot changes. Parish Bell heals nearby allies, Stolen Time reduces basic spell cooldowns, Cinder Cape damages nearby enemies and Guiding Light accelerates allies. Bots retain their existing purchasing plans. Shop.lua caps equipment bonuses at 60 damage, 650 health, 300 mana and 150 ms of attack interval reduction. GearTest checks gold and caps in 12,012 five-item selections with upgraded boots. This does not measure win rates. SuppliesTest and ShopNavigationTest exercise use, targeting, catalogue selection and HUD feedback.

## Playtest

Press P at spawn. Recommended shows finished items at their remaining purchase price regardless of current gold and skips completed or capped upgrades. All Items lists the stock. Item Sets shows three builds with their ingredients. Owned components dim in the recipe tree. Each inventory slot covers one ingredient or its completed branch. Click a component to highlight it without changing the recipe. Double-click the same node within 350 ms, right-click it or use Purchase to buy. Select an inventory slot to sell. The shop credits loose parts at every depth and counts each slot once. A completed node cannot be bought twice from the tree. Right-click a shop inventory slot to sell. Undo reverses up to 16 trades until leaving shop range. Slash focuses search, which matches names and stat descriptions. Enter leaves the search field and a tab change clears it.

Art/Stock1.png, Stock2.png, Stock3.png and Stock4.png are original generated sprite sheets for the 39 items and ten sets of five skills. Art/shop.py packs the passive and four champion skills into a copy of the Kit texture for each champion. The shared D and F actions retain their art. The shop canvas registers all kit textures and the highlighted card before play. Rebuild with the scene installer in Art/actors.py after changing the sheets. ShopTest exercises navigation and trading. MatchTest verifies champion texture binding and turret priority.

A turret switches from workers to an in-range champion striking a defender on its next shot. Workers within 8 m of a struck champion also turn on the attacker for 2.35 seconds. Each consecutive turret shot on the same champion deals 40% more, up to +120%, and resets when the turret changes target. Turret shots take 45%, 70% and 14% of a melee, ranged and siege worker's health, or 7% of a reinforced sweeper's. The lock lasts three seconds from the latest hit and ends early on death, loss of visibility or range exit. Walking through a wave cannot push workers. Moving workers still steer around a stationary player. WavesTest covers both cases.

ClientCheck opens Marcelâ€™s desktop after the chapter reveal. Double-click League of Rejects to check the red sign-in arrow, checkbox and spinner, then watch the 2.6-second splash. ReadyCheck skips to the party lobby. Lock in Volt to inspect the portrait under the shared selection frame. DisplayPort 1 should remain visible for 1.25 seconds after the cards appear. Once all ten cards reach 100% and the guest is ready, allow 1.5 seconds before gameplay. A held mouse button delays the handoff until release.



Start on the arrival disc behind the teal crystal. Walk either side of the crystal, between the guard pair and through the centre gate. Right-click a lane to move, pan with arrows or the edges after the first order, and use the wheel or minus and equals to zoom. Five wheel notches cover the full range in either direction, including when an ultrawide window reduces the maximum distance. The view looks down 56 degrees with a vertical field of view of 40 degrees. Mid lane runs up and right.



Hold Space to follow the champion, press Y to toggle camera lock and use the bracket keys to change pan speed. Left-click the minimap to pan or right-click to move. Art/tactical.py builds the terrain chart and team badges from Banks.npz and Select portraits. The trail follows remaining movement waypoints. Hidden enemies lose their portrait and retain only the brief last-seen dot. The bottom-centre HUD, inventory slots and their pointer regions sit 10 canvas pixels above the bottom edge. The ally strip tracks health, mana, level and respawn time. Right-click a hostile target to attack. An idle champion attacks anything that enters its reach without chasing. If the target vanishes into fog or brush, the champion walks to where it was last seen and resumes the attack if it reappears. A followed by a ground click attacks along the route, chasing each target up to four metres beyond reach before resuming the march. Left-click only commits an armed cast or attack-move. S or H stops. Use G to ping, hold Tab for team scores and press B to recall. Channel for eight seconds to return to the fountain. Watch the two rings, orbiting lights and channel bar. Stop with S, issue another order or take damage to interrupt the channel.

Champions start at level one with 500 gold and Q learned. Each champion has armour and magic resist, and every hit on a champion is reduced by 100/(100+resist). Basic attacks, towers, workers and monsters deal physical damage. Mags Kettle, Volt, Pat and Lottie deal magic damage with their abilities and the other six deal physical. Ignite and burns deal true damage. Health, attack damage, armour and magic resist grow per level on League's curve, attack speed grows 2.5% per level and maximum mana 30 per level. Each ability rank adds 20% of the first rank's damage, or 35% for R, and basic abilities cost 10 more mana per rank. The stats tooltip shows armour and magic resist, and ability tooltips show the rank's damage percentage. Spend a skill point on W or E to learn it. R requires levels 6, 11 and 16. Each level costs 100 XP plus five for every level above one. Training dummies still allow the full kit. Sir Binlid uses Q to hook, W to shield, E to dash and R to strike nearby targets. D blinks and F ignites. Upgrade a spell with Ctrl and its key after levelling up. P opens the Guild Exchange. Trade at spawn or while dead. Six slots hold components and completed items. Passive income starts at 01:05.

### Field HUD artwork

The final fieldkit.py pass assigns Cinzel Bold to shop and scoreboard headings, Spectral Bold to champion names, item names and announcements, and Source Sans 3 Semibold to compact labels, descriptions and numeric readouts. Board.lua reuses draft title objects for the announcement. MatchTest.lua verifies that the loaded font matches its runtime binding. The existing painted match ending is unchanged.

Font sources under the SIL Open Font License are [Cinzel](https://github.com/NDISCOVER/Cinzel/blob/master/fonts/ttf/Cinzel-Bold.ttf), [Spectral](https://github.com/google/fonts/tree/main/ofl/spectral) and [Source Sans 3](https://github.com/adobe-fonts/source-sans/tree/release/TTF). Keep the matching OFL notices under Art. Dev captures at 1920 by 1080 covered Brockley, the recommended shop page and the Tab scoreboard.

Run `python -B Projects/TNRF/Games/HighStreet/Art/fieldkit.py` from the repository root to refresh the match HUD after making changes to the stock icons or tactical chart. This is also the last pass in actors.py. FieldMaterials.png and FieldSymbols.png are original AI-generated art sheets for this project. The bake combines their enamel, bronze, leather, oak and instrument artwork with the existing champion icons and terrain masks. Keep the 550 by 110 kit, the 172-unit playable chart inset and all existing UiRect positions. The 46 reskinned objects use eight shared textures. Hud.lua controls fill widths and visibility. The health and mana scales stay fixed at 298 units with shorter marks beneath the size 12 labels.

Dev checks at 1920 by 1080 with Brockley covered full bars at spawn and a staged partial health, mana, XP and Q cooldown state. Repeating the bake produced byte-identical textures, metadata and scene.

### Champion combat

Aim with the pointer and press Q, W, E or R. Click an aimed ability on the HUD to see its reach and direction or ground footprint. Left-click to commit or press S to cancel. Self-casts fire immediately. A root blocks movement, dashes and Flash. A stun, pull or knock-up interrupts an unreleased attack or spell. Released shots can still connect. Champions and lane workers take crowd control. Neutral monsters take damage but ignore control.

| Champion | Sequence to try |
| --- | --- |
| Sir Binlid | Hook the first enemy in line, then shield just before a hit to counter. Slam the group into the air. |
| Big Dot | Ram through a wave, shield the weakest nearby ally and stun pursuers with Stock Take. |
| Skint Steve | Lay a tripwire, vault past the target and catch their retreat with an execution trap. |
| Brockley | Burrow into a pack, roar to slow it and bite injured enemies. Night Shift heals per hit. |
| Mags Kettle | Leave a steam trail, scald a group and detonate Boil Over before the heat fades. Brew tea where allies can stay. |
| Volt | Arc Q between two targets, blink sideways, line up Grid Failure and use the refreshed Q. |
| Kayleigh | Pull a target into Final Notice with Tow Away. Keep Body Cam ready for retaliation. |
| Ricky Oche | Land a dart beyond seven metres for bonus damage. Sidestep and line up all three ultimate darts at close range. |
| Pat | Root the first target, draw a stop line across the escape route and shield nearby allies. |
| Lottie | Build charges, then spend them on either Cash Out healing or Jackpot damage. Draw enemies into the blast with E. |

Techniques.lua handles cast orders for both teams. Arsenal.lua resolves Q and R. Mobility.lua handles W and E. These two modules own the live spell descriptions. Flourish.lua poses both rigs and borrows the existing Impact.lua particle pools. The standalone drills without match teams retain their original Combat.lua path.

Run Tests/ArsenalTest.lua and Tests/MobilityTest.lua under Lua 5.4 for mirrored casts. Tests/MatchTest.lua exercises all ten playable rigs, aiming, interrupts, movement locks and pulls with stand-in scene objects.

Signature.lua supplies a unique combo for each champion, shared by the player and bots. Hover the passive for its trigger. A shows attack-move range. V toggles between quick cast and casting on key release. S cancels an aimed cast.

Champions and towers see 17.5 m, workers 15.5 m and wards 11.5 m. Ranged champions commit their basic attack when the shot leaves at 22% of the swing. It homes in at 38 m/s and deals damage on arrival. Bots hold basic attacks on a worker until the last hit while an opposing champion is within 18 m and allied workers are wearing it down. Basic attacks expose champions in brush for 1.5 seconds. Q and R releases expose them for 1.25 seconds. Opponents still need an allied observer in range with a clear line of sight. The reveal applies to the attacker alone. VisionTest.lua checks range, wall occlusion and expiry.

Allies share sight. Terrain and brush conceal opponents. Grey map markers retain their last observed position for four seconds. Press 4 for a camera ward (two charges, 80 seconds to replenish one, 105 seconds of sight), an inventory hotkey for a purchased 75 gold control ward or 8 for an eight-second sweep with a 90-second cooldown. Right-click exposed hostile wards to clear them.

Fog.lua samples the 64 by 64 metre region around the camera on integer world cells. Only playable Trails cells feed the Vale and Water materials. Updates spread over four frames, with immediate rebuilds on a camera jump. The shader blends old and new samples on the same ground over 100 ms. Walls, trees, HUD and actors use other materials. Vision.seen still controls targeting. Older players without setGroundMask use the feathered screen overlay as a fallback.

After rebuilding the scene, run python -B Projects/TNRF/Games/HighStreet/Art/fog.py from the repository root to regenerate the sight masks. Keep the PT Serif Bold reference on Pick10Title in Art/match.py so the scene loads the font before Board.lua reuses the draft labels. Tests/MatchTest.lua checks this dependency, first-frame visibility, cast cancellation and sweeping.

Arena.lua projects clicks onto the connected one-metre grid in Trails.lua and searches four-way neighbours on demand. Nine bots use champion spells, passives and basic attacks. One jungler on each team rotates between camps and ganks. Junglers and nearby laners contest river objectives. Bots need shared sight for champion targeting and ganks. Camp and major objective timers remain global. Bots buy role-specific components with upgrade credit at the fountain or while dead. All ten champions use the same earned XP curve. Camps grant XP to the killer. Champion kills grant 75 XP and assists grant 35. PaceTest.lua checks that time alone grants no levels and that level six requires 550 XP. Clear three towers in one lane, destroy its inhibitor and defeat both core towers to expose the core. Inhibitors return after five minutes.

Hold Tab to compare teams. Drake counters above the clock include every kill, with attack bonuses limited to the first four per team. Art/scoreplate.py bakes the engraved backing. Player kills within ten seconds chain together, with 25 seconds for the fifth. The top-centre announcements and recall bar reuse the portrait rail after draft. Personal kills, deaths and core destruction take priority over the three queued team announcements. Waiting messages expire after five seconds. Art/accolade.py generates the double frame in Enemy.png, the turret in Sir.png and dedicated objective seals. It copies PT Serif Bold and its OFL from the client. Matches already open before those imports keep their resident font and a sword fallback for the new seals. MatchTest checks texture GUIDs on portrait updates, recall completion and interruption, and camera toggles. Tests/MatchTest.lua checks streaks, assists, counters and wheel travel. Tests/BotsTest.lua and Tests/BotSpellsTest.lua exercise routing and ability choices.

The native UiCanvas uses the existing client portrait and Lato typeface with original ability icons and map art. Rebuild with Art/hud_art.py followed by Art/hud.py and Art/actors.py. Art/soundscape.py imports the ElevenLabs recordings. The legacy Art/foley.py skips imported names. The installer adds non-autoplay sources so the player imports the one-shot cues. Changes to generated scene objects belong in the authoring scripts.



## Phase 3.3B ï¿½ Farming The High Street

Both teams start inside their fountains. The opening barrier releases at 00:15 and queued movement resumes. Fountain recovery requires a champion within 4.15 metres of the pad centre. Injured bots can channel an eight-second recall after 2.5 seconds without damage if no visible opponent is within 13 metres. They walk when threatened or close to home.

Junglers prioritise living camps over respawns and patrol their own jungle between clears. Before five minutes only a last stand pulls them onto wave duty. From 72 seconds they can gank a visible wounded or overextended opponent within 45 m, with a 12-second commitment and 60 seconds between attempts.

Tower shots are 1.55 seconds apart. Pushing workers acquire unlocked lane structures within 8 m of the hull and shared base targets within 16 m of centre. Melee workers close to 3.6 m from the hull. Ranged and siege workers fire on structures within 8 m. Against units, ranged workers reach 8.2 m and siege workers 5.2 m. WavesTest checks two hits per formation slot on all three lane towers and both nexus towers from every lane on each team. Melee, ranged and siege workers attack every 1.55, 1.95 and 2.35 seconds and deal 55% of their damage to any champion before mitigation. Workers rejoin their route ahead of a chase. Art/paint.py verifies a connected ring around every tower when baking Trails.lua. Vault.lua interpolates the 30 Hz crystal tracks during playback.

Both councils send three road workers and three parking wardens down each lane at 00:25 and every 30 seconds thereafter. Every third wave includes a siege sweeper until minute 25, when each wave gets one. Breaking an inhibitor sends a reinforced sweeper down its lane every wave until it rebuilds. The pool holds three waves (126 rigs). The first camps appear at 00:55 and 01:07. Severn Drake arrives at 05:00, the Toll Collector at 14:00 and Lord Dredge at 20:00. Run Tests/MatchTest.lua from the repository root under Lua 5.4 to exercise the match and draft handoff with stand-in scene objects.

Right-click an enemy or its health bar. A white notch marks the next basic hit's damage, including the charged third strike. The bar turns gold when that hit can kill the worker. The red ring follows the selected target and contracts on the swing. Recoil only moves the model. Coin sounds follow contact by 72 ms and simultaneous last hits share a purse sound. S or a movement order before contact cancels the swing. Try Q to pull a warden, W to absorb retaliation, E to cut through the line and R to finish several targets. A basic last hit briefly holds the contact pose without pausing the simulation. Gold and CS require the killing blow, including ability and Ignite damage. Living champions below level 18 within 18 m split enemy minion XP equally. Fractional shares carry over to the next award. Melee, ranged and siege pay 21/14/60 gold and 9/6/16 XP respectively.

Run CombatTest.lua, HarvestTest.lua and WavesTest.lua under Projects/TNRF/Games/HighStreet/Tests from the repository root using Lua 5.4. These cover cancellation, attack timing, XP, player death, lane routes, wave reuse and aggro. An RTX 5080 runtime check at 1600ï¿½900 followed desktop sign-in and draft to mid lane at 00:40. Collection Day earned two CS and 42 gold in the embedded match. Audio cues were generated locally and were not auditioned in this capture.

## Phase 3.3A ï¿½ Crew authoring

Open `Art/Den/Crew.blend`, `Camps.blend` or `Bosses.blend` for the current lineups. The workers have separate blue and red skins. Reinforced siege slots use the foreman while retaining the siege attack and payout. The regular sweeper returns when a pooled slot is reused without reinforcement. The wildlife includes the Drain Crab, Fly Agaric, Kiln Ogre, Severn Drake, Toll Collector and Lord Dredge.

The original geometry comes from `crew_sculpt.py`, `camp_sculpt.py` and `epic_sculpt.py`. OpenAI image generation supplied the painted surfaces in `Art/Den/Hide.png` and `Art/WardenSkin/Enamels.png`. Blender unwraps each model, bakes surface colour and contact shadows, and exports one mesh per rigid joint. Preserve hand edits before rebuilding. From the High Street directory run `blender -b --factory-startup --python-exit-code 1 -P Art/den_studio.py -- Crew`, then repeat with `Camps` and `Bosses`. Run `python Art/den_install.py` last to update the scene and DenFrames.lua. The older CouncilCrew.blend and crew.py are prototype assets.

Den.lua samples the same poses for visible actors. Worker contact is at 45 percent of the swing. The wildlife strike lands at 60 percent, when the warning expires. The game adds root movement, recoil, collapse and retirement. Check MatchTest.lua, WavesTest.lua and JungleTest.lua after changing the exports.

Run Art/impact.py and Art/hud.py before Art/actors.py to refresh the effects, sound sources and canvas in the scene. Impact.lua reuses a fixed set of world-space meshes for projectile trails, debris, crescents and shillings. The display material keeps their vertex colours bright as they turn. The game plays local PCM files offline.

## Environment authoring



The ground follows |X| + |Z| Ã¢â€°Â¤ 128 metres. Art/land.py clips ground strips to the diamond and Art/groves.py keeps whole trees and shelves inside it. Preserve the seeded sampling order when adjusting the border. Arena.lua limits the projected camera footprint in the two diagonal axes. At 16:9 the full 17Ã¢â‚¬â€œ27 metre zoom range remains available. Very wide windows limit zoom-out to keep the corners on land. Check Art/Diamond.png for the complete footprint.



The diamond cut reduced the standalone Arena.glb from 418,330 to 298,386 triangles and from 275 to 172 mesh groups. These counts come from the exported glTF index buffers before rendering passes.



The approved layout stays in Plan.npz. Each side has two alternating field towers per lane, three gate towers and two core guards. Mid offsets are three metres either side of the centre. In towers.py, HEADINGS gives each guardianâ€™s facing in degrees from Blender +X. The flanks follow the diagonal roads, mid faces down the lane and the two core guards turn outwards by 15 degrees. Opposing statues rotate 180 degrees. Changing headings alone requires rebuilding districts and review, with no navigation bake. Gate towers and inhibitors share their avenue axis, with walkable paths on both sides. The base render in Art/Defences.png looks straight down the centre line. Art/Mid.png shows the two teams along world X. Six sheltered camp bowls open towards jungle paths or water. The arrival discs sit behind the smaller crystal platforms. Art/towers.py is shared by the tower builder and the movement bake. Each gate tower has a low crystal inhibitor behind it. All 22 towers and six inhibitors are static obstacles, brush is passable and the two river pits host the major objectives. Check each pit by clicking inside from the far bank. The courier should enter from the channel.



The bases rise 2.4 metres over a 16 metre approach. Keep the ramp in palette.py, floor divisions in land.py and the piecewise height function in Arena.lua aligned. The camera, click ray and moving courier use the same surface. After changing placement data, run paint.py and rebuild all Blender collections before the review export. The Camp, Pit, River and Approach PNGs are workbench proofs. Inspect the animated water and colour gradient in the player.



The [overview](../../../../Projects/TNRF/Games/HighStreet/Art/Overview.png) shows Blender geometry. The runtime uses its own directional light, local lights and animated water pass.



Use the centre and entrance direction from `CAMPS` in towers.py for every camp. The centre anchors the ground tint, light, stone floor and vegetation clearance. Only the rear wall follows the arc opposite the entrance. Check Camp, Ember and Fungi for the three variants, then walk from each entrance to the floor motif. Warder, Gate and Core show the guardian towers, lens inhibitors, hanging standards and crystal supports. Brush and River show the shrubs and both mid crossings. Each planting row ends at the nearest positive bank sample on each side of the river centreline in Banks.npz. Recheck both spans after changing the layout. The arena exports 307,548 triangles across 173 mesh groups.



The editable scene and procedural source live in Games/HighStreet/Art. Plan.npz stores only classified zones from the supplied Paint layout. The first axis runs down the drawing. Values 0 through 3 represent forest, paths, river and forecourts. Run paint.py with NumPy and Pillow before opening studio.py to regenerate the Vale trail atlas, Pigment texture, Banks.npz clearance fields and Scripts/Lua/Trails.lua. The bake checks both base approaches and removes isolated specks from navigation. Flow.png reuses TNRF's Severn Tide.png for the water shader. The three crossings use the same Vale material, atlas scale and height as the adjacent lanes. The clipped water surface stops at the painted crossings. Land, groves, flat crossings, shoreline details, sanctuaries and bases are original geometry generated by the scripts in that folder.



Open HighStreet.blend directly to inspect. For procedural rebuilds run studio.py in a fresh Blender 4.5 instance. It clears its scene, watches the source files and writes HighStreet.blend and the arena project during the review step. Preserve manual edits separately before regeneration. The exporter creates spatial glTF groups with vertex colour and UVs, plus the material and scene references. Keep the painted path centres, forest clearances and navigation graph aligned when changing the layout.

## Warder texture study

Open `Art/Warden_Skin.blend` for the painted tower. Azure is assigned by default. To preview Crimson, select the tower meshes, assign the packed `Warder | Crimson` material to the active mesh and use Link Materials to apply it to the selection. The separate parts are kept for animation.

In Blender 5.2 run `blender -b Art/Warden_Clay.blend --python-exit-code 1 -P Art/warden_skin.py` from the game folder for the checker, then repeat using `Art/WardenSkin/Grid.blend` as input to bake both skins. Preserve manual edits before regenerating. The original material sheet in `Art/WardenSkin/Enamels.png` was generated with OpenAI image generation. Blender projects the finishes, bakes contact shadows and exports Azure and Crimson on a shared 2048-square layout with a matching `Skin.svg` overlay.

### Warder motion review

Open `Art/Warden_Motion.blend` and play frames 1â€“330 at 60 fps. The two 66-frame attack cycles match the tower cooldown in `Match.lua`. The sword releases at frames 22 and 88. The fatal hit begins at 138, the stonework breaks at 178 and the rubble holds from 279. The loop resets to the intact tower for review. The projectile and debris collection is preview geometry. Runtime targeting and projectile travel still belong to the match.

Rebuild from a saved skin copy using `blender -b Art/Warden_Skin.blend --python-exit-code 1 -P Art/warden_motion.py` in the game directory. Preserve hand edits separately before overwriting the motion file.

### Playable towers

Run `blender -b Art/Warden_Motion.blend --python-exit-code 1 -P Art/warden_export.py` from the game folder to rebuild the shared meshes, materials, 60 Hz tracks and scene bindings. The 22 existing fort IDs retain their lane headings. The first shot releases immediately and subsequent shots wind up over the final 0.35 seconds of the 1.55-second cooldown. Warder.lua switches between a combined idle mesh, 28 moving parts and compact rubble. Match.lua owns target selection, hit timing, rewards and lane gates. The warder has its own lance, rotating seal and short trail, independent of siege workers. Match resolves damage at the original arrival time. Impact samples the live target position and emits individual sparks with drag, gravity, ground clipping and independent lifetimes. Each team reuses five lances, six seals, 24 trail segments and 60 sparks. At saturation the oldest spark is recycled.

Open `Art/Warden_Salvo.blend` and play the reduced-speed Blender study. Rebuild with `blender -b Art/Warden_Motion.blend --python-exit-code 1 -P Art/warden_salvo.py`. The study uses the original warder and the same geometry as the game, with a fixed demonstration trajectory. Run `python Art/impact.py` to repack meshes and GUID bindings. The scene already contains the effect pools. If capacities change, also refresh the scene via the impact installer in Art/actors.py. Test these transitions with `Tests/MatchTest.lua`.

## Rebuilding the champion roster

All ten draft picks use their painted Blender performances in player and bot slots. From the High Street directory run `blender -b -t 4 --python-exit-code 1 -P Art/roster_motion.py` with Blender 5.2 to regenerate the nine champions in `Art/RosterMotion`. This reads the saved solo files, exports each joint mesh and packed texture under Assets, and updates `Art/RosterRig.json`, `Scripts/Lua/RosterFrames.lua` and the arena scene. Save manual edits before rebuilding. Sir Binlid has a separate exporter below.

Each champion has a separate root per draft slot. Only the selected root is enabled. The nine new rigs use actions 01 through 16 with death on 15 and recovery on 16. Short actions and all of Ricky's dart work use the full 60 Hz source rate. Longer actions on the other eight rigs use approximately 30 Hz with interpolation. Each triangle follows one joint, so fabric around bends may differ from Blender. Run `Tests/MatchTest.lua` with Lua 5.4 from the repository root using its repository-relative path to check clip widths, slot bindings, combat transitions and drafting.

### Sir Binlid

Open `Art/SirBinlid_Motion.blend` for the rigged copy of the skin study. Play action 00 at 60 fps for the marked showcase. Select the armature in the Action Editor for actions 01 to 16. These are original, baked, in-place performances. Attack and ability pose markers identify contact frames. The playable source is `Art/SirBinlid_Game.blend`, which adds action 17, Last collection. Rebuild with Blender in background mode using that file and `--python-exit-code 1 -P Art/binlid_motion.py` from the game directory. It exports the painted meshes, rigid joint layout and 60 Hz samples. BinlidMotion plays them for the drafted player or bots. The runtime bakes the hand grip and assigns each armour piece to a single joint, so the soft bends in Blender can differ slightly.

The separate Sir Binlid art study lives in `Art/SirBinlid_Skin.blend`. It preserves the 4,139 triangles of `SirBinlid_Rest.blend` and packs three painted maps. `Art/BinlidSkin` contains the source PNGs and matching SVG UV outlines. OpenAI built-in image generation painted the mesh layouts using the approved character turnaround. The Equipment collection starts hidden for body inspection. The study is unrigged and has no runtime bindings.

For the original eight-part prototype, open `Art/SirBinlid.blend` to inspect the eight rigid parts. To regenerate them, run `Art/knight_studio.py` in a separate, fresh Blender session. This watches `champion.py`, renders the portraits, saves the blend file and invokes `actors.py`. Keep any manual Blender edits separately.

The knight faces Blender -Y, which becomes +Z in the player. Each part carries a world-space pivot. The exported vertices are relative to that pivot. The scene nests the head, arms and tabard under the torso and the grabber under the right arm. `World.lua` rotates the whole model to the controller's heading and rotates the grabber about the hand during a strike. The red training posts share one mesh. Cast indicators, sparks and ground rings reuse preallocated scene objects.

Run `python Projects/TNRF/Games/HighStreet/Art/actors.py` after changing the training scene or HUD layout. It reads the pivots from the existing `Binlid.glb`, reinstalls the rig, practice posts, effects, sound references and canvas, and preserves unrelated scene objects. A map rebuild also calls this installer. Recheck the shoulder, hand and shield alignment in motion, move up the centre ramp and inspect the slope of the order ring. Attack the first target, hook it, then check that the chain and sparks disappear after contact.

## Live iteration

Use a Debug or Dev runtime for [live edits](../../LiveDevelopment.md). Arena loads its presentation modules alongside Combat so the reload sandbox can validate dependencies before switching callbacks. Resolve engine types such as Quat inside functions called during play. Keep rig creation and match initialisation in onStart, which does not repeat on reload.

The embedded guest check on an RTX 5080 at 640x360 preserved 500 gold and a moving wave through a rejected Combat.lua edit, its repair and automatic Arena.lua and Hud.lua changes. The test moves the first spawn forward only in its temporary project.

### Warder light and contact

`Art/impact.py` generates the Radiance material, additive seal, sparks, trail and camera-facing aura. Impact.lua allocates ten aura slots and two moving point lights per team from the scene. Launch, flight and contact use the same light pool. The eleven map lights, four Warder lights and one shared combat flash fit within the 16-light budget. The opaque spear retains its silhouette. Tests/MatchTest.lua checks moving targets, impact intensity and cleanup for both teams.

### Combat effects

`Art/impact.py` builds Impact.glb and ImpactRefs.lua. Keep the mesh keys in `crests` aligned with the champion IDs in `Impact.lua`. Regenerate the scene bindings with the mesh when pool sizes change. The new objects start inactive and retain fixed GUIDs. A script reload alone cannot add them to an older scene.

`Flourish.fx` forwards the caster, recipient and spell clock. The attack, collision and damage code still owns timing. A hit can end a travelling hook or a trap early. The outer warning stays at the hit radius while an inner ring counts down. Keep those pools separate from hit particles. Shared shields use the caster's motif on each recipient.

`Impact.update` advances active entries and returns expired objects to their pools. The Warder keeps its own lances, trails, sparks and lights. Large visible bursts share a single extra point light. Smaller hits use additive geometry. `Tests/MatchTest.lua` exercises each champion's Q, W, E and R, ranged projectiles, close hits, crowd control, jungle warnings and pool cleanup.

### Keeping lane fights readable

The eight-metre detector uses 16 small markers at its radius and three segmented rays. Each samples the ground independently on base ramps. Wards.lua reuses the parts across visible scans and retires them when visibility or the eight-second timer ends. WardsTest.lua checks the radius, rotation, clone count and retirement.

Q and R gather light until the existing release phase. The current action owns the wind-up so a cancellation hides the effect. Flourish draws the cast once. Arena and Match use Impact.contact for each spell victim so a wave cannot stack six full sword swipes. MatchTest.lua checks six-target contacts and interrupts for every kit. The tower lance still owns its own trail and lighting.

### Brockley / Night Shift

Use `hidden` for local caster visibility. `unseen` tracks whether the opposing team can see a unit, so it can be true on the player. Test Second Helpings and Sett Collapse outside enemy vision and again when dashing into sight. The trail should start before the landing. Keep world effects subject to local fog and camera bounds.

Run `Art/night_shift.py` in Blender with `Art/RosterMotion/Brockley.blend` as input to rebuild `Art/NightShift.blend`. The slowed study plays the approved R action against a target six metres away. The fracture starts at release, then the stones lift before the eruption at frame 86. The original concept is in `Art/Concepts/Brockley-VFX-01.png`.

`Art/impact.py` packs the same seven meshes and installs 59 scene objects. Check the soft dust, heat, point light and team warning in game. The cast aims up to eight metres away. `Arsenal.lua` determines the strike position, 4.25 metre radius and 0.55 second warning. Only its burst starts the eruption. `Tests/MatchTest.lua` checks interruption during wind-up, the radius boundary, damage, knock-up, healing cap and pool cleanup.

### Brockley / Sett Collapse

Run `Art/sett_collapse.py` on `Art/RosterMotion/Brockley.blend` to rebuild the slowed study in `Art/SettCollapse.blend`. The travel parent must carry both the armature and its meshes. The slide uses the skinned character’s lowest vertex to correct foot height while banking. `Art/roster_motion.py` applies that same pose pass to Brockley’s E during export. Only the preview parent supplies travel in Blender. In game, `Mobility.lua` owns the dash.

Run `Art/impact.py` to pack the vertex-painted banks, stones, landing lip and plume. Its scene installer binds the pools. The trail uses the dash field’s progress to reveal sections, with no landing burst on interruption. The seven-metre study shows the rigid debris in slow motion. Check soft dust, visibility, shorter casts and the 3.2 metre knock-up in the game. `Tests/MatchTest.lua` covers shortened travel, cancellation, damage, knock-up, passive priming and cleanup.

### Brockley / Second Helpings

Open `Art/SecondHelpings.blend` to review the slowed W pose, leaf folds and wind silhouettes. Rebuild it by running `Art/second_helpings.py` in Blender on `Art/RosterMotion/Brockley.blend`. The same script supplies the meshes to `Art/impact.py`. Repack with that script and use its install function for the scene objects. The game adds soft dust and breath using the particle material.

The initial gust stays at the cast location. The ground billows expand to five metres to show the reach of the immediate slow. Leaves and wind follow the caster using the regeneration timer from `Mobility.lua`. Each pulse ends at a heal, with fewer leaves on the second and third pulses. `Tests/MatchTest.lua` checks the radius, movement, visibility, healing and pool cleanup.

### Brockley / Sett Upon

Open `Art/SettUpon.blend` for the slowed Q study. To regenerate it run Blender with `Art/RosterMotion/Brockley.blend` as input and `Art/sett_upon.py` as the Python script. It saves a copy and writes the strip UVs and knuckle triangles to `Art/SettUpon.json`. The original concept is in `Art/Concepts/Brockley-VFX-01.png`. The transparent dry-brush stroke in `Assets/SettUpon.png` was generated for this project with ImageGen.

Run `Art/impact.py` to rebuild the packed effects and material. Its install function binds one set of claws under each badger hand in each roster slot. Keep the existing GUIDs. The tapered slash samples the dense centre of the brush with the opaque display material. The particle material applies a circular fade that hides the tips. BinlidMotion samples the left, right and left peaks at clip frames 10, 16 and 21, extending the final drive through playback frame 27. Impact draws two short scratches and one longer rake. Arsenal owns the single hit. MatchTest checks both hands and stun cancellation across the ten slots.


## High Street sound and combat feedback

World and Board keep the player and bot Footing meshes hidden. Targeting, movement and ability decals remain independent. MatchTest checks all ten champions.

The initial ElevenLabs bank contains four looping beds, 92 effect cues from 23 families of takes, 15 announcer lines and ten champion introductions. Art/ElevenLabs.json records generation identifiers and output paths. The shipped game needs no account. From the repository root, reimport the local originals with `python -B Projects/TNRF/Games/HighStreet/Art/soundscape.py Build/Eleven/full_audio.json --ffmpeg Build/Reel/ffmpeg.exe`. This requires NumPy and the local master batch with its original MP3 files. The batch uses cue names as keys and relative input filenames in file. The output manifest points to WAVs and is not the input batch.

Sound.lua handles score, battle percussion, river and foliage levels. High priority calls interrupt lower priority speech. Routine overlapping lines can be dropped. Local casts play even when hidden from opponents. Other actors must be visible and on camera for positional cues. Tests/SoundTest.lua covers priority, visibility, suspension and reconnect.

A spell pressed in the last 140 ms of an action can queue for validation on release. Hud.lua shows the queued spell, cast progress, cooldown recovery and recent health and mana changes. Bots sample visible movement and account for tower focus. Worker siege damage increases from 25 to 35 minutes. No clock forces a result. With HIGHSTREET_STEP=0.03333333333, Art/simulate.lua produced a 21m15s idle defeat and an unresolved attack-move match at 40m with 75 contested Baron samples. These scripted extremes do not establish typical human match length.


### Voice and impact mix

Art/soundscape.py processes the original mono voice takes with high-pass filtering, EQ, compression and a centred dry signal with stereo room reflections. The rooms table sets individual champion settings. Announcer calls share a longer hall, with extra space on welcome, pentakill and match results. SoundRefs.lua records playback and tail lengths. Sound.say can interrupt a fading tail without suppressing a new call. Compare the opening greeting with the selected champion at five seconds and check rapid kills with Tests/SoundTest.lua.

Use the full master batch when rebuilding. Layered cue recipes read the original source files listed in mixes. Passive.wav derives from TowerHit.wav and adds low frequencies under the champion strike on a third basic hit. The first Brockley Q jab fires on the first claw extension and the remaining two sounds share the release sample. The preview reels in Build/Eleven are offline comparisons, not packaged assets.

### Minion attack effects

Waves.lua owns the projectile clock. Impact.workerShot reads the same progress as damage resolution and renders a quarrel or mortar shell from the weapon to the moving target. The VolleyAura, VolleyWake and VolleyEmber pools use Radiance independently of Warder lights and champion spells. Melee tools leave a short contact streak. Structure attacks use the regular attack cycle with Match.siegeHit applying damage on contact. The first strike now includes windup and any travel time. The attack period and damage values are unchanged.

MatchTest checks both teams, moving targets and pool expiry. WavesTest checks structure health before and after projectile arrival. An isolated 1,150-frame Dev check at 1920x1080 on an RTX 5080 forced a siege wave in mid with accelerated simulation. Both colours of bolts, shells, sparks, wakes and flashes activated. Median frame time was 6.51 ms and p95 was 8.06 ms. This is a scripted check, not a human match timing sample.


### Champion callouts and combat mix

Each champion has one opening line plus Move, Fight, Ult, Back and Rise. Movement needs 1.25 seconds of running outside combat. Routine speech has a ten-second gap and event-specific repeat limits. Respawn and ultimate calls can bypass the gap but leave active speech alone. Announcer calls can interrupt champions. A channelled eight-second recall uses an individually stoppable AudioSource, with a separate arrival sound on completion. Test cancellation by moving during recall. The full local import batch includes the extra 50 recordings and both recall sources.

Visible action, local hits, spell casts and incoming damage sustain a four-second percussion window. SoundTest covers event selection, rate limits and channel cancellation. In an accelerated standalone Dev check with the camera on mid, the recall source and champion call both played, cancelling stopped the source, and the drum gain reached 0.202 at 23 simulated seconds.
