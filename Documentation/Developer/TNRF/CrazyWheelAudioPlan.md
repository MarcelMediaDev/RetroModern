# Crazy Wheel audio direction and cue sheet

## Installed mix

The standalone game and [Debt365](Debt365.md) load the same studio scene. [ShowAudio.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/ShowAudio.lua) mixes five original instrumental tracks, a separate studio ambience loop and 67 spot effects. Independent drum motors and latches follow the two reel stops. Wheel clicks follow pin releases. Shoe contacts, remote, coin, safes, ball, pegs, chute, airlock and glass bridge use their own cues.

[Commentary.lua](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Commentary.lua) draws from the approved B voice. Of 320 planned lines, 312 are installed. Sound blocked the eight Payday reads PD-09 through PD-16. Six reactions CR-01 through CR-06 are reserved for a future public feed. The other 306 respond to the shared show. They never use the viewer’s stake, a private choice or a fabricated chat message.

The director uses a separate random sequence, with recent calls retained across Lua reloads. Lines need enough time to finish before a cue boundary. The presenter can read all 80 settled reel pairs, leaves the last 3.65 seconds of the spin for the pointer and calls a result only after it is public. The retired take goes inactive before another source can speak. The score ducks under speech and the main theme continues silently during bonus music.

The table speaker restores the previous Effects, Music and Voice gains. The desktop controls Master independently. A hidden show continues with the same round clock. Returning to it skips missed calls.

### Asset verification

From the repository root run `python -B Projects/TNRF/Games/CrazyWheel/Art/broadcast_audio.py --check`. This checks the 48 kHz masters against [air_sheet.json](../../../Projects/TNRF/Games/CrazyWheel/Art/air_sheet.json), the imported IDs, the scene sources and the generated Lua bank. The original 32 mechanical and desk sources retain their GUIDs.

To publish an approved mix with the game closed, run the same script with `--install Build/CrazyWheelStudioPreview/AudioProduction`. It expects a manifest and the mastered lines, beds and fx folders. The combined rehearsal reels are excluded because the two drums move independently. Keep the production takes and review files outside the game. The game needs only the imported WAVs, sidecars, scripts and scene.

### Original direction notes

The notes below record the earlier proposal. The installed mix and cue rules above supersede the discussion of local chat and sample counts.

## The first decision is the presenter

Use the reference stream to study how a presenter divides attention between a studio machine, a camera and an audience. Ten minutes of a continuous, audible host with visible chat is enough for a useful first pass. Note any streamer commentary or translated audio separately. A missing bonus needs its own reference or an original direction.

For each exchange, log the time, visible prompt, delay before she replies, length of utterance, interruption, breath, change of energy, physical glance and length of the silence afterwards. Count requests she ignores. Note the moments where a machine sound tells the story by itself. Write new dialogue for Debt365. Keep reference speech, other people’s chat handles, music and stream recordings out of the game assets.

Use one performer or one approved, reusable original voice for the whole show. A specific presenter’s voice would need permission to reproduce it. Keep a short approved master take, voice identifier, model version, pronunciation notes, mic distance, gain and processing with the production records. Audition low-key conversation, a short timed instruction and an unexpected big reaction side by side. Do a continuity listen across sessions. One voice ID alone does not guarantee the same performance.

**Proposed character.** A confident British presenter on a long shift. Warm with regulars, slightly suspicious of the autocue, relaxed enough to let a joke die. She loves the elaborate machinery. Her jokes land on the broadcaster, the small print and the cost of living. She never comments on a private balance or urges a player to recover a loss. The voice the audience hears is her broadcast microphone. No second commentator.

## Build one convincing minute first

Produce a 60–90 second scratch mix with two consecutive rounds and a real pause. Use the same short scene for each audition. Keep the dry voice, the wheel and the low studio bed separate. Then try the chosen voice over one Payday sequence. Listen once without the picture. If the presenter sounds like someone reading isolated prompts, direct another whole take before commissioning a larger library.

| Moment | Proposed performance | What the audience sees or hears |
| --- | --- | --- |
| Early betting | “Deb, what’s your dad’s name?” | A fictional regular has just posted “Got you on the big telly. Dad thinks you can see him.” She glances down to read. |
| A beat later | “Ron? … Evening, Ron.” | Deb’s reply appears first. A small wave to camera, then she turns back. |
| Closing | “Right, that’s us closed.” | Quiet lock sound. Let the drums stop. |
| Spin | No need to fill the first beat. A short observation is optional. | Hand takes the pin. The listener hears the load and release. |
| Final clicks | Let the wheel speak. | Leave the last few detents clear. |
| Confirmed result | “Five. There it is.” | Only valid if five actually landed. Record other outcomes separately. |
| Later round | “He’s gone and put a shirt on? Oh, Deb, I feel awful now.” | Deb has posted “he’s just gone upstairs to put a shirt on”. Skip the callback if the viewer missed the setup. |

