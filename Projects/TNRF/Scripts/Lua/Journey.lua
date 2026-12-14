-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Journey.lua
--  Description: The incident, the six roads and the return beneath Highcastle.
-- =====================================================================================================================

local J = {}
local Cut = require("LanternCut")
local Bus = require("LastBus")
local Water = require("LowWater")
local Downs = require("Larkspur")
local Incident = require("Incident")
local Midnight = require("Midnight")
local Finale = require("SeventhVoice")
local Mountain = require("EternalDelays")
local Quiet = require("Stillwater")
local Rift = require("Rift")
local Night = require("Incognito")
local Garden = require("Glasshouse")
local Clock = require("Clockwater")
local names = {[0]="CASTLE ROAD","PATTERDALE SWAMP","BLANQUETTE GARDENS","FUTA WORLD",
    "THE RIFT","THE QUIET PLACE","ETERNAL DELAYS","THE DEVELOPER","HOME"}
local cast = {[0]="MARCEL","JOSH PB","FIN A","SOGGY","GEORGE","FIN B","MARCEL","ALL SIX"}
local foes = {[0]="LOOSE TROLLEY","THE LANDLORD","GRAND BLANQUETTE","THE ALGORITHM",
    "HARDSTUCK KING","THE OVERTHINKER","FINAL FINAL BUILD","THE DEVELOPER"}
local greeting = {
    [0]="ATTENDANT   Mind the puddle.\nMARCEL   Where does it end?\nATTENDANT   Scotland.",
    "",
    "FIN A   The statues follow the light.\nEven when I close my eyes.",
    "SOGGY   Don't touch my browser history.\nMARCEL   It's a listed building.",
    "GEORGE   Three lanes. One crown.\nNobody here remembers who started it.",
    "FIN B   ...\nHe hands you a stick.\nSomehow it feels important.",
    "MARCEL   I built this bridge last week.\nWhy's the other half dated tomorrow?",
    "MARCEL   That's my desk.\nSOGGY   Which one?\nMARCEL   All of them."
}
local reward = {
    [0]="JOSH PB   Oi! Up here!\nThe top deck's still dry!",
    "JOSH PB   First one's ours.\nLet's get the others.",
    "FIN A   Get everyone back here.\nI want to see what grows.",
    "SOGGY   It predicted every choice.\nExcept coming back for you.",
    "GEORGE   He surrendered.\nNobody had ever let him before.",
    "FIN B   ...\nFor once, nobody fills the silence.",
    "MARCEL   There's a recording of the call.\nIt starts six minutes before I rang.",
    "THE DEVELOPER   Start over?\nMARCEL   No. We're finishing this one."
}
local tools = {"SCANNER","SHOVEL","PINK STAFF","CHAINED MOUSE","THE STICK","KEYBOARD","EXIT KEY"}
local patterns = {[4]={0,1,2},[5]={1,2,0},[6]={2,0,1},[7]={0,1,2,2,1,0}}
local prompts = {"Scan the pumps","Plant the mirrors","Train the feed","Link the lanes",
    "Strike on the hush","Compile the bridge","Turn the six teeth"}
local function clamp(x,a,b) return math.max(a,math.min(x,b)) end
local function smooth(t)
    t=clamp(t,0,1)
    return t*t*(3-2*t)
end
local function pose(obj,x,y,z,pitch,yaw,roll)
    local tr=obj:getTransform()
    tr.position=Vec3(x,y,z)
    tr.rotation=Quat.fromEuler(pitch or 0,yaw or 0,roll or 0)
end
local function view(s,x,y,z,pitch,yaw,roll)
    s.camera.position=Vec3(x,y,z)
    s.camera.rotation=Quat.fromEuler(pitch or 0,yaw or 0,roll or 0)
end
local function label(s,key,value)
    value=value or ""
    if s.labels[key]==value then return end
    s.labels[key]=value
    local item=s.objects[key]
    item.active=value~=""
    if item.active then item:setProperty("UiText","text",value) end
end
local Cinema=require("Cinema")
local function text(s,h,c,b,status,area)
    if Cinema.present(s,h,c,b) then h,c,b,status,area=nil,nil,nil,nil,nil end
    if b and string.find(b,"Skip",1,true) then b=nil end
    if s.stage=="Larkspur" or s.stage=="Highcastle" then
        local visible=s.phase=="downsWalk" or s.phase=="walk" or s.phase=="fight" or s.phase=="market"
        for i=0,5 do
            s.objects["Life"..i].active=visible and i<s.hearts
            s.objects["EmptyLife"..i].active=visible and i>=s.hearts and i<(s.bonus and 6 or 5)
        end
    end
    local playing=s.mode=="adventure" and not s.objects.bar0.active
    s.objects.wash.active=playing and c~=nil and c~=""
    s.objects.ribbon.active=playing and status~=nil and status~=""
    label(s,"heading",h)
    label(s,"caption",c)
    label(s,"hint",b)
    label(s,"status",status)
    label(s,"area",area)
end
Incident.bind(pose,view,text)
local Books=require("Books")
local checkpoint=Books.checkpoint
local function clearOmens(o)
    if not o.ward then return end
    o.ward.active=false
    o.afterimage.active=false
    for j=0,5 do
        if o.zone7 then o["echo"..j].active=false end
        o["fall"..j].active=false
    end
end
local function phase(s,id)
    if id~="fight" and id~="pause" then clearOmens(s.objects) end
    s.phase,s.clock=id,0
    if id=="talk" then rm.audio.play(s.objects["voice"..math.min(s.n,6)]) end
    if id=="reward" then rm.audio.play(s.objects.sfx2) end
    local cinema=id~="court" and id~="tidePlay" and id~="walk" and id~="cross" and id~="puzzle" and id~="fight" and id~="downs" and id~="river"
    s.objects.bar0.active=cinema
    s.objects.bar1.active=cinema
end
local function volume(obj,v) obj:setProperty("AudioSource","volume",v) end
local function music(s,index)
    if s.track==index then return end
    if s.track then rm.audio.stop(s.objects["track"..s.track]) end
    s.track=index
    if index then rm.audio.play(s.objects["track"..index]) end
