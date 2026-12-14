# TNRF: Soggy's Tits of Time

**Playable prototype · The scattered kingdom**

For the portable Windows ZIP, extract everything and run **TNRF.exe**. Keep the executable beside the TNRF and Shaders folders. Older packages start with **Play TNRF.cmd**. If the screen stays black, check `Logs/RetroModernRuntime.log` in the extracted folder for the graphics driver, asset import and title scene messages.

Open [TNRF.rmproject](TNRF.rmproject) from the RetroModern editor welcome screen, then press Play. To run the standalone build from the repository root after building the Debug preset, use:

```powershell
.\Build\windows-debug\Runtime\RetroModernRuntime.exe --project .\Projects\TNRF\TNRF.rmproject
```

[Title.rmscene](Scenes/Title.rmscene) holds the studio ident, title and library. New books travel through [Foregate](Scenes/Foregate.rmscene), then Marcel and Larkspur. The one-line studio ident splits open onto a storm. The camera crosses the river and the clockwork title arrives by 15 seconds. Click or press Enter, Space, controller A or Start to skip. Confirm again on START to fly through the casement. Use Left or Right to choose a book, then Enter or A to open it. Click a book directly with the mouse. BACK, Backspace or B closes the book, then returns to the title. In the editor, click the Game View for keyboard focus.

After building windows-release, double-click [Play TNRF.cmd](Play%20TNRF.cmd). Confirm again once a book opens to start or continue. Choose an empty book and let the miniature fly towards the camera. Last Bus Home runs for 105 seconds. Enter, Space or controller A during the page flight or street sequence goes directly to the computer. Existing books keep their progress.

To erase a book, open it and click the raised DELETE seal. Wait for SURE? and click it again. With keys or a controller press Down then Enter or A, wait, and repeat Down then Enter or A. Confirmation defaults to BACK. Backspace or B cancels. Deletion is permanent.

The window title shows FPS over a rolling series of half-second intervals. CPU and GPU milliseconds refer to renderer work. Surface transfer, window presentation and game updates also affect the actual frame rate. Intro shots can still be skipped with Enter or A.

At the computer choose Invite everyone, then Start playtest. Click the monitor or press Enter or A for each step. Older link-test saves now resume here. Let the call play through the crash and into Marcel's first morning.

In the Downs, move the mouse freely or use the right stick to look around. J and L turn the camera, C centres it and Tab opens the map. In the editor, first click the Game View.

Follow the birdsong downhill. Use E or A to free Pipit. Collect both Royal Post seals before crossing the beck, in either order.

- Head west to Air Mail. Confirm to launch, steer left and right, and hold up to climb or down to dive. Release the controls to hold your line. A miss repeats just that hoop.
- Head east to the bells. Listen to each phrase, then repeat it using arrows, WASD or the D-pad. E or A repeats the phrase. Each bell has a direction initial. You can also read the directions as they play.

The first seal saves. Once you have both, wind the mill or board the ferry. In Highcastle, walk towards the traveller on the road. After the trolley, walk forward to explore the market or confirm to continue.

| Action | Keyboard | Controller |
| --- | --- | --- |
| Move | WASD or arrows | Left stick or D-pad |
| Talk or use | E or Enter | X or A |
| Strike | Space | A |
| Roll | Left Shift | B |
| Lock on | Tab | LB |
| Chapter ability | Q | Y |
| Pause | P | Start |
| Leave from pause | Backspace | B |

In Paper Harbour, walk to either keeper and nod with E or A. Move between bowls and open matching pairs by sound or dot count. Shift or B closes a lid. At the tea table tap E or A on gold beats and wait through dashes. Missed beats repeat. Take both lights north. Follow the crane with separate taps left, forward or right. E or A gives the next note. Tab or LB repeats the remaining steps.

At the north landing, tap a direction to ride the current. Rocks, pink lotuses and the north gate stop the boat. Pass through all three pearls, then reach the gold ring. Shift or B undoes one stroke. E or A calls the carp for a hint. Each garden saves separately.

