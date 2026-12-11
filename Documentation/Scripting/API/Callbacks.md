# Callbacks

A script file returns a table. The functions in it that have these names are called by the engine, as methods: the first argument is `self`, the script's instance for one object. All are optional.

| Callback | When | Arguments |
|---|---|---|
| `onCreate(self)` | The instance is made (the object is active and the game runs). | |
| `onStart(self)` | Once, after every new instance of this frame was created and before its first update. | |
| `onUpdate(self, dt)` | Every frame. | `dt`: seconds since the last frame (number) |
| `onFixedUpdate(self, dt)` | Every fixed physics step, before the physics runs. | `dt`: the step in seconds (number) |
| `onDestroy(self)` | The object was destroyed, its script was changed or removed, or the game stopped. | |

`self` has two fields of its own besides what the script adds:

- `self.gameObject` ([GameObject](GameObject.md)): the object the script is on.
- `self.properties` (table): the script's `properties` table, with the values set in the Inspector on top. Only entries of the declared type are overridden.

A table named `properties` in the script's table lists settings. Entries are `name = value` with a boolean, a number or a string.

```lua
local Script = { properties = { speed = 2.0, label = "door", locked = false } }

function Script:onUpdate(dt)
    if not self.properties.locked then
        -- ...
    end
end

return Script
```

If a callback raises an error, the Console shows the file, the line and a traceback, and this object gets no more callbacks. A callback that runs for more than 250 milliseconds is stopped with an error.

Objects are visited depth-first in hierarchy order. Inactive objects get no callbacks.
