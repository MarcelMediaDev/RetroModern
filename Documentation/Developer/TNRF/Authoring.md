# Authoring TNRF

## Geometry exports

The game uses optimised GLB exports. Keep the high-detail Blender sources. Preserve the original mesh names, imported IDs and per-vertex normals, colours and UVs. Large scenery meshes now include numbered sections. The original renderer owns the first section and each additional section is an identity-transform child with the same material. Move or toggle the parent as a unit. Update GLBs, corresponding metadata and every referencing scene together. Replacing a split model with the original GLB alone leaves missing subassets.

When comparing changes, replay the same camera path at 640 × 360, inspect close-ups and measure submitted triangles and draw calls together. The world geometry, text and props need different error limits. In particular, retain the floor inlays and narrow framing in Admissions. Avoid changing the shared topology of the walker poses.

## Opening scenes

Open any scene below to edit the location or check its saved camera in Game View before Play. Press Play to start on that scene's first cue. The editor restores its preview pose on Stop. Skip goes directly to Flat.

| Scene file | Film seconds | Saved view |
| --- | --- | --- |
| Heaven.rmscene | 0–116 | Lottery chamber, with the quotation hidden |
| Severn.rmscene | 116–126 | River and cathedral |
| Foregate.rmscene | 126–151 | Bus shelter and station |
| KingCharlesHouse.rmscene | 151–164 | Pub frontage |
| Blackpole.rmscene | 164–177 | Drive-through |
| DiglisBasin.rmscene | 177–190 | Narrowboat |
| JohnGregoryCourt.rmscene | 190–215 | Approach to the third floor |

Open Heaven in Play and review these elapsed times in PS1 Widescreen and smooth rendering. Start the clock with [Divine Audit](../../../Projects/TNRF/Assets/Audio/Divine%20Audit.wav). The quotation and dialogue use meshes. Keep the lettering legible at 640 × 360 with no subtitles or interface labels. The white panel handles the transition and flashes.

| Seconds | Check |
| --- | --- |
| 0 to 7 | Keep the quotation legible through the initial silence. The drum rattles at 5.4 s. |
| 7 to 23 | Follow the entrance into the hall. Match the red light to the relay click at 20.30 s. Keep the lottery machine clear of the gates. |
| 23 to 35.30 | The manager welcomes the audience. Watch the pearly gates swing away from the camera at 30.40 s. Let the wish land separately at 33.10 s. |
| 35.30 to 39.75 | On “Give it a spin!”, press **E** or **West** (Xbox X or PlayStation Square) for an extra burst from the crank. Compare with a hands-off run. |
| 40 to 44.10 | Watch six winning balls arrive between 40 and 41.25 s. Hold the reaction until the manager says “That’s odd.” at 44.10 s. |
| 44.10 to 57.10 | The staff realise the six winners are friends. Check the velvet folds as the curtains close from 49 to 51 s. |
| 57.10 to 69.50 | Bring the book into the shot. The manager asks for the first rule, then says “Read it again.” at 63.10 s. Leave 65.20 to 69.50 s quiet so the audience can read along. |
| 69.50 to 80.60 | The clerk reads “You cannot wish for more wishes…” and adds “for yourself.” at 72.20 s. Each friend could wish for extra wishes for the other. Give the manager time to offer to return the favour. |
| 80.60 to 85.60 | The clerk says “Draw it again!” The manager answers “We can’t. The result is binding.” |
| 85.60 to 93 | The office door bursts open and the portrait falls. Keep God out of sight. Follow the letter from 86.60 s. Let the decree fill the shot from 88 to 93 s. “No redraws. Misconduct voids the prize.” |
| 93 to 97.40 | The clerk asks “A loophole?” The manager replies “He wrote the book.” |
| 97.40 to 106.25 | Count six guardians. The manager gives the order “One guardian each. Find grounds for disqualification.” At 101.10 s the cyan courier asks “Before they get into Heaven?” The manager answers “Before they spot the loophole.” at 103.60 s. |
| 106.25 to 116 | Five guardians tuck in through the open gates, then spread out beyond the doors. The cyan courier stays behind and asks “Worcester? How do I get there?” at 107.80 s. Listen for the piano at 110 s. “Mind the step.” at 111.10 s precedes the launch at 113.40 s. |
| 116 to 126 | “Some time later in Worcester...” rises from the river. Check that the courier climbs clear of the letters and recedes towards the square cathedral tower until it disappears. |
| 126 to 133 | Check the A in A TNRF Studio Game against the lamp. Eight letters assemble into Starring from right to left and split around the approaching camera. |

