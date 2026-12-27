-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/NightShift.lua
--  Description: Divine Lottery cast, dialogue, camera and dispatch.
-- =====================================================================================================================

local Courier=require("Courier")
local Shift={}
local sin,cos,abs=math.sin,math.cos,math.abs
local function ease(u)
    u=math.max(0,math.min(1,u))
    return u*u*(3-2*u)
end

-- Shot pairs are local to the department. Preserve the rail's independent
-- clock so a longer exchange never shifts a Worcester tracking shot.
local shots={
    {7,11.55,-10,3,58,-19.65,6,0.82,-4.2,4.7,49,-11,3,0.77},
    {11.55,14.62,2.4,1.22,40,-22,4,0.564,5.23,2.05,38.7,-4.6,-2,0.625},
    {14.62,17.75,0,2.95,29.9,0,-4,0.897,0.41,1.55,24.7,2,3,0.847},
    {17.75,19.81,-1.1,1.36,25.5,32,1,0.622,-2,1.38,25,24,0.5,0.587},
    {19.81,23,38.65,2.72,8.4,-9,3,0.716,40,3.43,5.21,0,1,0.59},
    {23,26.4,-1.07,1.48,9.72,-8,11,0.883,-0.39,2.33,9.43,-3,5,0.799},
    {26.4,30.4,1.6,3.49,9.72,12,-5,0.82,0.21,3.04,9.64,1.6,-0.6,0.78},
    {30.4,33.1,0,1.09,-2.6,0,15,0.968,0,2.12,-4.15,0,12,0.896},
    {33.1,35.3,0.3,1.59,9.47,2,10,0.8,0,2.01,9.15,0,7,0.78},
    {35.3,39.75,1.85,2.61,8.37,9,6,0.774,0.28,3.21,7.78,1.4,0,0.811},
    {39.75,44,0.2,2.58,7.42,2,-6,0.765,-0.22,1.61,6.63,-3,3,0.732},
    {44,50,-0.43,3.15,9.47,-4.2,-3,0.718,0.34,2.58,9.3,3.2,3,0.72},
    {50,57.1,0.82,2.12,9.47,8,8,0.746,-0.52,2.55,9.57,-5,3.6,0.748},
    {57.1,65.2,0,2.14,9.81,0,6,0.814,0,2.66,9.75,0,1,0.805},
    {65.2,69.5,0.22,2.36,10.35,2,1.3,0.805,0.34,2.56,10.05,3,0,0.812},
    {69.5,74.5,0.73,2.4,10.25,0,1,0.803,0.84,2.47,10.05,0,0,0.801},
    {74.5,77.8,0.94,2.37,9.58,6,2,0.729,0.31,2.53,9.4,2,1,0.742},
    {77.8,80.6,-0.68,2.5,9.49,-4,0,0.78,-0.26,2.39,9.3,-2,2,0.744},
    {80.6,85.6,39.78,2.89,8.82,-1.6,-5,0.81,40.6,2.56,8.7,4,-4,0.79},
    {85.6,87.9,41.01,1.35,8.55,3,8,0.81,40,2.2,7.92,0,-1,0.745},
    {87.9,93.2,40,2.18,8.75,0,0,0.687,40.21,2.2,8.45,3,0,0.664},
    {93.2,97.4,39.48,2.82,8.6,-3,-4,0.769,40.26,2.76,8.47,2,-4,0.764},
    {97.4,107.5,0.32,3.1,-2.8,2,0,0.799,-0.28,2.23,-2.94,-2,5,0.774},
    {107.5,113.4,0,1.29,-2.87,0,9,0.728,0,1.77,-3.4,0,3,0.72},
    {113.4,116,0,3.88,-4.07,0,-21,0.921,0,4.98,-6.39,0,-61,1.04},
}
function Shift.camera(t)
    for _,c in ipairs(shots) do
        if t<c[2] then
            local u=(t-c[1])/(c[2]-c[1])
            u=.35*u+.65*ease(u)
            local shake=math.max(0,1-abs(t-85.65)*2.1)
            return c[3]+u*(c[9]-c[3])+.063*shake*sin(73*t),
                   c[4]+u*(c[10]-c[4])+.12*shake*cos(55*t),
                   c[5]+u*(c[11]-c[5]),c[6]+u*(c[12]-c[6]),
                   c[7]+u*(c[13]-c[7]),c[8]+u*(c[14]-c[8])
        end
    end
