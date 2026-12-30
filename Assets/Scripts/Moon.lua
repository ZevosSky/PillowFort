-- Moon.lua: as Planet.lua, but faster
speed = 1.60                     -- radians in a second

function update(self, dt)
    turn(self.node, speed * dt)
end
