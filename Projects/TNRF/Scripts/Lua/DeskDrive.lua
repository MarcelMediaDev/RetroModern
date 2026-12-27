-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/DeskDrive.lua
--  Description: Keep the desktop, Explorer and Notepad on one bounded, book-local drive.
-- =====================================================================================================================

local Book=require("WebBook")
local Disk={desktop=104,bin=106,columns=14,rows=8,pinBase=1000}
function Disk.slot(index)
    return index//Disk.rows+index%Disk.rows*Disk.columns
end

function Disk.defaults(p)
    p.locations={}
    for row,id in ipairs({32,2,3,4,33,8,7}) do p.locations[id]=Disk.slot(row-1) end
end
local first,last=201,280
local paths={"Pictures","Projects","Downloads","Desktop","Documents","Recycle Bin"}
local function node(fs,id,dir,name,kind,icon,ref)
    local n={id=id,dir=dir,name=name,kind=kind,icon=icon,ref=ref}
    fs.nodes[id]=n
    return n
end
local function key(id,k) return "pc"..k..id end
local function valid(s)
    return type(s)=="string" and #s<=36 and s:match("%S") and not s:find('[%c/\\:*?"<>|]') and not s:find("[. ]$")
end
local function folder(fs,id) return fs.nodes[id] and fs.nodes[id].kind=="folder" end
function Disk.inside(fs,id,dir)
    for _=1,100 do
        if id==dir then return true end
        local n=fs.nodes[id]
        if not n then return false end
        id=n.dir
    end
    return true
end
local function available(fs,dir,name,except)
    for id,n in pairs(fs.nodes) do
        if n.dir==dir and n.name:lower()==name:lower() and id~=except then return false end
    end
    return true