Add 110 seconds to the Worcester rail marks in Worcester.lua and Courier.lua for elapsed playback time. The first visible rail mark is 6 at 116 seconds. Use the elapsed times above for Heaven. Keep the musical phrases and floating lettering together when retiming the draw.

Each flight key contains rail seconds and world X, Y and Z in metres. Keep the courier clear of all six nameplates. Check clearance for the wings as well as the centre. The courier must be below the bridge before reaching the near ironwork at Z = 5.905 m, and must dissolve outside the window. The camera follows after the last glints have gone.

Keep the five old foreground props inactive. The pub fascia matches the cinema lettering, the crown cuts to the arches and the downward tilt finds the water at Diglis.

The roof cap projects just over 4 cm beyond each long brick face. Resetting its scale and offset brings the two surfaces back into the same plane.

At 197 s inspect the dark brick behind the letting board. At 200 s check the floor between the bushes and the grilles. Keep the Sherriff Street Severn Ashlar top at local Y = 0.04 m. The overlapping Station Tar ends at Y = 0. In Worcester Locations.glb the southern end wall sits at local X = 16.80 m. The slabs stop at 16.68 m, inside the 29 cm wall. Preserve this setback on re-export or the two end faces will compete for depth. The opposite long wing also has a 12 cm setback.

For the residential shot check the doors at 192 s and the lettered pier on their right. From 207 s watch the lower pane of the narrower window. The camera crosses near 212.7 s. Test its clearance with the Worcester camera regression after moving any of the aperture, track or desk. Keep the building active until after the camera clears the two curtain stacks. The desk and small fixtures are separate meshes. The surrounding floor meshes share materials by level.

Use an empty book and release confirm immediately after selecting it. Preview the relevant location directly. Edit the rail in Scripts/Lua/Worcester.lua or the station move in StreetJourney.lua in increasing seconds. The last rail mark is 105, or 215 elapsed seconds. Review the Severn reveal at 118 seconds, the cuts at 126, 151, 164, 177 and 190 seconds, the train at 139, Blackpole at 172 and the last raindrops at 212. The local room is staged just for this move.

## Flat

Let the 6.3-second chapter reveal play or press Enter after the opening beat. Verify the camera settles on the window. Check the title at 16:9. The phone and monitor use a 1280 × 720 reference canvas.

Check the desk before replying. Only the ordinary messages should be there. Close it, switch chats on the phone and reply to the group. Sign for the delivery once. Check the courier on standing, then return to Postbox to verify the receipt. Use the kitchen route to the front door. Repeat with the other reply. Holding the device close button must leave the player in the flat until the button is released and held again.

## Preview and editing

Title, all seven opening scenes and Flat each save **PS1 Widescreen**. Check the packaged files themselves after extraction. For the entire route, expect 360 lines, 16:9, five bits per colour channel, dithering and zero affine mapping or vertex snap. To change an individual scene, stop Play, clear the selection, choose **Game preset** in the Inspector and save. **Inherit** restores the project default, currently PS1 Widescreen.

Keep the library labels on their 3D props. Check START, each book, BACK, DELETE and SURE? with a temporary save. The [playback checklist](Plan.md) covers the full return to the title. The white cover on return uses the title’s existing flare and restores its original tint before the next book flight.

Preserve asset GUIDs, sidecars and author edits. See [Worcester](Prologue/Worcester.md) for scale, camera framing and sources.

## Windows playtest

Check the visible client area after the castle fly-through and again after entering the library. A valid colour sample in the GL front buffer and a successful scene load both occurred during the Windows black screen regression. Capture at native DPI and verify the foreground window belongs to the tested process.