end
local function clearStage(s)
    if s.objects.relief then Cut.clear(s) end
    if s.objects.coach then Bus.clear(s) end
    if s.objects.lark then Downs.clear(s) end
    if s.objects.mere then Water.clear(s) end
    if s.objects.reach then Clock.clear(s) end
    if s.objects.glass then Garden.clear(s) end
    if s.objects.seventh then Finale.clear(s) end
    if s.objects.peaks then Mountain.clear(s) end
    if s.objects.hush then Quiet.clear(s) end
    if s.objects.rift then Rift.clear(s) end
    if s.objects.canal then Night.clear(s) end
    clearOmens(s.objects)
    local o=s.objects
    o.hatch.active=false
    o.homeBirds.active=false
    o.homePilot.active=false
    o.homeTaxi.active=false
    o.homeDibble.active=false
    for i=1,6 do o["fair"..i].active=false end
    if o.desk then for j=0,2 do o["monitor"..j].active=false end end
    for _,key in ipairs({"halo","warning","stars","prize","pulse","gate","foe","friend","raft"}) do o[key].active=false end
    for j=0,2 do
        for _,base in ipairs({"bloom","lane","step","pad","beam"}) do o[base..j].active=false end
    end
    for j=0,5 do o["ally"..j].active=false end
end
local function company(s,count)
    local o=s.objects
    for j=1,6 do
        o["shining"..j].active=j<=count
        o["shining"..j]:getTransform().scale=Vec3(1,1,1)
        o["fair"..j].active=j<=count
    end
    o.homeBirds.active=count>=5
    pose(o.homeBirds,-2.91,.012,-9.68,0,28)
    o.homePilot.active=count>=1
    o.homeDibble.active=count>=2
    o.homeTaxi.active=count>=3
    pose(o.homePilot,3.14,.018,-5.42,0,-49)
    pose(o.homeDibble,-3.15,.02,-6.21,0,42)
    o.homeDibble:getTransform().scale=Vec3(.64,.64,.64)
    pose(o.homeTaxi,3.36,1.42,-9.4,0,90)
    o.homeTaxi:getTransform().scale=Vec3(.37,.37,.37)
    for j=0,5 do
        local actor=s.objects["ally"..j]
        actor.active=j>0 and j<=count or (j==0 and count==6)
        local x=(j%2==0 and -1 or 1)*(1.54+1.63*math.floor(j/2))
        pose(actor,x,.045,-.38*math.abs(x),0,-x*5)
    end
end
local function show(s,i)
    if i==0 then rm.scene.setFog(Vec3(.075,.119,.18),11,112)
    elseif i==7 then rm.scene.clearFog()
    elseif i==1 or i==5 then rm.scene.setFog(Vec3(.052,.124,.146),7,41)
    elseif i==2 then rm.scene.setFog(Vec3(.32,.129,.15),9,45)
    elseif i==4 then rm.scene.setFog(Vec3(.28,.064,.037),9,44)
    elseif i==6 then rm.scene.setFog(Vec3(.26,.33,.43),8,48)
    else rm.scene.setFog(Vec3(.081,.037,.145),9,47) end
    local o=s.objects
    clearStage(s)
    for j=0,7 do
        if o["zone"..j] then o["zone"..j].active=i==j end
        o["tool"..j].active=i==j
        o["enemy"..j].active=i==j
        if j<=6 then o["guest"..j].active=j==math.min(6,i) end
        if j<6 then o["body"..j].active=j==((i<6 and i or 0)) end
    end
    o.sky.active=i==0
    o.hero.active=true
    o.shade.active=true
    pose(o.arm1,-.297,1.49,0)
    pose(o.arm3,.297,1.49,0)
    pose(o.leg1,-.121,.957,0)
    pose(o.leg3,.121,.957,0)
    if o.desk then o.desk.active=false end
    o.skyLight:setProperty("Light","intensity",i==0 and 4.4 or 2.75)
end
local chapter,travel=Books.chapter,Books.travel
local function enter(s,i,solved,skip,localStage)
    if s.stage~=chapter[i] then
        travel(s,chapter[i],skip and 2 or 1)
        return
    end
    rm.scene.setRenderBudget(i==0 and 720 or 0)
    if i==8 then
        volume(s.objects.hall,0)
        s.n=8
        music(s,32)
        show(s,0)
        company(s,6)
        s.objects.friend.active=false
        s.objects.foe.active=false
        s.objects.prize.active=false
        phase(s,"credits")
        return
    end
    local o=s.objects
    s.n,s.solved=i,solved
    s.camTurn,s.visibleSkill,s.previous=0,0,nil
    music(s,solved and 8 or i)
    show(s,i)
    if solved and i==0 then
        o.sky.active=false
        o.zone0.active=false
        o.zone1.active=true
        o.skyLight:setProperty("Light","intensity",2.75)
        rm.scene.setFog(Vec3(.052,.124,.146),7,41)
    end
    if not solved and i>0 and i<6 then o.body0.active=true o["body"..i].active=false end
    s.x,s.z,s.yaw=0,solved and -2.3 or 11,180
    s.lit,s.special,s.lap={},0,0
    s.progress,s.hearts,s.life=0,5,i==0 and 1 or (i==7 and 6 or 3)
    if s.bonus then s.hearts=6 end
    s.walk,s.roll,s.inv,s.swing,s.cool,s.wave=0,0,0,0,0,0
    s.ex,s.ez,s.think,s.attack=0,-8,1.2,"watch"
    s.notice,s.stun,s.lock=nil,0,false
    o.prize.active=false
    o.pulse.active=false
    o.friend.active=not solved
    if i==1 and not solved then
        o.friend.active=false
        o.tool1.active=false
    end
    pose(o.friend,0,0,7)
    pose(o.hero,s.x,0,s.z,0,180)
    pose(o.shade,s.x,0,s.z)
    o.gate.active=i>1 and not solved
    pose(o.gate,0,0,-.8)
    o.raft.active=i==1 or (i==0 and solved)
    pose(o.raft,0,solved and -.34 or -1,0)
    o.foe.active=solved
    pose(o.foe,0,0,-8)
    for j=0,2 do
        o["pad"..j].active=i>1 and not solved
        o["beam"..j].active=false
    end
    volume(o.score,0)
    volume(o.hall,i==5 and .16 or 0)
    volume(o.wind,.049)
    if i==0 and not solved and localStage~=174 then
        Downs.start(s,localStage or 160)
        return
    end
    if i==7 then
        Finale.start(s,solved and 158 or localStage or 150)
        return
    end
    if i==6 then
        Mountain.start(s,solved and 146 or localStage or 120)
        return
    end
    if i==5 then
        volume(o.hall,0)
        Quiet.start(s,solved and 102 or localStage or 90)
        return
    end
    if i==4 then
        Rift.start(s,solved and 87 or localStage or 80)
        return
    end
    if i==3 then
        Night.start(s,solved and 68 or localStage or 60)
        return
    end
    if i==2 then
        Garden.start(s,solved and 59 or localStage or 45)
        return
    end
    phase(s,solved and "fight" or (skip and "walk" or "arrival"))
    view(s,0,4.5,s.z+6.1,-19)
