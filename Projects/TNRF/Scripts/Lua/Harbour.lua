-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Harbour.lua
--  Description: Paper Harbour and the lantern crossing.
-- =====================================================================================================================

local H={}
local pose,view,text,keep,move,music,stand,shoot,play,shore
local sin,cos,abs,pi=math.sin,math.cos,math.abs,math.pi
local pairsByCup={1,4,3,5,2,3,2,1,4,5}
local patterns={"10101010","11010010","01011011"}
local songs={"12322","33121","11323"}
local names={"ONE","TWO","THREE","FOUR","FIVE"}
local words={"LEFT","AHEAD","RIGHT"}
local skip="ENTER / A   Skip"
local function ease(t)
    t=math.min(1,math.max(0,t))
    return t*t*(3-2*t)
end
local function near(s,x,z,r) return (s.x-x)^2+(s.z-z)^2<r*r end
local function cue(s,k) rm.audio.play(s.objects[k]) end
local function size(obj,r) obj:getTransform().scale=Vec3(r,r,r) end
local function stepIndex(n) return -4.64-(n-309)*11.6 end
local function has(h,i)
    return h.stage>=307 or h.stage==305+i
end
function H.bind(p,v,t,k,w,m,a,f,b,r)
    pose,view,text,keep,move,music,stand,shoot,play,shore=p,v,t,k,w,m,a,f,b,r
end
local function tableProps(o,mode)
    local west,east=mode=="bowls",mode=="tea"
    o.phTable.active=west or east
    o.phCursor.active=west
    o.phDrums.active=east
    o.phNeedle.active=east
    o.phPulse.active=east
    for j=0,9 do
        o["phLid"..j].active=west
        o["phBowl"..j].active=false
        if j<8 then
            o["phBeat"..j].active=false
            o["phRest"..j].active=east
            o["phDone"..j].active=false
        end
    end
end
local function fold(o,x,y,z,yaw,t)
    pose(o.phFold,x,y,z,0,yaw)
    for j=0,1 do pose(o["phWing"..j],x,y,z,0,yaw,(j==0 and -1 or 1)*36*sin(t*6.8)) end
end
local function place(s)
    local o,h=s.objects,s.quiet
    local t,n=h.time,h.stage
    local seated=h.mode=="bowls" or h.mode=="tea"
    o.hero.active=not seated
    o.shade.active=not seated
    o.phqStick.active=not seated
    local release=n==312 and ease((s.clock-1.76)/6.4) or 0
    pose(o.phhorizon,0,0,-12,0,h.shot=="thanks" and 33 or 0)
    pose(o.phWake,.25*sin(1.67*t),.013*sin(2.1*t),.42*cos(t*1.34))
    pose(o.phPetals,sin(t*.37),.91*cos(t*.6),1.52*cos(t*.56),0,2*t)
    pose(o.phDust,.91*cos(t),.35*sin(t),sin(t*.41))
    for j=0,1 do
        local side=j==0 and -1 or 1
        local x=side*11.6
        local moved=h.who==j
        local wave=moved and h.mode=="tea" and .73*ease(1-(h.since or 1)/.32) or 0
        local bob=.031*sin(t*3+j)
        local nod=moved and h.shot=="thanks" and 26*sin(math.min(1,s.clock/1.57)*pi)^2 or 0
        pose(o["phKeeper"..j],x,bob,1.87)
        pose(o["phHead"..j],x,1.55+bob,1.87,nod,9*sin(t*1.34+j),5*cos(t*2+j))
        pose(o["phPaw"..j],x+.43,.94+.09*sin(t*3+j),2.02,27+72*wave,0,9*sin(t*3))
        local got=has(h,j) or moved and h.shot=="thanks"
        local u=got and s.x+side*.95 or x
        local v=got and s.z+.44 or 1.87
        local y=(got and 1.49 or 3.54)+.171*sin(t*2+j)
        if moved and h.shot=="thanks" then
            local f=ease((s.clock-1.12)/2.87)
            u,v,y=x+(u-x)*f,1.87+(v-1.87)*f,3.54+(y-3.54)*f+.71*sin(f*pi)
        end
        if n==312 then
            u=side*(2.31+release)
            v=s.z-1.25
            y=y+.4
        end
        o["phFlame"..j].active=release<.91 and not seated
        o["phGlow"..j].active=not seated
        pose(o["phFlame"..j],u,y+6*release,v,0,t*41)
        pose(o["phGlow"..j],u,y+6*release,v)
        pose(o["phSky"..j],side*.4*sin(t*.59),-15.26+17.64*release+j*.7+.45*sin(t*.69),-4*release,0,side*1.8*sin(t*.4))
    end
    pose(o.phLamp,0,1.17+.09*sin(t*2.2)+10*release,-42.78,0,12*sin(t))
    local a=math.rad(s.yaw)
    pose(o.phqStick,s.x+.48*cos(a),.61,s.z-.48*sin(a),24+56*sin(s.swing*9.82),s.yaw,11*sin(s.walk*.5))
    if n<309 then
        fold(o,.21*sin(t),1.84+.13*sin(t*3),-4.66,12*sin(t),t)
        pose(o.phRings,0,.19,-4.64,0,t*18)
        o.phRings.active=n>=307
    else
        fold(o,s.x*.62+(n==312 and -1.5 or 0),2.4+.26*sin(t*2),s.z-3.28-3*release,180,t)
        o.phRings.active=false
    end
