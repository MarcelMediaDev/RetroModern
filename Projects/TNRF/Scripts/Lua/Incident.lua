-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Incident.lua
--  Description: The call at midnight and the other half of the interrupted word.
-- =====================================================================================================================


local I={}
local pose,view,text
local sin,cos,abs=math.sin,math.cos,math.abs
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
function I.bind(p,v,t)
    pose,view,text=p,v,t
end
function I.stop(s)
    local o=s.objects
    rm.audio.stop(o.iCrash)
    rm.audio.stop(o.iChatter)
    o.desk.active=false
end
local function room(s,t,ending)
    local o=s.objects
    local age=ending and 0 or t
    local q=ease((age-21.34)/3.65)
    local f=ease((age-23.39)/2)
    local shake=sin(age*67)*q
    pose(o.iRain,-.34*(t%1),-1.34*(t%1),0)
    o.iBolt.active=not ending and (t>1.37 and t<1.56 or t>20.42 and t<20.62)
    local du=ending and ease((t-4.7)/2.1) or 0
    local turn=ending and 71*du or -11+6*sin(t*1.78)+9*ease((age-14)/3)+29*q
    local talking=ending and (t<1.12 or t>7.37 and t<8.87) or
        (not ending and (t>2.1 and t<5 or t>8.52 and t<11.39 or t>17.36 and t<21.1))
    pose(o.iHead,0,1.401+.005*sin(t*4)+.51*f,.872+.21*q,4+3*sin(t*2)-24*q,180+turn,-4*sin(t*1.73)-18*f)
    o.iMouth.active=talking and sin(t*28)>.02
    o.iBlink.active=t%3.83<.13 or q>.78
    pose(o.iChair,0,f*.31,q*.23,0,0,f*8)
    pose(o.iBody,0,.39*f,.21*q)
    local hand=ending and 0 or age<14 and sin(15*t)*.022 or age>17 and age<19.5 and .06*sin(24*t) or 0
    pose(o.iRight,hand,.018*abs(sin(t*8))+.36*f,.24*q)
    pose(o.iLeft,0,.019*abs(sin(t*14))+.41*f,.22*q)
    pose(o.iMouse,.697+hand,1.037+.43*q,.083+.31*f,0,q*54,21*q)
    local click=ease((age-9.41)/1.91)
    pose(o.iArrow,-.39+.46*click,1.89-.418*click+.16*ease((age-11.28)/.32),-.528)
    pose(o.iMug,-1.191,1.01+q*1.1,.165+.57*q,0,23*q,-56*q)
    pose(o.iSteam,-1.245+.025*sin(t*3),1.311+.021*sin(t*4),.141)
    o.iSteam.active=age<21
    pose(o.iBooks,.66*q,.16*q,-1.19*f,0,-6*q,11*q)
    pose(o.iKeys,.4*q,.51*q,.84*q,11*q,12*q,27*q)
    pose(o.iTower,1.66*f,1.49*f,-1.27*q,-34*q)
    pose(o.iDesk,-.73*f,-1.3*f,1.68*f,15*f,34*f)
    pose(o.iLamp,1.52*f,.32*q,1.04*q,0,0,34*q)
    pose(o.iRoom,0,-1.92*f,-4.37*f,0,0,11*f)
    pose(o.iBed,-1.27*f,2.36*f,1.31*f,0,23*f)
    pose(o.iCase,0,.62*f,0,0,-24*f,10*q)
    pose(o.iScreen,shake*.04,1.74*f,.22*f,0,33*f,-11*q)
    for i=0,5 do
        local channel=o["iCall"..i]
        channel.active=(ending or i==0 or age>=.41+i*.27) and age<23
        pose(channel,0,2.169-i*.112,0)
        local speaking=age<5.43 and 0 or age<8.47 and 2 or age<11.32 and 0 or age<14.22 and 3 or age<17.31 and 1 or 0
        channel:getTransform().scale=Vec3(1,speaking==i and .9+.59*sin(t*26) or .31,1)
        o["opAvatar"..i].active=channel.active
    end
    for i=0,2 do
        local warning=o["iError"..i]
        warning.active=age>=({14.26,16.88,19.63})[i+1] and age<23.65
        pose(warning,shake*.045,.031*q,-q*.24,0,0,shake*4)
    end
    o.iGlow.active=age>19.6 and age<25.2
    o.iFall.active=f>.22
    pose(o.iFall,0,2,3,0,0,f*132)
    for i=0,8 do
        local item=o["iBreak"..i]
        local b=ease((age-21.38-i*.23)/2.28)
        item.active=b>.016
        pose(item,(i%3-1)*b*1.6,1.79+.48*sin(b*5+i),-.21+4.74*b,b*96,b*33,b*68)
    end
