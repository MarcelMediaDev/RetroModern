-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Crown.lua
--  Description: The Hardstuck King, his captains and the fourth fragment.
-- =====================================================================================================================

local K={}
local pose,view,text,keep,stand,music,shoot,play,move,strike,mouse,finish
function K.bind(p,v,t,k,a,m,f,b,w,y,z,q)
    pose,view,text,keep,stand,music,shoot,play,move,strike,mouse,finish=p,v,t,k,a,m,f,b,w,y,z,q
end
local sin,cos,abs,pi=math.sin,math.cos,math.abs,math.pi
local function ease(t)
    t=math.max(0,math.min(1,t))
    return t*t*(3-2*t)
end
local function scale(ob,u) ob:getTransform().scale=Vec3(u,u,u) end
local function cue(s,k) rm.audio.play(s.objects[k]) end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function bell(i)
    return (i%2==0 and -6.96 or 6.96),i<2 and 3.48 or -3.48
end
local function royal(s,x,y,z,a,speak,leap)
    local o,t=s.objects,s.rift.time
    local dy=y+sin(2.52*t)*.13*a
    local lip=speak and abs(sin(t*14))*.29 or .035
    pose(o.kgriftKing,x,dy,z)
    pose(o.kgkingJaw,x,dy+a*(4.26-lip),z+a*1.29)
    pose(o.kgriftCrown,x,dy+a*(6.32+.17*sin(3*t))+(leap or 0),z,0,17*t,6*sin(3.6*t))
    scale(o.kgriftKing,a)
    scale(o.kgkingJaw,a)
    scale(o.kgriftCrown,a)
end
local boards={
    {start={17,18},goal={2,1},walls={{3,18,4,16},{5,17,15,0}},route="WDDWWWAW"},
    {start={16,19},goal={3,0},walls={{1,8,14,0,4},{6,5,4,17,13}},route="DDWWWDWAAAWWW"},
    {start={19,16},goal={0,3},walls={{7,3,17,6,14,18},{11,15,4,9,5,7}},route="DDWWWWAAASSDDDWWWW"},
}
local function tile(i,k) return (k%4-1.5)*2.32+(i==1 and -5.22 or 5.22),(math.floor(k/4)-2)*2.32 end
local function captain(o,i,x,y,z,a,b)
    pose(o["kgbcTomb"..i],x,y,z,0,a,b)
end
local function party(s,w)
    local o,t=s.objects,s.rift.time
    for j=0,3 do
        local x=({-1.39,-4.17,4.17,1.39})[j+1]
        local z=-10.75+w*(7.82-abs(x)*.58)
        pose(o["kgally"..j],x,.08+.13*abs(sin(12*t+j))*(1-ease((w-.77)*4)),z,0,-x*4,4*sin(t*3+j))
    end
end
local function scenery(s)
    local o,h=s.objects,s.rift
    local t,n=h.time,h.stage
    pose(o.kgHaze,0,0,0,0,t*1.43)
    pose(o.kgClock,0,7.9,-17.16,0,0,3*t)
    pose(o.kgHand,0,7.9,-16.64,0,0,-6*(math.floor(t)+ease((t%1)*4)))
    pose(o.kgbcScore,0,10.72,-14.26,0,0,1.4*sin(t))
    for j=0,1 do
        pose(o["kgBench"..j],0,.18*sin(t*3+j),0,0,.46*cos(t*4+j))
        local cloud=o["kgCloud"..j]
        cloud.active=n==303 or h.shot=="peace" or h.cheer>0
        pose(cloud,0,-((t*4+8.5*j)%17),0,0,t*9)
    end
    if n==303 then
        royal(s,0,.026,-4.6,.228,false)
        pose(o.kgRays,0,0,-10.14,0,0,0)
        captain(o,1,-2,.18+.078*sin(4*t),-4.96,19,3*sin(t*3))
        captain(o,2,2,.18+.078*cos(4*t),-4.96,-19,3*cos(t*3))
        pose(o.kgFlag,-3.84,.027,-5.42,0,18*sin(3*t))
        pose(o.kgGold,0,.122,-2.89,0,55*t)
    else
        royal(s,h.kx,.86+h.bob,-10.89,1,h.speak,h.bob)
        if not h.board then
            for i=1,2 do
                local side=i==1 and -1 or 1
                captain(o,i,9.41*side,.11+abs(sin(t*5+i))*(h.cheer>0 and .83 or .11),-5.94,-32*side,7*sin(t*3+i))
            end
        end
    end
