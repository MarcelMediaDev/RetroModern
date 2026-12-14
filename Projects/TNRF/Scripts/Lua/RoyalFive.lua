-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/RoyalFive.lua
--  Description: Fin and the Grand Blanquette in the Orangery.
-- =====================================================================================================================

local Royal={}
local pose,view,text,move,music,stand,shoot,open,phase,checkpoint,beam
function Royal.bind(p,v,t,m,b,a,f,r,h,k,l)
    pose,view,text,move,music,stand,shoot,open,phase,checkpoint,beam=p,v,t,m,b,a,f,r,h,k,l
end
local function ease(x)
    x=math.min(1,math.max(0,x))
    return x*x*(3-2*x)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local function change(h,id)
    h.mode,h.t=id,0
end
local function grow(object,x,y,z)
    object:getTransform().scale=Vec3(math.max(.001,x),math.max(.001,y),math.max(.001,z))
end
local function movement(s,n)
    local g=s.garden
    local h={round=n,broken={},plant={0,0},arm=1,beat=0,number=0,shiver=0,
        x=0,z=1,impact=4,surge=0}
    g.royal=h
    stand(s,0,1)
    change(h,n==1 and "aim" or n==2 and "sow" or "toll")
    music(s,n==1 and 15 or 44)
    shoot(s,n==1 and "queen" or n==2 and "summer" or "five")
end
local display
function Royal.start(s,n)
    local o,g=s.objects,s.garden
    o.glass.active=false
    o.nursery.active=false
    o.crownCourt.active=true
    o.regent.active=true
    o.spade.active=true
    o.glare.active=false
    o.returnRay.active=false
    g.stage=59
    s.hearts=s.bonus and 6 or 5
    s.solved=true
    g.map=false
    rm.scene.setFog(Vec3(.171,.091,.205),10,35)
    o.skyLight:setProperty("Light","intensity",2.13)
    movement(s,n or 1)
    display(s)
    view(s,0,1.28,3.92,6)
end
local function bruise(s,h)
    if s.inv>0 or s.roll>0 then return end
    h.shiver=.42
    s.stun,s.inv=.26,1.16
    s.hearts=s.hearts-1
    s:sound("thunder")
    if s.hearts<=0 then shoot(s,"again") end
end
local function expose(h)
    change(h,"charge")
end
local function hammer(s,h)
    if h.mode=="aim" then
        h.x,h.z=s.x,s.z
        if h.t>=2.24 then
            change(h,"falling")
            cue(s,"zWind")
        end
        return "Lead the fist to a gold seal","Move when the mark turns red"
    elseif h.mode=="falling" then
        if h.t>=.94 then
            change(h,"land")
            h.impact=0
            h.shiver=.29
            cue(s,"zCrush")
            for i=1,2 do
                if (h.x-(i*8-12))^2+(h.z+4.8)^2<2.25 then
                    h.broken[i]=true
                    cue(s,"ratchet")
                end
            end
            if near(s,h.x,h.z,1.96) then bruise(s,h) end
        end
        return "Get clear!","SHIFT / B   Roll"
    else
        if h.t>=1.14 then
            if h.broken[1] and h.broken[2] then expose(h)
            else
                h.arm=3-h.arm
                change(h,"aim")
            end
        end
        return (h.broken[1] and h.broken[2]) and "The seals are gone!" or "Watch the other hand",""
    end
end
local function summer(s,h,dt,act)
    local bed
    for i=1,2 do
        if near(s,i*8-12,-4.8,1.79) then bed=i end
        if h.plant[i]>0 then h.plant[i]=math.min(1,h.plant[i]+dt*1.6) end
    end
    if bed and h.plant[bed]==0 and act then
        h.plant[bed]=.01
        cue(s,"wGrow")
    end
    local shelter=(h.plant[1]>.69 and math.abs(s.x+4)<1.62 or h.plant[2]>.69 and math.abs(s.x-4)<1.62) and s.z> -4.31
    local both=h.plant[1]>0 and h.plant[2]>0
    local task=both and "Shelter behind a hedge" or "Grow two hedges in the green beds"
    local hint=bed and h.plant[bed]==0 and "E / A   Plant" or "Stand south of the leaves"
    if h.mode=="sow" then
        if h.t>=6.84 or both then
            change(h,"flare")
            cue(s,"zWind")
        end
    elseif h.mode=="flare" then
        task=shelter and "Stay in the shade" or "Get behind a hedge!"
        if h.t>=2.31 then
            change(h,"scorch")
            cue(s,"zBurn")
        end
    elseif h.mode=="scorch" then
        local line=-8+13*math.min(1,h.t/1.43)
        task=shelter and "Safe in the shade" or "Here it comes!"
        if math.abs(s.z-line)<.74 and not shelter and not h.burnt then
            h.burnt=true
            bruise(s,h)
        end
        if h.t>1.66 then
            if both and not h.burnt then expose(h) else change(h,"sow") end
            h.burnt=false
        end
    end
    return task,hint
