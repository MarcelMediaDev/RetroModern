-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Tests/PresenterPoses.lua
--  Description: Sample presenter transforms in engine coordinates for a Blender rehearsal.
-- =====================================================================================================================

package.path="Projects/TNRF/Games/CrazyWheel/Scripts/Lua/?.lua;"..package.path
local vec={
    __sub=function(a,b) return Vec3(a.x-b.x,a.y-b.y,a.z-b.z) end,
    __add=function(a,b) return Vec3(a.x+b.x,a.y+b.y,a.z+b.z) end
}
function Vec3(x,y,z) return setmetatable({x=x or 0,y=y or 0,z=z or 0},vec) end
local qmt={}
local function q(x,y,z,w) return setmetatable({x=x,y=y,z=z,w=w},qmt) end
qmt.__index={inverse=function(self) return q(-self.x,-self.y,-self.z,self.w) end}
qmt.__mul=function(a,b)
    if not b.w then
        local v=a*q(b.x,b.y,b.z,0)*a:inverse()
        return Vec3(v.x,v.y,v.z)
    end
    return q(a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
             a.w*b.y+a.y*b.w+a.z*b.x-a.x*b.z,
             a.w*b.z+a.z*b.w+a.x*b.y-a.y*b.x,
             a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z)
end
local function euler(x,y,z)
    x,y,z=math.rad(x)*.5,math.rad(y)*.5,math.rad(z)*.5
    return q(0,0,math.sin(z),math.cos(z))*q(0,math.sin(y),0,math.cos(y))*q(math.sin(x),0,0,math.cos(x))
end
Quat={fromEuler=euler}
local ids,objs={},{}
local function bone(name,parent,x,y,z)
    ids[name]=name
    local tr={position=Vec3(x,y,z),rotation=euler(0,0,0),scale=Vec3(1,1,1)}
    local obj={active=true,getTransform=function() return tr end, tr=tr, parent=parent}
    function tr:worldScale()
        return (parent and objs[parent].tr:worldScale() or 1)*self.scale.x
    end
    function tr:worldPosition()
        if not parent then return self.position end
        local p=objs[parent].tr
        local u,v=p:worldScale(),self.position
        return p:worldPosition()+p:worldRotation()*Vec3(u*v.x,u*v.y,u*v.z)
    end
    function tr:worldRotation()
        return parent and objs[parent].tr:worldRotation()*self.rotation or self.rotation
    end
    function obj:activeSelf()
        return self.active and (not parent or objs[parent]:activeSelf())
    end
    objs[name]=obj
end
for _,key in ipairs({"MasterMark","FloorMark","Shadow","Dock","Base"}) do bone(key) end
bone("Jacket","Base",0,.971,0)
bone("Head","Jacket",0,.569,0)
bone("Pony","Head")
bone("Eyes","Head")
for _,side in ipairs({"L","R"}) do
    local sign=side=="R" and -1 or 1
    bone("Thigh"..side,"Base",sign*.088,.898,0)
    bone("Shin"..side,"Thigh"..side,0,-.405,0)
    bone("Foot"..side,"Shin"..side,0,-.381,0)
    bone("Upper"..side,"Jacket",sign*.186,.429,0)
    bone("Lower"..side,"Upper"..side,0,-.282,0)
    bone("Mic"..side,"Lower"..side,0,-.253,0)
    bone(side=="L" and "Free" or "FreeR","Lower"..side,0,-.253,0)
    bone(side=="L" and "Grip" or "Remote","Lower"..side,0,-.253,0)
end
for _,key in ipairs({"Thumb","Switch","Signal"}) do bone(key,"Remote") end
bone("Jack","Remote",.021,-.20,0)
for i=1,14 do bone("Lead"..i) end
for _,id in ipairs(require("PinkHands")) do bone(id,"LowerL",0,-.253,0) end
package.loaded.PresenterRefs=ids
rm={scene={findByGuid=function(k) return objs[k] end}}
local Spin=require("Spin")
local Payday=require("Payday")
local presenter=require("Presenter")
local s={refs={host=presenter.bind()},spin=Spin.new(),pair={running=true},book={locked=true},left=0}
local file=assert(io.open("Build/CrazyWheelStudioPreview/StudioPoses.json","w"))
local function list(v)
    return string.format("[%.8f,%.8f,%.8f%s]",v.x,v.y,v.z,v.w and string.format(",%.8f",v.w) or "")
