-- ====================================================================================================================
--  RetroModern Engine
-- --------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-21
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Sound.lua
--  Description: Mix local combat, score, landscape and game events on the match clock.
-- ====================================================================================================================

local refs=require("SoundRefs")
local Sound={}
local beds={"BellsAtDusk","SiegeDrums","Willows","MillRace"}
local introductions={binlid="Binlid",badger="Brockley",forklift="Dot",hedge="Steve",pylon="Volt",
    kettle="Mags",seer="Lottie",lollipop="Pat",dart="Ricky",warden="Kayleigh"}
local kills={"Slain","DoubleKill","TripleKill","QuadKill","PentaKill"}
local medals={"Kill","Double","Triple","Quad","Penta"}
local min,max=math.min,math.max

function Sound.start(s)
    if not rm.audio then return end
    s.mix={gate={},beds={},duck=0,combat=0,voices=0,clock=0}
    s.mix.speech={}
    s.mix.channel=rm.scene.findByGuid(refs.RecallSource)
    s.mix.nextLine=16
    s.mix.nextEvent={}
    for key in pairs(refs.duration) do
        s.mix.speech[key]=rm.scene.findByGuid(refs[key.."Source"])
    end
    for _,key in ipairs(beds) do
        local obj=rm.scene.findByGuid(refs[key.."Source"])
        if obj then s.mix.beds[key]={obj=obj,gain=0} end
    end
end

function Sound.say(s,key,priority)
    local m=s.mix
    if not m or not m.speech[key] then return end
    if m.line and rm.audio.isPlaying(m.line) then
        if s.time<(m.spokenUntil or 0) and
            (priority<m.priority or priority==m.priority and priority<4) then return end
        rm.audio.stop(m.line)
    end
    m.line,m.priority=m.speech[key],priority
    -- Let the score return and new calls take over during the room tail.
    m.spokenUntil=s.time+refs.duration[key]-(refs.tail and refs.tail[key] or 0)
    m.duck=m.spokenUntil+.12
    rm.audio.play(m.line)
end

function Sound.stop(s)
    local m=s.mix
    if not m then return end
    if m.line then rm.audio.stop(m.line) m.line=nil end
    if m.channelling then rm.audio.stop(m.channel) m.channelling=nil end
    if not m.running then return end
    for _,b in pairs(m.beds) do rm.audio.stop(b.obj) end
    m.running=false
end

local function volume(m,key,target,dt)
    local b=m.beds[key]
    if not b then return end
    local nextGain=b.gain+(target-b.gain)*min(1,dt*(target<b.gain and 6 or 1.6))
    if math.abs(nextGain-b.gain)<.00025 and math.abs(target-b.gain)<.001 then nextGain=target end
    if b.gain~=nextGain then
        b.gain=nextGain
        b.obj:setProperty("AudioSource","volume",nextGain)
    end
end

function Sound.play(s,key,gain,cooldown,bus)
    local m=s.mix
    if not m or not refs[key] or (m.gate[key] or -1)>s.time then return end
    m.gate[key]=s.time+(cooldown or 0)
    rm.audio.playOneShot(refs[key],s.camera.position,gain,bus or "Effects")
end

-- Offscreen actors must not reveal a gank. Map projected position onto a
-- small listener-relative arc so zoom never changes the perceived loudness.
function Sound.near(s,u,key,gain,interval,priority)
    local m=s.mix
    if not m or u.hidden or not refs[key] or (m.gate[key] or -1)>s.time then return end
    if u==s then
        m.combat=s.time+4
        Sound.play(s,key,gain,interval)
        return true
    end
    local x,y=s:project(u.x,s:height(u.x)+1,u.z)
    if not x or x<0 or x>1 or y<0 or y>1 then return end
    if not priority then
        if s.time>=m.clock then m.clock,m.voices=s.time+.1,0 end
        if m.voices>=6 then return end
        m.voices=m.voices+1
        if s.time<(m.spokenUntil or 0) then gain=gain*.77 end
    end
    m.gate[key]=s.time+interval
    local pan=(x-.5)*1.38
    local pos=s.camera.position+s.camera.rotation*Vec3(pan,0,-.72)
    rm.audio.playOneShot(refs[key],pos,gain*(1-.38*math.abs(pan)))
    m.combat=s.time+4
    return true
end

