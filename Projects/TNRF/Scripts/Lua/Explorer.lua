-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/Explorer.lua
--  Description: Browse the fictional drive, dispatch documents and handle pointer and keyboard file operations.
-- =====================================================================================================================

local html=require("DeskView").html
local Disk=require("DeskDrive")
local Pad=require("Notepad")
local Web=require("NightWeb")
local Explorer={}
local roots={104,105,103,101,102,106}
local icons={"pc-jobs","pc-txt","pc-folder","pc-cloud","pc-project","pc-err"}
local kind=Disk.kind
local function shorten(s,n) return #s>n and s:sub(1,n-3).."..." or s end
local function field(t) return t.text:sub(1,t.pos).."|"..t.text:sub(t.pos+1) end

function Explorer.draw(p)
    local f=p.fs
    Disk.refresh(p)
    local ids=Disk.list(f,f.dir)
    local rows,places={},{}
    for j,id in ipairs(roots) do
        places[j]=html("place",{id=id,name=f.nodes[id].name,icon=icons[j],top=158+49*(j-1),
            state=Disk.inside(f,f.dir,id) and "active" or ""})
    end
    for j=1,9 do
        local id=ids[f.offset+j]
        if not id then break end
        local n=f.nodes[id]
        rows[j]=html("file",{id=id,name=shorten(n.name,28),top=156+47*(j-1),icon=n.icon,kind=kind(n),
            state=id==f.sel and "active" or "",cut=id==f.clip and not f.copy and "dim" or ""})
    end
    local folder=f.nodes[f.dir]
    -- Keep the current directory and nearest ancestors visible even in deep trees.
    local crumbs={}
    local parent=folder
    local limit=48
    for depth=1,4 do
        if not parent or limit<6 then break end
        local label=shorten(parent.name,limit)
        table.insert(crumbs,1,html("crumb",{id=parent.id,name=label}))
        limit=limit-#label-4
        parent=f.nodes[parent.dir]
    end
    local n=f.nodes[f.sel]
    local bin=f.dir==106
    local status=f.error or (f.clip and f.nodes[f.clip] and (f.copy and "Copied   " or "Cut   ")..f.nodes[f.clip].name)
    return html("files",{rows=table.concat(rows),places=table.concat(places),path=table.concat(crumbs),root=parent and "..." or "This PC",
        search=f.search and field(f.search) or f.query or ("Search "..shorten(folder.name,18)),
        byName=f.sort=="name" and (f.desc and " ↓" or " ↑") or "",
        byType=f.sort=="type" and (f.desc and " ↓" or " ↑") or "",
        paging=#ids>9 and "" or "hidden",
        name=n and n.name or #ids==0 and "Empty folder" or folder.name,kind=n and kind(n) or "",
        icon=n and n.icon or "luma-pc-folder.png",preview=n and (n.body and "paper" or n.wall and "photo" or "") or "",
        body=n and shorten(n.body or "",145) or "",verb=bin and "Restore" or n and n.wall and (p.wall==n.wall and "Current wallpaper" or "Set as wallpaper") or "Open",
        visible=n and "" or "hidden",empty=#ids==0 and "" or "hidden",del=bin and "Empty bin" or "Delete",
        count=#ids..(#ids==1 and " item" or " items"),page=math.floor(f.offset/9)+1,pages=math.max(1,math.ceil(#ids/9)),status=status or (n and "1 selected" or "")})
end
function Explorer.open(p,id)
    local f=p.fs
    local n=f.nodes[id]
    if not n then return end
    if n.dir==106 then
        local to=n.prior
        Disk.transfer(p,id,to and f.nodes[to] and not Disk.inside(f,to,106) and to or 105,false)
        return
    end
    if Disk.inside(f,id,106) then return end
    local dir=Disk.target(f,id)
    if dir then Disk.cd(f,dir) return "launch6" end
    local k=n.kind
    if Disk.tracked(n) then
        for i,v in ipairs(p.history) do if v==id then table.remove(p.history,i) break end end
        table.insert(p.history,1,id)
        p.history[5]=nil
    end
    if k=="pic" then return "wall"..n.wall
    elseif k=="note" then Pad.open(p,id) return "launch10"
    elseif k=="clip" then Web.go(p.services[8],"sloptube/bridge") return "launch8"
    elseif k=="web" or k=="receipt" then
        Web.go(p,k=="web" and n.ref or "gander/file"..n.ref)
        return "launch2"
    elseif k=="project" then p.run=nil return "launch4"
    elseif k=="zip" then return n.ref==10 and "launch4" or "launch3"
    else return k end
end

local function hit(f,x,y)
    if not x or x<0 or y<0 or y>632 or x>1280 then return end
    if x<225 and y>=158 and y<452 then return roots[1+math.floor((y-158)/49)] end
    if x>=225 and x<912 and y>=156 and y<579 then
        return Disk.list(f,f.dir)[f.offset+1+math.floor((y-156)/47)]
    end
end
function Explorer.dropTarget(p,x,y)
    return Disk.target(p.fs,hit(p.fs,x,y)) or p.fs.dir
end
function Explorer.context(p,u,desk,id,x,y)
    local f=p.fs
    f.search,f.drag,f.error=nil,nil,nil
    if not desk then
        id=hit(f,x,y)
        if id and f.nodes[id].dir~=0 then f.sel=id end
    end
    p.menu="context"
    f.ctx={x=math.floor(math.min(982,u.mouseX)),y=math.floor(u.mouseY),
        dir=desk and 104 or f.dir,id=id,desk=desk}
end
function Explorer.popup(p)
    local f=p.fs
    if p.menu=="prompt" then
        local t=f.prompt
        return html("prompt",{title=t.title,info=f.error or "Marcel   ›   "..f.nodes[t.dir].name,
            text=t.empty and "Permanently remove created items?" or field(t),
            state=t.all and "marked" or "",submit=t.empty and "Empty bin" or t.save and "Save" or "OK"})
    end
    if p.menu=="context" then
        local c=f.ctx
        local n=f.nodes[c.id]
        local rows={}
        local function add(action,name,key)
            rows[#rows+1]=html("choice",{action=action,name=name,key=key or ""})
        end
        if n then
            add("drive:open",n.dir==106 and "Restore" or "Open","Enter")
            if not n.fixed and n.dir~=106 then
                add("drive:cut","Cut","Ctrl + X")
                add("drive:copy","Copy","Ctrl + C")
                add("drive:rename","Rename","F2")
                add("drive:delete","Move to bin","Del")
            end
        end
        if c.dir~=106 and (not n or Disk.target(f,c.id) and Disk.target(f,c.id)~=106) then
            if f.clip then add("drive:paste","Paste","Ctrl + V") end
            add("drive:folder","New folder","Ctrl Shift N")
            add("drive:note","Text document","Ctrl + N")
        elseif c.dir==106 or n and n.kind=="recycle" then add("drive:empty","Empty bin") end
        if not n and c.desk then
            add("sortdesk","Arrange by name")
            add("resetdesk","Restore layout")
            add("processes","Task Manager")
            add("personal","Personalise")
        end
        return html("context",{x=c.x,y=math.min(c.y,640-#rows*42),rows=table.concat(rows)})
    end
    if f.drag and f.drag.active then return html("dragfile",{name=f.nodes[f.drag.id].name}) end
end
local function prompt(p,dir,action,id)
    local f=p.fs
    local n=f.nodes[id]
    local title=({folder="New folder",note="New text document",rename="Rename",save="Save as",empty="Empty Recycle Bin"})[action]
    local name=action=="rename" and n.name or Disk.name(f,dir,action=="folder" and "New folder" or "Untitled.txt")
    f.prompt={title=title,dir=dir,id=action=="rename" and id or nil,text=name,pos=#name,all=true,
        save=action=="save",empty=action=="empty",kind=action=="folder" and "folder" or "note"}
    f.error,p.menu=nil,"prompt"
end
local function submit(p)
    local f=p.fs
    local t=f.prompt
    f.error=nil
    if t.empty then Disk.empty(p)
    else
        local name=t.text
        if t.kind=="note" and not t.id and not name:find(".",1,true) and name~="" then name=name..".txt" end
        if t.save then
            if not Pad.save(p,t.dir,name) then p.menu="prompt" end
        else
            local id=Disk.write(p,t.id,t.dir,name,t.kind,not t.id and t.kind=="note" and "" or nil)
            if not id then p.menu="prompt" return end
            if t.dir==104 then p.pick=id end
            if not t.id and t.kind=="note" then return Explorer.open(p,id) end
        end
    end
end

function Explorer.command(p,a,u,context,x,y)
    local f=p.fs
    local id,dir=f.sel,f.dir
    if context then id,dir=context.id,context.dir end
    f.search,f.error=nil,nil
    if context and (a=="paste" or a=="folder" or a=="note") then dir=Disk.target(f,id) or dir end
    local num=tonumber(a:match("(%d+)$"))
    local n=f.nodes[id]
    if a=="submit" then return submit(p)
    elseif a=="blank" then f.sel,f.click=nil,nil
    elseif a:match("^cd%d") then Disk.cd(f,num)
    elseif a:match("^pick%d") then
        if f.sel==num and f.click and p.clock-f.click<.47 then
            f.click=nil
            return Explorer.open(p,num)
        end
        f.sel,f.click=num,p.clock
        if u.mouseX and not f.nodes[num].fixed and dir~=106 then
            f.drag={id=num,x=u.mouseX,y=u.mouseY}
        end
    elseif a=="open" then return Explorer.open(p,id)
    elseif a=="up" then Disk.cd(f,f.nodes[dir].dir)
    elseif a=="back" or a=="ahead" then Disk.cd(f,table.remove(f[a]),a)
    elseif a=="search" then f.search={text=f.query or "",pos=#(f.query or ""),all=true}
    elseif a=="sort" or a=="type" then
        local field=a=="sort" and "name" or "type"
        f.desc=f.sort==field and not f.desc
        f.sort=field
        Disk.select(f,id)
    elseif a=="next" or a=="prev" or a=="down" or a=="prior" then
        local ids=Disk.list(f,dir)
        local index=1
        for j,v in ipairs(ids) do if id==v then index=j break end end
        local nextIndex=a=="next" and f.offset+10 or a=="prev" and f.offset-8 or a=="down" and index+1 or index-1
        if ids[nextIndex] then Disk.select(f,ids[nextIndex]) end
    elseif a=="delete" and dir==106 or a=="empty" then prompt(p,106,"empty")
    elseif a=="folder" or a=="note" or a=="rename" and n and not n.fixed then
        if dir~=106 then prompt(p,dir,a,id) end
    elseif a=="paste" and f.clip then
        if Disk.transfer(p,f.clip,dir,f.copy) and not f.copy then f.clip=nil end
    elseif a=="delete" then Disk.transfer(p,id,106,false) p.pick=nil
    elseif (a=="cut" or a=="copy") and n and not n.fixed and dir~=106 then
        f.clip,f.copy=id,a=="copy"
    elseif a=="newpad" then Pad.open(p)
    elseif a=="save" or a=="saveas" then
        local doc=f.nodes[p.pad.id]
        if a=="save" and doc and not Disk.inside(f,doc.id,106) then Pad.save(p)
        else prompt(p,doc and not Disk.inside(f,doc.id,106) and doc.dir or 105,"save") end
    elseif a=="show" then
        local doc=f.nodes[p.pad.id]
        if doc and not Disk.inside(f,doc.id,106) then Disk.cd(f,doc.dir) Disk.select(f,doc.id)
        else Disk.cd(f,105) end
        return "launch6"
    elseif a=="edit" and y then
        Pad.click(p.pad,x,y)
    elseif a=="undo" and p.pad.undo then
        local t=p.pad
        t.text,t.pos,t.undo,t.all,t.status=t.undo[1],t.undo[2],{t.text,t.pos},nil,nil
    elseif a=="alltext" then p.pad.all=true end
end

function Explorer.drag(p,u,x,y)
    local f=p.fs
    local d=f.drag
    if not d then return false end
    if not u.down then
        f.drag=nil
        if not d.active then return false end
        f.click=nil
        local dest=Disk.target(f,hit(f,x,y))
        if not dest and x and (x<0 or y< -42 or x>1280 or y>632) and u.mouseY<658 then dest=104 end
        if dest then Disk.transfer(p,d.id,dest,false) end
        return true
    elseif u.mouseX and math.abs(u.mouseX-d.x)+math.abs(u.mouseY-d.y)>7 then
        if not d.active then d.active=true return true end
        u.place("dragFile",u.mouseX+8,u.mouseY+8,1,1)
    end
    return false
end

function Explorer.keys(p)
    local key,down,pad=rm.input.wasKeyPressed,rm.input.isKeyDown,rm.input.wasGamepadPressed
    local ctrl=down("LeftCtrl") or down("RightCtrl")
    local f=p.fs
    local ok=key("Enter") or pad("South")
    if p.menu=="prompt" then
        if ok then return "drive:submit" end
        if key("Escape") or pad("East") then return "drive:cancel" end
        if not f.prompt.empty and Pad.type(p,f.prompt,36) then f.error=nil return "refresh" end
        return "consume"
    end
    if p.menu=="context" and key("Escape") then return "drive:cancel" end
    if p.menu=="context" then
        if ok and f.ctx.id then return "drive:open" end
        if key("F2") and f.ctx.id then return "drive:rename" end
        if not ctrl then return end
    end
    if p.menu and p.menu~="context" then return end
    if p.page==10 and not p.dock and not p.menu then
        if ctrl and key("S") then return (down("LeftShift") or down("RightShift")) and "pad:saveas" or "pad:save" end
        if ctrl and key("N") then return "pad:newpad" end
        if ctrl and key("O") then return "pad:show" end
        if Pad.type(p,p.pad,2048,true) then p.pad.status=nil return "refresh" end
        return
    end
    if p.page~=6 and not p.dock and not p.menu then return end
    if not p.dock and f.search then
        if ok then f.search=nil return "refresh" end
        if key("Escape") or pad("East") then f.search,f.query=nil,nil Disk.select(f) return "refresh" end
        if Pad.type(p,f.search,21) then f.query=f.search.text Disk.select(f) return "refresh" end
        return "consume"
    end
    if ctrl then
        if key("N") then return (down("LeftShift") or down("RightShift")) and "drive:folder" or "drive:note" end
        if key("X") then return "drive:cut" end
        if key("C") then return "drive:copy" end
        if key("V") then return "drive:paste" end
        if key("F") and not p.dock then return "drive:search" end
    end
    if key("F2") then return "drive:rename" end
    if key("Delete") then return f.dir==106 and not p.dock and "consume" or "drive:delete" end
    if p.dock then return end
    local _,wheel=rm.input.mouseWheel()
    if wheel>0 then return "drive:prev" elseif wheel<0 then return "drive:next" end
    if key("PageUp") then return "drive:prev" end
    if key("PageDown") then return "drive:next" end
    if key("Backspace") and f.nodes[f.dir].dir~=0 then return "drive:up" end
    local forward=key("Right") or key("D") or pad("DpadRight")
    if forward or key("Left") or key("A") or pad("DpadLeft") then
        local root=f.dir
        while f.nodes[root].dir~=0 do root=f.nodes[root].dir end
        return "drive:cd"..(101+(root-101+(forward and 1 or -1))%6)
    end
    if key("Down") or key("S") or pad("DpadDown") then return "drive:down" end
    if key("Up") or key("W") or pad("DpadUp") then return "drive:prior" end
    if ok or key("E") or key("Space") then return "drive:open" end
end
return Explorer