Package the release runtime as `TNRF.exe` beside `TNRF/TNRF.rmproject`, the release Shaders folder and the x64 Visual C++ runtime libraries. Keep a single executable in the ZIP. Extract to a clean directory with spaces and launch the executable without arguments from another working directory. Check `Logs/RetroModernRuntime.log` for the extracted shaders, successful asset import and `Title.rmscene`. Check that the title renders and responds to input. Running with `--project` alone misses direct launch failures.

### Marcel's desktop

The courier's last flash trips the PC 0.56 seconds into the reveal. Studio is lost, the tower lights go dark and the monitor shows No signal for 5.5 seconds after one second of backlit black, then sleeps with an amber LED. Press E or South at the tower to start it. From the chair look down at the corner of the case beneath the right end of the desk. Standing, look at the button on top. The monitor stays asleep for 1.6 seconds until the first picture, then shows its DisplayPort 1 badge for 2.6 seconds. From that picture use discrete signal changes. Expect a backlit blank panel for 0.28 seconds, firmware until 3.55 seconds with diagnostics and setup keys appearing at 1.35, another blank until Luma at four seconds, a spinner at 6.1 and no signal from 10.08 until the static lock screen at 11 seconds. Keep the swipe interactive. A click or Enter during startup skips to the lock screen. Click or drag upwards to lift it. Short drags spring back. Confirm again to sign in. Enter and controller South also work for both steps. A pending story reply goes straight to the inbox shortcut. Backspace steps away during startup. A shutdown, lock or restart only affects the fictional device. Shut down from Power or press the tower button while it runs. Shutting down shows for 2.4 seconds before the tower goes dark. After one second the monitor shows No signal for four seconds, then sleeps. Clicking a sleeping monitor or focusing it shows No signal again for four seconds. Only the tower button starts the PC. Desk power.glb holds the dark shells over the nine lit parts of the tower and the amber LED. Rebuild it with Tools/make_desk_power.py in Blender 5.2 after changing the desk gear in The Draw.glb. The screen light follows the panel at 0.7 of its brightness once the portrait has settled at 3.96 seconds. The update is optional. Press Enter after its first second to skip the joke. Settings and power are in the Start footer. Ctrl+I opens Settings, Ctrl+Q shows open apps, Ctrl+U opens Update. Outside Gander, Ctrl+T opens Task Manager and Ctrl+L locks. Ctrl+Shift+P opens Power. Use Up, Down and Enter to choose a power action. The monitor previews real app documents, including minimised windows. Keep the total within the existing markup and placement limits.

Highcastle.lua owns the playable Studio project. Select a brush and drag across the grid, or move the unique spawn and beacon by placing them again. Use the inspector to change gravity, jump, walk speed or the backdrop. Click Play. Move with A/D and jump with Space. Collect all pearls, avoid lava and touch the flag. Enter stops the test. While Studio has focus, Ctrl+N creates an empty level, Ctrl+S saves, Ctrl+O reverts and Ctrl+Z/Y undo and redo. Each drag is one history entry. Studio runs the editable level in Play mode. Save the project before ending the task or restarting.

Luma.lua handles power states and preferences. Settings, update status and the saved Highcastle scene use optional values in the existing web book. Older published snapshots are ignored. Direct scene previews have no save slot. Project strings contain a 24 × 12 board and four single-digit settings. Reject invalid sizes, tile values or duplicate or missing player and goal positions. The board and artwork are original game data. No OS commands, user code or native executables are run. Reboot delays use game time.

Gander uses its tab strip as the caption. Drag between the last tab and the window controls to move it. A double-click there toggles maximisation. Keep desktop tabs at a 192-pixel pitch including the gap, with 12 pixels of leading inset. NightWeb uses those values for drag reordering. The main browser gets the extra caption space. Standalone services and the phone keep their own viewports.

In File Explorer click a folder in the path to go there. Name and Type toggle ascending and descending order. Selection follows the item. The File menu and Notepad’s File and Edit menus reuse the same commands as their shortcuts. Escape dismisses a menu. Keep the document’s first line and click origin aligned at (15, 48) in client coordinates.

