-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-19
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Arena.lua
--  Description: Drive the overhead camera and route movement orders through the lanes and jungle.
-- =====================================================================================================================

local Sound=require("Sound")
local Arena={}
local token="f0240e69862a4c109e43caeb1165cb7d"
local input=rm.input
local Combat=require("Combat")
-- Reload stages fresh modules without replaying onStart or rebuilding live rigs.
local World=require("World")
local Hud=require("Hud")
local Crew=require("Crew")
local Impact=require("Impact")
local Vault=require("Vault")
local Match=require("Match")
local Board=require("Board")
local Shop=require("Shop")
local Jungle=require("Jungle")
local Techniques=require("Techniques")
local Vision=require("Vision")
local Wards=require("Wards")
local Supplies=require("Supplies")
local Fog=require("Fog")
Arena.wardHit=Wards.hit

local function sight(s,dt)
    Wards.update(s,dt)
    Vision.update(s,dt)
    if not s.vision then return end
    if (s.nextSight or 0)>s.time then return end
    s.nextSight=s.time+.075
    for i=1,2 do
        local group=i==1 and s.teams or s.drill.units
        for _,u in ipairs(group) do
            u.unseen=u.hp>0 and not Vision.seen(s,3-u.team,u)
            u.hidden=u.team==2 and u.unseen
            if u.bot and not u.hidden and u.hp>0 then
                u.lastX,u.lastZ,u.spottedAt=u.x,u.z,s.time
            end
        end
    end
    if s.jungle then
        for _,u in ipairs(s.jungle.units) do u.hidden=not Vision.seen(s,1,u) end
    end
    for _,u in ipairs(s.wards) do u.hidden=not Vision.seen(s,1,u) end
end
local Flourish=require("Flourish")
Arena.technique=Techniques.cast
Arena.releaseAction=Techniques.release
Arena.botTechnique=Techniques.bot
Arena.spellHit=Techniques.hit
Arena.spellCC=Techniques.cc
Arena.spellFX=Flourish.fx
Arena.castPose=Flourish.pose
local Spells=require("BotSpells")
Arena.botSpell=Spells.step
Arena.botBasic=Spells.basic
Arena.onRivalHit=Match.rivalHit
Arena.onStructureHit=Match.structureHit
Arena.botAttack=Match.attack
Arena.botMagic=Match.resolve
Arena.siegeTarget=Match.siege
Arena.onSiegeHit=Match.siegeHit
Arena.onJungleDeath=Match.jungleDeath
local function clamp(x,a,b) return math.max(a,math.min(x,b)) end
local function length(x,z) return math.sqrt(x*x+z*z) end

-- One metre per cell. Rows run north to south in game X/Z coordinates.
local grid=require("Trails")
local size=#grid
local origin=(size+1)//2
local function open(blocked,x,z)
    if blocked and blocked[(z+origin-1)*size+x+origin] then return false end
    local row=grid[z+origin]
    return row and x>=1-origin and row:byte(x+origin)==46
end

local function nearest(blocked,x,z)
    local a,b=clamp(math.floor(x+.5),-128,128),clamp(math.floor(z+.5),-128,128)
    local best,px,pz=math.huge
    local function check(u,v)
        local d=(x-u)^2+(z-v)^2
        if d<best and open(blocked,u,v) then best,px,pz=d,u,v end
    end
    check(a,b)
    for r=1,size do
        if best<(r-.5)^2 then break end
        for t=-r,r do
            check(a+t,b-r)
            check(a+t,b+r)
            check(a-r,b+t)
            check(a+r,b+t)
        end
    end
    return px,pz
end