end
Midnight.bind(pose,view,text,phase,checkpoint,Incident)
function J.arrive(s,ticket)
    s.slot=ticket%10
    s.preview=s.slot<1 or s.slot>3
    if s.preview then s.slot=1 end
    local kind=math.floor(ticket/10)
    if not s.preview and kind==0 then s.fade=1.52 end
    local o=s.objects
    Books.readBooks(s)
    local f=s.slots[s.slot]
    s.n,s.saved,s.labels,s.bonus=0,0,{},f.cat or false
    rm.scene.setSmoothRendering(true)
    rm.scene.setRenderBudget(720)
    if s.stage=="Marcel" then
        if kind==3 then s.fade=.86 end
        Midnight.begin(s,kind==3 and 333 or kind==1 and 332 or f.opening or 332)
        return
    end
    if s.stage=="Larkspur" then
        o.hero.active=true
        o.body0.active=true
        o.shade.active=true
        s.hearts,s.ex,s.ez,s.lock,s.camTurn=5,0,-8,false,0
        Downs.start(s,kind==0 and f.downs or 160)
        if kind==1 or s.preview then
            s.fade=1.52
            Downs.wake(s)
        end
        return
    end
    local n=0
    for i=0,7 do if s.stage==chapter[i] then n=i end end
    if kind~=0 or s.preview then
        enter(s,n,false,kind==2,n==0 and 174 or nil)
        return
    end
    enter(s,f.chapter,f.solved,true,f.garden or f.night or f.rift or f.quiet or f.mountain or f.finale or f.downs or (f.reach and 174))
    if f.court then Water.afterRent(s) end
    if f.cut then Cut.start(s,f.cut) end
    if f.bus then Bus.start(s,f.bus) end
    if f.water then Water.start(s,f.water) end
    if f.reach then Clock.start(s,f.reach) end
end
local function incident(s,confirm)
    local t,o=s.clock,s.objects
    if confirm then travel(s,"Larkspur",2) return end
    Incident.take(s,t)
    local a=smooth((t-22.87)/2.18)
    volume(o.hall,.21*(1-a))
    o.flare.active=a>0
    o.flare:setProperty("UiPanel","opacity",a)
    if t>=25.22 then travel(s,"Larkspur",1) end
end

local function distance(x,z) return math.sqrt(x*x+z*z) end
local function pressed(key,button)
    return rm.input.wasKeyPressed(key) or rm.input.wasGamepadPressed(button)
end
local function held(key,arrow,button)
    return rm.input.isKeyDown(key) or rm.input.isKeyDown(arrow) or rm.input.isGamepadDown(button)
end
local function effect(s,x,z)
    s.wave=.42
    pose(s.objects.pulse,x,.095,z)
    s.objects.pulse.active=true
