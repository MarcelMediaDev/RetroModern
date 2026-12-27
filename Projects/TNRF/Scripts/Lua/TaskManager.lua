-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-17
--  File:        Projects/TNRF/Scripts/Lua/TaskManager.lua
--  Description: Track the running Luma apps and chart simulated resource use on the desk PC.
-- =====================================================================================================================

local html=require("DeskView").html
local Tasks={}

-- The list and status come from Luma's running apps. Resource figures
-- describe the fictional machine only and never query host processes.
local resident={84,244,103,972,206,71,253,319,43,29,286,812,1640}
local load={.3,1.1,2,4.3,1.7,.4,1,1.3,.6,.1,.6,3.2,13.8}
local function sample(p,i,t)
    local w=p.windows[i]
    local busy=w.ready or i==2 and p.tabs[p.tab].load
    local rate=load[i]
    if i==4 and p.run and not p.run.paused then rate=17 end
    if i==3 and p.round and p.round.i<=12 then rate=9 end
    local cpu=rate*(.95+.28*math.sin(t*.76+i*5))
    if w.min and i~=5 then cpu=cpu*.08 end
    if busy then cpu=cpu+7 end
    local memory=resident[i]+(i==2 and #p.tabs*142 or 0)+(i==4 and p.run and 192 or 0)
    return math.floor(cpu*10+.5)/10,memory,busy and 3.6 or i==4 and .1 or 0
end

function Tasks.init(p,names,icons)
    p.tasks={start=p.clock,history={},idx=0,names=names,icons=icons,sort="name",metric="cpu"}
end
local function totals(p,t)
    local cpu,mem,disk=2+math.sin(t*.61),3474,.2
    for _,i in ipairs(p.order) do
        local c,m,d=sample(p,i,t)
        cpu,mem,disk=cpu+c,mem+m,disk+d
    end
    return math.floor(cpu+.5),mem,disk
end
function Tasks.tick(p)
    local m=p.tasks
    local t=math.floor(p.clock-m.start)
    if m.second==t then return false end
    m.second=t
    m.idx=m.idx%60+1
    local h=m.history[m.idx] or {}
    m.history[m.idx]=h
    h.cpu,h.mem,h.disk=totals(p,t)
    return p.windows[9].open and not p.windows[9].min
end
local function stamp(t)
    return string.format("%02d:%02d:%02d",math.floor(t/3600),math.floor(t/60)%60,t%60)
end
local function detail(p,i)
    local w=p.windows[i]
    if w.ready then return "Starting" end
    if w.min then return "Minimised" end
    if i==2 then return #p.tabs..(#p.tabs==1 and " tab" or " tabs") end
    if i==4 then return p.run and "Playtest" or "Highcastle" end
    if i==5 then return p.quiet[1] and "Muted" or "Connected" end
    if i==6 then return p.fs.nodes[p.fs.dir].name end
    if i==10 then return p.fs.nodes[p.pad.id] and p.fs.nodes[p.pad.id].name or "Untitled" end
    return "Running"
end
local metrics={cpu="CPU",mem="Memory",disk="Disk 0"}
local specs={cpu="Vector Core 8C 16T",mem="32 GB DDR5 5600 MT/s",disk="1 TB NVMe SSD"}
local grid={}
for x=48,912,48 do grid[#grid+1]='<div class="tmVertical" style="left:'..x..'px;"></div>' end
for y=32,288,32 do grid[#grid+1]='<div class="tmHorizontal" style="top:'..y..'px;"></div>' end
local gridLines=table.concat(grid)
local function performance(m,cpu,mem,disk,t)
    local bars={}
    local metric=m.metric
    local cap=metric=="cpu" and 100 or metric=="mem" and 32768 or 20
    for i=1,60 do
        local h=m.history[(m.idx+i-1)%60+1]
        if h then
            local height=math.min(320,math.max(2,math.floor(h[metric]*320/cap)))
            bars[#bars+1]='<div class="tmBar" style="left:'..(i-1)*16 ..'px;height:'..height..'px;"></div>'
        end
    end
    local function meter(id,label,value,usage)
        return html("meter",{id=id,label=label,value=value,state=metric==id and "on" or "",
            width=math.min(100,math.max(1,math.floor(usage+.5)))})
    end
    local meters=meter("cpu","CPU",cpu.."%",cpu)..
        meter("mem","Memory",string.format("%.1f / 32 GB",mem/1024),mem/327.68)..
        meter("disk","Disk 0 (C:)",string.format("%.1f MB/s",disk),disk*5)
    return html("performance",{meters=meters,uptime=stamp(t),heading=metrics[metric],spec=specs[metric],bars=gridLines..table.concat(bars),
        scale=metric=="cpu" and "100%" or metric=="mem" and "32 GB" or "20 MB/s"})
end

function Tasks.draw(p)
    local m=p.tasks
    local t=m.second or 0
    local cpu,mem,disk=totals(p,t)
    local rows,items={},{}
    for _,i in ipairs(p.order) do
        local c,mb,d=sample(p,i,t)
        items[#items+1]={id=i,name=m.names[i],cpu=c,mem=mb,disk=d}
    end
    table.sort(items,function(a,b)
        local x,y=a[m.sort],b[m.sort]
        if x==y then return a.id<b.id end
        if m.desc then return x>y end
        return x<y
    end)
    local pick=m.pick
    if not pick or not p.windows[pick].open then
        pick=p.order[#p.order-1] or 9
        m.pick=pick
    end
    m.ids={}
    for j,row in ipairs(items) do
        local i=row.id
        m.ids[j]=i
        rows[j]=html("process",{id=i,icon=m.icons[i],name=row.name,status=detail(p,i),
            sel=pick==i and "on" or "",cpu=string.format("%.1f",row.cpu),mem=row.mem,disk=string.format("%.1f",row.disk),
            temp=row.cpu>5 and "hot" or row.cpu>=1 and "warm" or "",big=row.mem>400 and "warm" or ""})
    end
    local function flag(sort) return m.sort==sort and (m.desc and " ↓" or " ↑") or "" end
    return html("manager",{tab=m.graph and "" or "on",perf=m.graph and "on" or "",
        hidden=m.graph and "hidden" or "",graph=m.graph and performance(m,cpu,mem,disk,t) or "",
        rows=table.concat(rows),count=#items,cpu=cpu,mem=math.floor(mem/327.68+.5),
        disk=string.format("%.1f",disk),byName=flag("name"),byCpu=flag("cpu"),byMem=flag("mem"),byDisk=flag("disk")})
end

function Tasks.command(p,a)
    local m=p.tasks
    local id=tonumber(a:match("^pick(%d+)$"))
    local sort=a:match("^sort(%a+)$")
    if id then m.pick=id
    elseif a=="graph" or a=="list" then m.graph=a=="graph"
    elseif metrics[a] then m.metric=a
    elseif sort then
        if m.sort==sort then m.desc=not m.desc else m.sort,m.desc=sort,sort~="name" end
    elseif (a=="up" or a=="down") and m.ids then
        for j,v in ipairs(m.ids) do
            if v==m.pick then m.pick=m.ids[(j-1+(a=="down" and 1 or -1))%#m.ids+1] break end
        end
    elseif m.pick and p.windows[m.pick].open then
        if a=="switch" then return "launch"..m.pick end
        if a=="end" then return "kill"..m.pick end
    end
    return "handled"
end
return Tasks
