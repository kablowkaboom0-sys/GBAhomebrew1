-- Midnight Touge - GBA Lua port
-- Original pseudo-3D mountain-pass racer. Built for gbalua's PICO-8-flavored
-- Lua dialect. No copyrighted game assets or music are used.

local frame = 0
local speed = 0
local steer = 0
local steer_input = 0
local lateral_pos = 0
local lateral_vel = 0
local distance = 0
local curve = 0
local handbrake = false

function road_center(y)
  local depth = 160 - y
  return 120 + curve * depth * depth / 4200
end

function road_half(y)
  local depth = 160 - y
  return 8 + depth * depth / 30
end

function draw_car(x, y, rival)
  local body = 8
  if (rival) then body = 12 end
  rectfill(x - 13, y - 4, x + 13, y + 8, 0)
  rectfill(x - 10, y - 9, x + 10, y + 5, body)
  rectfill(x - 7, y - 12, x + 7, y - 6, 5)
  rectfill(x - 6, y - 11, x + 6, y - 8, 6)
  rectfill(x - 11, y + 1, x - 8, y + 3, 8)
  rectfill(x + 8, y + 1, x + 11, y + 3, 8)
  rectfill(x - 8, y + 5, x - 4, y + 8, 0)
  rectfill(x + 4, y + 5, x + 8, y + 8, 0)
end

function draw_mountains()
  for x = 0, 239 do
    local ridge = 37 + ((x * 13 + x * x / 19) % 21)
    rectfill(x, ridge, x, 58, 2)
  end
  for i = 1, 18 do
    local sx = (i * 47 + 19) % 240
    local sy = 12 + (i * 17) % 32
    pset(sx, sy, 7)
  end
end

function draw_road()
  for y = 59, 159 do
    local center = road_center(y)
    local half = road_half(y)
    local left = center - half
    local right = center + half
    local stripe = (flr((y + frame / 2) / 5) % 2) == 0
    local shoulder = 6
    if (stripe) then shoulder = 7 end
    rectfill(0, y, 239, y, 3)
    rectfill(left - 4, y, left, y, shoulder)
    rectfill(right, y, right + 4, y, shoulder)
    local asphalt = 5
    if (flr((y + frame / 2) / 7) % 2) == 0 then asphalt = 6 end
    rectfill(left + 1, y, right - 1, y, asphalt)
    if (flr((y + frame / 2) / 9) % 2) == 0 then
      local dash = 1 + (160 - y) / 25
      rectfill(center - dash / 2, y, center + dash / 2, y, 10)
    end
  end

  for i = 0, 6 do
    local y = 68 + i * 13
    local center = road_center(y)
    local half = road_half(y)
    local post_h = 2 + (160 - y) / 18
    rectfill(center - half - 8, y - post_h, center - half - 7, y, 7)
    rectfill(center + half + 6, y - post_h, center + half + 7, y, 7)
  end
end

function draw_hud()
  rectfill(0, 0, 239, 17, 0)
  print("MIDNIGHT TOUGE", 7, 3, 7)
  print("KM/H", 177, 3, 6)
  print(speed, 207, 3, 10)
  rectfill(7, 13, 95, 16, 5)
  rectfill(7, 13, 7 + speed * 88 / 220, 16, 11)
  rectfill(0, 151, 239, 159, 0)
  print("DIST", 7, 153, 6)
  print(distance, 35, 153, 7)
  print("SLIP", 104, 153, 6)
  rectfill(132, 154, 190, 157, 5)
  local slip = abs(lateral_vel)
  if (slip > 2048) then slip = 2048 end
  local slip_color = 11
  if (slip > 900) then slip_color = 10 end
  rectfill(132, 154, 132 + slip * 58 / 2048, 157, slip_color)
  if (handbrake) then print("DRIFT", 199, 153, 10) end
end

function _init()
  frame = 0
  speed = 0
  steer = 0
  lateral_pos = 0
  lateral_vel = 0
  distance = 0
  curve = 0
  handbrake = false
end

function _update60()
  steer_input = 0
  if (btn(0)) then steer_input = -1 end
  if (btn(1)) then steer_input = 1 end

  steer += steer_input * 4
  if (steer_input == 0) then steer = steer * 7 / 8 end
  steer = mid(-42, steer, 42)

  handbrake = btn(5)
  if (btn(4)) then speed += 2 else speed -= 1 end
  if (btn(3)) then speed -= 2 end
  if (handbrake) then speed -= 1 end
  speed = mid(0, speed, 220)

  -- Speed-sensitive grip. B reduces grip so lateral momentum builds into a drift.
  local grip = 210 - speed / 4
  if (grip < 155) then grip = 155 end
  if (handbrake) then grip = 48 end

  local steering_force = steer * (speed + 35) / 90
  lateral_vel += steering_force
  lateral_vel -= lateral_vel * grip / 256
  lateral_vel = mid(-3072, lateral_vel, 3072)
  lateral_pos += lateral_vel

  local road_limit = (road_half(137) - 14) * 256
  if (road_limit < 0) then road_limit = 0 end
  if (lateral_pos > road_limit) then
    lateral_pos = road_limit
    speed -= 3
    lateral_vel = lateral_vel / 2
  end
  if (lateral_pos < -road_limit) then
    lateral_pos = -road_limit
    speed -= 3
    lateral_vel = lateral_vel / 2
  end
  speed = mid(0, speed, 220)

  if (btnp(8)) then _init() end

  curve = sin(frame / 720) * 18
  if (flr(frame / 480) % 2) == 1 then curve = -curve end
  if (speed > 0) then distance += speed / 30 + 1 end
  frame += 1
end

function _draw()
  cls(1)
  draw_mountains()
  draw_road()

  local player_x = road_center(137) + lateral_pos / 256
  local rival_x = road_center(130) - steer / 3
  draw_car(rival_x, 118, true)
  draw_car(player_x, 137, false)

  if (abs(lateral_vel) > 520) then
    local puff = flr(frame / 3) % 4
    rectfill(player_x - 18 - puff, 140, player_x - 15 - puff, 142, 6)
    rectfill(player_x + 14 + puff, 143, player_x + 17 + puff, 145, 6)
  end

  draw_hud()
end
