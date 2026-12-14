-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/TollTwins.lua
--  Description: Pip's presses and Pearl's stepping stones.
-- =====================================================================================================================

local T={}
local pose,view,text,keep,reset,stand,music,shoot,play,move,strike,mouse
function T.bind(a,b,c,d,e,f,g,h,i,j,k,l)
    pose,view,text,keep,reset,stand,music,shoot,play,move,strike,mouse=a,b,c,d,e,f,g,h,i,j,k,l
end
local sin,cos,abs=math.sin,math.cos,math.abs
local function ease(t)
    t=math.min(1,math.max(0,t))
    return t*t*(3-2*t)
end
local function scale(o,r) o:getTransform().scale=Vec3(r,r,r) end
local function cue(s,key) rm.audio.play(s.objects[key]) end
local levels={
    {"..#....","..#..o.","..#....","...a...",".......","...G...",
     "WAWDDSDWW"},
    {".......",".o.#.o.","...#...","..a.a..","...#...","...G...",
     "DWWAASAWWDWWDDSSWWAASSSDDSDWW"},
    {"o..#..o",".#...#.","..a.a..","..#.#..","...a...","o..G...",
     "DWAAADDWWDDSDWWSAAAAASASWWW"},
    {"#....o#","#.#####","#....##","####.##","#....##","#..G###",
     "AAWDDDWWAAAWWDDDD"},
    {"#o#####","....###",".....##","..##...","####...","###G...",
     "DWDSDWWAAWAWASASAWWDW"},
    {"...o###",".#.....",".......","#....#.","##...#.","###G...",
     "WAWAWAWWDDSSDSDSSDDWWWWASAWAW"},
}
local function centre(k)
    return (k%7-3)*2.35,(math.floor(k/7)-2.5)*2.35
end
local function arrange(s)
    local h,o=s.rift,s.objects
    local floor=levels[h.board]
    local boxes,goals,fruit=0,0,0
    h.pits,h.fruit,h.goals,h.history,h.trail,h.targets={},{},{},{},{},{}
    h.dx,h.dz=0,0
    h.queue,h.held=nil,nil
    h.path,h.total,h.n,h.count="",0,0,0
    h.slide,h.moving,h.hint,h.prev,h.notice=nil,nil,false,nil,nil
    for k=0,41 do
        local x,z=centre(k)
        local row=floor[math.floor(k/7)+1]
        local tile=string.sub(row,k%7+1,k%7+1)
        if tile=="#" then
            h.pits[k]=true
            if not h.east then
                local box=o["ttBox"..boxes]
                box.active=true
                pose(box,x,0,z)
                boxes=boxes+1
            end
        else h.total=h.total+1 end
        if tile=="a" then
            h.fruit[k]=fruit
            fruit=fruit+1
        elseif tile=="G" then
            h.cell=k
            stand(s,x,z)
        elseif tile=="o" then
            h.goals[k]=goals
            h.targets[goals]=k
            goals=goals+1
            if h.east then h.finish=k end
        end
    end
    h.n=goals
    for j=boxes,12 do o["ttBox"..j].active=false end
    for j=0,3 do
        o["ttApple"..j].active=j<fruit
        o["ttMark"..j].active=false
        o["ttFull"..j].active=false
    end
end
local function draw(s)
    local o,h,t=s.objects,s.rift,s.time
    local a=h.slide and ease(h.slide/.235) or 1
    for k=0,41 do
        local obj=o["ttTile"..k]
        local x,z=centre(k)
        local falling=h.slide and h.prev==k
        obj.active=h.fight or not h.east or not (h.pits[k] or (h.trail[k] and not falling))
        if obj.active then
            local y=0
            if not h.fight and h.east then
                y=k==h.cell and 0 or .051*sin(t*2+k)
                if falling then y=-a*a*1.46 end
            end
            pose(obj,x,y,z)
        end
    end
    if h.fight then return end
    if h.east then
        local x,z=centre(h.finish)
        pose(o.ttHoop,x,0,z,0,t*48)
        pose(o.ttReward,x,1.32+.19*sin(t*4),z,0,24*sin(t))
    else
        h.count=0
        for j=0,h.n-1 do
            local k=h.targets[j]
            local x,z=centre(k)
            local full=h.fruit[k]~=nil
            if full then h.count=h.count+1 end
            o["ttMark"..j].active=not full
            o["ttFull"..j].active=full
            pose(o[(full and "ttFull" or "ttMark")..j],x,0,z,0,t*39)
        end
        for k,j in pairs(h.fruit) do
            local x,z=centre(k)
            local r=0
            if h.slide and h.moving==j then
                x,z=x-h.dx*(1-a),z-h.dz*(1-a)
                r=sin(math.pi*a)
            end
            pose(o["ttApple"..j],x,.18*r,z,r*h.dz*24,0,-r*h.dx*24)
        end
    end
    local x,z=centre(h.cell)
    if h.slide then
        x,z=x-h.dx*(1-a),z-h.dz*(1-a)
        local k=sin(math.pi*a)
        pose(o.hero,x,.061+k*(h.east and .61 or .16),z,0,s.yaw)
        pose(o.shade,x,.04,z)
        pose(o.arm1,-.297,1.49,0,-k*(h.moving and 95 or 41))
        pose(o.arm3,.297,1.49,0,k*(h.moving and -95 or 41))
        pose(o.leg1,-.121,.957,0,k*43)
        pose(o.leg3,.121,.957,0,-k*43)
        s.x,s.z=x,z
    end
