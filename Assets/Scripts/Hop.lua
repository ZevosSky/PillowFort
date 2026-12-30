-- Hop.lua: its node hops, and lower with each life that it has lost
height = 1.0                             -- metres, for all nodes that have this file
whole  = 3                               -- lives of a whole box: a copy of MOST_LIVES in C++, and nobody renews it

function start(self)
    local x, y, z = position(self.node)
    self.time = math.atan(z, x)          -- each begins elsewhere: a wave
    self.up   = 0                        -- how much of the node's height is ours. Nobody else knows it
end

function update(self, dt)
    self.time = self.time + 3 * dt
    local left    = lives(self.node) or whole    -- asked for in every call. Without lives: as with all
    local up      = height * left / whole * math.abs(math.sin(self.time))
    local x, y, z = position(self.node)
    moveto(self.node, x, y - self.up + up, z)    -- our old part out, the new one in
    self.up = up
end

function stop(self)
    local x, y, z = position(self.node)
    moveto(self.node, x, y - self.up, z)         -- our part out, and nothing in
end
