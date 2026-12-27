-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-26
--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/Boards.lua
--  Description: Drive animated in-world cabinet displays independently of the spin and wallet.
-- =====================================================================================================================

local Vault = require("Vault")
local PinkSlip = require("PinkSlip")
local Boards = {}
local size = {Vault={1260,1512}, Payday={800,1200}, PinkSlip={1300,1600}}

local function number(style,x,y,value)
    return string.format('<div class="%s" style="left:%dpx; top:%dpx">%sx</div>',style,x,y,value)
end

local function vault(out)
    out[#out+1] = '<div id="scan" class="focus"></div>'
    for y=0,11 do
        for x=0,8 do
            local value = Vault.display(1+9*y+x)
            local style = value>=100 and "cell large" or "cell"
            out[#out+1] = number(style.." shadow",140*x+2,126*y+4,value)
            out[#out+1] = number(style,140*x,126*y,value)
        end
    end
end

-- The Vault uses one strip per row. Five wrapped symbols beyond its edge
-- let the strip roll through the aperture without changing 108 transforms.
-- The order of the embossed amounts matches Art/vault_plates.py.
local awards = {[2]=0,[5]=1,[8]=2,[10]=3,[15]=4,[20]=5,[25]=6,[30]=7,
                [40]=8,[50]=9,[75]=10,[100]=11,[150]=12,[200]=13}
local shutters, twinkles = {}, {"flash1","flash2","flash3","flash4"}
for y=0,11 do shutters[y]="shutter"..y end
local idleBoard, deal, revealed, pickedAt, shuttersAtRest

local function vaultGlass(p)
    local out={'<img src="Vault.png"/>'}
    for i=1,108 do
        local x,y=(i-1)%9,(i-1)//9
        out[#out+1]=string.format('<img src="vault-awards.png" rect="0 %d 140 126" style="left:%dpx;top:%dpx"/>',
                                 126*awards[p.values[i]],140*x,126*y)
    end
    -- Dim the other awards under the shutters. The winning face stays in
    -- its own cell, so the player can follow their safe through the reveal.
    if p.landed then
        local x,y=(p.pick-1)%9,(p.pick-1)//9
        out[#out+1]='<div class="bankShade"></div>'
        out[#out+1]=string.format('<img src="vault-awards.png" rect="0 %d 140 126" style="left:%dpx;top:%dpx"/>',
                                  126*awards[p.prize],140*x,126*y)
    end
    for y=0,11 do
        local first=y%2==0 and 0 or -5
        out[#out+1]='<div class="shutter" id="'..shutters[y]..'">'
        for k=0,13 do
            local icon=p.icons[1+9*y+(first+k)%9]
            out[#out+1]=string.format('<img src="vault-seals.png" rect="%d 0 140 126" style="left:%dpx"/>',
                                     140*(icon-1),140*k)
        end
        out[#out+1]='</div>'
    end
    out[#out+1]='<img id="vaultSweep" src="vault-sweep.png"/>'
    out[#out+1]='<img id="hover" src="vault-hover.png"/><img id="pick" src="vault-pick.png"/>'
    return table.concat(out)
end

local function ease(u)
    u=math.min(1,math.max(0,u))
    return u*u*(3-2*u)
end

local function centred(object,name,x,y,w,h,k)
    if k<.002 then rm.screen.place(object,name,-2500,0,1,1)
    else rm.screen.place(object,name,x-.5*w*k,y-.5*h*k,k,k) end
end

local function rollShutters(object,t,row)
    -- Keep the parked strips in place. Update only during a move, after a
    -- hot reload, or on the first sample following a missed transition.
    local rest=t<=8.5 and "preview" or t>=Vault.open and t<=Vault.reveal and "closed"
               or t>=Vault.reveal+.79 and "revealed"
    if rest and rest==shuttersAtRest then return end
    shuttersAtRest=rest
    for j=0,11 do
        local delay=.035*j
        local close=ease((t-8.5-delay)/.31)
        local travel=1-ease((t-8.75-delay)/.83)
        local open=ease((t-Vault.reveal-.045*math.abs(row-j))/.29)
        local scale=close*(1-open)
        local dx=j%2==0 and -700*travel or -700*(1-travel)
        rm.screen.place(object,shutters[j],scale<.002 and -2500 or dx,
                        126*j+63*(1-scale),1,math.max(.001,scale))
    end
end

local function showVault(object,p)
    local t=p.elapsed
    -- Replace the prize faces behind closed doors, once on arrival and once
    -- on reveal. No document rebuilds on hover, shuffle or selection.
    if p~=deal or p.landed~=revealed then
        assert(rm.screen.show(object,vaultGlass(p)), "Cannot show Vault prizes")
        deal,revealed,pickedAt,shuttersAtRest=p,p.landed,nil,nil
    end
    local chosen=p.pick or p.hover or 1
    local row=(chosen-1)//9
    local x,y=(chosen-1)%9*140+70,row*126+63
    rollShutters(object,t,row)
    local sweep=p.pick and 1 or math.min(1,(t%3.27)/1.96)
    rm.screen.place(object,"vaultSweep",-680+1960*sweep,0,1,1)
    local hover=p.hover and not p.pick and t>=Vault.open and t<Vault.lock
    centred(object,"hover",x,y,190,176,hover and 1+.025*math.sin(t*11) or 0)
    if p.pick and not pickedAt then pickedAt=t end
    local kick=p.pick and math.max(0,1-(t-pickedAt)/.4) or 0
    -- Keep the luminous border inside even the four corner cells.
    centred(object,"pick",x,y,190,176,p.pick and 1-.09*kick^2+.018*math.sin(t*8) or 0)
end

-- Offsets into the shared prize strip minted by Art/payday_plates.py.
local stops = {[9]=0,[2]=1,[15]=2,[5]=3,[20]=4,[8]=5,[3]=6,[40]=7,[10]=8,[50]=9,[12]=10,[30]=11,[25]=12}
local faces = {
    {id="red", art="sun", lamp="dawn", shade="sunShade", y=300, home=0, start=.90, lock=4.20, ticks=14},
    {id="blue", art="moon", lamp="dusk", shade="moonShade", y=900, home=1, start=1.03, lock=4.95, ticks=19}
}
for _,f in ipairs(faces) do
    f.rows = {}
    for row=0,12 do f.rows[row] = f.id.."Roll"..row end
end

local function payday(out)
    for _,f in ipairs(faces) do
        out[#out+1] = '<img id="'..f.id..'" style="left:130px; top:'..(f.y-270)..'px" src="pay-'..f.art..'.png"/>'
        for row=0,12 do
            out[#out+1] = '<img id="'..f.rows[row]..'" src="pay-reel.png" rect="0 '..(156*row)..' 418 156"/>'
        end
        out[#out+1] = '<img id="'..f.lamp..'" src="pay-halo.png"/><img id="'..f.shade..'" src="pay-dim.png"/>'
    end
    out[#out+1] = '<img id="payGlass" src="pay-glass.png"/>'
end

-- Clock full-height numerals like an electronic prize board. The final four
-- updates slow progressively, then the selected amount stays fixed through payout.
local function roll(f,elapsed,value)
    local index = stops[value]
    if not index or elapsed < f.start then return f.home end
    if elapsed >= f.lock then return index end
    local left = f.lock-elapsed
    local remaining
    if left <= .82 then
        remaining = left < .31 and 1 or left < .54 and 2 or left < .70 and 3 or 4
    else
        remaining = math.min(f.ticks, 5+math.floor((f.ticks-4)*(left-.82)/(f.lock-f.start-.82)))
    end
    return 1+(index-1-remaining*5)%12
end

local function showPayday(object,t,bonus)
    local place = rm.screen.place
    local elapsed = bonus and bonus.elapsed or 0
    local flight = bonus and bonus.launch and elapsed-bonus.launch or -1
    local landed = bonus and bonus.landed
    for i,f in ipairs(faces) do
        local pos = roll(f,elapsed,bonus and bonus[f.id])
        for row=0,12 do
            place(object,f.rows[row],row==pos and 191 or -600,f.y-90,1,1.15)
        end
        -- The launch contact briefly cuts both lamps, then fires them together.
        -- Reveal the chosen side only once the physical token has settled.
        local lit = elapsed >= f.lock and elapsed < f.lock+.21 or flight>=.08 and flight<.30
        local dim = flight>=0 and flight<.08
        if landed then lit,dim = bonus.side==i,bonus.side~=i end
        place(object,f.lamp,lit and 30 or -800,f.y-370,1,1)
        place(object,f.shade,dim and 30 or -800,f.y-370,1,1)
    end
    place(object,"payGlass",-200+51*math.sin(t*.85),0,1,1)
end

-- Match the UV plane in Art/studio_screens.py. The pearl, pin caps and
-- dividers stay in 3D. Only their reflected light moves on the glass.
local plate = {[2]=0,[3]=1,[4]=2,[5]=3,[6]=4,[8]=5,[10]=6,[12]=7,[15]=8,[20]=9,[30]=10,[40]=11,[100]=12}
local impacts = {"ping1","ping2","ping3"}
local facesLit = {}
for i=1,15 do facesLit[i]="tray"..i end
local idleSlip, slip, illuminated

local function px(x) return 650+x*1300/1.696 end
local function py(y) return (2.286-y)*1600/2.084 end

-- The two lanterns overhang the outer wells in the broadcast lens. Fit
-- the first and last pairs inside the clear aperture between the bulbs.
local function tray(i,collector)
    if collector then return px((i-8)*.11)+(i==1 and 3 or i==15 and -3 or 0),68 end
    if i<=2 then return 82+69*(i-1),69 end
    if i>=14 then return 1218-69*(15-i),69 end
    return px((i-8)*.11),84
end

local function amounts(out,p,collector)
    local id=collector and "wells" or "trays"
    out[#out+1] = '<div id="'..id..'" style="width:1300px;height:1600px">'
    for i=1,15 do
        local value=p and p.values[i] or PinkSlip.display(i)
        local x,w=tray(i,collector)
        out[#out+1] = string.format('<img src="slip-prizes.png" rect="0 %d 84 92" '..
            'style="left:%dpx;top:1413px;width:%dpx;height:92px"/>',plate[value]*92,math.floor(x-w/2+.5),w)
    end
    out[#out+1]='</div>'
end

local function pink(out,p)
    out[#out+1] = '<img id="sheen" src="vault-sweep.png"/>'
    if p then
        out[#out+1] = '<img id="chase" src="slip-chase.png"/><img id="fan" src="slip-winner.png"/>'
        for _,id in ipairs(impacts) do out[#out+1]='<img id="'..id..'" src="slip-strike.png"/>' end
        for _,id in ipairs(twinkles) do out[#out+1]='<img id="'..id..'" src="vault-spark.png"/>' end
    end
    out[#out+1] = '<img id="drop" src="slip-cue.png"/>'
    amounts(out,p,false)
    if p then amounts(out,p,true) end
    for i,id in ipairs(facesLit) do
        local value=p and p.values[i] or PinkSlip.display(i)
        out[#out+1] = string.format('<img id="%s" src="slip-prizes.png" rect="84 %d 84 92"/>',id,plate[value]*92)
    end
    if p then out[#out+1]='<img id="pearl" src="slip-halo.png"/>' end
end

local function showSlip(object,t,chute,p,collector)
    if p~=slip then
        local markup=idleSlip
        if p then
            local out={'<img src="slip-field.png"/>'}
            pink(out,p)
            markup=table.concat(out)
        end
        assert(rm.screen.show(object,markup), "Cannot show Pink Slip trays")
        slip,illuminated=p,nil
    end

    local feed=p and p.chute or math.min(13,math.max(1,math.floor(chute or 7)))
    local x=px((feed-7)*.13)
    local age=p and p.elapsed-PinkSlip.release or -1
    local pulse=math.sin(t*6+math.max(0,age+.9)*7)
    centred(object,"drop",x,156+4*pulse,160,128,(1+.063*pulse)*(1-ease(age/.14)))
    rm.screen.place(object,"sheen",age>=0 and -900 or -700+2010*math.min(1,(t%4.6)/2.95),0,1,1.06)

    -- Chase the idle strip. During a round keep every tray equally bright
    -- until actual contact. The selected amount uses the same atlas row.
    local pick=not p and 1+math.floor(t*7)%15 or p.landed and p.tray
    local win=p and p.landed and p.elapsed-p.landedAt or -1
    -- In the steep collector lens the projected pin caps cover the
    -- upper strip. Fit the amounts between the real dividers below.
    local offset=collector and 49 or 0
    local tx,tw=tray(pick or 8,collector)
    if illuminated==nil then
        for _,name in ipairs(facesLit) do rm.screen.place(object,name,-900,0,1,1) end
    elseif illuminated and pick~=illuminated then
        rm.screen.place(object,facesLit[illuminated],-900,0,1,1)
    end
    if pick then
        local scale=1
        if p then scale=1.05+.09*math.sin(13*win)*math.exp(-3*win)+.025*math.sin(7*win) end
        rm.screen.place(object,facesLit[pick],tx-tw*scale/2,1459+offset-46*scale,tw*scale/84,scale)
    end
    illuminated=pick or false
    if not p then return end

    rm.screen.place(object,"trays",collector and -1500 or 0,0,1,1)
    rm.screen.place(object,"wells",collector and 0 or -1500,offset,1,1)

    -- Each echo stays pinned to the struck socket, even on a skipped frame.
    local wave=(p.elapsed-PinkSlip.enter)%1.15
    centred(object,"chase",x,105+510*wave,200,378,ease(wave/.12)*(1-ease(wave))*(1-ease(age/.12)))
    centred(object,"pearl",px(p.x),py(p.y),164,164,age>=0 and 1-ease(win/.17) or 0)
    for i,name in ipairs(impacts) do
        local hit=p.path[p.hitCount+1-i]
        if hit and hit.pegX then
            local decay=1-ease((p.elapsed-hit.time)/.48)
            centred(object,name,px(hit.pegX),py(hit.pegY),180,180,1.08*decay)
        else
            rm.screen.place(object,name,-900,0,1,1)
        end
    end
    local fan=ease(win/.27)*(1+.04*math.sin(win*7))
    rm.screen.place(object,"fan",fan>0 and tx-320*fan or -900,1445+offset-920*fan,math.max(.001,fan),math.max(.001,fan))
    for i,name in ipairs(twinkles) do
        local phase=(win*.89+.25*i)%1
        local dx=(i%2==0 and -1 or 1)*(28+phase*(20+15*i))
        centred(object,name,tx+dx,1412+offset-385*phase,120,120,fan*.72*math.sin(math.pi*phase)^2)
    end
end

local builders = {Vault=vault,Payday=payday,PinkSlip=pink}
local path = {18,33,55,74,95,86,68,48,29,11,21,41,60,77,93,91,72,54,46,38,40,42}

-- The presenter cue is one-based, from the leftmost chute to the rightmost.
function Boards.update(object,name,t,chute,bonus,collector)
    local place = rm.screen.place
    if name=="Vault" then
        if bonus and bonus.kind=="vault" then
            showVault(object,bonus)
            return
        end
        if deal then
            assert(rm.screen.show(object,idleBoard), "Cannot restore Vault display")
            deal,revealed,pickedAt=nil,nil,nil
        end
        local index = path[math.floor((t%4)*8) + 1] or 38
        place(object,"scan",index%9*140,math.floor(index/9)*126,1,1)
    elseif name=="Payday" then
        if bonus and (bonus.kind=="vault" or bonus.kind=="pink") then bonus=nil end
        showPayday(object,t,bonus)
    elseif name=="PinkSlip" then
        showSlip(object,t,chute,bonus and bonus.kind=="pink" and bonus or nil,collector)
    end
end

function Boards.open(object,name)
    local d = assert(size[name],"Unknown cabinet")
    if not rm.screen or not rm.screen.open(object,"Boards/board.rml",d[1],d[2]) then return false end
    local field=name=="Payday" and "pay-field" or name=="PinkSlip" and "slip-field" or name
    local out = {'<img src="'..field..'.png"/>'}
    builders[name](out)
    local markup=table.concat(out)
    if name=="Vault" then idleBoard,deal,revealed,pickedAt=markup,nil,nil,nil end
    if name=="PinkSlip" then idleSlip,slip,illuminated=markup,nil,nil end
    if not rm.screen.show(object,markup) then return false end
    Boards.update(object,name,0)
    return true
end

return Boards