Double-click a desktop item, or select it and press Enter. Drag to move or swap icons. Right-click the desktop to arrange it or recover the initial layout. Click Search and type part of a file or app name. Drag a title bar to the top edge to maximise. Desktop archives open their related app directly. Screenshot files can supply the wallpaper.

DeskItems supplies the starting files and runs one background job. DeskDrive owns the shared directory tree. Keep IDs stable for saved items, shortcuts and tests. Each book uses its existing optional WEB1 fields for changed items, with up to 80 created entries and 24,000 characters across notes. Grid positions, draft buffers and clipboards last for this visit. Copies are independent. Duplicate names are disambiguated on transfer and rejected on manual rename. Original items in the bin remain recoverable after emptying. Restore folders that contain originals before emptying the bin.

In Files use the toolbar, right-click, or Ctrl+Shift+N for folders and Ctrl+N for text documents. F2 renames. Use Ctrl+X/C/V to move or copy. Drop a row on a folder or a quick access location. Ctrl+F filters a folder. Scroll or use Page Up and Page Down to change pages. Double-click a file or select it and press Enter. In the Recycle Bin this restores the selection. The same desktop is available inside Files and on the wallpaper.

Notepad is window 10. Ctrl+S saves, Ctrl+Shift+S saves a copy, Ctrl+O shows the enclosing folder and Ctrl+A selects the whole note. Use Ctrl+Z to toggle the last edit. Each note accepts 2,048 characters from the simulated keyboard. Save before leaving the chapter. Filenames and note text go through escaped template fields. Keep the file clipboard and text clipboard independent.

The luma-pc artwork consists of original vector shapes rasterised for the desktop. All names and actions stay inside the game. No user files, network requests or compiler processes are involved. Advance the desktop on game time while focused and account for elapsed time in Flat when away. Cold starts and Gander loads use timed RmlUi states. Each browser tab owns its pending load. The last 48 completed addresses skip the delay during the visit. Use Ctrl+R to force a fresh load. Keep these timings out of phone pages and standalone apps.

Task Manager uses window 9. Open it from the desktop, Settings, the tray or the taskbar context menu. Select a process and switch to it or end it. Up, Down, Enter and Delete operate on the selection. Tab switches between Processes and Performance. The app list uses the live window stack. The CPU, memory and disk values describe fictional hardware. TaskManager.lua keeps 60 samples at one-second intervals, with no host process access.

Loot Client is the ninth default pin and uses window 11. Its Play action launches League of Rejects in window 12, maximised on the monitor. Keep the handoff in Worktop.lua and the feature, Spotlight and reward data in Rejects.lua. The home page uses lr-home.html and rising.css. Keep the three sets of Spotlight entries linked to the feature table. The pass is a preview with fixed XP and no purchases. The new navigation art is original. The event wordmark pairs custom RISING outlines with the project's PT Serif Bold.

RejectsProfile.lua reads the skin IDs unlocked by RejectsLoot.lua. Keep these keys aligned with the champion IDs in Rejects.lua. RejectsEvents.lua handles Clash, notes and mode guides. RejectsSocial.lua handles simulated contacts and the daily reward. Check a purchase in Collection and verify that reopening the client resets the session.

The draft uses select2.css. Worktop minimises window 12 before opening window 13 for the simulated loading cards. Closing 13 suspends progress. Reconnect resumes the same picks and flipped cards. Return to Client ends the session once all ten players load. Keep TaskManager resource samples aligned with the Worktop window list.

Use modes.css and lobby.css for the queue cards, party banners and match prompt. Rejects.lua keeps the five positions unique when Marcel changes roles. The party continues filling while other client tabs are open.

Worktop.lua centres Start, Search, Task View and the app icons together. Keep its 44-pixel button spacing and 248-pixel Search allocation in sync with desktop.css, including borders and margins. Check both unpinned apps together and separately so the window animations still land on their icons. The desktop work area ends at y=672.