end

-- Each phrase is a single extruded casting, blocked in metres alongside its
-- speaker. The book, corridor and gates each have their own sight lines.
local lines={
    {23,26.3,"edict","boss",0,3.52,4,0.71},
    {26.4,30.32,"order","boss",0,3.98,4,0.72},
    {30.4,33.04,"incident","boss",0,4.02,-8.7,0.72},
    {33.1,35.22,"when","boss",0,3.66,4,0.68},
    {35.3,38.05,"answer","boss",0.18,4.32,2.6,0.63},
    {44.1,45.43,"where","boss",-0.37,3.47,5,0.72},
    {45.9,47.15,"mistake","clerk",0.43,3.49,5,0.73},
    {47.4,49.55,"thanks","boss",0,3.49,5,0.635},
    {50,51.47,"volunteer","clerk",0.56,3.57,5,0.74},
    {51.8,53.96,"lunch","boss",0,3.55,5,0.65},
    {54.2,56.7,"breakTime","clerk",0,3.55,5,0.65},
    {57.1,59.98,"since","boss",0,3.85,5.43,0.67},
    {60.3,62.8,"go","clerk",0,3.84,5.43,0.67},
    {63.1,64.8,"restart","boss",-0.43,3.85,5.43,0.67},
    {69.5,72.07,"wait","clerk",2.12,3.54,5.43,0.48},
    {72.2,74.14,"speech15","clerk",2.17,3.26,5.39,0.436},
    {74.5,77.63,"speech16","clerk",0.53,3.32,5.04,0.65},
    {77.8,80.13,"speech17","boss",-0.23,3.53,4.92,0.687},
    {80.6,82.15,"speech18","clerk",40,3.02,3.85,0.619},
    {82.3,85.05,"speech19","boss",40,2.88,3.85,0.639},
    {93.2,94.84,"speech20","clerk",40,2.97,3.85,0.612},
    {95.1,97.25,"speech21","boss",40,3.03,3.85,0.643},
    {97.4,98.83,"speech22","boss",0,3.81,4.93,0.68},
    {98.91,100.95,"speech23","boss",0,3.79,4.93,0.672},
    {101.1,103.34,"speech24","hero",0,3.8,4.93,0.68},
    {103.6,106.45,"speech25","boss",0,3.79,4.93,0.68},
    {107.8,109.09,"speech26","hero",0,3,5.18,0.643},
    {109.21,110.94,"speech27","hero",0,3,5.17,0.636},
    {111.1,112.94,"speech28","boss",-0.21,2.98,5.12,0.67},
    {113.4,115.29,"speech29","hero",0,2.77,5.53,0.61},
}

function Shift.start(o)
    local s=Courier.start(o)
    s.motes,s.staff,s.balls,s.confetti,s.prizes,s.files,s.velvet={},{},{},{},{},{},{}
    for _,k in ipairs({"doze","portrait","officeL","officeR",
                       "bossLeft","bossRight","clerkLeft","clerkRight","decree","rays","flecks","lever","binding",
                       "clock","minute","lift","chief","hatch","location","winner","haloDraw",
                       "doorL","doorR","pageL","pageR","memo","ticket","assistant"}) do
        s[k]=o[k]:getTransform()
    end
    for _,q in ipairs(lines) do s[q[3]]=o[q[3]]:getTransform() end
    for i=1,3 do
        s.files[i]=o["files"..(i-1)]:getTransform()
        s.motes[i]=o["dust"..(i-1)]:getTransform()
        s.confetti[i]=o["party"..(i-1)]:getTransform()
    end
    for i=0,9 do
        local suffix=i==0 and "" or i
        s.velvet[2*i+1]=o["drapeL"..suffix]:getTransform()
        s.velvet[2*i+2]=o["drapeR"..suffix]:getTransform()
    end
    for i=1,32 do s.balls[i]=o["lot"..(i-1)]:getTransform() end
    for i=1,16 do s.staff[i]=o["staff"..(i-1)]:getTransform() end
    for i=1,6 do
        local ball=o[i==1 and "winner" or "prize"..(i-1)]
        s.prizes[i]={obj=ball,tr=ball:getTransform()}
    end
    o.hatch.active=false
    o.lift.active=false
    return s
