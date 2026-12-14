# Authoring TNRF

## Foregate

Use an empty book and release confirm immediately after selecting it. Preview Scenes/Foregate.rmscene directly to frame the camera independently. Edit the rail in Scripts/Lua/Foregate.lua in increasing seconds. The last mark matches the 105-second audio cue. Review at game resolution, especially the Severn reveal at 8 seconds, the cuts at 16, 41, 54, 67 and 80 seconds, the train at 29, the van at 62 and the window mullion at 102. The local room is staged just for this move. Keep its computer display aligned with the interactive one.

For an opening shot, supply the speaker separately to the shared text function. Keep dialogue short and check its line break against the background. The inlay uses Meridian.png and two independently animated type layers. Keep Title free of UiText. For library tests use temporary books and verify cancellation before testing removal.

## Windows playtest

Check the visible client area after the castle fly-through and again after entering the library. A valid colour sample in the GL front buffer and a successful scene load both occurred during the Windows black screen regression. Capture at native DPI and verify the foreground window belongs to the tested process. The display patch contains only TNRF.exe and can be extracted beside an older package's runtime to retain its game folder and books.

Package the release runtime as `TNRF.exe` beside `TNRF/TNRF.rmproject`, the release Shaders folder and the x64 Visual C++ runtime libraries. Keep a single executable in the ZIP. Extract to a clean directory with spaces and launch the executable without arguments from another working directory. Check `Logs/RetroModernRuntime.log` for the extracted shaders, successful asset import and `Title.rmscene`. Check that the title renders and responds to input. Running with `--project` alone misses direct launch failures.

## The Algorithm · Incognito District

One More Like This.glb uses the Road materials. Keep the badges separate from the large preview actors and the moving letter out of the reverse shot. Engagement and One Way Fare are original music. Counting You, For You Alone, Broken Lens, Sponsored, Mutual and Clocking Off are encounter cues. Check both the visual timing ring and the musical cue when changing the paired round.

## The Night Post · VPN Catacombs

The Night Post.glb uses Road materials. Keep mirror positions aligned with the six bases, and the receiver east of the last mirror. The seven ray segments use a visited set to stop a loop. Each letter travels down one of three belts. A white envelope marks real mail and crosses mark junk. On ice only the last grid cell of a slide collects postage. Verify that all three letters in each room can be reached at rest.

## The Royal Archives · Incognito District

The Last Return.glb contains the winged ledger, page props, carriages, gallery and revised reading room. The overhead ribs belong with the cinematic gallery to keep them out of the playing camera. Shelf centres and half widths in Incognito.lua correspond to the five carriage meshes. Verify the blue body against the shelves as well as Soggy. Check the last page with both characters as the active reader.

## Velvet Quay · Incognito District

Velvet Hour.glb adds the waving cat, porter, cabinet, fish, lights, water marks and two bridge layers using Road materials. Keep vPick and vHold parented to vCabinet. The two pink islands stay above water. Update the walk list and onGlass together when changing pier positions. The overhead camera needs the canal clear of floating lanterns. Review the cat, the porter and the sign with the letterbox visible.

## The Grand Blanquette · Blanquette Gardens

The Royal Five.glb uses the Road materials. Keep the two beds at x ±4, z −4.8. The sweep reaches each bed at z −4.31 and both curtain wings must follow the shelter width of 1.62 on either side of the centre. Keep the oak's front clear at the initials. Inspect the fall with the cinematic playing through and skipped. Check the retry view and re-entry from each book marker.

## The Sunken Clock · Blanquette Gardens

The Palm House.glb contains original meshes for the conservatory, dial, bridge, petals, trophies, pitcher and beam effects. It uses the existing Road materials. Keep the four stationary decks at radius 14 and the moving bridge pivot at the origin. Use the same briar centres in SunkenClock.lua for posing thorns and testing injury. First light and the sunspores are children of glass. Other models live under yPool. The Sunken Clock, The Quarter Hour, Seed Volley, Pollen Count, Closing Time and Saffron And Sun are original synthesised audio.

## The Seed Houses · Blanquette Gardens