end
local function boardSetup(s)
    local o,h=s.objects,s.rift
    local b=h.board
    h.tiles={b.start[1],b.start[2]}
    h.block={{},{}}
    h.history={}
    h.anim,h.queue,h.last=nil,nil,nil
    for i=1,2 do
        for _,k in ipairs(b.walls[i]) do
            h.block[i][k]=true
            local block=o["kgBlock"..((i-1)*20+k)]
            block.active=true
            local x,z=tile(i,k)
            pose(block,x,.049,z)
        end
        local u,v=tile(i,b.goal[i])
        pose(o["kgGoal"..(i-1)],u,0,v)
        pose(o["kgFlash"..(i-1)],u,0,v)
        local x,z=tile(i,h.tiles[i])
        captain(o,i,x,.16,z,0,0)
    end
end
function K.start(s,n)
    local o=s.objects
    local h={stage=n,time=0,kx=0,bob=0,cheer=0,turn=0,round=1,crown=true,board=boards[n-298],lit={},count=0}
    s.rift=h
    o.rift.active=false
    o.kgWorld.active=true
    o.skyLight:setProperty("Light","intensity",n==303 and 3.91 or 3.02)
    rm.scene.setFog(Vec3(.545,.227,.317),22,88)
    s.hearts=s.bonus and 6 or 5
    stand(s,0,n==87 and 2.9 or h.board and 6.18 or n==302 and 0 or 5.8)
    for _,k in ipairs({"Wake","Volley","Pale","Net","Arc","Stars","Vote","Result","Gold","Flag"}) do
        o["kg"..k].active=false
    end
    o.kgBand.active=h.board~=nil
    o.kgHoist.active=n==303
    o.kgRays.active=n==303
    o.kgFlag.active=n==303
    o.kgGold.active=n==303
    o.kgmouseHead.active=n~=303
    o.kgmouseWire.active=n~=303
    for j=0,39 do o["kgBlock"..j].active=false end
    for j=0,3 do
        o["kgLatch"..j].active=n==302
        o["kgShut"..j].active=n==302
        o["kgLive"..j].active=false
        o["kgally"..j].active=false
        if n==302 then
            local x,z=bell(j)
            for _,v in ipairs({"Latch","Shut","Live"}) do pose(o["kg"..v..j],x,0,z) end
        end
    end
    for j=0,1 do
        o["kgGoal"..j].active=h.board~=nil
        for _,key in ipairs({"Bar","Blast","Flash"}) do o["kg"..key..j].active=false end
    end
    if h.board then boardSetup(s) end
    music(s,n==87 and 61 or n==303 and 64 or n==302 and 63 or 62)
    scenery(s)
    if n~=303 then mouse(s) end
    view(s,0,8,15,-24)
    if n==87 then shoot(s,"final")
    elseif n==299 then shoot(s,"split")
    elseif n==302 then shoot(s,"vote")
    else play(s) end
end
local function advance(s,n)
    keep(s,n)
    K.start(s,n)
end
function K.bounds(s,x,z)
    return abs(x)<10.61 and z<6.52 and z>(s.rift.stage==303 and -3.33 or -6.51)
end
local function wound(s)
    if s.inv>0 then return end
    s.hearts=s.hearts-1
    s.inv,s.stun=1.32,.21
    cue(s,"breach")
    if s.hearts<=0 then shoot(s,"defeat") end