end
local function move(s,dt,cancel)
    local o=s.objects
    local dx,dz=rm.input.leftStick()
    if distance(dx,dz)<.2 then dx,dz=0,0 end
    if held("A","Left","DpadLeft") then dx=-1 end
    if held("D","Right","DpadRight") then dx=1 end
    if held("W","Up","DpadUp") then dz=-1 end
    if held("S","Down","DpadDown") then dz=1 end
    local length=distance(dx,dz)
    if length>1 then dx,dz=dx/length,dz/length end
    if s.phase=="fight" and pressed("Tab","LeftShoulder") then s.lock=not s.lock end
    if s.bus and s.bus.stage==176 then dx,dz=-dx,-dz end
    if s.roll<=0 and s.swing<=0 and s.stun<=0 then
        if length>0 then s.yaw=math.deg(math.atan(dx,dz)) end
        if not (s.bus and s.bus.stage==176) and not (s.quiet and s.quiet.stage>=94 and s.quiet.stage<98) and (cancel or rm.input.wasKeyPressed("LeftShift")
            or (not s.vale and not s.downs and rm.input.wasGamepadPressed("RightShoulder"))) then
            if length==0 then
                local facing=math.rad(s.yaw-(s.downs and s.downs.pan or s.vale and s.vale.pan or 0))
                dx,dz=math.sin(facing),math.cos(facing)
            end
            s.roll,s.rx,s.rz,s.inv=.35,dx,dz,.42
            s:sound("turn")
        end
    end
    if s.roll>0 then dx,dz=s.rx,s.rz end
    if s.lock and s.phase=="fight" then s.yaw=math.deg(math.atan(s.ex-s.x,s.ez-s.z)) end
    if s.phase=="fight" and s.n~=1 and s.camTurn>0 then
        local angle=math.rad(s.camTurn*81)
        dx,dz=dx*math.cos(angle)+dz*math.sin(angle),dz*math.cos(angle)-dx*math.sin(angle)
        if length>0 and not s.lock then s.yaw=math.deg(math.atan(dx,dz)) end
    end
    if s.phase=="fight" and s.n~=1 and s.attack=="rest" and distance(s.x-s.ex,s.z-s.ez)<2.05
        and (s.x-s.ex)*dx+(s.z-s.ez)*dz<0 then dx,dz=0,0 end
    local speed=s.stun>0 and 0 or s.roll>0 and 10 or s.swing>0 and 2.4 or 5.8
    local limit=s.phase=="walk" and (s.n==0 and -9 or 8.1) or s.phase=="puzzle" and 1.45 or -11.8
    if s.downs then
        local a=math.rad(s.downs.pan)
        local u,v=dx*math.cos(a)+dz*math.sin(a),dz*math.cos(a)-dx*math.sin(a)
        if length>0 and s.roll<=0 and s.swing<=0 then s.yaw=math.deg(math.atan(u,v)) end
        local x,z=s.x+u*speed*dt,s.z+v*speed*dt
        if Downs.bounds(s,x,s.z) then s.x=x end
        if Downs.bounds(s,s.x,z) then s.z=z end
    elseif s.vale then
        local a=math.rad(s.vale.pan)
        local u,v=dx*math.cos(a)+dz*math.sin(a),dz*math.cos(a)-dx*math.sin(a)
        if length>0 then s.yaw=math.deg(math.atan(u,v)) end
        local x,z=s.x+u*speed*dt,s.z+v*speed*dt
        if Clock.bounds(s,x,s.z) then s.x=x end
        if Clock.bounds(s,s.x,z) then s.z=z end
    elseif s.finale then
        local x,z=s.x+dx*speed*dt,s.z+dz*speed*dt
        if Finale.bounds(s,x,s.z) then s.x=x end
        if Finale.bounds(s,s.x,z) then s.z=z end
    elseif s.mountain then
        local x,z=s.x+dx*speed*dt,s.z+dz*speed*dt
        if Mountain.bounds(s,x,s.z) then s.x=x end
        if Mountain.bounds(s,s.x,z) then s.z=z end
    elseif s.quiet then
        local x,z=s.x+dx*speed*dt,s.z+dz*speed*dt
        if Quiet.bounds(s,x,s.z) then s.x=x end
        if Quiet.bounds(s,s.x,z) then s.z=z end
    elseif s.rift then
        local x,z=s.x+dx*speed*dt,s.z+dz*speed*dt
        if Rift.bounds(s,x,s.z) then s.x=x end
        if Rift.bounds(s,s.x,z) then s.z=z end
    elseif s.night then
        local x,z=s.x+dx*speed*dt,s.z+dz*speed*dt
        if Night.bounds(s,x,s.z) then s.x=x end
        if Night.bounds(s,s.x,z) then s.z=z end
    elseif s.garden then
        local x,z=s.x+dx*speed*dt,s.z+dz*speed*dt
        if Garden.bounds(s,x,s.z) then s.x=x end
        if Garden.bounds(s,s.x,z) then s.z=z end
    elseif s.bus then
        local pace=s.bus.stage==176 and .71 or 1
        Bus.step(s,dx*speed*pace,dz*speed*pace,dt)
    elseif s.water then
        local x,z=s.x+dx*speed*dt,s.z+dz*speed*dt
        if Water.walkable(s,x,s.z) then s.x=x end
        if Water.walkable(s,s.x,z) then s.z=z end
    else
        s.x=clamp(s.x+dx*speed*dt,-5.15,5.15)
        s.z=clamp(s.z+dz*speed*dt,limit,s.solved and s.n>0 and -.3 or 12.6)
    end
    local stride=math.min(length,1)
    local bodyYaw=s.yaw
    local bank=0
    if s.downs or s.vale then
        local old=s.bodyYaw or s.yaw
        local turn=(s.yaw-old+180)%360-180
        s.bodyYaw=old+turn*(1-math.exp(-dt*21))
        s.stride=(s.stride or 0)+(stride-(s.stride or 0))*(1-math.exp(-dt*17))
        bank=clamp(turn*.117,-9,9)*s.stride
        stride,bodyYaw=s.stride,s.bodyYaw
    end
    local prevStep=math.floor(s.walk/math.pi)
    s.walk=s.walk+dt*stride*11
    if (s.water or s.downs or s.bus) and s.roll<=0 and prevStep~=math.floor(s.walk/math.pi) then rm.audio.play(o.clickStep) end
    local step=math.sin(s.walk)*stride
    local strike=math.sin(math.pi*s.swing/.32)
    local spin=s.roll>0 and (1-s.roll/.35)*360 or 0
    local height=s.downs and Downs.ground(s.x,s.z) or s.vale and Clock.ground(s) or s.mountain and Mountain.ground(s) or 0
    pose(o.hero,s.x,height+.05+math.abs(step)*.09+.55*math.abs(math.sin(math.rad(spin))),s.z,
        spin,bodyYaw+strike*58,s.stun>0 and -22 or bank)
    pose(o.shade,s.x,height+.047,s.z)
    pose(o.leg1,-.121,.957,0,step*36)
    pose(o.leg3,.121,.957,0,-step*36)
    pose(o.arm1,-.297,1.49,0,-step*33)
    pose(o.arm3,.297,1.49,0,step*33-69*strike,-64*strike,18*strike)
    local follow=s.phase=="fight" and .37 or 0
    local camZ=math.max(s.z,s.ez or -8)
    local wide=s.phase=="puzzle" and 1 or 0
    view(s,s.x*(.84-follow-.44*wide)+s.ex*follow,5.23+follow*4+wide*1.35,
        camZ+6.5+wide*1.6,-24-follow*19-5*wide)
    if s.phase=="fight" then
        local close=1-smooth((distance(s.x-s.ex,s.z-s.ez)-1)/4)
        local target=s.attack=="rest" and close*(1-smooth((s.z-s.ez)/2)) or 0
        s.camTurn=s.camTurn+(target-s.camTurn)*(1-math.exp(-dt*7))
        local tilt=s.camTurn
        local mid=(s.x+s.ex)*.5
        local depth=(s.z+s.ez)*.5
        view(s,mid+7*math.sin(tilt*1.42),7.5,depth+7*math.cos(tilt*1.42),-41,tilt*81)
    end
    for _,k in ipairs({"inv","swing","roll","cool","stun","wave"}) do s[k]=math.max(0,s[k]-dt) end
    if s.wave>0 then
        local size=.22+(.42-s.wave)*5
        o.pulse:getTransform().scale=Vec3(size,1,size)
    else o.pulse.active=false end
end
Cut.bind(pose,view,text,phase,checkpoint,music,function(s,code)
    Water.start(s,code)
    phase(s,"waterFilm")
    s.water.shot="shop"
    rm.audio.play(s.objects.eastChime)
end)
Bus.bind(pose,view,text,phase,checkpoint,move,music,Water.start)
Downs.bind(pose,view,text,phase,checkpoint,move,music,enter)
Finale.bind(pose,view,text,phase,checkpoint,move,music)
Mountain.bind(pose,view,text,phase,checkpoint,move,music)
Quiet.bind(pose,view,text,phase,checkpoint,move,music)
local function returnHome(s)
    checkpoint(s,s.n+1,false)
    show(s,0)
    company(s,s.n)
    s.objects.halo.active=true
    music(s,0)
    phase(s,"home")
