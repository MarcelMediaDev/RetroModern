-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Presenter.lua
--  Description: Stage the wheel throw, bonus entrances and prop gestures against the shared show clock.
-- =====================================================================================================================

local ids = require("PresenterRefs")
local fingers = require("PinkHands")
local Payday = require("Payday")
local Spin = require("Spin")
local Vault = require("Vault")
local PinkSlip = require("PinkSlip")
local BlastOff = require("BlastOff")
local Reels = require("Reels")
local Presenter = {}
local sin,cos,pi,deg,rad = math.sin,math.cos,math.pi,math.deg,math.rad
local min,max,sqrt,atan,abs = math.min,math.max,math.sqrt,math.atan,math.abs
-- Live preflight loads modules before the transform bindings are available.
local function turn(x,y,z)
    return Quat.fromEuler(x,y,z)
end

local function fade(t)
    t=max(0,min(1,t))
    return t*t*(3-2*t)
end

local function beat(t,a,b,c,d)
    return fade((t-a)/(b-a)) - fade((t-c)/(d-c))
end

local function mix(a,b,u)
    return a+(b-a)*u
end

function Presenter.bind()
    local r = {objects={},lead={},hands={}}
    for key,id in pairs(ids) do
        local object = assert(rm.scene.findByGuid(id),"Missing presenter part "..key)
        r.objects[key] = object
        r[key] = object:getTransform()
    end
    for i=1,14 do r.lead[i] = r["Lead"..i] end
    for i,id in ipairs(fingers) do
        local obj=assert(rm.scene.findByGuid(id),"Missing pearl grip "..i)
        r.hands[i]={object=obj,transform=obj:getTransform()}
        obj.active=false
    end
    r.objects.MasterMark.active, r.objects.FloorMark.active = false,false
    return r
end

-- Touchdowns are in studio space (seconds, X, Z, heading, swing time).
-- The half steps at the dock and on the turn home let her change facing
-- without twisting a loaded leg or crossing her shoes.
local right = {
    {0,-1.643,.495,12},
    {1.24,-1.789,.507,-61,.34},
    {2.03,-2.258,.753,-67,.34},
    {2.82,-2.772,1.024,-68,.34},
    {3.43,-3.005,1.116,-59,.19},
    {4.32,-2.632,1.045,-30,.30},
    {8.56,-3.005,1.116,-59,.31},
    {9.95,-2.641,1.272,94,.34},
    {10.77,-2.141,1.013,108,.35},
    {11.54,-1.725,.747,75,.31},
    {12.17,-1.643,.495,12,.19}
}
local left = {
    {0,-1.457,.425,28},
    {1.63,-1.907,.769,-54,.34},
    {2.43,-2.423,1.048,-55,.34},
    {3.19,-2.870,1.285,-42,.31},
    {3.98,-2.625,1.247,-16,.29},
    {4.66,-2.466,1.139,-16,.29},
    {8.21,-2.625,1.247,-16,.27},
    {8.88,-2.870,1.285,-42,.27},
    {9.57,-2.740,1.126,42,.34},
    {10.36,-2.466,.946,121,.35},
    {11.17,-1.943,.702,119,.34},
    {11.93,-1.457,.425,28,.34}
}

