# rm.interaction

What the player can use. An object becomes usable with an **Interactable** component (see the [Interaction guide](../../User/Interaction/README.md)); the engine finds the one the player looks at every frame and tells its script through the [callbacks](Callbacks.md) `onFocus`, `onUnfocus` and `onInteract`. Scripts do not trigger interactions themselves.

## rm.interaction.target()

`rm.interaction.target() -> GameObject | nil`

The object the player can use right now (the one with the Interactable component that the player looks at, within its Max Distance), or `nil`. The value is the one `onFocus` was last called for, so it changes in the same frame the callbacks run.

```lua
function Script:onUpdate(dt)
    local target = rm.interaction.target()
    if target ~= nil and target:getProperty("Interactable", "prompt") == "Open" then
        -- for example, play a hover sound
    end
end
```

## Interactable properties

Read and change them with `getProperty` and `setProperty` (see [GameObject](GameObject.md)):

| Property | Type | Meaning |
|---|---|---|
| `prompt` | string | What pressing E does, shown to the player |
| `maxDistance` | number | Metres from the player's eyes, 0.1 to 10 |
| `enabled` | boolean | Off: not a target, no prompt, E ignored |

```lua
function Script:onInteract(player)
    self.gameObject:setProperty("Interactable", "enabled", false) -- used up
end
```