end
local function waltz(s,h)
    -- Five audible beats. Three rings expand from the statue on beats one, three and five.
    local function radius() return h.t*8.4 end
    local dist=math.sqrt(s.x*s.x+(s.z+9)^2)
    if h.mode=="toll" then
        if h.t>=1.19 then
            h.number=h.number+1
            h.beat=h.number*2-1
            h.crossed=false
            change(h,"wave")
            cue(s,"zRing")
        end
    elseif h.mode=="wave" then
        if dist-radius()<.59 and not h.crossed then
            h.crossed=true
            if s.roll>0 then
                h.clean=math.min(2,(h.clean or 0)+1)
                cue(s,"eastChime")
            else bruise(s,h) end
        end
        if h.t>=1.62 then
            if h.number==3 and (h.clean or 0)>=2 then expose(h)
            elseif h.number==3 then
                h.number,h.beat,h.clean=0,0,0
                change(h,"toll")
            else
                h.beat=h.beat+1
                change(h,"toll")
                cue(s,"yTick")
            end
        end
    end
    return "Roll through two rings   "..(h.clean or 0).." / 2","SHIFT / B   Roll     "..math.max(1,h.number).." / 3"
end
local function reflect(s,h,act)
    local x=(h.round-2)*4
    local on=near(s,x,-2.2,1.59)
    if h.mode=="charge" then
        if h.t>=2.31 then
            change(h,"flash")
            cue(s,"eastChime")
        end
        return on and "Wait for the teeth to part" or "Find the silver rose","E / A   Reflect when the light hits"
    elseif h.mode=="flash" then
        if on and act and s.roll<=0 then
            change(h,"return")
            h.shiver=.22
            cue(s,"westChime")
            cue(s,"zCrack")
            stand(s,x,-2.2)
        elseif h.t>=1.86 then
            bruise(s,h)
            change(h,"charge")
        end
        return "Catch the light!","E / A   Raise spade"
    else
        pose(s.objects.hero,x,.081,-2.2,0,180+math.deg(math.atan(x,7)))
        pose(s.objects.arm3,.297,1.49,0,-121)
        if h.t>=1.82 then
            if h.round==3 then
                music(s,45)
                cue(s,"zCrush")
                shoot(s,"fall")
            else
                checkpoint(s,262+h.round,false)
                movement(s,h.round+1)
            end
        end
        return "The teeth are cracking!",""
    end
end
local function play(s,dt,act,cancel)
    local h=s.garden.royal
    if h.mode~="return" then move(s,dt,cancel) end
    h.t=h.t+dt
    h.shiver=math.max(0,h.shiver-dt)
    h.impact=h.impact+dt
    local task,hint
    if h.mode=="charge" or h.mode=="flash" or h.mode=="return" then task,hint=reflect(s,h,act)
    elseif h.round==1 then task,hint=hammer(s,h)
    elseif h.round==2 then task,hint=summer(s,h,dt,act)
    else task,hint=waltz(s,h) end
    local tilt=h.shiver*math.sin(s.time*47)
    if h.mode=="return" then
        local q=ease(h.t/1.8)
        view(s,(2-h.round)*(3.71-2.33*q),3.64-1.41*q,3.16-6.8*q,3+5*q,(2-h.round)*14,tilt*4)
    else
        view(s,s.x*.26,10.66+tilt*.314,8.97+s.z*.19,-37.4,0,tilt*1.93)
    end
    text(s,nil,task,hint,"HP "..s.hearts.."   GRAND BLANQUETTE   "..h.round.." / 3")
