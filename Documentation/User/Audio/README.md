# Audio

## Overview

Audio plays sounds while you play: footsteps, music, a door, a machine humming in the corner. A sound belongs to an object, so it comes from where the object is. Nothing plays while you edit; sounds start when you press **Play** and stop when you press **Stop**.

## What it's for

- Music that loops in the background.
- Sounds in the world that get louder as you walk up to them and come from the side they are on.
- Effects and voices you can turn up and down separately from the music.

## Beginner tutorial

1. Put a WAV or OGG file in your project's `Assets/Audio` folder. The Asset Browser picks it up and shows it as a sound.
2. Select an object (for example a cube) and click **Add Component** in the Inspector, then choose **Audio Source**.
3. Drag the sound from the Asset Browser onto the **Sound** field, or click the field and choose it.
4. Make sure the scene has a camera (the one you see through while playing).
5. Press **Play** (Ctrl+P). The sound plays from the cube. Walk the camera away from it and it fades; turn and it moves to the other ear.

## Step-by-step workflow

1. **Sound.** WAV and OGG Vorbis files you import are the sounds you can choose. Changing or removing the file while the project is open updates the list.
2. **Volume and Pitch.** Volume 1 is the file's own loudness. Pitch 2 plays an octave higher and twice as fast.
3. **Loop.** A sound that is not looping plays once and then stays silent until game code plays it again (scripts come in a later milestone).
4. **Play On Start.** On: it starts when you press Play. Off: it waits for game code.
5. **3D Sound.** On: the sound gets quieter with distance and comes from the side the object is on, as heard from the camera. It is at full volume closer than **Min Distance** and silent farther than **Max Distance** (in metres). Select the object to see both distances as rings in the Scene View. Off: it plays the same everywhere, which suits music.
6. **Bus.** The volume group of the sound: **Music**, **Effects** or **Voice** (or **Master**, which everything also goes through). Game code can turn each bus up and down.

## Example

A campfire: add a Sphere shape, give it an **Audio Source** with a crackling sound, **Loop** on, **Min Distance** 1 and **Max Distance** 15. Press Play and walk up to it: it grows from silence to full volume over 14 metres.

## Troubleshooting

- **I hear nothing.** Check the object has an Audio Source with a **Sound**, the scene has a camera, you are within **Max Distance** (or **3D Sound** is off), **Volume** is above 0, and the computer's sound is on. The Console says when the engine cannot open the sound device or a file.
- **The Console says "its sound is not imported".** The Sound field names a file that is not in the project any more. Choose it again.
- **The sound plays once and stops.** Turn on **Loop**.
- **Nothing starts.** Turn on **Play On Start**.

## Advanced details

- The listener is the first active camera marked **Primary** (in the Hierarchy order). Without one, the listener is at the origin looking along -Z.
- Sounds longer than 10 seconds are read from the file while they play; shorter ones are decoded when the source is made. Pausing the game pauses its sounds.
- Distance fades linearly between **Min Distance** and **Max Distance**. There is no Doppler effect and no reverb.
- Bus volumes are not saved and there is no volume menu yet; game code sets them.
- Details for developers: [Developer/Audio.md](../../Developer/Audio.md).
