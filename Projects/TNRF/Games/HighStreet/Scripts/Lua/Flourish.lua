-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Flourish.lua
--  Description: Cast choreography shared by players and council bots.
-- =====================================================================================================================

local Impact=require("Impact")
local Flourish={}
local sin,pi,min,max=math.sin,math.pi,math.min,math.max
local function ease(t)
    t=max(0,min(1,t))
    return t*t*(3-2*t)
end

-- Wind up, follow through and return to the ordinary locomotion pose.
-- The held tool stays pinned to the palm throughout the change in grip.
function Flourish.pose(s,u,rig,prefix)
    local player=u==s
    local cast=u.cast
    if (player and s.pose~="cast") or (not player and not cast) or u.hp<=0 then return end
    local t=player and s.phase or cast.phase
    local key=player and s.spell or cast.key
    local id=player and s.champion or u.heroId
    local impact=key=="R" and .52 or .4
    local f=ease((t-impact+.15)/.17)
    local charge=ease(t/(impact-.12))*(1-f)
    local follow=f*(1-ease((t-impact-.06)/(.94-impact)))
    local swell=sin(pi*t)
    local twist,lean,bank=22*charge-18*follow,14*follow-12*charge,0
    local raise,open,guard,wrist,spin=-47*charge,-12*swell,-24*swell,61*follow,0
    if id=="binlid" then
        guard=-54*charge+13*follow
        twist=43*charge-34*follow
        spin=42*charge-22*follow
    elseif id=="forklift" then
        lean=27*charge-18*follow
        raise=25*charge-71*follow
        guard=raise*.78
        wrist=43*charge
    elseif id=="badger" then
        bank=-19*charge+14*follow
        lean=20*swell
        twist=55*charge-54*follow
        spin=72*follow
    elseif id=="hedge" then
        open=-49*charge+26*follow
        bank=-27*charge+24*follow
        guard=-55*follow
        spin=92*follow
    elseif id=="dart" then
        raise=-92*charge+15*follow
        twist=61*charge-46*follow
        wrist=83*follow+36*charge
        spin=-21*swell
    elseif id=="pylon" then
        raise=-74*charge-26*follow
        open=-48*charge
        guard=-68*charge+9*follow
        lean=-19*charge+16*follow
        wrist=69*charge+85*follow
    elseif id=="warden" then
        twist=-28*charge+12*follow
        open=21*charge
        guard=-67*follow
        wrist=22*charge+91*follow
    elseif id=="lollipop" then
        guard=-61*swell
        twist=10*charge-30*follow
        spin=-62*charge+19*follow
        wrist=22*follow
    elseif id=="seer" then
        open=-56*swell
        guard=-83*swell
        twist=34*sin(2*pi*t)
        lean=-26*swell
        spin=360*ease(t)
    elseif id=="kettle" then
        bank=18*sin(2*pi*t)
        raise=-53*swell
        spin=116*follow
        guard=-59*charge
        wrist=38*follow
    end
    if key=="W" then
        guard=guard*.42-62*swell
        lean=lean*.42-12*swell
        wrist=wrist*.48
    elseif key=="E" then
        lean=lean*.32+34*swell
        bank=bank*.65-15*swell
        open=open-21*swell
    elseif key=="R" then
        lean=lean-13*charge+11*follow
        twist=twist*1.25
        raise=raise-33*charge
        open=open-16*swell
    end
    local rot=Quat.fromEuler
    local torso=rig[prefix.."Torso"].t
    local left,right=rig[prefix.."ArmL"].t,rig[prefix.."ArmR"].t
    local head=rig[prefix.."Head"].t
    local weapon=rig[prefix.."Weapon"].t
    torso.rotation=torso.rotation*rot(lean,twist,bank)
    head.rotation=head.rotation*rot(-lean*.7,-twist*.68,-bank*.4)
    right.rotation=rot(raise,0,open)
    left.rotation=rot(guard,0,-open*.63)
    local grip=rot(wrist,0,spin)
    weapon.rotation=grip
    weapon.position=s.rig.hand-grip*s.rig.hand
end

