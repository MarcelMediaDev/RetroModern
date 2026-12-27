-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/BonusOverlay.lua
--  Description: Show the two timed choices and keep the selected pointer in sight during Blast Off.
-- =====================================================================================================================

local Vault = require("Vault")
local BlastOff = require("BlastOff")
local Overlay = {}

-- Keep the three targets in the same order as the physical crown. These
-- coordinates use the bottom-anchored board, including in taller windows.
local centres, row = {64,156,248}, 550
local function ease(x)
    x=math.max(0,math.min(1,x))
    return x*x*(3-2*x)
end

function Overlay.bind(h,ui)
    h.bonusUi=ui
    ui.picture(h.Lock,"lockPlate")
    ui.size(h.LockText,20)
    ui.show(h.Lock,false)
    ui.show(h.LockText,false)
    for i,n in ipairs(h.rockets) do
        ui.picture(n.ticket,"rocket"..i)
        ui.show(n.glow,false)
        ui.show(n.label,false)
        ui.show(n.ticket,false)
        n.lift=0
    end
end

local function choosing(p,game)
    return not p.pick and p.elapsed>=game.open and p.elapsed<game.lock
end

function Overlay.hit(s,h,x,y)
    local p=s.bonus
    if not p or p.kind~="blast" or s.hidden or h.guide or s.book.stakes[8]<=0
        or not choosing(p,BlastOff) then return end
    -- A fixed touch target includes each transparent corner and stays put
    -- as the pointer lifts. The spaces between choices never overlap.
    for i,cx in ipairs(centres) do
        if h.rockets[i].ticket.active and math.abs(x-cx)<=44 and math.abs(y-row+3)<=44 then
            return i
        end
    end
end

local function prompt(h,caption,seconds,x,y)
    local ui=h.bonusUi
    ui.box(h.Lock,x,y,184,38)
    ui.box(h.LockText,x,y-1,180,36)
    if h.promptCaption~=caption or h.promptSeconds~=seconds then
        ui.text(h.LockText,caption.."   "..seconds.."s")
        h.promptCaption,h.promptSeconds=caption,seconds
    end
end

local function pointers(h,p,offer)
    local ui=h.bonusUi
    local t=p.elapsed
    local follow=1-math.exp(-22*math.max(0,t-(h.pointerTime or t)))
    h.pointerTime=t
    for i,n in ipairs(h.rockets) do
        local selected=p.pick==i
        ui.show(n.ticket,offer or selected)
        if offer then
            local hover=h.hover=="rocket" and h.id==i
            n.lift=n.lift+follow*((hover and 1 or 0)-n.lift)
            local intro=ease((t-BlastOff.open)/.16)
            local w=72+8*intro+8*n.lift
            ui.box(n.ticket,centres[i],row-5*n.lift,w,w)
            ui.alpha(n.ticket,.75+.25*intro)
        elseif selected then
            -- Use the recorded pick time so a late frame or a restored
            -- round arrives at the same place as a live manual selection.
            local age=t-(p.pickedAt or BlastOff.lock)
            local u=ease(age/.33)
            local w=46+(34+8*n.lift)*(1-u)
            local x=centres[i]+(47-centres[i])*u
            local y=row+31*u-5*n.lift*(1-u)-16*math.sin(math.pi*u)
            ui.box(n.ticket,x,y,w,w)
            ui.alpha(n.ticket,ease((BlastOff.exit-t)/.25))
        end
    end
end

function Overlay.draw(s,h,p)
    local ui=h.bonusUi
    local visible=p and not s.hidden and not h.guide
    local safe=visible and p.kind=="vault" and s.refs.view=="vault"
        and s.book.stakes[7]>0 and choosing(p,Vault)
    local blast=visible and p.kind=="blast" and s.book.stakes[8]>0
        and p.elapsed>=BlastOff.open and p.elapsed<BlastOff.exit
    local offer=blast and choosing(p,BlastOff)
    ui.show(h.Lock,safe or offer)
    ui.show(h.LockText,safe or offer)
    if safe then
        -- The cabinet handles its own hover, click and award. Keep all
        -- twelve rows and both outside columns clear of the instruction.
        local extra=h.height-720
        local y=340-extra*.5
        -- The log hangs from the top anchor, the prompt from the bottom.
        if h.log or h.history then y=math.max(y,408-extra) end
        prompt(h,"Pick a safe",math.ceil(Vault.lock-p.elapsed),1052,y)
    elseif offer then
        prompt(h,"Pick a colour",math.ceil(BlastOff.lock-p.elapsed),centres[2],475)
    end
    if blast then
        pointers(h,p,offer)
    elseif h.pointerTime then
        for _,n in ipairs(h.rockets) do
            ui.show(n.ticket,false)
            n.lift=0
        end
        h.pointerTime=nil
    end
end

return Overlay