The Seed Houses.glb contains the original gnome, stone children, boards, glasswork, plants and two plinth dials. It reuses Road materials. The original score Tuck Them In accompanies the cues Up You Go, Mind The Pots, Lights Out and Bell Speaks. Keep the model and the houses rows in Glasshouse.lua aligned. Two world units separate tile centres. Mark obstacles with #, starts with a and b, beds with A and B and the exit with @. Test the route in each direction before moving a pot.

## The Long Border · Blanquette Gardens

The Long Border.glb is an original model set using the existing Road materials. The fountain sprays, petal drift, gate, two lily groups and the ornaments' eyes and chins have separate pivots under wPark. Keep the moving parts aligned with the two crossing centres (18, 7) and (20, -7), southern plinths (±18, 15) and northern rings (±8, -14) in Glasshouse.lua. FrontEnd supplies scene bindings. The Long Border, Portland Stone, Lily Steps and Back Before Tea are original synthesised audio.

## The Rent Court · Patterdale

The Rent Court.glb adds original sluice fittings, white water, rotating seals, biting bins, the fallen hat and lease. Keep the warning chevrons aligned with the spillway collision openings. The float and Marcel’s articulated mesh parts share the existing project models. Council Tax Blues accompanies the two surges. The Other End of the Call reprises Lantern Cut on the drained wharf. Both tracks and Croak, Rattle and Rebate are original synthesised recordings.

Check the view behind Josh on the spillway, water clearance beneath the deck, readability of the lower reticle and the pause in the reunion. Check natural playback and skip. Enter the court from both an ordinary fight and a reloaded 240 book.

## The Counterweight · Patterdale

The Counterweight.glb contains the original pump hall, lift, float, gears, soundings and tunnel using Road materials. Beneath the Tills, Going Down and Kick the Rudder are original synthesised recordings. The scan reuses Lantern Cut’s depth sounder. The 7 by 7 basin has four metres between centres. Index from zero at the north-west corner, increasing east then south. Keep the red crosses aligned with LowWater.posts. The launch is 45, pumps are 15 and 33, and the north exit is 3. For layout changes, traverse every reachable stopping cell in all four directions. Verify a route to both pumps and back to the lock from each.

Check the electrical panels behind Josh at lift height, the two wheels against the water, the outer gears during the overhead pullback and the portcullis from the low tunnel camera. The submarine walls must be hidden on room exit.

## Night Stock · Mere Mart

Night Stock.glb contains original four-sided tins, scanner dial, gauges, fish, bubbles, produce and the lift impact. The set reuses Road materials. Lid Turn, Wrong Weight and Paid in Full are original synthesised cues. The rotation order in LowWater is measured in positive quarter turns from the front. Check the two stars under a crescent, three paw prints and number five at gameplay resolution. Preserve the distinction between the sun and moon. The front till and the shelf near the lift can block low shots. Keep the crash camera east of the shelf.

## Lantern Cut · Patterdale

Lantern Cut.glb contains the canal, three docks, the Volunteer and three original passenger models. Keep the deck extents, the three island centres, the searchlight and the map markers aligned with LanternCut.lua. The boat uses a rocking hull, world-space character transforms and a retractable gangway. Check boarding close-ups with other passengers present. The first-person cutaways hide the hull and seated passengers so the chimes and gauge stay visible. The chapel melody is also encoded by position and the number of marks on each bell.

## The Number 23 · Patterdale

The Number 23.glb contains an original glazed kiosk, handset, upper deck, animated release drums, luggage, flood and street. The camera switches between exterior and interior with separate roof and end sections. The flooded return turns the camera to face aft. Inspect the floor for depth conflicts and confirm both the button prompts and the three diamonds on each completed drum remain readable. Test escaping with the left stick as well as WASD. The two original synthesized tracks share the two-note stop bell.

## Larkspur Downs · Prologue

Before Dawn.glb contains the attic and valley. Reuse the Road materials for the hills, bridge and river. Keep collision heights in Larkspur.ground aligned with both meadow meshes. The sky and sun follow the player, the mountains and towers stay fixed. Check the hilltop silhouette, letter close-up, pin dial and postbox from their actual moving cameras.

Use a fresh book for the full sequence. Test both crossings, intentionally miss a board, leave and restore on either bank and clear the nests out of order. Recheck the desk callback after the final encounter. The opening uses synthesized sounds and subtitles.

## The Seventh Voice · Finale