end
file:write("[\n")
local low,high=10,0
local baseline,crest,release
local lastMic
for frame=1,726 do
    local t=(frame-61)/30
    s.clock=16.4+t
    s.pair.elapsed=t+4.4
    if frame==61 then s.pair.running=false Spin.start(s.spin,19,0) end
    if frame>61 then Spin.update(s.spin,1/30) end
    if t>=10 then s.bonus={elapsed=t-10} end
    presenter.update(s)
    file:write(string.format('{"wheel":%.8f',-s.spin.angle))
    for key,obj in pairs(objs) do
        local tr=obj.tr
        file:write(string.format(',"%s":{"p":%s,"q":%s,"s":%s,"a":%s}',key,list(tr.position),list(tr.rotation),list(tr.scale),tostring(obj:activeSelf())))
    end
    file:write(frame==726 and "}\n]" or "},\n")
    for _,name in ipairs({"FootL","FootR"}) do
        local foot=objs[name].tr
        local pos=foot:worldPosition()
        local rot=foot:worldRotation()
        local heel=(pos+rot*Vec3(0,-.112,-.06)).y
        local toe=(pos+rot*Vec3(0,-.112,.145)).y
        low=math.min(heel,toe,low)
        high=math.max(heel,toe,high)
    end
    if objs.Grip.active then
        local phi=1.5*Spin.pitch+s.spin.angle
        local grip=objs.Grip.tr
        local pt=grip:worldPosition()+grip:worldRotation()*Vec3(0,-.103,0)
        local d=pt-Vec3(-1.158*math.cos(phi),1.385+1.158*math.sin(phi),.07)
        assert(d.x*d.x+d.y*d.y+d.z*d.z<.001^2,"lost wheel peg")
        baseline=baseline or pt.y
        crest=math.max(crest or pt.y,pt.y)
        release=pt.y
    end
    local heldLeft=objs.MicL.active
    local mic=heldLeft and objs.MicL.tr or objs.MicR.tr
    local tip=mic:worldPosition()+mic:worldRotation()*Vec3(heldLeft and -.021 or .021,-.084,.132)
    if lastMic then
        local d=tip-lastMic
        assert(d.x*d.x+d.y*d.y+d.z*d.z<.075^2,"microphone jumped at frame "..frame)
    end
    lastMic=tip
end
assert(crest-baseline>.028 and crest-baseline<.036 and baseline-release>.44)
assert(low>=.005 and high>.04)
print("shoe range",low,high)
file:close()

-- Check the actual handoff instants between samples in the 30 Hz film.
-- The resting hand and the handset must not snap when their drivers change.
local function at(t)
    s.clock,s.bonus.elapsed=26.4+t,t
    presenter.update(s)
    local handle=objs.Remote.active and objs.Remote.tr or objs.Dock.tr
    return objs.FreeR.tr:worldPosition(),handle:worldPosition()+handle:worldRotation()*Vec3(.021,-.084,0)
end
local function distance(a,b)
    local d=a-b
    return math.sqrt(d.x*d.x+d.y*d.y+d.z*d.z)
end
for _,t in ipairs({3,3.51,9.03,9.55}) do
    local wrist,handle=at(t-.00001)
    local nextWrist,nextHandle=at(t+.00001)
    assert(distance(wrist,nextWrist)<.0001,"right hand snapped at "..t)
    assert(distance(handle,nextHandle)<.001,"handset jumped at "..t)
end

-- Each supporting foot stays put while the opposite shoe swings past.
for _,hz in ipairs({30,60,144}) do
    for _,step in ipairs({{"L",1.75,1.96},{"R",2.13,2.36},{"R",10.07,10.29},{"L",10.48,10.69}}) do
        local foot=objs["Foot"..step[1]].tr
        at(step[2])
        local p=foot:worldPosition()
        for i=1,math.floor((step[3]-step[2])*hz) do
            at(step[2]+i/hz)
            assert(distance(foot:worldPosition(),p)<.0001,"support shoe slipped at "..hz.." Hz")
        end
    end
end