function Flourish.fx(s,u,style,x,z,tx,tz,radius,duration,cast,source)
    if not s.impacts then return end
    if u.hidden and not require("Vision").point(s,1,tx or x,tz or z) then return end
    local emit=Impact.emit
    local pool=s.impacts
    local warning=style=="zone" or style=="trap"
    local caster=source or u
    local id=caster==s and s.champion or caster.heroId
    local tint=u.team==2 and "RedSparks" or "TealSparks"
    local bolt=u.team==2 and "RedBolt" or "TealBolt"
    tx,tz=tx or x,tz or z
    local dx,dz=tx-x,tz-z
    local y=s:height(x)
    local life=max(.06,duration or .31)
    local r=max(.36,radius or 2)
    local a=math.deg(math.atan(dx,dz))
    if cast and style=="burst" and (cast.trap or cast.flight or cast.kind=="trap") then
        -- A trap can be sprung well before expiry. A hook stops on contact.
        for _,effect in ipairs(pool.active) do
            if effect.cast==cast then effect.age=effect.life end
        end
    end
    if Impact.cast(s,u,id,style,x,z,tx,tz,r,life,a,cast) then return end
    if warning then
        local ring=emit(pool,"Perimeter",tx,s:height(tx),tz,life,a,r)
        ring.special,ring.protected="boundary",true
        local fuse=emit(pool,u.team==2 and "RedTell" or "TealTell",tx,s:height(tx),tz,life,a,r)
        fuse.special,fuse.protected="countdown",true
        ring.cast,fuse.cast=cast,cast
        if id=="seer" then
            -- Fortune cards spiral in towards the centre as the circle resolves.
            for i=0,2 do
                local rune=emit(pool,"Crown",tx,s:height(tx)+.41,tz,life,a,.42)
                rune.special,rune.turn,rune.radius="sign",2*pi*i/3,r
            end
        end
        return
    end
    local px,pz=s:project((x+tx)*.5,y+1,(z+tz)*.5)
    if not px or px<-.4 or px>1.4 or pz<-.45 or pz>1.45 then return end
    if style=="beam" or style=="dash" then
        if not (id and pool.Beacon and pool[id.."Mark"]) then
            local streak=emit(pool,bolt,x,y+1.52,z,life,a,style=="dash" and 1.75 or 2.23)
            streak.special,streak.tx,streak.tz="ray",tx,tz
        end
        if style=="beam" and life>.2 then
            local d=math.sqrt(dx*dx+dz*dz)
            if d<.01 then return end
            for i=-1,1,2 do
                local ox,oz=dz*i*r/d,-dx*i*r/d
                local edge=emit(pool,bolt,x+ox,s:height(x+ox)+.36,z+oz,life,a,1.04)
                edge.special,edge.tx,edge.tz="guide",tx+ox,tz+oz
                edge.protected=true
            end
            if id=="pylon" then
                for i=1,3 do
                    local f=i*.25
                    local spark=emit(pool,tint,x+dx*f,s:height(x+dx*f)+.33,z+dz*f,life,90*i,.87)
                    spark.special,spark.turn="conduit",i
                end
            end
        end
        if not pool.Beacon then emit(pool,tint,x,y+.91,z,.26,a,1.47) end
        if style=="dash" then
            local cut=emit(pool,"Cut",x,y+.5,z,.23,a,1.8)
            cut.special,cut.turn,cut.tilt="sweep",114,-26
        end
    elseif style=="bolt" then
        local shot=emit(pool,bolt,x,y+1.68,z,life,a,id=="dart" and 1.12 or 1.86)
        shot.tx,shot.tz,shot.arc=tx,tz,id=="kettle" and 2.51 or id=="seer" and 1.39 or .19
        shot.cast,shot.protected=cast,true
        emit(pool,"Crown",x,y+1.86,z,.21,-45,.81)
    elseif style=="shield" then
        local halo=emit(pool,"Cut",x,y+1,z,life,a,1.73)
        halo.special,halo.owner,halo.tilt="halo",u,33
        emit(pool,tint,x,y+.54,z,.36,a,1.62)
        emit(pool,"Crown",x,y+2.36,z,.37,-45,1.05)
    elseif style=="slash" then
        if id=="seer" and pool.Beacon then return end
        local yaw=math.deg(math.atan(-dz,dx))
        local reach=math.max(r,math.sqrt(dx*dx+dz*dz))
        local arc=emit(pool,id=="badger" and "RoseStroke" or id=="hedge" and "IvyStroke" or "Cut",x,y+.88,z,life,yaw,min(reach,6.5))
        arc.special,arc.tilt,arc.turn="sweep",id=="badger" and 41 or 22,166
        if id=="hedge" or id=="badger" then
            local back=emit(pool,id=="badger" and "RoseStroke" or "IvyStroke",x,y+.93,z,life*1.28,yaw,min(reach,6.5)*.83)
            back.special,back.tilt,back.turn="sweep",-34,-147
        end
        emit(pool,tint,tx,s:height(tx)+.81,tz,.29,a,1.38)
    elseif style=="burst" then
        local ty=s:height(tx)
        emit(pool,tint,tx,ty+.74,tz,.34,a,min(4,r))
        emit(pool,"Gilt",tx,ty+.43,tz,.24,a+67,min(2.7,r*.85))
        if r>=3 then
            emit(pool,"Aftershock",tx,ty+.27,tz,.41,a,r)
            if id=="forklift" or id=="binlid" then
                emit(pool,"Chip",tx,ty+.61,tz,.48,a+73,2.24)
            elseif id=="kettle" then
                for i=1,3 do
                    local steam=emit(pool,"Crown",tx,ty+.62,tz,.45+.06*i,a,.43)
                    steam.orbit=i*2.09
                end
            else
                emit(pool,"Crown",tx,ty+1.47,tz,.29,-45,1.56)
            end
        end
    end
end

return Flourish