The camera establishes Marcel working in Studio until the trip. Signing in after a boot opens an empty desktop. The first boot after the trip keeps the authored browser tabs. A restart, shutdown or update replaces the PC state and retains the book and clock. Gander opens with a single home tab after restarting. Lock and unlock keep the same session. Save files before power actions because drafts and unsaved Studio edits disappear. The phone keeps its own session.

Use the centre icon group or Ctrl+Space for Start, Ctrl+M to show or restore the desktop, Ctrl+Tab to switch between the two most recently raised windows and Home to move keyboard focus between the taskbar and the current app. The weather tile switches forecasts between Worcester and Heaven. The clock opens notifications, Gander Mail and the call mute control. Step away is in Start. Backspace navigates back in a service, then minimises its window. Close discards that service's temporary state.

Y and SlopTube are windows 7 and 8. Keep window numbers separate from the visual order in Worktop. Use the owning window's prefix in NightWeb actions. Only the foreground document may own webscroll and the video texture. A restored service resumes its page at the top. Standalone services reuse site content with their own stack, temporary data and controls. Account state belongs to WebBook. External links use an existing matching Gander tab or open one within the five-tab limit. At capacity use the active tab with Back history.

Press Tab to raise or lower the phone. Tap the bottom bar, swipe up or press Home to return to the grid. A short drag springs back. Hold the bar and release or press Shift+Home for recent apps. Swipe horizontally or use the direction keys and confirm a card. Tap the signal or battery for Control Centre. Press L to lock and swipe up to unlock. Search opens local app search. The camera island opens search or the running stopwatch. Settings includes Reduce Motion.

PocketView uses the same icon anchors for input and motion. Keep Messages, Post, Files and Settings in the dock. Post reads the shared inbox and Files lists the three latest downloads. External links open installed services where available. Browser links stay in Gander. Keep the phone banner deadline separate from the web view’s dismissal flag. Strip IDs and actions from switcher previews so only the active document receives input.

The luma-*.png icons are original vector drawings rasterised for the two physical screens. The os-dawn.jpg and os-silk.jpg wallpapers are generated artwork. The handset references the same art folder as the desktop.

Edit Projects/TNRF/Interfaces/Desktop. The RML entry links the stylesheets. Desktop, window, taskbar elements, apps and sites are HTML fragments. Use {field} for escaped values and [[children]] only for assembled, trusted markup. DeskView.lua lists the templates loaded at startup. Use explicit child elements for text within flex containers. Put images under art and use paths relative to index.rml. Keep the entire Interfaces tree when packaging.

Files is a fictional catalogue. Select Pictures, Projects or Downloads with the pointer or Left and Right. Up and Down choose an entry. Enter applies the wallpaper or opens the associated app. Personalisation and muting last for the flat visit. The tray microphone controls the fictional call only.

## Chapter 1 local internet

Use the desktop browser or press Tab then Home on the phone and select Gander. Click an address to type a site, path or search words. Ctrl+L, Ctrl+T, Ctrl+W, Ctrl+D and Ctrl+H operate the address bar, tabs, bookmarks and history. End opens the directory. Use the wheel, Page Up/Down, the shoulder buttons or a vertical swipe on the handset. Navigate links with Up/Down and Enter. The PC tab strip supports dragging. Phone swipes navigate back and forward.

Register local site IDs, descriptions and search words in NightWeb. Use the shared link helpers for hit targets and keyboard order. Supply separate narrow and wide rules under Interfaces/Desktop and link the same sheets from both documents. Keep visible copy escaped. Fictional addresses, accounts and downloads stay inside the project. Store durable values on c.data, with amounts in pence. Keep transient forms per tab. Check normal and empty states, long names, controller reveal, scrolled taps, repeat actions, failed payment and phone-to-PC handoff.

Gander uses the local RmlUi documents. Keep the 1280 × 576 page viewport on the PC and 390 × 638 on the phone. DeskView loads the browser, directory and Wire HTML fragments. Site modules also compose RML directly. Preserve the address order at the top of NightWeb for shortcuts. Index new public pages in NightSearch or the site’s index function. Avoid putting account messages, puzzle answers or payment data in search results.