Keep the clock’s arch separate from the flooded hall so the camera can cross it. Review the switch from stone to server racks from either side of the eye. On the lane shot keep George clear of the two lines of dialogue. The packets and the reply share one sequence. Confirm that text, coloured rings and pipe counts make the notes legible without audio. Watch the whole final pullback through the monitor and check all six epilogues, including a second launch directly into the credits.

## The Mountain of Eternal Delays · Chapter VI

Check the porter from both ends of the counter. The keyboard must be visible when he lifts it. At the top of either ramp the player needs to be able to reach the other beetle and build from above. Verify the faded road markers against the alternate layout. Keep warning rings clear under both fists. Test the extra redesign line before stepping onto Finish.

## The Quiet Place · Chapter V

Review the entire pullback from the monastery to the ferry landing. Keep the moon ridge clear of the camera. The three pipes each have a note, a colour and a count of lights. Keep these in step with their lanterns. Check the west reed bed with the boat turned away from shore. Test both approaches to the walk. Missing the gap while walking should return Fin only to the previous light. In the last court the words move across the ground. Check their readability and the low cup against the floor.

## Nightfall · Opening

Edit menu shots in Title, the room in Marcel and the morning road in Larkspur. Keep the book and crash flares opaque across the load. Check natural and skipped shots, then resume both lobby steps. Test the bottom status strip and both buttons using a pointer at 16∶9 and in a letterboxed Game View. Check that moving the mouse without a button turns the camera on the road, C recentres it, and the map and pause menu release capture. Check the return trip to all three books.

## Tide Gardens · Chapter V

Keep the 9 × 7 maps and rock positions in Tide Gardens.glb aligned. The south entrance is cell 58 and the north gate is 4 in row-major order from zero. Use exactly one each of 1, 2 and 3 for pearls, # for rocks, + for lotuses and dots for water. Test a route from every traversable cell. Check that the lowest row clears the controls, including in narrow windows. Always read editor saves as UTF-8. Preserve all unrelated values when adding camera references.

## Paper Harbour · Chapter V

Keep the middle of each tabletop clear in the overhead camera. Inspect both thanks shots at the start of the turn and the release against the moon. Each bowl value must occur twice. Drum patterns have eight beats and at least one strike. Each five-note path starts and ends in the middle column and must stay within two columns of centre. Use 1 for left, 2 for straight and 3 for right.

## Court of Appeal · Chapter IV

Court of Appeal.glb uses original geometry with the Road materials. It shares the King's trophy, captains, scoreboard, party and mouse meshes with earlier scenes by GUID. Keep the display score above the throne, the four vote bells clear of the centre ring and both bottom rows above the captions during tactical play. Blue and Red own opposite stands. Golden Goal, Level Terms, The Last Bell and Hand In Hand are original music. Buzzer, Away End and Equaliser are original effects.

After any board change, check the shortest solution from reset and update the optional hint. Test a blocked move, undo, reset and both goals arriving together. Check the trigger against the visible flag delivery ring. Keep George's hand and the fragment below the heading in the final shot.

## The Bronze Catacombs · Chapter IV

The Bronze Catacombs.glb uses original geometry and the Road materials. The discs are 9.28 metres apart and each half bridge reaches the halfway point. Keep the keeper on the upper north-west station and leave both outer captains accessible before the clock opens. Preserve the two rear chains on the lift so George remains visible. Watch Beneath and First Draw are original scores. Vault Ratchet and Old Oath are original cues.

## The toll twins · Chapter IV

The Toll Twins.glb is original and uses the Road materials. The board has seven columns and six rows with centre spacing 2.35. Each map includes a tested route for optional hints. Keep the letter sequence in sync with the layout. Check the wheel against Pip's hat and keep each name readable against the location lettering. Bramley Fair, Moon on the Water and Pinch Point are original scores. Windfall, Into the Drink, Toll Paid, Castanets and Riptide are original cues.

## Extra time · Chapter IV

Extra Time.glb uses original models and Road materials. The official has separate flags, eyes, boots and whistle. Keep both goal circles above the caption area and the closing three-shot in front of the tower posts. Extra Time and Mind The Linesman are original scores. Offside, The Penalty, Two Nil, Watch It and Full Time are original cues. Keep the text warning before each turn so the crossing works with sound off.

## Bell Falls · Chapter IV