-- A continuous pelvis path through double support. These are weight-bearing
-- marks, so the torso travels while the next leg is still swinging through.
-- The tangent at each pause is zero. Heading is unwrapped through the turn.
local path = {
    {.70,-1.550,.460,20},
    {1.24,-1.667,.499,-25},
    {1.63,-1.876,.635,-56},
    {2.03,-2.097,.771,-65},
    {2.43,-2.354,.904,-59},
    {2.82,-2.596,1.047,-65},
    {3.19,-2.835,1.159,-56},
    {3.48,-2.9375,1.2005,-51,true},
    {3.63,-2.9375,1.2005,-51,true},
    {3.98,-2.819,1.179,-36},
    {4.32,-2.628,1.148,-25},
    {4.67,-2.549,1.092,-23,true},
    {7.88,-2.549,1.092,-23,true},
    {8.21,-2.628,1.148,-25},
    {8.56,-2.819,1.179,-36},
    {8.90,-2.9375,1.2005,-51,true},
    {9.08,-2.9375,1.2005,-51,true},
    {9.57,-2.866,1.147,12},
    {9.95,-2.664,1.188,84},
    {10.36,-2.537,1.103,118},
    {10.77,-2.293,.981,112},
    {11.17,-2.051,.850,120},
    {11.54,-1.821,.719,95},
    {11.93,-1.583,.584,41},
    {12.19,-1.550,.460,20}
}
-- The two cuts omit the middle of each aisle walk. Enter the Vault lens
-- mid-stride. Each touchdown includes the pelvis heading on double support.
local vaultRight={{3.05,-2.198,-1.31,-185}}
local vaultLeft={{3.42,-2.382,-1.67,-173}}
local vaultPath={{3.42,-2.29,-1.49,-179}}
local wheelRight={{25.77,-3.04,1.442,108}}
local wheelLeft={{26.08,-2.84,1.143,118}}
local wheelPath={{25.77,-3.16,1.412,114},{26.08,-2.94,1.2925,114}}
do
    local rFeet,lFeet,route=vaultRight,vaultLeft,vaultPath
    local function step(shoe,t,x,z,yaw,span,facing)
        shoe[#shoe+1]={t,x,z,yaw,span}
        local r,l=rFeet[#rFeet],lFeet[#lFeet]
        route[#route+1]={t,(r[2]+l[2])/2,(r[3]+l[3])/2,facing}
    end
    step(vaultRight,3.79,-2.200,-2.03,-184,.32,-181)
    step(vaultLeft,4.16,-2.393,-2.39,-173,.32,-180)
    step(vaultRight,4.53,-2.178,-2.744,-185,.32,-182)
    step(vaultLeft,4.90,-2.398,-3.040,-175,.32,-183)
    step(vaultRight,5.27,-2.177,-3.209,-237,.31,-199)
    step(vaultLeft,5.64,-2.236,-3.448,-272,.31,-253)
    step(vaultRight,6.01,-2.410,-3.246,-322,.31,-301)
    step(vaultLeft,6.32,-2.270,-3.414,-305,.22,-314)
    vaultPath[#vaultPath][5]=true
    vaultPath[#vaultPath+1]={22.18,-2.34,-3.33,-314,true}
    step(vaultRight,22.69,-2.405,-3.115,-359,.34,-337)
    step(vaultLeft,23.10,-2.179,-2.841,-350,.35,-353)
    step(vaultRight,23.51,-2.361,-2.50,-366,.35,-359)
    step(vaultLeft,23.92,-2.184,-2.128,-351,.35,-359)
    step(vaultRight,24.33,-2.327,-1.766,-363,.35,-357)

    -- The wide shot starts mid-step just past the Payday mark. Enter at
    -- walking speed, then take a short closing step onto the wheel marks.
    rFeet,lFeet,route=wheelRight,wheelLeft,wheelPath
    step(wheelRight,26.41,-2.646,1.276,108,.30,113)
    step(wheelLeft,26.76,-2.466,.946,121,.30,118)
    step(wheelRight,27.12,-2.141,1.013,108,.31,112)
    step(wheelLeft,27.47,-1.943,.702,119,.30,120)
    step(wheelRight,27.80,-1.725,.747,75,.29,95)
    step(wheelLeft,28.16,-1.457,.425,28,.30,41)
    step(wheelRight,28.40,-1.643,.495,12,.19,20)
end

-- Walk the entire launch route in studio metres. Each row places the
-- next heel either side of a centre mark. The pelvis passes through the
-- midpoint of the two shoes on each transfer of weight.
local crossing=BlastOff.travel
local launchPath={{.51,-1.55,.46,20,true}}
local launchRight,launchLeft={right[1]},{left[1]}
local rearStart=PinkSlip.returnToWheel
local rearPath,rearRight,rearLeft={},{},{{rearStart-1.49,.672,-1.068,270}}
do
    local route,rFeet,lFeet=launchPath,launchRight,launchLeft
    local side=1
    local function step(t,x,z,yaw,span,sill)
        local feet=side==1 and lFeet or rFeet
        local a=rad(yaw)
        feet[#feet+1]={t,x+.093*side*cos(a),z-.093*side*sin(a),yaw+6*side,span or .307,sill}
        local r,l=rFeet[#rFeet],lFeet[#lFeet]
        route[#route+1]={t,.5*(r[2]+l[2]),.5*(r[3]+l[3]),.5*(r[4]+l[4])}
        side=-side
    end
    local function finish()
        -- Keep the last contact and hip facing exactly on the next spin's mark.
        rFeet[#rFeet][2],rFeet[#rFeet][3],rFeet[#rFeet][4]=-1.643,.495,372
        lFeet[#lFeet][2],lFeet[#lFeet][3],lFeet[#lFeet][4]=-1.457,.425,388
        local last=route[#route]
        last[2],last[3],last[5]=-1.55,.46,true
    end
    step(.89,-1.325,.768,46)
    step(1.24,-1.040,.992,59)
    step(1.59,-.704,1.150,71)
    step(1.94,-.356,1.245,77)
    step(2.29,.002,1.337,77)
    step(2.64,.357,1.422,78)
    step(2.99,.717,1.489,81)
    step(3.34,1.078,1.551,81)
    step(3.69,1.440,1.611,84)
    step(4.04,1.800,1.646,87)
    step(4.39,2.164,1.665,88)
    step(4.74,2.464,1.670,90)
    step(5.09,2.832,1.670,90,.307,.007)
    step(5.44,3.225,1.662,91)
    -- Sixteen contacts maintain the lead foot for the turn at either end.
    -- Drift slightly towards the view, then come back to the centre line.
    local function bridge(t,x,direction)
        for i=1,16 do
            local u=i/16
            local sideStep=.058*sin(pi*u)^2
            local yaw=(direction==1 and 90 or 270)-1.75*sin(2*pi*u)
            step(t+crossing*u,x+direction*6*u,1.67+direction*sideStep,yaw,.295)
        end
    end
    bridge(5.44,3.225,1)
    step(crossing+5.79,9.603,1.613,103)
    step(crossing+6.14,9.915,1.449,119)
    step(crossing+6.49,10.215,1.246,124)
    step(crossing+6.84,10.530,1.065,115)
    step(crossing+7.19,10.870,.951,104)
    step(crossing+7.54,11.209,.899,98)
    step(crossing+7.89,11.509,.887,104)
    -- Two short steps turn away from the podium, then back towards the lens.
    step(crossing+8.24,11.704,.878,144)
    step(crossing+8.59,11.749,.977,217)
    step(crossing+8.94,11.760,.935,266)
    step(crossing+9.23,11.760,.935,266,.23)
    launchPath[#launchPath][5]=true
    local e=BlastOff.exit
    launchPath[#launchPath+1]={e,11.76,.935,266,true}
    step(e+.36,11.432,.910,266)
    step(e+.71,11.086,.904,271)
    step(e+1.06,10.740,.960,285)
    step(e+1.41,10.424,1.116,300)
    step(e+1.76,10.124,1.315,304)
    step(e+2.11,9.829,1.504,295)
    step(e+2.46,9.493,1.628,282)
    step(e+2.81,9.21,1.667,271)
    bridge(e+2.81,9.21,-1)
    e=e+crossing
    step(e+3.16,2.813,1.666,269,.307,.007)
    -- Walk downstage of the wheel as the camera swings back to the main
    -- mark. Round off the turn in three shorter steps.
    step(e+3.51,2.429,1.650,267)
    step(e+3.90,2.090,1.590,258,.344)
    step(e+4.29,1.758,1.502,255,.344)
    step(e+4.68,1.435,1.423,256,.344)
    step(e+5.07,1.111,1.347,257,.344)
    step(e+5.46,.788,1.276,259,.344)
    step(e+5.85,.465,1.213,260,.344)
    step(e+6.24,.142,1.156,260,.344)
    step(e+6.63,-.182,1.096,259,.344)
    step(e+7.02,-.504,1.028,257,.344)
    step(e+7.41,-.819,.943,252,.344)
    step(e+7.80,-1.117,.825,244,.344)
    step(e+8.19,-1.379,.672,241,.344)
    step(e+8.58,-1.616,.543,250,.344)
    step(e+8.97,-1.735,.513,278,.344)
    step(e+9.36,-1.718,.382,325,.344)
    step(e+9.75,-1.606,.438,362,.344)
    step(e+10.10,-1.55,.46,380)
    step(e+10.40,-1.55,.46,380,.23)
    finish()

    -- Pink Slip alone emerges from the aisle behind the rim. Keep
    -- pre-roll for the supporting ankle and the hip curve at the cut.
    route,rFeet,lFeet=rearPath,rearRight,rearLeft
    side=-1
    step(rearStart-1.14,.325,-1.09,268)
    step(rearStart-.79,-.026,-1.095,271)
    step(rearStart-.44,-.376,-1.090,272)
    step(rearStart-.09,-.720,-1.067,276)
    step(rearStart+.26,-1.057,-.992,289)
    step(rearStart+.61,-1.343,-.857,303)
    step(rearStart+.96,-1.568,-.621,326)
    step(rearStart+1.31,-1.691,-.330,348)
    step(rearStart+1.66,-1.720,-.016,362)
    step(rearStart+2.01,-1.656,.268,374)
    step(rearStart+2.36,-1.55,.46,380)
    step(rearStart+2.65,-1.55,.46,380,.23)
    finish()
end

-- The Pink Slip stair runs along the aisle, then the deck follows the
-- cabinet's heading. Author the treads against Art/studio_access.py, and
-- bake each possible crossing once so a reload can resume on any foot.
local stairs={}
local rise,run,deck=.162,.285,.972
local azimuth=-37.7
local pc,ps=cos(rad(azimuth)),sin(rad(azimuth))
for chute=1,13 do
    local right={{3.68,-.033,-1.97,174}}
    local left={{3.30,-.211,-1.65,186}}
    local path={{3.68,-.122,-1.81,180}}
    local function step(shoe,t,x,z,yaw,span,height,heading)
        shoe[#shoe+1]={t,x,z,yaw,span,height}
        local r,l=right[#right],left[#left]
        path[#path+1]={t,(r[2]+l[2])/2,(r[3]+l[3])/2,heading}
    end
    step(left,4.06,-.211,-2.30,186,.32,0,180)
    step(right,4.44,-.033,-2.63,174,.32,0,180)
    step(left,4.82,-.211,-2.94,186,.32,0,180)
    step(right,5.20,-.033,-3.23,174,.32,0,180)
    step(left,5.56,-.211,-3.49,186,.32,0,180)
    for i=1,6 do
        local lead=i%2==1
        step(lead and right or left,5.56+.42*i,(lead and -.033 or -.211)-.081*fade((i-3)/2),
             -5.212+(6-i)*run,lead and 176 or 184,.38,i*rise,180)
    end
    step(right,8.50,-.043,-5.407,127,.38,deck,155)
    step(left,8.83,.124,-5.671,93,.29,deck,102)
    step(right,9.14,.351,-5.433,83,.27,deck,88)
    step(left,9.47,.607,-5.671,91,.28,deck,83)
    local offset=(chute-7)*.13-.008
    local x,z=1.22+pc*offset-ps*.593,-4.54-ps*offset-pc*.593
    local count=2+2*min(2,math.floor((chute+2)/5))
    for i=1,count-1 do
        local u=i/count
        local sign=i%2==1 and -1 or 1
        local heading=i==count-1 and 16 or 90+azimuth
        local a=rad(heading)
        step(sign==-1 and right or left,9.47+i*.33,
             mix(.790,x,u)+sign*.105*cos(a),mix(-5.632,z,u)-sign*.105*sin(a)+(count==2 and .062 or 0),
             heading+sign*5,.29,deck,i==count-1 and 34 or 90+azimuth)
    end
    local mark=9.47+count*.33
    step(left,mark,x+pc*.095,z-ps*.095,azimuth+8,.29,deck,-12)
    step(right,mark+.30,x-pc*.095,z+ps*.095,azimuth-8,.25,deck,azimuth)
    path[#path][5]=true
    path[#path+1]={PinkSlip.leave+.1,x,z,azimuth,true}
    stairs[chute]={left=left,right=right,path=path,mark=mark+.30}
end

-- Use the shoes themselves. Some hip marks are pauses, and the support
-- poses before a camera cut belong to the unseen part of the walk.
function Presenter.footfall(p,before)
    local now=p.elapsed
    local rFeet,lFeet=right,left
    if p.kind=="blast" then
        rFeet,lFeet=launchRight,launchLeft
    elseif p.kind=="pink" then
        if now>=rearStart then
            rFeet,lFeet,before=rearRight,rearLeft,max(before,rearStart)
        elseif now>=PinkSlip.enter then
            local route=stairs[p.chute]
            rFeet,lFeet,before=route.right,route.left,max(before,PinkSlip.enter)
        else return end
    elseif p.kind=="vault" then
        if now>=Vault.returnToWheel then
            rFeet,lFeet,before=wheelRight,wheelLeft,max(before,Vault.returnToWheel)
        elseif now>=Vault.enter then
            rFeet,lFeet,before=vaultRight,vaultLeft,max(before,Vault.enter)
        else return end
    end
    -- Keep just the newest audible contact across a long frame.
    local mark,index=max(before,now-.25)
    for side=0,1 do
        local feet=side==0 and lFeet or rFeet
        for i=#feet,2,-1 do
            local t=feet[i][1]
            if t<=mark then break end
            if t<=now then
                mark,index=t,2*i-2+side
                break
            end
        end
    end
    if index then
        local start=mark<BlastOff.exit and 5.44 or BlastOff.exit+2.81
        return index,p.kind=="blast" and mark>start and mark<=start+crossing
    end
end

local function slope(path,i,k)
    local a,b=path[i-1],path[i+1]
    if not a or not b or path[i][5] then return 0 end
    return (b[k]-a[k])/(b[1]-a[1])
end
local function track(path,i,k,dt,u)
    local a,b=path[i-1],path[i]
    return mix(a[k],b[k],fade(u))+dt*u*(1-u)*((1-u)*slope(path,i-1,k)-u*slope(path,i,k))
end
local function hips(path,t)
    if t<=path[1][1] then return -1.55,.46,20 end
    if t>=path[#path][1] then return -1.55,.46,path[#path][4] end
    for i=2,#path do
        if t<=path[i][1] then
            local dt=path[i][1]-path[i-1][1]
            local u=1-(path[i][1]-t)/dt
            return track(path,i,2,dt,u),track(path,i,3,dt,u),track(path,i,4,dt,u)
        end
    end
end

local function shoe(steps,t,side)
    local prev=steps[1]
    for i=2,#steps do
        local goal=steps[i]
        local span=goal[5]
        local start=goal[1]-span
        if t<start-.115 then break end
        if t<goal[1]+.095 then
            local f=min(1,max(0,(t-start)/span))
            local u=fade(f)
            local yaw=mix(prev[4],goal[4],u)
            local dx,dz=goal[2]-prev[2],goal[3]-prev[3]
            local stride=min(1,sqrt(dx*dx+dz*dz)/.48)
            local swing=sin(pi*f)^2
            local arc=side*.028*swing
            if goal[6]==deck and goal[4]==93 then arc=arc+.047*swing end
            if goal[6]==deck and goal[4]==azimuth+8 then arc=arc+.061*swing end
            local h0,h1=prev[6] or 0,goal[6] or 0
            local climb=h1-h0>=rise-.001
            if climb then
                -- Lift clear of the first nosing before passing the planted
                -- foot. The second riser clears before the heel comes down.
                u=fade((f-.25)/.71)
            end
            local x,z=mix(prev[2],goal[2],u),mix(prev[3],goal[3],u)
            local a=rad(yaw)
            -- Roll a planted shoe about its toe before it leaves the floor,
            -- then land on the heel. Offset the ankle around that fixed pivot.
            local toe=fade((t-start+.115)/.155)-fade((f-.16)/.55)
            local heel=fade((f-.61)/.36)-fade((t-goal[1])/.095)
            local pitch=stride*(16*toe-9*heel)
            local p=rad(pitch)
            local pivot=pitch>0 and .145 or -.060
            local forward=.112*sin(p)+pivot*(1-cos(p))
            local lift=pivot*sin(p)-.112*(1-cos(p))+(.025+.026*stride)*swing
            if climb then
                lift=lift+h0+(h1-h0)*fade(f/(h1-h0>rise+.001 and .68 or .51))
            else
                lift=lift+mix(h0,h1,u)
            end
            local support=sin(pi*min(1,max(0,(t-start+.10)/(span+.18))))^2
            return x+sin(a)*forward+cos(a)*arc,z+cos(a)*forward-sin(a)*arc,
                   yaw,lift,pitch,support
        end
        prev=goal
    end
    return prev[2],prev[3],prev[4],prev[6] or 0,0,0
end

-- Grounded two-link solve. Roll the entire knee plane through the lateral
-- ankle offset before pitching the femur. The shoe keeps its own facing.
local function leg(r,thigh,shin,foot,side,x,z,yaw,lift,pitch,facing)
    -- Let the knee lead a turn rather than whipping sideways with the shoe.
    local axis=turn(0,mix(facing,yaw-6*side,.45),0)
    local d=axis:inverse()*(Vec3(x,.118+lift,z)-thigh:worldPosition())
    local length=max(.025,min(.786,sqrt(d.x*d.x+d.y*d.y+d.z*d.z)))
    local knee=math.acos(min(1,max(-1,(length*length-.405^2-.381^2)/(2*.405*.381))))
    local roll=atan(d.x,-d.y)
    local high=atan(-d.z,sqrt(d.x*d.x+d.y*d.y))
    local hip=high-atan(.381*sin(knee),.405+.381*cos(knee))
    local a=axis*turn(deg(hip),0,deg(roll))
    thigh.rotation=r.Base.rotation:inverse()*a
    shin.rotation=turn(deg(knee),0,0)
    foot.rotation=(a*shin.rotation):inverse()*turn(pitch,yaw,0)
end

-- Soften the change of supporting leg without ever exceeding either leg's reach.
local function lower(a,b)
    local overlap=max(0,.014-abs(a-b))
    return min(a,b)-overlap*overlap/.056
end

-- Blend onto and off the flight over the transfer of weight. Smoothing
-- just the two ends preserves the exact rise per stride between contacts.
local function ascend(t)
    if t<=-.11 then return 0 end
    if t>=.11 then return t end
    return (t+.11)^2/.44
end

local function stance(r,t,load,pull,vault,pink,launch)
    local route,rFeet,lFeet=path,right,left
    if launch==rearPath then
        route,rFeet,lFeet=rearPath,rearRight,rearLeft
    elseif launch then
        route,rFeet,lFeet=launchPath,launchRight,launchLeft
    elseif pink then
        route,rFeet,lFeet=pink.path,pink.right,pink.left
    elseif vault then
        if t>=Vault.returnToWheel then
            route,rFeet,lFeet=wheelPath,wheelRight,wheelLeft
        elseif t>=Vault.enter then
            route,rFeet,lFeet=vaultPath,vaultRight,vaultLeft
        else
            t=0
        end
    end
    local rx,rz,ry,rh,rp,rf=shoe(rFeet,t,-1)
    local lx,lz,ly,lh,lp,lf=shoe(lFeet,t,1)
    local x,z,yaw=hips(route,t)
    local hem,heel=0,0
    if pink then
        local lean=beat(t,PinkSlip.release-1.18,PinkSlip.release-.26,PinkSlip.release+.18,PinkSlip.release+1.05)
        local pitch=rad(26*lean)
        local forward=.112*sin(pitch)+.161*(1-cos(pitch))
        heel=.161*sin(pitch)-.112*(1-cos(pitch))
        rx,rz=rx+forward*sin(rad(ry)),rz+forward*cos(rad(ry))
        lx,lz=lx+forward*sin(rad(ly)),lz+forward*cos(rad(ly))
        rp,lp,rh,lh=rp+26*lean,lp+26*lean,rh+heel,lh+heel
        x,z=x+ps*.092*lean,z+pc*.092*lean
        local flutter=cos(2*pi*(t-5.897)/.42)
        hem=-(19+1.75*flutter)*beat(t,5.46,5.89,8.15,8.59)+9*lean
        hem=hem+4*beat(t,9.61,9.90,10.16,10.50)
    end
    local step=beat(pull,-1.02,-.68,1.00,1.36)
    if step>0 then
        lx,lz,ly=lx+.070*step,lz-.044*step,ly+17*step
        lf=4*step*(1-step)
        lh,lp=.032*lf,5*lf
        x,z=x+.035*step,z-.022*step
    end
    local weight=rf-lf
    local a=rad(yaw)
    local ca,sa=cos(a),sin(a)
    x=x+.031*ca*weight+.037*load
    z=z-.031*sa*weight-.020*load
    local dr=(rx-x+.088*ca)^2+(rz-z-.088*sa)^2
    local dl=(lx-x-.088*ca)^2+(lz-z+.088*sa)^2
    local reachR=sqrt(max(.25,.786^2-dr))+rh
    local reachL=sqrt(max(.25,.786^2-dl))+lh
    local walking=route==rearPath and 1-fade((t-rearStart-2)/.64)
                  or launch and (beat(t,.54,1.13,crossing+8.79,crossing+9.23)+beat(t,BlastOff.exit,BlastOff.exit+.54,
                                 BlastOff.exit+crossing+9.75,BlastOff.exit+crossing+10.40))
                  or pink and 1-fade((t-pink.mark+.47)/.47)
                  or route==vaultPath and (1-beat(t,4.96,5.89,22.22,23.16))
                  or route==wheelPath and (1-fade((t-27.87)/.49))
                  or beat(t,.78,1.38,2.84,3.42)+beat(t,9.12,9.96,11.64,12.18)
    local bob=((pink or launch) and weight*weight or abs(weight))*walking
    local ground=pink and rise*(ascend(t-5.98)-ascend(t-8.50))/.42+heel or 0
    local y=lower(lower(reachR,reachL),ground+.784-.015*walking+.018*bob)-.782-.032*load
    r.Base.position=Vec3(x,y,z)
    r.Base.rotation=turn(0,yaw,0)
    if hem~=0 or r.hem~=false then
        -- Tip the skirt from its fixed hip line, keeping the socket and
        -- the two legs in the same place through the climb.
        r.Base.rotation=r.Base.rotation*turn(hem,0,0)
        local hip=Vec3(0,.898,0)
        r.Base.position=Vec3(x,y+.898,z)-r.Base.rotation*hip
        r.Jacket.position=hip+turn(-hem,0,0)*Vec3(0,.073,0)
    end
    r.hem=hem~=0
    -- Never drag a patch of porcelain across the blue mat. The two booth
    -- contacts sample the inlay at their own marks. Keep the wheel contact
    -- tight to the toes, clear of the brass and emerald arc behind the heels.
    local booth=abs(x+2.549)<.055 and abs(z-1.092)<.05
    local dock=abs(x+2.9375)<.060 and abs(z-1.2005)<.07
    local floor=x> -2.18 and x<=3.04
    if pink then
        floor=t<5.92
    elseif route==vaultPath then
        local d=((x+.03)/2.05)^2+((z+.65)/1.33)^2
        floor=d>1.15
    end
    if booth~=r.booth then r.objects.FloorMark.active,r.booth=booth,booth end
    if dock~=r.atDock then r.objects.MasterMark.active,r.atDock=dock,dock end
    if floor~=r.floor then r.objects.Shadow.active,r.floor=floor,floor end
    if floor then
        -- Follow the contact foot down the aisle. The original wheel
        -- shadow stays narrow to avoid crossing the near brass inlay.
        local aisle=(route==vaultPath or pink) and 1 or launch and walking or 0
        local support=.5+.5*weight
        local mx=mix(x-.012,mix(rx,lx,support)+.045*sa,aisle)
        local mz=mix(z+.083,mix(rz,lz,support)+.045*ca,aisle)
        r.Shadow.position=Vec3(mx,.004,mz)
        r.Shadow.scale=Vec3(.52+.19*aisle,1,.24+.43*aisle)
        r.Shadow.rotation=r.Base.rotation
    end
    -- On both Payday pivots, lead the turn with the knee to keep the
    -- thigh inside the skirt while the loaded heel stays on its mark.
    local pivot=route==path and 18*(beat(t,3.8,4,4.14,4.33)+beat(t,9.38,9.61,9.74,9.96)) or 0
    leg(r,r.ThighR,r.ShinR,r.FootR,-1,rx,rz,ry,rh,rp,yaw+pivot)
    leg(r,r.ThighL,r.ShinL,r.FootL,1,lx,lz,ly,lh,lp,yaw)
    -- Arm and shoulder rotation oppose the leading leg, rather than
    -- changing direction abruptly on the frame a shoe touches down.
    local stride=walking*((lx-rx)*sa+(lz-rz)*ca)/.30
    return stride,yaw,weight,walking,hem
end

-- Solve an elbow out from the torso and behind the reach. The attached props
-- inherit the wrist's world orientation independently of the forearm.
local function arm(r,sign,x,y,z,orientation,extend)
    local upper,lower
    if sign==1 then upper,lower=r.UpperL,r.LowerL else upper,lower=r.UpperR,r.LowerR end
    local d=r.chest:inverse()*(Vec3(x,y,z)-upper:worldPosition())
    local norm=max(.0001,sqrt(d.x*d.x+d.y*d.y+d.z*d.z))
    local u,v,w=d.x/norm,d.y/norm,d.z/norm
    local px,py,pz=.6*sign,-.92,-.72
    -- Guide the elbow to the side of the shoulder through the entire
    -- extension. A vertical guide flips over when the wrist passes it.
    if extend then px,py,pz=.60+.31*extend,-.92+1.34*extend,-.72+.42*extend end
    local dot=px*u+py*v+pz*w
    px,py,pz=px-dot*u,py-dot*v,pz-dot*w
    local c=min(.5349,max(.03,norm))
    local a=(.282^2-.253^2+c*c)/(2*c)
    local b=sqrt(max(0,.282^2-a*a)/max(.000001,px*px+py*py+pz*pz))
    local ex,ey,ez=a*u+b*px,a*v+b*py,a*w+b*pz
    local q=turn(deg(atan(-ez,sqrt(ex*ex+ey*ey))),0,deg(atan(ex,-ey)))
    local localHand=q:inverse()*Vec3(c*u-ex,c*v-ey,c*w-ez)
    upper.rotation=q*turn(0,deg(atan(localHand.x,localHand.z)),0)
    lower.rotation=turn(-deg(atan(sqrt(localHand.x^2+localHand.z^2),-localHand.y)),0,0)
    return (r.chest*upper.rotation*lower.rotation):inverse()*orientation
end

-- Pose a wrist in shoulder-local coordinates or blend into a studio contact.
local function wrist(r,sign,x,y,z,q,blend,tx,ty,tz,clearance,extend)
    local shoulder=sign==1 and r.UpperL or r.UpperR
    local pos=shoulder:worldPosition()
    local d=r.chest*Vec3(x,y,z)
    x,y,z=pos.x+d.x,pos.y+d.y,pos.z+d.z
    if blend then
        x,y,z=mix(x,tx,blend),mix(y,ty,blend)+(clearance or 0),mix(z,tz,blend)
    end
    return arm(r,sign,x,y,z,q,extend)
end

-- Bring the wrists to opposite sides of the same microphone. Both grips place
-- its shaft on the centreline in the handoff pose.
local function mic(r,sign,lift,pass,breath)
    local u=mix(.068+.037*lift,.1036,pass)
    local x,y,z=-u*sign,-.162+.113*lift*(1-pass)+breath,.233-.026*lift
    -- The microphone stays upright in the chest frame through the turn.
    return wrist(r,sign,x,y,z,r.chest*turn(-90-17*lift*(1-pass),-sign*(38+20*pass),0))
end

-- Let the wrist follow the elbow on release rather than bending backwards
-- as the hand clears the rim. Preserve the twist around the forearm.
local function soften(q,limit)
    local v=q*Vec3(0,-1,0)
    local tilt=deg(atan(sqrt(v.x*v.x+v.z*v.z),-v.y))
    if tilt<=limit then return q end
    local yaw=deg(atan(v.x,v.z))
    return turn(tilt-limit,yaw,0)*turn(0,-yaw,0)*q
end

-- Carry the same arm swing through the first and last frames of a reach.
local function restingHand(sign,swing)
    return -.466+.016*abs(swing), .049-.117*sign*swing
end

local function free(r,sign,pass,swing,welcome,point,breath,clearance)
    local high=welcome+point
    local y,z=restingHand(sign,swing)
    y,z=y+.116*point+.202*welcome,z+.20*welcome+.101*point
    local rot=wrist(r,sign,sign*mix(.131+(clearance or 0)+.152*point+.134*welcome,-.1036,pass),
                    mix(y,-.162+breath,pass),mix(z,.233,pass),
                    turn(mix(-9-52*high,-90,pass),r.yaw-sign*58*pass,sign*mix(14+23*high,0,pass)))
    if sign==1 then r.Free.rotation=rot else r.FreeR.rotation=rot end
end

-- Track one real pin on the upper-left quarter from the catch to release.
-- The wrist is offset by the distance from the rig pivot to the curled palm.
-- After release follow the tangent briefly and peel forward off the peg row.
local function throw(r,spin,pull)
    local angle=spin.running and spin.angle-spin.base*Spin.pitch or 0
    local phi=1.5*Spin.pitch+max(Spin.gripAngle,angle)
    local roll=90+deg(phi)
    local reach=fade((pull+1.05)/.77)
    local age=max(0,pull-Spin.gripTime)
    local recover=fade((age-.12)/.60)
    local weight=reach*(1-recover)
    local follow=1-(1-min(1,age/.18))^2
    local x=-1.158*cos(phi)-.103*sin(rad(roll))-.070*follow
    local y=1.385+1.158*sin(phi)+.103*cos(rad(roll))-.208*follow
    local z=.070+.208*fade(age/.14)+.104*4*reach*(1-reach)
    local q=turn(-9*(1-weight),r.yaw*(1-weight),mix(14,roll-30*follow,weight))
    local rot=wrist(r,1,.131,-.466,.049,q,weight,x,y,z)
    r.Grip.rotation,r.Free.rotation=rot,soften(rot,44)
    return reach==1 and pull<=Spin.gripTime
end

-- The remote rests on the socket, facing up. Until the palm arrives, including
-- on spectator rounds, the same cable runs from the cabinet to the docked unit.
local dockX,dockY,dockZ=-3.342,1.006,.973
local function tether(r,t,held)
    if not held and r.docked then return end
    r.docked=not held
    local jack=r.Jack:worldPosition()
    local x,y,z=-3.470,.936,1.083
    local ax,ay,az=x,y,z
    local ex,ey,ez=dockX-.200,dockY,dockZ+.021
    if held then ex,ey,ez=jack.x,jack.y,jack.z end
    local dx,dy,dz=ex-x,ey-y,ez-z
    local sag=.34-.093*min(1,dy/.61)
    for i,node in ipairs(r.lead) do
        local u=i/14
        local arc=4*u*(1-u)
        local a=ax+u*dx
        local b=ay+u*dy-sag*arc
        local bend=sin(pi*u)^2
        local c=az+u*dz+(.075+.010*min(1,abs(dy))*sin(5*t+u))*bend+.147*arc^.40+.085*arc^.19*u
        local h=sqrt((a-x)^2+(c-z)^2)
        node.position=Vec3(x,y,z)
        node.rotation=turn(0,deg(atan(a-x,c-z)),0)*turn(deg(atan(h,b-y)),0,0)
        node.scale=Vec3(1,sqrt(h*h+(b-y)^2),1)
        x,y,z=a,b,c
    end
end

local function remote(r,b,swing)
    local t=b-Payday.press
    local present=beat(t,-1.53,-.58,.18,.91)
    local press=beat(t,-.18,0,.12,.35)
    local take=beat(b,3.01,3.45,3.58,4.11)+beat(b,8.47,8.96,9.10,9.52)
    local hold=beat(b,3.58,4.11,8.47,8.96)
    local grab=take+hold
    local h=hold*present
    local y,z=restingHand(-1,swing*(1-hold))
    local rot=wrist(r,-1,-.131-.031*h,y+.182*hold+.199*h-.035*press,
                    z+.255*hold+.049*h,turn(mix(-9,-90,grab)+38*h+5*press,
                    mix(r.yaw,-90,grab)+hold*(58+19*h),-14*(1-grab)),
                    take,dockX,dockY,dockZ,.135*4*take*(1-take))
    r.Remote.rotation,r.FreeR.rotation=soften(rot,45),rot
    r.Switch.position=Vec3(0,0,-.013*press)
    r.Thumb.position=Vec3(0,0,.006-.019*press)
end

-- Keep the free palm just outside the pick area. Once the locks close she
-- follows the chosen row with her eyes, then opens her hand towards its cell.
local function vaultPose(r,p,t,swing,yaw,weight,breath,watch,walking,lens,b)
    local entry=beat(b,Vault.returnToWheel,26.64,27.87,28.32)
    local exit=beat(b,21.77,22.48,22.90,23.50)
    local mark=beat(b,5.45,6.32,21.78,22.67)
    local fan=beat(b,5.90,6.79,8.19,8.77)
    local shuffle=beat(b,8.28,8.93,9.54,10.12)
    local invite=beat(b,9.75,10.36,11.44,12.15)+.67*beat(b,15.67,16.23,17.13,17.83)
    local check=beat(b,12.05,13.09,14.00,14.88)
    local reveal=beat(b,18.26,19.06,20.01,20.76)
    local glance=beat(b,17.99,18.58,19.93,20.57)
    local cheers=beat(b,19.26,19.66,19.90,20.66)
    local speak=beat(b,5.70,6.42,10.94,11.81)+beat(b,14.24,15.06,17.12,18.04)
                +beat(b,19.63,20.31,21.71,22.51)
    local nod=beat(b,10.15,10.36,10.45,10.74)+beat(b,20.44,20.69,20.80,21.16)
    local index=(p.pick or 50)-1
    local row=math.floor(index/9)
    local height=(5.5-row)/5.5
    local scan=beat(b,6.09,6.64,9.38,10.01)+check+glance
    local along=index%9-4
    local twist=-5+21*watch+7*swing-9*entry-10*exit-4*mark+38*scan-2*invite
    r.Jacket.rotation=turn(1+breath+3*walking-3*fan+4*shuffle-5*cheers-5*height*glance,
                           twist,1.6*sin(1.93*t)-3*weight-4*fan+3*invite-5*reveal)
    r.chest=r.Base.rotation*r.Jacket.rotation
    r.yaw=yaw+twist

    -- The lens is off to her left, so facing straight out from the board
    -- misses the audience. Solve both eyelines in the moving jacket frame.
    local pitch=2-18*watch
    local sight=5+26*watch-5*swing-17*entry-18*exit
    if mark>0 then
        local eye=r.Head:worldPosition()+Vec3(0,.063,0)
        local inv=r.chest:inverse()
        local tv=inv*((lens or Vec3(-.26,1.44,-2.034))-eye)
        local x=.1922*along*glance
        local y=1.36+.27*fan-.36*shuffle+.12*check+glance*(.953*height-.168)
        local board=inv*(Vec3(-1.499+.899*x,y,-4.573-.438*x)-eye)
        local tilt=mix(deg(atan(-tv.y,sqrt(tv.x^2+tv.z^2))),
                       deg(atan(-board.y,sqrt(board.x^2+board.z^2))),scan)
        local facing=mix(deg(atan(tv.x,tv.z)),deg(atan(board.x,board.z)),scan)
        pitch=mix(pitch,max(-26,min(29,tilt)),mark)
        sight=mix(sight,max(-70,min(70,facing)),mark)
    end
    r.Head.rotation=turn(pitch+2*sin(3.4*t)+7*nod-7*cheers,sight,
                         3*sin(1.73*t)-5*fan+4*invite+5*cheers)
    r.MicR.rotation=mic(r,-1,speak,0,.004*breath)

    local amount=fan+reveal
    if amount==0 then
        free(r,1,0,swing,.88*invite,0,.004*breath,.026*walking)
    else
        -- The 1.73 m face is rotated through 26 degrees. Aim from the
        -- shoulder in world space so the glance stays aligned with the screen.
        local shoulder=r.UpperL:worldPosition()
        local dx,dz=-1.499-shoulder.x,-4.573-shoulder.z
        local col=.1922*along*reveal
        dx,dz=dx+.899*col,dz-.438*col
        local aim=deg(atan(dx,dz))%360-360
        local rise=fan*(.16-.29*fade((b-6.72)/1.57))+reveal*(.26*height-.058)
        local y,z=restingHand(1,swing)
        local reach=sqrt(.47^2-rise^2)/sqrt(dx*dx+dz*dz)
        local rot=turn(0,(aim-r.yaw)*amount,0)*turn(-9-80*amount-66*rise,r.yaw,14*(1-amount))*turn(0,65*amount,0)
        local q=wrist(r,1,.131,y,z,rot,amount,shoulder.x+dx*reach,shoulder.y+rise,shoulder.z+dz*reach)
        r.Free.rotation=soften(q,55)
    end
    return exit-entry
end

-- In wrist space, between the opposing thumb and index and middle pads.
local function pearlOffset()
    return Vec3(-.032,-.128,.014)
end

function Presenter.ball(s)
    local r=s.refs.host
    local rot=r.chest*r.UpperL.rotation*r.LowerL.rotation*r.Free.rotation
    local pos=r.Free:worldPosition()+rot*pearlOffset()
    return pos.x,pos.y,pos.z
end

local function pinkPose(r,p,t,swing,yaw,weight,breath,walking,route,hem)
    local b=p.elapsed
    local drop=PinkSlip.release
    local climb=beat(b,5.05,5.84,8.12,8.71)
    local turnHead=beat(b,7.55,8.26,9.28,route.mark)
    local cue=beat(b,route.mark-.24,route.mark+.08,drop-.84,drop-.37)
    local reach=beat(b,drop-1.31,drop-.055,drop+.14,drop+1.24)
    local show=beat(b,drop-1.64,drop-1.04,drop-.89,drop-.32)
    local age=b-p.landedAt
    local look=beat(age,drop-p.landedAt-.58,drop-p.landedAt+.69,.27,.92)
    local cheer=beat(age,.28,.67,.95,1.55)
    local tilt=mix(1+breath+4*walking+9*climb+5*look-6*cheer,20.7,reach)
    local twist=-4+6*swing-11*turnHead-30*reach+11*cheer
    r.Jacket.rotation=turn(-hem,0,0)*turn(tilt,twist,1.6*sin(1.93*t)-3*weight+10*reach-5*cheer)
    r.chest=r.Base.rotation*r.Jacket.rotation
    r.yaw=yaw+twist
    local sight=deg(atan(p.x-(p.chute-7)*.13,.91))
    local dip=deg(atan(2.51-p.y,.91))
    r.Head.rotation=turn(4+2*sin(3.4*t)+9*climb-8*turnHead+3*reach+.51*dip*look-10*cheer,
                         4-4*swing-29*turnHead+16*cue+40*reach+sight*look,
                         3*sin(1.73*t)-4*cue+6*cheer)
    local speak=cue+beat(b,p.landedAt-.17,p.landedAt+.47,20.90,21.74)
    local dock=beat(b,8.67,9.37,21.95,22.31)
    local aside=beat(b,drop-1.36,drop-.69,drop+.51,drop+1.28)
    local tuck=beat(b,9.57,9.93,10.06,10.39)
    r.MicR.rotation=wrist(r,-1,mix(.068+.037*speak,-.089,aside),-.162+.113*speak-.047*aside,
                          .233-.026*speak-.036*dock-.083*aside-.023*tuck,
                          r.chest*turn(-90-17*speak-21*aside-12*tuck,38,0))
    -- Show the pearl first, roll the palm over the chute, then let the
    -- fingers uncurl before drawing the forearm back towards the chest.
    local carry=1-fade((b-drop-.94)/.87)
    local roll=beat(b,drop-1.04,drop-.095,drop+.25,drop+1.25)
    local follow=beat(b,drop,drop+.24,drop+.33,drop+.77)
    local q=turn(0,(azimuth-r.yaw)*reach,0)
            *turn(mix(-16,-118,carry)+34*roll+8*follow,r.yaw,12*(1-carry))
            *turn(0,-18*carry-82*roll,0)
    local dx=q*pearlOffset()
    local x,y,z=PinkSlip.feed(p.chute)
    -- Keep a shallow, continuous arc over the rail on every lane.
    local clearance=4*reach*(1-reach)*(b<drop and .118 or .091)
    local recover=beat(b,drop+.17,drop+.71,drop+.92,drop+1.44)
    local pose=wrist(r,1,.115-.085*carry+.055*cheer-.038*beat(b,8.25,8.82,9.58,10.04),
                     -.396+.299*carry+.045*cue+.142*show+.013*swing+.25*cheer+.133*recover,
                     .070+.147*carry-.083*dock*carry+.12*cheer,q,reach,
                     x-dx.x,y-dx.y+.009*follow,z-dx.z,
                     clearance,min(1,1.46*reach+.17*show))
    r.Free.rotation=pose
    local index=b<drop and 1 or 2+math.floor((b-drop)/.016)
    if r.hands[index] then
        r.hands[index].transform.rotation=pose
        return index
    end
end

-- The microphone and launch hand are on opposite sides of the body.
-- Keep the microphone tucked as the palm rises and follow the wheel with
-- the eyes before the torso turns back to address the camera.
local function launchPose(r,b,t,swing,yaw,weight,breath,watch,walking)
    local dt=b-BlastOff.press
    local later=b-BlastOff.reveal
    local arrival=b-crossing
    local turnIn=beat(arrival,7.74,8.30,8.57,9.10)
    local show=beat(arrival,9.23,10.04,11.02,11.88)
    local invite=beat(arrival,11.02,11.88,12.65,13.72)
    local windup=beat(dt,-2.75,-1.68,-.55,-.09)
    local press=beat(dt,-.55,-.09,.35,1.00)
    local contact=BlastOff.button(b)
    local reveal=beat(later,-.12,.50,1.02,1.80)
    local look=show+beat(dt,.13,1.08,BlastOff.reveal-BlastOff.press+.22,BlastOff.reveal-BlastOff.press+.95)
    local speak=beat(arrival,8.61,9.46,10.17,10.93)+beat(dt,-3.60,-2.82,-.82,-.43)
                +beat(later,-1.46,-.72,1.59,2.17)
    -- Look out at the station, then lift the chin towards the crown.
    -- On the return acknowledge the tracking camera over the handrail.
    local view=beat(b,5.89,6.96,7.53,8.64)
    local crown=beat(arrival,3.2,4.41,5.73,6.69)
    local wave=beat(b-BlastOff.exit,3.14,4.06,4.82,5.88)
    speak=speak+.62*beat(b-BlastOff.exit,4.77,5.62,6.60,7.44)
    -- Find the main lens on the way across, then lead the pivot
    -- with her gaze and open the free arm to introduce the wheel.
    local home=b-BlastOff.exit-crossing
    local glance=1.27*beat(home,4.52,5.34,6.12,7.29)+beat(home,8.04,8.83,9.04,9.78)
    local welcome=beat(home,9.65,10.36,10.69,11.52)
    speak=speak+beat(home,8.69,9.65,10.81,11.42)
    local count=sin(pi*dt)^2*(windup+.44*invite)
    local lean=9*press+2*contact
    local twist=-5+21*watch+7*swing+15*turnIn+34*look+24*press+14*windup+8*reveal+21*glance
    twist=twist-9*view+8*wave
    r.Jacket.rotation=turn(1+breath+3*walking+lean-4*reveal-2*count,
                           twist,1.6*sin(1.93*t)-3*weight-6*press+4*reveal)
    r.chest=r.Base.rotation*r.Jacket.rotation
    r.yaw=yaw+twist
    local lens=beat(arrival,8.59,9.06,BlastOff.exit-crossing,BlastOff.exit-crossing+.64)
    local sight=5+26*watch-5*swing+16*turnIn+13*lens+49*look+22*press-19*reveal+41*glance
    r.Head.rotation=turn(2+2*sin(3.4*t)-18*watch-6*look+20*press+5*count-8*reveal-5*welcome-8*view-19*crown,
                         sight-29*view+14*wave,3*sin(1.73*t)-6*show+4*count+5*reveal+5*welcome)
    r.MicR.rotation=mic(r,-1,speak,0,.004*breath)
    local release=beat(dt,.35,1.00,1.63,2.40)
    local amount=show+windup+press+release+reveal+invite
    if amount==0 then
        free(r,1,0,swing,welcome+.47*wave,.32*view,.004*breath,.030*walking)
    else
        -- Point into the display, count down with the raised arm and strike
        -- the dome. Use the lowest HostUVFree pad with .05 mm of clearance.
        local armUp=show+windup+release+reveal
        local y,z=restingHand(1,swing)
        local strength=show+.86*windup+.88*release+reveal
        local q=turn(0,(331-r.yaw)*press,0)
                *turn(-9-93*armUp-61*press-22*reveal-69*invite,r.yaw,14*(1-amount)+23*invite)
                *turn(0,66*strength-90*press+40*invite,0)
        local pad=q*Vec3(-.040974,-.153741,.008448)
        local high=strength+.86*press+.53*invite
        local pose=wrist(r,1,.131+.226*high-.10*(windup+press),
                         y+.60*high+.085*count+.12*reveal,
                         z+.18*(armUp+press)+.087*(windup+press)+.23*invite,q,press,
                         11.62-pad.x,.98805-.042*contact-pad.y,1.56-pad.z,.044*4*press*(1-press))
        r.Free.rotation=pose
    end
end

function Presenter.update(s)
    local r,t=s.refs.host,s.clock
    local spin,pair,p=s.spin,s.pair,s.bonus
    -- While the hand is on a spinning pin, sample on the very same update as
    -- the wheel. A 60 Hz pose limit otherwise leaves the grip behind at 144 Hz.
    local pink=p and p.kind=="pink"
    local blast=p and p.kind=="blast"
    local vault=pink or blast or p and p.kind=="vault"
    local stage=vault and p.elapsed or 0
    local route
    local launch=blast and launchPath
    if pink and stage>=rearStart then
        launch=rearPath
    elseif pink and stage>=PinkSlip.enter then
        route=stairs[p.chute]
    end
    local b=p and not vault and p.elapsed or 0
    local signal=b>=Payday.press and b<Payday.press+.3
    local tick=math.floor(t*60)
    -- Only idle poses can share a 60 Hz sample. The walk, reach, toss and
    -- returns are sampled at the host frame rate, including the handovers.
    if not p and not pair.running and not (spin.running and spin.elapsed<1.45)
        and r.tick==tick and r.signal==signal then return end
    r.tick=tick
    local pull=pair.running and pair.elapsed-Reels.duration or spin.running and spin.elapsed or 20
    local load=.30*beat(pull,-.95,-.28,.04,.35)+beat(pull,.29,.78,.86,1.34)
    local swing,yaw,weight,walking,hem=stance(r,vault and stage or b,load,pull,vault,route,launch)
    local breath=sin(2.55*t)
    local open=not s.book.locked
    -- Let the closing step settle before she addresses the table. Base the
    -- pickup on time since reopening even in a shortened rehearsal round.
    local settle=open and fade((t-(s.book.openedAt or 0)-.16)/.68) or 0
    local point=settle*beat(s.left,1.5,2.5,4.5,5.6)
    local welcome=settle*beat(s.left,6,7.4,9,10.6)
    local cue=pair.running and beat(pair.elapsed,0,.48,2.85,3.49) or 0
    local lift=beat(pull,-.81,-.18,.30,.66)
    local wind=beat(pull,-1.05,-.29,.63,1.40)
    local watch=spin.running and fade((spin.elapsed-1.08)/.78)
                or (p and 1-fade(p.elapsed/.86)) or (s.book.receipt and 1-fade((s.rest-1.1)/.77)) or 0
    local travel=beat(b,.76,1.55,2.88,3.33)
    local home=beat(b,9.15,9.83,11.18,12.15)
    local show=beat(b,3.64,4.57,8.13,8.69)
    local stoop=beat(b,3.01,3.46,3.62,4.14)+beat(b,8.39,8.92,9.12,9.57)
    local look=beat(b,2.61,3.15,4.67,5.39)+beat(b,6.17,6.61,9.15,9.65)
    local react=beat(b,7.62,7.96,8.22,8.56)
    local leftMic=b>=1.39 and b<10.97
    local held=b>=3.51 and b<9.03
    local grip=false
    local pinch
    if launch then
        launchPose(r,blast and stage or 0,t,swing,yaw,weight,breath,watch,walking)
    elseif route then
        pinch=pinkPose(r,p,t,swing,yaw,weight,breath,walking,route,hem)
    elseif vault then
        local lens=s.refs.view=="vault" and s.refs.camera.position
        home=vaultPose(r,p,t,swing,yaw,weight,breath,watch,walking,lens,stage)
    else
        local twist=-5+46*wind+14*point+21*watch+8*swing+7*travel-8*home+21*show
        r.Jacket.rotation=turn(1+breath+10*load+13*stoop-3*lift-6*react+3*(travel+home),twist,
                               1.6*sin(1.93*t)-6*load-3*lift-3*weight)
        r.Head.rotation=turn(2+2*sin(3.4*t)-18*watch-19*cue+14*load-9*lift+22*stoop+4*look-13*react,
                              5+26*watch+22*wind+19*cue-14*travel+13*home-47*look-5*swing,
                              3*sin(1.73*t)+6*show-5*stoop)
        r.chest=r.Base.rotation*r.Jacket.rotation
        r.yaw=yaw+twist
        local pass=beat(b,.97,1.34,1.44,1.85)+beat(b,10.45,10.91,11.02,11.46)
        if leftMic then
            r.MicL.rotation=mic(r,1,show,pass,.004*breath)
            if b>3 and b<9.55 then remote(r,b,swing)
            else free(r,-1,pass,swing,0,0,.004*breath) end
        else
            r.MicR.rotation=mic(r,-1,settle*fade((s.left-.10)/.58),pass,.004*breath)
            if pull>-1.06 and pull<1.41 then grip=throw(r,spin,pull)
            else free(r,1,pass,swing,welcome,point,.004*breath) end
        end
    end
    local o=r.objects
    if r.grip~=grip or r.leftMic~=leftMic or r.held~=held or r.pinch~=pinch then
        if r.pinch then r.hands[r.pinch].object.active=false end
        if pinch then r.hands[pinch].object.active=true end
        r.pinch=pinch
        r.grip,r.leftMic,r.held=grip,leftMic,held
        o.Grip.active,o.Free.active=grip,not grip and not leftMic and not pinch
        o.MicL.active,o.MicR.active=leftMic,not leftMic
        o.Remote.active,o.FreeR.active=held,leftMic and not held
        o.Dock.active=not held
        if not held then
            r.Dock.position=Vec3(dockX,dockY,dockZ)
            r.Dock.rotation=turn(-90,-90,0)
        end
    end
    if signal~=r.signal then o.Signal.active,r.signal=signal,signal end
    tether(r,t,held)
    local sway=turn(3+2*sin(t*3)-7*lift+6*load,0,4*sin(t*2)-5*swing+9*home-8*travel)
    local blink=t%3.89>1.28 and t%3.89<1.395
    if blink~=r.blink then o.Eyes.active,r.blink=blink,blink end
    local pin=Vec3(0,.207,-.062)
    r.Pony.rotation=sway
    r.Pony.position=pin-sway*pin
end

return Presenter