end
function H.start(s,n)
    local o=s.objects
    local h={stage=n,time=0,mode="walk",steps=0,path={},echo=0,signal=0}
    s.quiet=h
    o.hush.active=false
    o.phWorld.active=true
    o.hero.active=true
    o.shade.active=true
    o.skyLight:setProperty("Light","intensity",1.78)
    rm.scene.setFog(Vec3(.093,.136,.292),17,161)
    tableProps(o,nil)
    for j=0,2 do o["phPad"..j].active=false end
    for j=0,5 do o["phPath"..j].active=false end
    local x=n==305 or n==308
    if n>=309 then
        stand(s,0,stepIndex(n))
        h.song=songs[n-308]
        h.note=0
    else
        stand(s,n==304 and 0 or x and -11.6 or 11.6,n==304 and 16.24 or 4.64)
    end
    place(s)
    view(s,s.x,4.6,s.z+6,-22)
    music(s,n==312 and 67 or n>=309 and 66 or 65)
    if n==304 then shoot(s,"fly")
    elseif n==312 then shoot(s,"release")
    elseif n>=309 then shoot(s,"echo")
    else play(s) end
end
local function change(s,n)
    keep(s,n)
    H.start(s,n)
end
function H.bounds(s,x,z)
    return abs(x)<1.87 and z>=-5.61 and z<17.12 or
        abs(x)<15.62 and z>=2.76 and z<6.35
end
local function direction()
    local dx,dz=rm.input.leftStick()
    if rm.input.isKeyDown("W") or rm.input.isKeyDown("Up") or rm.input.isGamepadDown("DpadUp") then return 2 end
    if rm.input.isKeyDown("S") or rm.input.isKeyDown("Down") or rm.input.isGamepadDown("DpadDown") then return 4 end
    if rm.input.isKeyDown("A") or rm.input.isKeyDown("Left") or rm.input.isGamepadDown("DpadLeft") then return 1 end
    if rm.input.isKeyDown("D") or rm.input.isKeyDown("Right") or rm.input.isGamepadDown("DpadRight") then return 3 end
    if abs(dx)>.52 and abs(dx)>abs(dz) then return dx>0 and 3 or 1 end
    if abs(dz)>.52 then return dz>0 and 4 or 2 end
end
local function tap(h,dt)
    local d=direction()
    h.repeatAt=h.repeatAt-dt
    if d~=h.held then
        h.held=d
        h.repeatAt=.43
        return d
    end
    if d and h.repeatAt<=0 then
        h.repeatAt=.223
        return d
    end
end
local function smile(s)
    local h=s.quiet
    h.mode="walk"
    tableProps(s.objects,nil)
    cue(s,"phNote4")
    shoot(s,"thanks")
end
local function bowlPos(i)
    return -11.6+(i%5-2)*1.81,4.64+(i<5 and -.99 or .99)
