-- Planet.lua: turns its node about its own upright axis
speed = 0.35                     -- radians in a second

function update(self, dt)
    turn(self.node, speed * dt)
end
