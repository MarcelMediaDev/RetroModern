-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-20
--  File:        Projects/TNRF/Games/HighStreet/Scripts/Lua/Fog.lua
--  Description: Sample shared world sight into the reusable feathered ground overlay beneath the HUD.
-- =====================================================================================================================

local Vision=require("Vision")
local Fog={}
local groundMaterial="83dad71666b754469e472a77daa4a1f1"
local riverMaterial="e424275b81c45d8d9ff0b52a0de580fe"
local trails=require("Trails")
local origin=(#trails+1)//2

-- Sample integer world locations. The renderer aligns the previous mask
-- with this one and blends every frame, independently of camera movement.
local function terrain(s)
    local f=s.groundFog
    if not f then
        f={rows={},bytes={},next=0}
        s.groundFog=f
    end
    local x,z=math.floor(s.cx+.5)-32,math.floor(s.cz+.5)-32
    local jumped=not f.x or math.abs(x-f.x)>5 or math.abs(z-f.z)>5
    if not jumped and not f.row and s.time<f.next then return end
    if jumped or not f.row then
        f.x,f.z,f.row,f.next=x,z,1,s.time+.08
    end
    -- Spread routine sampling over four frames. Rebuild immediately on a camera jump.
    local last=jumped and 64 or math.min(64,f.row+15)
    for j=f.row,last do
        local wz=f.z+j-1
        local row=trails[wz+origin]
        for i=1,64 do
            local wx=f.x+i-1
            local playable=row and wx+origin>0 and row:byte(wx+origin)==46
            f.bytes[i]=playable and math.floor(212*Vision.fog(s,1,wx,wz)+.5) or 0
        end
        f.rows[j]=string.char(table.unpack(f.bytes))
    end
    if last==64 then
        rm.scene.setGroundMask(groundMaterial,riverMaterial,f.x,f.z,table.concat(f.rows))
        f.row=nil
    else
        f.row=last+1
    end
end
local canvas="f1861184330758fbbe64fc6b389ac8a1"

local function bind()
    if not (rm.scene and rm.scene.findByGuid and rm.scene.findByGuid(canvas)) then return false end
    local f={next=0}
    for j=0,12 do
        for i=0,20 do
            local slot=j*21+i
            local obj=rm.scene.findByGuid(canvas:sub(1,29)..string.format("%03x",slot))
            if not obj then return false end
            f[slot+1]={obj=obj,x=i/10-1,y=1-j/6,alpha=0}
        end
    end
    return f
end

function Fog.update(s,dt)
    if not s.vision or not s.pointAt then return end
    if rm.scene and rm.scene.setGroundMask then return terrain(s) end
    if s.mist==nil then s.mist=bind() end
    local f=s.mist
    if not f then return end
    -- Expand the sample grid half a step past the viewport. Three raised-cosine
    -- masks per axis now overlap even at the edges, giving uniform deep shade.
    local resized=f.aspect~=s.aspect or not f.padded
    local moving=f.x~=s.cx or f.z~=s.cz or f.zoom~=s.zoom
    if not resized and s.time<f.next and (not moving or s.time<f.fast) then return end
    f.next,f.fast=s.time+.065,s.time+.032
    f.x,f.z,f.zoom,f.aspect=s.cx,s.cz,s.zoom,s.aspect
    if resized then
        local dx,dy=720*s.aspect/19,720/11
        for n,cell in ipairs(f) do
            local i,j=(n-1)%21,(n-1)//21
            cell.x,cell.y=(i-10)*2/19,(6-j)*2/11
            cell.obj:setProperty("UiRect","width",3*dx)
            cell.obj:setProperty("UiRect","height",3*dy)
            cell.obj:setProperty("UiRect","x",(i-10)*dx/20)
            cell.obj:setProperty("UiRect","y",(j-6)*dy/12)
        end
        f.padded=true
    end
    for _,cell in ipairs(f) do
        local x,z=s:pointAt(cell)
        cell.shade=Vision.fog(s,1,x,z)
    end
    -- Smooth isolated sight samples without changing target visibility.
    for n,cell in ipairs(f) do
        local left=n%21==1 and cell or f[n-1]
        local right=n%21==0 and cell or f[n+1]
        cell.row=(left.shade+4*cell.shade+right.shade)/6
    end
    for n,cell in ipairs(f) do
        local shade=((f[n-21] or cell).row+4*cell.row+(f[n+21] or cell).row)/6
        local alpha=math.floor(shade*64+.5)/64
        if alpha~=cell.alpha then
            if alpha>0 then cell.obj:setProperty("UiImage","opacity",alpha) end
            if alpha==0 or cell.alpha==0 then cell.obj.active=alpha>0 end
            cell.alpha=alpha
        end
    end
end

return Fog