Bell Falls.glb contains original couriers, river, bridge network, towers, trees and instruments using Road materials. Keep the outer canopy clear of the two bell landings. Preserve 9 units between columns and 8 between rows. Each conductor position is 3.19 units from the next. No Mans Choir and The Count In are original scores. West Bell, East Bell, Double Time, A Third Voice and Off By One provide the cues. The slow count takes 1.464 seconds per step and the fast count 0.732. Keep the next diamond separate from the gate ornaments.

## The Rift · Chapter IV

Keep the three world-space lane centres at X -9, 0 and 9. The two formations approach in opposite orders. Test an unattended tower, a transfer while the other side is still advancing and a close mouse strike. Check the bridge edges and crab clearances from the walking and overhead cameras. The tree group and arch are disabled for the King's court to avoid obscuring the outer circles. Watch the full vote and the King shrinking, then repeat with skips. Keep the three crown pieces at the same scale.

## Incognito · Chapter III

Check the mirrored bridge and seals from the player's camera and the sliding rooms from above. Run the Cold Store with discrete taps, including a reset and a reload in the second room. Test a bad recommendation before deliberately repeating the same choice at the correct station. Check the market at three fragments for headroom on the pilot and Mr Dibble and visibility of the gondola.

## Blanquette Gardens · Chapter II

Keep the two maze wall lists in sync with the box hedges in Glasshouse.glb. Leave at least one metre of clear walking space after allowing for Fin's radius. The mowers travel along the centre cut and two side lanes. Inspect the overhead views with the canopy hidden. Frame both runner-bean beds along Z 13. Follow the light from the west edge to the north rose. Test with a single planted bed and with a partially aligned light path. The independent Marcel at the sundial reuses the existing traveller meshes.

## Clockwater

In Clockwater.glb the mill and clock face the south bank. Keep the two clock hands, eight buoys, driftwood and ferry grouped under the reach root. Place the buoys ten units apart along the river. The two boat positions are at Z 42 and −42. The horn follows the opening aerial and returns in the cut to the bus. The wharf shot uses the guest under the independent traveller root so the town can disappear before the close-up.

## Low Water · Chapter I

Keep the named groups in Low Water.glb and the bindings in FrontEnd paired. The estate is a grid of nine landings. Centres use X at −12, 0 and 12 and Z at 14, 2 and −10. Adjust the bounds in LowWater alongside geometry. The store has four directional discs and a separate starter. The pumping station indexes cells from the southwest corner, increasing east then north. Each quarter turn changes both visible elbows and connectivity. Keep the water front and piston hazards on one clock for deterministic retries.

Inspect low and high water from the map, watch both bell shots, check the optional passenger rescue, try leaving each room and verify the fragment shot clears the buses. Inspect music transitions with a stereo mix. The in-engine review capture uses fixed 20 Hz input for repeatability. This does not set the game's frame rate.

## Playable prototype · 14 December 2026

Keep Journey.lua and FrontEnd.lua in Scripts/Lua. The Script component on the director maps actor, camera, light and stage roles to GUIDs. Highcastle Dawn.glb supplies six playable looks, an attendant and joint meshes. Player shoulders and hips use local pivots. Preserve matching names on reimport. See the [asset notes](../../../Projects/TNRF/README.md) for CC0 sources.

Confirm an empty book and let the 21-second incident finish. Compare with skipping directly to the road. Check the traveller close-up and that the camera clears the lanterns. Test the locked book, a mid-chapter restart, each defeat and retry, the final call and returning to a different book. The controls and speech cues are provisional.

## Earlier design record

[Design](Design.md) · [Technical boundaries](Architecture.md) · [Delivery plan](Plan.md)

## Current editor workflow