end
local function glass(s,dt,act,cancel)
    local h,o=s.quiet,s.objects
    local d=tap(h,dt)
    local row=math.floor(h.pick/5)
    if d==1 then h.pick=row*5+(h.pick+4)%5
    elseif d==3 then h.pick=row*5+(h.pick+1)%5
    elseif d then h.pick=(1-row)*5+h.pick%5 end
    if h.miss and (h.time>=h.miss or act) then h.miss,h.first,h.second=nil,nil,nil end
    local i=h.pick
    local v=pairsByCup[i+1]
    if cancel or rm.input.wasKeyPressed("LeftShift") then
        h.first,h.second,h.miss=nil,nil,nil
    elseif act and not h.win then
        cue(s,"phNote"..(v-1))
        if not h.found[i] then
            if h.first==nil then h.first=i
            elseif i~=h.first then
                if pairsByCup[h.first+1]==v then
                    h.found[h.first],h.found[i]=true,true
                    h.first=nil
                    h.count=h.count+1
                    if h.count==5 then h.win=h.time+.76 end
                else
                    h.second=i
                    h.miss=h.time+1.12
                end
            end
        end
    end
    for j=0,9 do
        local lid,bowl=o["phLid"..j],o["phBowl"..j]
        local x,z=bowlPos(j)
        local open=j==h.first or j==h.second or h.found[j]
        lid.active=not open
        bowl.active=open or false
        pose(lid,x,1.09+(i==j and .077*sin(h.time*7) or 0),z)
        pose(bowl,x,1.09+(h.found[j] and 0 or .13),z)
        if i==j then pose(o.phCursor,x,1.37,z,0,39*h.time) end
    end
    view(s,-11.6,10.41,6.17,-80)
    local prompt=h.first and names[pairsByCup[h.first+1]].."   Find the same note." or "Lift two lids. Match the notes or dots."
    if h.miss then prompt="Two different notes." end
    text(s,nil,h.win and "Five pairs." or prompt,"WASD   Choose    E / A   Listen    SHIFT / B   Close","THE GLASSBLOWER    "..h.count.." / 5")
    if h.win and h.time>=h.win then smile(s) end
end
local function drums(s,dt,act)
    local h,o=s.quiet,s.objects
    local r=h.round
    local pattern=patterns[r]
    local beat=math.floor(h.clock/.7)
    local p=h.clock/.7-beat
    local at=beat%8
    local x=11.6+(at-3.5)*1.06
    h.since=h.since+dt
    if h.last~=beat then
        h.last=beat
        if pattern:sub(at+1,at+1)=="1" then
            cue(s,"phWood")
            h.since=0
        else cue(s,"phBrush") end
    end
    if act and not h.win and h.tapped~=beat then
        h.tapped=beat
        if pattern:sub(at+1,at+1)=="1" and not h.found[at] then
            cue(s,"phDrum")
            h.found[at]=true
            h.count=h.count+1
        elseif not h.found[at] then
            cue(s,"phDrop")
            h.miss=h.time+.6
        end
    end
    local needed=0
    for j=0,7 do
        local u=11.6+(j-3.5)*1.06
        local tapNow=pattern:sub(j+1,j+1)=="1"
        if tapNow then needed=needed+1 end
        local rest,pad,done=o["phRest"..j],o["phBeat"..j],o["phDone"..j]
        rest.active=not tapNow
        pad.active=tapNow and not h.found[j]
        done.active=h.found[j] or false
        pose(rest,u,1.09,4.64)
        pose(pad,u,1.09+(at==j and .19*sin(p*pi) or 0),4.64)
        pose(done,u,1.09,4.64)
    end
    pose(o.phNeedle,x,1.11,4.64)
    pose(o.phPulse,x,1.36,4.64)
    size(o.phPulse,1.03-.43*ease(p))
    view(s,11.6,7.33,10.19,-48)
    local hint=h.miss and h.miss>h.time and "A rest. Let it pass." or "Tap the gold beats. Leave the rests."
    text(s,nil,h.win and "Together." or hint,"E / A   Tap     Missed beats come round again","THE TEA KEEPER   "..r.." / 3     "..h.count.." / "..needed)
    h.clock=h.clock+dt
    if h.count==needed and not h.win then h.win=h.time+.69 cue(s,"phNote"..r) end
    if h.win and h.time>=h.win then
        if r==3 then smile(s) else
            h.tapped=nil
            h.round,h.clock,h.count,h.found,h.win,h.last=r+1,0,0,{},nil,nil
        end
    end
