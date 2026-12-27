# Callbacks

A script file returns a table. The functions in it that have these names are called by the engine, as methods: the first argument is `self`, the script's instance for one object. All are optional.

| Callback | When | Arguments |
|---|---|---|
| `onCreate(self)` | The instance is made (the object is active and the game runs). | |
| `onStart(self)` | Once, after every new instance of this frame was created and before its first update. | |
| `onUpdate(self, dt)` | Every frame. | `dt`: seconds since the last frame (number) |
| `onFixedUpdate(self, dt)` | Every fixed physics step, before the physics runs. | `dt`: the step in seconds (number) |
| `onTriggerEnter(self, other)` | After a physics step in which a moving body came into a trigger. | `other`: the [GameObject](GameObject.md) it met |
| `onTriggerExit(self, other)` | After a physics step in which a moving body left a trigger. | `other`: the object it met |
| `onCollisionEnter(self, other)` | After a physics step in which two bodies that are not triggers started to touch. | `other`: the object it met |
| `onCollisionExit(self, other)` | After a physics step in which they stopped touching. | `other`: the object it met |
| `onFocus(self)` | The player started looking at the object, which has an [Interactable](Interaction.md), within its Max Distance. | |
| `onUnfocus(self)` | The player stopped looking at it, moved away, or it was disabled or deactivated. | |
| `onInteract(self, interactor)` | The player pressed E while the object was the target. | `interactor`: the player's [GameObject](GameObject.md) |
| `onClick(self)` | The mouse was pressed and released on the object's [UI Button](../../User/UI/README.md) in the game's interface. | |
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

## Physics callbacks

Both objects of an event are told: for a trigger, the trigger's script hears about the body (`other` is the body) and the body's script hears about the trigger. Only scripts that define the function are called. A trigger reports moving bodies, never still objects. Two still objects never collide, so a collision needs a Rigid Body on at least one of the two; a body resting on the ground gives one `onCollisionEnter` when it lands, not one per frame. An object that is destroyed in the step is left out. The callbacks run once per physics step, after it, in the order the events happened; see [rm.physics](Physics.md) for queries.

## Development reload

In Debug and Dev builds, put persistent plain Lua data on `self`. Replacement modules can declare both migration callbacks. They run against a detached copy before engine calls are allowed. Both callbacks come from the **incoming** file. A failure rejects the replacement. The engine reattaches the original game object on success. It does not call onCreate or onStart again.

```lua
return {
    onBeforeReload=function(self) return self.count end,
    onAfterReload=function(self,n) self.count=n+10 end,
    onUpdate=function(self) print(self.count) end}
```

This example from ScriptWorldTests migrates an existing counter. Module locals are rebuilt. Tables can point to themselves, their owner or another table in the same instance. The engine withholds gameObject and nested userdata during migration. It reattaches those values after every instance has validated. Writing into a retained reference field rejects the batch. Top-level code may capture input queries, but cannot call them while staging.

### Jobs and event subscriptions

Put top-level field names in `reloadTransient` to discard obsolete functions, coroutine objects or cached data. Recreate those fields from persistent data when execution resumes. A suspended coroutine cannot resume at a different instruction in a new function. Fields with functions, threads, custom metatables or userdata keys reject migration unless explicitly excluded.

`onAfterReload(self, previous, subscribe)` receives a temporary registration function. Use it to replace this instance's entire listener set. It returns an ID for `rm.events.off`. Store the new ID in place of the old one. The previous listeners remain active if any migration fails. To remove all existing subscriptions explicitly, return a module with `dropListeners=true`. Omitting both replacement listeners and that flag rejects the edit for a subscribed instance.

The following incoming behavior from ScriptWorldTests migrates a running owner with a nested object reference, an alias, a counter and a replaceable job.

```lua
return {
        reloadTransient={"job"},
        onAfterReload=function(self,previous,subscribe)
            assert(self.gameObject==nil and self.data.object==nil and self.job==nil)
            assert(self.alias==self.data and self.data.owner==self)
            self.listener=subscribe("pulse",function()
                self.data.count=self.data.count+1
                print(self.data.object.name,self.data.count)
            end)
        end,
        onUpdate=function(self)
            self.job=coroutine.create(function() end)
            rm.events.emit("pulse")
        end}
```
