-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-22
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/LifeBar.lua
--  Description: Champion health bar motion: draining damage trail, hit flash, eased healing and 100 health ticks.
-- =====================================================================================================================

local LifeBar={}
local max,min=math.max,math.min

-- Returns the health width, the trailing damage width and the hit flash opacity, in bar pixels.
function LifeBar.step(state,hp,maxHp,width,now)
    if hp<=0 then
        state.shown,state.peak,state.last=nil,nil,nil
        return 0,0,0
    end
    local target=width*min(1,hp/maxHp)
    local dt=now-(state.last or now)
    local shown=state.shown or target
    state.last=now
    if target<shown then
        if shown-target>=.5 then state.hold,state.flash=now+.3,now end
        shown=target
    else
        shown=min(target,shown+width*1.4*dt)
    end
    local peak=max(state.peak or shown,shown)
    if now>(state.hold or 0) then peak=max(shown,peak-width*.85*dt) end
    state.shown,state.peak=shown,peak
    local age=now-(state.flash or -1)
    return shown,peak,age<.14 and .65*(1-age/.14) or 0
end

-- Offset of the nth 100 health mark, or nil past the end of the bar. Every tenth mark is major.
function LifeBar.tick(n,maxHp,width)
    local at=n*100
    if at>=maxHp then return nil end
    return width*at/maxHp,n%10==0
end

return LifeBar