end
local function quay(s,dt,act,cancel)
    local h,o=s.quiet,s.objects
    move(s,dt,cancel)
    local guide=near(s,0,-4.64,2.06)
    local i=near(s,-11.6,3.74,2.46) and 0 or near(s,11.6,3.74,2.46) and 1
    local line=h.stage>=307 and "Both lights. Meet the crane to the north." or
        h.stage==305 and "The kettle whistles in the east." or h.stage==306 and "Glass chimes in the west." or "Find two lights along the boardwalk."
    if i then
        line=has(h,i) and "A little nod." or i==0 and "E / A   Greet the glassblower" or "E / A   Greet the tea keeper"
        if act and not has(h,i) then
            h.who=i
            stand(s,i==0 and -11.6 or 11.6,6.07)
            cue(s,"qYes")
            shoot(s,"nod")
            return
        end
    elseif guide then
        line=h.stage>=307 and "E / A   Follow the paper crane" or "The crane waits for two lights."
        if act and h.stage>=307 then change(s,309) return end
    end
    local a=ease((s.z-6)/10)
    view(s,s.x*.98,4.04+1.27*a,s.z+6.03,-19-6*a)
    text(s,nil,line,"WASD / STICK   Walk     E / A   Nod","PAPER HARBOUR")
end
local function pitch(s,n)
    local h=s.quiet
    h.flash,h.pitch=h.time+.54,n
    cue(s,"phNote"..((n-1)*2))
end
local function pads(s)
    local o,h=s.objects,s.quiet
    local u=h.fromX or s.x
    local v=h.fromZ or s.z
    for i=1,3 do
        local pad=o["phPad"..(i-1)]
        local x=u+(i-2)*2.32
        pad.active=abs(x)<5.7 and h.steps<5
        local lit=h.flash and h.flash>h.time and h.pitch==i
        pose(pad,x,lit and .19 or .02,v-2.32)
        size(pad,lit and 1.23 or 1)
    end
    for i=0,5 do
        local ring=o["phPath"..i]
        ring.active=i<=h.steps
        pose(ring,h.path[i] or 0,.177,stepIndex(h.stage)-i*2.32,0,h.time*42)
    end
end
local function crossing(s,dt,act)
    local h,o=s.quiet,s.objects
    local d=direction()
    local tap=d and h.held~=d
    h.held=d
    if h.leap then
        h.leap=h.leap+dt
        local f=ease(h.leap/.423)
        local jump=sin(pi*f)
        s.x=h.fromX+h.dx*f
        s.z=h.fromZ-2.32*f
        pose(o.hero,s.x,.15+.8*jump,s.z,0,s.yaw)
        pose(o.shade,s.x,.13,s.z)
        pose(o.arm1,-.297,1.49,0,-71*jump)
        pose(o.arm3,.297,1.49,0,-71*jump)
        pose(o.leg1,-.121,.957,0,33*jump)
        pose(o.leg3,.121,.957,0,-33*jump)
        if f==1 then
            h.leap,h.fromX,h.fromZ=nil,nil,nil
            h.steps=h.steps+1
            h.path[h.steps]=s.x
            cue(s,"phDrop")
            if h.steps==5 then
                change(s,h.stage+1)
                return
            end
        end
    elseif rm.input.wasKeyPressed("Tab") or rm.input.wasGamepadPressed("LeftShoulder") then
        h.note=h.steps
        h.first=h.steps
        shoot(s,"echo")
        return
    elseif tap and d~=4 or act then
        local goal=tonumber(h.song:sub(h.steps+1,h.steps+1))
        if act or d~=goal then
            pitch(s,goal)
            h.help=h.time+1.47
        else
            pitch(s,d)
            h.leap,h.fromX,h.fromZ,h.dx=0,s.x,s.z,(d-2)*2.32
            h.help=nil
            s.yaw=180-(d-2)*45
        end
    end
    pads(s)
    view(s,s.x*.63,9.51,s.z+6.02,-48)
    local word=h.help and h.help>h.time and words[h.pitch] or "Follow the crane's song."
    text(s,nil,word,"A W D   Step     E / A   One note     TAB / LB   Replay","THE FORD   "..(h.stage-308).." / 3     "..h.steps.." / 5")
