# rm.log

Writes to the Console with a level. `print` still works and writes at the Info level; use `rm.log` to show warnings and errors in their colours. The category is `Script`. Arguments are shown as `print` shows them, separated by tabs.

An error written with `rm.log.error` is only a message: it does not stop the script (a Lua error does).

## rm.log.info(...)

`rm.log.info(...)`

A message of the Info level.

## rm.log.warn(...)

`rm.log.warn(...)`

A warning.

## rm.log.error(...)

`rm.log.error(...)`

An error message.

```lua
function Script:onStart()
    local door = rm.scene.find("Front Door")
    if door == nil then
        rm.log.error("there is no object named Front Door")
        return
    end
    rm.log.info("door found", door.guid)
end
```