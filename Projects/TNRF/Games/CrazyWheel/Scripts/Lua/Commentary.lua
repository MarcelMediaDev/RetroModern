-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Commentary.lua
--  Description: Cue the live presenter from public studio events and completed rounds.
-- =====================================================================================================================

local Payday = require("Payday")
local Pink = require("PinkSlip")
local Vault = require("Vault")
local Blast = require("BlastOff")
local M = {}

local function series(prefix,first,last,...)
    local ids={...}
    for i=first,last do ids[#ids+1]=string.format("%s-%02d",prefix,i) end
    return ids
end

local opening=series("ST",10,14,"ST-01","ST-02")
local closing=series("ST",15,22,"ST-03","ST-04","ST-05")
local match=series("ST",29,32,"ST-08")
local coast=series("ST",23,28,"ST-06","ST-07","AS-01","AS-07","AS-11","WH-35","WH-36")
local numbers={series("N1",1,19),series("N2",1,14),series("N5",1,9),series("N10",1,6)}
local welcome=series("BC",2,12)
local asides=series("AS",3,6,"AS-08","AS-09","AS-10")
local returns={[5]="WH-28",[6]="WH-30",[7]="WH-29",[8]="WH-31"}
local echoes={"WH-01","WH-03","WH-09","WH-10"}
local red=series("PD",18,19,"PD-04")
local blue=series("PD",20,22,"PD-05")
local vaultIntro=series("VT",2,4)
local vaultRules={"VT-05","VT-07"}
local vaultOpen=series("VT",8,10)
local vaultReveal=series("VT",12,14)
local vaultExit=series("VT",15,16)
local steps=series("PS",2,4,"AS-02","AS-17")
local onLanding=series("PS",5,6)
local drop=series("PS",7,8)
local tray=series("PS",9,10)
local approach=series("BO",2,4,"AS-16")
local bridge=series("BO",5,8)
local colours=series("BO",9,11)
local choose=series("BO",12,14)
local pointers=series("BO",19,20)
local crossing=series("BO",22,23)

-- Never consume the draw's random stream. Keep only primitives in the
-- reloadable deck and rotate the least recently heard eligible take.
local function roll(d,count)
    d.seed=d.seed*48271%2147483647
    return 1+d.seed%count
end

local function pick(d,ids)
    local offset=roll(d,#ids)
    local best,age
    for i=1,#ids do
        local id=ids[1+(i+offset)%#ids]
        local at=d.used[id] or 0
        if not age or at<age then best,age=id,at end
    end
    return best
end

local function speak(d,say,id,room,spacing)
    if not id or room<=0 or (spacing and d.round-(d.played[id] or -1000)<spacing) then return false end
    if not say(id,room) then return false end
    d.count=d.count+1
    d.used[id],d.played[id]=d.count,d.round
    return true
end

-- Cutaways advance some presenter tracks by several seconds. Discard missed
-- beats on those cuts and on a cold tune-in instead of playing a backlog.
local function cue(t,last,at)
    return last<at and t>=at and t-at<.24
end

local function previous(h,i)
    return h[i] and h[i].id
end

local function recap(s,d)
    local h=s.book.history
    local a,b,c,e=previous(h,1),previous(h,2),previous(h,3),previous(h,4)
    if not a then return end
    if a>4 then
        if b and b>4 then return "WH-32" end
        if (h[1].factor or 1)>1 then return "WH-27" end
        if d.returned==d.round-1 then return end
        if roll(d,3)==1 then return "ST-09" end
        return returns[a]
    end
    if a==4 and b==3 then return "WH-34" end
    if a==2 and b==1 and c==2 and e==1 then return "WH-14" end
    if e and math.max(a,b,c,e)<=4 and a~=b and a~=c and a~=e and b~=c and b~=e and c~=e then
        return "WH-15"
    end
    if a==4 and #h>=13 then
        local drought=true
        for i=2,13 do if h[i].id==4 then drought=false break end end
        if drought then return "WH-06" end
    end
    if (h[1].factor or 1)>1 then return "WH-25" end
    if s.pair.feature==5 and a~=3 then return "WH-26" end
    if a==b and a~=c and d.joke~=d.round-1 then return "WH-13" end
end

local function open(s,d,t,last,say)
    local wide=s.refs.view=="wide"
    if cue(t,last,.32) then
        local id=recap(s,d)
        if id and roll(d,4)>1 and speak(d,say,id,8.8-t,12) then
            d.recap=d.round
        elseif roll(d,5)>1 then
            speak(d,say,pick(d,opening),3-t)
        end
    end
    if not wide or d.recap==d.round or d.extra==d.round then return end
    local a=s.audio
    if t>=3 and t<5.8 and a.musicOn and a.brassAt and s.clock>=a.brassAt and s.clock-a.brassAt<.3
        and speak(d,say,"AS-13",8.8-t,36) then
        d.extra=d.round
    elseif cue(t,last,3.32) then
        local h=s.book.history
        local bonus=(previous(h,1) or 0)>4
        if s.clock>=d.station then
            local id=bonus and roll(d,2)==1 and "BC-01" or pick(d,welcome)
            if id=="BC-11" and (#h<2 or s.hidden or s.refs.hud and s.refs.hud.guide) then return end
            if speak(d,say,id,8.8-t,22) then
                d.station=s.clock+182+roll(d,135)
                d.extra=d.round
            end
        elseif #h>0 and roll(d,4)==1 then
            local id=pick(d,asides)
            if a.musicOn and s.clock>360 and roll(d,5)==1 then id="AS-12" end
            if (id=="AS-08" or id=="AS-09") and d.round-(d.lights or -1000)<12 then return end
            if speak(d,say,id,8.8-t,22) then
                if id=="AS-08" or id=="AS-09" then d.lights=d.round end
                d.extra=d.round
            end
        end
    end
end

local function reelAside(d,symbol,value)
    if d.reelRound==d.round-1 then
        if d.value==value then return d.symbol==symbol and "WH-19" or "WH-24" end
        if symbol=="The Vault" and d.symbol==symbol then return "WH-16" end
    end
    if value==25 then return "WH-04" end
    if symbol==value then
        if symbol==5 then return "WH-20" end
        if symbol==2 then return "WH-21" end
        if symbol==10 then return "WH-22" end
    end
    if symbol=="Payday" then return "WH-05" end
    if symbol=="Pink Slip" then return "WH-17" end
    if symbol=="Blast Off" then return "WH-18" end
    if symbol==1 then return "WH-23" end
end

local function wheel(s,d,t,last,say)
    local p=s.pair
    if not cue(t,last,.87) or p.running or not p.feature or not p.value then return end
    local room=s.spin.duration-t-3.65
    local aside=reelAside(d,p.feature,p.value)
    d.symbol,d.value,d.reelRound=p.feature,p.value,d.round
    local choice=roll(d,10)
    if choice==1 then return end
    if s.refs.view=="wide" then
        if aside and choice<=4 and speak(d,say,aside,room,14) then return end
        if choice<=4 then
            local brisk=math.abs(s.spin.speed)>1.9 and roll(d,4)==1
            if speak(d,say,brisk and "AS-15" or pick(d,coast),room,8) then return end
        end
    end
    local read=string.format("RL%02d-%02d",p.left.target,p.value)
    speak(d,say,read,room,3)
end

local function streak(h)
    local a,b,c,e=previous(h,1),previous(h,2),previous(h,3),previous(h,4)
    if a==b and a~=c then return echoes[a] end
    if a==1 and b==1 and c==1 and e~=1 then return "WH-02" end
    if a==2 and b==1 and c==1 and e==1 then return "WH-07" end
    if a==1 and b==2 and c==2 and e==2 then return "WH-08" end
    if a==3 and b==2 and c==1 then return "WH-11" end
    if a==2 and b==1 then return "WH-12" end
end

local function result(s,d,t,last,say)
    local r=s.book.receipt
    if not r or not numbers[r.id] then return end
    if cue(t,last,.17) then
        if r.factor==1 and roll(d,3)>1 and speak(d,say,streak(s.book.history),4-t,14) then
            d.joke=d.round
        else
            speak(d,say,pick(d,numbers[r.id]),r.factor>1 and 2.24-t or 4-t)
        end
    elseif r.factor>1 and cue(t,last,2.35) then
        speak(d,say,pick(d,match),4.26-t)
    elseif r.factor==1 and cue(t,last,1.77) and s.refs.view=="wide" and d.joke~=d.round and roll(d,16)==1 then
        speak(d,say,"AS-14",4.28-t,34)
    end
end

local flip=Payday.press+Payday.reveal
local function payday(s,d,t,last,say)
    local p=s.bonus
    if cue(t,last,.08) then
        speak(d,say,"PD-01",1.23-t,2)
    elseif cue(t,last,1.31) then
        local id=s.pair.factor==5 and "PD-08" or previous(s.book.history,1)==5 and "WH-33" or "PD-02"
        if id~="PD-02" or roll(d,2)==1 then speak(d,say,id,3.78-t,2) end
    elseif cue(t,last,3.73) then
        local id=roll(d,4)
        if id<=2 and speak(d,say,id==1 and "AS-18" or "PD-03",Payday.press-t,3) then d.remote=d.round end
    elseif d.remote~=d.round and cue(t,last,Payday.press-.68) then
        speak(d,say,"PD-06",flip-t,2)
    elseif p.landed and cue(t,last,flip+.13) then
        local r=s.book.receipt
        if not r then return end
        if p.side==1 and r.base==15 and r.factor==5 then
            speak(d,say,"PD-23",flip+4.2-t)
        elseif roll(d,6)==1 and speak(d,say,"PD-24",flip+4.2-t,8) then
            d.returned=d.round
        else
            local big=p.side==1 and r.base*r.factor>=20 and roll(d,2)==1
            speak(d,say,big and "PD-17" or pick(d,p.side==1 and red or blue),flip+2.21-t)
        end
    elseif p.landed and cue(t,last,flip+2.13) and d.returned~=d.round and d.played["PD-23"]~=d.round
        and roll(d,2)==1 and speak(d,say,"PD-07",flip+4.3-t,5) then
        d.returned=d.round
    end
end

local function vault(s,d,t,last,say)
    if cue(t,last,.08) then
        speak(d,say,"VT-01",1.3-t,2)
    elseif cue(t,last,Vault.enter+.62) then
        if roll(d,2)==1 and speak(d,say,pick(d,vaultIntro),Vault.shuffle-t) then d.intro=d.round end
    elseif cue(t,last,Vault.open-3.3) and d.intro~=d.round then
        speak(d,say,pick(d,vaultRules),Vault.open-t)
    elseif cue(t,last,Vault.open+.09) then
        speak(d,say,pick(d,vaultOpen),Vault.lock-t)
    elseif cue(t,last,Vault.open+3.19) and roll(d,3)==1 then
        speak(d,say,"VT-06",Vault.lock-t,5)
    elseif cue(t,last,Vault.lock) then
        speak(d,say,"VT-11",Vault.reveal-t,2)
    elseif s.bonus.landed and cue(t,last,Vault.reveal+.21) then
        speak(d,say,pick(d,vaultReveal),Vault.leave-t)
    elseif s.bonus.landed and cue(t,last,Vault.leave-2.3) and roll(d,3)>1 then
        if speak(d,say,pick(d,vaultExit),Vault.leave+.2-t) then d.returned=d.round end
    end
end

local function pink(s,d,t,last,say)
    local p=s.bonus
    if cue(t,last,.08) then
        speak(d,say,"PS-01",1.3-t,2)
    elseif cue(t,last,Pink.enter+.56) then
        speak(d,say,pick(d,steps),8.51-t)
    elseif cue(t,last,7.65) and roll(d,2)==1 then
        speak(d,say,pick(d,onLanding),9.63-t,8)
    elseif cue(t,last,9.78) and s.refs.view=="chute" then
        speak(d,say,string.format("CHUTE-%02d",p.chute),Pink.release-1.24-t)
    elseif cue(t,last,Pink.release-1.07) then
        speak(d,say,pick(d,drop),Pink.release+.33-t)
    elseif p.landed and cue(t,last,p.landedAt+.64) then
        speak(d,say,pick(d,tray),Pink.leave-t)
    elseif p.landed and cue(t,last,Pink.leave-1.44) and roll(d,3)>1 then
        if speak(d,say,"PS-11",Pink.leave+1.2-t,5) then d.returned=d.round end
    end
end

local function blast(s,d,t,last,say)
    if cue(t,last,.08) then
        speak(d,say,"BO-01",1.3-t,2)
    elseif cue(t,last,1.41) then
        local id=pick(d,approach)
        if id=="AS-16" then d.doors=d.round else speak(d,say,id,4.4-t) end
    elseif cue(t,last,3.54) and d.doors==d.round then
        speak(d,say,"AS-16",Blast.enter-t)
    elseif cue(t,last,Blast.enter+.22) and roll(d,2)==1 then
        if speak(d,say,pick(d,bridge),Blast.open-t) then d.intro=d.round end
    elseif cue(t,last,Blast.open-3.52) and d.intro~=d.round then
        speak(d,say,pick(d,colours),Blast.open-t)
    elseif cue(t,last,Blast.open+.1) then
        speak(d,say,pick(d,choose),Blast.lock-t)
    elseif cue(t,last,Blast.lock+.05) then
        d.launch,d.locked=roll(d,3),d.round
        if d.launch==1 then speak(d,say,"BO-16",Blast.press-t)
        else speak(d,say,"BO-15",Blast.press-1.7-t,2) end
    elseif d.locked==d.round and d.launch==2 and cue(t,last,Blast.press-1.39) then
        speak(d,say,"BO-17",Blast.press+.12-t)
    elseif d.locked==d.round and d.launch==3 and cue(t,last,Blast.press-1.6) then
        speak(d,say,"BO-18",Blast.press+.12-t)
    elseif s.bonus.landed and cue(t,last,Blast.reveal+.17) then
        local big=s.bonus.prize>=50 and roll(d,2)==1
        speak(d,say,big and "BO-21" or pick(d,pointers),Blast.exit-t)
    elseif cue(t,last,Blast.exit+.5) then
        speak(d,say,pick(d,crossing),Blast.door-t)
    elseif cue(t,last,Blast.leave+.21) and roll(d,2)==1 then
        if speak(d,say,"BO-24",Blast.duration-t,4) then d.returned=d.round end
    end
end

local programme={open=open,wheel=wheel,result=result,payday=payday,vault=vault,pink=pink,blast=blast}
function M.update(s,phase,t,last,say)
    local d=s.audio.deck
    if not d then
        d={seed=1+math.floor(s.audio.seed or 1)%2147483646,count=0,used={},played={}}
        d.station=70+roll(d,85)
        s.audio.deck=d
    end
    d.round=s.book.round
    if phase=="reels" then
        if cue(t,last,.07) then speak(d,say,pick(d,closing),2.24-t) end
    elseif programme[phase] then
        programme[phase](s,d,t,last,say)
    end
end

return M
