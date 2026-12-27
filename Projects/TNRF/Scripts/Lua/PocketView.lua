-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/PocketView.lua
--  Description: Offline handset views for the portrait RmlUi surface. Each view is rebuilt only when its state changes.
-- =====================================================================================================================

local Web=require("NightWeb")
local View = {}
local groups = {"Taco Bell Advisory Group", "Palmer Poo TV"}
local names = {FA="Fin A", GN="George", FB="Finlay", JH="Josh H", JP="Josh PB"}
local colours = {FA="575aca", GN="a94875", FB="357f9c", JH="ad5224", JP="6866ab"}
local blue, sky, grey, white = "0075f6", "60b7ff", "a8adbb", "ffffff"
local card, gold, mint = "20212b", "ffd358", "53e8ad"

View.apps = {
    {"inbox","Messages","messages"}, {"notes","Notes","notes"}, {"weather","Weather","weather"},
    {"calculator","Calculator","calc"}, {"clock","Clock","clock"}, {"settings","Settings","settings"},
    {"web","Gander","web"}, {"bank","Mild Panic","bank",true}, {"post","Post","post"},
    {"mealdealers","MealDealers","meals",true}, {"parcel","Parcels","parcel",true},
    {"chatter","Y","y",true}, {"sloptube","SlopTube","slop",true}, {"photos","Photos","photos"},
    {"calendar","Calendar","calendar"}, {"files","Files","files"}
}
View.keys = {"AC", "+/-", "%", "/", "7", "8", "9", "x", "4", "5", "6", "-", "1", "2", "3", "+", "00", "0", ".", "="}
local tasks = {
    "Fix the lighting.", "Stop the sky leaking indoors.", "Find out who approved the sky.",
    "Test on a laptop.", "Apologise to the laptop.", "Back up the working version."
}
View.counts = {inbox=2, photos=6, calendar=1, files=3, settings=4, calculator=#View.keys, clock=2, notes=#tasks}

-- Screens share one logical coordinate space with the hit targets. All glyphs and shapes are surface-local.
local function rect(out,x,y,w,h,colour,radius)
    out[#out+1] = string.format('<div class="ph" style="left:%.0fpx;top:%.0fpx;width:%.0fpx;height:%.0fpx;background-color:#%s;border-radius:%.0fpx;"></div>',
        x,y,w,h,colour,radius or 0)
end

local function dot(out,x,y,d,colour)
    rect(out,x,y,d,d,colour,d/2)
end

local function target(out,x,y,w,h,action,radius)
    out[#out+1] = string.format('<div class="%s" data-action="%s" style="left:%dpx;top:%dpx;width:%dpx;height:%dpx;border-radius:%dpx;"></div>',
        (h>170 or y>=798) and "touchArea" or "hit",action,x,y,w,h,radius or 20)
end

local function text(out,x,y,w,h,size,value,colour,bold,align)
    local label = tostring(value):gsub("&","&amp;"):gsub("<","&lt;"):gsub(">","&gt;")
    out[#out+1] = string.format('<div class="ph %s" style="left:%dpx;top:%dpx;width:%dpx;height:%dpx;line-height:%dpx;font-size:%.0fpx;color:#%s;text-align:%s;">%s</div>',
        bold and "strong" or "",x,y,w,h,h,size,colour or white,align or "center",label)
end

local function left(out,x,y,w,h,size,value,colour,bold)
    text(out,x,y,w,h,size,value,colour,bold,"left")
end

local function timeLabel(seconds)
    local minutes=math.floor(seconds/60)+1439
    return string.format("%02d:%02d",math.floor(minutes/60)%24,minutes%60)
end

local function status(out,p,page)
    if page~="lock" then text(out,16,14,92,29,21,timeLabel(p.time),white,true) end
    rect(out,133,10,124,35,"030306",18)
    dot(out,232,20,14,"1b1c27")
    dot(out,236,23,6,"383d57")
    for i=1,4 do rect(out,264+i*6,38-i*4,4,i*4,white,2) end
    text(out,295,16,32,26,17,"5G",white,true)
    rect(out,332,20,33,17,"afafbd",5)
    rect(out,334,22,29,13,"11121b",3)
    rect(out,335,23,22,11,white,2)
    rect(out,366,25,2,7,grey,1)
    if p.muted then dot(out,144,24,7,gold) end
    if page~="lock" then
        if p.running then
            text(out,157,11,70,31,17,string.format("%02d:%02d",math.floor(p.elapsed/60)%100,math.floor(p.elapsed)%60),gold,true)
            target(out,133,6,124,43,"resumeClock")
        elseif page~="finder" then
            for i,h in ipairs({6,12,8,15,6}) do rect(out,174+i*5,28-h/2,3,h,"96acf0",1) end
            target(out,133,6,124,43,"find")
        end
        target(out,262,6,117,46,"controls")
    end
    rect(out,127,825,136,6,white,3)
    target(out,100,798,190,44,"home")
end

local function avatar(out,sender,x,y,d)
    dot(out,x,y,d,colours[sender])
    text(out,x,y,d,d,d*.45,sender,white,true)
end

local function group(out,channel,x,y)
    dot(out,x,y,66,"303340")
    avatar(out,"FA",x+3,y+8,36)
    avatar(out,"GN",x+29,y+24,34)
    if channel == 1 then avatar(out,"JH",x+35,y+1,24) end
end

local function badge(out,x,y,n)
    if n > 0 then
        dot(out,x,y,29,"f3384a")
        text(out,x,y,29,29,18,n,white,true)
    end
end

local function banner(out,p,channel,y)
    local t=p.threads[channel]
    local message=t[t.count]
    if not message then return end
    local line=message.line
    rect(out,12,y,366,112,"222433ed",26)
    group(out,channel,23,y+22)
    left(out,101,y+12,220,27,18,groups[channel],white,true)
    text(out,321,y+12,43,27,16,"now",grey)
    left(out,101,y+40,258,24,18,names[line[1]] or "You",white,true)
    left(out,101,y+64,264,32,17,line[2],white)
    target(out,12,y,366,112,"thread"..channel)
end

local function nav(out,title,accent)
    left(out,22,63,277,60,40,title,white,true)
    text(out,294,72,83,42,21,"Done",accent or sky,true)
    target(out,285,55,99,76,"home")
end

local function inbox(out,p)
    nav(out,"Messages")
    for i,thread in ipairs(p.threads) do
        local y=150+(i-1)*118
        local msg=thread[thread.count]
        local last=msg.line
        if p.navFocus and p.selected==i then rect(out,6,y,378,116,"182b47",18) end
        if thread.unread>0 then dot(out,7,y+49,11,blue) end
        group(out,i,23,y+21)
        left(out,101,y+11,262,30,21,groups[i],white,true)
        left(out,101,y+42,195,25,18,last[1] and names[last[1]] or "You",grey)
        text(out,293,y+41,70,25,17,timeLabel(math.max(0,msg.at)),grey)
        left(out,101,y+67,270,27,18,last[2],grey)
        text(out,349,y+7,33,35,27,"›",grey)
        rect(out,100,y+115,290,1,"35353a")
        target(out,8,y,374,115,"thread"..i)
    end
    if p.muted then text(out,0,420,390,30,19,"Notifications silenced",grey) end
end

local function bubble(out,line,y)
    local sender,w = line[1],line[3]
    local x = sender and 62 or 372-w
    local h = line[4] and 71 or 48
    if sender then
        avatar(out,sender,11,y+h-41,42)
        left(out,x+13,y-27,200,24,18,names[sender],grey,true)
    end
    local fill=sender and "27272a" or blue
    rect(out,x,y,w,h,fill,22)
    rect(out,sender and x or x+w-21,y+h-17,21,17,fill,6)
    left(out,x+14,y+10,w-24,27,21,line[2],line[5] and sky or white)
    if line[5] then
        rect(out,x+14,y+36,w-30,1,sky)
        target(out,x,y,w,h,"url:"..line[5])
    end
    if line[4] then left(out,x+14,y+34,w-24,27,21,line[4]) end
end

local function chat(out,p,choices)
    local channel = p.channel
    local t = p.threads[channel]
    rect(out,0,0,390,168,"17171a")
    group(out,channel,162,49)
    text(out,9,54,47,55,48,"‹",sky)
    left(out,44,69,103,30,19,"Messages",sky)
    target(out,6,49,143,75,"inbox")
    group(out,3-channel,311,49)
    badge(out,348,49,p.threads[3-channel].unread)
    target(out,297,49,90,75,"thread"..(3-channel))
    text(out,0,118,390,35,22,groups[channel],white,true)
    target(out,35,117,320,48,"thread"..(3-channel))
    rect(out,0,167,390,1,"37373a")

    local last = t.count-p.scroll
    if last>4 then
        text(out,50,174,290,32,17,"↑   Earlier messages",sky)
        target(out,50,169,290,41,"older")
    else text(out,0,174,390,32,17,"Today",grey) end
    local y=(choices or p.scroll>0) and 635 or 664
    for i=last,math.max(1,last-5),-1 do
        local line=t[i].line
        y=y-(line[4] and 71 or 48)
        if y<228 then break end
        if t[i]==p.arrived then out[#out+1]='<div class="incoming">' end
        bubble(out,line,y)
        if t[i]==p.arrived then out[#out+1]='</div>' end
        y=y-(line[1] and 39 or 15)
    end

    if p.scroll > 0 then
        rect(out,21,687,348,62,blue,31)
        text(out,21,687,348,62,23,"Jump to latest",white,true)
        target(out,21,687,348,62,"latest")
    elseif choices then
        for i,choice in ipairs(choices) do
            local top = 655+(i-1)*70
            local selected = p.choice == i
            rect(out,15,top,360,57,selected and "168cff" or "464649",28)
            rect(out,17,top+2,356,53,"141417",27)
            left(out,32,top,288,57,20,choice[2],white)
            dot(out,322,top+8,41,selected and blue or "48484c")
            text(out,322,top+6,41,41,27,"↑",white,true)
            target(out,12,top,366,59,"reply"..i,30)
        end
    else
        local nextLine=t[last+1]
        if nextLine and nextLine.line[1] then
            avatar(out,nextLine.line[1],11,683,42)
            rect(out,62,681,80,45,"28282c",23)
            for i=1,3 do
                out[#out+1]='<div class="typing dot'..i..'"></div>'
            end
        elseif not t[last].line[1] then
            text(out,16,670,350,24,17,"Delivered",grey,true,"right")
        end
        rect(out,15,746,360,50,"1b1b20",25)
        text(out,15,746,360,50,20,"Done",sky,true)
        target(out,15,738,360,60,"close")
    end
end

-- A little silhouette of the Severn at night, shared by the face on the desk and the launcher.
local function picture(out,src,x,y,w,h,crop)
    out[#out+1]=string.format('<img class="ph" src="../Desktop/art/%s" style="left:%dpx;top:%dpx;width:%dpx;height:%dpx;"%s/>',
        src,x,y,w,h,crop and ' rect="'..crop..'"' or "")
end
local shots={{"wall","The Severn"},{"sky","After Hours"},{"gate","Highcastle"},
    {"station","Foregate Street"},{"town","Cathedral"},{"rain","After Rain"}}
local function crop(i)
    return i==3 and "355 0 250 540" or (i==1 or i==5) and "619 0 435 941" or "473 0 333 720"
end
local function wallpaper(out,p)
    if p.photoWall then picture(out,shots[p.photoWall][1]..".png",0,0,390,844,crop(p.photoWall))
    elseif p.sunset then picture(out,"os-dawn.jpg",0,0,390,844,"715 0 333 720")
    else picture(out,"os-silk.jpg",0,0,390,844) end
end
local function cloud(out,x,y)
    dot(out,x+21,y,32,"ffce5c")
    dot(out,x+10,y+10,32,white)
    rect(out,x,y+23,49,22,white,11)
end

local function lock(out,p)
    wallpaper(out,p)
    rect(out,0,0,390,844,"05092233")
    rect(out,184,69,22,24,white,11)
    rect(out,187,73,16,21,"141349",8)
    rect(out,179,80,32,22,white,6)
    text(out,0,118,390,34,22,p.time>=60 and "Friday, 18 December" or "Thursday, 17 December",white,true)
    text(out,0,142,390,119,107,timeLabel(p.time),white,true)
    cloud(out,105,277)
    left(out,168,272,180,29,21,"Worcester  8°",white,true)
    left(out,168,300,180,25,18,"Light rain","d1e5ff")
    target(out,0,53,390,703,"home")
    local y=622
    for channel,thread in ipairs(p.threads) do
        if thread.unread>0 then
            banner(out,p,channel,y)
            y=y-120
        end
    end
    text(out,0,766,390,31,19,p.reduce and "Tap to unlock" or "Swipe up to unlock",white,true)
    target(out,0,750,390,80,"home")
end

local function controls(out,p)
    out[#out+1]='<div class="quickPanel">'
    rect(out,0,0,390,844,"080f20fa")
    target(out,0,0,390,844,"controls")
    left(out,25,78,320,49,32,"Control Centre",white,true)
    for i,app in ipairs({3,5,4,14}) do
        local x=24+(i-1)*88
        picture(out,"luma-"..View.apps[app][3]..".png",x,545,70,70)
        target(out,x,545,70,70,"quick"..app)
    end
    rect(out,22,152,346,126,"383948",31)
    picture(out,"luma-messages.png",41,181,68,68)
    left(out,123,175,226,33,22,"Messages",white,true)
    left(out,123,210,234,37,18,groups[p.channel],"c9c9d5")
    target(out,22,152,346,126,"quick1")
    for i,name in ipairs({"Do Not Disturb","Sunset","Lock"}) do
        local on=i==1 and p.muted or i==2 and p.sunset
        local x,y=i==3 and 201 or 22,i==1 and 295 or 416
        local width=i==1 and 346 or 167
        rect(out,x,y,width,102,on and white or "373948",28)
        text(out,x,y,width,102,22,name,on and "242532" or white,true)
        target(out,x,y,width,102,"toggle"..i)
    end
    text(out,0,684,390,40,22,"Settings   ›",sky,true)
    target(out,95,667,200,77,"quick6")
    out[#out+1]='</div>'
end

-- One layout for pointer targets, controller focus and animation endpoints.
local grid={14,15,2,3, 4,5,12,13, 7,8,10,11, 1,9,16,6}
local slots={}
for n,i in ipairs(grid) do slots[i]=n end
function View.moveHome(i,dx,dy)
    local n=slots[i]-1
    return grid[1+(math.floor(n/4)+dy)%4*4+(n%4+dx)%4]
end
local function anchor(i)
    local n=slots[i]-1
    return 24+n%4*92,n>=12 and 710 or 278+math.floor(n/4)*112
end
local function home(out,p)
    wallpaper(out,p)
    rect(out,19,74,169,167,"1b477dcc",31)
    left(out,34,85,143,28,21,"Worcester",white,true)
    left(out,31,109,110,62,54,"8°")
    cloud(out,119,130)
    left(out,34,174,141,26,20,"Light rain",white,true)
    left(out,34,201,139,25,17,"H: 10°   L: 6°","d5e7ff",true)
    target(out,19,74,169,167,"widget3",31)
    rect(out,202,74,169,167,"fafafff6",31)
    left(out,218,86,138,24,16,p.time>=60 and "FRIDAY" or "THURSDAY","d13437",true)
    left(out,216,105,139,54,49,p.time>=60 and "18" or "17","161826")
    rect(out,218,168,4,50,"805ae7",2)
    left(out,229,166,140,26,18,"Build night","32204f",true)
    left(out,229,193,130,25,16,p.time>=60 and "In progress" or "23:00 - late","63449c",true)
    target(out,202,74,169,167,"widget15",31)
    rect(out,9,692,372,103,"fafaff4d",37)
    for i,app in ipairs(View.apps) do
        local x,y=anchor(i)
        if p.home==i and p.focusIcon then rect(out,x-5,y-5,76,76,"ffffffc8",21) end
        picture(out,"luma-"..app[3]..".png",x,y,66,66)
        if i==15 and p.time>=60 then
            rect(out,x+4,y+22,58,40,"f9f9fd",7)
            text(out,x,y+19,66,42,34,"18","181820")
        end
        if i==1 then badge(out,x+49,y-9,p.threads[1].unread+p.threads[2].unread) end
        if i==9 then badge(out,x+49,y-9,(p.net.data.mailSeq or 0)-(p.net.data.readMail or 0)) end
        if slots[i]<=12 then
            local size=#app[2]>9 and 15 or 17
            text(out,x-13,y+71,92,23,size,app[2],"000014ce",true)
            text(out,x-13,y+69,92,23,size,app[2],white,true)
        end
        target(out,x-11,y-5,88,slots[i]>12 and 79 or 102,i)
    end
    rect(out,136,624,118,39,"14142aab",20)
    picture(out,"luma-pc-search.png",151,634,19,19)
    text(out,166,624,79,39,18,"Search",white,true)
    target(out,134,624,122,39,"find")
end

-- Search is local to the handset. Only the explicit last result opens Gander.
function View.matches(p)
    local matches={}
    if p.query=="" then
        for _,id in ipairs(p.recents) do matches[#matches+1]=id end
    else
        for i,app in ipairs(View.apps) do
            local label=i==11 and "parcelforceful" or app[2]:lower()
            if label:find(p.query,1,true) then matches[#matches+1]=i end
            if #matches==4 then break end
        end
    end
    return matches
end
local function finder(out,p)
    wallpaper(out,p)
    rect(out,0,0,390,844,"050a1cba")
    local matches=View.matches(p)
    left(out,22,71,320,33,23,p.query=="" and "Recently used" or "Applications",white,true)
    rect(out,13,116,364,133,"8f94bc4b",25)
    for n,i in ipairs(matches) do
        local app=View.apps[i]
        local x=30+(n-1)*90
        if p.selected==n then rect(out,x-5,130,70,70,white,19) end
        picture(out,"luma-"..app[3]..".png",x,135,60,60)
        text(out,x-15,201,90,29,#app[2]>9 and 14 or 16,app[2],white,true)
        target(out,x-12,125,84,114,"app"..i)
    end
    if #matches==0 then text(out,15,156,360,49,21,"No matching apps",grey) end
    rect(out,13,265,364,76,p.selected>#matches and blue or "34364a",21)
    picture(out,"luma-web.png",28,281,44,44)
    left(out,86,274,263,30,21,"Search with Gander",white,true)
    left(out,86,304,262,25,18,p.query=="" and "Worcester web" or p.query,"c5d6ef")
    target(out,13,265,364,76,"lookup")
    rect(out,15,427,280,54,"57586eee",27)
    left(out,34,428,245,52,22,p.query=="" and "Search" or p.query.."|",white)
    text(out,300,428,89,52,20,"Cancel",white,true)
    target(out,300,428,89,52,"home")
    rect(out,0,496,390,348,"252534f7",21)
    for n,row in ipairs({"qwertyuiop","asdfghjkl","zxcvbnm"}) do
        local y=515+(n-1)*69
        for i=1,#row do
            local x=math.floor((390-39*#row)/2)+(i-1)*39+2
            local k=row:sub(i,i)
            rect(out,x,y,35,56,"5d5e70",8)
            text(out,x,y,35,54,25,k)
            target(out,x,y,35,56,"key"..k,8)
        end
    end
    rect(out,336,653,50,56,"3d3e51",8)
    text(out,336,653,50,56,17,"Del")
    target(out,336,653,50,56,"erase",8)
    rect(out,31,726,209,56,"5d5e70",9)
    text(out,31,726,209,56,20,"space")
    target(out,31,726,209,56,"space",9)
    rect(out,249,726,125,56,blue,9)
    text(out,249,726,125,56,21,"Go",white,true)
    target(out,249,726,125,56,"best",9)
end

local function photos(out,p)
    local current=shots[p.selected]
    if not p.immersive then
        text(out,0,63,390,35,23,current[2],white,true)
        text(out,0,98,390,28,18,p.selected.." of 6",grey)
        text(out,303,65,75,43,20,"Done",sky,true)
        target(out,297,58,90,64,"home")
    end
    picture(out,current[1]..".png",0,275,390,220)
    target(out,0,140,390,470,"expand",0)
    if p.immersive then return end
    for n,item in ipairs(shots) do
        local x=6+(n-1)*63
        local selected=n==p.selected
        if selected then rect(out,x,632,62,89,white,5) end
        picture(out,item[1]..".png",x+3,selected and 636 or 642,56,selected and 81 or 69,n==3 and "300 0 360 540" or "400 0 480 720")
        target(out,x,622,63,105,n,2)
    end
    text(out,0,740,390,43,22,p.photoWall==p.selected and "Current wallpaper" or "Use as wallpaper",sky,true)
    target(out,55,728,280,64,"wallpaper")
end

local function calendar(out,p)
    nav(out,"December","ff625c")
    local today=p.time>=60 and 18 or 17
    local day=p.day or today
    for n,v in ipairs({"M","T","W","T","F","S","S"}) do
        text(out,10+(n-1)*53,144,52,40,17,v,n>5 and grey or white,true)
    end
    for i=1,31 do
        local x,y=10+i%7*53,195+math.floor(i/7)*58
        if day==i then dot(out,x+3,y,46,i==today and "ff4941" or white) end
        text(out,x,y,52,46,22,i,day==i and i~=today and "17171a" or i==today and i~=day and "ff6359" or i%7>4 and grey or white,i==day)
        if i==17 or i==18 then dot(out,x+22,y+48,7,"ad87fc") end
        target(out,x,y,52,56,"day"..i)
    end
    rect(out,0,512,390,1,"39393f")
    local weekdays={"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"}
    left(out,24,535,344,40,23,weekdays[day%7+1]..", "..day.." December",white,true)
    if day==17 or day==18 then
        left(out,24,609,80,30,20,day==17 and "23:00" or "00:00",grey)
        rect(out,103,601,4,68,"ab83ff",2)
        left(out,121,597,250,35,21,"Build night",white,true)
        left(out,121,633,251,32,18,"Taco Bell Advisory Group  ›",sky)
        target(out,15,587,360,98,"thread1")
    else text(out,0,617,390,42,21,"No events",grey) end
    left(out,24,739,120,50,21,"Today","ff625c",true)
    target(out,10,722,121,77,"day"..today)
end

local defaults={
    {"Fin A","Mate, someone’s put the sky on SlopTube.","sloptube"},
    {"Y","You have been automatically opted in to Egon Musk.","chatter"}
}
function View.mail(p)
    local items={}
    local data=p.net.data
    for i=1,8 do
        local sender=data["from"..i]
        if sender then items[#items+1]={sender,data["body"..i],data["url"..i]} end
    end
    for _,item in ipairs(defaults) do items[#items+1]=item end
    return items
end

local function post(out,p)
    nav(out,"Inbox")
    local items=View.mail(p)
    local start=math.floor((p.selected-1)/5)*5
    for i=start+1,math.min(#items,start+5) do
        local item=items[i]
        local y=147+(i-start-1)*111
        if p.selected==i and p.navFocus then rect(out,8,y,374,109,"183252",14) end
        dot(out,21,y+21,52,i%2==1 and "586086" or "326981")
        text(out,21,y+21,52,52,23,item[1]:match("%w") or "@",white,true)
        left(out,90,y+9,268,32,21,item[1],white,true)
        text(out,351,y+8,30,32,25,"›",grey)
        out[#out+1]='<div class="ph postBody" style="top:'..(y+43)..'px;">'..
            (item[2] or ""):gsub("&","&amp;"):gsub("<","&lt;"):gsub(">","&gt;")..'</div>'
        rect(out,90,y+109,300,1,"363638")
        target(out,9,y,370,109,i)
    end
    if #items>5 then
        text(out,0,710,390,62,21,start==0 and "Older messages  ›" or "‹  Latest messages",sky,true)
        target(out,36,709,318,65,"mailPage")
    end
end

local function files(out,p)
    nav(out,"Downloads")
    local count=0
    for n=1,3 do
        local name=p.net.data["file"..n]
        if name then
            count=count+1
            local y=164+(n-1)*94
            if p.selected==n and p.navFocus then rect(out,12,y,366,92,"283656",14) end
            picture(out,"luma-pc-txt.png",22,y+19,53,53)
            left(out,91,y+12,266,34,19,name:sub(1,26),white,true)
            left(out,91,y+46,251,29,18,"Gander",grey)
            text(out,349,y+17,28,48,28,"›",grey)
            rect(out,90,y+92,300,1,"34343a")
            target(out,12,y,366,92,n)
        end
    end
    if count==0 then
        picture(out,"luma-pc-folder.png",141,302,108,108)
        text(out,0,431,390,40,24,"No downloads yet",white,true)
    else text(out,0,490,390,36,18,count==1 and "1 item" or count.." items",grey) end
    text(out,0,728,390,58,21,"Open Gander",sky,true)
    target(out,58,718,274,76,"url:gander")
end

local function notes(out,p)
    left(out,22,64,253,46,22,"Notes",gold,true)
    text(out,293,64,84,46,22,"Done",gold,true)
    target(out,282,56,98,65,"home")
    text(out,0,135,390,29,18,"17 December 2026 at 23:59",grey)
    left(out,23,183,344,48,33,"Before we ship",white,true)
    local done=0
    for i,task in ipairs(tasks) do
        local y=248+(i-1)*66
        if p.navFocus and p.selected==i then rect(out,12,y,366,61,"302b20",16) end
        dot(out,24,y+16,28,p.checks[i] and gold or grey)
        if p.checks[i] then
            rect(out,30,y+30,10,3,"17171b",1)
            out[#out+1]='<div class="checkmark" style="top:'..(y+22)..'px;"></div>'
            done=done+1
        else dot(out,26,y+18,24,"06070c") end
        left(out,65,y,317,61,20,task,p.checks[i] and grey or white)
        target(out,12,y,366,61,i)
    end
    if done==#tasks then left(out,25,675,340,42,21,"Ready to break production.",gold,true) end
end

local function weather(out,p)
    local rain=p.city==1
    picture(out,rain and "rain.png" or "os-dawn.jpg",0,0,390,844,"463 0 333 720")
    rect(out,0,0,390,844,rain and "0a254f9d" or "7d391479")
    if rain then
        out[#out+1]='<div class="drizzle">'
        for i=1,46 do rect(out,i*47%390,i*89%1030-180,1,12+i%11,"d5eaff70",1) end
        out[#out+1]='</div>'
    end
    text(out,0,96,390,48,32,rain and "Worcester" or "Heaven",white,true)
    text(out,0,142,390,110,95,rain and "8°" or "24°")
    text(out,0,256,390,33,24,rain and "Light rain" or "Above the clouds",white,true)
    text(out,0,290,390,32,20,rain and "H: 10°    L: 6°" or "H: 24°    L: 24°",white,true)
    rect(out,16,386,358,226,"0a17299c",24)
    left(out,34,400,320,36,19,rain and "Light rain for the next three hours." or "No change for the next eternity.")
    rect(out,34,447,322,1,"ffffff52")
    local degrees=rain and {8,8,7,6} or {24,24,24,24}
    for i,hour in ipairs({"Now","00:00","01:00","02:00"}) do
        local x=27+(i-1)*84
        text(out,x,465,84,26,19,hour,white,true)
        if rain then cloud(out,x+17,505) else dot(out,x+23,510,39,gold) end
        text(out,x,560,84,29,22,degrees[i].."°",white,true)
    end
    text(out,0,637,390,35,20,rain and "Feels like a wet sock." or "Feels like a tax loophole.",white,true)
    text(out,15,731,110,55,21,"Done",white,true)
    target(out,8,713,124,80,"home")
    dot(out,182,755,8,rain and white or grey)
    dot(out,201,755,8,rain and grey or white)
    text(out,231,731,147,55,21,rain and "Heaven  ›" or "‹  Worcester",white,true)
    target(out,148,710,230,83,1)
end

local function clock(out,p)
    nav(out,"Stopwatch","ff9e27")
    local seconds=math.floor(p.elapsed)
    local display=string.format("%02d:%02d:%02d",math.floor(seconds/3600)%100,math.floor(seconds/60)%60,seconds%60)
    text(out,0,176,390,116,78,display,white)
    for i=1,2 do
        local x=i==1 and 263 or 21
        local colour=i==1 and (p.running and "491d26" or "123326") or "303034"
        if p.navFocus and p.selected==i then dot(out,x-4,323,114,white) end
        dot(out,x,327,106,colour)
        dot(out,x+3,330,100,"06070c")
        dot(out,x+6,333,94,colour)
        text(out,x,327,106,106,22,i==1 and (p.running and "Stop" or "Start") or p.running and "Lap" or "Reset",
            i==1 and (p.running and "ff6975" or mint) or white,true)
        target(out,x,327,106,106,i,53)
    end
    for i=1,math.min(#p.laps,5) do
        local y=471+(i-1)*59
        rect(out,22,y,346,1,"37373a")
        left(out,22,y,155,56,21,"Lap "..(p.lapCount-i+1))
        text(out,172,y,193,56,21,string.format("%.2f s",p.laps[i]),white,false,"right")
    end
end

local function calculator(out,p)
    nav(out,"Calculator",gold)
    local c = p.calc
    if c.pending then
        text(out,15,187,350,32,23,string.format("%.8g",c.left).." "..c.pending,gold,false,"right")
    end
    text(out,15,228,350,79,#c.text > 9 and 35 or 62,c.text,white,false,"right")
    for i,key in ipairs(View.keys) do
        local x,y = 18+(i-1)%4*91,338+math.floor((i-1)/4)*91
        local colour = i%4 == 0 and "d7780b" or i<=3 and "656573" or "2d2e38"
        if p.navFocus and p.selected == i then dot(out,x-4,y-4,85,white) end
        dot(out,x,y,77,colour)
        text(out,x,y,77,77,key=="+/-" and 23 or 32,key,white,true)
        target(out,x,y,77,77,i,38)
    end
end

local function settings(out,p)
    nav(out,"Settings")
    rect(out,16,159,358,231,"1c1c1e",18)
    for i,title in ipairs({"Do Not Disturb","Sunset wallpaper","Lock screen","Reduce Motion"}) do
        local y=i==3 and 424 or i==4 and 313 or 159+(i-1)*77
        if i==3 then rect(out,16,y,358,77,"1c1c1e",18)
        elseif i~=1 then rect(out,83,y,288,1,"3a3a3c") end
        if p.navFocus and p.selected==i then rect(out,16,y,358,77,"303035",18) end
        picture(out,"luma-"..({"voice","photos","settings","pc-app"})[i]..".png",30,y+20,37,37)
        left(out,81,y,214,77,20,title)
        if i==3 then text(out,306,y,56,77,32,"›",grey)
        else
            local on=i==1 and p.muted or i==2 and p.sunset or i==4 and p.reduce
            rect(out,292,y+20,64,37,on and "30d158" or "454548",19)
            dot(out,on and 322 or 295,y+23,31,white)
        end
        target(out,16,y,358,77,i)
    end
end

local function recent(out,p)
    wallpaper(out,p)
    rect(out,0,0,390,844,"06091ba8")
    target(out,0,0,390,844,"home")
    out[#out+1]='<div class="layer" id="rail">'
    for n=math.max(1,p.selected-1),math.min(#p.recents,p.selected+1) do
        local x=49+304*(n-p.selected)
        local i=p.recents[n]
        local app=View.apps[i]
        picture(out,"luma-"..app[3]..".png",x,68,43,43)
        left(out,x+55,67,235,45,23,app[2],white,true)
        local preview=p.previews[i]
        if preview then
            out[#out+1]='<div class="layer appcard preview" style="left:'..x..'px;">'..preview..'</div>'
        else
            rect(out,x,130,292,633,"14151c",28)
            picture(out,"luma-"..app[3]..".png",x+102,389,88,88)
        end
        target(out,x,130,292,633,n==p.selected and "resume" or n<p.selected and "previous" or "nextApp",28)
    end
    out[#out+1]='</div>'
    local count=#p.recents
    for n=1,count do dot(out,191+(n-(count+1)/2)*19,785,8,n==p.selected and white or grey) end
end

local screens = {post=post,recent=recent,finder=finder, photos=photos, calendar=calendar, files=files,
    native=function(out,p) out[#out+1]=Web.draw(p.activeService) end,
    web=function(out,p) out[#out+1]=Web.draw(p) end, chat=chat, home=home, inbox=inbox, notes=notes, weather=weather, calculator=calculator,
    clock=clock, settings=settings, lock=lock}

function View.render(p,page,choices)
    local out = {}
    local flight = p.flight
    if flight then
        out[#out+1] = '<div id="launcher" class="layer">'
        home(out,p)
        out[#out+1] = '</div><div id="card" class="layer appcard">'
        if flight.opening then screens[page](out,p,choices)
        else out[#out+1] = flight.body end
        out[#out+1] = '</div>'
    else
        if p.handle and p.handle.drag or p.settle then home(out,p) end
        out[#out+1]='<div id="surface" class="layer live'..(p.handle and p.handle.drag and ' appcard' or '')..'">'
        screens[page](out,p,choices)
        out[#out+1]='</div>'
    end
    status(out,p,page)
    if p.controls then controls(out,p)
    elseif page ~= "lock" and p.banner then
        out[#out+1] = '<div class="notification">'
        banner(out,p,p.banner,54)
        out[#out+1] = '</div>'
    end
    local html=table.concat(out)
    return p.reduce and '<div class="stillPhone">'..html..'</div>' or html
end

-- Store only the outgoing app body. The clock, camera island and home bar
-- remain stationary, even during a fast interruption or a message arrival.
local function progress(f)
    local t=math.min(1,f.t/f.duration)
    local eased=f.opening and 1-(1-t)^3 or t*t*(3-2*t)
    return f.start+((f.opening and 1 or 0)-f.start)*eased
end

function View.transition(p,from,to,old,widget)
    local previous=p.flight
    p.flight=nil
    local opening=from=="home" or from=="recent" or from=="finder"
    if not opening and to~="home" then return end
    if to=="lock" or to=="finder" or to=="recent" or opening and to=="home" then return end
    if p.reduce then return end
    local page=opening and to or from
    local index=1
    for i,app in ipairs(View.apps) do if app[1]==page then index=i end end
    local id=page=="native" and p.home or page=="web" and (p.home==9 and 9 or 7) or index
    local x,y=anchor(id)
    local size=66
    if widget then x,y,size=widget==3 and 19 or 202,74,167 end
    local start=opening and 0 or 1
    if previous and previous.opening~=opening and previous.id==id then
        start=progress(previous)
        x,y,size=previous.x,previous.y,previous.size
    end
    p.flight={opening=opening,id=id,x=x,y=y,size=size,body=old,t=0,start=start,
        offset=math.min(310,(p.release or 0)*.75),lift=from=="lock",recent=from=="recent",duration=opening and .31 or .26}
end

function View.snapshot(p,choices)
    local out = {}
    screens[p.page](out,p,choices)
    return table.concat(out)
end

function View.motion(p,u)
    local f = p.flight
    -- A single reversible curve keeps interrupted Home gestures continuous.
    local a = progress(f)
    local zoom=1+(f.lift and 0 or .055*a)
    u.place("launcher",195*(1-zoom),422*(1-zoom),zoom,zoom)
    if f.lift then
        u.place("card",0,-844*(1-a)-f.offset*a,1,1)
    elseif f.recent then
        local scale=.75+.25*a
        u.place("card",195*(1-scale),130*(1-a),scale,scale)
    else
        local shrink=f.offset/1600
        local w=(f.size+(390-f.size)*a)/390-shrink*a
        local h=(f.size+(844-f.size)*a)/844-shrink*a
        local lift=21*math.sin(math.pi*a)+f.offset*a
        u.place("card",f.x*(1-a)+195*shrink*a,f.y*(1-a)-lift+422*shrink*a,w,h)
    end
end

return View