1. Open [TNRF.rmproject](../../../Projects/TNRF/TNRF.rmproject) to edit the title vista. For a gameplay area, sketch the route from spawn to objective and mark sight lines, safe ground, return path and collision. Use shapes and paths to test distance before dressing. Check the Game View at target resolution.
2. Place licensed sources under Assets by type. Open or refresh in editor. Inspect import problems and commit source, dependencies and .meta together. Preserve sub-asset names and keys. Keep world data under Assets/World. Record source, author, rights, modifications, temporary status and replacement owner alongside the production notes. No production assets supplied with this scaffold.
3. Use Create > Player for controller tests. Keep one active lead and primary camera. Use a solid collider for a talk target, an Interactable on it or an ancestor and a Script on the receiving object. Place trigger volumes separately. Use Create > UI for scene canvases. Inspect focus and clicks with and without mouse capture.
4. Use one ScriptComponent per object. Paths point into Scripts/Lua. Keep shared modules there too. See [Door](../../../Projects/Showcase/Scripts/Lua/Door.lua), [HUD](../../../Projects/Showcase/Scripts/Lua/Hud.lua), [puzzle](../../../Projects/Showcase/Scripts/Lua/BellPuzzle.lua) and [bindings](../../Scripting/API/README.md). Use registered properties and onInteract, onFocus, onClick or physics callbacks. The VM lacks ordinary file access.
5. For generated changes, load the latest scene through the registry, edit only identified objects, preserve parent-before-child order and GUIDs, write to a staging file and review the diff. Reject unexpected changes to manual objects or unknown fields. Reopen, inspect hierarchy, save, reload and Play. Never regenerate Main wholesale over editor changes.

## Proposed records · unavailable until reviewed

Start with versioned, data-only Lua tables returned by modules under Scripts/Lua/Content. Use the existing require path and sandbox. Forbid callbacks, computed dependencies, side effects and arbitrary event code in records. Use a format name, integer version, stable ID and data per record. Explicitly enumerate modules in a project catalogue. Keep bindings from role to scene GUID in one area record. Asset references resolve to .meta GUIDs. Use readable IDs for story facts. A file rename changes its catalogue entry, never a save key. Reject unsupported versions. If structured editor inspection later warrants JSON, migrate through Serialization after approval.

### Worked example — the collection day crossing

The following is an authoring sheet, not executable syntax. Each row describes one record or part of one.

| Record | Authoring example | Check |
|---|---|---|
| Area and actors | patterdale.pump binds inlet, service ledge, boss door, Josh, caretaker, float and two handle GUIDs. The caretaker polishes a submerged letterbox and stops to talk. | Every role resolves once. Arrival and retry points stay above both water levels. |
| Dialogue | caretaker.first if crossing.open is false. Caretaker asks "Have they been?" Josh asks "Who?" Hold on six bins drifting by. "They've missed ours." On return the caretaker checks an empty patch of water. | Give each page a speaker, vocal cue, optional gesture, next ID or end. Priority order plus an unconditional fallback. Choices have reachable exits. |
| Quest | pump.access moves from found to crossed when the far latch opens. This sets crossing.open and unlocks the boss door. No dialogue prerequisite. | Repeated latch use has no extra effect. Restoring crossed opens the shortcut even if the float resets. |
| Equipment and items | Give Josh scanner on handoff. Its normal swing shares Marcel's attack input. Use its special at striped fixtures. fragment.patterdale is a unique key item owned by the party. | Reject use by the wrong lead. Never consume the only means of escape. |
| Puzzle | At low water align the tethered bin beneath the landing. Raise it to form a step. Mistakes drain back via a handle reachable from either bank. | Test every level and player side. Rescue falls to the latest dry ledge. Use discrete scripted positions before simulating buoyancy. |
| Enemy | A trolley rattles, points its front wheel, charges a straight line and stalls at a kerb. | Give an escape lane, visible cue and punish window. Reset at boundary. |
| Boss | Encounter declares entry, arena, intro, phase conditions, actions, music, retry, defeat and reward. Landlord-specific Lua chooses lunges and stranded recovery. | Each phase telegraphs danger. Resolve defeat once even on skip. A retry restores the dry entry, never the whole route. |
| UI and sound | Mark the scanned fixture with both stripes and a two-note answer. Display the fragment in the six-slot strip. Fade pump ambience below the boss downbeat. | Map cue IDs to sound GUID, bus, spatial source, gain and lifetime. Test silent play and audio-only recognition. |

### Directing a sequence

Use named beats in order. Each has a duration in integer milliseconds and an ordered list of cues with offset, duration, target, operation and parameters. Offsets are local to the beat. Parallel actions share time. Sequential actions follow earlier intervals or start a new beat. Hard cuts have zero duration. Use one director and one clock for the sequence.

