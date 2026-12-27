-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/Highcastle.lua
--  Description: Edit a tile scene, test its platform physics from the desk.
-- =====================================================================================================================

local View=require("DeskView")
local Book=require("WebBook")
local Studio={}
local width,height,size=24,12,34
local kinds={"Stone","Pearl","Spikes","Spawn","Beacon","Eraser"}
local skies={"castle","sun","town","mist","gate","sky"}
local fields={"Gravity","Jump","Speed"}
local function cell(x,y) return y*width+x+1 end
local function replace(map,i,v) return map:sub(1,i-1)..v..map:sub(i+1) end
local function example(empty)
    local map=string.rep(".",width*height)
    local function put(x,y,v) map=replace(map,cell(x,y),v) end
    for x=0,23 do put(x,11,"1") end
    put(2,10,"4")
    if empty then put(21,10,"5") return map end
    for _,v in ipairs({{5,8,9},{10,13,7},{16,18,8},{20,23,6}}) do
        for x=v[1],v[2] do put(x,v[3],"1") end
    end
    for _,v in ipairs({{7,8},{12,6},{17,7},{21,5}}) do put(v[1],v[2],"2") end
    for _,x in ipairs({9,10,14,15,21}) do put(x,10,"3") end
    put(22,5,"5")
    return map
end
local function snapshot(e)
    return e.map..e.env..e.physics[1]..e.physics[2]..e.physics[3]
end
local function restore(e,s)
    if type(s)~="string" or #s~=width*height+4 or not s:match("^[.12345]+[1-6][1-9][1-9][1-9]$") then return false end
    local map=s:sub(1,-5)
    if not map:find("4") or not map:find("5") or map:match("4.*4") or map:match("5.*5") then return false end
    e.map,e.env,e.physics=map,tonumber(s:sub(-4,-4)),{tonumber(s:sub(-3,-3)),tonumber(s:sub(-2,-2)),tonumber(s:sub(-1))}
    return true
end
function Studio.init(p)
    local e={map=example(),env=1,physics={5,5,5},brush=1,undo={},redo={},log="Loaded World.rmscene"}
    p.edit=e
    restore(e,p.net.data.highcastle)
    e.saved=snapshot(e)