end

local function size(tr,r)
    r=math.max(.001,r)
    tr.scale=Vec3(r,r,r)
end

local function dialogue(s,t)
    for _,q in ipairs(lines) do
        local start,finish,key,voice=q[1],q[2],q[3],q[4]
        if t>=start and t<finish then
            if s.line~=key then
                if s.line then s.o[s.line].active=false end
                s.line=key
                s.o[key].active=true
            end
            local enter=1-ease((t-start)/.19)
            local leave=ease((t-finish+.125)/.125)
            local side=voice=="boss" and -1 or 1
            local rise=key=="speech15" and ease((t-start)/.54) or 0
            local emphasis=key=="speech21" and sin(enter*math.pi) or 0
            local tumble=key=="speech29" and ease((t-start-.48)/1.1) or 0
            local tr=s[key]
            tr.position=Vec3(q[5]+side*.49*enter,q[6]+.04*sin(4*t)+.17*leave+.23*rise-1.86*tumble,
                             q[7]+(t>=97.4 and -12.6 or 0)-.19*enter+.58*rise+.32*emphasis)
            tr.rotation=Quat.fromEuler(-5+22*leave+176*tumble,-side*(5+24*enter),side*(1.8+enter*8)+43*tumble)
            size(tr,q[8]*(1-.45*enter-.58*leave+.21*emphasis+.29*rise))
            return voice
        end
    end
    if s.line then s.o[s.line].active=false s.line=nil end
end

-- Bake the gravity, air jets and impacts offline. Interpolate adjacent 30 Hz
-- samples in metres so playback and direct seeks give the same resting draw.
local tracks=require("DrawTracks")
local function coordinate(a,b)
    return ((a-33)*64+b-33-2048)*.001
end