## Replacement scope

The current guest contains 32 WAVs and 32 audio sources. The wheel uses 10 files, the two reels use 6, the table uses 7, Payday uses 6 and Blast Off uses 3. The Vault borrows table and Payday sounds. Pink Slip reuses wheel peg sounds for both ball contacts and footfalls. Blast Off also borrows reel and peg audio. The current feed carries system and ticket messages. There is no conversational audience track.

1. **Establish silence.** Preserve a reversible copy of the old guest bank, source assignments, GUIDs and sidecars. Stop loops and disconnect every old trigger in the guest. Keep the animation and event timings. Update the asset generators so rebuilding the scene cannot restore the retired sounds. Confirm that no old cue plays through a join, bonus, return or standalone session. Keep TNRF desktop sounds and player volume preferences intact.
2. **Record and edit the pilot.** Make the presenter, room and wheel convincing together. Decide how close the microphone feels and how much silence is comfortable.
3. **Finish the ordinary round.** Add the reels, controls, result cues and audience conversation. Gather enough varied ordinary rounds to hear what will become annoying.
4. **Build the four bonus sound worlds.** Finish Payday first, then The Vault, Pink Slip and Blast Off. Give each its own physical interactions and musical identity. Keep the same presenter and microphone.
5. **Retire the old assets.** Once the replacement references and regeneration paths are confirmed, remove the superseded files from the shipped guest. Keep a recovery copy outside the active sound bank.

## What to make

Each semantically distinct action below is a production cue. A loop needs a convincing entrance and exit. A frequent impact needs several alternating takes. A cue may be deliberately silent if an adjacent voice or physical sound already communicates it.

| Group | Record, design or compose | Direction and trigger |
| --- | --- | --- |
| Studio | Air conditioning, unobtrusive room tone, faint rig movement, restrained mic handling, wardrobe and shoe contacts on the studio floor | Keep the space continuous across live camera changes. Remote viewers appear as chat. Avoid a canned cheering audience. |
| Presenter | Table open, last call, close, reel observations, ordinary results, bonus introductions, four sets of instructions and reactions, recoveries, return to wheel, regulars and callbacks | Full conversational takes with breaths. Direct quiet, bright and surprised reads. Leave most spins free of a full introduction. |
| Local controls | Chip select, single placement, group placement, remove, clear, repeat, unavailable action, open and close pay table, open and close feed | Dry, close and subtle. One action gives one sound. Do not play a bonus hit for a menu click. |
| Table timing | Bets open, final three beats, lock, ticket confirmation, neutral settlement, positive net return and optional prominent win accent | Time warnings sit below the voice. A public result and an individual return are different cues. Spectators hear no personal payout. |
| Overhead reels | Left and right motor starts, rolling loops, rotating detents, separate brake catches, symbol and multiplier rests, short matched-boost accent | Follow each drum’s speed and lock. Confirm a match only after the wheel settles. |
| Main wheel | Pin grip, slight upward tension, pull down, hand release, bearing loop, fast rolling ratchet, individual medium and slow peg contacts, blade return, soft final catch, resting resonance | Crossfade dense ratchet into distinct impacts as speed falls. Use real crossings. Preserve the gap before the last click. |
| Programme music | Original low betting bed, short identity sting, optional spin tension layer, ordinary result button, bonus handoff and return | Leave room for speech. Keep the music continuous through cuts where appropriate. Avoid fanfare on every result. |
| Payday | Floor entrance, remote out of cradle, cable movement, face shuffle, red and blue stops, thumb switch, plunger, metallic flip, first strike, wobble and settle, reveal, remote dock | The presenter presses the switch. Separate the thumb click, the first coin impact and confirmed face. |
| The Vault | Cabinet power-up, safe latches, shuffle sweep, choice available, pick confirmed, lock, individual bolt, door swing, grid reveal, prize hit | One layered sweep for the wall. Give the selected safe a distinct mechanical foreground. Keep a visible choice open for its entire allotted time. |
| Pink Slip | Stair heels, landing, raised sign mechanism, chute indicator, ball handling, fingertip release, chute entry, varied hard peg contacts, rail contacts, brass dividers, tray rattle, result light | Anchor feet to actual contacts. Follow the ball’s position. Leave the drop and first contacts clear. Use the real tray hit for the call. |
| Blast Off | Door unlatch, motor open and close, pressure shift, bridge footfalls, structural hum, flyover rush, podium, three pointer signals, selection lock, countdown, button down and return, ignition, large rotor drive, detents, coast, final pointer catch, result burst, return through doors | The biggest dynamic range of the show. Carry the studio mic across the bridge. Make the station feel vast with interior vibration and perspective. Give ignition a moment of clear air. |
| Bonus music | Four short original motifs, low looping middles, reveal and exit endings | Payday has a quick bounce, The Vault a muted pulse, Pink Slip light anticipation and Blast Off a broad orbital lift. Resolve on events so variable outcomes still fit. |