end
display=function(s)
    local h,o,t=s.garden.royal,s.objects,s.time
    local shot=s.phase=="gardenShot" and s.garden.shot or ""
    local a=shot~="" and s.clock or 0
    local rise=shot=="queen" and ease((a-2.74)/3.22) or 1
    local fall=shot=="fall" and ease((a-1.28)/3.68) or 0
    local hit=h.mode=="return" and shot=="" and 1 or 0
    local recover=h.mode=="charge" or h.mode=="flash" or h.mode=="return"
    local grin=h.mode=="flash" or h.mode=="scorch"
    local y=-6.8*(1-rise)-6.8*fall+.147*math.sin(t*2.43)
    local yaw=-2.72*s.x
    local wobble=(hit*8+fall*9)*math.sin(t*19)
    o.regent.active=fall<1
    o.zBossRing.active=fall<1
    pose(o.regent,0,y,-11,0,yaw,wobble)
    pose(o.zBossRing,0,y,-11,0,yaw,wobble)
    pose(o.royalEyes,s.x*.041,.079*math.sin(t*3.7),0)
    pose(o.teeth,0,-.189*math.abs(math.sin(t*5.6))-(grin and .621 or hit*.68)-fall*1.82,fall*3.11,0,0,wobble*1.3)
    pose(o.zCrowd,0,.14*math.abs(math.sin(t*(hit==1 and 9 or 3))),0)
    pose(o.zDust,.91*math.sin(t*.41),.43*math.cos(t*.54),.83*math.sin(t*.51))
    o.zRain.active=shot~="" or hit==1
    pose(o.zRain,math.sin(t),-.87*((t*1.13)%2),.63*math.cos(t),0,6*math.sin(t*.35))
    o.zHusk.active=fall>0
    pose(o.zHusk,0,-2*(1-fall),-11)
    o.zOak.active=fall>0
    pose(o.zOak,0,0,-11)
    local spring=ease((a-4.1)/2.82)
    grow(o.zOak,spring,spring,spring)
    o.zDawn.active=fall>0
    pose(o.zDawn,0,4.36,-11.96,0,0,t*11)
    o.zFriend.active=shot=="fall" and a>=6.77
    if o.zFriend.active then
        local q=ease((a-6.77)/2.73)
        pose(o.zFriend,5.62-4.23*q,.057+.082*math.abs(math.sin(12*t))*(1-q),-9+2.35*q,0,-60-27*q,2.1*math.sin(t*2))
    end
    local pound=h.round==1 and not recover and shot~="fall"
    local slam=h.mode=="falling"
    for i=1,2 do
        local f=2*i-3
        local x,z=f*4.16,-9.19
        local v=1.85+.254*math.sin(t*2+i)
        local reach=0
        if pound and i==h.arm and shot=="" then
            if slam then reach=1 v=5.57*(1-ease((h.t-.51)/.4))
            elseif h.mode=="land" then reach=1-ease((h.t-.32)/.79) v=1.85*(1-reach)
            else reach=ease(h.t/2.24) v=2.01+3.56*ease(h.t/2.24) end
        end
        local fist=o["zFist"..i]
        fist.active=fall<1
        pose(fist,x+(h.x-x)*reach,v-6*(1-rise)-6*fall,z+(h.z-z)*reach,0,-f*16,-f*14*(1-reach))
        local seal=o["zLock"..i]
        seal.active=pound and not h.broken[i]
        pose(seal,4*f,0,-4.8,0,t*19)
        local planted=h.round==2 and not recover
        o["zBed"..i].active=planted
        pose(o["zBed"..i],4*f,0,-4.8)
        local shrub=o["zIvy"..i]
        shrub.active=planted and h.plant[i]>0
        pose(shrub,4*f,0,-4.8,0,0,3*math.sin(t*3))
        grow(shrub,1,h.plant[i],1)
        o["zRing"..i].active=shrub.active
        pose(o["zRing"..i],4*f,0,-2.87,0,t*63)
        o["zBell"..i].active=h.round==3 and fall<1
        pose(o["zBell"..i],4*f,4.54+.3*math.sin(5*t),-9,0,0,24*math.cos(4*t))
    end
    o.zTrack.active=pound and h.mode=="aim" and shot==""
    pose(o.zTrack,h.x,0,h.z,0,t*53)
    o.zMark.active=pound and slam and shot==""
    pose(o.zMark,h.x,0,h.z,0,t*(slam and 232 or 51))
    local r=1.24+.11*math.sin(t*24)
    grow(o.zMark,r,1,r)
    o.zSmash.active=h.impact<.68
    local d=ease(h.impact/.68)
    pose(o.zSmash,h.x,math.sin(d*math.pi)-d*d,h.z,0,d*26)
    grow(o.zSmash,1+d,.98-d,1+d)
    o.zArc.active=h.mode=="flare"
    pose(o.zArc,0,.19,-7.82+.21*math.sin(t*16))
    o.zVeil.active=h.mode=="scorch"
    local line=-8+13*math.min(1,h.t/1.43)
    pose(o.zVeil,0,0,line)
    for i=1,2 do
        local side=o["zWing"..i]
        side.active=o.zVeil.active and (h.plant[i]<=.69 or line< -4.31)
        pose(side,0,0,line)
    end
    for i=0,4 do
        local b=o["zBeat"..i]
        b.active=h.round==3 and not recover
        pose(b,(i-2)*1.6,.14,-6,0,t*41)
        local k=i<h.beat and .61 or .28
        grow(b,k,k,k)
    end
    o.zWave.active=h.mode=="wave"
    pose(o.zWave,0,.035,-9)
    grow(o.zWave,h.t*8.4,1,h.t*8.4)
    for i=1,3 do
        local pad=o["glassPad"..(i-1)]
        pad.active=recover and h.round==i and shot==""
        pose(pad,(i-2)*4,.047,-2.2,0,t*51)
    end
    local x=(h.round-2)*4
    o.zTarget.active=recover and shot==""
    pose(o.zTarget,x,.128,-2.2,0,t*116)
    local light=(h.mode=="flash" or hit==1) and shot==""
    o.glare.active=light
    o.returnRay.active=hit==1
    o.zFlare.active=light
    o.zShield.active=light
    if light then
        beam(o.glare,0,-9,x,-2.2,1.56)
        beam(o.returnRay,x,-2.2,0,-9,1.83)
        local u=hit==1 and 1-ease(h.t/.8) or ease(h.t/.48)
        pose(o.zFlare,x*u,2.12-.52*u,-9+6.8*u,0,0,t*182)
        pose(o.zShield,x,1.59,-2.2,0,0,-t*138)
    end
    o.zGold.active=shot=="fall" and a>4 and a<7
    pose(o.zGold,0,1.21+1.86*(a-4),-10.63,0,t*125)
    o.zHalo.active=shot=="queen" and a>5.13
    pose(o.zHalo,0,6.56,-10.94,0,t*84)