local function tumble(s,t)
    if s.sampleTime==t then return end
    s.sampleTime=t
    local frame=math.min(#tracks-1,t*30)
    local base=math.min(#tracks-2,math.floor(frame))
    local a,b,u=tracks[base+1],tracks[base+2],frame-base
    for i,tr in ipairs(s.balls) do
        local k=(i-1)*6
        local x,y,z,w,p,q=string.byte(a,k+1,k+6)
        local l,m,n,r,v,h=string.byte(b,k+1,k+6)
        tr.position=Vec3(coordinate(x,y)*(1-u)+coordinate(l,m)*u,
                         coordinate(z,w)*(1-u)+coordinate(n,r)*u,
                         coordinate(p,q)*(1-u)+coordinate(v,h)*u)
        local spin=math.min(6.9,t)
        tr.rotation=Quat.fromEuler(28*sin(i+spin*5),36*sin(spin*3+i*7),spin*(74+i*3))
    end
end

local function lottery(s,t)
    local o=s.o
    local reveal=ease((t-30.51)/1.95)-ease((t-34)/2)+ease((t-103.6)/1.8)
    s.doorL.rotation=Quat.fromEuler(0,88*reveal,0)
    s.doorR.rotation=Quat.fromEuler(0,-88*reveal,0)
    local accepting=t>=35.3 and t<39.75
    if accepting and not s.pull and (rm.input.wasKeyPressed("E") or rm.input.wasGamepadPressed("West")) then
        s.pull=t
    end
    local age=t-(s.pull or 39.75)
    local pump=ease(age/.2)-ease((age-.21)/.42)
    local extra=s.pull and ease(age/.31)*(1-ease((t-40.3)/1.5)) or 0
    o.handles.active=accepting and not s.pull
    s.lever.rotation=Quat.fromEuler(49*pump,0,-14)
    local spin=math.max(0,math.min(5,t-35.3))
    s.minute.rotation=Quat.fromEuler(9*sin(t),t*31+spin*130+143*extra,14*sin(t*.8))
    tumble(s,math.min(10,math.max(0,t-35.3+.46*extra)))
    for i,p in ipairs(s.prizes) do
        local dt=t-40-.25*(i-1)
        p.obj.active=dt>=0
        if dt>=0 then
            local u=math.min(dt/.58,1)
            local bounce=math.max(0,dt-.58)
            local arc=math.max(0,1-(bounce/.115-1)^2)*.165+math.max(0,1-((bounce-.23)/.062-1)^2)*.046
            p.tr.position=Vec3((i-3.5)*.8*u,2.83-1.16*u+u*(1-u)*2.626+arc,2.2+.6*u)
            p.tr.rotation=Quat.fromEuler(-360*u,0,180*(i%2==0 and 1 or -1)*(1-u))
        end
    end
    for i,tr in ipairs(s.confetti) do
        local u=(t-39.74-.3*i)/3
        o["party"..(i-1)].active=u>=0 and u<1
        if u>=0 and u<1 then
            tr.position=Vec3(.53*sin(t*4),6.2-9*u,1.8)
            tr.rotation=Quat.fromEuler(8*sin(t*4),18*sin(t*3),18*u-9)
        end
    end
end

local function hearing(s,t)
    local o=s.o
    -- Pin each fold at the rail. The foot trails the pull and rebounds.
    for i,tr in ipairs(s.velvet) do
        local side=i%2==1 and -1 or 1
        local j=math.floor((i-1)/2)
        local age=t-49.01-j*.012
        local u=ease(age/1.86)
        local wind=sin(u*math.pi)
        local settle=math.max(0,age-1.86)
        local sway=sin(5.56*settle)*math.exp(-1.62*settle)
        local ripple=.17*sin(t*2+j*.53+side*.6)
        -- Keep a little overlap at the rail even at peak travel speed.
        tr.position=Vec3(side*((1-u)*7.8+j*.686-.075),6.56,3.47+side*.042+.023*cos(j+age*4))
        tr.rotation=Quat.fromEuler(2.39*wind-1.86*sway+ripple*1.5,0,side*(4.35*wind-1.96*sway+ripple*.52))
    end
    local visible=t>=57.1 and t<75
    o.pageL.active=visible
    o.pageR.active=visible
    o.binding.active=visible
    if visible then
        local u=ease((t-57.1)/1.04)
        local read=ease((t-64.05)/1.22)
        local aside=ease((t-69.14)/.88)
        local away=ease((t-74.03)/.94)
        local center=Vec3(-1.72*aside,1.98-3*(1-u)+.54*read-4*away,4.18+.93*read)
        local tilt=1-ease((t-57.38)/.96)
        local pitch=-6+5*read
        s.binding.position=center
        s.binding.rotation=Quat.fromEuler(pitch,0,0)
        s.pageL.position=center
        s.pageR.position=center
        s.pageL.rotation=Quat.fromEuler(pitch,6+68*tilt,0)
        s.pageR.rotation=Quat.fromEuler(pitch,-6-68*tilt,0)
        local r=.58+.42*read-.195*aside
        size(s.binding,r)
        size(s.pageL,r)
        size(s.pageR,r)
    end
end

local function privateOffice(s,t)
    local o=s.o
    local burst=ease((t-85.6)/.36)
    local settle=math.max(0,t-85.96)
    local angle=84*burst-3.2*sin(settle*13)*math.exp(-settle*4)
    s.officeL.rotation=Quat.fromEuler(0,-angle,0)
    s.officeR.rotation=Quat.fromEuler(0,angle,0)
    o.rays.active=burst>0
    o.flecks.active=burst>0
    if burst>0 then
        s.rays.scale=Vec3(burst*(1+.023*sin(8*t)),1,1+.036*sin(6*t))
        s.flecks.position=Vec3(40+.05*sin(t*3),.13*sin(t*1.5),.16*sin(t*2))
        s.flecks.scale=Vec3(burst,1,1)
    end
    local fall=ease((t-85.75)/.6)
    s.portrait.position=Vec3(43.82-.33*fall,2.62-2.4*fall,.17+1.21*fall)
    s.portrait.rotation=Quat.fromEuler(-84*fall,0,9*sin(settle*16)*math.exp(-settle*4)-21*fall)
    o.memo.active=t>=86.6 and t<88.2
    if o.memo.active then
        local u=ease((t-86.6)/1.35)
        local unfold=ease((t-87.85)/.35)
        s.memo.position=Vec3(40+.28*sin(6.28*u),2+.38*sin(3.14*u),-.38+4.5*u)
        s.memo.rotation=Quat.fromEuler(-10+103*unfold,21*sin(u*6.28),-11+345*ease(u/.81))
        size(s.memo,(.438+.572*u)*(1-unfold))
    end
    o.decree.active=t>=87.9 and t<93.2
    if o.decree.active then
        local u=ease((t-87.9)/.64)
        local away=ease((t-92.6)/.6)
        s.decree.position=Vec3(40,2.18+.056*sin(t*3)+4*away,4.32+.23*u)
        s.decree.rotation=Quat.fromEuler(74*(1-u)+47*away,4*sin(2*t),-4+u*5)
        s.decree.scale=Vec3(.37+.38*u,.05+.70*u,1)
    end
    for i,tr in ipairs(s.files) do
        local u=(t-85.58-.048*i)/1.30
        o["files"..(i-1)].active=u>=0 and u<1
        if u>=0 and u<1 then
            tr.position=Vec3(40+.18*sin(i*2),1.05+2.63*sin(u*math.pi)-2*u,2.31+.32*i)
            tr.rotation=Quat.fromEuler(14*sin(u*10),22*sin(u*7),u*73-39)
        end
    end
end


local function heaven(s,t)
    local o=s.o
    local voice=dialogue(s,t)
    for i,tr in ipairs(s.motes) do
        tr.position=Vec3(.31*sin(t*1.18+i),3+.62*sin(t*.62+i),1.65*cos(i+t))
        tr.rotation=Quat.fromEuler(0,0,t*(i==2 and -4 or 3))
    end
    lottery(s,t)
    hearing(s,t)
    privateOffice(s,t)
    o.doze.active=t<19.81
    local nap=(t*1.11)%1
    s.doze.position=Vec3(-2.69+.14*nap,1.64+.49*nap,22.68)
    size(s.doze,.28+.62*sin(nap*math.pi))
    local gather=ease((t-97.4)/1.3)
    local alone=ease((t-106.29)/1.02)
    for i,tr in ipairs(s.staff) do
        local side=i%2==0 and 1 or -1
        local x,y,z
        local distanceScale=1
        if i<=5 then
            -- The middle guardian leads. The outer pair tuck in before the jambs.
            -- The open leaves extend to Z -12.52. Fan out only beyond them.
            local lane=i-3
            local u=math.max(0,math.min(1,(t-106.25-.156*abs(lane)-.053*(i%2))/1.47))
            local tuck=ease(u/.32)
            local free=ease((u-.54)/.46)
            local start=side*6.07*(1-gather)+(i-3.5)*1.06*gather
            x=start*(1-tuck)+lane*(.57*tuck+.61*free)
            y=2.04-.73*gather+.16*sin(t*3+i)+(.86+.18*(i%3))*tuck+2.8*u*u
            z=4.41+(t>=97.4 and -12.6 or 0)-18*u*u
            distanceScale=1-ease((u-.72)/.28)
            tr.rotation=Quat.fromEuler(-15*tuck,180*tuck,9*sin(t*4+i)+lane*13*sin(u*math.pi))
        elseif i<=13 then
            local sleeping=i==7
            x=side*3.24
            y=sleeping and 1.39+.034*sin(t*2) or 1.77+.13*sin(t*4+i)
            z=26-4*math.floor((i-6)/2)
            tr.rotation=Quat.fromEuler(0,-side*27,sleeping and -28 or 8*sin(t*3+i))
        else
            x=sin(t*1.65+i)*3.5
            y=3.52+sin(t*2+i)
            z=36+2*cos(t+i)
        end
        tr.position=Vec3(x,y,z)
        local r=.29+.04*sin(i*1.73)+(i<=5 and .072*gather or 0)
        r=math.max(.001,r*distanceScale)
        tr.scale=Vec3(r,r*(1+.065*sin(t*15+i)),r)
    end
    local corridor=t>=80.6 and t<97.4
    local centre=corridor and 40 or 0
    local dispatch=t>=97.4 and -12.6 or 0
    local depth=corridor and 3.53 or 4.25+dispatch
    local inspect=ease((t-43.54)/.76)-ease((t-45.55)/.71)
    local retreat=ease((t-56.82)/.92)-ease((t-74.12)/.59)
    local recoil=math.max(0,1-abs(t-85.84)*1.69)
    local skip=t>=30.4 and t<44
    o.chief.active=t>=23 and not skip
    s.chief.position=Vec3(centre-2.01+.76*inspect-.46*retreat-.27*gather+.58*alone,
                          2.11-(corridor and .56 or 0)+.106*sin(t*3.08)-.34*inspect+.55*gather-.86*alone,depth)
    s.chief.rotation=Quat.fromEuler(-14*inspect,23+12*sin(t*1.6),7+4*sin(t*3)-22*inspect+recoil*34)
    size(s.chief,.567+.22*recoil+(voice=="boss" and .04*sin(18*t) or 0))
    o.assistant.active=t>=44 and t<97.4
    local shake=sin(t*23)*(ease((t-80.6)/.3)-ease((t-82.24)/.2))
    s.assistant.position=Vec3(centre+2.05+.44*retreat+.14*shake-.17*ease((t-69.3)/.5),2.08-(corridor and .56 or 0)+.139*sin(t*4),depth)
    s.assistant.rotation=Quat.fromEuler(4*sin(t*3),-20+14*cos(1.4*t)+43*shake,-8+13*shake)
    size(s.assistant,.49+(voice=="clerk" and .04*sin(19*t) or 0))
    -- Feather roots pivot with the body, then beat on separate phases.
    local flap=sin(15*t+sin(t*2))
    local flutter=sin(18*t+.68*sin(t))
    s.bossLeft.rotation=Quat.fromEuler(0,-24+32*flap,-11*flap)
    s.bossRight.rotation=Quat.fromEuler(0,24-32*flap,11*flap)
    s.clerkLeft.rotation=Quat.fromEuler(0,-21+29*flutter,-14*flutter)
    s.clerkRight.rotation=Quat.fromEuler(0,21-29*flutter,14*flutter)
    if t<97.4 then return end
    local step=ease((t-111.02)/1.76)
    local fall=ease((t-113.34)/2.02)
    local iris=ease((t-111.63)/1.13)
    o.hatch.active=iris>0
    o.lift.active=t>113.32
    s.hatch.position=Vec3(0,.14,5.43+dispatch)
    s.hatch.rotation=Quat.fromEuler(-90,0,0)*Quat.fromEuler(0,0,t*42)
    size(s.hatch,.01+.84*iris)
    s.lift.position=Vec3(.16,.27+sin(fall*3.14),5.49+dispatch)
    s.lift.rotation=Quat.fromEuler(0,180*t,0)
    o.ticket.active=t>=107.51 and t<111.06
    if o.ticket.active then
        s.ticket.position=Vec3(-.24,1.59+3*(1-ease((t-107.51)/.77))+.09*sin(t*4),5.32+dispatch)
        s.ticket.rotation=Quat.fromEuler(-17,-26,14)
        size(s.ticket,.41*(1-ease((t-110.37)/.68)))
    end
    local x=2.65+3*(1-gather)-1.49*alone-1.16*step+.18*sin(fall*6)
    local y=1.31+.69*alone+.15*sin(4*t)-.28*step-2.31*fall
    return Vec3(x,y,dispatch+4.41+alone*.62+step*.33),.355+.147*alone,-12+sin(4*t)*6+29*step
end




function Shift.update(s,elapsed,dt,rotation)
    s.o.quotation.active=elapsed<7
    s.o.paper.active=elapsed>=7
    local pos,scale,turn
    if elapsed>=7 then pos,scale,turn=heaven(s,elapsed) end
    Courier.pose(s,elapsed,dt,rotation,true,pos,scale,turn)
end
return Shift