end
local targets={0,-6.96,6.96,0}
local excuses={"KING   My team!","KING   Matchmaking!","KING   My connection!","KING   They patched the ball!"}
local function rally(s,dt,act)
    local o,h=s.objects,s.rift
    local t,r=h.turn,h.round
    local x=targets[r]
    h.speak=t<1.21
    h.kx=h.kx+(x*.36-h.kx)*(1-math.exp(-dt*4))
    o.kgNet.active=not h.back
    pose(o.kgNet,x,0,2.9,0,h.time*85)
    o.kgWake.active=not h.back and t>.83 and t<2.61
    local wave=-7.4+11*(t-.83)
    pose(o.kgWake,0,.037,wave)
    local recoil=h.back and 1-ease(abs(t-1.05)/.39) or 0
    view(s,s.x*.32,10.07+.17*recoil*sin(51*t),17.79-1.9*recoil,-24+6*recoil)
    if h.back then
        local f=ease(t/1.06)
        local z=2.9-f*12.7
        pose(o.kgVolley,x+(h.kx-x)*f,1+4.87*f+2.15*sin(pi*f),z,0,t*340)
        pose(o.kgArc,x+(h.kx-x)*f,1+4.87*f+2.15*sin(pi*f),z,0,180)
        local j=ease((t-.83)/.69)
        h.bob=1.45*sin(pi*j)
        o.kgStars.active=j>0
        pose(o.kgStars,h.kx,5.71,-9.16,47,t*115)
        scale(o.kgStars,.26+j*3.74)
        if t>=.98 and not h.hit then
            h.hit=true
            h.cheer=1.24
            cue(s,"kgCry")
        end
        text(s,nil,r==4 and "BLUE   That was both teams!" or "RED   Again, George!",nil,"RETURN   "..r.." / 4")
        if t>=1.57 then
            if r==4 then advance(s,299) return end
            h.round,h.turn,h.back,h.hit,h.bob=r+1,0,nil,nil,0
            o.kgStars.active=false
            cue(s,"kgCall")
        end
        return
    end
    if o.kgWake.active and abs(s.z-wave)<.58 then
        wound(s)
        if s.phase=="riftShot" then return end
    end
    local f=math.max(0,(t-2.21)/1.31)
    local z=-8.55+f*11.45
    local u=h.kx+(x-h.kx)*f
    local y=3.83-2.69*f+1.16*sin(f*pi)
    o.kgVolley.active=t>1.61
    o.kgArc.active=t>2.21
    pose(o.kgVolley,u,y,z,0,349*t)
    pose(o.kgArc,u,y,z,0,0)
    local ready=abs(t-3.52)<.34
    o.kgPale.active=ready
    pose(o.kgPale,x,0,2.9)
    local inside=near(s,x,2.9,1.94)
    local line=not inside and "Get into the gold ring." or "Return the jewel when the ring turns green."
    if t<.74 then line=excuses[r]
    elseif t<1.96 then line="Roll through the red wave."
    elseif ready and inside then
        line="NOW     E / A     Return!"
        if act and s.cool<=0 then
            strike(s,u,z)
            h.back,h.turn=true,0
            o.kgPale.active=false
            return
        end
    end
    if t>4.04 then
        h.turn=0
        wound(s)
    end
    text(s,nil,line,"WASD   Move     SHIFT / B   Roll     E / A   Return","THE HARDSTUCK KING    "..(r-1).." / 4    HP "..s.hearts)
end
local function direction()
    local dx,dz=rm.input.leftStick()
    if rm.input.isKeyDown("W") or rm.input.isKeyDown("Up") or rm.input.isGamepadDown("DpadUp") then return "W" end
    if rm.input.isKeyDown("S") or rm.input.isKeyDown("Down") or rm.input.isGamepadDown("DpadDown") then return "S" end
    if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") or rm.input.isGamepadDown("DpadLeft") then return "A" end
    if rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") or rm.input.isGamepadDown("DpadRight") then return "D" end
    if abs(dx)>.42 and abs(dx)>abs(dz) then return dx>0 and "D" or "A" end
    if abs(dz)>.42 then return dz>0 and "S" or "W" end