end
local function life(s)
    local h,o,t=s.rift,s.objects,s.time
    pose(o.ttWaves,.64*sin(t),.024*cos(t*4),.46*cos(t*2))
    pose(o.ttWheel,3.56,3,-8.79,0,0,-t*21)
    pose(o.ttMist,.93*sin(t),.26*cos(t*2),.71*sin(t*.41))
    pose(o.ttTrail,.61*sin(t*2),.39*sin(t),.71*cos(t))
    local cx,cz=h.cx or 0,h.cz or -8.39
    local y=(h.cy or 0)+.16*abs(sin(t*4))
    local yaw=math.rad(h.yaw or 9*sin(t*2))
    local w=h.east and 1 or 0
    pose(o.ttCrab,cx,y,cz,0,math.deg(yaw),3*sin(t*3))
    pose(o["ttWing"..w],cx,y+2.47,cz,0,math.deg(yaw),6*sin(t*3))
    local pinch=h.pinch or 0
    for j=1,2 do
        local d=j*2-3
        pose(j==1 and o.ttL or o.ttR,cx+d*1.18*cos(yaw)+sin(yaw),y+.69,cz+cos(yaw)-d*1.18*sin(yaw),0,math.deg(yaw),d*(7+16*sin(t*4)+61*pinch))
    end
end
function T.start(s,n)
    local o=s.objects
    local fight=n>=288
    local board=fight and ((n-288)%2==1 and 6 or 3) or (n-276)%6+1
    local east=board>3
    local h={stage=n,board=board,east=east,fight=fight,other=fight and n>=290 or not fight and n>=282}
    s.rift=h
    h.round=(board-1)%3+1
    o.rift.active=false
    o.ttWorld.active=true
    o.ttmouseHead.active=fight
    o.ttmouseWire.active=fight
    o.ttWest.active=not east
    o.ttEast.active=east
    o.ttWheel.active=not east
    o.ttTrail.active=not east
    o.ttWaves.active=east
    o.ttMist.active=east
    o.ttWing1.active=east
    o.ttWing0.active=not east
    o.ttHoop.active=east and not fight
    o.ttReward.active=o.ttHoop.active
    for _,key in ipairs({"ttDanger","ttBelly","ttFoam","ttSpark","ttBlast","ttSeal","ttName0","ttName1"}) do o[key].active=false end
    o.skyLight:setProperty("Light","intensity",east and 2.43 or 3.06)
    rm.scene.setFog(east and Vec3(.124,.174,.39) or Vec3(.59,.417,.26),17,62)
    music(s,fight and 58 or east and 57 or 56)
    arrange(s)
    if fight then
        for j=0,12 do o["ttBox"..j].active=false end
        for j=0,3 do o["ttApple"..j].active=false end
        stand(s,0,4.7)
        h.cx,h.cz,h.t,h.turn,h.mode=0,-4,0,1,"aim"
        s.hearts=s.bonus and 6 or 5
    end
    life(s)
    draw(s)
    view(s,0,17.4,9.72,-61)
    if fight then shoot(s,"dues")
    elseif h.round==1 then shoot(s,"welcome")
    else play(s) end