-- The Vault starts from the same wheel mark. Exercise both camera cuts
-- and its turns without writing over the Payday animation in the film.
s.bonus={kind="vault"}
local base=objs.Base.tr
local function vaultAt(t,id)
    s.bonus.pick=id
    at(t)
    assert(objs.MicR.active and objs.Free.active and objs.Dock.active)
    assert(not objs.Signal.active and not objs.Remote.active and not objs.Grip.active)
    return base:worldPosition(),objs.Free.tr:worldPosition()
end
local start=vaultAt(0)
for _,hz in ipairs({30,60,144}) do
    local prev,hand=vaultAt(0)
    for i=1,math.floor(22.7*hz) do
        local now=i/hz
        local t=now<.90 and now or now<20.45 and now+3.4 or now+5.8
        local cut=(now>=.90 and (i-1)/hz<.90) or (now>=20.45 and (i-1)/hz<20.45)
        local pos,palm=vaultAt(t,t>=18 and 1 or nil)
        assert(cut or distance(prev,pos)*hz<1.6,"Vault root jumped at "..t)
        assert(cut or distance(hand,palm)*hz<3.4,"Vault gesture jumped at "..t)
        if t>=6.5 and t<=22 then
            assert(math.abs(pos.x+2.34)<.001 and math.abs(pos.z+3.33)<.001)
        end
        local planted=false
        for _,name in ipairs({"FootL","FootR"}) do
            local foot=objs[name].tr
            local p,q=foot:worldPosition(),foot:worldRotation()
            local heel=(p+q*Vec3(0,-.112,-.060)).y
            local toe=(p+q*Vec3(0,-.112,.145)).y
            assert(math.min(heel,toe)>.005,"Vault shoe below the floor at "..t)
            if math.min(heel,toe)<.007 then planted=true end
        end
        assert(planted,"Vault walk lost both contacts at "..t)
        prev,hand=pos,palm
    end
    assert(distance(prev,start)<.001,"presenter missed the wheel mark")
end
-- At the return cut, even the near edge of the hoop must still be off
-- camera. She crosses the left edge in the next few steps.
local off=vaultAt(26.25)
local into=vaultAt(27.12)
assert(off.x< -2.8 and off.z>1.1 and into.x> -2.42,"missed entrance from camera left")
local _,upper=vaultAt(19.3,1)
local _,lower=vaultAt(19.3,100)
local _,far=vaultAt(19.3,9)
assert(upper.y>lower.y+.45 and far.x>upper.x+.2,"Vault hand missed the selected row or column")

-- Follow the last footfall into the next betting window, including the
-- rehearsal director shortening the countdown one tick after it opens.
local function micTip()
    local tr=objs.MicR.tr
    return tr:worldPosition()+tr:worldRotation()*Vec3(.021,-.084,.132)
end
for _,hz in ipairs({30,60,144}) do
    for _,window in ipairs({12,5}) do
        s.bonus,s.book.locked,s.left={kind="vault"},true,0
        local _,palm=vaultAt(28.5)
        local tip=micTip()
        local low=tip.y
        s.bonus,s.book.locked,s.book.openedAt=nil,false,s.clock
        for i=1,hz do
            s.clock=s.book.openedAt+i/hz
            s.left=(i==1 and 12 or window)-i/hz
            presenter.update(s)
            local nextPalm,nextTip=objs.Free.tr:worldPosition(),micTip()
            assert(distance(palm,nextPalm)*hz<1.55 and distance(tip,nextTip)*hz<1.1,
                   "Vault return snapped at "..hz.." Hz, "..window.."s window")
            palm,tip=nextPalm,nextTip
        end
        assert(tip.y>low+.065,"microphone never lifted after Vault")
    end
end

