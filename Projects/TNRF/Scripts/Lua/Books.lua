-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Books.lua
--  Description: Validates books and hands the selected slot to a stage.
-- =====================================================================================================================

local J={}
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
local function record(n,solved)
    local payload="TNRF1/"..n.."/"..(solved and 1 or 0)
    local hash=1
    for i=1,#payload do hash=(hash*131+string.byte(payload,i))%65521 end
    return payload.."/"..hash
end
function J.readBooks(s)
    s.slots,s.labels={},{}
    for i=1,3 do
        local value=rm.save.read(i)
        local file={empty=value=="",bad=value~=""}
        for n=332,334 do
            if value==record(n,false) then file={chapter=0,opening=n} end
        end
        for n=335,337 do
            if value==record(n,false) then file={chapter=0,downs=n,solved=false} end
        end
        for n=0,8 do
            for k=0,1 do
                if value==record(n,k==1) then file={chapter=n,solved=k==1} end
            end
        end
        if file.bad and value then
            local code=tonumber(string.match(value,"^TNRF1/(%d+)/"))
            if code and ((code>=10 and code<=18) or (code>=30 and code<=38)
                or (code>=200 and code<=202) or (code>=210 and code<=212)
                or (code>=220 and code<=224) or (code>=230 and code<=234))
                and value==record(code,false) then
                file={chapter=1,water=code,solved=false}
            end
        end
        for stage=180,197 do
            if stage%10<8 and value==record(stage,false) then file={chapter=1,cut=stage,solved=false} end
        end
        for stage=175,176 do
            if value==record(stage,false) then file={chapter=1,bus=stage,solved=false} end
        end
        for stage=161,174 do
            if stage~=165 and value==record(stage,false) then file={chapter=0,downs=stage,solved=false} end
        end
        for stage=40,44 do
            if value==record(stage,false) then file={chapter=0,reach=stage,solved=false} end
        end
        for stage=250,264 do
            if value==record(stage,false) then file={chapter=2,garden=stage,solved=false} end
        end
        for stage=46,57 do
            if stage~=49 and value==record(stage,false) then file={chapter=2,garden=stage,solved=false} end
        end
        for stage=151,157 do
            if value==record(stage,false) then file={chapter=7,finale=stage,solved=false} end
        end
        for stage=121,145 do
            if value==record(stage,false) then file={chapter=6,mountain=stage,solved=false} end
        end
        for stage=329,331 do
            if value==record(stage,false) then file={chapter=5,quiet=stage,solved=false} end
        end
        for stage=304,315 do
            if value==record(stage,false) then file={chapter=5,quiet=stage,solved=false} end
        end
        for stage=110,117 do
            if value==record(stage,false) then file={chapter=5,quiet=stage,solved=false} end
        end
        for stage=91,101 do
            if value==record(stage,false) then file={chapter=5,quiet=stage,solved=false} end
        end
        for stage=267,303 do
            if value==record(stage,false) then file={chapter=4,rift=stage,solved=false} end
        end
        for stage=81,86 do
            if value==record(stage,false) then file={chapter=4,rift=stage,solved=false} end
        end
        for stage=61,74 do
            if stage~=68 and value==record(stage,false) then file={chapter=3,night=stage,solved=false} end
        end
        for stage=265,266 do
            if value==record(stage,false) then file={chapter=3,night=stage,solved=false} end
        end
        if value==record(240,false) then file={chapter=1,solved=true,court=true} end
        if value==record(39,true) then file={chapter=1,solved=true,cat=true} end
        file.original=value
        s.slots[i]=file
        if s.objects.book1 then
        s.objects["empty"..i].active=file.empty==true
        s.objects["memory"..i].active=file.chapter~=nil
        s.objects["memory"..i]:getTransform().scale=Vec3(.001,.001,.001)
        end
    end
end
local function checkpoint(s,n,solved)
    if s.preview then return true end
    if not rm.save.write(s.slot,record(n,solved)) then
        s.pending={chapter=n,solved=solved}
        return false
    end
    s.pending=nil
    s.saved=2
    return true
end
local chapter={[0]="Highcastle","Patterdale","Blanquette","Incognito","Rift","QuietPlace","Mountain","Finale","Finale"}
local function travel(s,name,kind)
    local ticket=s.preview and 0 or s.slot+10*(kind or 0)
    if not rm.scene.requestLoad("Scenes/"..name..".rmscene",ticket) then
        error("Unable to load "..name)
    end
end
function J.launch(s,i)
    local f=s.slots[i]
    if f.bad then return end
    s.slot=i
    s.bonus=f.cat or false
    if f.empty and not checkpoint(s,332,false) then
        s.pending=nil
        s.saveError=true
        return
    end

    local o=s.objects
    s.mode,s.clock="page",0
    s.first=f.empty or f.opening==332
    s.destination=(s.first or f.opening) and "Marcel"
        or f.chapter==0 and not f.reach and not f.solved and f.downs~=174 and "Larkspur"
        or chapter[f.chapter]
    o.back.active=false
    o.erase.active=false
    o["empty"..i].active=false
    o["memory"..i].active=true
    s.from=o["book"..i]:getTransform().position
    s.towerScale=o["memory"..i]:getTransform().scale.x
    s.towerYaw=f.empty and -35 or math.sin(s.time*1.2)*16
    s:sound("turn")
end
function J.page(s,dt,skip)
    s.clock=s.clock+dt
    local o,t=s.objects,s.clock
    local a=smooth(t/3.25)
    local lift=smooth(t/1.4)
    local v=s.from
    pose(o["book"..s.slot],v.x+(1.05-v.x)*lift,v.y+(8.67-v.y)*lift,v.z+(-14.55-v.z)*lift)
    local castle=o["memory"..s.slot]:getTransform()
    local scale=s.towerScale+(1-s.towerScale)*lift
    castle.scale=Vec3(scale,scale,scale)
    castle.rotation=Quat.fromEuler(0,s.towerYaw*(1-lift),0)
    view(s,1.05*a,9-.37*a,-6-7.56*a,-2*math.sin(a*math.pi),0,4*math.sin(a*math.pi))
    if t>.55 and not s.chimed then s.chimed=true rm.audio.play(o.phNote3) end
    o.flare.active=t>2.1
    o.flare:setProperty("UiPanel","opacity",smooth((t-2.1)/1.04))
    if t>=3.25 or skip then
        if s.first and not skip then
            travel(s,"Foregate")
        else
            travel(s,s.destination,s.first and 3 or 0)
        end
    end
end
J.travel=travel
J.chapter=chapter
J.checkpoint=checkpoint
return J