end
local function push(t,state)
    if #t>=48 then table.remove(t,1) end
    t[#t+1]=state
end
local function record(e)
    push(e.undo,snapshot(e))
    e.redo={}
end
local function save(p)
    local e=p.edit
    e.saved=snapshot(e)
    p.net.data.highcastle=e.saved
    Book.commit(p.net)
    e.log=p.net.failed and "Could not write book. Session copy kept." or
        p.net.slot==0 and "Saved in this preview." or "Saved Highcastle.rmproject"
end
local function start(p)
    local r={found={},score=0,total=0,deaths=0}
    if not restore(r,snapshot(p.edit)) then return end
    local at=r.map:find("4")-1
    r.startX,r.startY=at%width+.14,math.floor(at/width)+.13
    r.x,r.y,r.vy,r.vx=r.startX,r.startY,0,0
    r.total=select(2,r.map:gsub("2",""))
    p.run=r
end
local function paint(e,x,y)
    local i=cell(x,y)
    local v=e.brush==6 and "." or tostring(e.brush)
    local prev=e.map:sub(i,i)
    if prev==v then return false end
    if prev=="4" or prev=="5" then
        e.log="Move the spawn or beacon with its own brush."
        return true
    end
    if not e.stroke then record(e) e.stroke=true end
    if v=="4" or v=="5" then e.map=e.map:gsub(v,".") end
    e.map=replace(e.map,i,v)
    e.log=kinds[e.brush].."  ("..x..", "..y..")"
    return true
end
local function history(e,from,to)
    if #from==0 then return end
    push(to,snapshot(e))
    restore(e,table.remove(from))
    e.log="Scene restored."
end
function Studio.command(p,a)
    local e,r=p.edit,p.run
    if a=="play" then
        if r then p.run=nil else start(p) end
    elseif a=="retry" and r then start(p)
    elseif a=="pause" and r then r.paused=not r.paused
    elseif r then return
    elseif a=="save" then save(p)
    elseif a=="undo" then history(e,e.undo,e.redo)
    elseif a=="redo" then history(e,e.redo,e.undo)
    elseif a=="new" or a=="sample" or a=="open" then
        record(e)
        if a=="open" then restore(e,e.saved) e.log="Loaded last save. Undo to recover edits."
        else e.map=example(a=="new") e.log="Scene replaced. Undo to recover edits." end
    elseif a=="sky" then record(e) e.env=e.env%#skies+1 e.log="Sky changed."
    elseif a:match("^brush[1-6]$") then
        e.brush=tonumber(a:sub(-1))
        e.log="Brush  "..kinds[e.brush]
    elseif a:match("^tune[1-3][pm]$") then
        local i=tonumber(a:sub(5,5))
        local v=math.min(9,math.max(1,e.physics[i]+(a:sub(-1)=="p" and 1 or -1)))
        if v~=e.physics[i] then record(e) e.physics[i]=v e.log=fields[i].." set to "..v end
    elseif a=="canvas" then e.drawing=true e.stroke=nil end
end
-- The player is a .72 by .86 tile box. Resolve short swept steps on each axis.
local function overlaps(r,v)
    for y=math.floor(r.y),math.floor(r.y+.859) do
        for x=math.floor(r.x),math.floor(r.x+.719) do
            local i=cell(x,y)
            if y>=0 and y<height and r.map:sub(i,i)==v then return i,x,y end
        end
    end
end
local function simulate(r,h,axis,u)
    local physics=r.physics
    r.vx=r.vx+((3+physics[3]*.65)*axis-r.vx)*math.min(1,h*24)
    if r.buffer>0 and r.ground>0 then
        r.vy=-10-physics[2]*.95
        r.ground,r.buffer=0,0
        u.sound("tap")
    end
    r.ground,r.buffer=r.ground-h,r.buffer-h
    r.vy=math.min(17,r.vy+h*(16+physics[1]*3))
    r.x=math.max(0,math.min(width-.72,r.x+r.vx*h))
    local hit,x,y=overlaps(r,"1")
    if hit then r.x=r.vx>0 and x-.72 or x+1 r.vx=0 end
    r.y=r.y+r.vy*h
    hit,x,y=overlaps(r,"1")
    if hit then
        if r.vy>0 then r.y=y-.86 r.ground=.095 else r.y=y+1 end
        r.vy=0
    end
    if r.y>=height or overlaps(r,"3") then
        r.deaths=r.deaths+1
        r.x,r.y,r.vy,r.vx,r.ground=r.startX,r.startY,0,0,0
        u.sound("tap")
        return true
    end
    local i=overlaps(r,"2")
    if i and not r.found[i] then
        r.found[i]=true r.score=r.score+1
        u.sound("ping")
        return true
    end
    if overlaps(r,"5") and r.score==r.total then
        r.won=true u.sound("ping") return true
    end
end
function Studio.step(p,dt,u,x,y)
    local e,r=p.edit,p.run
    if not u.down then e.drawing,e.stroke=nil,nil end
    if not r then
        if not e.drawing or not x then return false end
        local col,row=math.floor((x-221)/size),math.floor((y-102)/size)
        if col>=0 and row>=0 and col<width and row<height then return paint(e,col,row) end
        return false
    end
    if r.paused or r.won then return false end
    local key,held=rm.input.wasKeyPressed,rm.input.isKeyDown
    if key("Space") or key("Up") or key("W") or rm.input.wasGamepadPressed("South") then r.buffer=.12 end
    r.buffer,r.ground=r.buffer or 0,r.ground or 0
    local axis=(held("Left") or held("A")) and -1 or (held("Right") or held("D")) and 1 or 0
    local stick=rm.input.leftStick()
    if axis==0 and math.abs(stick)>.25 then axis=stick end
    local changed=false
    local left=math.min(.1,dt)
    while left>0 and not r.won do
        local h=math.min(left,1/90)
        changed=simulate(r,h,axis,u) or changed
        left=left-h
    end
    return changed
end
function Studio.place(p,u)
    local r=p.run
    if r and p.windows[4].open and not p.windows[4].min then
        u.place("rmHero",math.floor(r.x*size),math.floor(r.y*size),1,1)
    end
end
local glyph={
    '<div class="rmLand"><div></div></div>',
    '<div class="rmPearl"><div></div></div>',
    '<div class="rmLava"><div></div></div>',
    '<div class="rmPilot"><div></div></div>',
    '<div class="rmGoal"><div></div></div>',
    '<div class="rmRubber"></div>'}
local function tool(a,label,active)
    return '<div class="rmTool'..(active and ' rmPicked' or '')..'" data-action="4:'..a..'">'..label..'</div>'
end
function Studio.draw(p,accepted)
    local r,e=p.run,p.edit
    local scene=r or e
    local tiles,brushes,controls={},{},{}
    for i=1,width*height do
        local k=tonumber(scene.map:sub(i,i))
        if k and not (r and (k==4 or r.found[i])) then
            tiles[#tiles+1]='<div class="rmBlock" style="left:'..((i-1)%width*size)..'px;top:'..
                (math.floor((i-1)/width)*size)..'px;">'..glyph[k]..'</div>'
        end
    end
    if r then
        tiles[#tiles+1]='<div id="rmHero" class="rmBlock">'..glyph[4]..'</div>'
        if r.won or r.paused then
            tiles[#tiles+1]='<div class="rmVictory">'..(r.won and "BEACON LIT" or "PAUSED")..'</div>'
        end
    else
        for i=1,width-1 do tiles[#tiles+1]='<div class="rmV" style="left:'..i*size..'px;"></div>' end
        for i=1,height-1 do tiles[#tiles+1]='<div class="rmH" style="top:'..i*size..'px;"></div>' end
    end
    for i,name in ipairs(kinds) do
        brushes[i]=tool("brush"..i,'<div class="rmIcon">'..glyph[i]..'</div><span>'..name..'</span>',not r and e.brush==i)
    end
    for i,name in ipairs(fields) do
        controls[i]='<div class="rmField">'..name..'</div><div class="row">'..tool("tune"..i.."m","−")..
            '<div class="rmNumber">'..scene.physics[i]..'</div>'..tool("tune"..i.."p","+")..'</div>'
    end
    local tools=r and tool("retry","Restart")..tool("pause",r.paused and "Resume" or "Pause") or
        tool("new","New")..tool("open","Revert")..tool("save","Save")..tool("undo","Undo")..tool("redo","Redo")
    return View.html("studio",{dirty=e.saved~=snapshot(e) and "  *" or "",tools=tools,
        mode=r and "Playtest" or "Scene",
        scene=skies[scene.env],tiles=table.concat(tiles),brushes=table.concat(brushes),controls=table.concat(controls),
        live=r and "testing" or "",play=r and "Stop" or "Play",
        status=r and ("Pearls   "..r.score.." / "..r.total.."        Deaths   "..r.deaths) or "Grid    24 × 12",
        log=r and (r.won and "Level cleared. Restart or stop to return to editing." or "Move with A / D. Jump with Space. Get every pearl and touch the beacon.") or e.log,
        details=accepted and "Unknown player joined (7 of 6)" or "Voice connected · "..(p.room==1 and "Taco Bell Advisory Group" or "Palmer Poo TV")})
end
return Studio