Each of the three books saves separately. Completing a puzzle checkpoints the route to the guardian. A new chapter replaces that checkpoint. A completed book opens the credits. The temporary market bonus and partial damage reset on reload. Damaged or unknown records stay locked. See [save locations](../../Documentation/Scripting/API/Save.md) before moving the project.

The short route covers Castle Road, six distinct chapters, the vault under Highcastle, the Developer and festival epilogues. Full dungeons, bespoke animation, encounter variety, extended dialogue and balance passes are outstanding. Speech sounds are temporary synthesised cues.

## Larkspur Downs and the six roads

### Last Bus Home

Foregate.rmscene uses original geometry, extruded cast lettering on painted signs, light maps and a synthesised score created for this project. The street is a fictional arrangement inspired by Worcester. The third-floor set reuses the workspace and invitation artwork, the Brushed material and the existing Road Twill fabric. All six cast credits are supplied names. Full playable flat and character performances are pending.

### Nightfall

Night Shift.glb incorporates models from Kenney’s [Furniture Kit](https://opengameart.org/content/furniture-kit) and [Nature Kit](https://opengameart.org/content/nature-kit), both CC0. The room and road use rearranged, scaled and recoloured parts. The lobby and Royal interface artwork were made for TNRF. Alegreya Sans Medium and Bold are distributed under the SIL Open Font License in Assets/Fonts/OFL.txt.

### The Last Good Build

Midnight Opening.glb contains the new casement, oak entrance, library flames, terrace, desktop components, meadow plantings and post stations. Midnight Workspace and the three Session surfaces are original interface artwork. The opening reuses the Poly Haven CC0 maps listed under Kingdom surfaces for timber, brocade, foliage and the ripples on both rivers.

### Tide Gardens

Tide Gardens.glb contains the original carp, island and gate models and shares the lake materials. A Current of Gold is an original synthesized piece for the crossing.

### Paper Harbour

The original Paper Harbour.glb adds the two keepers, paper crane, lantern village, puzzle tables and ford for Chapter V. Folding Water, Ink Wash, Hundred Lights and the interactive bell and percussion cues were synthesized for this chapter.

### Larkspur Downs

Start a fresh book for the new opening. Hold J or L to turn the camera, or drag with the right mouse button. Tab or Y shows the valley from above. At the mill, press E or A each time the hand reaches the jewels. Alternatively, board the ferry and duck just before each red board. Missing either one sends you back to try again.

Free the nests in any order. Watch for the red circle. Step away or roll as the Burr lands. Hit the western one after its slam and whistle to bring the eastern one down. Call Pipit again at each empty nest. Take all three stamps to the red postbox, then follow the lamps uphill.

The attic, field and courier in `Before Dawn.glb` are original models using the existing Road materials. The new music and effects are synthesized. Dialogue is subtitled. The opening includes flashes and strong language.

## Clockwater

Follow Castle Road to the river. Edie has a letter and the pilot can explain the crossing. Walk up to the two clock hands and press E or A to turn them. Use J and L, right mouse drag or the shoulder buttons to look around. Tab or Y centres the view. Press E or A near the end of the pier to cast off. Steer with A and D, the arrows, D-pad or left stick. Ring five of eight bells to reach the pass. Miss the crossing and you can retry from the pier.

Clockwater.glb, Down Clockwater and Beyond the ridge are original geometry and synthesised audio. The buildings and banks reuse the surface materials credited below.

## The Number 23

Answer the red telephone on the pier. On the upper deck, walk forward and listen for the ferryman at the yellow stop bells. Select the release switches with Left and Right, then press E or A to turn a pair of drums. The rightmost switch turns the last and first drums together. Show three diamonds in each window.

When the camera swings round, forward runs towards the rear door. Dodge the cases using Left and Right. Watch the arrows in the water for the next case. Fit the handle at the door with E or A. The game saves when you board, when you solve the release and when you land.

The Number 23.glb and the sounds Request stop, Hold tight, Stop requested, Blind ratchet, Bow wave, Winding handle, Fog signal and Heron exchange are original. The meshes reuse Road materials.

## Patterdale Swamp

Choose an empty book to play the expanded first chapter. Existing solved Patterdale saves still load at the guardian. Follow Josh past the drowned buses, collect the scanner at the west end of the landing and work out how to ring the sluice bells. Look along the east jetty for a stranded passenger.

- Press Tab or LB in Heron Estate, Mere Mart or the pumping station for an overhead view.
- Use E or A by the wheels, barcodes and marked floor panels. The scanner can steer a stopped trolley. The pipes glow green where water can pass.
- Roll through the red wave. When the Landlord commits to a charge, use Q or Y on a live drain. Strike while he is stranded.

[LowWater.lua](Scripts/Lua/LowWater.lua) controls the chapter. Low Water.glb adds the local cast, bus stop, houses, shop, floodgates, pipework and pumping station. Meshes use the Road materials credited below. Windows above the water, Aisle after midnight and Overflow in six are original synthesised arrangements for this project. The chimes, mechanical cues, splash and steps were synthesised for this chapter.

### Lantern Cut

After ringing both bells, take the boat through the north sluice. Steer with WASD, arrows or the left stick. Hold Shift or RB to speed up. Tab or LB opens the chart. Press E or A on open water to stun electric tench or jam the searchlight near Records. Q or Y sends a pulse even near a landing.

Look for three flares and approach each from the south. At the chapel, echo the bells with A, W and D or left, up and right on the D-pad. At the wash house, press E or A as the pointer passes the middle of the gauge. At Records, get close enough to disable the light, then moor. Each rescue saves. If the boat sinks, you relaunch with everyone you saved. Once all three are aboard, sail around Records to the north shutter.

[LanternCut.lua](Scripts/Lua/LanternCut.lua) controls this stretch. Lantern Cut.glb, the music and effects are original. The environment and boat reuse Road materials.

### Night Stock

Start at the tea display by the west tills. Press E or the controller’s A button to inspect. Turn the tin with A and D or the D-pad. Scan the face matching Len’s clue with E or the controller’s A button. Escape or B puts the tin down. Each match saves your evidence. Use Tab or LB to find the next display. After the last charge, release the trolley from the starter between the tills.

### The Counterweight

Take the goods lift after the trolley clears the shutter. Tap a direction or flick the stick to glide until a piling or wall stops you. Press Tab or LB for an overhead view. Use E or the controller’s A button to scan possible stops. Stop on a coloured wheel and press the same button to prime it. Both pumps must be running to enter the north lock. Your book remembers the last pump you primed.

### The Rent Court

Follow the lit arrows through the spillway. On the wharf, wait on the green drain until the Landlord winds up, then flood it and strike while he’s stranded. Roll through the red ring.

At high water, tap left or right once per lane and scan the bill as it approaches with E or the controller’s A button. In the whirlpool, wait for each named symbol to enter the green ring. After the fight, collect the lease and go to the arch. The court is a checkpoint.

## Blanquette Gardens

After the first fragment, confirm at Highcastle to follow Fin A. In the Long Border wake either stone animal with E or A. Look away and it follows. Lead Hare around the western beds and Snail over the eastern channels. Use your spade at the gold circles on either bank to grow crossings. Stop on the matching northern ring and face away while your companion catches up. To start a trail again, use E or A beside the animal or its starting ring. Each homecoming saves. Tab or LB opens the plan.

Beyond the north gate, talk to Mr Dibble, find the two runner beans and use the outer lanes to reach the patio. Roll past the mowers. Tab or LB shows the layout of the lawns and the Palm House.

The plinths lead to Bell's seed houses. Face a stone and press E or A to push it towards the bed marked with its shape. Stones slide in the Slipway. Shift or B undoes the last push. Tab or LB asks Bell for a clue. Use the southern arrow to leave. Your book remembers which room you entered and which beans you earned. Reopening it resets any unfinished puzzle.

The Seed Houses.glb contains original models using Road materials. Tuck Them In, Up You Go, Mind The Pots, Lights Out and Bell Speaks are original synthesised audio.

The Long Border.glb uses original models and the credited Road materials. The Long Border, Portland Stone, Lily Steps and Back Before Tea are original synthesised audio.

Plant the beans at the golden beds with E or A. Once the roses part, find the source of the light and turn the stone smiles towards the next stone. In the Orangery, stand on the glowing silver rose and raise the spade with E or A when the beam appears. Each bean and each connected section of the light path saves automatically. A previously solved second chapter checkpoint takes you to the new boss.

Glasshouse.lua directs this chapter. Glasshouse.glb uses original meshes and the credited Road materials. The garden party, A step missing and The royal five are original synthesised scores. A very small crowd and Beanstalk are original synthesised cues.

### The Sunken Clock

Beyond the turning stones, press E or A on the centre of the clock to swing its minute hand. To the west, stand on the rose under the gold sun and press E or A while the seed is in flight. To the east, wait for the thorns to sink or roll through with Shift or B. Lift the saffron and plant it at the blue star. Return to the dial to turn the bridge north. Tab or LB shows the whole clock. Each wing saves separately.

SunkenClock.lua runs the encounter. The Palm House.glb contains original models with Road materials. The Sunken Clock, The Quarter Hour, Seed Volley, Pollen Count, Closing Time and Saffron And Sun are original synthesised audio.

### The Grand Blanquette

Lead each hand over a gold seal. Move away when the mark turns red. In the second movement, plant both beds with E or A and shelter on the near side of a hedge. In the last, roll through at least two rings in one set of three. After each movement, get to the silver rose and press E or A as the light reaches you. Each successful return earns a checkpoint.

RoyalFive.lua stages the fight and reunion. The Royal Five.glb uses original geometry with Road materials. A Dance In Five, Tomorrow's Tree, Masonry, Mind Your Fingers, No Shade, Last Dance, By Royal Decree and Cracked Ivory are original audio.

## Incognito

At False Faces, move left or right. Pick a mask with E or A and choose another to swap. Match the row to the five reflections. Escape or B drops a mask or leaves the cabinet. Touch the pink mirror and follow gold east for the key. Turn it on the pink rings with E or A. Watch the reflections to see where the next path will rise. A fall keeps your key until you leave the book.

Velvet Hour.glb uses original models with Road materials. The Usual Joe, All Aboard, Looking Glass and Shell Game are original synthesised audio.

Follow Soggy to Velvet Quay. Change at the mask stand and use the reflection to cross the canal. The archivist needs three seals filed in mirror order. Find both switches in the VPN Catacombs. In the Cold Store, tap a direction and release it between slides. E or A resets the current room. Reopening the book restarts that room from the entrance.

Beat The Algorithm and take the last ferry. Back in Highcastle, walk into town to meet the river pilot, Mr Dibble and a discreet gondola for sale.

Incognito.lua controls the district. Incognito.glb and Homecoming.glb use original geometry and the Road materials credited below. Velvet Quay, There is no record and Because you liked are original synthesised tracks. Signed in, Rejected, Special offer and Shelved are original sound cues.

### The Royal Archives

Pin the double with E or A on the blue book. Move to the pink seal to file the page. In the second aisle ring the bell near the middle rail first. In the third, Tab or LB swaps control. Each reader opens the other side by standing on a diamond. Get both readers onto the matching seals and file the last page. Each page saves separately.

The Last Return.glb contains original geometry with Road materials. Overdue, Silence Please, Rolling Stock, Borrowed Time and Strictly Reference are original synthesised audio.

### The Night Post

On each square, E or A changes bridges. Tab or LB shows the network. Turn mirrors in the west office until the beam hits the blue crystal. On the east line move behind the white envelope and stamp with E or A as it reaches the ring. Junk has a red cross. Escape or B leaves an office. Either office can be completed first.

In each Cold Store room stop on three letters before finishing in the pink ring. E or A returns the parcel to its start and keeps the letters. Reopening the book restarts the room.

NightPost.lua and Incognito.lua run the exchange. The Night Post.glb uses original models with Road materials. Signed For, Frost On The Envelope, All Eight Hands, Splitting Light, Cash On Delivery, Air Mail and Out Of Steam are original synthesised audio.

### The Algorithm

Stand by a symbol and press E or A twice to make the eye recommend it. Each broken lens saves your place.

1. Pick the ram. Aim the gold sight through the eye and step aside at the chime.
2. Pick the crab. Follow the lanes between blue rings and press E or A as each advert reaches you.
3. Pick the heart. Move with your double to light both hearts, then answer as the gold ring closes.

The theatre and ferry use the original One More Like This.glb with Road materials and the scores Engagement and One Way Fare.

## The Rift

Meet Blue at the arch and head for Bell Falls. Walk to a dotted circle one bridge ahead of a runner. Press E or A to call them over. Lead each runner through both of their notes and up to their bell. Either side can go first. Tab or LB shows the crossings. Roll past the snappers.

Meet at the gate between the bells. Press E or A to conduct. Move left for Blue, right for Red or stand in the middle for both. Stand in the lit circle when the ring closes. The turquoise diamond shows the next step. The second bar goes twice as fast. Miss a beat and you can repeat that bar. Each bell and the first bar are saved.

At the towers, move George to the lane you want to protect and press E or A. Blue stays on that lane until you move elsewhere and give another order. Get close and press E or A again to help with the chained mouse. Protect all three towers. If a tower falls, confirm to retry that wave.

BellFalls.lua and Bell Falls.glb use original geometry and Road materials. No Mans Choir, The Count In, West Bell, East Bell, Double Time, A Third Voice and Off By One are original recordings synthesised for this sequence.

When the Linesman arrives, follow the two cards. Stand in a threatened circle and press E or A to leave Blue there. Stand in the other circle when the cards land. Watch for the last switch.

During the rescue, stop moving when the Linesman turns. Lift a cage with E or A on green, then lead the runner down that outside bridge to the green ring. Either runner can go first. The game saves after the first rescue.

ExtraTime.lua and Extra Time.glb use original models and Road materials. Extra Time, Mind The Linesman, Offside, The Penalty, Two Nil, Watch It and Full Time were synthesised for the encounter.

Cross the river and speak to either toll crab. Tab or LB toggles the overhead view on the riverbank.

* West at the cider press, push apples onto the gold rings. You need room to stand behind each apple. When Pip charges, step aside after he locks on. Strike while he is dizzy.
* East at the pearl fishery, visit every float once and take the pearl last. Roll through Pearl's expanding wave, then get close and swing when the green ring appears.

On either puzzle board, Shift or B undoes a step. E or A resets the current board. Tab or LB toggles a suggested route. Each board and duel has its own checkpoint. Both seals open the central gate.

TollTwins.lua and The Toll Twins.glb use original geometry and Road materials. Bramley Fair, Moon on the Water, Pinch Point, Windfall, Into the Drink, Toll Paid, Castanets and Riptide were synthesised for these scenes.

### The Bronze Catacombs

Walk through the central gate after earning both seals. Stand in the centre of a disc and press E or A to turn every disc with the same symbol clockwise. Green arrows mark connected bridges. Tab or LB toggles the overhead map. Walk to the centre of a gold ring to wake the keeper, then reach the north-east gate. In the lower vault, wake both captains in either order and return to the clock in the north. The bridges reset and your book saves after each conversation.

Bronze.lua and The Bronze Catacombs.glb use original geometry and Road materials. Watch Beneath, First Draw, Vault Ratchet and Old Oath were written and synthesised for the vault.

### The Hardstuck King

1. Roll through the red wave. Reach the gold ring and return the jewel with E or A as the ring turns green. Return four jewels.
2. Steer Red and Blue together. A captain facing a tower or an edge stays put. Both must finish on gold at the same time. Shift or B undoes a move, E or A resets the board and Tab or LB shows a route from reset.
3. Ring the four bells with E or A. Leave the red lanes before the ground erupts. Collect the flag at midfield and carry it to the north ring.
4. Speak to the King before leaving with the others. The book saves before the reunion, then at the start of chapter five.

Crown.lua and Court of Appeal.glb use the original Rift and Catacombs cast and Road materials. Golden Goal, Level Terms, The Last Bell, Hand In Hand, Buzzer, Away End and Equaliser were synthesised for this sequence.

Rift.lua directs this chapter. The Rift.glb contains original geometry and uses the Road materials credited below. A thousand seasons, Hold the river and Vote rejected are original synthesised tracks. Foxtail, Fall in and Brass falls are original sound cues.

## The Quiet Place

Nod to the ferryman and follow his gaze. Strike the three sets of pipes with E or A. Watch the lights or listen for the pitch. Tab or LB plays the tune again. Take the punt from the end of the short jetty. Steer with WASD or the stick. Press E or A when a shrinking ripple reaches its lantern. Tab or LB gives a view from above.

Listen near the western reeds for a lost bird. You can call Pip with E or A and lead her to the north-east. Slow down if she falls behind. Reuniting the pair earns a feather that muffles footsteps on the monastery walk. Pen and Pip also visit Highcastle after the chapter.

Walk towards the lights in the gaps between bells. Stop when the spirits open their eyes. Nod at each light while the spirits sleep. In the court, avoid the words and listen in the pauses. Take a moment to see what the Overthinker has forgotten.

Stillwater.lua directs this chapter. Stillwater.glb uses original geometry and the Road materials credited below. Before the lake wakes, Breath between reeds and Another question are original synthesised scores. The three reeds, bell, footsteps, oar, birds and confirmation cues were synthesised for the chapter.

## The Mountain of Eternal Delays

See the porter in Early Access Village. Use E or controller A to complete either ramp and strike the bugs with the mechanical keyboard. Get both keys and take the lift in the middle.

In the temple, Tab or LB toggles the overhead view. Press E or A on a platform to exchange blue and gold roads. Collect all three disks, then head north to play the tape.

Stay outside each red circle until the fist lands. Strike it before it rises. Roll through the pulses and clear the remaining parts. Step up to a key and press E or A to choose.

EternalDelays.lua directs the chapter. Eternal Delays.glb uses original geometry and the Road materials credited below. The four original synthesised tracks are One last ridge, The other edition, Release candidate and A finished thing.

## The Seventh Voice

Turn the clock with E or controller A. Josh can scan the water. Fin A can turn the prisms. Stand still while the red eye is watching Soggy. Walk into the middle of the far door and disconnect.

George must line up with a lane and raise a barrier before the packet reaches him. Listen to those four lanes again with Fin B. Approach the pipes and play them back in order. Tab or LB repeats the prompt. Approach the computer to enter the call as Marcel.

All six friends take a turn against the Developer. Follow the action shown on screen. A defeat lets you retry the current turn. Leaving for the library restarts the encounter. Reopen a completed book to watch the festival again.

SeventhVoice.lua directs the finale. The Seventh Voice.glb combines original geometry, existing TNRF character meshes and the Road materials credited below. The seventh hour, Night shift, Last process, All on the line and the three call tones are original synthesised recordings.

## Adventure artwork

Highcastle Dawn.glb contains the travellers, articulated limbs, woodland road, desk details, guardian accessories and region dressing. The Six Roads.obj contains the underlying stages. Keep mesh names and sidecars together. The game uses filtered rendering and local fog from entry into the book until the library returns.

Road material textures use resized [Poly Haven CC0](https://polyhaven.com/license) diffuse maps.

- Bark uses [pine_bark](https://polyhaven.com/a/pine_bark)
- Bracken uses [forest_leaves_03](https://polyhaven.com/a/forest_leaves_03)
- Twill uses [denim_fabric](https://polyhaven.com/a/denim_fabric)
- Saddle uses [fabric_leather_02](https://polyhaven.com/a/fabric_leather_02)
- Downs uses [grass_ground](https://polyhaven.com/a/grass_ground)
- Cobbles uses [grassy_cobblestone](https://polyhaven.com/a/grassy_cobblestone)
- Lichen uses [mossy_cobblestone](https://polyhaven.com/a/mossy_cobblestone)
- Verge uses [grass_path_2](https://polyhaven.com/a/grass_path_2)

Earlier designs are archived separately in [Marcel's Desk](../Marcels-Desk.zip) and [Clockmaker's Loft](../Clockmakers-Loft.zip). Extract each into its own directory.

## Kingdom surfaces

Kingdom Moonlight.glb contains the lit versions of 30 mesh groups from the Keep, Valley and Library OBJ sets. It carries the new fir silhouettes, river highlights, subdivided masonry and baked shading in vertex colours. Edit the GLB for these groups and preserve its mesh names, colour attributes and sidecar. The remaining groups still use their OBJ files. Separate materials keep the studio, lettering and controls in their original colours.

The nine Kingdom JPEGs are game-sized versions of [Poly Haven CC0 assets](https://polyhaven.com/license). Sources are the 1K JPEG diffuse maps except for Damask.

| Texture | Source | Width | Use |
| --- | --- | --- | --- |
| Ashlar | [Castle Brick 01](https://polyhaven.com/a/castle_brick_01) | 80 | Towers, walls and bridge |
| Fieldstone | [Castle Wall Slates](https://polyhaven.com/a/castle_wall_slates) | 40 | Steps and dark masonry |
| Slate | [Roof Slates 02](https://polyhaven.com/a/roof_slates_02) | 40 | Spires and village roofs |
| Meadow | [Leafy Grass](https://polyhaven.com/a/leafy_grass) | 64 | Ground and firs |
| Rock | [Mossy Rock](https://polyhaven.com/a/mossy_rock) | 64 | Banks, columns and stretched river grain |
| Oak | [Oak Wood Planks](https://polyhaven.com/a/oak_wood_planks) | 128 | Timber, shelves and plinths |
| Hide | [Leather White](https://polyhaven.com/a/leather_white) | 128 | Library bindings |
| Brocade | [Quatrefoil Jacquard Fabric](https://polyhaven.com/a/quatrefoil_jacquard_fabric) | 128 | Hanging banners |
| Damask | [Quatrefoil Jacquard Fabric](https://polyhaven.com/a/quatrefoil_jacquard_fabric) | 128 | Displacement map used as a colour mask on the three file covers |

## Authoring 3D lettering

The title letters, file signs and controls use ordinary lit mesh objects. The source font determines the glyph shape. The mesh can sit inside the scene, cast shadows and move with its parent. To make another label, install Pillow for the authoring tool and use a font you have rights to use in the game.

```powershell
python Tools/make_text_mesh.py "PUMP ROOM" C:/Windows/Fonts/georgiab.ttf "Projects/TNRF/Assets/Models/Pump Room Lettering.obj" --resolution 48 --depth 0.18
```

Refresh the Asset Browser, drag in the OBJ and assign a material to the mesh. Set its transform like any other prop. Keep the imported sidecar with the OBJ. The game ships the mesh rather than the font. Use the normal UI text component for dynamic strings and readable controller hints.

The studio letters are extruded Arial Black. The crest, books and controls use Georgia Bold. The Kingdom OBJ sets collect original material groups for the valley, keep, storm, studio, regalia and library. The new studio jingle, field theme, thunder, rain and page turn were synthesised for this sequence. The chamber reuses Room Between Worlds. The earlier Eclipse Crest (built-in image generation) and Title Mark (Georgia) remain unused artwork.

1. [Game design and art direction](../../Documentation/Developer/TNRF/Design.md)
2. [Repository assessment, run loop and persistence](../../Documentation/Developer/TNRF/Architecture.md)
3. [Authoring guide and cinematic timing](../../Documentation/Developer/TNRF/Authoring.md)
4. [Review decisions, delivery order and acceptance tests](../../Documentation/Developer/TNRF/Plan.md)

In the editor, the Kingdom camera starts at the studio. Switch on The scattered kingdom or Chamber of Memories in the hierarchy to inspect either set. Stop Play before editing. The chamber looks down negative Z from (0, 9, -6). [FrontEnd.lua](Scripts/Lua/FrontEnd.lua) controls timing, selection, music, weather and visibility. Keep the direct children of Studio type in spelling order.