| Beat | Local time | Picture, sound and intent |
|---|---|---|
| last_warning · 1,600 ms | 0–1,200 | Creep from Marcel's hand to the frozen pointer. Let a friend begin laughing off-screen. |
| same | 900 and 1,450 | Loop one syllable across the camera move. Break the room into authored pieces, then cut to black. |
| field · 4,800 ms | 0 and 450 | Kill the loop. Bring in wind before the fade from black. Track from the grass to Marcel's shoulder. |
| same | 2,600–4,800 | Reveal the castle on the first full phrase. Settle without shake. |
| reaction · 700 ms | 0 then 700 | Cut to Marcel, wait in silence, open his line from [the prologue](Design.md) and wait for advance. |
| title · 2,400 ms | 0–2,400 | Return to the path heading. Show the title, fade the letters, hand back the camera. |

- Fire time zero once on entry, then process all crossed cues in (previous, current] ordered by time and list index. Sample motion from endpoints, using linear or eased position, shortest-path quaternion rotation and explicit FOV units. Finish intervals before the next writer starts. Reject competing writes to a channel. Layer shake additively and clear it on exit.
- Cap advancement at a wait. Execute preceding cues, freeze sequence time and continue text reveal and input on the UI clock. Resume on a fresh event, discard blocked elapsed time and allow skip during waits. Define timeout or failure exits for external waits. Pause freezes both clocks. Prevent cycles of instantaneous beats.
- Start with cuts, pose, move, look target, audio, text, visibility, fade, bars and named gameplay requests. Add tracking, clip blends, lighting and effects when a shot needs them. Validate operation, parameters, target capabilities and duration. Queue a first-frame source cue until AudioWorld has registered it.
- Preflight all bindings and capture current owners. Presentation cues may change temporary poses, objects and mix. Durable effects belong in a single named outcome. Natural completion and skip cancel pending work, stop temporary sounds, remove overlays, apply the same idempotent outcome and restore the selected owner. On failure before commit restore entry state. On scene unload invalidate outstanding callbacks.
- **Opening outcome.** Marcel at field.start facing castle, title seen, exploration camera, normal input, no letterbox or line, field theme playing once. **Boss outcome.** Landlord absent, first fragment granted, return open and post-fight checkpoint active. Never fast-forward by firing every missed audio or reward cue.
- Preview in a disposable Play copy with a beat/cue trace, pause, step and restart from a known checkpoint. Reconstruct poses with persistent writes muted when seeking. Test skip immediately before, on and after every cue, during dialogue and twice in succession. Compare canonical session, actors, active objects, camera, input owner, audio and UI against uninterrupted completion.

## Opening materials

Use the [Kingdom surface list](../../../Projects/TNRF/README.md#kingdom-surfaces) when replacing a texture. Large surfaces in Kingdom Moonlight.glb are subdivided to limit affine texture drift. The 40 px slate and 80 px ashlar tiles reduce distant shimmer with nearest sampling. Check the river approach, stationary title, window crossing and moving covers before changing tile scale.

The bake samples 16 hemisphere rays up to 2.2 m per shaded vertex against the static geometry of each set. Preserve COLOR_0 when exporting. Recheck contact shadows if props move. The water uses a baked moon path with separately moving water and glint meshes. FrontEnd.lua drives the lantern and hearth. The chamber appears after 56% of the 3.6 s trip, while the closed window still covers the view. The casements start opening at 57.5%. Keep these cues reversible.

The lit opening on an RTX 5080 in the hidden Release editor probe measured 1.73 ms median and 3.07 ms at the 99th percentile. After 200 warm-up frames, 11 of 7,000 exceeded 4.17 ms. This measures the scripted run with uncapped presentation. Visible editor performance still depends on the display and workload.

## Validation to build with the first records

Use the same loaders in development and Catch2. Report file, record ID, field, bad value and repair hint. Fail the slice check on missing sidecars, stale GUIDs, duplicate IDs, invalid role components, entry points inside blocked geometry, unknown conditions, inaccessible branches, dangling choices, cue conflicts, invalid rewards or missing destination spawns. Traverse the finite quest states from a fresh save and each checkpoint. Check prerequisites, reachable ending, guaranteed retry and a return route. Include failing fixtures such as a latch behind its own gate and a wait whose signal cannot fire. Geometry, timing, humour and readability still need actual play.
