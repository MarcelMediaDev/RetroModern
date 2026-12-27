-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/Notepad.lua
--  Description: Edit book-local notes and keep unfinished drafts available between windows.
-- =====================================================================================================================

local Disk=require("DeskDrive")
local html=require("DeskView").html
local Pad={}
local symbols={Space="  ",Minus="-_",Equals="=+",LeftBracket="[{",RightBracket="]}",Backslash="\\|",
    Semicolon=";:",Apostrophe="'\"",Grave="`~",Comma=",<",Period=".>",Slash="/?"}
for i=0,9 do symbols["Num"..i]=tostring(i)..(")!@#$%^&*("):sub(i+1,i+1) end
local function change(t,s,pos,undo)
    if undo then t.undo={t.text,t.pos} end
    t.text,t.pos,t.all=s,pos,nil
    return true
end
-- The drive has its own clipboard. Nothing here reads the player's clipboard.
function Pad.type(p,t,limit,multi)
    local key,down=rm.input.wasKeyPressed,rm.input.isKeyDown
    local ctrl=down("LeftCtrl") or down("RightCtrl")
    local shift=down("LeftShift") or down("RightShift")
    local s,i=t.text,t.pos
    local ch
    if ctrl then
        if key("A") then t.all=true return true
        elseif key("Z") and t.undo then return change(t,t.undo[1],t.undo[2],true)
        elseif key("C") or key("X") then
            if t.all then
                p.textCopy=s
                if key("X") then return change(t,"",0,true) end
            end
            return true
        elseif key("V") and p.textCopy then ch=multi and p.textCopy or p.textCopy:gsub("%c"," ")
        else return false end
    elseif key("Backspace") or key("Delete") then
        if t.all then return change(t,"",0,true) end
        local at=key("Backspace") and i or i+1
        if at<=0 or at>#s then return true end
        return change(t,s:sub(1,at-1)..s:sub(at+1),at-1,true)
    elseif key("Home") or key("End") or key("Left") or key("Right") or key("Up") or key("Down") then
        local start=s:sub(1,i):match(".*\n()") or 1
        local stop=s:find("\n",i+1,true) or #s+1
        if key("Home") then i=start-1 elseif key("End") then i=stop-1
        elseif key("Up") then i=math.min(start-2,(s:sub(1,start-2):match(".*\n()") or 1)+i-start)
        elseif key("Down") then i=math.min((s:find("\n",stop+1,true) or #s+1)-1,stop+i-start+1)
        elseif key("Left") then i=t.all and 0 or i-1 else i=t.all and #s or i+1 end
        return change(t,s,math.max(0,math.min(i,#s)))
    elseif multi and key("Enter") then ch="\n"
    elseif multi and key("Tab") then ch="    "
    else
        for code=65,90 do
            local k=string.char(code)
            if key(k) then ch=shift and k or k:lower() break end
        end
        if not ch then
            for k,v in pairs(symbols) do if key(k) then ch=shift and v:sub(2) or v:sub(1,1) break end end
        end
    end
    if not ch then return false end
    local a,b=t.all and "" or s:sub(1,i),t.all and "" or s:sub(i+1)
    ch=ch:sub(1,limit-#a-#b)
    return change(t,a..ch..b,#a+#ch,true)
end
function Pad.open(p,id)
    p.drafts=p.drafts or {}
    local n=p.fs.nodes[id]
    local text=n and n.body or ""
    p.pad=p.drafts[id or 0] or {text=text,pos=#text,id=id}
    p.drafts[id or 0]=p.pad
    p.pad.status=nil
end
function Pad.title(p)
    local t=p.pad
    local n=p.fs.nodes[t.id]
    return ((n and n.body or "")~=t.text and "* " or "")..(n and n.name or "Untitled").."  -  Notepad"
end
function Pad.save(p,dir,name)
    local t=p.pad
    local n=p.fs.nodes[t.id]
    local id=Disk.write(p,not name and t.id or nil,dir or n.dir,name or n.name,"note",t.text)
    if id then
        if not t.id then p.drafts[0]=nil end
        if t.id and t.id~=id then p.drafts[t.id]=nil end
        t.id,t.status=id,p.net.failed and "Book unavailable" or "Saved"
        p.drafts[id]=t
        return true
    end
    t.status=p.fs.error
end
-- Rounded advances for the desktop's bundled Lato Regular at 25px.
-- Use the same breaks for drawing, scrolling and placing the insertion point.
local widths={6,7,9,15,15,20,18,5,7,7,11,15,6,9,6,11,15,15,15,15,15,15,15,15,15,15,6,7,15,15,15,11,
    21,17,16,17,19,14,14,18,19,7,11,17,13,23,19,20,15,20,16,14,15,18,17,26,16,16,15,8,11,8,15,11,
    10,12,14,12,14,13,9,13,14,6,6,13,6,21,14,14,14,14,9,11,9,14,13,20,12,13,11,8,6,8,15}
local function advance(text,i) return widths[text:byte(i)-31] or 14 end
function Pad.click(t,x,y)
    local row=t.rows[math.floor((y-48)/32)+1]
    t.all,t.pos=nil,#t.text
    if not row then return end
    local left=15
    t.pos=row.at
    for i=1,#row.value do
        local w=advance(row.value,i)
        if x<left+w/2 then break end
        left,t.pos=left+w,t.pos+1
    end
end
function Pad.draw(p)
    local t=p.pad
    local before=t.text:sub(1,t.pos)
    local _,line=before:gsub("\n","")
    local col=#(before:match("[^\n]*$"))+1
    local lines,active={},1
    local start,width=1,0
    for i=1,#t.text+1 do
        local last=i>#t.text or t.text:byte(i)==10
        local w=not last and advance(t.text,i) or 0
        if last or width+w>1150 then
            if start-1<=t.pos then active=#lines+1 end
            lines[#lines+1]={value=t.text:sub(start,i-1),at=start-1}
            start,width=last and i+1 or i,0
        end
        width=width+w
    end
    t.first=math.max(1,math.min(t.first or 1,active),active-14)
    local visible={}
    t.rows={}
    for i=t.first,math.min(#lines,t.first+14) do
        local row=lines[i]
        t.rows[#visible+1]=row
        visible[#visible+1]=row.value
    end
    local content=table.concat(visible,"\n")
    local caret=t.pos-lines[active].at
    for i=t.first,active-1 do caret=caret+#lines[i].value+1 end
    return html("pad",{before=content:sub(1,caret),after=content:sub(caret+1),line=line+1,col=col,count=#t.text,
        selected=t.all and "marked" or "",status=t.status or (Pad.title(p):sub(1,1)=="*" and "Modified" or "UTF-8")})
end
return Pad