end
Rift.bind(pose,view,text,phase,checkpoint,move,music,returnHome)
Night.bind(pose,view,text,phase,checkpoint,move,music)
Garden.bind(pose,view,text,phase,checkpoint,move,music)
Water.bind(pose,view,text,phase,checkpoint,move,enter,music)
local function startBoss(s)
    s.objects.foe.active=true
    s.objects.warning.active=false
    s.objects.stars.active=false
    s.objects.friend.active=false
    s.objects.pulse.active=false
    music(s,8)
    s.objects.gate.active=false
    for j=0,2 do s.objects["pad"..j].active=false end
    s.solved=true
    s.yaw=180
    s.x,s.z=0,-2.3
    pose(s.objects.hero,0,0,s.z,0,180)
    pose(s.objects.arm3,.297,1.49,0)
    pose(s.objects.leg1,-.121,.957,0)
    pose(s.objects.leg3,.121,.957,0)
    pose(s.objects.shade,0,.054,s.z)
    phase(s,"boss")
    s:sound("thunder")
end
Clock.bind(pose,view,text,phase,checkpoint,move,enter,music,startBoss)
local function puzzle(s,act)
    local n,o=s.n,s.objects
    local seq=patterns[n]
    local wanted=seq[s.progress+1]
    local beat=s.clock%1.6
    local near
    local clue={"BLUE","GOLD","PINK"}
    local tip=prompts[n].."   "..(s.progress+1).."/"..#seq.."   "..clue[wanted+1]
    local position={0,0,0}
    if n==4 then
        tip="Link the outer lanes before the middle"
    elseif n==5 then
        tip=beat>.62 and ("HUSH   "..clue[wanted+1]) or "Wait for the echo..."
    elseif n==6 then
        tip="Build order   PINK  >  BLUE  >  GOLD"
        position={1.12,-.6,1.12}
    end
    for j=0,2 do
        local x=3.6*(j-1)
        local z=4+position[j+1]
        if distance(s.x-x,s.z-z)<1.68 then near=j end
        pose(o["pad"..j],x,.05+.07*math.sin(s.clock*4+j),z,0,s.clock*38)
        local lit=j==wanted
        if n==4 then lit=s.lit[j]==true
        elseif n==5 then lit=lit and beat>.62
        elseif n==6 then lit=s.lit[j]==true end
        o["beam"..j].active=lit
        if n==4 then o["lane"..j].active=lit end
    end
    if s.notice and s.clock<s.untilTime then tip=s.notice end
    text(s,nil,tip,near and "E / A   Use "..tools[n] or "Approach a crystal",cast[n].."   /   "..names[n])
    if not (act and near) then return end
    local ok=near==wanted
    if n==4 then
        ok=not s.lit[near] and (near~=1 or s.progress==2)
        if ok then s.lit[near]=true o["lane"..near].active=true end
    elseif n==5 then ok=ok and beat>.62
    elseif n==6 and ok then
        s.lit[near]=true
        local stone=o["step"..s.progress]
        stone.active=true
        pose(stone,0,-.29,1-s.progress*1.5)
    end
    if not ok then
        s.notice=n==5 and "Wait for the hush." or "No answer. Try another crystal."
        s.untilTime=s.clock+.85
        s:sound("click")
        return
    end
    s.progress=s.progress+1
    s.notice=nil
    effect(s,s.x,s.z)
    s:sound("confirm")
    if n==1 then pose(o.raft,0,-1+.22*s.progress,0) end
    if s.progress==#seq then
        checkpoint(s,n,true)
        phase(s,"unlock")
        s:sound("rush")
    end
end
local function fight(s,dt,act)
    if s.n==1 then Water.landlord(s,dt,act) return end
    local o,n=s.objects,s.n
    local dx,dz=s.x-s.ex,s.z-s.ez
    local dist=distance(dx,dz)
    s.special=math.max(0,s.special-dt)
    local skill=pressed("Q","North") and s.special<=0 and n>0
    if skill then
        s.special=5
        s:sound("confirm")
        effect(s,s.x,s.z)
        if n==4 then
            s.ex,s.ez=s.x,clamp(s.z-1.9,-11,-1)
            s.attack,s.think="rest",1.7
        elseif n==5 then
            if s.attack=="wind" then s.life=1 end
            s.attack,s.think="rest",2.6
        else
            s.inv=1.6
            s.attack,s.think="rest",2.45
        end
    end
    local hit=act and s.cool<=0 and s.roll<=0 and s.stun<=0
    if hit then
        s.swing,s.cool=.32,.43
        rm.audio.play(o.sfx0)
        local facing=-dx*math.sin(math.rad(s.yaw))-dz*math.cos(math.rad(s.yaw))
        if dist<2.72 and (dist<1.28 or facing>dist*.2 or s.lock) and (n==0 or s.attack=="rest") then
            s.life=s.life-1
            if n==7 then
                for j=0,5 do o["body"..j].active=j==s.life%6 end
            end
            effect(s,s.ex,s.ez)
            rm.audio.play(o.sfx1)
            if s.life<=0 then
                o.foe.active=false
                music(s,n)
                phase(s,"reward")
                o.prize.active=n>0 and n<7
                s:sound("rush")
                return
            end
        end
    end
    s.think=s.think-dt
    if s.attack=="watch" then
        if dist>4.5 then
            s.ex=s.ex+dx/dist*dt*2.4
            s.ez=s.ez+dz/dist*dt*2.4
        end
        if s.think<=0 then
            s.lap=s.lap+1
            s.attack,s.think="wind",1.06-.04*n
            s.ax,s.az=dx/math.max(.01,dist),dz/math.max(.01,dist)
            s:sound("click")
        end
    elseif s.attack=="wind" and s.think<=0 then
        s.attack,s.think="charge",.62
        s:sound("rush")
    elseif s.attack=="charge" then
        local speed=10+n*.51
        s.ex=clamp(s.ex+s.ax*speed*dt,-5,5)
        s.ez=clamp(s.ez+s.az*speed*dt,-11.5,n==0 and 10 or -.9)
        if dist<1.59 and s.inv<=0 then
            s.hearts=s.hearts-1
            s.stun,s.inv=.23,1.18
            s:sound("thunder")
            if s.hearts==0 then phase(s,"lost") return end
        end
        if s.think<=0 then
            if (n==4 or n==6 or n==7) and s.lap%2==1 then
                s.attack,s.think="watch",.18
            else
                s.attack,s.think="rest",2.3
            end
        end
    elseif s.attack=="rest" and s.think<=0 then
        s.attack,s.think="watch",.91
    end
    local rest=s.attack=="rest"
    -- A staggered giant must leave space for the approaching party member.
    if rest and n>0 and dist<2.19 then
        local ux,uz=dx/math.max(.001,dist),dz/math.max(.001,dist)
        if dist<.05 then ux,uz=1,0 end
        local push=math.min(2.19-dist,dt*8)
        s.ex=clamp(s.ex-ux*push,-5,5)
        s.ez=clamp(s.ez-uz*push,-11.5,-.9)
        if distance(s.ex-s.x,s.ez-s.z)<2.12 then
            s.x=clamp(s.x+ux*push,-5.15,5.15)
            s.z=clamp(s.z+uz*push,-11.8,-.3)
        end
    end
    o.stars.active=rest
    if rest then pose(o.stars,s.ex,3.74,s.ez,0,s.clock*190) end
    o.warning.active=s.attack=="wind"
    if o.warning.active then pose(o.warning,s.ex,.035,s.ez,0,math.deg(math.atan(s.ax,s.az))) end
    local wind=s.attack=="wind"
    if n==5 then
        o.ward.active=wind
        if wind then
            local r=1.3+s.think*2
            o.ward:getTransform().scale=Vec3(r,1,r)
            pose(o.ward,s.ex,0,s.ez,0,s.clock*63)
        end
    elseif n==6 or n==7 then
        for j=0,5 do
            local theta=s.clock+j*math.pi/3
            if n==6 then
                o["fall"..j].active=wind
                if wind then
                    pose(o["fall"..j],s.ex+2.1*math.cos(theta),.69+4*s.think,
                        s.ez+2.1*math.sin(theta),0,s.clock*119)
                end
            else
                o["echo"..j].active=j<s.life
                pose(o["echo"..j],s.ex+2.4*math.cos(theta),2.8+.38*math.sin(2*theta),
                    s.ez+1.2*math.sin(theta),0,s.clock*94)
            end
        end
    end
    pose(o.foe,s.ex,.09+.12*math.sin(s.clock*5),s.ez,rest and -18 or wind and -17 or 0,
        math.deg(math.atan(dx,dz)),wind and math.sin(s.clock*45)*6 or 0)
    local line=rest and "STALLED   Close in and strike!" or wind and "MOVE ASIDE!" or "Dodge the charge"
    if n==0 then line="Trolley!   Get close and strike" end
    local extra=s.lock and "LOCKED" or "TAB / LB   Lock"
    if n>0 then
        local ability={"Flood","Reflect","Blink","Pull","Silence","Freeze","Unite"}
        extra=extra.."    Q / Y   "..(s.special>0 and tostring(math.ceil(s.special)) or ability[n])
    end
    text(s,nil,line,"SPACE / A   Strike     SHIFT / B   Roll", "HP "..s.hearts..(s.bonus and "/6     " or "/5     ")..foes[n].."   "..s.life,extra)
