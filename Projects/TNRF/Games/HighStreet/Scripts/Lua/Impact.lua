-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Impact.lua
--  Description: Reuse painted strike, shilling and projectile meshes across the three lanes.
-- =====================================================================================================================

local refs=require("ImpactRefs")
local Impact={}
local Vision=require("Vision")
local sin,cos,deg=math.sin,math.cos,math.deg

function Impact.start(s)
    local fx={active={},serial=0}
    s.impacts=fx
    for key,ids in pairs(refs) do
        local pool={next=1}
        fx[key]=pool
        for i,id in ipairs(ids) do
            local obj=assert(rm.scene.findByGuid(id),"Missing High Street effect "..key)
            pool[i]={obj=obj,t=obj:getTransform(),key=key}
        end
    end
end

local function emit(fx,key,x,y,z,life,yaw,size)
    local pool=fx[key]
    local e=pool[pool.next]
    pool.next=pool.next%#pool+1
    -- Keep persistent danger markers ahead of short-lived impact sparks.
    if e.live and e.protected then
        for i=1,#pool-1 do
            local nextSlot=pool[pool.next]
            pool.next=pool.next%#pool+1
            if not nextSlot.live or not nextSlot.protected then e=nextSlot break end
            if nextSlot.life-nextSlot.age<e.life-e.age then e=nextSlot end
        end
    end
    if not e.live then
        e.live=true
        fx.active[#fx.active+1]=e
    end
    e.x,e.y,e.z=x,y,z
    e.orbit,e.tx,e.victim,e.special,e.protected,e.owner=nil,nil,nil,nil,nil,nil
    e.cast,e.extending,e.bolt=nil,nil,nil
    e.life,e.age,e.yaw,e.size=life,0,yaw,size
    return e
end
Impact.emit=emit

local function visible(s,x,y,z)
    local u,v=s:project(x,y,z)
    return u and u>-.12 and u<1.12 and v>-.22 and v<1.22
end

local function colour(team)
    return team==1 and "Teal" or "Red"
end

-- Only two lights per team can be active. Extra simultaneous shots retain their
-- emissive sheets without competing for the scene's remaining light slots.
local function illuminate(fx,prefix,x,y,z,phase,size,life,source)
    if not fx[prefix.."Aura"] then return end
    for i=1,2 do
        local e=emit(fx,prefix..(i==1 and "Aura" or "Light"),x,y,z,life,0,size)
        e.special,e.phase,e.owner=i==1 and "aura" or "light",phase,source and source.owner
        if phase=="flight" then
            e.tx,e.tz,e.victim,e.arc=source.tx,source.tz,source.victim,source.arc
        end
    end
end

function Impact.seal(s,t,life)
    local slot=t.warder.slot
    local key=colour(t.team).."Seal"
    if not s.impacts[key] then return end
    local e=emit(s.impacts,key,t.x+2*slot.dx,s:height(t.x)+2.86,t.z+2*slot.dz,
        life,deg(math.atan(slot.dx,slot.dz)),1.42)
    e.special,e.owner="seal",t
    illuminate(s.impacts,colour(t.team),e.x,e.y,e.z,"charge",2.35,life,e)
end

-- Deterministic bursts use a different seed per contact and never touch the
-- game's random stream. Speed, spread and lifetime are independent per spark.
local function discharge(fx,key,x,y,z,seed,count,power,dx,dz)
    local distance=math.max(.01,math.sqrt((dx or 0)^2+(dz or 0)^2))
    local ax,az=(dx or 0)/distance,(dz or 0)/distance
    for i=1,count do
        local angle=seed+i*2.399963
        local speed=power*(10+7*sin(i*11+seed))
        local lift=power*(3.8+4.7*cos(i*7.1+seed))
        local life=power*(.35+.16*sin(i*17.2+seed))
        local e=emit(fx,key,x,y,z,life,0,.46+.21*cos(angle*5))
        e.special="ember"
        e.vx,e.vz=speed*cos(angle)+ax*4,speed*sin(angle)+az*4
        e.vy,e.drag=lift,3.2+1.4*sin(angle*3)
    end
end

-- The shape is as important as the colour. Keep these in sync with Art/impact.py.
local colours={binlid="Honey",forklift="Fire",hedge="Ivy",badger="Rose",kettle="Foam",
    pylon="Ice",warden="Honey",dart="Fire",lollipop="Ivy",seer="Lilac"}
local function side(team) return team==1 and "Ice" or "Fire" end

local function bloom(fx,key,x,y,z,r,life)
    local e=emit(fx,key.."Bloom",x,y,z,life,0,r)
    e.special="bloom"
    return e
end

local function wave(fx,key,x,y,z,r,life)
    local e=emit(fx,key.."Wave",x,y+.31,z,life,0,r)
    e.special="ripple"
    return e
end

-- Arena.hidden is relative to the local viewer. The opposite team's
-- sight of a friendly caster must never gate their effects.
local function lit(s,x,z)
    return s.impacts and s.impacts.Beacon and (not s.vision or Vision.point(s,1,x,z))
        and visible(s,x,s:height(x)+1,z)
end

function Impact.burst(s,key,x,z,r,count,dx,dz)
    if not lit(s,x,z) then return end
    local fx=s.impacts
    fx.seed=((fx.seed or 0)+2.39996)%6.283185
    local y=s:height(x)
    bloom(fx,key,x,y+.98,z,r,.12+math.min(.19,.043*r))
    if count>0 then
        discharge(fx,key.."Fleck",x,y+.88,z,fx.seed,count,math.min(1.32,.34+.21*r),dx,dz)
    end
    if r>=1.7 then wave(fx,key,x,y,z,r,.36) end
    if r>=3.35 and not fx.Beacon[1].live then
        local flash=emit(fx,"Beacon",x,y+1.52,z,.32,0,1)
        flash.special,flash.phase="light","contact"
    end
end

local function mark(fx,id,x,y,z,r,life,yaw,mode)
    local e=emit(fx,id.."Mark",x,y,z,life,yaw,r)
    e.special,e.id,e.mode="mark",id,mode
    return e
end

local function link(s,key,x,z,tx,tz,r,life)
    local e=emit(s.impacts,key,x,s:height(x)+1.26,z,life,0,r)
    e.special,e.tx,e.tz="link",tx,tz
    return e
end

local function fly(fx,id,x,y,z,tx,tz,life,r,victim,cast)
    local e=mark(fx,id,x,y,z,r,life,0,"fly")
    e.tx,e.tz,e.victim,e.cast=tx,tz,victim,cast
    e.protected,e.nextTrace=cast~=nil,0
    e.arc=id=="kettle" and 2.35 or id=="seer" and .68 or id=="dart" and 0 or .17
    return e
end

-- The two jabs are cosmetic. Only Arsenal resolves the bite, once.
local function rake(s,x,z,dx,dz,hand,reach,delay,actor,action)
    local distance=math.sqrt(dx*dx+dz*dz)
    if distance<.1 or not lit(s,x,z) then return end
    local a=deg(math.atan(dx,dz))
    local big=reach>1
    local life=big and .175 or .086
    for i=-1,1 do
        local lag=delay+(i+1)*.009
        local e=emit(s.impacts,"SettRake",x,s:height(x)+1.75,z,life+lag,a,math.min(distance,reach))
        e.special,e.turn,e.delay,e.mode="rake",hand,lag,i
        e.owner,e.cast,e.heavy=actor,action,big
    end
end

local function grit(s,x,z,dx,dz,count)
    if not lit(s,x,z) then return end
    local a=math.atan(dx,dz)
    for i=1,count do
        local heading=a+1.46*sin(i*2.4)
        local speed=1.5+2.4*math.abs(cos(7*i))
        local e=emit(s.impacts,"SettGrit",x,s:height(x)+.1,z,.28+.14*sin(i*1.73),71*i,.09+.07*cos(i*5))
        e.special,e.vx,e.vz="grit",speed*sin(heading),speed*cos(heading)
    end
end

-- The first gust stays on the slow. The leaves return to the moving caster
-- on each one-second heal, using the same field clock as Mobility.
local function helpings(s,u,field,radius)
    if u.hidden then return end
    local fx=s.impacts
    for i=0,6 do
        local e=emit(fx,"LoamDust",u.x,0,u.z,.54+.035*(i%3),i*.898+.12*sin(i*7),radius)
        e.special,e.mode="roar",i
    end
    for i=0,2 do
        local mist=emit(fx,"RoarMist",u.x,0,u.z,.49+i*.058,u.yaw or 0,1)
        mist.special,mist.mode="roar",i
        local gust=emit(fx,"BriarWind",u.x,0,u.z,3,i*2.1,1)
        gust.special,gust.owner,gust.cast,gust.mode="roar",u,field,i
    end
    for i=0,8 do
        local e=emit(fx,"HedgerowLeaf",u.x,0,u.z,3,i*2.4,.77+.12*sin(i))
        e.special,e.owner,e.cast,e.mode="roar",u,field,i
    end
end

-- The dash eases out quadratically. Invert that curve so each slice
-- breaks only when Brockley crosses it, including on a shortened dash.
local function collapse(s,u,field,landing)
    if u.hidden then return end
    local dx,dz=field.x-field.a,field.z-field.b
    local length=math.sqrt(dx*dx+dz*dz)
    if length<.001 then return end
    local yaw=math.atan(dx,dz)
    local function piece(key,x,z,angle,size,life,delay)
        local e=emit(s.impacts,key,x,0,z,life+delay,angle,size)
        e.special,e.delay,e.cast="collapse",delay,field
        return e
    end
    if not landing then
        local count=math.min(7,math.ceil(length))
        for i=0,count-1 do
            local p=(i+.5)/count
            local x,z=field.a+p*dx,field.b+p*dz
            local delay=field.due*(1-math.sqrt(1-p))
            local cut=piece(i%2==0 and "SettRift" or "SettBank",x,z,yaw,length/count,.45+.03*i,delay)
            cut.mode=i
            local turn=yaw+(i%2==0 and 1 or -1)*(1.72+.36*sin(8*i))
            piece("SettFlint",x,z,turn,.22+.09*cos(i*5),.35+.13*sin(i*3.7),delay)
            piece("SettPlume",x,z,turn,1.35+.35*sin(i*4),.39,delay)
        end
    else
        for i=0,6 do
            local a=yaw+i*math.pi*2/7+.17*sin(i*4)
            local lip=piece("SettLip",field.x,field.z,a,.83+.32*cos(i*4),.54+.07*sin(i*5),0)
            lip.mode=i
            if i<6 then
                piece("SettPlume",field.x,field.z,yaw+i*math.pi/3,2.45,.51+.08*sin(i*3),0)
            end
        end
        for i=0,7 do
            local a=yaw+i*2.4
            piece("SettFlint",field.x+sin(a),field.z+cos(a),a,.31+.13*cos(i*8),.46+.12*sin(i*7),0)
        end
    end
end

-- Keep the warning on the actual target. The moving fault is cosmetic,
-- and only the Arsenal burst can drive the second half of the animation.
local function nightShift(s,u,c,warning)
    local fx=s.impacts
    local x,z=c.x,c.z
    local heading=math.atan(c.dx,c.dz)
    local function piece(key,i,angle,life,size)
        local e=emit(fx,key,x,0,z,life,angle,size)
        e.special,e.mode,e.cast="fault",i,c
        return e
    end
    if warning then
        local distance=math.sqrt((x-u.x)^2+(z-u.z)^2)
        if distance>.5 and not u.hidden then
            local cut=piece("FaultVein",0,heading,c.delay+.38,distance)
            cut.x,cut.z=u.x,u.z
        end
        for i=1,9 do
            piece("FaultVein",i,heading+i*math.pi*2/9+.11*sin(i*4),c.delay+.96,c.r*(.84+.1*sin(i*7)))
        end
        for i=0,17 do
            piece("FaultClast",i,heading+2.4*i+.32,c.delay+.57+.17*cos(i*7),.26+.11*cos(i))
        end
        return
    end
    for i=0,2 do piece("FaultCrown",i,heading,.82+.021*i,i==1 and 3.65 or 2.3) end
    for i=0,5 do piece("FaultSpur",i,heading+i*math.pi/3+.26*sin(i*4),.65+.021*i,1.13+.48*cos(i*5)) end
    for i=0,6 do piece("FaultCinder",i,heading+i*2.4,.66,2.65+.6*sin(i)) end
    for i=0,4 do piece("FaultHeat",i,heading+i*2.4,.37+.045*i,3.1+.55*cos(i*3)) end
    for i=0,9 do piece("FaultSmoke",i,heading+i*.628+.14*sin(i*4),.68+.14*cos(i*5),2.8+.63*sin(i*5)) end
    if not fx.Beacon[1].live then
        local flash=emit(fx,"Beacon",x,s:height(x)+1.7,z,.46,0,1)
        flash.special,flash.phase="light","contact"
    end
end

-- Timed shapes track the existing spell clock. No hit or movement logic lives here.
function Impact.cast(s,u,id,style,x,z,tx,tz,r,life,a,cast)
    local key=colours[id]
    local fx=s.impacts
    if not key or not fx.Beacon then return false end
    if id=="badger" and cast and cast.key=="R" and (style=="zone" or style=="burst") then
        nightShift(s,u,cast,style=="zone")
        -- Retain the team-coloured perimeter and countdown during wind-up.
        return style=="burst"
    end
    if id=="badger" and cast and cast.kind=="dash" then
        collapse(s,u,cast,style=="burst")
        return true
    end
    if id=="badger" and style=="burst" and cast and cast.kind=="regen" then
        helpings(s,u,cast,r)
        return true
    end
    local y,ty=s:height(x),s:height(tx)
    local dx,dz=tx-x,tz-z
    local big=cast and cast.key=="R"
    -- Line and cone spells report both wind-up and resolution. Punctuate the
    -- second event at contact instead of launching a second travelling attack.
    if cast and cast.width and cast.age and cast.age>0 and (style=="beam" or style=="slash")
        and (id=="dart" or id=="seer" or id=="forklift" or id=="lollipop") then
        if id=="forklift" then Impact.burst(s,key,tx,tz,2.3,8,dx,dz) end
        return true
    end
    if style=="zone" or style=="trap" then
        local glyph=mark(fx,id,tx,ty+.4,tz,r*.63,life,a,"charge")
        glyph.cast=cast
        if id=="kettle" or id=="hedge" then
            local shot=fly(fx,id,u.x,s:height(u.x)+1.5,u.z,tx,tz,math.min(.42,cast and cast.delay or life),.69)
            shot.arc=2.1
        end
        return false
    end
    if style=="bolt" then
        fly(fx,id,x,y+1.56,z,tx,tz,life,id=="dart" and 1.12 or .87,nil,cast)
        if id=="binlid" then
            local chain=link(s,"Chain",x,z,tx,tz,1,life)
            chain.cast,chain.extending=cast,true
        end
        bloom(fx,key,x,y+1.51,z,1.34,.17)
        return true
    elseif style=="shield" then
        local count=(id=="seer" or id=="dart") and 3 or id=="forklift" and 2 or 1
        for i=1,count do
            local e=mark(fx,id,x,y,z,count==1 and 1.33 or .78,life,360*i/count,"guard")
            e.owner=u
        end
        Impact.burst(s,key,x,z,1.35,5)
        return true
    elseif style=="beam" or style=="dash" then
        if id=="pylon" then
            link(s,"ArcFlash",x,z,tx,tz,life>.2 and .55 or 1.65,life)
            local spread=math.min(1.25,r)/math.max(.1,math.sqrt(dx*dx+dz*dz))
            for j=-1,1,2 do
                local k=.42+j*.12
                local ray=link(s,"ArcFlash",x+dx*k,z+dz*k,x+dx*.83+j*dz*spread,
                    z+dz*.83-j*dx*spread,.76,life)
                ray.yaw=j*58
            end
        elseif id=="binlid" or id=="warden" then
            local cable=link(s,"Chain",x,z,tx,tz,1.15,life)
            if id=="warden" then
                cable.extending=true
                fly(fx,id,x,y+1.26,z,tx,tz,life,.73)
            end
        elseif id=="kettle" then
            for i=1,7 do
                local k=i/8
                local px=x+dx*k
                local cloud=bloom(fx,"Foam",px,s:height(px)+.38,z+dz*k,1.24,life)
                cloud.special,cloud.yaw="vapour",i*2.4
            end
        elseif id=="badger" or id=="hedge" then
            for i=1,4 do
                local k=i/5
                local px=x+dx*k
                local claw=mark(fx,id,px,s:height(px),z+dz*k,.89,life+.18,a,"thorn")
                claw.delay=k*.58
            end
        elseif id=="dart" then
            for i=-1,1,2 do
                local turn=math.atan(dx,dz)
                local ox,oz=cos(turn)*i*.43,-sin(turn)*i*.43
                link(s,"Comet",x+ox,z+oz,tx+ox,tz+oz,.39,life)
            end
        elseif id=="forklift" then
            local plough=mark(fx,id,x,y+.3,z,math.min(1.8,r),life,a,"plough")
            plough.tx,plough.tz=tx,tz
        elseif id=="lollipop" then
            for i=1,6 do
                local k=i/7
                local px,pz=x+dx*k,z+dz*k
                local thorn=mark(fx,id,px,s:height(px),pz,1.18,life+.18,a,"thorn")
                thorn.delay=k*.56
            end
        else
            link(s,"Comet",x,z,tx,tz,.73,life)
        end
        bloom(fx,key,x,y+1,z,1.3,.19)
        return style=="dash" or life<=.2
    elseif style=="slash" then
        if id=="badger" then
            if not cast then
                -- Ambush already has a full Q trail. Add only the heal glint.
                bloom(fx,"Ivy",x,y+1.12,z,1.18,.27)
            elseif cast.age==0 then
                rake(s,x,z,dx,dz,1,.96,0)
                rake(s,x,z,dx,dz,-1,2.88,.042)
                grit(s,x,z,-dx,-dz,6)
            else
                local d=math.min(.69,2.65/math.max(.01,math.sqrt(dx*dx+dz*dz)))
                grit(s,x+d*dx,z+d*dz,dx,dz,8)
            end
            return true
        elseif id=="seer" then
            for i=-2,2 do
                local turn=i*.16
                fly(fx,id,x,y+1.35,z,x+dx*cos(turn)-dz*sin(turn),z+dz*cos(turn)+dx*sin(turn),life,.74)
            end
        else
            mark(fx,id,x+dx*.52,y+.82,z+dz*.52,math.min(2.7,r+1),life,a,"strike")
        end
    elseif style=="burst" then
        local size=math.min(4.8,math.max(1.05,r*.83))
        Impact.burst(s,key,tx,tz,size,big and 17 or 7,dx,dz)
        mark(fx,id,tx,ty+.39,tz,size*.83,.39,a,"strike")
        if id=="kettle" then
            for i=1,6 do
                local cloud=bloom(fx,"Foam",tx+cos(i*2.4)*r*.44,ty+.56,tz+sin(i*2.4)*r*.44,1.05,.42+i*.068)
                cloud.special,cloud.yaw="steam",i
            end
        elseif id=="hedge" then
            for i=1,3 do
                local coin=emit(fx,"Shilling",tx,ty+.8,tz,.44+i*.06,-45,.28)
                coin.owner=u
                coin.dx,coin.dz,coin.high=cos(i*2.1),sin(i*2.1),1.6
            end
        elseif id=="binlid" or id=="forklift" then
            if big then
                for i=1,4 do
                    local angle=i*math.pi*.5
                    if id=="forklift" then
                        local rail=mark(fx,id,tx,ty,tz,1.34,.38,i*90,"plough")
                        rail.tx,rail.tz=tx+sin(angle)*r,tz+cos(angle)*r
                    else
                        link(s,"Chain",tx,tz,tx+sin(angle)*r*.74,tz+cos(angle)*r*.74,.91,.27)
                    end
                end
            end
            emit(fx,"Chip",tx,ty+.52,tz,.41,a,math.min(3,r))
        elseif id=="seer" and big then
            for i=1,5 do
                local turn=i*1.257
                fly(fx,id,tx,ty+1,tz,tx+cos(turn)*r,tz+sin(turn)*r,.42,.64)
            end
        end
        return true
    end
    return false
end

-- Wind-up follows the same action object as the spell. If crowd control
-- cancels the action, the gathering streaks disappear with it.
function Impact.gather(s,u,c)
    if c.key~="Q" and c.key~="R" then return end
    local id=u==s and s.champion or u.heroId
    local key=colours[id]
    if not key or u.hidden or not lit(s,u.x,u.z) then return end
    if id=="badger" and c.key=="Q" then
        rake(s,u.x,u.z,c.tx-u.x,c.tz-u.z,-1,.85,.041,u,c)
        return
    end
    if id=="badger" and c.key=="R" then
        for i=0,4 do
            local e=emit(s.impacts,"FaultHeat",u.x,0,u.z,c.duration*.52,i*2.4,1.35)
            e.special,e.owner,e.cast="fault",u,c
        end
        return
    end
    local big=c.key=="R"
    local count=big and 7 or 3
    local life=c.duration*(big and .52 or .4)
    for i=1,count do
        local e=emit(s.impacts,key.."Fleck",u.x,s:height(u.x)+1.45,u.z,life,
            i*360/count,big and 2.65 or 1.38)
        e.special,e.owner,e.cast,e.turn="gather",u,c,id=="seer" and 135 or id=="pylon" and 0 or 38
    end
end

-- Spell geometry is emitted once per cast. Extra victims only get contact
-- light and a few particles kicked away from the caster.
function Impact.contact(s,u,v,burn)
    local key=colours[u==s and s.champion or u.heroId]
    if not key or not lit(s,v.x,v.z) then return end
    Impact.burst(s,burn and "Fire" or key,v.x,v.z,burn and .45 or v.slot and .68 or 1.08,
        burn and 1 or v.slot and 2 or 5,v.x-u.x,v.z-u.z)
end

function Impact.basic(s,u,v)
    local id=u==s and s.champion or u.heroId
    local key=colours[id]
    if not key or not s.impacts or not s.impacts.Beacon then return false end
    local x,z=v.x,v.z
    if not lit(s,x,z) then return true end
    local dx,dz=x-u.x,z-u.z
    local close=(u==s and s.attackRange or u.range or 0)<=5
    Impact.burst(s,key,x,z,close and 1.28 or .9,id=="dart" and 2 or 4,dx,dz)
    if close then
        local a=deg(math.atan(dx,dz))
        local e=mark(s.impacts,id,x,s:height(x)+.79,z,1.24,.24,a,"strike")
        if id=="lollipop" then e.mode,e.delay="thorn",0 end
    elseif id=="kettle" then
        local puff=bloom(s.impacts,"Foam",x,s:height(x)+1,z,.62,.45)
        puff.special="steam"
    end
    return true
end

function Impact.control(s,v,kind,seconds)
    if v.hidden or not lit(s,v.x,v.z) then return end
    local key=kind=="slow" and "Ice" or kind=="root" and "Ivy" or "Honey"
    local e=wave(s.impacts,key,v.x,s:height(v.x),v.z,v.slot and .72 or 1.12,seconds)
    e.special,e.owner,e.mode,e.wave="control",v,kind,v.wave
end

function Impact.monster(s,u,stage)
    if not s.impacts or not s.impacts.Beacon then return end
    local key=u.role=="dragon" and "Fire" or u.role=="baron" and "Lilac" or
        u.role=="herald" and "Honey" or u.name=="Fly Agaric" and "Ivy" or
        u.name=="Kiln Ogre" and "Fire" or "Foam"
    if stage=="death" then
        Impact.burst(s,key,u.x,u.z,u.epic and 5 or 2.25,u.epic and 23 or 9)
    elseif lit(s,u.tx,u.tz) then
        if stage=="warn" then
            local e=wave(s.impacts,key,u.tx,s:height(u.tx),u.tz,u.radius,u.delay)
            e.special,e.owner,e.round="fuse",u,u.round
        else
            if u.role=="dragon" and lit(s,u.x,u.z) then
                local breath=link(s,"Comet",u.x,u.z,u.tx,u.tz,2.6,.25)
                breath.y=breath.y+1.4
            end
            Impact.burst(s,key,u.tx,u.tz,u.heavy and 4.1 or u.epic and 2.65 or 1.28,u.heavy and 16 or 6)
        end
    end
end

function Impact.hit(s,x,z,team,kind,dx,dz)
    if s.vision and not Vision.point(s,1,x,z) then return end
    local fx=s.impacts
    local y=s:height(x)
    if not visible(s,x,y+1,z) then return end
    fx.serial=fx.serial+1
    local a=(fx.serial*137.508)%360
    if kind=="tower" and fx[colour(team).."Ember"] then
        discharge(fx,colour(team).."Ember",x,y+.88,z,a,26,1,dx,dz)
        illuminate(fx,colour(team),x,y+.88,z,"contact",3.45,.265)
    elseif kind=="ultimate" then
        Impact.burst(s,"Honey",x,z,4.5,20)
        emit(fx,"Aftershock",x,y+.26,z,.36,a,7.5)
    elseif kind=="last" then
        Impact.burst(s,"Honey",x,z,1.6,8)
        -- One camera-facing glint, then a fan of coins above the falling unit.
        emit(fx,"Crown",x,y+1.48,z,.245,-45,1.23)
        emit(fx,"Gilt",x,y+.86,z,.35,a,1.47)
        for i=0,2 do
            local side=i-1
            local e=emit(fx,"Shilling",x,y+1.25,z,.54+.066*i,-45,.24+.066*(1-side*side))
            e.dx,e.dz=side*.94+.18,side*.94-.18
            e.high=1.78-.69*side*side+.12*side
        end
    elseif kind=="hero" then
        Impact.burst(s,side(team),x,z,3.4,17)
        if fx.Beacon then
            for i=1,4 do
                local trail=bloom(fx,side(team),x,y+i*.42,z,1.58-i*.13,.51+i*.115)
                trail.special,trail.yaw="steam",i
            end
        end
    elseif kind=="death" then
        Impact.burst(s,side(team),x,z,.89,3)
        emit(fx,"Chip",x,y+.54,z,.4,a,1.55)
    elseif kind=="slash" then
        Impact.burst(s,side(team),x,z,1.16,5,dx,dz)
        local angle=deg(math.atan(z-s.z,x-s.x))
        emit(fx,"Cut",x,y+1.23,z,.19,180-angle,1.36)
        emit(fx,"Gilt",x,y+1.17,z,.24,a,1.09)
    else
        local siege=kind=="siege"
        Impact.burst(s,side(team),x,z,siege and 2.32 or .84,siege and 10 or 2,dx,dz)
        if siege then
            emit(fx,"BlastWave",x,y+.25,z,.29,a,2.05)
            emit(fx,"Chip",x,y+.58,z,.34,a,1.9)
        end
        if not fx.Beacon then
            emit(fx,team==1 and "TealSparks" or "RedSparks",x,y+1.1,z,.21,a,siege and 1.72 or 1.07)
        end
    end
end

local function volleyFlash(fx,prefix,x,y,z,size,life)
    local e=emit(fx,prefix.."VolleyAura",x,y,z,life,0,size)
    e.special,e.phase="aura","contact"
end

-- Use the simulation's projectile clock, including substeps and moving victims.
function Impact.workerShot(s,u,target)
    local b=u.shot
    local prefix=colour(u.team)
    local heavy=u.role=="Siege"
    local dx,dz=target.x-u.x,target.z-u.z
    local d=math.max(.01,math.sqrt(dx*dx+dz*dz))
    local reach=math.min(d*.35,heavy and 1.04 or .95)
    local x,z=u.x+dx*reach/d,u.z+dz*reach/d
    local inset=target.structure and math.min(d*.7,target.radius*.84) or .21
    local y=s:height(x)+(heavy and 1.19 or 1.24)
    local fx=s.impacts
    if not u.hidden and visible(s,x,y,z) then
        volleyFlash(fx,prefix,x,y,z,heavy and 1.04 or .52,.105)
        if heavy then discharge(fx,prefix.."VolleyEmber",x,y,z,s.time*6,4,.46,dx,dz) end
    end
    local e=emit(fx,prefix..(heavy and "Shot" or "Bolt"),x,y,z,b.duration,0,heavy and 1.18 or 1)
    e.special,e.bolt,e.heavy,e.inset="volley",b,heavy,inset
    e.trail,e.embers=prefix.."VolleyWake",prefix.."VolleyEmber"
    e.px,e.py,e.pz,e.nextTrace=x,y,z,0
    local glow=emit(fx,prefix.."VolleyAura",x,y,z,b.duration,0,heavy and .78 or .41)
    glow.special,glow.bolt,glow.inset="volleyGlow",b,inset
end

function Impact.workerHit(s,u,v)
    local fx,prefix=s.impacts,colour(u.team)
    local dx,dz=v.x-u.x,v.z-u.z
    local d=math.max(.01,math.sqrt(dx*dx+dz*dz))
    local inset=v.structure and math.min(d*.7,v.radius*.84) or .21
    local x,z=v.x-dx*inset/d,v.z-dz*inset/d
    local y=s:height(x)+.94
    if not visible(s,x,y,z) or (s.vision and not Vision.point(s,1,x,z)) then return end
    local heavy,melee=u.role=="Siege",u.role=="Melee"
    volleyFlash(fx,prefix,x,y,z,heavy and 1.48 or melee and .49 or .65,heavy and .19 or .115)
    discharge(fx,prefix.."VolleyEmber",x,y,z,s.time*11+u.slot,heavy and 8 or melee and 3 or 2,
        heavy and .72 or .43,dx,dz)
    if melee then
        -- A narrow glint travels down the spade, ending at the contact point.
        local reach=math.min(1.45,d*.58)
        local edge=emit(fx,prefix.."VolleyWake",x,y,z,.105,deg(math.atan(dx,dz)),reach)
        edge.special,edge.tilt,edge.width="volleyWake",19,1.08
    elseif heavy then
        discharge(fx,prefix.."VolleyEmber",x,y-.54,z,s.time*3,4,.5,-dx,-dz)
    end
end

function Impact.shot(s,x,z,tx,tz,team,role,duration,victim,muzzle,id)
    if s.vision and not Vision.point(s,1,x,z) and not Vision.point(s,1,tx,tz) then return end
    local siege=role=="Siege"
    if role=="Melee" or duration<=0 then return end
    local key=team==1 and (siege and "TealShot" or "TealBolt") or (siege and "RedShot" or "RedBolt")
    local y=s:height(x)+(siege and 1.56 or 1.03)
    if muzzle then
        x,y,z=x+2*muzzle.dx,s:height(x)+2.86,z+2*muzzle.dz
        local prefix=colour(team)
        if s.impacts[prefix.."Lance"] then
            if visible(s,x,y,z) then
                discharge(s.impacts,prefix.."Ember",x,y,z,s.time*5,7,.62,tx-x,tz-z)
            end
            local shot=emit(s.impacts,prefix.."Lance",x,y,z,duration,0,1.16)
            shot.tx,shot.tz,shot.victim,shot.arc=tx,tz,victim,.86
            shot.special,shot.trail,shot.nextTrace="lance",prefix.."Wake",.025
            shot.embers=prefix.."Ember"
            shot.px,shot.py,shot.pz=x,y,z
            if visible(s,x,y,z) or visible(s,tx,s:height(tx)+1,tz) then
                illuminate(s.impacts,prefix,x,y,z,"flight",1.83,duration,shot)
            end
            return
        end
    end
    if not muzzle and s.impacts.Beacon then
        local hue=colours[id] or side(team)
        if lit(s,x,z) then bloom(s.impacts,hue,x,y,z,siege and 1.12 or .64,.12) end
        if colours[id] then
            fly(s.impacts,id,x,y+.37,z,tx,tz,duration,.68,victim)
            return
        end
    end
    local e=emit(s.impacts,key,x,y,z,duration,0,siege and 1.58 or 1)
    if s.impacts.Beacon then
        e.special,e.nextTrace,e.trail="tracer",.036,side(team).."Fleck"
    end
    e.tx,e.tz,e.victim=tx,tz,victim
    e.arc=muzzle and .86 or siege and 2.65 or .47
end

function Impact.recall(s,kind,actor)
    actor=actor or s
    if actor.hidden or not s.impacts then return end
    local fx,x,z=s.impacts,actor.x,actor.z
    local y=s:height(x)
    if not visible(s,x,y+1,z) then return end
    if fx.Beacon then
        local hue=side(actor.team)
        if kind=="channel" then
            local e=wave(fx,hue,x,y,z,1.86,.83)
            e.special,e.owner="returning",actor
            local light=bloom(fx,hue,x,y+.36,z,1.08,.55)
            light.special,light.yaw="steam",s.time*6
        else
            Impact.burst(s,hue,x,z,kind=="arrive" and 3 or 1.3,kind=="arrive" and 12 or 5)
        end
    end
    if kind=="channel" then
        local e=emit(fx,"Crown",x,y+.16,z,.78,-45,.26)
        e.orbit=s.time*4.2
    else
        emit(fx,actor.team==2 and "RedSparks" or "TealSparks",x,y+.42,z,.48,60,kind=="arrive" and 2.25 or 1.16)
        if kind=="arrive" then
            emit(fx,"BlastWave",x,y+.25,z,.55,0,2.85)
            emit(fx,"Crown",x,y+2.4,z,.39,-45,1.3)
        end
    end
end

local function show(e,active)
    if active~=e.shown then
        e.obj.active=active
        e.shown=active
    end
end

local function drawRoar(s,e)
    local x,z,i,a=e.x,e.z,e.mode,e.yaw
    local rot=Quat.fromEuler
    local height
    if e.owner then
        local u=e.owner
        if u.hp<=0 then e.age=e.life show(e,false) return end
        if u.hidden then show(e,false) return end
        x,z=u.x,u.z
    end
    if not lit(s,x,z) then show(e,false) return end
    if e.owner then
        local clock=e.cast.age
        local beat=math.floor(clock)
        local delay=.06+.021*(i%4)
        local t=(clock-beat-delay)/(1-delay)
        if t<=0 or beat>=3 or (beat>0 and i%2==1) then show(e,false) return end
        local strength=sin(math.pi*t)^.6*(beat==0 and 1 or .72)
        if e.key=="HedgerowLeaf" then
            local angle=a+beat*1.84+4.2*t
            local distance=.52+(1-t)*(1.6+.45*sin(i*9))
            x,z=x+distance*cos(angle),z+distance*sin(angle)
            height=.12+t*(2.25+.58*cos(i*4))
            local size=e.size*strength
            e.t.rotation=rot(0,90-deg(angle),0)*rot(28*sin(i+8*t),0,36*cos(i-9*t))
            e.t.scale=Vec3(size,size,size)
        else
            local radius=.85+(1-t)*1.04
            height=.11+.4*i+1.25*t
            e.t.rotation=rot(0,deg(a-4.2*t+beat*1.84),0)
            e.t.scale=Vec3(radius,strength,radius)
        end
    else
        local dust=e.key=="LoamDust"
        local delay=dust and .055 or .09+i*.054
        local t=(e.age-delay)/(e.life-delay)
        if t<=0 then show(e,false) return end
        local size=sin(math.pi*t)^.65
        if dust then
            local distance=e.size*(.16+.84*(1-(1-t)^3))
            x,z=x+distance*cos(a),z+distance*sin(a)
            height=.17+.36*t
            e.t.rotation=rot(0,90-deg(a),0)*rot(86+8*sin(i*4),0,0)
            e.t.scale=Vec3((2.9+.62*sin(i*5))*size,1.5*size,1)
        else
            local distance=.54+1.15*t
            local drift=.24*(i-1)*sin(t*3)
            x,z=x-distance*sin(a)+drift*cos(a),z-distance*cos(a)-drift*sin(a)
            height=2.6+1.03*t
            e.t.rotation=s.camera.rotation*rot(0,0,22*sin(i*3+t*4))
            e.t.scale=Vec3((.8+.64*t)*size,(.58+.57*t)*size,1)
        end
    end
    e.t.position=Vec3(x,s:height(x)+height,z)
    show(e,true)
end

local function drawCollapse(s,e)
    local f=e.cast
    if e.delay>0 and f.age<e.delay then
        if f.cancelled or f.u.hp<=0 then e.age=e.life end
        show(e,false)
        return
    end
    local t=(e.age-e.delay)/(e.life-e.delay)
    local x,z,a,r=e.x,e.z,e.yaw,e.size
    if t<=0 or not lit(s,x,z) then show(e,false) return end
    local rot=Quat.fromEuler
    local rise=math.min(1,t*8)
    local strength=rise*(1-t^3)
    local arc=4*t*(1-t)
    local height=0
    if e.key=="SettLip" then
        local distance=1.02+(1.36+.2*sin(e.mode*5))*(1-(1-t)^3)
        x,z=x+distance*sin(a),z+distance*cos(a)
        height=-.24*(1-strength)
        e.t.rotation=rot(0,deg(a)-90,0)
        e.t.scale=Vec3(strength,strength*r,strength)
    elseif e.key=="SettFlint" then
        local distance=t*(.85+2*r)
        x,z=x+distance*sin(a),z+distance*cos(a)
        height=arc*(.51+3.36*r)
        e.t.rotation=rot(425*t,deg(a),-337*t)
        local size=r*strength
        e.t.scale=Vec3(size,size,size)
    elseif e.key=="SettPlume" then
        local distance=(1-(1-t)^2)*r
        x,z=x+distance*sin(a),z+distance*cos(a)
        height=.18+.46*t
        local size=r*arc
        e.t.rotation=s.camera.rotation*rot(0,0,18*sin(a+3*t))
        e.t.scale=Vec3(size,.73*size,1)
    else
        local slope=(s:height(x+.5)-s:height(x-.5))
        height=.032
        e.t.rotation=rot(0,0,deg(math.atan(slope)))*rot(0,deg(a),0)
        e.t.scale=Vec3(strength*(1+.16*sin(e.mode*4)),strength,r*1.03)
    end
    e.t.position=Vec3(x,s:height(x)+height,z)
    show(e,true)
end

local function drawFault(s,e,t)
    local x,z,a,r,i=e.x,e.z,e.yaw,e.size,e.mode
    local rot=Quat.fromEuler
    local y=0
    if e.owner then
        local u=e.owner
        if u.hp<=0 or u.hidden or (u==s and s.action or u.cast)~=e.cast
            or e.cast.released then show(e,false) return end
        local d=1.2*(1-t)
        x,z=u.x+sin(a)*d,u.z+cos(a)*d
        local size=r*sin(math.pi*t)
        y=.42+.7*t
        e.t.rotation=s.camera.rotation
        e.t.scale=Vec3(size,size,1)
    elseif e.key=="FaultVein" then
        local clock=e.cast.age
        local grow=i==0 and clock/.18 or (clock-.12-.017*i)/.25
        if grow<=0 then show(e,false) return end
        local length=r*math.min(1,grow)
        local width=math.min(1,grow)*(1-t^5)
        local endX=x+sin(a)*length
        local slope=(s:height(endX)-s:height(x))/math.max(.001,length)
        y=.041+.005*i
        e.t.rotation=rot(0,deg(a),0)*rot(-deg(math.atan(slope)),0,0)
        e.t.scale=Vec3(width,1,length*math.sqrt(1+slope*slope))
    elseif e.key=="FaultClast" then
        local c=e.cast
        local lift=math.min(1,math.max(0,(c.age-.06-.01*i)/(c.delay-.06-.01*i)))
        local f=c.done and math.max(0,(e.age-c.delay)/(e.life-c.delay)) or 0
        local d=(2.4+.9*sin(i*4))*(1-.52*lift)+f*(2+.65*sin(i*3))
        x,z=x+d*sin(a),z+d*cos(a)
        y=(1-f)*lift*(.42+.31*sin(i*8))+4*f*(1-f)*(1.8+.83*sin(i*3))
        local size=r*lift*(1-f^4)
        if size<.001 then show(e,false) return end
        e.t.rotation=rot(deg(a+8*f),deg(2*lift),deg(lift+6*f))
        e.t.scale=Vec3(size,size,size)
    elseif e.key=="FaultCrown" or e.key=="FaultSpur" then
        local f=(e.age-.021*i)/(e.life-.021*i)
        if f<=0 then show(e,false) return end
        local thrust=1-math.max(0,1-f*7)^3
        local fall=math.max(0,(f-.32)/.68)^1.55
        local size=thrust*(1-fall)
        if e.key=="FaultCrown" then
            local lateral=(i-1)*1.12
            local along=.48*sin(i*5)
            x,z=x+lateral*cos(a)+along*sin(a),z-lateral*sin(a)+along*cos(a)
            a=a+(1-i)*1.24-.14
        else
            x,z=x+2.32*sin(a),z+2.32*cos(a)
            a=a-math.pi*.5
        end
        y=-fall*.65
        e.t.rotation=rot(0,deg(a),0)
        e.t.scale=Vec3(math.sqrt(size),size*r,math.sqrt(size))
    elseif e.key=="FaultCinder" then
        x,z=x+3.15*t*sin(a),z+3.15*t*cos(a)
        y=4*t*(1-t)*r
        local size=sin(math.pi*t)^.48
        e.t.rotation=rot(0,deg(a),80*t)
        e.t.scale=Vec3(size,size,size)
    else
        local heat=e.key=="FaultHeat"
        local d=heat and 1.08 or e.cast.r*(1-(1-t)^3)
        x,z=x+d*sin(a),z+d*cos(a)
        y=heat and .44+.86*t or .31+.73*t
        local size=r*(heat and (1-t)^1.5 or sin(math.pi*t)^.72)
        e.t.rotation=s.camera.rotation*rot(0,0,22*sin(a+2*t))
        e.t.scale=Vec3(size,size*(heat and 1.45 or .68),1)
    end
    y=y+s:height(x)
    if not visible(s,x,y,z) or (s.vision and not Vision.point(s,1,x,z)) then show(e,false) return end
    e.t.position=Vec3(x,y,z)
    show(e,true)
end

local function draw(s,e,t)
    if e.special=="fault" then drawFault(s,e,t) return end
    if e.special=="collapse" then drawCollapse(s,e) return end
    if e.special=="roar" then drawRoar(s,e) return end
    local rot=Quat.fromEuler
    local k=e.key
    local x,y,z=e.x,e.y,e.z
    local r,h,a=e.size,e.size,e.yaw
    local pitch,roll=0,0
    if e.bolt then
        local b=e.bolt
        local tx,tz=b.target.x,b.target.z
        local vx,vz=tx-b.x0,tz-b.z0
        local fraction=math.min(.7,e.inset/math.max(.01,math.sqrt(vx*vx+vz*vz)))
        tx,tz=tx-vx*fraction,tz-vz*fraction
        local dx,dz=tx-x,tz-z
        local dy=s:height(tx)+.94-y
        x,z=x+dx*t,z+dz*t
        y=y+dy*t+(b.y-1.1)
        if not visible(s,x,y,z) or (s.vision and not Vision.point(s,1,x,z)) then
            e.px,e.py,e.pz,e.nextTrace=x,y,z,e.age+.03
            show(e,false)
            return
        end
        e.t.position=Vec3(x,y,z)
        if e.special=="volleyGlow" then
            e.t.rotation=s.camera.rotation
            e.t.scale=Vec3(r,r,1)
        else
            local span=math.sqrt(dx*dx+dz*dz)
            local tilt=dy+(e.heavy and 10 or 1.5)*(1-2*t)
            e.t.rotation=rot(0,deg(math.atan(dx,dz)),0)*rot(-deg(math.atan(tilt,span)),0,0)
            e.t.scale=Vec3(r,r,r)
            if e.age>=e.nextTrace then
                local vx,vy,vz=x-e.px,y-e.py,z-e.pz
                local flat=math.sqrt(vx*vx+vz*vz)
                local len=math.sqrt(flat*flat+vy*vy)
                if len>.08 then
                    local tail=emit(s.impacts,e.trail,x,y,z,e.heavy and .13 or .085,
                        deg(math.atan(vx,vz)),len*1.22)
                    tail.special,tail.tilt,tail.width="volleyWake",-deg(math.atan(vy,flat)),e.heavy and 1.4 or .75
                    if e.heavy then discharge(s.impacts,e.embers,x,y,z,40*t,1,.32,-vx,-vz) end
                    e.px,e.py,e.pz,e.nextTrace=x,y,z,e.age+.034
                end
            end
        end
        show(e,true)
        return
    elseif e.special=="rake" then
        if e.age<=e.delay or (e.owner and (e.owner.hp<=0 or
            (e.owner==s and s.action or e.owner.cast)~=e.cast)) then show(e,false) return end
        local f=(e.age-e.delay)/(e.life-e.delay)
        local head=1-math.max(0,1-f/.56)^2
        local tail=math.max(0,(f-.33)/.67)^1.45
        local width=math.min(1,f*6)*(1-tail)
        local offset=-e.turn*(.14+.30*head)+e.mode*.23
        local along=math.min(.79,r*.83)+tail*r*.7
        local yaw=math.rad(a)
        x,z=x+sin(yaw)*along+cos(yaw)*offset,z+cos(yaw)*along-sin(yaw)*offset
        y=s:height(x)+1.84+e.mode*.12-tail*.68
        if width<.01 or not visible(s,x,y,z) then show(e,false) return end
        e.t.position=Vec3(x,y,z)
        e.t.rotation=rot(0,a-e.turn*(23-17*head)+e.mode*6,0)
        e.t.scale=Vec3(width*(e.heavy and 1.34 or .69),width*(e.heavy and 1 or .48),
            (head-tail)*r*(1-.12*math.abs(e.mode)))
        show(e,true)
        return
    elseif e.special=="grit" then
        x,z=x+e.vx*e.age,z+e.vz*e.age
        y=s:height(x)+.07+6*e.life*e.life*4*t*(1-t)
        r=r*(1-t^3)
        h=r*.75
        pitch,a=432*t,a+266*t
    elseif e.special=="gather" then
        local u=e.owner
        if u.hp<=0 or u.hidden or (u==s and s.action or u.cast)~=e.cast
            or e.cast.released then show(e,false) return end
        local angle=math.rad(a+e.turn*t)
        local reach=r*(1-t*t)
        local lift=.55*sin(a)
        x,z=u.x+reach*sin(angle),u.z+reach*cos(angle)
        y=s:height(u.x)+1.45+lift*reach
        local w=math.max(.01,sin(math.pi*t)*.56)
        e.t.position=Vec3(x,y,z)
        e.t.rotation=rot(deg(math.atan(lift)),deg(angle)+180,0)
        e.t.scale=Vec3(w,w,r*w*.83)
        show(e,true)
        return
    elseif e.special=="bloom" or e.special=="steam" or e.special=="vapour" then
        if e.special=="vapour" then
            y=y+.9+.59*sin(11*t+a)
            r=r*(.78+.21*cos(15*t+a))*(1-t^7)
        elseif e.special=="steam" then
            x,z=x+.38*t*sin(a+t*3),z+.29*t*cos(a)
            y=y+2.63*t
            r=r*sin(math.pi*t)^.75
        else
            r=r*(.85+.15*math.min(1,12*t))*(1-t)^1.6
        end
        e.t.position=Vec3(x,y,z)
        e.t.rotation=s.camera.rotation
        e.t.scale=Vec3(r,r,1)
        show(e,visible(s,x,y,z))
        return
    elseif e.special=="returning" then
        if not e.owner.recall or e.owner.hidden then show(e,false) return end
        r=r*(1-t)^.64
        a,h,y=t*180,.2,y+3.75*t*t
    elseif e.special=="ripple" or e.special=="fuse" or e.special=="control" then
        local u=e.owner
        if u and (u.hp<=0 or u.hidden) then show(e,false) return end
        if e.special=="control" then
            if u.wave~=e.wave then show(e,false) return end
            x,z=u.x,u.z
            local high=e.mode=="stun" or e.mode=="knockup"
            y=s:height(x)+(high and (u.slot and 1.95 or 2.8)+(u.airLift or 0) or .33)
            r=r*(.82+.1*sin(14*t))*(1-t^6)
            pitch=high and 23 or 0
        elseif e.special=="fuse" then
            if not u.tell or u.round~=e.round then show(e,false) return end
            r=r*(1-t)
        else
            r=r*(.19+.81*(1-(1-t)^3))
            y=y+.13*sin(3.14*t)-.45*t^4
        end
        h=.4
        a=210*t
    elseif e.special=="link" then
        local dx,dz=e.tx-x,e.tz-z
        local dy=s:height(e.tx)+1.05-y
        local d=math.sqrt(dx*dx+dz*dz)
        local reach=e.extending and t or 1
        local width=r*(1-t^6)
        e.t.position=Vec3(x+dx*reach,y+dy*reach,z+dz*reach)
        local twist=k=="ArcFlash" and a+31*sin(47*t+a) or 0
        e.t.rotation=rot(0,deg(math.atan(dx,dz)),0)*rot(-deg(math.atan(dy,d)),0,0)*rot(0,0,twist)
        e.t.scale=Vec3(width,width,math.max(.001,math.sqrt(d*d+dy*dy)*reach))
        show(e,d>.01)
        return
    elseif e.special=="mark" then
        local id=e.id
        if e.mode=="fly" then
            if e.victim and e.victim.hp>0 then e.tx,e.tz=e.victim.x,e.victim.z end
            local dx,dz=e.tx-x,e.tz-z
            local dy=s:height(e.tx)+1-y
            x,y,z=x+t*dx,y+dy*t+4*e.arc*t*(1-t),z+t*dz
            a=deg(math.atan(dx,dz))
            pitch=-deg(math.atan(dy+4*e.arc*(1-2*t),math.sqrt(dx*dx+dz*dz)))
            roll=id=="seer" and 360*t or id=="pylon" and 26*sin(51*t) or 0
            if id=="warden" then a=a+420*t end
            if e.age>=e.nextTrace and lit(s,x,z) then
                e.nextTrace=e.age+.028
                local span=math.sqrt(dx*dx+dz*dz)*.031/e.life
                local after=emit(s.impacts,colours[id].."Fleck",x,y,z,.105,a,math.min(2.45,span))
                after.special,after.tilt="wake",pitch
                if id=="kettle" or id=="seer" then
                    local mote=bloom(s.impacts,colours[id],x,y,z,.52,.16)
                    mote.yaw=a
                end
            end
        elseif e.mode=="plough" then
            x,z=x+(e.tx-x)*t,z+(e.tz-z)*t
            y=s:height(x)+.47+.54*sin(3.14*t)
            pitch=14
        elseif e.mode=="guard" then
            if e.owner.hp<=0 or e.owner.hidden then show(e,false) return end
            x,z=e.owner.x,e.owner.z
            y=s:height(x)+1.3
            if id=="seer" or id=="dart" or id=="forklift" then
                a=a+t*(id=="seer" and 197 or id=="dart" and -375 or 18)
                local angle=math.rad(a)
                x,z=x+1.35*sin(angle),z+1.35*cos(angle)
                pitch=id=="dart" and -56 or 78
                y=y+.61*sin(t*math.pi)
            elseif id=="pylon" then
                roll,a=24*cos(32*t),180*t
            elseif id=="warden" then
                y,a=y+1.4*(1-t)^3,-45*t
            elseif id=="lollipop" then
                y,pitch=y+1.8*t,-70
            else
                a,pitch=a+t*225,56
            end
            r=r*sin(3.14*t)^.48
        elseif e.mode=="thorn" then
            local f=math.max(0,(t-e.delay)/(1-e.delay))
            y=y+1.3*sin(math.pi*f)
            pitch=-73
            r=r*sin(math.pi*f)
        elseif e.mode=="charge" then
            a=a+(id=="warden" and -1 or 1)*125*t
            r=r*(.67+.09*sin(t*13)+.24*t)
            y=y+.09*sin(t*8)
        else
            local pulse=sin(math.pi*t^.68)
            if id=="hedge" then
                a,r=a+290*t,r*pulse
            elseif id=="warden" then
                r=r*(1-t)^.7
                a=a-72*t
            elseif id=="badger" then
                a,pitch=a+145*t,27
                r=r*pulse
            elseif id=="forklift" then
                y=y+.88*(1-t)^6
                r=r*(1-t^4)
            else
                r=r*pulse
                a=a+44*t
            end
        end
        e.t.position=Vec3(x,y,z)
        e.t.rotation=rot(0,a,0)*rot(pitch,0,0)*rot(0,0,roll)
        if r<=.006 then show(e,false) return end
        e.t.scale=Vec3(r,r,r)
        show(e,r>.006 and visible(s,x,y,z) and (not s.vision or Vision.point(s,1,x,z)))
        return
    elseif e.special=="aura" or e.special=="light" then
        local power
        if e.phase=="flight" then
            local target=e.victim
            if target and target.hp>0 then e.tx,e.tz=target.x,target.z end
            x,z=x+(e.tx-x)*t,z+(e.tz-z)*t
            y=y+(s:height(e.tx)+1-y)*t+4*e.arc*t*(1-t)
            power=.76+.24*sin(math.pi*t)
        elseif e.phase=="charge" then
            if e.owner.hp<=0 then show(e,false) return end
            power=math.min(1,1.35*t)^2*(1-t^7)
        else
            power=(1-t)^2
        end
        if power<.01 or not visible(s,x,y,z) or (s.vision and not Vision.point(s,1,x,z)) then
            show(e,false)
            return
        end
        e.t.position=Vec3(x,y,z)
        if e.special=="light" then
            local watts=math.floor(power*(e.phase=="contact" and 29 or 17)+.5)
            if e.watts~=watts then
                e.obj:setProperty("Light","intensity",watts)
                e.watts=watts
            end
        else
            local size=r*math.sqrt(power)
            e.t.rotation=s.camera.rotation
            e.t.scale=Vec3(size,size,1)
        end
        show(e,true)
        return
    elseif e.special=="seal" then
        if e.owner.hp<=0 or not visible(s,x,y,z) then show(e,false) return end
        local pulse=math.min(1,t*2.7)
        local size=r*(.25+.75*pulse)*(1-t^6)
        e.t.position=Vec3(x,y,z)
        e.t.rotation=rot(0,a,0)*rot(90,0,0)*rot(0,110*t,0)
        e.t.scale=Vec3(size,size,size)
        show(e,true)
        return
    elseif e.special=="wake" or e.special=="volleyWake" then
        local width=(1-t)^2*(e.special=="volleyWake" and e.width or 1)
        e.t.position=Vec3(x,y,z)
        e.t.rotation=rot(0,a,0)*rot(e.tilt,0,0)
        e.t.scale=Vec3(width,width,r)
        show(e,visible(s,x,y,z) and (e.special=="wake" or not s.vision or Vision.point(s,1,x,z)))
        return
    elseif e.special=="ember" then
        local age=e.age
        local drag=math.exp(-e.drag*age)
        local travel=(1-drag)/e.drag
        x,z=x+travel*e.vx,z+travel*e.vz
        y=y+age*(e.vy-16*age)
        local ground=s:height(x)+.055
        if y<ground or not visible(s,x,y,z) or (s.vision and not Vision.point(s,1,x,z)) then
            show(e,false)
            return
        end
        local speed=math.sqrt(e.vx*e.vx+e.vz*e.vz)*drag
        local vy=e.vy-32*age
        local width=r*(1-t*t)
        local length=math.min(1.42,.15+.083*math.sqrt(speed*speed+vy*vy))*(1-t)^1.5
        e.t.position=Vec3(x,y,z)
        e.t.rotation=rot(0,deg(math.atan(e.vx,e.vz)),0)*rot(-deg(math.atan(vy,speed)),0,0)
        e.t.scale=Vec3(width,width,length)
        show(e,true)
        return
    elseif e.special=="boundary" then
        -- Keep the outside contour fixed at the authored hit radius.
        local slope=(s:height(x+r)-s:height(x-r))/(2*r)
        e.t.position=Vec3(x,y+.19+.07*t,z)
        e.t.rotation=rot(0,0,deg(math.atan(slope)))*rot(0,a+110*t+110*t^3,0)
        e.t.scale=Vec3(r,.36+.34*sin(t*6.28),r)
        show(e,visible(s,x,y+1,z))
        return
    elseif e.special=="countdown" then
        a=a-145*t
        r=r*(1-.87*t^2)
        h=.16+.12*sin(6.28*t)
        y=y+.24+.14*t
        if not visible(s,x,y+1,z) then show(e,false) return end
    elseif e.special=="ray" or e.special=="guide" then
        local guide=e.special=="guide"
        local dx,dz=e.tx-x,e.tz-z
        local dy=s:height(e.tx)+(guide and .36 or 1)-y
        local dist=math.sqrt(dx*dx+dz*dz+dy*dy)
        local reach=math.min(1,8*t)
        local width=r*(guide and 1 or 1-t*t)*(.75+.25*sin(22*t))
        e.t.position=Vec3(x+dx*.9*reach,y+dy*.9*reach,z+dz*.9*reach)
        e.t.rotation=rot(0,deg(math.atan(dx,dz)),0)*rot(-deg(math.atan(dy,math.sqrt(dx*dx+dz*dz))),0,360*t)
        e.t.scale=Vec3(width,width,dist*.625*reach)
        show(e,true)
        return
    elseif e.special=="sign" then
        local angle=e.turn+4*t
        local radius=e.radius*(1-t^3)*.87
        x,z=x+radius*cos(angle),z+radius*sin(angle)
        a,pitch=180*t,37
        h=r
        y=y+1.9*sin(t*math.pi)
        if not visible(s,x,y,z) then show(e,false) return end
    elseif e.special=="conduit" then
        local phase=math.max(0,1-math.abs(t*4-e.turn))
        h=1+4.7*phase
        r=r*(.33+phase)
        a=a+120*t
    elseif e.special=="halo" then
        local u=e.owner
        x,z=u.x,u.z
        y=s:height(x)+1+sin(3.14*t)
        a=a+255*t
        pitch=e.tilt
        r=r*math.min(1,t*6,(1-t)*3)
        h=.6
    elseif e.special=="sweep" then
        local f=1-(1-t)^3
        a=a+e.turn*(.5-f)
        pitch=e.tilt*(1-2*f)
        r=r*(.47+.54*f)*(1-t^6)
        h=.8
        y=y+.73*f
    elseif e.orbit then
        local angle=e.orbit+2.1*t
        local radius=1.68-.92*t
        x,z=x+radius*cos(angle),z+radius*sin(angle)
        y=y+3.6*t*t
        pitch=34
        r=r*sin(math.pi*t)
        h=r*(1+4*t)
    elseif e.tx then
        local target=e.victim
        if target and target.hp>0 then e.tx,e.tz=target.x,target.z end
        local dx,dz=e.tx-x,e.tz-z
        local dy=s:height(e.tx)+1-y
        x,z=x+dx*t,z+dz*t
        y=y+dy*t+4*e.arc*t*(1-t)
        if not visible(s,x,y,z) then show(e,false) return end
        local d=math.sqrt(dx*dx+dz*dz)
        a=deg(math.atan(dx,dz))
        pitch=-deg(math.atan(dy+4*e.arc*(1-2*t),d))
        if e.special=="lance" then
            if e.age>=e.nextTrace then
                local vx,vy,vz=x-e.px,y-e.py,z-e.pz
                local span=math.sqrt(vx*vx+vz*vz)
                local tail=emit(s.impacts,e.trail,x,y,z,.14,deg(math.atan(vx,vz)),math.sqrt(span*span+vy*vy))
                tail.special,tail.tilt="wake",-deg(math.atan(vy,span))
                discharge(s.impacts,e.embers,x,y,z,30*t,1,.34,-vx,-vz)
                e.px,e.py,e.pz=x,y,z
                e.nextTrace=e.age+.025
            end
            local stretch=math.max(.06,math.min(1.12,(d+1)*t*.45))*(1-.64*t^6)
            e.t.position=Vec3(x,y,z)
            e.t.rotation=rot(0,a,0)*rot(pitch,0,0)*rot(0,0,310*t)
            e.t.scale=Vec3(r,r,stretch)
            show(e,true)
            return
        end
        if e.special=="tracer" and e.age>=e.nextTrace then
            e.nextTrace=e.age+.042
            local tail=emit(s.impacts,e.trail,x,y,z,.108,a,r*.67)
            tail.special,tail.tilt="wake",pitch
        end
        roll=t*220
        -- Grow the tail from the muzzle and tighten it into the hit.
        local length=math.max(.04,math.min(d*t*.61,r*(1.12+.28*sin(math.pi*t)-.58*t^5)))
        r=r*(1+.21*(1-t)^4+.18*t^5)
        e.t.position=Vec3(x,y,z)
        e.t.rotation=rot(0,a,0)*rot(pitch,0,roll)
        e.t.scale=Vec3(r,r,length)
        show(e,true)
        return
    elseif k=="Shilling" then
        -- Kick the coins apart before drawing them back towards the collector.
        local pull=math.max(0,(t-.38)/.62)
        pull=pull*pull*(3-2*pull)
        local collector=e.owner or s
        local dx,dz=collector.x-x,collector.z-z
        local reach=math.min(1,6/math.max(.01,math.sqrt(dx*dx+dz*dz)))
        local kick=(1-(1-t)^5)*(1-pull)
        x,z=x+kick*e.dx+pull*dx*reach,z+kick*e.dz+pull*dz*reach
        y=y+4*e.high*t*(1-t)*(1-pull)+pull*(s:height(x)+1-y)
        pitch=34+360*t
        r=r*math.min(1,t*6,(1-t)*5)
        h=r
    elseif k=="Cut" then
        local sweep=1-(1-t)^3
        a=a+74-148*sweep
        pitch=23-39*sweep
        r=r*(.76+.3*sweep)*(1-t^5)
        y=y+.35*sweep
    elseif k=="Crown" then
        pitch=34
        r=r*(.51+.49*math.min(1,t*5))*(1-t*t)
        h=r
        y=y+.36*t
    elseif k=="Aftershock" then
        r=r*(.18+.82*(1-(1-t)^3))
        a=a+9*t
        h=.4+1.75*sin(math.pi*t)
        y=y+.27*sin(math.pi*t)-1.65*t^3
    elseif k=="BlastWave" then
        r=r*(.25+.75*(1-(1-t)^2))
        y=y-.43*t^4
    elseif k=="Chip" then
        r=r*(.29+.71*(1-(1-t)^2))
        h=h*(1-.85*t)
        y=y+1.35*t-2.5*t*t
    else
        -- Sparks share a single mesh. Sink the spreading tips through the
        -- ground in height order rather than blinking the whole burst off.
        r=r*(.29+.71*(1-(1-t)^3))
        h=h*(1-.7*t)
        y=y+.75*t-2.47*t*t
        a=a+7*t
    end
    e.t.position=Vec3(x,y,z)
    e.t.rotation=rot(0,a,0)*rot(pitch,0,0)
    e.t.scale=Vec3(r,h,r)
    show(e,true)
end

function Impact.update(s,dt)
    local list=s.impacts.active
    for i=#list,1,-1 do
        local e=list[i]
        e.age=e.bolt and e.life*e.bolt.progress or e.age+dt
        if e.age>=e.life then
            show(e,false)
            e.live,e.victim,e.owner,e.cast,e.bolt=false,nil,nil,nil,nil
            list[i]=list[#list]
            list[#list]=nil
        else
            draw(s,e,e.age/e.life)
        end
    end
end

return Impact