end
local delta={A=-1,D=1,S=4,W=-4}
local function order(s,key)
    local h=s.rift
    if key=="reset" then boardSetup(s) return end
    local current=h.tiles
    if key=="undo" then
        if #h.history==0 then return end
        h.tiles=table.remove(h.history)
    else
        local nextPair={}
        for i=1,2 do
            local old=current[i]
            local k=old+delta[key]
            nextPair[i]=k>=0 and k<20 and abs(k%4-old%4)<=1 and not h.block[i][k] and k or old
        end
        if current[1]==nextPair[1] and current[2]==nextPair[2] then return end
        if #h.history==96 then table.remove(h.history,1) end
        h.history[#h.history+1]=current
        h.tiles=nextPair
    end
    h.anim,h.prev=0,current
    cue(s,"clickStep")
end
local function tactics(s,dt,act,cancel)
    local o,h=s.objects,s.rift
    local key=direction()
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then h.hint=not h.hint end
    if act then h.queue="reset"
    elseif cancel or rm.input.wasKeyPressed("LeftShift") then h.queue="undo"
    elseif h.anim and key and key~=h.last then h.queue=key end
    h.last=key
    if not h.anim and not h.won and (h.queue or key) then
        order(s,h.queue or key)
        h.queue=nil
    end
    local f=1
    if h.anim then
        h.anim=h.anim+dt
        f=ease(h.anim/.242)
        if f==1 then h.anim=nil end
    end
    local count=0
    for i=1,2 do
        local k=h.tiles[i]
        local x,z=tile(i,k)
        local a,b=tile(i,h.prev and h.prev[i] or k)
        local hop=h.anim and (a~=x or b~=z) and sin(pi*f) or 0
        local on=k==h.board.goal[i] and not h.anim
        if on then count=count+1 end
        o["kgFlash"..(i-1)].active=on
        o["kgGoal"..(i-1)].active=not on
        captain(o,i,a+(x-a)*f,.21+.68*hop+.08*sin(h.time*5+i),b+(z-b)*f,0,13*hop*(a-x))
    end
    if count==2 then
        if not h.won then
            cue(s,"kgPeal")
            h.won=0
            h.cheer=1
        end
        h.won=h.won+dt
        if h.won>=.87 then advance(s,h.stage+1) return end
    end
    view(s,0,20.6,8.03,-68)
    local hint=h.hint and ("FROM RESET    "..h.board.route) or "SHIFT / B   Undo     E / A   Reset     TAB / LB   Hint"
    text(s,nil,h.won and "Both captains agree." or "Steer both onto gold. Towers stop only one side.",hint,
        "THE APPEAL   "..(h.stage-298).." / 3     READY   "..count.." / 2")
end
local function ballot(s,act)
    local h,o=s.rift,s.objects
    local t=h.turn
    local ready
    for j=0,3 do
        local x,z=bell(j)
        if not h.lit[j] and near(s,x,z,2.27) then ready=j end
    end
    if h.count<4 then
        local delay=h.count<2 and 2.68 or 2.19
        if not h.lock then
            h.lock={s.x,s.z}
            cue(s,"kgCall")
        end
        for j=0,1 do
            local axis=h.lock[j+1]
            local enabled=j==0 or h.count>=2
            local x,z=j==0 and axis or 0,j==1 and axis or 0
            local bar,blast=o["kgBar"..j],o["kgBlast"..j]
            bar.active=enabled and t<1.44
            blast.active=enabled and t>=1.44 and t<1.87
            pose(bar,x,.03+.061*sin(t*17),z,0,j*90)
            pose(blast,x,0,z,0,j*90)
            local width=j==1 and 1.55 or 1
            bar:getTransform().scale=Vec3(1,1,width)
            blast:getTransform().scale=Vec3(1,1,width)
            if blast.active and abs((j==0 and s.x or s.z)-axis)<1.42 then
                wound(s)
                if s.phase=="riftShot" then return end
            end
        end
        if t>=1.44 and not h.thud then h.thud=true cue(s,"bcTick") end
        if t>=delay then h.thud=nil h.lock,h.turn=nil,0 end
        if ready and act and s.cool<=0 then
            local x,z=bell(ready)
            strike(s,x,z)
            h.lit[ready]=true
            h.count=h.count+1
            o["kgLive"..ready].active=true
            o["kgShut"..ready].active=false
            h.cheer=.8
            cue(s,"kgPeal")
            if h.count==4 then
                for j=0,1 do
                    o["kgBlast"..j].active=false
                    o["kgBar"..j].active=false
                end
                h.turn=0
            end
        end
    end
    local line=ready and "E / A   Ring the bell!" or "Ring the four bells. Dodge the red lines."
    if h.count==4 then
        o.kgFlag.active=true
        o.kgGold.active=true
        if not h.carry then
            pose(o.kgFlag,0,.09,0,0,18*sin(t*4))
            pose(o.kgGold,0,.14,0,0,t*51)
            line="Collect the white flag in the centre."
            if near(s,0,0,1.57) then
                h.carry=true
                o.kgmouseHead.active=false
                o.kgmouseWire.active=false
                cue(s,"order")
            end
        else
            pose(o.kgFlag,s.x+.46,.14,s.z,0,16*sin(t*4),-12)
            pose(o.kgGold,0,.14,-5.84,0,t*51)
            line="Take the flag to the King."
            if near(s,0,-5.84,1.92) then
                stand(s,0,-5.84)
                h.turn=0
                music(s,nil)
                shoot(s,"peace")
                return
            end
        end
    end
    view(s,s.x*.21,14.7,s.z*.23+11.14,-51)
    text(s,nil,line,h.count==4 and "WASD / STICK   Move" or "E / A   Ring     SHIFT / B   Roll","THE VOTE   "..h.count.." / 4    HP "..s.hearts)
end
local skip="ENTER / A   Skip"
local function film(s,act)
    local h,o,t=s.rift,s.objects,s.clock
    local k=h.shot
    local done=false
    if k=="final" then
        local f=ease(t/3.57)
        h.speak=t>2.9 and t<6.2
        if t<3.57 then
            view(s,8.76-7*f,2.23+4.07*f,8.74-10.76*f,9-6*f,27-16*f,-6*sin(f*pi))
        elseif t<6.44 then
            view(s,1.63-.31*(t-3.57),5.21,-4.36,8,14-3*(t-3.57))
        else
            view(s,-2.04,1.47,-.76,-4,-151)
        end
        local line=t<2.94 and "RED   We found the score." or t<6.44 and "KING   I was one win off promotion." or "GEORGE   You've had centuries of extra time."
        text(s,"THE HARDSTUCK KING",line,skip)
        done=t>=9.6
    elseif k=="split" then
        local f=ease(t/6.18)
        h.speak=t<2.93
        view(s,6.71*(1-f),5.24+15.36*f,12.8-4.77*f,-16-52*f,25*(1-f))
        text(s,"THE APPEAL",t<2.93 and "KING   You can't play for both sides!" or "GEORGE   Watch me.",skip)
        done=t>=6.21
    elseif k=="vote" then
        local f=ease(t/4.11)
        h.speak=t<3.2
        o.kgVote.active=true
        pose(o.kgVote,0,2.68+.12*sin(t*3),-7.82,0,0,3*sin(t*4))
        view(s,-1.36*(1-f),3.82,2.69+1.42*f,3,-7*(1-f))
        text(s,nil,t<3.21 and "KING   I'd like to surrender." or "BLUE   The bells need four votes. He's only got one.",skip)
        done=t>=6.54
    elseif k=="peace" then
        local f=ease((t-.97)/3.38)
        h.speak=t<2.9
        o.kgFlag.active=true
        o.kgGold.active=false
        pose(o.kgFlag,.66,.16,-5.84,0,11*sin(t*3),13*sin(t*1.41))
        royal(s,0,.86,-10.89,1-.772*f,h.speak,3.7*sin(f*pi))
        if t<3.01 then
            view(s,-4.18,3.47,-1.97,13-8*f,-25)
        else
            view(s,-2.47+1.12*f,2.04,-5.86,3+17*(1-f),-16)
        end
        if t>=3.1 and not h.chimed then h.chimed=true cue(s,"kgPeal") end
        text(s,nil,t<3.01 and "KING   Can I just stop playing?" or "GEORGE   Course you can, mate.",skip)
        if act or t>=6.41 then advance(s,303) end
        return
    elseif k=="friends" then
        local f=ease(t/3.2)
        local k2=ease((t-4.77)/2.27)
        for j=0,3 do o["kgally"..j].active=true end
        party(s,f)
        o.kgGold.active=false
        o.kgFlag.active=false
        o.kgResult.active=t<4.68
        pose(o.kgResult,0,3.81+.061*sin(t*3),-6.67)
        scale(o.kgResult,.77)
        for i=1,2 do
            local side=i==1 and -1 or 1
            local hop=abs(sin(7*t))*.31*(1-k2)
            captain(o,i,(2+f*1.05)*side,.11+hop,-4.84,-side*17,4*sin(t*4))
        end
        if t<4.68 then
            view(s,4.36*(1-f),2.43,5.42+1.15*f,-3,24*(1-f))
        else
            view(s,-2.31+2.21*k2,1.74,3.36+1.57*k2,3,-18+18*k2)
        end
        pose(o.hero,0,.068,-1.47,0,180*(1-k2))
        pose(o.shade,0,.052,-1.47)
        pose(o.arm3,.297,1.49,0,-131*k2)
        pose(o.arm1,-.297,1.49,0,-131*k2)
        o.prize.active=t>4.77
        pose(o.prize,0,2.22+.91*k2+.11*sin(t*4),-4.54+3.07*k2,0,t*124)
        if t>=4.77 and not h.chimed then h.chimed=true cue(s,"kgPeal") end
        text(s,t>4.65 and "FRAGMENT 4 / 6" or nil,t<2.69 and "MARCEL   Who won?" or t<5.21 and "GEORGE   Nobody." or
            t<8 and "SOGGY   And they're cheering?" or "GEORGE   They're going home.",skip)
        if act or t>=10.72 then
            party(s,1)
            o.kgResult.active=false
            o.prize.active=true
            s.bonus=false
            finish(s)
        end
        return
    elseif k=="defeat" then
        text(s,"OUT OF PLAY","The last appeal stands.","ENTER / A   Retry")
        if act then K.start(s,h.stage) end
        return
    end
    if act or done then
        h.shot,h.turn,h.speak=nil,0,false
        o.kgVote.active=false
        play(s)
        if k=="final" then cue(s,"kgCall") end
    end
end
function K.update(s,dt,act,cancel)
    local h,o=s.rift,s.objects
    h.time=h.time+dt
    h.cheer=math.max(0,h.cheer-dt)
    scenery(s)
    if s.phase=="riftShot" then film(s,act) return end
    h.turn=h.turn+dt
    if h.board then
        tactics(s,dt,act,cancel)
        return
    end
    move(s,dt,cancel)
    if h.stage==87 then rally(s,dt,act or rm.input.wasKeyPressed("Space"))
    elseif h.stage==302 then ballot(s,act or rm.input.wasKeyPressed("Space"))
    else
        local ready=near(s,0,-2.89,2.14)
        view(s,s.x*.68,4.33,s.z*.71+6.59,-22)
        text(s,nil,ready and "E / A   Speak to the King" or "Meet the King under the arch.","WASD / STICK   Move","FULL TIME")
        if ready and act then
            stand(s,0,-1.47)
            cue(s,"kgCry")
            shoot(s,"friends")
        end
    end
    if s.rift==h and h.stage~=303 and not h.carry then mouse(s) end
end
return K