end
local function returnToBooks(s)
    travel(s,"Title")
end
-- The market remains optional. The north gate continues the story.
local conversations={
    "MARCEL   Six save slots for six people.\nAnd I shipped three. Brilliant.",
    "JOSH PB   Found the driver's cap.\nIt's still warm. The bus was empty.",
    "FIN A   This flower grows towards voices.\nTry saying something nice for once.",
    "SOGGY   That seventh voice knows my name.\nMy actual one.",
    "GEORGE   Both camps sent us a thank-you.\nSame handwriting. Same spelling mistake.",
    "FIN B   ...\nHe taps six notes on the rail.\nThe clock answers with seven."
}
local function market(s,dt,act,cancel)
    local o=s.objects
    if s.speaking then
        if s.visitor then
            o.hero.active=false
            o.shade.active=false
            local pan=.14*math.sin(s.time)
            if s.visitor=="River pilot" then view(s,1.61+pan,1.71,-3.42,-6,-37)
            elseif s.visitor=="Mr Dibble" then view(s,-.73+pan,1.72,-3.21,-9,39)
            elseif s.visitor=="Pen and Pip" then view(s,-.81+pan,1.47,-7.2,-8,40)
            else view(s,.23+pan,2.39,-7,-12,-52) end
        end
        text(s,nil,s.speaking,"ENTER / A   Back to the market")
        if act or cancel then
            s.speaking=nil
            s.visitor=nil
            o.hero.active=true
            o.shade.active=true
        end
        return
    end
    move(s,math.min(.075,dt),false)
    local near
    for j=0,5 do
        local ally=o["ally"..j]
        if ally.active then
            local pos=ally:getTransform().position
            if distance(s.x-pos.x,s.z-pos.z)<1.67 then near=j end
            ally:getTransform().rotation=Quat.fromEuler(0,14*math.sin(j+s.clock*1.6),0)
        end
    end
    local guest
    if distance(s.x-3.14,s.z+5.42)<1.82 then guest="River pilot"
    elseif s.n>=2 and distance(s.x+3.15,s.z+6.21)<1.81 then guest="Mr Dibble"
    elseif s.n>=5 and distance(s.x+2.91,s.z+9.68)<1.86 then guest="Pen and Pip"
    elseif s.n>=3 and distance(s.x-3.36,s.z+9.4)<1.94 then guest="The Privateer" end
    local stall=math.abs(s.x)>2.8 and s.z< -3.5
    local leave=(s.n==6 and distance(s.x,s.z+3)<2.4) or s.z< -10
    local tip="Walk north to the gate"
    if s.n==6 then tip="Find the opening beneath the clock" end
    if near then tip="E / A   Talk to "..cast[near] end
    if stall then tip="E / A   Browse the stall" end
    if guest then tip="E / A   "..guest end
    if leave then tip="ENTER / A   "..names[s.n+1] end
    text(s,nil,tip,"B   Leave town", "HIGHCASTLE    "..s.n.." / 6 LIGHTS")
    if rm.input.wasKeyPressed("Backspace") or rm.input.wasGamepadPressed("East") or (leave and act) then
        enter(s,s.n+1,false,false)
    elseif act and (near or stall or guest) then
        s:sound("click")
        s.visitor=guest
        if guest=="River pilot" then
            s.speaking="PILOT   Knocked a minute off the crossing.\nJosh wants to know where it went."
        elseif guest=="Mr Dibble" then
            s.speaking="MR DIBBLE   Fin asked for his hat back.\nI planted him another."
        elseif guest=="Pen and Pip" then
            s.speaking="Pip nods.\nPen nods.\nYou nod back."
            rm.audio.play(o.qChick)
        elseif guest=="The Privateer" then
            s.speaking="FOR SALE   One discreet gondola.\nPrevious owners wish to remain so."
        elseif near then
            s.speaking=conversations[near+1]
        elseif s.x>0 then
            s.speaking="MARKET NOTICE\nOne missing second. Last seen between\n11.59 and midnight. Reward yesterday."
        elseif not s.bonus then
            s.bonus=true
            s.speaking="ONE FOR THE ROAD\nTake this apple. One extra heart\nfor the next fight."
            s:sound("confirm")
        else
            s.speaking="STALLHOLDER   Leave some for the others."
        end
    end
