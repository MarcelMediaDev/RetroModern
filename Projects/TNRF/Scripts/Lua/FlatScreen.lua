-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/FlatScreen.lua
--  Description: Translate focused glass input to device actions. No room-space HUD.
-- =====================================================================================================================

local Screen={}

function Screen.start(o)
    assert(rm.screen.open(o.display,"Desktop/index.rml",1280,720))
    assert(rm.screen.open(o.glass,"Phone/index.rml",390,844))
    return Screen.bind(o)
end

-- Rebuild the closures after a script reload without reopening either document.
function Screen.bind(o)
    local function sound(k) rm.audio.play(o[k]) end
    local function device(mesh)
        local u={sound=sound}
        function u.show(markup) assert(rm.screen.show(mesh,markup)) end
        function u.place(id,x,y,sx,sy)
            assert(rm.screen.place(mesh,id,x,y,sx,sy))
        end
        function u.scroll(delta,reset,anchor)
            assert(rm.screen.scroll(mesh,"webscroll",delta,reset,anchor))
        end
        function u.begin(active)
            rm.screen.focus(mesh,active)
            local x,y,click,action=rm.screen.input(mesh)
            u.mouseX,u.mouseY=x>=0 and x or nil,y>=0 and y or nil
            u.down=active and rm.input.isMouseDown("Left")
            u.action,u.click=action~="" and action or nil,click
        end
        return u
    end
    return device(o.display),device(o.glass)
end
return Screen
