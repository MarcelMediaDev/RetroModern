-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-14
--  File:        Projects/TNRF/Scripts/Lua/Foregate.lua
--  Description: Last Bus Home, the Worcester opening sequence.
-- =====================================================================================================================

local Film={properties={
    post="",severn="",friar="",board="",basin="",boat="",ripples="",wake="",quote="",source="",street="",est="",house="",flat="",car="",train="",head="",rain="",rainB="",van="",moon="",
    sodium0="",sodium1="",sodium2="",sodium3="",sodium4="",sodium5="",sodium6="",
    sodium7="",sodium8="",sodium9="",sodium10="",posterLight="",screen="",roomLight="",score="",veil=""
}}

-- Seconds, dolly in metres, pan and tilt in degrees. Matching tangents preserve velocity at each mark.
local rail={
    {0,326,.33,14,-14,8},
    {7,327,.46,13,-11,9},
    {14,330,1.05,7,-7,14},
    {16,330.8,1.54,5,-6,16},
    {16,-3.8,1.37,7.6,-28,11},
    {19,.22,1.96,7.22,1,8},
    {22,6.7,1.75,8.3,-38,1},
    {24,10.9,1.42,8.9,-40,6},
    {26,13.32,1.48,7.52,-13,8},
    {28,15.9,1.51,8.28,-65,19},
    {30,21.3,1.17,7.86,-83,6},
    {31.65,27.2,1.73,8.14,-62,8},
    {33.6,32.8,2.6,10.56,-24,8},
    {36,35.86,3.25,10.26,-1,3},
    {38,38.75,3.42,10.27,14,0},
    {41,43.2,2.58,8.7,37,2},
    {41,549,1.56,8.6,0,3},
    {45,549.51,2.43,5.79,-9,9},
    {50,550.22,3.25,3.57,-13,4},
    {54,551.92,3.58,3.11,15,-2},
    {54,58,1.33,9.72,-56,2},
    {56,62.43,1.25,9.38,-47,2},
    {60,67.2,1.49,11.3,-19,1},
    {63,69.25,1.49,11.05,3,1},
    {66,71.71,1.7,11.2,15,0},
    {67,73.2,1.75,11.11,16,0},
    {67,763.5,.41,7.3,-22,8},
    {71,766.6,.64,5.93,-31,10},
    {76,769.43,1.16,4.21,-19,6},
    {80,771.65,1.31,4.48,13,3},
    {80,92.2,3.26,8.61,12,1},
    {84,98.5,2.62,8.4,-49,5},
    {88,104.87,1.66,6.68,-28,2},
    {91,107.01,1.56,5.89,-5,2},
    {93,107.65,1.84,5.82,3,3},
    {96,108.87,4.9,6.9,7,26},
    {99,109.07,9.16,5.67,8,16},
    {101,108.76,10.66,2.37,5,-3},
    {102.6,108.67,10.59,.57,5,-5},
    {103.5,108.65,10.51,-.46,-24,-9},
    {104.5,108.83,10.36,-1.23,-75,-4},
    {105,108.94,10.32,-1.38,-90,0}
}
local function sample(i,j,t)
    local a,b=rail[i],rail[i+1]
    local l,r=rail[math.max(1,i-1)],rail[math.min(#rail,i+2)]
    if l[1]==a[1] then l=a end
    if r[1]==b[1] then r=b end
    local h=b[1]-a[1]
    local u=(t-a[1])/h
    local v=(b[j]-l[j])*h/(b[1]-l[1])
    local w=(r[j]-a[j])*h/(r[1]-a[1])
    return a[j]+u*((1-u)^2*v+u*((3-2*u)*(b[j]-a[j])+(u-1)*w))
end
local function ease(x)
    x=math.max(0,math.min(1,x))
    return x*x*(3-2*x)
end
function Film:onStart()
    self.time,self.mark=0,1
    self.camera=self.gameObject:getTransform()
    self.o={}
    for k,id in pairs(self.properties) do self.o[k]=assert(rm.scene.findByGuid(id),k) end
    rm.scene.setSmoothRendering(true)
    rm.scene.setRenderBudget(720)
    rm.scene.setFog(Vec3(.022,.037,.109),10,46)
    self.o.van:getTransform().position=Vec3(69,0,4.96)
    rm.audio.play(self.o.score)
end
function Film:onUpdate(dt)
    if self.finished then return end
    local t=math.min(105,self.time+dt)
    self.time=t
    local o=self.o
    local skip=rm.input.wasKeyPressed("Enter") or rm.input.wasKeyPressed("Space") or rm.input.wasGamepadPressed("South")
    if skip or t>=105 then
        local slot=rm.scene.arrival()%10
        self.finished=rm.scene.requestLoad("Scenes/Marcel.rmscene",30+slot)
        if self.finished then return end
    end
    while self.mark<#rail-1 and t>=rail[self.mark+1][1] do self.mark=self.mark+1 end
    local i=self.mark
    local x,y,z=sample(i,2,t),sample(i,3,t),sample(i,4,t)
    self.camera.position=Vec3(x,y,z)
    self.camera.rotation=Quat.fromEuler(sample(i,6,t),sample(i,5,t),.72*math.sin(t*.54))
    -- Cross the foreground pier on the same screen trajectory on both sides of the edit.
    local phase=t-16
    if t>30 then phase=t-54 end
    if t>65 then phase=t-80 end
    o.post.active=math.abs(phase)<.59
    if o.post.active then
        local yaw=math.rad(sample(i,5,t))
        local offset=-phase*3.34
        local post=o.post:getTransform()
        post.position=Vec3(x+offset*math.cos(yaw),y,z-offset*math.sin(yaw))
        post.rotation=Quat.fromEuler(sample(i,6,t),sample(i,5,t),0)
    end
    o.severn.active=t<16
    o.ripples.active=t<16
    o.friar.active=t>=41 and t<54
    o.board.active=o.friar.active
    o.basin.active=t>=67 and t<80
    o.boat.active=o.basin.active
    o.wake.active=o.basin.active
    if o.severn.active then o.ripples:getTransform().position=Vec3(330+.13*math.sin(t),.005,0) end
    if o.friar.active then
        o.board:getTransform().rotation=Quat.fromEuler(0,4*math.sin(t*1.56),0)
    end
    if o.basin.active then
        o.boat:getTransform().position=Vec3(770,.046*math.sin(t*1.6),0)
        o.wake:getTransform().position=Vec3(770+.13*math.sin(t),0,.13*math.sin(2*t))
    end
    o.car.active=t>=16 and t<38
    if o.car.active then o.car:getTransform().position=Vec3(3+t*1.49,0,5.89) end
    o.train.active=t>22 and t<33
    if o.train.active then o.train:getTransform().position=Vec3(24,6.1,5*(t-29)) end
    local head=o.head:getTransform()
    head.position=Vec3(108.376,10.648+.004*math.sin(t*3),-1.68)
    head.rotation=Quat.fromEuler(0,-9+11*math.sin(t*1.82),-3+3*math.sin(t*2.69))
    o.rain.active=t<102.34
    o.rainB.active=t<102.34
    o.rain:getTransform().position=Vec3(x+.4*math.sin(t),y+6-(t*7.72)%12,z)
    o.rainB:getTransform().position=Vec3(x-.4*math.sin(t),y+6-(t*8.3+6)%12,z)
    o.moon:setProperty("Light","intensity",1.11+2.3*(1-ease(math.abs(t-97.23)*6)))
    local cover=1-ease((t-6)/1.85)+ease((t-104.57)/.4)
    local ink=ease((t-.58)/1.26)*(1-ease((t-4.54)/1.22))
    o.quote.active=ink>0
    o.source.active=ink>0
    if ink>0 then
        o.quote:setProperty("UiText","opacity",ink)
        o.source:setProperty("UiText","opacity",ink*ease((t-1.45)/1.07))
    end
    o.veil.active=cover>0
    if cover>0 then o.veil:setProperty("UiPanel","opacity",cover) end
end
return Film