end
local function film(s,act)
    local h,o,t=s.quiet,s.objects,s.clock
    local k=h.shot
    if k=="fly" then
        local f=ease(t/9.31)
        local g=ease((t-6.17)/3.46)
        local z=-8.16+24.4*f
        fold(o,2*sin(t*.67),1.84+1.53*sin(pi*f)+1.13*g,z-1,0,t)
        view(s,3.7*sin(t*.68)*(1-g),1.61+4.06*sin(pi*f)+3.69*g,z+6.03,4-19*sin(pi*f)-29*g,9*sin(t*.68)*(1-g),-4*sin(t*.73))
        text(s,t>1.42 and t<7.31 and "PAPER HARBOUR" or nil,t>5.41 and "Two lanterns have gone dark." or nil,skip)
        if t>=9.73 or act then h.shot=nil play(s) end
    elseif k=="nod" then
        local j=h.who
        local x=j==0 and -11.6 or 11.6
        local f=ease(t/3.23)
        pose(o["phHead"..j],x,1.55,1.87,26*sin(pi*f)^2,0,0)
        view(s,x+1.6-1.21*f,1.68,4.35+.61*f,-3,32-25*f)
        text(s,j==0 and "THE GLASSBLOWER" or "THE TEA KEEPER",nil,skip)
        if act or t>=3.39 then
            h.shot=nil
            h.mode=j==0 and "bowls" or "tea"
            h.count,h.pick,h.repeatAt,h.held=0,0,0,nil
            h.found,h.round,h.clock,h.since={},1,0,1
            pose(o.phTable,x,1.09,4.64)
            pose(o.phDrums,x,1.09,4.64)
            tableProps(o,h.mode)
            music(s,66)
            play(s)
        end
    elseif k=="thanks" then
        local f=ease(t/4.17)
        local x=s.x
        pose(o.hero,x,.06,6.07,0,180-145*f)
        pose(o.arm3,.297,1.49,0,-111*f)
        view(s,x+3.57-2*f,1.36+1.44*f,7.36+2.46*f,9-16*f,48-31*f)
        text(s,nil,t>1.1 and (h.who==0 and "A light for the journey." or "A light for the return.") or nil,skip)
        if act or t>=5.14 then
            change(s,h.stage==304 and 305+h.who or h.who==1 and 307 or 308)
        end
    elseif k=="echo" then
        local j=math.floor(t/.81)+1+(h.first or 0)
        if j<=5 and j>h.note then
            h.note=j
            pitch(s,tonumber(h.song:sub(j,j)))
        end
        local f=ease(t/3.9)
        view(s,s.x*.65,6.62+2.89*f,s.z+5.21+.81*f,-39-9*f)
        pads(s)
        local melody=""
        for i=h.steps+1,h.note do
            melody=melody.."  "..words[tonumber(h.song:sub(i,i))]
        end
        text(s,"LISTEN",melody,skip)
        if act or t>(5-(h.first or 0))*.81+1.27 then
            h.held=direction()
            h.shot=nil
            play(s)
        end
    elseif k=="release" then
        local f=ease(t/5.4)
        local a=ease((t-4.5)/7.8)
        local rise=ease((t-1.76)/6.4)
        pose(o.hero,0,.061,-39.44,0,180)
        pose(o.arm3,.297,1.49,0,-136*ease(t/2.42))
        if t<4.5 then
            view(s,3.04-2*f,1.37+1.84*f,-36.14,4+8*f,25-16*f)
        else
            view(s,-5.33+8.36*a,2.79+6.41*a,-26.1+29*a,6+2*sin(pi*a),-14+19*a,3*sin(pi*a))
        end
        if t>=1.76 and not h.lift then h.lift=true cue(s,"phNote4") end
        text(s,nil,t>7.11 and "Somewhere, the ferryman answers." or nil,skip)
        if act or t>13.37 then
            o.phWorld.active=false
            o.hush.active=true
            o.skyLight:setProperty("Light","intensity",1.49)
            rm.scene.setFog(Vec3(.068,.104,.234),16,172)
            s.quiet={stage=92,sequence=0,echo=0,signal=0,stroke=0,map=0,px=-11.5,pz=4,note=0}
            keep(s,92)
            shore(s,92)
            shoot(s,"listen")
        end
    end
end
function H.update(s,dt,act,cancel)
    local h=s.quiet
    h.time=h.time+dt
    place(s)
    if s.phase=="quietShot" then film(s,act) return end
    if h.stage>=309 then crossing(s,dt,act)
    elseif h.mode=="bowls" then glass(s,dt,act,cancel)
    elseif h.mode=="tea" then drums(s,dt,act)
    else quay(s,dt,act,cancel) end
end
return H