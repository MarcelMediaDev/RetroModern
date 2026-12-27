-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-15
--  File:        Projects/TNRF/Scripts/Lua/StreetJourney.lua
--  Description: Foregate Street, shared camera and railway motion.
-- =====================================================================================================================

local Street={}
-- Time, position in metres, yaw and pitch in degrees.
local rail={
    -- Let the platform board take the right of frame before following the train.
    {0,-1.526,1.549,53.1,-4,5},
    {4,-1.427,1.66,39.6,-6,5},
    {7.5,2.11,1.69,27.13,-21,5},
    {9.78,6.502,1.716,19.523,-27,3.52},
    {11.08,7.437,1.73,17.94,-27.3,3.3},
    {12.21,7.24,1.883,17.13,-24,6.1},
    {14.65,3.89,5.492,15.37,12.5,9},
    {15.66,1.693,5.794,13.14,7.5,6},
    {17.36,-.616,3.803,8.494,1,5},
    -- Follow the soffit out to the blue cinema tower, level with the canopy.
    {19.74,-1.36,1.97,.926,-1,7},
    {22.44,-1.328,1.633,-10.38,7,7},
    {25.64,1.946,2.128,-20.274,45,13},
    {28.32,2.944,2.789,-26.14,79,7},
    {30,3.226,3.026,-28.07,92,5.4}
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

function Street.enter()
    rm.scene.setRenderBudget(1080,2048)
    rm.scene.setCinematicLighting(.88)
    rm.scene.setFog(Vec3(.015,.029,.069),15,101)
end

function Street.pose(p,t)
    local i=1
    while i<#rail-1 and t>=rail[i+1][1] do i=i+1 end
    p.train.position=Vec3(8.1*(t-14.3),-.633,.09)
    local taxiZ=-51+t*4.45
    p.taxi.position=Vec3(1.74,0,taxiZ)
    local spin=Quat.fromEuler(math.deg(taxiZ/.334)%360,0,0)
    p.taxiFL.rotation=spin
    p.taxiFR.rotation=spin
    p.taxiRL.rotation=spin
    p.taxiRR.rotation=spin
    p.bulb13.position=Vec3(1.74,.68,taxiZ+2.2)
    p.rainA.position=Vec3(.31*math.sin(t),5-(9*t)%10,0)
    p.rainB.position=Vec3(-.31*math.cos(t),5-(8.3*t+5)%10,0)
    return sample(i,2,t),sample(i,3,t),sample(i,4,t),sample(i,5,t),sample(i,6,t),taxiZ
end
return Street