end
function I.preview(s,t)
    local o=s.objects
    o.desk.active=true
    o.skyLight:setProperty("Light","intensity",.54)
    room(s,t,true)
    pose(o.iHead,0,1.401+.006*sin(t*3),.872,7+2*sin(t),181+9*sin(t*.77),3*sin(t))
    o.iMouth.active=t>9 and t<11.5 and sin(t*28)>0
end
function I.start(s,ending)
    local o=s.objects
    o.desk.active=true
    if o.hero then o.hero.active=false o.shade.active=false end
    o.skyLight:setProperty("Light","intensity",.29)
    rm.scene.clearFog()
    room(s,0,ending)
    if not ending then
        rm.audio.play(o.iCrash)
        rm.audio.play(o.iChatter)
    end
    view(s,-1.59,1.59,3.65,-4,-20)
end
function I.take(s,t)
    room(s,t,false)
    local a=ease(t/5.4)
    local who,line
    if t<5.43 then
        view(s,-2.63+a*1.91,1.44+a*.56,2.73-a*.49,-1-9*a,-31+a*17,3*(1-a))
        if t>1.89 then who,line="MARCEL","Right, can everyone see the castle?" end
    elseif t<8.47 then
        view(s,.6,1.65,-.11,-2,149)
        who,line="FIN A","Brilliant. Are you ever going to\nfinish a game with it?"
    elseif t<11.32 then
        view(s,-.636,1.714,-.086,-3,-147)
        who,line="MARCEL","Funny. You all got the build?\nAll five of you, click Join."
    elseif t<14.22 then
        view(s,.21,1.86,.79,1,-7)
        who,line="SOGGY","I'm in. Anyone else hear that?"
    elseif t<17.31 then
        view(s,-.18,1.91,.591,4,2)
        who,line="JOSH PB","Why does it say it's importing me?"
    elseif t<19.59 then
        view(s,1.174,1.29,.47,-16,49)
        who,line="MARCEL","It's fine. Hang on. Mouse has gone."
    elseif t<21.13 then
        view(s,-.43,1.88,.967,-2,-12)
        who,line="MARCEL","Just ignore the warn-"
    else
        local b=ease((t-21.1)/4.34)
        view(s,1.41-1.4*b,1.68+.16*sin(b*6),2.83+1.68*b,-7,21-19*b,18*b+sin(t*34)*b*2)
        line=t<24.5 and "warn-    warn-    warn-" or nil
    end
    text(s,who,line,"ENTER / A   Skip")
end
function I.home(s,t)
    room(s,t,true)
    local a=ease(t/6.1)
    view(s,.66+1.18*a,1.85+.27*a,.35+2.85*a,-2-7*a,28-3*a)
    local line="MARCEL   ...ning."
    if t>1.51 then line="JOSH   Six hours in there.\nYou hadn't finished saying warning." end
    if t>4.54 then line="FIN A   So. Did you finish a game?" end
    if t>7.31 then
        view(s,.87,1.67,.076,0,133)
        line="MARCEL   We did."
    end
    text(s,nil,line,"ENTER / A   Credits")
end
return I