Rightmoan stores its listings in ShopHomes.lua. Preserve the ordinal IDs for saved homes, viewing times, links and search results. Existing bookings without a time use 09.00. Test the same slot on two properties and cancel before rebooking. Compare at least two saved homes on the other device. The rm-local.jpg and rm-homes.jpg sheets contain generated illustrations, including a fictional Worcester skyline, adverts and properties. The neighbourhood photographs retain the shared Wire credits. No deposits or mortgages move money.

Crumbs Club uses ShopBakery.lua, the Crumbs Club section of shop.css and the generated cc-club.jpg and cc-range.jpg sheets. The staff, bakery history and products are fictional. NetShop forwards ticks to the Dunk Test. The lift window runs from 1.8 seconds up to 2.4 seconds, with one bonus stamp per book. Test full cards, repeat wins and a pending parcel before dispatch. Keep the original membership, quiz and reward keys and the numbered tasting notes stable.

Y keeps the chatter.local address and the fourth Gander tile. Chatter.lua renders the public feed through NetPress and press.css. Append fictional authors and posts in PressDesk.lua. Keep their numeric IDs stable for profiles, bookmarks, Community Notes and incoming links. Add a corresponding quote in Chatter.lua for each post. The generated y-people.jpg portraits and y-news.jpg satirical photographs use a 3 by 3 and 2 by 2 grid respectively. The original y-glyph.png icons occupy a 5 by 4 grid. Test the CEO poll, note ratings, mute and bookmarks across devices. Premium is a preview with no charge. Marcel and his friends have no public accounts or posting controls here.

For the paper, append numbered stories to WireStories. Keep existing numbers stable for bookmarks, votes and downloads. Check both Wire.lateEdition and the pocket front page after changes to shared story components. The desktop headline rail, billboard, masthead and the handset feed intentionally differ. Keep the [photograph credits](WirePhotos.md), PT Serif and Lato licences with the files. The seven net-*.jpg atlases contain generated artwork for this fictional internet. NetMedia defines their tile sizes and crops. Change both the image and the rectangle table if rearranging them. The promotional copy and portraits are fictional.

SlopTube plays 12 original local clips and two spoof adverts from Interfaces/Films using rm.screen.video. Keep the AVI files, st-feed.jpg, st-glyph.png and the poster sheets with the project. OddVideo.lua supplies the cuts, watch history and player controls. The clips include TNRF footage and Blender scene renders. The synthetic narration is temporary. No live video service is involved.

### Service sites on the two devices

Desktop and Phone index.rml load the same individual stylesheets from Desktop. ShopMeals owns the takeaway, NetAccounts owns the bank and courier, PressMums owns the forum and OddDivine owns reception and staff access. The public directory includes the new routes in NightSearch. Keep the IDs and existing WebBook keys stable. Card actions, receipts, delivery stages and the incident download must work from either screen.

The new md-food.jpg, pf-van.jpg and di-heaven.jpg are original generated illustrations prepared for this game. The first sheet has six food photographs in two rows of three 480 x 270 tiles. The courier and Heaven art use 16 by 9 frames. The di-seal.png winged sun was drawn from vector paths for the masthead. Forum photography reuses the local art collection. The four bank transactions dated last week are fictional opening history. They do not modify the balance. The courier map illustrates order stages and uses no location service.


## High Street cooldown tuning

Edit the six base durations in `Games/HighStreet/Scripts/Lua/Definitions/Abilities.lua` during an active Debug or Dev match. Each value must be positive and at most 600 seconds. The next simulation tick recalculates future cooldowns at the current rank. A running timer keeps its remaining seconds. Check the host log for a definition table update and inspect the guest view through [live development](../LiveDevelopment.md).

### Desktop fragments and fonts

In a development build, change an existing Desktop HTML fragment while the shell is open. DeskView checks the revision and swaps its template table only when placeholders remain compatible. AfterHours draws again on the next running update. If the console reports an incompatible field, supply the field in the controller or restore the original placeholder. Use `python -B Tools/check_live_screen.py` to exercise a private copy of the display input label and its named font. The broken font in this test is intentional.
