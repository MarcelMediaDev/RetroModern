# Audio (developer notes)

Phase 8.2. User guide: [User/Audio](../User/Audio/README.md).

## Pieces

- `Engine/Scene/AudioComponents.h`: `AudioSourceComponent` (sound GUID, volume, pitch, loop, play on start, spatial, min and max distance, `AudioBus`), registered in `SceneTypes.cpp` under the Audio category and saved like every other component. Scenes gain an optional component; older scenes load unchanged.
- `Engine/Audio/AudioWorld`: the only code that plays sounds, and with `AudioDecoder.cpp` the only code that includes miniaudio (`rm_dep_miniaudio` is linked privately into `rm_engine`; the implementation is compiled in `AudioDecoder.cpp`). Its header has no miniaudio types.
- `ResourceRegistry::setSound` / `findSound` (`SoundResource`: the file and its `AudioInfo`). `AssetDatabase` registers a sound under its asset GUID when it is imported, replaces it on re-import and removes it with the asset or on `unload`. Scenes name sounds by that GUID like meshes and textures; the editor's `ResourceKind::Sound` gives the Inspector a picker and `RM_SOUND` drag and drop from the Asset Browser.

## The world

`AudioWorld(resources, output)` owns one `ma_engine` and three `ma_sound_group`s (Music, Effects, Voice; Master is the engine's own output). `AudioOutput::Device` opens the default sound device; `AudioOutput::None` makes an engine without one (`noDevice`, stereo, 48 kHz), which `mix()` reads by hand, so the tests hear what would be played without a device. When the engine cannot start (no device), the world logs one warning and every call does nothing.

`update(scene)` runs once per frame (`PlayMode::update`): one depth-first pass in hierarchy order that skips inactive objects and everything under them, the way `SceneRenderer` does. It places the listener at the first active primary camera (position, forward = -Z, up = +Y; at the origin facing -Z without one) and brings each `AudioSourceComponent` in line:

- A source is made when its object is active and its sound is registered: `ma_sound_init_from_file_w` (synchronously; decoded up front, or streamed when longer than 10 seconds), attached to its bus, started when Play On Start is on. A source whose sound is nil, unregistered (reported once) or unopenable (not retried) stays silent. A different sound makes a new source, so Play On Start applies again; sources whose object is gone or inactive are destroyed.
- Every update sets volume, pitch, looping, spatialisation and the world position. 3D sounds use the linear attenuation model with rolloff 1: full volume to `minDistance`, silent at `maxDistance`. Doppler is off. A bus change re-attaches the sound without restarting it.
- `play` restarts from the beginning, `stop` stops and rewinds, `isPlaying` is playing and not at the end. All three do nothing for objects whose source has not been made yet (the first `update`).
- One-shots (`playOneShot`) are separate sounds at 1 to 25 m; `update` destroys the ones that ended.
- `setPaused(true)` stops every playing sound and remembers which, `false` starts them again from where they were; `update` does nothing while paused. `PlayMode::setPaused` forwards it.
- `setBusVolume`: Master is `ma_engine_set_volume`, the others `ma_sound_group_set_volume`. The values are kept only in the world, never saved.

## Where it runs

Music started by an incoming scene's `onStart` runs alongside script time from the first zero-time update. Both hosts exclude the previous scene's synchronous loading work from the next simulation step. The audio device stays open. This avoids advancing the visuals by up to 250 ms before the new score has played for that long. Device latency and later frame stalls can still affect synchronisation.

- Editor: `PlayMode::start` makes an `AudioWorld` with the play copy (the sound device opens then) and `stop` discards it. Queued scene changes in both hosts retire scene sources while retaining the device, bus levels and one-shot tails. `EditorApplication` passes `EditorContext::resources`.
- Runtime: `ProjectWorld` (`Engine/Application`) creates an `AudioWorld` for the active scene when launched with `--project`. The title and file room use looping music sources and one-shot cues.
- The Scene View draws the min and max distance rings of a selected 3D source (`ViewportPanel`). The Audio Source drawer hides the distances when 3D Sound is off.

## Limitations

- No audition in the Asset Browser, no Doppler, reverb or effects, only WAV and OGG Vorbis, no saved or user-facing volume settings.
- Sounds are opened from the file at the path the registry holds; a file replaced while a source plays it is not reloaded until the source is made again.
- Tested by `Tests/Unit/Audio/AudioWorldTests.cpp` without a sound device (a source plays, stops and plays again; a sound comes from its side, fades with distance, follows the camera's turn and is the same in both ears when not 3D; bus volumes scale sources; a one-shot ends) and a registry check in `RendererGpuTests`. Opening the real device was tried once with a muted source; nothing has been listened to by ear.
