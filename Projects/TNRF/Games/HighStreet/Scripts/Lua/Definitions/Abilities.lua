-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Definitions/Abilities.lua
--  Description: Base cooldowns in seconds for new casts. Active timers keep their remaining time.
-- =====================================================================================================================

local seconds={Q=8,W=12,E=11,R=80,D=300,F=180}
for _,duration in pairs(seconds) do
    assert(type(duration)=="number" and duration>0 and duration<=600,"invalid base cooldown")
end
return seconds
