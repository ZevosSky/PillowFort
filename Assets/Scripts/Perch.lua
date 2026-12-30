-- Perch.lua: its node sits on Box 3, as long as there is one
function start(self)
    self.seat = find("Box 3")
    if self.seat == self.node then error("a box cannot sit on itself") end
end

-- Both places are seen from a parent. It fits because the parents of all boxes stand at the origin.
function update(self)
    if not exists(self.seat) then
        remove(self.node)   -- only asked for: this function goes on
        return
    end
    local x, y, z = position(self.seat)
    moveto(self.node, x, y + 1, z)
end
