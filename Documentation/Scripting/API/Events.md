# rm.events

Named events between scripts: one script emits, any number of others listen. Events belong to the running game; nothing is kept between plays. They are for your own messages ("door opened", "player died"); touching and triggers have their own [callbacks](Callbacks.md).

A listener belongs to the script instance that added it. It is removed when that object is destroyed or its script ends, and it is skipped while the object is inactive. If a listener raises an error, the Console shows it and that object gets no more callbacks (its other listeners go too); whoever emitted the event carries on.

## rm.events.on(name, fn)

`rm.events.on(name: string, fn: function) -> number`

Adds a listener and returns its id. `fn` receives the arguments of the `emit`; it is a plain function (no `self`), so capture `self` as an upvalue if you need it. It can only be called while one of the script's callbacks runs (usually `onStart`), not when the file loads. `name` must not be empty.

## rm.events.off(id)

`rm.events.off(id: number) -> boolean`

Removes a listener this script added. Returns `false` if there is none with that id.

## rm.events.emit(name, ...)

`rm.events.emit(name: string, ...)`

Calls the listeners of `name` one after the other, in the order they were added, with the extra arguments, and returns when all have run. Listeners added while it runs are not called by this emit. Listeners may emit events, to a depth of 8; deeper (usually two listeners emitting to each other forever) raises an error.

```lua
-- Door.lua
function Script:onStart()
    local door = self.gameObject
    rm.events.on("openDoor", function(name)
        if name == door.name then print(name .. " opens") end
    end)
end

-- Button.lua
function Script:onTriggerEnter(other)
    rm.events.emit("openDoor", "Door A")
end
```
