# rm.guest and rm.host

A project can run another RetroModern project, a guest, from its `Games` folder. The guest has its own scene, scripts, physics, audio and render settings, and renders live into an image that the host's documents show with `<img src="guest.view"/>` (see [rm.screen](Screen.md)). The host owns the RmlUi session. A guest can use `rm.screen` on its own meshes, with documents, styles and images loaded relative to its own `Interfaces` directory. The two worlds share eight retained document slots and the host’s font bank. Movie playback stays with the host. One guest runs at a time, and loading another host scene stops it.

## rm.guest.start(name)

`rm.guest.start(name) -> boolean`

Asks the host to run `Games/<name>/<name>.rmproject`, replacing any running guest. `name` is 1 to 64 letters, digits, `_` or `-`; anything else raises an error. Returns false with a warning when the project does not exist or this world cannot run guests (a guest itself cannot). The guest starts before the next frame renders.

## rm.guest.stop()

Asks the host to stop the guest. Does nothing when none is running.

## rm.guest.running()

`rm.guest.running() -> boolean`

Whether a guest is running. It updates the frame after `start` or `stop`.

## rm.guest.focus(focused)

`rm.guest.focus(focused: boolean)`

While true, the guest receives the host's keys and mouse buttons, and `rm.input.pointer()` in the guest reports where the pointer is on the `guest.view` image of the focused document (nil elsewhere). While false, nothing is pressed in the guest. Set it every frame from the state of the window that shows the guest. Window animations made with `rm.screen.place` are not taken into account.

## Messages

`rm.guest.send(name, ...) -> boolean` in the host and `rm.host.send(name, ...) -> boolean` in the guest queue a message for the other world. `name` is 1 to 64 characters, followed by up to 16 values that are nil, booleans, numbers or strings of at most 65,536 bytes; anything else raises an error. Integers stay integers. Send returns false when there is no other world (no guest running, or a project played on its own) or 256 messages are already queued this frame. Messages sent before `rm.guest.running()` is true are not delivered.

`rm.guest.receive()` and `rm.host.receive()` return the oldest message as `name, ...`, or nothing when none is waiting. Messages arrive the frame after they are sent. At most 256 wait unread; older ones are dropped with one warning.

`rm.host.present() -> boolean` reports whether this world runs as a guest.

```lua
-- Host
function Script:onUpdate(dt)
    rm.guest.focus(self.windowInFront)
    while true do
        local name, value = rm.guest.receive()
        if not name then break end
        if name == "score" then self.score = value end
    end
end

-- Guest
function Script:onUpdate(dt)
    if self.scored then rm.host.send("score", self.points) end
end
```
