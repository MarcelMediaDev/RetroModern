-- BellPuzzle.lua: listens to the bells. Ring them in the order of `sequence` (numbers separated by commas) and the
-- star named in `star` appears. A wrong bell starts the sequence again.
local Script = {
    properties = {
        sequence = "1,3,2",
        star = "Star Audio",
    },
}

function Script:onStart()
    self.order = {}
    for number in string.gmatch(self.properties.sequence, "%d+") do
        self.order[#self.order + 1] = tonumber(number)
    end
    self.next = 1
    self.done = false
    self.star = rm.scene.find(self.properties.star)
    local puzzle = self
    rm.events.on("bellRung", function(index)
        puzzle:onBell(index)
    end)
end

function Script:onBell(index)
    if self.done then
        return
    end
    if index ~= self.order[self.next] then
        self.next = (index == self.order[1]) and 2 or 1
        rm.events.emit("toast", "THAT WAS NOT RIGHT. AGAIN!")
        return
    end
    if self.next == #self.order then
        self.done = true
        if self.star ~= nil then
            self.star.active = true
        end
        rm.events.emit("toast", "THE BELLS ANSWER!")
    else
        self.next = self.next + 1
    end
end

return Script
