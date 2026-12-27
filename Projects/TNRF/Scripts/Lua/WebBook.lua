-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/WebBook.lua
--  Description: Optional bounded web activity stored alongside a validated TNRF checkpoint.
-- =====================================================================================================================

local Book={}
local function checksum(text)
    local n=1
    for i=1,#text do n=(n*131+text:byte(i))%65521 end
    return n
end

-- A length prefix lets receipts and text downloads contain punctuation and line breaks.
local function encode(data)
    local rows={}
    for k,v in pairs(data) do
        local kind=type(v)
        if not k:match("^[%w_]+$") or #k>64 or (kind~="boolean" and kind~="number" and kind~="string") then return end
        local text=tostring(v)
        if #text>4096 then return end
        rows[#rows+1]=k.."="..kind:sub(1,1)..#text..":"..text
    end
    table.sort(rows)
    return table.concat(rows)
end

function Book.unpack(raw)
    if not raw then return end
    if not raw:find("\n",1,true) then return raw,{} end
    local head,sum,text=raw:match("^([^\n]+)\nWEB1/(%d+)\n(.*)$")
    if not text or checksum(text)~=tonumber(sum) then return end
    local data,pos={},1
    while pos<=#text do
        local a,b,k,t,n=text:find("([%w_]+)=([bns])(%d+):",pos)
        if a~=pos or #k>64 or data[k]~=nil then return end
        n=tonumber(n)
        if n>4096 or b+n>#text then return end
        local value=text:sub(b+1,b+n)
        if t=="b" then
            if value~="true" and value~="false" then return end
            value=value=="true"
        elseif t=="n" then
            value=tonumber(value)
            if not value or math.abs(value)>1e12 then return end
        end
        data[k]=value
        pos=b+n+1
    end
    return head,data
end

function Book.open()
    local slot=rm.scene.arrival()
    local original=slot>=1 and slot<=3 and rm.save.read(slot) or nil
    local head,data=Book.unpack(original)
    data=data or {}
    data.balance=data.balance or 12847
    local payload,sum=(head or ""):match("^(TNRF1/%d+/[01])/(%d+)$")
    local n={slot=slot,original=original,data=data,head=payload and checksum(payload)==tonumber(sum) and head,
        saved=encode(data),revision=0}
    return n
end

function Book.commit(n)
    local body=encode(n.data)
    if body and n.saved==body then return end
    n.revision=n.revision+1
    if n.slot<1 or n.slot>3 then n.saved=body return end -- Direct scene previews have no book.
    n.failed=true
    if not n.head or not body or #body>65000 or rm.save.read(n.slot)~=n.original then return end
    local record=n.head.."\nWEB1/"..checksum(body).."\n"..body
    if rm.save.write(n.slot,record) then
        n.saved,n.original,n.failed=body,record,false
    end
end

function Book.notice(n,from,body,url)
    local d=n.data
    for i=8,2,-1 do
        for _,field in ipairs({"from","body","url"}) do d[field..i]=d[field..(i-1)] end
    end
    d.from1,d.body1,d.url1=from,body,url
    d.mailSeq=(d.mailSeq or 0)+1
end

function Book.tick(s,dt)
    local n=s.net
    local d=n.data
    if d.delivery=="pending" then
        n.eta=(n.eta or 20)-dt
        if n.eta<=0 then
            d.delivery,n.eta,n.knock="arrived",nil,.24
            s.u.sound("step")
            Book.notice(n,"ParcelForceful","At your front door. Collect before Darren puts it in a recycling bin.","parcel")
            Book.commit(n)
        end
    elseif n.knock then
        n.knock=n.knock-dt
        if n.knock<=0 then s.u.sound("step") n.knock=nil end
    end
end
return Book