end
local directions={W=-7,S=7,A=-1,D=1}
local function direction()
    local dx,dz=rm.input.leftStick()
    if rm.input.isKeyDown("W") or rm.input.isKeyDown("Up") or rm.input.isGamepadDown("DpadUp") then return "W" end
    if rm.input.isKeyDown("S") or rm.input.isKeyDown("Down") or rm.input.isGamepadDown("DpadDown") then return "S" end
    if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") or rm.input.isGamepadDown("DpadLeft") then return "A" end
    if rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") or rm.input.isGamepadDown("DpadRight") then return "D" end
    if abs(dx)>.42 and abs(dx)>abs(dz) then return dx>0 and "D" or "A" end
    if abs(dz)>.42 then return dz>0 and "S" or "W" end
end
local function advance(s,key)
    local h=s.rift
    local d=directions[key]
    local function valid(k)
        return k+d>=0 and k+d<=41 and abs(k%7-(k+d)%7)<=1 and not h.pits[k+d] and not h.trail[k+d]
    end
    local k=h.cell
    if not valid(k) then return end
    local nextCell=k+d
    if h.east and nextCell==h.finish and #h.history+2<h.total then
        h.notice=s.time+1.3
        return
    end
    local fruit=h.fruit[nextCell]
    if fruit then
        if not valid(nextCell) or h.fruit[nextCell+d] then return end
        h.fruit[nextCell+d]=fruit
        h.fruit[nextCell]=nil
        cue(s,"ttPush")
    elseif h.east then cue(s,"ttDrop") end
    h.history[#h.history+1]={k,d,fruit}
    h.path=h.path..key
    h.trail[k]=h.east
    local x,z=centre(nextCell)
    local u,v=centre(k)
    h.dx,h.dz=x-u,z-v
    s.yaw=math.deg(math.atan(h.dx,h.dz))
    h.prev,h.cell,h.slide,h.moving=k,nextCell,0,fruit
end
local function undo(s)
    local h=s.rift
    local last=h.history[#h.history]
    if not last then return end
    h.history[#h.history]=nil
    h.path=h.path:sub(1,-2)
    local k,d,j=last[1],last[2],last[3]
    if j then
        h.fruit[k+2*d]=nil
        h.fruit[k+d]=j
    end
    h.trail[k]=nil
    h.cell=k
    stand(s,centre(k))
    cue(s,"bfStep")
end
local function board(s,dt,act,cancel)
    local h=s.rift
    local key=direction()
    if rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then h.hint=not h.hint end
    if act then h.queue="reset"
    elseif cancel or rm.input.wasKeyPressed("LeftShift") then h.queue="undo"
    elseif h.slide and key and key~=h.held and not h.queue then h.queue=key end
    h.held=key
    if not h.slide then
        local command=h.queue or key
        h.queue=nil
        if command=="undo" then undo(s)
        elseif command=="reset" then arrange(s)
        elseif command then advance(s,command) end
    end
    if h.slide then h.slide=h.slide+dt end
    draw(s)
    view(s,0,20.81,12.45,-61)
    local hint="B / SHIFT   Undo    E / A   Reset    TAB / LB   Hint"
    local line=h.east and "Visit every float. Take the pearl last." or "Push each apple onto a gold ring."
    if h.notice and s.time<h.notice then line="Leave the pearl until last!" end
    if h.hint then
        local guide=levels[h.board][7]
        local key=guide:sub(#h.path+1,#h.path+1)
        local word=({A="LEFT",D="RIGHT",W="UP",S="DOWN"})[key]
        if guide:sub(1,#h.path)==h.path and word then line="One possible route   "..word
        else line="Undo to rejoin the suggested route." end
    end
    local title=h.east and "PEARL FISHERY" or "CIDER PRESS"
    local score=h.east and (h.total-1-#h.history).." LEFT" or h.count.." / "..h.n
    text(s,nil,line,hint,title.."   "..h.round.." / 3      "..score)
    if h.slide and h.slide>=.235 then
        h.slide=nil
        if (h.east and h.cell==h.finish) or (not h.east and h.count==h.n) then
            local n=h.stage+1
            if h.round==3 then n=288+(h.east and 1 or 0)+(h.other and 2 or 0) end
            keep(s,n)
            h.forward=n
            shoot(s,"win")
            cue(s,"ttPay")
        end
    end
end
function T.bounds(s,x,z)
    local h=s.rift
    return abs(x)<7.88 and abs(z)<6.69 and ((x-h.cx)^2+(z-h.cz)^2>4.24 or
        (x-h.cx)^2+(z-h.cz)^2>(s.x-h.cx)^2+(s.z-h.cz)^2)
end
local function damage(s)
    local h=s.rift
    if s.inv>0 or h.hit then return end
    h.hit=true
    s.hearts=s.hearts-1
    s.inv,s.stun=1.11,.21
    cue(s,"breach")
    if s.hearts<=0 then shoot(s,"lost") end
end
local function combat(s,dt,act,cancel)
    local h,o=s.rift,s.objects
    move(s,dt,cancel)
    h.t=h.t+dt
    local t=h.t
    local function change(mode)
        h.mode,h.t=mode,0
    end
    local line
    o.ttDanger.active=false
    o.ttBlast.active=false
    o.ttBelly.active=false
    o.ttFoam.active=false
    o.ttSpark.active=false
    local east=h.east
    local k=h.turn
    local distance=math.sqrt((s.x-h.cx)^2+(s.z-h.cz)^2)
    if h.mode=="aim" then
        local lock=1.86-.16*(k-1)
        h.hit=false
        h.pinch=.39*sin(t*12)
        if east then
            local target=({-4.7,4.7,0})[k]
            h.cx=h.cx+(target-h.cx)*(1-math.exp(-dt*4.71))
            h.cz=-2.41
            h.yaw=math.deg(math.atan(s.x-h.cx,s.z-h.cz))
            o.ttFoam.active=true
            pose(o.ttFoam,h.cx,.18,h.cz,0,t*83)
            scale(o.ttFoam,2.36+.41*sin(t*12))
            line="Roll through the wake. Get close afterwards."
        else
            if t<lock then
                h.cx=h.cx+(s.x-h.cx)*(1-math.exp(-dt*5.4))
                line="Let Pip line up his charge."
            else line="Locked! Dodge sideways." end
            o.ttBlast.active=true
            pose(o.ttBlast,h.cx,0,-5.96)
            o.ttDanger.active=true
            pose(o.ttDanger,h.cx,.14,s.z)
            scale(o.ttDanger,math.max(.41,2.42-.78*t))
        end
        if t>lock and not h.warned then cue(s,"ttClack") h.warned=true end
        if t>=lock+.86 then
            cue(s,"ttFlood")
            h.warned=false
            change(east and "wave" or "dash")
        end
    elseif h.mode=="wave" then
        h.pinch=1
        local r=t*(5.11+.73*k)
        o.ttDanger.active=true
        scale(o.ttDanger,r)
        pose(o.ttDanger,h.cx,.22,h.cz)
        if abs(distance-r)<.57 then damage(s) end
        line="SHIFT / B   Roll through the red ring"
        if r>16 then change("rest") end
    elseif h.mode=="dash" then
        h.pinch=1
        h.cz=math.min(4.31,-4+t*(9+k))
        if abs(s.x-h.cx)<2.14 and abs(s.z-h.cz)<1.82 then damage(s) end
        line="Make him hit the boards!"
        if h.cz>=4.31 then cue(s,"ttClack") change("rest") end
    elseif h.mode=="rest" then
        h.pinch=-.51
        h.yaw=math.deg(math.atan(s.x-h.cx,s.z-h.cz))
        h.cy=.1*sin(t*18)
        o.ttBelly.active=true
        pose(o.ttBelly,h.cx,0,h.cz,0,s.time*48)
        line=distance<4.46 and "E / A   Strike while dizzy!" or "Get close while the ring is green!"
        if (act or rm.input.wasKeyPressed("Space")) and s.cool<=0 and distance<4.46 then
            strike(s,h.cx,h.cz)
            h.turn=k+1
            h.broken=true
            change("bounce")
        elseif t>3.76 then
            h.broken=false
            change("bounce")
        end
    elseif h.mode=="bounce" then
        local a=ease(t/1.21)
        h.cy=3.14*sin(math.pi*a)
        h.yaw=360*a
        h.pinch=cos(8*a)
        if not east then h.cz=4.31-8.31*a end
        if h.broken then
            o.ttSpark.active=true
            pose(o.ttSpark,h.cx,h.cy+1.41,h.cz,0,0,210*a)
            scale(o.ttSpark,.41+a)
        end
        line=h.broken and "One crack in the armour." or "Missed the opening!"
        if a==1 then
            h.cy,h.yaw=0,0
            if h.turn==4 then
                o.ttmouseWire.active=false
                o.ttmouseHead.active=false
                o.ttSpark.active=false
                stand(s,0,3.4)
                shoot(s,"paid")
                cue(s,"ttPay")
            else change("aim") end
        end
    end
    if s.phase=="riftWalk" then
        mouse(s)
        view(s,s.x*.19,17.91,14.76,-51)
        text(s,nil,line,"WASD   Move      SHIFT / B   Roll      E / A   Swing",
            "HP "..s.hearts.."      "..(east and "PEARL" or "PIP").."     "..math.min(3,h.turn-1).." / 3")
    end
end
local function movie(s,act)
    local h,o,t=s.rift,s.objects,s.clock
    local line,title,length
    local east=h.east
    if h.shot=="welcome" then
        length=12.71
        local tag=o[east and "ttName1" or "ttName0"]
        tag.active=t>4.86 and t<8.53
        if t<4.86 then
            local a=ease(t/4.86)
            view(s,-6.76+5.11*a,2.71+3.44*a,9.31-8.42*a,8-24*a,-24+14*a,6*sin(3.14*a))

        elseif t<8.53 then
            h.pinch=.46*sin(t*7)
            pose(tag,0,3.86,-8.08,0,0,4*sin(6*t))
            view(s,1.49-.54*(t-4.86),2.23,-.21,1,11-4*(t-4.86))
            line=east and "Every float sinks. One pearl per customer." or "No apples, no cider. No cider, no crossing."
        else
            local a=ease((t-8.53)/4.18)
            view(s,1.87*(1-a),4.81+16*a,10.51+1.94*a,-37-24*a,18*(1-a))
            line=east and "GEORGE   Even the one I'm standing on?" or "GEORGE   I only wanted directions."
        end
        if act or t>=length then tag.active=false play(s) end
    elseif h.shot=="win" then
        local a=ease(t/2.76)
        o.ttSpark.active=true
        pose(o.ttSpark,s.x,.74+a*2.46,s.z,0,0,a*191)
        scale(o.ttSpark,.41+a)
        view(s,s.x*.68,13-5*a,s.z+7,-59+16*a)
        title=east and "PEARL LANDED" or "PRESS LOADED"
        if act or t>=2.76 then T.start(s,h.forward) return end
    elseif h.shot=="dues" then
        local a=ease(t/5.76)
        h.pinch=.91*sin(t*4)
        view(s,-2.74+3.46*a,1.21+2.71*a,2.93+2.56*a,8-19*a,-23+27*a)
        if t>4.5 then title=east and "HIGH TIDE" or "LAST ORDERS" end
        line=east and "PEARL   Can you swim?" or "PIP   Last one to the bar pays."
        if act or t>=5.76 then play(s) end
    elseif h.shot=="paid" then
        local a=ease(t/2.31)
        h.cx,h.cz,h.yaw,h.cy=-1.96*a,-3+3*a,41*a,.42*abs(sin(t*7))*(1-a)
        h.pinch=.59*sin(4*t)
        pose(o.hero,1.77,.061,.76,0,-99)
        pose(o.shade,1.77,.047,.76)
        pose(o.arm1,-.297,1.49,0,-84*sin(math.pi*ease((t-3.86)/2.4)))
        view(s,.41,1.6+a,6.86+a,-4-3*a,3)
        o.ttSeal.active=t>3.61
        pose(o.ttSeal,.21,1.94+.14*sin(t*4),.61,0,34*sin(3*t))
        if t>3.61 and not h.sang then cue(s,"lsFree") h.sang=true end
        if t<3.61 then line=east and "PEARL   You're in rather deep." or "PIP   You owe me three new barrels."
        else line=east and "GEORGE   I gathered." or "GEORGE   Put it on the King's tab." end
        if act or t>=7.46 then
            local n=h.other and 86 or east and 85 or 84
            keep(s,n)
            o.ttWorld.active=false
            o.rift.active=true
            o.skyLight:setProperty("Light","intensity",3.2)
            rm.scene.setFog(Vec3(.424,.299,.36),18,76)
            reset(s,n)
            if n==86 then o.riftGate.active=true shoot(s,"open") end
            return
        end
    else
        text(s,"TIDE OUT","The toll is still due.","ENTER / A   Retry")
        if act then T.start(s,h.stage) end
        return
    end
    text(s,title,line,"ENTER / A   Skip")
end
function T.update(s,dt,act,cancel)
    local h=s.rift
    if s.phase=="riftShot" then movie(s,act)
    elseif h.fight then combat(s,dt,act,cancel)
    else board(s,dt,act,cancel) end
    if h==s.rift then life(s) end
end
return T