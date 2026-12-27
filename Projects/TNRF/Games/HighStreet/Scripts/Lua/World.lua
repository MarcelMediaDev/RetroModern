-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/World.lua
--  Description: Pose the council knight and training targets and display combat feedback in world space.
-- =====================================================================================================================

local Motion=require("BinlidMotion")
local World={}
local kits=require("KitRefs")
local sin,pi,deg=math.sin,math.pi,math.deg
local ids={
    Torso="b90d6ad14feb54d6bbd8f529c41702c2",
    Head="5e0fbcf0fa5156afb05b3cf9e46ed563",
    ArmL="b1a145044c3a53b499077d01ee397d00",
    ArmR="290e1b55828655d8bf43fc67d265513b",
    LegL="48bbfd5f544855608b3698ff503878a0",
    LegR="2371ed986317595a9438a0b35cc57d89",
    Cape="f3be730ccb525cb7b76f49d4ebb69789",
    Weapon="9b892e5d1fcb5106a5d5de4018d06275",
    Footing="0739dceb4ba954e3a2ff5e895cf9948f",
    Move="23e65908f731573e87d54b6000ad233a",
    Attack="71a9c1c24a365594a24035a62dc02e38",
    Cast="5520ad8810ee5c75b7cc0078323bca4c",
    Blast="e5f0d63db76a5d6294555a5d6b6c2d41",
    Chain="c339d0ddfa5d573cb9204221c3b6b3a2",
    Guard="156da35b47cb524fb408f9d226ddb184",
    Hit="6645c1876b225d3794df80e96ef5f7a6",
    Dummy1="4d7628cf3fc45e459d0aeaa4aba84ec8",
    Dummy2="806510a6d61b59c181db0cc2fbbecf26",
    Dummy3="49c59b9745c2500f8ce57bcff69c9d07",
    Hit1="2a8d0acb087f541c8870607256fba537",
    Hit2="7a8a54e2b6e05b2aabf74d311cad9a8c",
    Hit3="4ab20f00d5a4500ab1113f8c6f23729f",
    Burn1="4519d5ca199358e09e599d6d92d4a737",
    Burn2="7a54848dbd405fb4ab9aa0d4b3f71aa6",
    Burn3="59233c17a5685cbe8435d40b2973861a",
}

function World.start(s)
    local w={}
    s.rig=w
    for key,id in pairs(ids) do
        local obj=assert(rm.scene.findByGuid(id),"Missing High Street actor "..key)
        local transform=obj:getTransform()
        w[key]={obj=obj,t=transform,visible=obj.active,rest=transform.position}
    end
    w.targets={}
    for i=1,#s.enemies do
        w.targets[i]={dummy=w["Dummy"..i],hit=w["Hit"..i],burn=w["Burn"..i]}
    end
    w.hand=Vec3(-.227,-.4,.56)
    w.step,w.turn,w.raise,w.brace,w.pitch,w.wrist=0,0,0,0,0,0
end

local function show(part,visible)
    if part.visible~=visible then
        part.obj.active=visible
        part.visible=visible
    end
    return visible
end

-- An already open arena may predate the wardrobe. Wait for a scene reopen
-- in that case, instead of assigning mesh GUIDs the runtime has not imported.
local function equip(actor,index,id,parts)
    id=id or "binlid"
    if actor.costume==id or not kits[id] then return end
    for part,guid in pairs(kits.actor[index]) do
        local obj=rm.scene.findByGuid(guid)
        if obj then
            if part=="Cape" then
                -- Other mantles and their tunics share the torso pivot.
                obj.active=id=="binlid"
            elseif part=="ArmL" then
                -- Reuse the unshielded gauntlet with positive scale to preserve winding.
                obj:getTransform().position=Vec3(id=="binlid" and .615 or .836,.8,0)
            end
            if part~="Cape" or obj.active then obj:setProperty("MeshRenderer","mesh",kits[id][part]) end
        end
    end
    Motion.equip(actor,index,id,parts,index==0 and "" or "Bot"..index)
    actor.costume=id
end

