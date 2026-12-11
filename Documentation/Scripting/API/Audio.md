# rm.audio

Plays sounds. `play`, `stop` and `isPlaying` work on an object that has an Audio Source component and use that component's sound, volume, bus and 3D settings. `playOneShot` plays a sound once at a place, without an object. Sounds are heard from the scene's camera (the audio listener), as in the editor's Play mode. If the game has no sound device, calls still work and nothing is heard.

A sound is named by its GUID as text, the way the **Sound** property of an Audio Source holds it. A script can read it from an Audio Source with `getProperty("AudioSource", "sound")`, or get it as a setting (a text entry in `properties`).

## rm.audio.play(object)

`rm.audio.play(object: GameObject)`

Starts the object's Audio Source from the beginning (a source that already plays starts over). The object needs an Audio Source component, otherwise an error says so. If its sound is missing or cannot be opened, nothing plays.

## rm.audio.stop(object)

`rm.audio.stop(object: GameObject)`

Stops the Audio Source. The next `play` starts from the beginning.

## rm.audio.isPlaying(object)

`rm.audio.isPlaying(object: GameObject) -> boolean`

Whether the Audio Source is playing. A sound that is not looping becomes `false` when it ends.

## rm.audio.playOneShot(sound, position [, volume [, bus]])

`rm.audio.playOneShot(sound: string, position: Vec3, volume?: number, bus?: string)`

Plays the sound once at `position` (world space). `volume` is 1 for the sound's own loudness (default 1, never negative). `bus` is `"Effects"` by default. A one-shot cannot be stopped; it ends with the sound.

## rm.audio.setBusVolume(bus, volume)

`rm.audio.setBusVolume(bus: string, volume: number)`

Sets how loud a bus is for everything on it. Bus names are `"Master"`, `"Music"`, `"Effects"` and `"Voice"`, not case sensitive. `volume` is 0 (silent) or more; 1 is unchanged. The volumes are those of the play session and are not saved.

## rm.audio.getBusVolume(bus)

`rm.audio.getBusVolume(bus: string) -> number`

The bus's volume.

```lua
local Script = { properties = { pickup = "" } }

function Script:onTriggerEnter(other)
    rm.audio.playOneShot(self.properties.pickup, self.gameObject:getTransform().position)
    self.gameObject:destroy()
end

return Script
```
