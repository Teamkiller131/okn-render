-- OmniKillerNexus — 2D vertical slice, authored in Lua (hot-reloadable).
-- Edit this file while okn-slice_app is running to see the level change live.

set_gravity(20)

-- Level geometry as data: a table of platform specs.
local platforms = {
  { x = 0,  y = -30, w = 600, h = 30, r = 60,  g = 140, b = 70 },  -- ground
  { x = 90, y = 0,   w = 60,  h = 12, r = 90,  g = 110, b = 90 },  -- platform
}
for _, p in ipairs(platforms) do
  spawn_ground(p.x, p.y, p.w, p.h, p.r, p.g, p.b)
end

-- The player (checker-textured in the app) and a couple of dynamic crates.
spawn_player(-40, 40, 16, 16, 255, 255, 255)
spawn_box(30, 60, 14, 14, 220, 120, 60)
spawn_box(34, 90, 12, 12, 200, 90, 150)

-- Gameplay state + triggers, in Lua.
land_count = 0

function on_land()
  land_count = land_count + 1
  if play_sound then play_sound() end   -- host-injected (app only)
end

function on_update(dt)
  -- room for scripted behavior (AI, spawns, win conditions)
end