local function place(part,x,y,z,r)
    part.t.position=Vec3(x,y,z)
    if r then part.t.scale=Vec3(r,1,r) end
end

-- The approach ramps vary along X. Tilt ground decals to the slope and
-- raise large rings enough to clear a crest between their endpoints.
local function decal(s,part,x,z,r)
    local rot=Quat.fromEuler
    local slope=(s:height(x+r)-s:height(x-r))/(2*r)
    local floor=s:height(x)
    for i=-4,4 do
        local u=i*.25*r
        floor=math.max(floor,s:height(x+u)-slope*u)
    end
    part.t.position=Vec3(x,floor+.08,z)
    part.t.rotation=rot(0,0,deg(math.atan(slope)))
    part.t.scale=Vec3(r*math.sqrt(1+slope*slope),1,r)
end

local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end

local function pose(s,w,y,dt)
    local rot=Quat.fromEuler
    local phase=s.phase
    local wave=sin(2*pi*phase)
    local running=s.pose=="run"
    local cast=s.pose=="cast" and s.spell
    local swing=s.pose=="attack" or cast=="Q" or cast=="R"
    local fall=not s.motion and s.pose=="death" and phase*phase*(3-2*phase) or 0
    local stride=running and wave or 0
    local lift=running and .094*stride^2 or .023*sin(3*s.time)
    local turn,raise,brace,pitch,wrist=0,-13*stride,10*stride,running and 9 or 0,11*stride
    local roll,cape,reach=0,0,0
    if swing then
        -- Use the combat phase itself so hit pause also holds the planted pose.
        local contact=s.pose=="attack" and .45 or .4
        local charge=cast=="R" and 1.25 or s.pose=="attack" and s.heavy and 1 or 0
        local pre,post=phase/contact,(phase-contact)/(1-contact)
        local coil=ease(pre/.61)
        local drive=ease((pre-.55)/.45)
        local wind=coil-drive
        local strike=drive*(1-ease((post-.22)/.78))
        local follow=ease((post-.07)/.24)*(1-ease((post-.31)/.54))
        -- The grabber is on local -X. Rotate it onto the target line, then
        -- carry it past the target as the shield pulls the body back upright.
        turn=-(33+12*charge)*wind+24*strike+16*follow
        pitch=-(8+5*charge)*wind+(17+4*charge)*strike+4*follow
        raise=-(51+21*charge)*wind-25*strike+8*follow
        brace=-26*wind+21*strike-16*follow
        wrist=23*wind+91*strike-6*follow
        roll=7*wind-7*strike-4*follow
        reach=-.065*wind+(.11+.04*charge)*strike
        lift=lift*(1-wind-strike)+.065*charge*wind-(.045+.045*charge)*strike
        cape=12*strike+13*follow
    elseif cast then
        local f=sin(pi*phase)
        brace=-41*f
        pitch=(cast=="E" and 29 or -10)*f
        raise=-29*f
        wrist=50*f
    end
    if s.attackRange>5 and swing then
        -- Lift the casting hand ahead of projectile release and recoil at contact.
        local release=ease(phase/.22)
        local settle=1-ease((phase-.48)/.47)
        local recoil=sin(math.pi*math.min(1,math.max(0,(phase-.22)/.28)))
        raise=-69*release*settle+19*recoil
        wrist=14*release*settle
        turn=16*release*settle
        pitch=-13*recoil
        brace=-29*settle
        reach=-.12*recoil
        if s.champion=="pylon" or s.champion=="seer" then lift=lift+.21*release*settle end
    elseif s.champion=="forklift" then
        pitch=pitch+7
        raise=raise-12
    elseif s.champion=="badger" then
        pitch=pitch+13
        lift=lift-.11
    end
    local rise=0
    if s.recall then
        local t=8-(s.recall-s.time)
        local gather=ease(t/.55)
        local release=ease((t-6.9)/1.1)
        local float=ease((t-.45)/1.1)
        local ranged=s.attackRange>5
        pitch=gather*(26-33*float+4*sin(3*t))
        raise=gather*((ranged and -74 or -40)-48*release+8*sin(t*3))
        brace=gather*(-50-21*float-25*release)
        wrist=gather*(ranged and 18 or 56)
        turn=gather*(12*sin(t*1.8)+24*release)
        cape=gather*(18+14*sin(5*t))
        lift=lift-.25*gather*(1-float)
        rise=float*(.46+.13*sin(t*3.7))+1.7*release^4
    elseif s.arrived and s.time-s.arrived<.48 and s.pose=="idle" then
        local t=(s.time-s.arrived)/.48
        rise=1.6*(1-ease(t/.52))
        lift=lift-.28*sin(t*pi)^4
        pitch=pitch+28*sin(t*pi)^4
    end
    local k=swing and 1 or 1-math.exp(-dt*25)
    w.step=w.step+k*(stride-w.step)
    w.raise=w.raise+k*(raise-w.raise)
    w.turn=w.turn+k*(turn-w.turn)
    w.brace=w.brace+k*(brace-w.brace)
    w.pitch=w.pitch+k*(pitch-w.pitch)
    w.wrist=w.wrist+k*(wrist-w.wrist)
    -- Art faces +Z. Steering uses the engine's -Z forward convention.
    s.unit.position=Vec3(s.x,y+.52*fall+rise+(s.airLift or 0),s.z)
    local yaw=rot(0,180+deg(s.yaw),0)
    s.unit.rotation=yaw*rot(-88*fall,0,0)
    show(w.Footing,false)
    if s.motion then return Motion.update(s,s,dt) end
    w.Torso.t.position=w.Torso.rest+Vec3(0,lift,reach)
    w.Torso.t.rotation=rot(w.pitch-12*s.flash,w.turn-7*w.step,3*w.step+roll)
    w.Head.t.rotation=rot(-w.pitch*.4+3*sin(3*s.time),-w.turn*.4,0)
    w.LegL.t.rotation=rot(37*w.step,0,5*fall)
    w.LegR.t.rotation=rot(-37*w.step,0,-8*fall)
    w.ArmR.t.rotation=rot(w.raise,0,-17*fall)
    w.ArmL.t.rotation=rot(w.brace,0,13*fall)
    w.Cape.t.rotation=rot((running and 14 or 2)+4*sin(8*s.time)+cape,4*w.step,0)
    local grip=rot(w.wrist,0,0)
    w.Weapon.t.rotation=grip
    w.Weapon.t.position=w.hand-grip*w.hand