local intervals={Move=65,Fight=40,Ult=24,Back=42,Rise=30}
local function line(s,event)
    local m=s.mix
    local name=introductions[s.champion]
    if not m or not name or s.hp<=0 or s.time<(m.nextEvent[event] or 0) then return end
    if s.time<(m.spokenUntil or 0) or s.time<m.nextLine and event~="Ult" and event~="Rise" then return end
    local key=name.."_"..event
    if not m.speech[key] then return end
    Sound.say(s,key,1)
    m.nextEvent[event]=s.time+intervals[event]
    m.nextLine=s.time+10
end

function Sound.playerHit(s,target,kind)
    if kind=="burn" or not s.mix then return end
    s.mix.combat=s.time+4
    if target.bot or target.epic then line(s,"Fight") end
    if s.contact~=target then
        Sound.play(s,kind=="crit" and "Clout" or "Hit",.31,.075)
        return
    end
    Sound.play(s,(s.champion or "binlid").."Strike",.47,.085)
    if kind=="crit" then Sound.play(s,"Passive",.32,.14) end
end

function Sound.spell(s,u,key)
    if not s.mix then return end
    local id=u==s and s.champion or u.heroId
    local big=key=="R"
    if u==s then
        s.mix.combat=s.time+4
        if big then line(s,"Ult") end
        Sound.play(s,id..key,big and .61 or .48)
        s.mix.duck=max(s.mix.duck,s.time+(big and .85 or .21))
    else
        Sound.near(s,u,id..key,big and .44 or .32,.1,big)
    end
end

function Sound.update(s,dt)
    local m=s.mix
    if not m then return end
    if not m.running then
        for _,b in pairs(m.beds) do rm.audio.play(b.obj) end
        m.running=true
        if not m.opened then Sound.play(s,"Spawn",.27) m.opened=true end
    end
    if not m.welcome and s.time>=.65 then
        m.welcome=true
        if s.time<4 then Sound.say(s,"Welcome",1) end
    elseif not m.intro and s.time>=5 then
        m.intro=true
        if s.time<12 then Sound.say(s,introductions[s.champion],1) end
    elseif not m.march and s.time>=25 then
        m.march=true
        if s.time<27 then Sound.say(s,"March",1) end
    end
    local call=s.board and s.board.call
    if call and call~=m.call then
        m.call=call
        if call.personal then
            Sound.play(s,medals[min(5,call.count or 1)],.45)
        elseif not call.fallen and not call.final then
            Sound.play(s,call.team==1 and "Claim" or "Lost",call.title and .24 or .155,.65)
        end
        m.duck=max(m.duck,s.time+.8)
        if call.victim=="Tower" then
            Sound.say(s,call.team==1 and "TowerGone" or "TowerLost",2)
        elseif not call.title then
            if not m.first then
                m.first=true
                Sound.say(s,"FirstBlood",4)
            elseif call.personal then Sound.say(s,kills[min(5,call.count or 1)],5)
            elseif call.fallen then Sound.say(s,"Fallen",4)
            else Sound.say(s,call.team==1 and "EnemyDown" or "AllyDown",2) end
        end
    end
    if s.recall and not m.channelling and m.channel then
        m.channelling=true
        m.channel:setProperty("AudioSource","volume",.30)
        rm.audio.play(m.channel)
        line(s,"Back")
    elseif m.channelling and not s.recall then
        rm.audio.stop(m.channel)
        m.channelling=nil
    end
    if m.dead and s.hp>0 then line(s,"Rise") end
    m.dead=s.hp<=0
    if (s.flash or 0)>0 then
        if s.time>=m.combat then line(s,"Fight") end
        m.combat=s.time+4
    end
    if s.pose=="run" and not s.recall and s.time>=m.combat and s.time>=16 then
        m.walk=(m.walk or 0)+dt
        if m.walk>=1.25 then line(s,"Move") m.walk=0 end
    else m.walk=0 end
    local rush=s.time<m.combat and s.hp>0
    local quiet=s.time<m.duck and .65 or 1
    local river=max(0,1-math.abs(s.cx)/13)*min(1,math.abs(s.cz)/12)
    volume(m,"BellsAtDusk",quiet*(rush and .13 or .145),dt)
    volume(m,"SiegeDrums",rush and .205*quiet or 0,dt)
    volume(m,"Willows",rush and .017 or .041,dt)
    volume(m,"MillRace",river*.062,dt)
end

return Sound