end

local function lastCall(s,t,act)
    local o=s.objects
    local a=smooth(t/4.5)
    if t<4.5 then
        view(s,3.8*(1-a),2.27,-3-9*a,-6,36*(1-a),12*a)
        pose(o.hero,0,.04,-8,0,180)
        pose(o.arm1,-.297,1.49,0,-128+119*a)
        pose(o.arm3,.297,1.49,0,-128+92*a)
        pose(o.shade,0,.057,-8)
        text(s,nil,"FIN A   Marcel? Are you still there?","ENTER / A   Skip")
    else
        if not o.desk.active then
            clearStage(s)
            o.zone7.active=false
            o.shade.active=false
            Incident.start(s,true)
            s:sound("click")
        end
        Incident.home(s,t-4.5)
    end
    if act or t>15 then
        checkpoint(s,8,false)
        enter(s,8,false,false)
    end
end

function J.update(s,dt,confirm,cancel)
    local o=s.objects
    if s.pending then
        text(s,"SAVE FAILED","Your last checkpoint is intact.","ENTER   Retry     B   Return to books")
        if confirm then checkpoint(s,s.pending.chapter,s.pending.solved)
        elseif cancel then s.pending=nil returnToBooks(s) end
        return
    end
    if s.phase=="pause" then
        text(s,"PAUSED",names[s.n].."   "..math.max(0,s.n-1).."/6 fragments","ENTER   Resume     B   Leave at checkpoint")
        if confirm then s.phase=s.beforePause elseif cancel then returnToBooks(s) end
        return
    end
    s.clock=s.clock+dt
    local t,n=s.clock,s.n
    if o.sky and o.sky.active then
        for j=0,2 do pose(o["motes"..j],math.sin(s.time*.59+j)*.79,.33*math.cos(s.time+j),0) end
    end
    local act=confirm or pressed("E","West")
    if s.midnight then
        if s.midnight.stage and (rm.input.wasKeyPressed("P") or rm.input.wasGamepadPressed("Start")) then
            s.beforePause,s.phase=s.phase,"pause"
            return
        end
        Midnight.update(s,dt,act,cancel)
        return
    end
    if s.cut then Cut.update(s,dt,act,cancel) return end
    if s.bus then Bus.update(s,dt,act,cancel) return end
    if s.downs then Downs.update(s,dt,act,cancel) return end
    if s.finale then Finale.update(s,dt,act,cancel) return end
    if s.mountain then Mountain.update(s,dt,act,cancel) return end
    if s.quiet then Quiet.update(s,dt,act,cancel) return end
    if s.rift then Rift.update(s,dt,act,cancel) return end
    if s.night then Night.update(s,dt,act,cancel) return end
    if s.garden then Garden.update(s,dt,act,cancel) return end
    if s.vale then Clock.update(s,dt,act,cancel) return end
    if s.phase=="forfeit" or s.phase=="court" or s.phase=="ledger" or s.phase=="reunion" then
        Water.verdict(s,dt,act,cancel)
        return
    end
    if s.phase=="tideRise" or s.phase=="tidePlay" or s.phase=="tideFall" then Water.surge(s,dt,act) return end
    if s.water then Water.update(s,dt,act,cancel) return end
    if s.phase=="incident" then incident(s,confirm or cancel) return end
    if s.phase=="lastCall" then lastCall(s,t,act) return end
    if s.phase=="market" or s.phase=="home" then
        pose(o.homeBirds,-2.91,.014+.042*math.abs(math.sin(4*s.time)),-9.68,0,28+17*math.sin(s.time))
        pose(o.homeTaxi,3.36,1.42+.12*math.sin(s.time*2),-9.4,0,90,6*math.sin(s.time*1.46))
        pose(o.homePilot,3.14,.018,-5.42,0,-49+9*math.sin(s.time*1.52))
        pose(o.homeDibble,-3.15,.02,-6.21,0,42+18*math.sin(s.time*1.17))
        pose(o.orbitSparks,0,0,0,0,0,s.time*8)
    end
    if s.phase=="market" then market(s,dt,act,cancel) return end
    if s.phase=="home" then
        o.hatch.active=n==6
        o.hero.active=n<6
        o.shade.active=n<6
        local a=smooth(t/3.6)
        view(s,6*(1-a),2.4+2*a,10+6*a,-6,26*(1-a),-5*(1-a))
        pose(o.halo,0,3.2,-3,0,0,60*a)
        local part=o["shining"..n]
        local birth=smooth(t/1.6)
        local size=.08+.92*birth+.31*math.sin(birth*math.pi)
        part:getTransform().scale=Vec3(size,size,size)
        for j=0,5 do
            local actor=o["ally"..j]
            if actor.active then
                local x=(j%2==0 and -1 or 1)*(1.54+1.63*math.floor(j/2))
                local step=j==n%6 and (1-smooth(t/1.88)) or 0
                pose(actor,x,.046+step*.15*math.abs(math.sin(t*9)),-.38*math.abs(x)-2.56*step,0,-x*7+6*math.sin(s.time*2+j))
            end
        end
        pose(o.hero,0,0,5,0,180)
        pose(o.shade,0,.045,5)
        local lines={
            "JOSH PB   That first light's mine.\nThe second one's buried under roses.",
            "FIN A   Someone's been pruning the road.\nIt used to go both ways.",
            "SOGGY   I know that sound.\nThat's a Discord call coming through.",
            "GEORGE   There's a seventh voice on it.",
            "FIN B   Listen.\nIt's asking us to stay.",
            "MARCEL   It's coming from downstairs.\nThere isn't a downstairs."
        }
        text(s,n==6 and "BENEATH THE KEEP" or "HIGHCASTLE",lines[n],"W   Explore     A   "..names[n+1],nil,n.." OF SIX LIGHTS")
        local sx,sz=rm.input.leftStick()
        if held("W","Up","DpadUp") or sz<-.25 then
            part:getTransform().scale=Vec3(1,1,1)
            s.x,s.z,s.yaw,s.solved=0,5,180,false
            s.ex,s.ez,s.roll,s.swing,s.stun=0,-8,0,0,0
            o.hero.active=true
            o.shade.active=true
            phase(s,"market")
            return
        end
        if act then enter(s,n+1,false,false) end
        return
    end
    if s.phase=="credits" then
        Finale.credits(s,t)
        if confirm or cancel then returnToBooks(s) end
        return
    end
    if s.phase=="lost" then
        text(s,"OUT OF TIME","Nobody gets left behind.","ENTER   Retry     B   Books")
        if confirm then enter(s,n,true,true) elseif cancel then returnToBooks(s) end
        return
    end
    if n==1 and (s.phase=="arrival" or s.phase=="walk" or s.phase=="talk") then Bus.call(s,dt) end
    if s.phase=="arrival" then
        local a=smooth(t/4.8)
        local side=n%2==0 and -1 or 1
        if n==1 then
            view(s,1.16*(1-a),2.31+3.41*a,8.62+8.59*a,3-29*a,32*(1-a))
        elseif n==5 then
            view(s,.7*math.sin(t*.6),.39+5*a,12+5*a,1-23*a,0)
        elseif n==7 then
            view(s,side*3.4*(1-a),2+3*a,-1+18*a,-6-16*a,side*28*(1-a))
        else
            view(s,side*6*(1-a),8-3*a,1+16*a,-16-6*a,side*24*(1-a),-5*side*(1-a))
        end
        text(s,names[n],nil,"ENTER / A   Skip",nil,"CHAPTER "..n)
        if confirm or t>4.8 then phase(s,"walk") end
        return
    end
    if s.phase=="talk" then
        if n==1 then
            if act then Bus.start(s) end
            return
        end
        view(s,1.53,1.78,9.85,-9,26)
        pose(o.friend,0,.03+.023*math.sin(t*4),7,0,14*math.sin(t*1.8))
        text(s,nil,greeting[n],"ENTER / A   Next",names[n])
        if act then
            o.friend.active=false
            if n==0 then Clock.start(s,40) checkpoint(s,40,false)
            else
                if n<6 then o.body0.active=false o["body"..n].active=true end
                phase(s,"puzzle")
            end
        end
        return
    end
    if s.phase=="unlock" then
        local a=smooth(t/2.4)
        pose(o.gate,0,-2.7*a,-.8)
        if n==1 then pose(o.raft,0,-1.38+1.04*a,0) end
        if n==1 then view(s,4.62,2.1+1.16*a,5.31,-18,36)
        else view(s,4.2-3*a,2.63+2*a,5.4-3*a,-12,28-22*a) end
        text(s,nil,n==1 and "The old crossing rises." or "The way opens.","ENTER / A   Skip")
        if confirm or t>2.4 then
            o.gate.active=false
            if n==1 then pose(o.raft,0,-.34,0) end
            s.x,s.z=0,3.2
            phase(s,"cross")
        end
        return
    end
    if s.phase=="cross" then
        move(s,math.min(dt,.075),cancel)
        text(s,nil,"Cross to the far side","W / STICK   Forward")
        if s.z<=-2 then startBoss(s) end
        return
    end
    if s.phase=="boss" then
        if n==1 then Water.collector(s,t) end
        local a=smooth(t/2.7)
        local sign=n%2==0 and 1 or -1
        view(s,sign*3.1*(1-a),.48+a*1.18,-3.14+1.1*a,12-9*a,sign*32*(1-a),sign*7*(1-a))
        if n==1 then
            view(s,-2.8*(1-a),1.21+a*.74,.72-a*1.26,7-4*a,-18*(1-a))
        end
        pose(o.foe,0,.05+math.sin(a*math.pi)*.32,-8.12,0,(1-a)*(n==1 and -42 or -72*sign))
        o.hero.active=false
        o.shade.active=false
        text(s,foes[n],n==1 and "Back rent. For the river.\nPayable in full." or nil,"ENTER / A   Skip")
        if confirm or t>(n==1 and 3.7 or 2.7) then o.hero.active=true o.shade.active=true phase(s,"fight") end
        return
    end
    if s.phase=="reward" then
        s.bonus=false
        if n>0 then s.x,s.z=0,-6.2 end
        pose(o.shade,s.x,.047,s.z)
        o["tool"..n].active=false
        o.warning.active=false
        o.stars.active=false
        o.pulse.active=false
        pose(o.arm3,.297,1.49,0,-128)
        pose(o.arm1,-.297,1.49,0,-128)
        pose(o.hero,s.x,.06,s.z,0,0)
        pose(o.prize,s.x,3.13+.17*math.sin(t*3),s.z,0,t*91)
        view(s,s.x+1.6*(1-smooth(t/3)),1.39,s.z+6.44,7,14*(1-smooth(t/3)))
        local title=n==0 and "A VOICE" or n==7 and "FINISH" or "FRAGMENT "..n.." / 6"
        text(s,title,reward[n],"ENTER / A   Continue")
        if act and t>.44 then
            if n==7 then
                phase(s,"lastCall")
                music(s,nil)
                volume(o.hall,.28)
                return
            end
            if n>=1 and n<=6 then
                returnHome(s)
            else
                checkpoint(s,n+1,false)
                enter(s,n+1,false,false)
            end
        end
        return
    end
    if pressed("P","Start") or rm.input.wasKeyPressed("Backspace") then
        s.beforePause,s.phase=s.phase,"pause"
        return
    end
    s.saved=math.max(0,s.saved-dt)
    move(s,math.min(.075,dt),cancel)
    if s.phase=="walk" then
        local near=distance(s.x,s.z-7)<2.48
        text(s,nil,n==1 and (near and "E / A   Answer" or "The phone is ringing.") or near and "E / A   Talk" or n==0 and s.z<4.5 and "Follow the road through the market" or "Walk towards the traveller","WASD / STICK   Move     P   Pause",
            names[n],s.saved>0 and "CHECKPOINT" or nil)
        if near and act then s:sound("click") phase(s,"talk")
        elseif n==0 and s.z< -7 then Clock.start(s,40) checkpoint(s,40,false) end
    elseif s.phase=="puzzle" then puzzle(s,act)
    elseif s.phase=="fight" then fight(s,math.min(.075,dt),act) end
end
return J
