-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/DeskItems.lua
--  Description: Desktop icons, recent documents and cold starts on Marcel's PC.
-- =====================================================================================================================

local View=require("DeskView")
local Disk=require("DeskDrive")
local Desk={}
local Studio=require("Highcastle")
-- Array index is the saved file ID. The first field is its initial directory.
local files={
    {105,"Files","files","folder1"},
    {104,"Gander","web","launch2"},
    {104,"Banter","voice","launch5"},
    {104,"RetroModern","studio","launch4"},
    {105,"Postbox","post","launch1"},
    {105,"Chip Run","arcade","launch3"},
    {104,"Downloads","pc-folder","folder3"},
    {104,"TNRF","pc-project","folder2"},
    {102,"Old projects","pc-folder","library"},
    {102,"DO NOT USE","pc-package","zip","12 Feb 2022","Highcastle prototype","The bridge is now solid. The river is also solid. The castle is not.","launch4"},
    {105,"fix later.txt","pc-txt","note","27 Jun 2023","Bugs before release","- Stop rain indoors.\n- Stop fish outdoors.\n- Figure out how the fish are getting indoors.\n\nUPDATE   Moved the camera. Fine now."},
    {102,"train.lua","pc-code","note","08 Sep 2025","West Midlands railway simulation","local function departure(train)\n    if train.onTime then\n        -- never actually got in here\n        return false\n    end\n    return 'Delayed'\nend"},
    {101,"test_04.png","station","pic","14 Dec 2026","Foregate Street",4},
    {105,"crash.log","pc-err","note","Yesterday","Crash recovery   /   Highcastle","23:14:01   Loading scene\n23:14:02   Restoring last stable version\n23:14:02   No stable versions found\n23:14:02   Restoring last interesting version"},
    {105,"New folder","pc-folder","library"},
    {105,"New folder (2)","pc-folder","note","03 Oct 2024","This folder is empty.","0 items. Someone had plans for this one."},
    {103,"final_v3.zip","pc-package","zip","05 May 2024","Chip Run","Known issue   The chip has a better turning circle than the car.","launch3"},
    {101,"Screenshot","gate","pic","11 Nov 2025","Highcastle",3},
    {105,"Task Manager","pc-jobs","launch9"},
    {102,"old save.lua","pc-code","note","02 Jan 2024","Save system v1","-- TODO: do not rely on player memory\nlocal function save()\n    print('Remember where you were.')\nend"},
    {105,"receipts","pc-folder","folder3"},
    {103,"bus_clip.url","slop","clip","sloptube/bridge"},
    {105,"things.txt","pc-txt","note","18 Mar 2022","Ideas for a game","A motorway services simulator.\n\nYou play as the person who puts the prices up.\n\nMultiplayer?"},
    {103,"temp","pc-folder","library"},
    {103,"final_v3 (1)","pc-package","zip","Yesterday","Chip Run   /   actual final","Updated the date in the readme. You're welcome.","launch3"},
    {101,"river.png","rain","pic","Today","After Rain",6},
    {101,"Worcester","town","pic","Today","Cathedral",5},
    {105,"Desktop_old","pc-folder","library"},
    {105,"todo.txt","pc-txt","note","Today","Tonight","1. Check the lighting.\n2. Send the lads a clip.\n3. Get some sleep before midnight.\n\nTwo out of three is fine."},
    {101,"Severn.png","wall","pic","Today","The Severn",1}
}
function Desk.init(p)
    p.history={12,29,11}
    Studio.init(p)
    Disk.init(p,files)
end
local dx,dy=90,83
local function slotAt(x,y)
    return math.max(0,math.min(Disk.columns-1,(x-6)//dx))+
        Disk.columns*math.max(0,math.min(Disk.rows-1,(y-4)//dy))
end
local artwork={[2]="desk-gander.png",[3]="desk-banter.png",[4]="desk-studio.png",[7]="desk-download.png",[8]="desk-project.png"}
function Desk.shortcuts(p)
    local out={}
    for i,slot in pairs(p.locations) do
        local f=p.fs.nodes[i]
        out[#out+1]=View.html("shortcut",{id=i,x=6+slot%Disk.columns*dx,y=4+slot//Disk.columns*dy,
            icon=artwork[i] or f.icon,link=f.kind:match("^launch") and "" or "hidden",
            name=#f.name>20 and f.name:sub(1,17).."..." or f.name,kind=f.kind=="pic" and "shot" or "",focus=p.pick==i and "picked" or ""})
    end
    return table.concat(out)
end
function Desk.move(p,u,dest,height)
    local g=p.moving
    if not g then return false end
    if u.down then
        if u.mouseX and (g.moved or math.abs(u.mouseX-g.x)+math.abs(u.mouseY-g.y)>5) then
            g.moved=true
            u.place("item"..g.i,u.mouseX-g.x,u.mouseY-g.y,1,1)
        end
        return false
    end
    p.moving=nil
    if not g.moved then return false end
    p.lastPick=nil
    u.place("item"..g.i,0,0,1,1)
    if dest~=nil then
        if dest then Disk.transfer(p,g.i,dest,false) end
        return true
    end
    if u.mouseX and u.mouseY<height then
        local to=slotAt(u.mouseX,u.mouseY)
        for i,slot in pairs(p.locations) do
            if slot==to then
                local dir=Disk.target(p.fs,i)
                if dir then Disk.transfer(p,g.i,dir,false) return true end
                p.locations[i]=p.locations[g.i]
                break
            end
        end
        p.locations[g.i]=to
    end
    return true
end
function Desk.recent(p,query)
    local out={}
    local function row(i)
        local f=p.fs.nodes[i]
        if not f or Disk.inside(p.fs,i,106) then return end
        if query~="" and not p.searchResult then p.searchResult="open"..i end
        out[#out+1]=View.html("recent",{id=i,icon=f.icon,name=f.name,date=f.date or p.fs.nodes[f.dir].name})
    end
    if query=="" then
        for _,i in ipairs(p.history) do row(i) end
    else
        for i=1,280 do
            local f=p.fs.nodes[i]
            if f and f.dir~=0 and f.name:lower():find(query,1,true) then row(i) end
            if #out==4 then break end
        end
    end
    return table.concat(out)
end
function Desk.tick(p)
    local dirty=false
    for _,w in ipairs(p.windows) do
        if w.ready and p.clock>=w.ready then
            w.ready,w.warm=nil,true
            dirty=true
        end
    end
    return dirty
end
function Desk.at(p,x,y)
    local slot=slotAt(x,y)
    for i,loc in pairs(p.locations) do if loc==slot then return i end end
end
function Desk.arrange(p,sort)
    p.locations={}
    if sort then
        local fs=p.fs
        local query,order=fs.query,fs.sort
        fs.query,fs.sort=nil,"name"
        for n,i in ipairs(Disk.list(fs,104)) do p.locations[i]=Disk.slot(n-1) end
        fs.query,fs.sort=query,order
    else
        Disk.defaults(p)
    end
    Disk.layout(p)
end
return Desk
