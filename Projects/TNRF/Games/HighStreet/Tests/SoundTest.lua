-- ====================================================================================================================
--  RetroModern Engine
-- --------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-21
--  File:        Projects/TNRF/Games/HighStreet/Tests/SoundTest.lua
--  Description: Verify the audio mix, visibility, bus routing and suspension.
-- ====================================================================================================================

package.path="Projects/TNRF/Games/HighStreet/Scripts/Lua/?.lua;"..package.path
local refs=require("SoundRefs")
local Sound=require("Sound")
local plays,stops={},{}
local function play(o) plays[o]=(plays[o] or 0)+1 o.active=true end
local function stop(o) stops[o]=true o.active=false end
rm={scene={findByGuid=function(id)
    assert(#id==32)
    return {id=id,setProperty=function(o,component,key,value)
        assert(component=="AudioSource" and key=="volume" and value>=0 and value<=1)
        o.volume=value
    end}
end},audio={play=play,stop=stop,isPlaying=function(o) return o.active end,
    playOneShot=function(id,_,gain,bus)
        assert(#id==32 and gain>0 and gain<1)
        plays[id]=bus
    end}}
local s={time=0,camera={position={}},champion="badger",hp=900,cx=0,cz=25,board={}}
function s:height() return 0 end
function s:project() return 2,2 end
Sound.start(s)
local m=s.mix
assert(not m.running)
Sound.update(s,.1)
assert(m.running and m.beds.MillRace.gain>0 and m.beds.SiegeDrums.gain==0)
s.time=1
Sound.update(s,.1)
assert(m.line==m.speech.Welcome)
m.line.active=false -- The welcome recording has finished.
s.time=5
Sound.update(s,.1)
assert(m.line==m.speech.Brockley)
s.flash=.1
s.board.call={personal=true,team=1}
Sound.update(s,.1)
assert(m.line==m.speech.FirstBlood and m.beds.SiegeDrums.gain>0)
s.board.call={personal=true,team=1,count=2}
Sound.update(s,.1)
assert(m.line==m.speech.DoubleKill and stops[m.speech.FirstBlood])
Sound.say(s,"March",1)
assert(m.line==m.speech.DoubleKill)
s.time=m.spokenUntil+.02
assert(s.time<5+refs.duration.DoubleKill)
Sound.say(s,"March",1)
assert(m.line==m.speech.March and stops[m.speech.DoubleKill])
Sound.spell(s,{hidden=true,heroId="badger"},"Q")
Sound.spell(s,{x=3,z=7,heroId="badger"},"Q")
assert(not plays[refs.badgerQ])
s.unseen=true
Sound.spell(s,s,"Q")
assert(plays[refs.badgerQ]=="Effects")
local target={}
s.contact=target
Sound.playerHit(s,target,"hit")
assert(plays[refs.badgerStrike] and not plays[refs.Passive])
s.time=s.time+1
s.champion="pylon"
Sound.playerHit(s,target,"crit")
assert(plays[refs.pylonStrike] and plays[refs.Passive] and not plays[refs.Clout])
s.time=s.time+1
plays[refs.Passive]=nil
s.contact=nil
Sound.playerHit(s,target,"crit")
assert(plays[refs.Clout] and not plays[refs.Passive])
Sound.stop(s)
Sound.stop(s)
assert(not m.running and stops[m.speech.DoubleKill])
Sound.update(s,.1)
for _,bed in pairs(m.beds) do assert(stops[bed.obj] and plays[bed.obj]==2) end
assert(plays[m.speech.Welcome]==1 and plays[m.speech.Brockley]==1)
s.time,s.flash,s.pose,s.champion=32,0,"run","badger"
Sound.update(s,1.3)
assert(m.line==m.speech.Brockley_Move)
s.time=44
Sound.update(s,1.3)
assert(plays[m.speech.Brockley_Move]==1)
s.pose="idle"
Sound.playerHit(s,{bot=true},"hit")
assert(m.line==m.speech.Brockley_Fight and m.combat>s.time)
s.time=49
Sound.spell(s,s,"R")
assert(m.line==m.speech.Brockley_Ult)
s.time,s.recall=68,76
Sound.update(s,.1)
assert(m.line==m.speech.Brockley_Back and m.channel.active)
Sound.update(s,.1)
assert(plays[m.channel]==1)
s.recall=nil
Sound.update(s,.1)
assert(stops[m.channel] and not m.channelling)
s.hp=0
Sound.update(s,.1)
s.hp,s.time=900,95
Sound.update(s,.1)
assert(m.line==m.speech.Brockley_Rise)
for _,hero in ipairs({"Brockley","Binlid","Volt","Steve","Mags","Ricky","Dot","Pat","Kayleigh","Lottie"}) do
    for _,event in ipairs({"Move","Fight","Ult","Back","Rise"}) do
        assert(m.speech[hero.."_"..event])
    end
end
print("Combat score, visibility, speech priority, all champion cues and recall cancellation passed")