## Timing sheet

These are approximate seconds seen on air, ignoring host acknowledgement waits. Use actual state changes in the game. Several bonus animations skip sections of their source track at camera cuts. A timer that blindly plays the whole raw animation would be late. Never replay missed events.

| Normal round | On-air time from bets opening | Presenter and sound priority |
| --- | --- | --- |
| Bets open | 0–12 | Casual reply or brief opener. Last-call beats at 9, 10, 11. Leave space for close. |
| Two drums | 12–16.40 | Symbol latches at 14.28 and multiplier at 15.18. Name the pair only after both are visible, or let it stand. |
| Throw | 16.40–17.08 | Keep the grip and downward release audible. |
| Spin | 10–12 seconds including the throw | A short reply fits early. Protect the final 3.65-second pointer shot. |
| Wheel stop | 26.40–28.40 | Speak only the actual confirmed result. For an ordinary outcome the next betting window begins 4.30 seconds later. For a bonus start the relevant clock below. |

| Bonus | On-air seconds from wheel stop | Presenter and sound priority |
| --- | --- | --- |
| Payday | Floor 0.90, faces 4.20 and 4.95, remote 6.65, contact 7.45, reveal 7.90, new round 12.20 | Very little space between the two face locks and launch. Avoid trying to read both values there. |
| The Vault | Wall 0.90, shuffle 5.10, choice 6.60–14.60, reveal 15.60, wide 20.45, new round 22.70 | Finish explaining before choices open. Acknowledge the wall generally. Each viewer’s safe remains private. |
| Pink Slip | Stairs 0.90, chute shot 5.75, release 9.90, variable tray contact, wide 18.90, new round 21.90 | Call the lit chute when visible. A source time of 13 seconds for release becomes about 9.9 on air. Wait for the actual landing. |
| Blast Off | Bridge 6.64, choices 12.18–17.73, button 20.73, reveal 28.93, return 31.43, doors 36.77, new round 48.42 | Explain the three colours on the approach. Protect the three-second count and button. Fit a callback on the return. |

## Make the conversation work offline

- Write small exchanges for a recurring cast of invented viewers. Each has a handle, voice in text, subject, first message, optional reply, later callback and an expiry. Match the host’s spoken words to the visible feed. Keep official status and private receipts distinct. Do not treat everyone watching as the person who placed a bet.
- Choose whole recorded lines that fit the remaining time. Give the result and essential instructions priority over colour commentary, then chat. Allow a thought to finish across a camera cut. Drop stale chatter. Avoid concatenating dozens of little number fragments. A short neutral reaction is better than a wrong figure.
- Let conversation choices use their own sequence, separate from prize randomness. Do not choose a reaction based on a future result the game already knows. Only the visible reveal authorises that line. Track recent takes, topics and who was actually heard. A callback requires its setup.
- Time glance, smile, head turn, breath and simple mouth shapes to the approved takes. The current presenter already blinks and turns. Inspect the face rig before committing to mouth animation. Add timed captions from the same dialogue records.
- The guest already has Master, Voice, Effects and Music volume controls. Use a controllable dialogue source on Voice. Keep mic level stable through camera movement. Briefly ease down the bed and dense mechanical loops during speech. The current table speaker changes Effects only, so it needs to cover the whole programme without overriding the automatic background mute.
- Keep the thumbnail silent. Join the active round without replaying a greeting. While muted, let the world and conversation advance. On return, skip stale lines and resume speech at the next natural phrase. Restore the previous user mix. Stop all guest sounds when its session ends.

For each asset track its cue ID, trigger, earliest and latest legal start, duration, variants, priority, captions, source, usage permission, mix group and cancellation rule. First review a natural minute, then check longer sessions for audible repetition, missing calls, wrong outcomes, clipped dialogue and mute leaks. No new engine facility is assumed.

## Implementation references

[Show clock](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Show.lua) · [Table and feed](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Broadcast.lua) · [Session](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/ShowSession.lua) · [Presenter](../../../Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Presenter.lua) · [Gander](../../../Projects/TNRF/Scripts/Lua/DebtShow.lua) · [Audio API](../../Scripting/API/Audio.md)