end
local function film(s,act)
    local g,o,t=s.garden,s.objects,s.clock
    local h=g.royal
    local duration=5.31
    local title,line
    o.bar0.active=true
    o.bar1.active=true
    if g.shot=="queen" then
        duration=14.48
        if t<2.74 then
            view(s,-1.42+.48*t,.29,1.63-t*.93,9,-5)
        elseif t<6.67 then
            local u=ease((t-2.74)/3.93)
            view(s,3.84-2*u,.72+.93*u,-2.21+1.52*u,4+9*u,21-11*u,1.28*math.sin(21*t)*(1-u))
            if not h.awake then cue(s,"zCrush") h.awake=true end
        elseif t<10.64 then
            local u=ease((t-6.67)/3.97)
            view(s,-2.01+u*2,3.4+.42*u,1.78-1.61*u,2,-9+9*u)
            title="THE GRAND BLANQUETTE"
            line="You may now admire the border."
            if not h.spoke then cue(s,"zSpeak") h.spoke=true end
        else
            view(s,-2.44+.12*(t-10.6),1.58,3.52,-3,-42+1.39*(t-10.6))
            pose(o.hero,0,.057,1,0,8+6*math.sin(t*2))
            line="FIN A   I preferred it when it was gravel."
        end
    elseif g.shot=="summer" then
        local u=ease(t/duration)
        view(s,4.61-8.61*u,5.61+2.24*u,3.47,-23,22-42*u)
        line=t<2.59 and "No shade in my garden." or "FIN A   We'll see about that."
    elseif g.shot=="five" then
        local u=ease(t/duration)
        view(s,-3.46+u*3.4,2.8+u,-3.01-.86*u,4,-23+23*u)
        line=t<2.51 and "One last dance." or "Roll through the rings as they reach you."
    elseif g.shot=="again" then
        view(s,0,6.81,6.24,-21)
        text(s,"STONE COLD","Retry this movement","ENTER / A   Retry")
        if act then Royal.start(s,h.round) end
        return
    else
        duration=23.74
        local fall=ease((t-1.28)/3.68)
        o.spade.active=false
        pose(o.arm3,.297,1.49,0)
        o.skyLight:setProperty("Light","intensity",2.13+1.29*fall)
        rm.scene.setFog(Vec3(.171+.54*fall,.091+.447*fall,.205+.18*fall),10,35)
        if t<4.21 then
            view(s,1.31-.31*t,2.61+.42*t,-1.12-.54*t,1-12*fall,8-2*t,1.8*math.sin(t*18))
            if t>1.41 then line="FIN A   Shall I pop those in a glass?" end
        elseif t<7.48 then
            local u=ease((t-4.21)/3.27)
            view(s,2.12-u,1.63+.69*u,-4.2+2*u,2+9*u,17-10*u)
            if not h.bloom then cue(s,"wGrow") h.bloom=true end
        elseif t<11.63 then
            local u=ease((t-7.48)/4.15)
            pose(o.hero,4-5.31*u,.06+.09*math.abs(math.sin(t*12)),-2.2-4.39*u,0,222-98*u)
            pose(o.leg1,-.121,.957,0,32*math.sin(12*t))
            pose(o.leg3,.121,.957,0,-32*math.sin(12*t))
            view(s,.02,2.61,3.11-3.66*u,-10)
            line="MARCEL   Fin?  You all right?"
        else
            local u=ease((t-11.63)/1.23)
            pose(o.leg1,-.121,.957,0)
            pose(o.leg3,.121,.957,0)
            pose(o.hero,-1.31,.061,-6.59,0,124+47*u,1.38*math.sin(t*3))
            if t<15.54 then
                view(s,-.64,1.68,-8.02,-4,-10)
                line="FIN A   I only put that in yesterday."
            elseif t<19.19 then
                view(s,1.05,1.58,-2.86,-2,13)
                line="MARCEL   That's not yesterday's tree."
            else
                local b=ease((t-19.19)/4.55)
                view(s,-.21+.42*b,1.46+1.83*b,-2.51+3.55*b,1+b*1.51,0)
                line=t<22.17 and "FIN A   No. It's tomorrow's." or nil
            end
        end
    end
    text(s,nil,line,"ENTER / A   Skip",title)
    if act or t>=duration then
        if g.shot=="fall" then
            o.regent.active=false
            o.zBossRing.active=false
            o.zFriend.active=false
            o.zRain.active=false
            o.zHalo.active=false
            o.zGold.active=false
            pose(o.zDawn,0,4.36,-11.96)
            o.zHusk.active=true
            o.zOak.active=true
            o.zDawn.active=true
            pose(o.zHusk,0,0,-11)
            pose(o.zOak,0,0,-11)
            grow(o.zOak,1,1,1)
            o.skyLight:setProperty("Light","intensity",3.42)
            rm.scene.setFog(Vec3(.711,.538,.385),10,35)
            for i=1,2 do o["zFist"..i].active=false o["zBell"..i].active=false end
            stand(s,0,-6.2)
            o.prize.active=true
            s.garden=nil
            music(s,2)
            phase(s,"reward")
        else
            stand(s,0,1)
            open(s)
        end
    end
end
function Royal.update(s,dt,act,cancel)
    if s.phase=="gardenShot" then film(s,act)
    elseif rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
    else
        s.saved=math.max(0,s.saved-dt)
        play(s,math.min(dt,.075),act or rm.input.wasKeyPressed("Q") or rm.input.wasGamepadPressed("North"),cancel)
    end
    if s.garden then display(s) end
end
return Royal