-- The six contacts are in studio metres. Each shoe must stay on its
-- actual tread while the other travels up to the next one.
local PinkSlip=require("PinkSlip")
s.book.locked,s.left=true,0
for chute=1,13 do
    local p=PinkSlip.start(chute)
    s.bonus=p
    at(PinkSlip.enter)
    local host=s.refs.host
    assert(host.hands[1].object.active and objs.MicR.active and not objs.Free.active and not objs.Grip.active)
    for i=1,6 do
        local shoe=objs[i%2==1 and "FootR" or "FootL"].tr
        local t=5.56+.42*i
        at(t+.12)
        assert(presenter.footfall(p,t-.001)==6+i and not presenter.footfall(p,t+.01),
               "missed or repeated stair sound "..i)
        local contact=shoe:worldPosition()
        local toe=contact+shoe:worldRotation()*Vec3(0,-.112,.145)
        assert(math.abs(toe.y-.162*i-.006)<.001 and math.abs(toe.x+.1215)<.28)
        assert(math.abs(toe.z+5.13-(6-i)*.285+.1425)<.1425,"missed Pink Slip step "..i)
        at(t+.31)
        assert(distance(contact,shoe:worldPosition())<.0001,"slipped off Pink Slip step "..i)
    end
    at(PinkSlip.release-.00001)
    local ball=Vec3(presenter.ball(s))
    local hand=host.hands[1].transform:worldPosition()
    assert(host.pinch==1 and distance(ball,Vec3(PinkSlip.feed(chute)))<.0001,
           "missed feed "..chute)
    at(PinkSlip.release)
    assert(host.pinch==2 and distance(hand,objs.Free.tr:worldPosition())<.0001)
    for frame=1,24 do
        at(PinkSlip.release+frame/120)
        local visible=objs.Free.active and 1 or 0
        for _,part in ipairs(host.hands) do
            if part.object.active then visible=visible+1 end
        end
        assert(visible==1 and not objs.Grip.active,"duplicate or missing fingers")
        if frame==10 then assert(host.pinch>1 and host.pinch<#host.hands) end
    end
    assert(objs.Free.active and not host.pinch)
    at(PinkSlip.returnToWheel)
    local rear=base:worldPosition()
    assert(math.abs(rear.x)<.81 and rear.z<-.80,"Pink Slip should return behind the wheel")
    at(PinkSlip.returnToWheel+1.50)
    local edge=base:worldPosition()
    assert(edge.x< -1.6 and edge.z<0,"missed the clearance around the rim")
    at(PinkSlip.duration)
    assert(distance(base:worldPosition(),start)<.001 and objs.MicR.active and objs.Free.active)
end

-- Walk at production and low frame rates, crossing both edit points and
-- sampling the release at uneven offsets from the real draw.
for _,hz in ipairs({30,60,144}) do
    local p=PinkSlip.start(hz==30 and 1 or hz==60 and 7 or 13)
    s.bonus=p
    local last,lastHip,lastHand,prevHip,lastElbow
    local planted={}
    while p.elapsed<PinkSlip.duration do
        PinkSlip.update(p,1/hz)
        at(p.elapsed)
        local jacket=objs.Jacket.tr:worldPosition()
        local hip=base:worldPosition()+base:worldRotation()*Vec3(0,.898,0)
        assert(base.scale.x==1 and base.scale.y==1 and base.scale.z==1,
               "skirt changed volume at "..p.elapsed)
        assert(distance(jacket,hip+Vec3(0,.073,0))<.0001,
               "waist detached from pelvis at "..p.elapsed)
        local palm=objs.Free.tr:worldPosition()
        local elbow=objs.LowerL.tr:worldPosition()
        if math.abs(p.elapsed-PinkSlip.release)<1.3 then
            assert(elbow.y<objs.UpperL.tr:worldPosition().y+.18,"elbow rolled over shoulder")
            assert(distance(lastElbow,elbow)*hz<2.7,"elbow snapped at "..p.elapsed)
        end
        lastElbow=elbow
        if p.elapsed>=PinkSlip.enter and p.elapsed<11.8 then
            local still=false
            for _,name in ipairs({"FootR","FootL"}) do
                local foot=objs[name].tr
                local pos,q=foot:worldPosition(),foot:worldRotation()
                for _,offset in ipairs({-.060,.145}) do
                    local point=pos+q*Vec3(0,-.112,offset)
                    local key=name..offset
                    local level=point.x>.16 and 6 or math.min(6,math.max(0,1+math.floor((-point.z-3.696)/.285)))
                    local down=math.abs(point.y-.006-.162*level)<.0001
                    if down and planted[key] and distance(point,planted[key])<.0001 then still=true end
                    planted[key]=down and point or nil
                end
            end
            assert(still or last<PinkSlip.enter,"both feet sliding or airborne at "..p.elapsed)
            if p.elapsed>=5.3 and p.elapsed<8.90 then
                assert(distance(jacket-lastHip,lastHip-prevHip)*hz*hz<10,"stair weight snapped at "..p.elapsed)
            end
        end
        prevHip=lastHip
        if last and p.elapsed-last<1.1/hz then
            assert(distance(lastHip,jacket)*hz<1.6,"Pink Slip stride jumped at "..p.elapsed)
            assert(distance(lastHand,palm)*hz<2.7,"Pink Slip arm snapped at "..p.elapsed)
        end
        last,lastHip,lastHand=p.elapsed,jacket,palm
    end
    assert(distance(base:worldPosition(),start)<.001 and objs.Base.tr.scale.x==1)
end

-- Track both glass bridge crossings, the button contact and the walk
-- from the doors across the front of the main wheel.
local BlastOff=require("BlastOff")
s.bonus={kind="blast"}
for _,hz in ipairs({30,60,144}) do
    at(0)
    local prev,palm=base:worldPosition(),objs.Free.tr:worldPosition()
    local pressed,crossed=false,false
    local outbound,inbound=0,0
    for i=1,math.ceil(BlastOff.duration*hz) do
        local t=i/hz
        at(t)
        local pos,hand=base:worldPosition(),objs.Free.tr:worldPosition()
        assert(objs.MicR.active and objs.Free.active and not objs.Grip.active)
        assert(distance(prev,pos)*hz<1.6,"launch route jumped at "..t)
        assert(distance(palm,hand)*hz<3.4,"launch wrist jumped at "..t)
        if t>=BlastOff.leave then
            if t-1/hz<BlastOff.leave then
                assert(pos.x>1.75 and pos.z>1.4,"missed the door-side entrance")
            end
            if math.abs(pos.x)<1.2 then
                assert(pos.z>.70 and pos.x<prev.x,"walked behind the wheel at "..t)
                crossed=crossed or pos.x<=0 and prev.x>0
            end
            if t>BlastOff.duration-1 then
                assert(distance(pos,start)<.001,"did not settle before the close")
            end
        end
        if pos.x>2.61 and pos.x<3.15 then
            assert(math.abs(pos.z-1.67)<.28 and BlastOff.doors(t)==1,"missed open doors")
        end
        local forward=t<BlastOff.exit
        local transit=t-(forward and 5.44 or BlastOff.exit+2.81)
        if transit>.10 and transit<BlastOff.travel+.10 then
            local pace=(pos.x-prev.x)*hz*(forward and 1 or -1)
            assert(pace>.80 and pace<1.30 and math.abs(pos.z-1.67)<.14,"strayed off the bridge at "..t)
            assert(not objs.Shadow.active and math.abs(hand.z-1.67)<.69,"hit the glass or handrail at "..t)
            if presenter.footfall(s.bonus,(i-1)/hz) then
                if forward then outbound=outbound+1 else inbound=inbound+1 end
            end
        end
        local down=false
        for _,name in ipairs({"FootL","FootR"}) do
            local tr=objs[name].tr
            local ankle,q=tr:worldPosition(),tr:worldRotation()
            for _,z in ipairs({-.060,.145}) do
                local shoe=ankle+q*Vec3(0,-.112,z)
                local sill=shoe.x>=2.64 and shoe.x<=3.03
                assert(shoe.y>(sill and .009 or .005),"shoe below threshold at "..t)
                if shoe.y<(sill and .014 or .007) then down=true end
            end
        end
        assert(down,"both heels and toes airborne at "..t)
        if t>=BlastOff.press-.09 and t<=BlastOff.press+.35 then
            local pad=hand+objs.Free.tr:worldRotation()*Vec3(-.040974,-.153741,.008448)
            local top=.988-.042*BlastOff.button(t)
            assert(distance(pad,Vec3(11.62,top,1.56))<.0001,"missed launch dome")
            pressed=true
        end
        prev,palm=pos,hand
    end
    assert(outbound==16 and inbound==16,"missing glass bridge footfall")
    assert(pressed and crossed and distance(prev,start)<.001,"missed the final wheel mark")
end