-- Supercover grid traversal prevents cutting across a blocked diagonal.
local function clear(blocked,x,z,u,v)
    local a,b=math.floor(x+.5),math.floor(z+.5)
    local sx,sz=u>x and 1 or -1,v>z and 1 or -1
    local dx,dz=math.abs(u-x),math.abs(v-z)
    -- Moving targets sit between cell centres. Preserve the exact ray but stop
    -- at the destination cell, including when an endpoint lies on a grid edge.
    local endX,endZ=math.floor(u+.5),math.floor(v+.5)
    while a~=endX or b~=endZ do
        local tx=a==endX and math.huge or math.abs(a+.5*sx-x)*dz
        local tz=b==endZ and math.huge or math.abs(b+.5*sz-z)*dx
        if tx==tz and (not open(blocked,a+sx,b) or not open(blocked,a,b+sz)) then return false end
        if tx<=tz then a=a+sx end
        if tz<=tx then b=b+sz end
        if not open(blocked,a,b) then return false end
    end
    return true
end

local function index(x,z) return (z+origin-1)*size+x+origin end
local function coords(i) return (i-1)%size+1-origin,(i-1)//size+1-origin end
local offsets={1,-1,size,-size}
local function order(self,x,z)
    -- Reserve occupied cells for walking only. Visibility and dashes can pass through.
    local blocked=self.occupied or {}
    self.occupied=blocked
    for k in pairs(blocked) do blocked[k]=nil end
    if self.enemies then
        for _,e in ipairs(self.enemies) do
            -- A dash can end inside a target. Allow a route back out.
            if e.hp>0 and math.max(math.abs(self.x-e.x),math.abs(self.z-e.z))>=1.5 then
                for i=-1,1 do
                    for j=-1,1 do blocked[index(e.x+i,e.z+j)]=true end
                end
            end
        end
    end
    local tx,tz=nearest(blocked,x,z)
    local route=self.route
    for k=#route,1,-1 do route[k]=nil end
    self.next=1
    if clear(blocked,self.x,self.z,tx,tz) then
        route[1]={tx,tz}
        return
    end
    local start=index(nearest(nil,self.x,self.z))
    local goal=index(tx,tz)
    local parent,queue={[start]=start},{start}
    local head=1
    while not parent[goal] do
        local id=queue[head]
        if not id then return end
        head=head+1
        for _,step in ipairs(offsets) do
            local nextId=id+step
            if not parent[nextId] and open(blocked,coords(nextId)) then
                parent[nextId]=id
                queue[#queue+1]=nextId
            end
        end
    end
    local path={goal}
    while path[#path]~=start do path[#path+1]=parent[path[#path]] end
    local a,b=self.x,self.z
    local i=#path
    while i>1 do
        i=i-1
        while i>1 and clear(blocked,a,b,coords(path[i-1])) do i=i-1 end
        a,b=coords(path[i])
        route[#route+1]={a,b}
    end
end

-- Match the two-metre strips of the Blender terrain exactly.
local function height(x)
    local u=clamp((math.abs(x)-48)/2,0,8)
    local i=math.floor(u)
    local a,b=i/8,(i+1)/8
    return 2.4*((1-u+i)*a*a*(3-2*a)+(u-i)*b*b*(3-2*b))
end

local function walk(self,dt)
    local left=dt*Combat.walkSpeed
    while left>0 and self.route[self.next] do
        local goal=self.route[self.next]
        local x,z=goal[1]-self.x,goal[2]-self.z
        local d=length(x,z)
        if d>.001 then
            self.facing=math.atan(-x,-z)
        end
        if left>=d then
            self.x,self.z=goal[1],goal[2]
            self.next=self.next+1
        else
            self.x,self.z=self.x+x*left/d,self.z+z*left/d
        end
        left=left-d
    end

end

-- Mid runs along world +X. Project it from the teal lower left to the red upper right.
local yaw=math.rad(-45)
local tilt=math.rad(-56)
local right,back=math.cos(yaw),math.sin(yaw)
local fovScale=math.tan(math.rad(40)/2)

-- The cut terrain is a square in camera axes. Fit the complete
-- perspective footprint, allowing for the 2.4 m base ramps.
local rise,run=-math.sin(tilt),math.cos(tilt)
local halfMap=128*right-.25
local closest,widest,wheelSteps=17,27,5
local function confine(self,aspect)
    local distance=self.zoom
    local far=(distance*rise+2.5)/(rise-fovScale*run)
    local near=(distance*rise-2.4)/(rise+fovScale*run)
    local width=math.max(0,halfMap-far*fovScale*aspect)
    local front=(far-distance)*run+far*fovScale*rise
    local rear=(distance-near)*run+near*fovScale*rise
    local u=clamp((self.cx+self.cz)*right,-width,width)
    local v=clamp((self.cx-self.cz)*right,rear-halfMap,halfMap-front)
    self.cx,self.cz=(u+v)*right,(u-v)*right
end

local function place(self)
    confine(self,self.aspect or 16/9)
    local pos=Vec3(self.cx,height(self.cx),self.cz)+self.axis*self.zoom
    self.camera.position=pos
    -- All picks, plates and visibility checks share this camera until the next placement.
    self.viewX,self.viewY,self.viewZ=pos.x,pos.y,pos.z
end

function Arena:height(x) return height(x) end
function Arena:visible(x,z) return clear(nil,self.x,self.z,x,z) end
function Arena:botVisible(u,x,z) return clear(nil,u.x,u.z,x,z) end
function Arena:path(x,z)
    order(self,x,z)
    local goal=self.route[#self.route]
    if goal then return goal[1],goal[2] end
    return self.x,self.z
end
function Arena:order(x,z)
    Combat.command(self,x,z,nil,false)
end
function Arena:landing(x,z,range)
    local dx,dz=x-self.x,z-self.z
    local d=length(dx,dz)
    if d>.001 then
        for i=math.min(d,range),.25,-.5 do
            local u,v=math.floor(self.x+dx*i/d+.5),math.floor(self.z+dz*i/d+.5)
            if (u-self.x)^2+(v-self.z)^2<=range^2 and open(nil,u,v) and self:visible(u,v) then
                return u,v
            end
        end
    end
    return self.x,self.z
end
Arena.walk=walk
Arena.levelUp=Combat.levelUp
Arena.cast=Combat.cast

-- Inverse of the camera ray used for orders. Normalised HUD coordinates.
function Arena:project(x,y,z)
    if not self.viewX then place(self) end
    local dx,dy,dz=x-self.viewX,y-self.viewY,z-self.viewZ
    local along=back*dx+right*dz
    local depth=-run*along-rise*dy
    if depth<=0 then return nil end
    local scale=.5/(depth*fovScale)
    return .5+(right*dx-back*dz)*scale/self.aspect,.5-(run*dy-rise*along)*scale
end

function Arena:onStart()
    self.camera=self.gameObject:getTransform()
    self.unit=assert(rm.scene.findByGuid(token),"Missing High Street token"):getTransform()
    self.x,self.z=self.unit.position.x,self.unit.position.z
    self.route,self.next={},1
    self.cx,self.cz,self.zoom,self.target=self.x,self.z,widest,widest
    self.camera.rotation=Quat.fromEuler(0,math.deg(yaw),0)*Quat.fromEuler(math.deg(tilt),0,0)
    self.axis=self.camera.rotation*Vec3(0,0,1)
    self.aspect,self.sensitivity,self.locked=16/9,1.1,false
    place(self)
    Combat.start(self)
    Impact.start(self)
    Sound.start(self)
    Crew.start(self)
    World.start(self)
    Hud.start(self)
    self.embedded=rm.host and rm.host.present()
    self.paused=self.embedded
    -- The TNRF monitor shows the guest at 1014x570, so lay the HUD out larger there.
    self.canvasFloor=self.embedded and 540 or 720
    Board.start(self)
end

local function edge(n)
    if math.abs(n)<=.955 then return 0 end
    return (n>0 and 1 or -1)*math.min(1,(math.abs(n)-.955)/.035)
end

local keys={"Q","W","E","R","D","F"}
local function pointAt(self,p)
    local ray=self.camera.rotation*Vec3(p.x*self.aspect*fovScale,p.y*fovScale,-1)
    local pos=self.camera.position
    local t=-pos.y/ray.y
    for _=1,6 do
        local nextT=(height(pos.x+ray.x*t)-pos.y)/ray.y
        if math.abs(nextT-t)<.001 then break end
        t=nextT
    end
    return pos.x+ray.x*t,pos.z+ray.z*t
end

Arena.pointAt=pointAt

local function pick(self,p,group,best)
    for _,e in ipairs(group) do
        if e.hp>0 and e.team~=1 and not e.hidden then
            local h=e.structure and (e.role=="Inhibitor" and 1 or 2.4) or e.neutral and e.height*.38
                or e.slot and (e.role=="Siege" and 1 or .83) or 1.2
            -- Measure to the body from feet to head so a click anywhere on the model counts.
            local u,v=self:project(e.x,height(e.x)+h*1.6,e.z)
            local a,b=self:project(e.x,height(e.x),e.z)
            if u and a then
                local px,py=(.5+p.x*.5)*self.aspect,.5-p.y*.5
                local ax,sx,sy=a*self.aspect,(u-a)*self.aspect,v-b
                local t=clamp(((px-ax)*sx+(py-b)*sy)/math.max(1e-9,sx*sx+sy*sy),0,1)
                local d=(px-ax-sx*t)^2+(py-b-sy*t)^2
                if e.structure then d=d*.20 elseif e.epic then d=d*.32 end
                if d<best then self.hover,best=e,d end
            end
        end
    end
    return best
end

local function controls(self,p,dt)
    local press,down=input.wasKeyPressed,input.isKeyDown
    local left=p and p.down
    local clicked=left and not self.pressed
    self.pressed=left
    if self.shop and self.shop.open and self.shop.typing then
        Shop.input(self,p)
        self.heldMove,self.centring=false,false
        return true
    end
    local rightClick=input.wasMousePressed("Right")
    local halt=press("S") or press("H")
    if press("Y") then self.locked=not self.locked end
    self.centring=down("Space")
    if press("LeftBracket") then self.sensitivity=math.max(.35,self.sensitivity-.15) end
    if press("RightBracket") then self.sensitivity=math.min(3,self.sensitivity+.15) end
    if halt then Combat.stop(self) end
    if press("A") and self.hp>0 then self.armed="A" end
    self.hover=nil
    local consumed=Hud.input(self,p)
    if self.board then
        if Shop.input(self,p) or self.hud.score then self.heldMove=false return true end
        if press("B") and not self.recall and self.hp>0 and self.pose~="cast" and (self.stunned or 0)<=self.time then
            Combat.stop(self)
            self.heldMove,self.marker=false,nil
            self.recall=self.time+8
        end
        if rightClick or (clicked and self.armed) or halt or press("A") then self.recall=nil end
    end
    local x,z
    if p and not consumed then
        x,z=pointAt(self,p)
        local best=pick(self,p,self.drill.units,(.05*29/self.zoom)^2)
        best=pick(self,p,self.enemies,best)
        if self.bots then
            best=pick(self,p,self.rivals,best)
            if self.jungle then best=pick(self,p,self.jungle.units,best) end
            pick(self,p,self.structures,best)
        end
        self.hover=Hud.plateAt(self) or self.hover or Wards.pick(self,x,z)
    end
    self.aimX,self.aimZ=x,z
    if self.bots then Supplies.input(self,press,x,z) end
    if press("V") then
        self.holdAim=not self.holdAim
        self.heldKey,self.armed=nil,nil
        self.wardNotice=self.holdAim and "Cast on release" or "Quick cast"
        self.wardNoticeUntil=self.time+1.6
    end
    if rightClick or halt then self.heldKey,self.armed=nil,nil end
    if self.heldKey and not down(self.heldKey) then
        if self.armed==self.heldKey and x then self:cast(self.heldKey,x,z) end
        self.heldKey,self.armed=nil,nil
    end
    for _,k in ipairs(keys) do
        if press(k) then
            self.recall=nil
            if down("LeftCtrl") or down("RightCtrl") then self:levelUp(k)
            elseif self.abilities[k].rank>0 and self.holdAim and self.abilities[k].range and self.abilities[k].range>0 then
                self.heldKey,self.armed=k,k
            elseif x or k=="W" or k=="R" then self:cast(k,x,z) end
        end
    end
    self.repeatOrder=math.max(0,(self.repeatOrder or 0)-dt)
    if rightClick then self.heldMove=x and not self.hover end
    if not input.isMouseDown("Right") then self.heldMove=false end
    -- Only an armed cast or attack-move uses the left button. Right-click moves and attacks.
    if x and (rightClick or (clicked and self.armed) or (self.heldMove and self.repeatOrder==0)) then
        self.repeatOrder=.18
        self.engaged=true
        if self.armed and self.armed~="A" and not rightClick then
            self:cast(self.armed,x,z)
            self.armed=nil
        else
            Combat.command(self,x,z,self.hover,self.armed=="A" and not self.hover)
        end
    end
    self.cursor=self.armed=="A" and "attackmove" or self.armed and "cast" or self.hover and "attack" or "move"
    return consumed
end

local cue=Sound.play

local function nearby(s,u)
    if not s.impacts or u.hidden then return false end
    local x,y=s:project(u.x,height(u.x)+1,u.z)
    return x and x>-.08 and x<1.08 and y>-.1 and y<1.1
end

function Arena:onMinionDeath(u,last)
    local coins,xp=Combat.harvest(self,u,last)
    if not self.hud then return end
    if coins>0 or xp>0 then Hud.reward(self,u.x,u.z,coins,xp) end
    if coins>0 then
        -- Let the impact speak first. Group a sweep into a single heavier payout.
        self.payoutAt=self.payoutAt or self.time+.072
        self.payoutSound=(self.payoutSound or u.role=="Siege") and "Purse"
            or (self.cs%2==0 and "CoinAlt" or "Coin")
    end
    if nearby(self,u) then Impact.hit(self,u.x,u.z,u.team,coins>0 and "last" or "death") end
end

function Arena:onMinionStrike(u,amount,target)
    if self.bots then Match.resolve(self,u,target or self,amount) else Combat.hurt(self,amount) end
end

function Arena:onPlayerHit(u,amount,kind)
    if not self.hud or u.hidden then return end
    Hud.damage(self,u.x,u.z,amount,kind=="burn" and "burn" or self.contact==u and kind or "spell")
    if kind~="burn" then
        -- Rig-only reaction. A blow from the flank must not move the path or hitbox.
        local dx,dz=u.x-self.x,u.z-self.z
        local push=(kind=="crit" and .34 or .20)/math.max(.1,length(dx,dz))
        u.impactX,u.impactZ=dx*push,dz*push
        u.impactTime,u.impactWave=self.time,u.wave
    end
    Sound.playerHit(self,u,kind)
    if nearby(self,u) then
        if self.contact==u then
            Impact.basic(self,self,u)
            if self.heavy then Impact.burst(self,"Honey",u.x,u.z,1.58,6,u.x-self.x,u.z-self.z) end
        elseif amount<u.hp then
            Impact.contact(self,self,u,kind=="burn")
        end
    end
end

function Arena:onSlam()
    if self.impacts then Impact.hit(self,self.x,self.z,1,"ultimate") end
end

function Arena:onShot(u,target,duration)
    if not nearby(self,u) and not nearby(self,target) then return end
    Impact.workerShot(self,u,target)
    Sound.near(self,u,u.role=="Siege" and "Mortar" or "Bolt",u.role=="Siege" and .3 or .16,.105)
end

function Arena:onImpact(u,target)
    if not nearby(self,target) then return end
    if not u.neutral then
        Impact.workerHit(self,u,target)
    end
    if u.role=="Melee" then Sound.near(self,u,"Spade",.22,.085)
    elseif u.role=="Ranged" then Sound.near(self,target,"Hit",.165,.08)
    elseif u.role=="Siege" then Sound.near(self,target,"Clout",.31,.11,true) end
end

local function feedback(s)
    if not rm.audio then return end
    if s.payoutAt and s.time>=s.payoutAt then
        cue(s,s.payoutSound,s.payoutSound=="Purse" and .52 or .46,.065)
        s.payoutAt,s.payoutSound=nil,nil
    end
    -- The swing sample peaks about 60 ms into playback. Start on the drive,
    -- so a cancelled windup is silent and the peak leads weapon contact.
    if s.pose=="attack" and s.phase>=.30 and (s.previousAttackPhase or 0)<.30 then
        cue(s,"Swing",s.heavy and .16 or .22,.12)
    end
    s.previousAttackPhase=s.pose=="attack" and s.phase or 0
    if s.pose~=s.previousPose then
        if s.pose=="cast" and (s.spell=="D" or s.spell=="F") then cue(s,s.spell,.38,0)
        elseif s.pose=="cast" and not s.action and s.spell then Sound.spell(s,s,s.spell)
        elseif s.hp<=0 then cue(s,"Down",.4,0) end
        s.previousPose=s.pose
    end
    if s.lastKills and (s.kills>s.lastKills or s.level>s.lastLevel) and
        not (s.killChain and s.time-s.killChain.at<.1) then
        cue(s,s.level>s.lastLevel and "Level" or "Reward",.33,0)
    end
    s.lastKills,s.lastLevel=s.kills,s.level
end

-- Only the shot and effects advance after the final hit. The core is a visual prop here.
local function ending(s,dt)
    local h=s.board
    local t=(h.endTime or 0)+dt
    if not h.endTime then
        Sound.stop(s)
        h.originX,h.originZ,h.distance=s.cx,s.cz,s.zoom
        h.core=s.structures[s.result=="VICTORY" and 30 or 15]
        h.core.object.active=true
    end
    local core=h.core
    local pan=clamp(t/.96,0,1)
    pan=pan*pan*(3-2*pan)
    s.cx=h.originX+(core.x-h.originX)*pan
    s.cz=h.originZ+(core.z-h.originZ)*pan
    s.zoom=h.distance+(closest-h.distance)*pan+2.8*math.sin(math.pi*pan)
    local shock=clamp((t-1.06)/.5,0,1)
    s.zoom=s.zoom+2.5*math.sin(shock*math.pi)*(1-shock)
    place(s)
    Impact.update(s,dt)
    if core.vault then Vault.ending(core,t-1.06) end
    if t>=1.06 and not h.shattered then
        h.shattered=true
        core.object.active=false
        if core.vault then Vault.flash(s,core) end
        Impact.hit(s,core.x,core.z,core.team,"ultimate")
        cue(s,"TowerFall",.65,0)
    end
    if t>=1.96 and not h.struck then
        h.struck=true
        cue(s,s.result=="VICTORY" and "Win" or "Loss",.4,0,"Music")
        Sound.say(s,s.result=="VICTORY" and "Victory" or "VoiceLoss",6)
    end
    Board.finish(s,dt)
end

-- Grade the world only. Clear it for the core shot even if we died during the siege.
local function deathGrade(s,dt)
    if not rm.scene.setDesaturation then return end
    local old=s.deathTone or 0
    local dead=s.hp<=0 and not s.result
    local value=clamp(old+(dead and dt/.32 or -dt/.45),0,1)
    if value~=old then
        s.deathTone=value
        rm.scene.setDesaturation(value*value*(3-2*value))
    end
end

function Arena:onUpdate(dt)
    if self.embedded then
        while true do
            local name,active,draft=rm.host.receive()
            if not name then break end
            if name=="playArena" then
                if active and self.board and not self.bots then Board.enter(self,nil,draft) end
                self.paused=not active
            end
        end
        if self.paused then Sound.stop(self) return end
    end
    local p=input.pointer()
    if p and p.aspect then self.aspect=p.aspect end
    if self.pickOpen then Board.pick(self,p) return end
    if self.result then
        deathGrade(self,dt)
        ending(self,dt)
        return
    end
    Techniques.describe(self)
    if self.bots then sight(self,dt) end
    local recalling=self.recall
    local consumed=controls(self,p,dt)
    Combat.step(self,dt)
    Supplies.update(self)
    if self.bots then Techniques.update(self,dt) end
    -- Apply the opening barrier after movement and displacement spells.
    -- Keep a queued path intact so it resumes when the fountain opens.
    if self.openUntil and self.time<self.openUntil then
        local dx,dz=self.x-self.spawnX,self.z-self.spawnZ
        local r=length(dx,dz)
        if r>3.85 then
            self.x,self.z=self.spawnX+dx*3.85/r,self.spawnZ+dz*3.85/r
        end
    end
    if self.recall then
        if self.flash>0 or self.hp<=0 or self.pose=="run" or self.pose=="cast" then self.recall=nil
        elseif self.time>=self.recall then
            self.x,self.z,self.cx,self.cz=self.spawnX,self.spawnZ,self.spawnX,self.spawnZ
            self.arrived=self.time
            Impact.recall(self,"arrive")
            cue(self,"RecallArrival",.28,.1)
            self.recall=nil
        else
            if self.time>=(self.nextWisp or 0) then
                Impact.recall(self,"channel")
                self.nextWisp=self.time+.17
            end
        end
    end
    if recalling and not self.recall and self.arrived~=self.time then
        self.interrupted=self.time
        Impact.recall(self,"break")
    end
    feedback(self)
    local turn=(self.facing-self.yaw+math.pi)%(2*math.pi)-math.pi
    self.yaw=self.yaw+turn*(1-math.exp(-19*dt))
    World.update(self,dt)
    local down=input.isKeyDown
    local _,wheel=input.mouseWheel()
    if self.shop and self.shop.open then wheel=0 end
    local zoom=(down("Equals") and 1 or 0)-(down("Minus") and 1 or 0)
    -- Only unusually wide windows need less than the usual maximum zoom.
    local fit=(halfMap*(rise-fovScale*run)/(fovScale*(self.aspect or 16/9))-2.5)/rise
    local limit=clamp(fit,closest,widest)
    self.target=clamp(self.target,closest,limit)
    -- Each detent changes the apparent scale by the same ratio. Use the
    -- pending distance so rapid scrolls count even during the camera ease.
    if wheel~=0 then
        self.target=self.target*(limit/closest)^(-wheel/wheelSteps)
        if self.target>limit-.00001 then self.target=limit end
        if self.target<closest+.00001 then self.target=closest end
    end
    self.target=clamp(self.target-zoom*dt*24,closest,limit)
    self.zoom=math.min(self.zoom,limit)
    self.zoom=self.zoom+(self.target-self.zoom)*(1-math.exp(-12*dt))
    local dx=(down("Right") and 1 or 0)-(down("Left") and 1 or 0)
    local dy=(down("Up") and 1 or 0)-(down("Down") and 1 or 0)
    if p and self.engaged and not consumed then dx,dy=dx+edge(p.x),dy+edge(p.y) end
    if self.locked or self.centring then
        self.cx,self.cz=self.x,self.z
    else
        local speed=dt*self.zoom*self.sensitivity/math.max(1,length(dx,dy))
        self.cx=self.cx+(right*dx-back*dy)*speed
        self.cz=self.cz-(back*dx+right*dy)*speed
    end
    place(self)
    Crew.update(self,dt)
    if self.bots then
        Fog.update(self,dt)
        Wards.draw(self)
        Jungle.update(self,dt)
        Match.update(self,dt)
        deathGrade(self,dt)
    end
    Sound.update(self,dt)
    Impact.update(self,dt)
    Hud.update(self,dt)
    if self.bots then Board.update(self,dt) end
end

return Arena