end

local function impact(part,time,x,y,z)
    if show(part,time>0) then
        place(part,x,y+.34,z,1.4-4*time)
    end
end

local function effects(s,w,y)
    local rot=Quat.fromEuler
    local marker=s.marker
    local kind=marker and marker.kind
    local target=s.focus
    if s.hp<=0 or (target and target.hp<=0) then target=nil end
    show(w.Move,kind=="move")
    show(w.Attack,target~=nil or kind=="attack")
    local aim=s.armed and s.abilities[s.armed]
    local reach=s.armed=="A" and not s.recall
    local preview=aim and aim.range and s.aimX and not s.recall or false
    show(w.Cast,kind=="cast" or s.recall~=nil or preview~=false)
    if target then
        -- Keep the reticle on the moving victim. Close it as the weapon comes down.
        local radius=target.role=="Siege" and 1.31 or target.slot and .92 or 1.13
        local lock=kind=="attack" and (1-marker.time*2)^4 or 0
        local snap=s.pose=="attack" and ease(s.phase/.45)*(1-ease((s.phase-.45)/.28)) or 0
        decal(s,w.Attack,target.x,target.z,radius*(1+.36*lock-.19*snap))
    end
    if marker and not (target and kind=="attack") then
        local part=kind=="move" and w.Move or kind=="attack" and w.Attack or w.Cast
        decal(s,part,marker.x,marker.z,1.08-1.65*marker.time)
    end
    impact(w.Hit,s.flash,s.x,y,s.z)
    if s.recall then
        local t=8-(s.recall-s.time)
        local finish=ease((t-6.7)/1.3)
        local radius=.05+ease(t/.42)*(1.92+.075*sin(t*5)-.72*finish)
        decal(s,w.Cast,s.x,s.z,radius)
        w.Cast.t.rotation=w.Cast.t.rotation*rot(0,t*46+finish*180,0)
        show(w.Guard,true)
        place(w.Guard,s.x,y+.14+.1*sin(4*t),s.z)
        w.Guard.t.rotation=rot(0,-t*73-120*finish,0)
        w.Guard.t.scale=Vec3(radius*.72,.5+1.7*ease(t/6)+finish^4*9,radius*.72)
        show(w.Blast,true)
        decal(s,w.Blast,s.x,s.z,.04+ease(t/.6)*(2.24-.95*finish))
        w.Blast.t.rotation=w.Blast.t.rotation*rot(0,-t*31,0)
    elseif show(w.Guard,s.shield>0 and s.hp>0) then
        w.Guard.t.scale=Vec3(1,1,1)
        place(w.Guard,s.x,y+.28+.12*sin(s.time*7),s.z)
        w.Guard.t.rotation=rot(0,s.time*90,0)
    end
    if reach then
        show(w.Blast,true)
        decal(s,w.Blast,s.x,s.z,s.attackRange)
    elseif preview then
        local dx,dz=s.aimX-s.x,s.aimZ-s.z
        local d=math.sqrt(dx*dx+dz*dz)
        local len=aim.directional and d>.001 and aim.range or math.min(d,aim.range)
        local f=len/math.max(.001,d)
        show(w.Blast,true)
        decal(s,w.Blast,s.x,s.z,aim.range)
        decal(s,w.Cast,s.x+dx*f,s.z+dz*f,aim.radius or 1)
        show(w.Chain,true)
        place(w.Chain,s.x,y+.2,s.z)
        w.Chain.t.rotation=rot(0,deg(math.atan(dx,dz)),0)
        w.Chain.t.scale=Vec3(.55,.55,math.max(.01,len))
    elseif not s.recall and show(w.Blast,s.spell=="R" and not s.action) then
        decal(s,w.Blast,s.x,s.z,7.5*math.min(1,.1+2.25*s.phase))
    end
    if not preview and show(w.Chain,s.spell=="Q" and s.victim~=nil and s.attackRange<=5) then
        local dx,dz=s.victim.x-s.x,s.victim.z-s.z
        local dy=s:height(s.victim.x)+.04-y
        local d=math.sqrt(dx*dx+dz*dz)
        place(w.Chain,s.x,y+1.36,s.z)
        w.Chain.t.rotation=rot(0,deg(math.atan(dx,dz)),0)*rot(-deg(math.atan(dy,d)),0,0)
        w.Chain.t.scale=Vec3(1,1,math.max(.01,math.sqrt(d*d+dy*dy)*math.min(1,s.phase*3)))
    end
    for i,e in ipairs(s.enemies) do
        local target=w.targets[i]
        local h=s:height(e.x)+.04
        local fall=e.hp>0 and 0 or math.min(1,(10-e.respawn)*2)
        if show(target.dummy,fall<1) then
            place(target.dummy,e.x,h+.26*fall,e.z)
            target.dummy.t.rotation=rot(0,deg(math.atan(s.x-e.x,s.z-e.z)),0)*
                rot(32*e.attack-142*e.flash-86*fall,0,0)
        end
        impact(target.hit,e.flash,e.x,h,e.z)
        if show(target.burn,e.burn>0) then
            place(target.burn,e.x,h+.22+.15*sin(s.time*17),e.z)
            target.burn.t.rotation=rot(0,s.time*146,0)
        end
    end
end

function World.update(s,dt)
    if s.wardrobe==nil then s.wardrobe=rm.scene.findByGuid(kits.marker)~=nil end
    if s.wardrobe then
        equip(s,0,s.champion,s.rig)
        if s.bots then
            for i,u in ipairs(s.bots) do equip(u,u.botIndex or i,u.heroId,s.board) end
        end
    end
    local y=s:height(s.x)+.04
    pose(s,s.rig,y,dt)
    if not s.motion and s.action and s.castPose then s:castPose(s,s.rig,"") end
    effects(s,s.rig,y)
end

return World