end
function Disk.name(fs,dir,name)
    if available(fs,dir,name) then return name end
    local ext=name:match("(%.[%w]+)$") or ""
    if #ext>24 then ext="" end
    for i=2,200 do
        local v=name:sub(1,math.min(#name-#ext,30-#ext)).." ("..i..")"..ext
        if available(fs,dir,v) then return v end
    end
end
function Disk.refresh(p)
    local fs=p.fs
    for i=1,3 do
        local file=p.net.data["file"..i]
        if file then
            local n=node(fs,62+i,103,file,"receipt","luma-pc-txt.png",i)
            n.body=p.net.data["note"..i] or ""
            n.fixed=true
        end
    end
end
function Disk.target(fs,id)
    local n=fs.nodes[id]
    if not n then return end
    if n.kind=="folder" then return id end
    if n.kind=="recycle" then return 106 end
    if n.kind:match("^folder%d$") then return 100+tonumber(n.kind:sub(-1)) end
end
function Disk.layout(p)
    local used={}
    local fs=p.fs
    for id,slot in pairs(p.locations) do
        local n=fs.nodes[id]
        if not n or n.dir~=104 or used[slot] then p.locations[id]=nil else used[slot]=true end
    end
    for i=1,last do
        local n=fs.nodes[i]
        if n and n.dir==104 and not p.locations[i] then
            for slot=0,Disk.columns*Disk.rows-1 do
                local s=Disk.slot(slot)
                if not used[s] then p.locations[i]=s used[s]=true break end
            end
        end
    end
end
function Disk.init(p,items)
    local fs={nodes={},dir=101,sel=40,offset=0,back={},ahead={},sort="id"}
    p.fs=fs
    for i,name in ipairs(paths) do node(fs,100+i,0,name,"folder","luma-pc-folder.png").fixed=true end
    Disk.defaults(p)
    for i,f in ipairs(items) do
        local kind=f[4]
        if kind=="library" or i==16 then kind="folder" end
        local n=node(fs,i,f[1],f[2],kind,kind=="pic" and f[3]..".png" or "luma-"..f[3]..".png",i)
        if kind=="note" then n.body=f[7] end
        if kind=="pic" then n.wall=f[7] end
        n.date=f[5] and kind~="clip" and f[5] or "Desktop"
    end
    node(fs,31,105,"Notepad","launch10","luma-notes.png")
    node(fs,32,104,"Recycle Bin","recycle","desk-bin.png").fixed=true
    node(fs,33,104,"League of Rejects","launch11","luma-rejects.png")
    local pics={"The Severn","After Hours","Highcastle","Foregate Street","Cathedral","After Rain"}
    for i,pic in ipairs({"wall","sky","gate","station","town","rain"}) do
        node(fs,39+i,101,pics[i]..".png","pic",pic..".png").wall=i
    end
    node(fs,50,102,"Highcastle.rmproject","project","luma-studio.png").fixed=true
    node(fs,51,102,"Chip Run.exe","launch3","luma-arcade.png")
    node(fs,52,102,"Spin test.exe","cabinet","luma-arcade.png")
    for i,name in ipairs({"Late edition","Rental shortlist","Reward card"}) do
        node(fs,59+i,103,name..".url","web","luma-web.png",i)
    end
    node(fs,70,105,"Ideas","folder","luma-pc-folder.png")
    node(fs,71,70,"pitch.txt","note","luma-pc-txt.png").body="You play a bloke on his computer.\n\nPublisher wants to know what happens next.\nSo do I."
    node(fs,72,105,"shopping.txt","note","luma-pc-txt.png").body="Milk\nFilament\nA longer cable for the short cable"
    Disk.refresh(p)
    local d=p.net.data
    for i=first,last do
        local origin=d[key(i,"Source")]
        if type(origin)=="number" and valid(d[key(i,"Name")]) then
            local src=origin<first and fs.nodes[origin]
            if origin==0 or origin==-1 or src then
                local n=node(fs,i,105,"",src and src.kind or origin==0 and "folder" or "note",
                    src and src.icon or origin==0 and "luma-pc-folder.png" or "luma-pc-txt.png",src and src.ref)
                n.origin,n.wall=origin,src and src.wall
            end
        end
    end
    for i=1,last do
        local n=fs.nodes[i]
        if n and not n.fixed then
            local name,dir,body,prior=d[key(i,"Name")],d[key(i,"Dir")],d[key(i,"Text")],d[key(i,"Prior")]
            if valid(name) then n.name=name end
            if n.kind=="note" and type(body)=="string" then n.body=body end
            if folder(fs,dir) and not Disk.inside(fs,dir,i) then n.dir=dir end
            if folder(fs,prior) then n.prior=prior end
        end
    end
    Disk.layout(p)
    Disk.select(fs)
end
function Disk.pinnedNode(p,pin)
    if pin and pin>Disk.pinBase then
        local id=pin-Disk.pinBase
        if not Disk.inside(p.fs,id,106) then return p.fs.nodes[id] end
    end
end
function Disk.savePins(p)
    p.net.data.pcPins=table.concat(p.pins,",")
    Book.commit(p.net)
end
local function commit(p,changed)
    local d=p.net.data
    for _,n in ipairs(changed) do
        local i=n.id
        d[key(i,"Dir")],d[key(i,"Name")],d[key(i,"Prior")]=n.dir,n.name,n.prior
        d[key(i,"Source")],d[key(i,"Text")]=n.origin,n.body
    end
    Disk.layout(p)
    -- Forget deleted targets before their file IDs can be reused.
    for i=#(p.pins or {}),1,-1 do
        if p.pins[i]>Disk.pinBase and not Disk.pinnedNode(p,p.pins[i]) then
            table.remove(p.pins,i)
            d.pcPins=table.concat(p.pins,",")
        end
    end
    Book.commit(p.net)
    if p.net.failed then p.fs.error="Book write failed. Changes are in memory only." end
end
local labels={note="Text document",zip="ZIP archive",pic="PNG image",web="Internet shortcut",clip="Video shortcut",
    project="Studio project",receipt="Receipt",folder="File folder"}
function Disk.kind(n) return labels[n.kind] or "Shortcut" end
function Disk.tracked(n) return labels[n.kind]~=nil end
function Disk.list(fs,dir)
    local result={}
    local search=fs.query and fs.query:lower() or ""
    for id,n in pairs(fs.nodes) do
        if n.dir==dir and (search=="" or n.name:lower():find(search,1,true)) then result[#result+1]=id end
    end
    table.sort(result,function(a,b)
        if fs.sort=="name" or fs.sort=="type" then
            local left,right=fs.nodes[a],fs.nodes[b]
            if fs.desc then left,right=right,left end
            if fs.sort=="type" and Disk.kind(left)~=Disk.kind(right) then
                return Disk.kind(left)<Disk.kind(right)
            end
            local x,y=left.name:lower(),right.name:lower()
            if x~=y then return x<y end
        end
        -- Keep the wallpaper and project libraries first in their default view.
        if fs.sort=="id" and (a<34)~=(b<34) then return b<34 end
        return a<b
    end)
    return result
end
function Disk.select(fs,id)
    local rows=Disk.list(fs,fs.dir)
    local index=1
    for i,v in ipairs(rows) do if v==id then index=i break end end
    fs.sel=rows[index]
    fs.offset=math.floor((index-1)/9)*9
end
function Disk.cd(fs,id,mode)
    if not folder(fs,id) then return end
    if fs.dir~=id then
        local stack=mode=="back" and fs.ahead or fs.back
        if not mode then fs.ahead={} end
        stack[#stack+1]=fs.dir
        if #stack>32 then table.remove(stack,1) end
    end
    fs.dir,fs.query,fs.click,fs.error=id,nil,nil,nil
    Disk.select(fs)
end
local function free(fs,count)
    local ids={}
    for i=first,last do if not fs.nodes[i] then ids[#ids+1]=i end end
    if #ids>=count then return ids end
    fs.error="Drive full. Empty the Recycle Bin to make space."
end
local function room(fs,dir)
    if dir~=104 then return true end
    local count=0
    for _,n in pairs(fs.nodes) do if n.dir==104 then count=count+1 end end
    if count<Disk.columns*Disk.rows then return true end
    fs.error="The desktop grid is full."
end
local function space(fs,size,except)
    for id,n in pairs(fs.nodes) do
        if id~=except and n.kind=="note" then size=size+#(n.body or "") end
    end
    if size<=24000 then return true end
    fs.error="Not enough space for this text."
end
function Disk.write(p,id,dir,name,kind,text)
    local fs=p.fs
    if text and not space(fs,#text,id) then return end
    if not valid(name) then fs.error="Use a valid name of 1 to 36 characters." return end
    if not available(fs,dir,name,id) then fs.error="That name is already taken." return end
    if not folder(fs,dir) or Disk.inside(fs,dir,106) then fs.error="Restore the folder before editing it." return end
    local n=fs.nodes[id]
    if not id then
        local ids=free(fs,1)
        if not ids or not room(fs,dir) then return end
        n=node(fs,ids[1],dir,name,kind,kind=="note" and "luma-pc-txt.png" or "luma-pc-folder.png")
        n.origin=kind=="note" and -1 or 0
    elseif not n or n.fixed then return end
    n.name=name
    if text~=nil then n.body=text end
    commit(p,{n})
    if fs.dir==dir then fs.query=nil Disk.select(fs,n.id) end
    return n.id
end
function Disk.transfer(p,id,dir,copy)
    local fs=p.fs
    local n=fs.nodes[id]
    if not n or n.fixed or not folder(fs,dir) then return end
    if n.dir==106 and dir~=106 and dir==n.prior and Disk.inside(fs,dir,id) then dir=105 end
    if Disk.inside(fs,dir,id) then fs.error="A folder cannot go inside itself." return end
    if n.dir==dir and not copy then return end
    if not room(fs,dir) then return end
    if dir~=106 and Disk.inside(fs,dir,106) then fs.error="Restore the folder first." return end
    local changed={}
    if copy then
        if dir==106 then fs.error="Move items to the bin instead." return end
        local group={id}
        local index=1
        while group[index] do
            for i,v in pairs(fs.nodes) do if v.dir==group[index] then group[#group+1]=i end end
            index=index+1
        end
        local size=0
        for _,src in ipairs(group) do size=size+#(fs.nodes[src].body or "") end
        if not space(fs,size) then return end
        local ids=free(fs,#group)
        if not ids then return end
        local parents={}
        for j,src in ipairs(group) do
            local v=fs.nodes[src]
            local to=j==1 and dir or parents[v.dir]
            local c=node(fs,ids[j],to,Disk.name(fs,to,v.name),v.kind,v.icon,v.ref)
            c.body,c.wall,c.origin=v.body,v.wall,v.origin or v.id
            parents[src]=c.id
            changed[#changed+1]=c
        end
    else
        if dir==106 then n.prior=n.dir
        else n.name=Disk.name(fs,dir,n.name) n.prior=nil end
        n.dir=dir
        changed[1]=n
    end
    commit(p,changed)
    fs.query=nil
    if Disk.inside(fs,fs.dir,106) then fs.dir=106 end
    if p.pick and not p.locations[p.pick] then p.pick=nil end
    Disk.select(fs,changed[1].id)
    return true
end
function Disk.empty(p)
    local fs=p.fs
    local ids={}
    for i in pairs(fs.nodes) do
        if i>=first and Disk.inside(fs,i,106) then ids[#ids+1]=i end
    end
    for i,n in pairs(fs.nodes) do
        if i<first and n.dir>=first and Disk.inside(fs,i,106) then
            fs.error="Restore folders containing original files first."
            return
        end
    end
    for _,i in ipairs(ids) do
        fs.nodes[i]=nil
        for _,v in ipairs({"Dir","Name","Prior","Source","Text"}) do p.net.data[key(i,v)]=nil end
        if p.pad and p.pad.id==i then p.pad.id=nil p.drafts[0]=p.pad end
        if p.drafts then p.drafts[i]=nil end
        for j=#p.history,1,-1 do if p.history[j]==i then table.remove(p.history,j) end end
    end
    fs.clip,fs.back,fs.ahead=nil,{},{}
    fs.dir=106
    Disk.select(fs)
    commit(p,{})
    fs.error="Created items cleared. Original game files can always be restored."
end
return Disk
