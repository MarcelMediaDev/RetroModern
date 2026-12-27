-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/ShowAudio.lua
--  Description: Mix the live show's voice, stage and music against the same reveal clocks as the cameras.
-- =====================================================================================================================

local Bank = require("AudioBank")
local Commentary = require("Commentary")
local Vault = require("Vault")
local Pink = require("PinkSlip")
local Blast = require("BlastOff")
local Audio = {}

-- Cue the tracks at the cut to each set, after the walk skipped by the director.
local entrances={payday=.9, vault=Vault.enter, pink=Pink.enter, blast=3.45}
local exits={payday=10.9, vault=Vault.leave, pink=Pink.leave, blast=Blast.leave}

local function retire(s)
    local r=s.refs.audio
    if r.voice then
        r.voice.active=false
        r.voice=nil
    end
    s.audio.line=nil
end

local function muted(s)
    return s.volume or (s.session and s.session.muted)
end

-- Only one presenter source is active. The audio world opens that take on activation
-- and retires it after playback. All other takes stay out of the live mixer.
local function speak(s,id,available)
    local a=s.audio
    local track=Bank.lines[id]
    if not track or a.line or s.clock<a.nextVoice or muted(s)
        or (available and track.duration>available) then return false end
    local obj=assert(rm.scene.findByGuid(track.guid),id)
    obj.active=true
    s.refs.audio.voice=obj
    a.line=id
    a.untilTime=s.clock+track.duration+.12
    a.nextVoice=a.untilTime+.17
    return true
end

function Audio.bind(s)
    local a=s.audio or {levels={},duck=1,nextVoice=0,seed=1,wheelTime=0}
    s.audio=a
    local r={fx={},beds={},say=function(id,available) return speak(s,id,available) end}
    s.refs.audio=r
    for key,id in pairs(Bank.fx) do r.fx[key]=assert(rm.scene.findByGuid(id),key) end
    for key,id in pairs(Bank.beds) do r.beds[key]=assert(rm.scene.findByGuid(id),key) end
    if a.line then r.voice=assert(rm.scene.findByGuid(Bank.lines[a.line].guid)) end
end

function Audio.fx(s,key,gain,pitch)
    local obj=assert(s.refs.audio.fx[key],key)
    obj:setProperty("AudioSource","volume",gain or .85)
    obj:setProperty("AudioSource","pitch",pitch or 1)
    rm.audio.play(obj)
end

local function segment(s,window)
    if s.bonus then return s.bonus.kind or "payday",s.bonus.elapsed end
    if s.pair.running then return "reels",s.pair.elapsed end
    if s.spin.running then return "wheel",s.spin.elapsed end
    if s.book.receipt then return "result",s.rest end
    return "open",window-s.left
end

local function mix(s,phase,t,dt)
    local a=s.audio
    local levels=a.levels
    local voice=a.line and .61 or 1
    a.duck=voice+(a.duck-voice)*math.exp(-dt*(a.line and 28 or 4))
    if math.abs(voice-a.duck)<.001 then a.duck=voice end
    local bonus=entrances[phase] and t>=entrances[phase] and t<exits[phase]
    local wheel=.96
    if bonus then wheel=0
    elseif phase=="reels" then wheel=.76
    elseif phase=="wheel" then
        local left=s.spin.duration-t
        wheel=.33+.41*math.min(1,math.max(0,(left-.9)/2.6))
    elseif phase=="result" or entrances[phase] and t<entrances[phase] then wheel=.54 end
    for key,obj in pairs(s.refs.audio.beds) do
        local level=levels[key]
        local goal=key=="room" and .76 or key=="wheel" and wheel*a.duck
            or bonus and key==phase and .93*a.duck or 0
        if not level and goal>0 then
            level=0
            rm.audio.play(obj)
        end
        if level and level~=goal then
            local speed=key=="wheel" and a.line and 24 or 7
            local gain=goal+(level-goal)*math.exp(-dt*speed)
            if math.abs(gain-goal)<.001 then gain=goal end
            obj:setProperty("AudioSource","volume",gain)
            if gain==0 and key~="wheel" then
                rm.audio.stop(obj)
                levels[key]=nil
            else
                levels[key]=gain
            end
        end
    end
    local last=a.wheelTime
    a.wheelTime=(last+dt)%76
    a.musicOn=not muted(s) and (levels.wheel or 0)>.35
        and (not rm.audio.getBusVolume or rm.audio.getBusVolume("Music")>0)
    if a.musicOn and last<57.45 and a.wheelTime>=57.45 and dt<.5 then a.brassAt=s.clock end
end

local function stings(s,phase,t,last)
    if phase=="reels" and last<3.4 and t>=3.4 and t<3.75 and s.pair.feature then
        Audio.fx(s,"pair",.63)
    elseif phase=="result" or entrances[phase] then
        if last<.09 and t>=.09 and t<.5 then
            if phase=="result" then
                local result=s.book.receipt.id
                Audio.fx(s,result==1 and "number1" or result==2 and "number2" or "number3",.72)
            else
                Audio.fx(s,"bonus",.78)
            end
        end
        if last<.77 and t>=.77 and t<1.18 and (s.pair.factor or 1)>1 then Audio.fx(s,"boost",.67) end
        if exits[phase] and last<exits[phase] and t>=exits[phase] then Audio.fx(s,"return",.58) end
    end
end

function Audio.update(s,dt,window)
    local a=s.audio
    local phase,t=segment(s,window)
    if not a.phase then
        -- Never consume a gameplay draw to pick a line.
        a.seed=(s.session and s.session.seed or math.floor(dt*10000000))%2147483646+1
    end
    local last=a.phase==phase and a.round==s.book.round and a.elapsed or -1
    if a.line and (s.clock>=a.untilTime or muted(s)) then retire(s) end
    stings(s,phase,t,last)
    if not muted(s) then Commentary.update(s,phase,t,last,s.refs.audio.say) end
    mix(s,phase,t,dt)
    a.phase,a.elapsed,a.round=phase,t,s.book.round
end

function Audio.stop(s)
    retire(s)
    for _,obj in pairs(s.refs.audio.beds) do rm.audio.stop(obj) end
    for _,obj in pairs(s.refs.audio.fx) do rm.audio.stop(obj) end
end

return Audio
