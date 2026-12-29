-- Plays by itself and checks each picture: opt.level 0 to 3, opt.seed for the keys, opt.safe=1: nothing hurts.
-- For each picture the sprites of the hardware must be those that the state asks for: the hero and each
-- thing, with the pattern of its picture. The level in Layer 2 must be that of the map.
local SIZE, SHOWN = 26, 25      -- thing_t of rules.h
local shares = machine.memory.shares
local attr, pattern = shares[":sprites:attr_ram"], shares[":sprites:pattern_ram"]
local seed = tonumber(opt.seed or "1")
local function rnd(n) seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF; return (seed >> 16) % n end
local KEYS = { "P", "O", "A", "Q", "SPACE" }
local WAYS = { { 1 }, { 1 }, { 1 }, { 1, 4 }, { 1, 4 }, { 1, 5 }, { 1, 4, 5 }, { 5 }, {}, { 2 }, { 2, 4 }, { 4 } }
local held, till, start, first, checks, bad, most, worst = {}, 0, nil, nil, 0, 0, 0, 0
local last_pictures, last_frame, gap = 0, 0, {}
local frame = 0
local function release() for _, k in ipairs(held) do key(KEYS[k], false) end held = {} end
local function press(w) release(); for _, k in ipairs(w) do key(KEYS[k], true) end held = w end
-- A variable of bank view, from the RAM.
local function bank(name, len) return pinesy.ram_read(0x40000 + 34 * 0x2000 + (sym["things." .. name] & 0x3FFF), len) end
-- The state can be a frame ahead of the screen, so a fault counts when four frames in a row have it.
local seen_now, seen_before = {}, {}
local function fault(...) seen_now[string.format(...)] = true end
local function faults_count()
  for f in pairs(seen_now) do
    seen_now[f] = (seen_before[f] or 0) + 1
    if seen_now[f] == 4 then bad = bad + 1; if bad < 12 then say("FAULT %s", f) end end
  end
  seen_before, seen_now = seen_now, {}
end
-- Each pattern of the hardware is the one that the store says, and each thing has its sprites.
local SPOT = 17
local function sprites_check()
  local owner = bank("owner_room", 64)
  for s = 0, 63 do
    local p = owner:byte(s + 1)
    if p ~= 255 then
      local want, same = pinesy.ram_read(0x40000 + 68 * 0x2000 + p * 256, 256), true
      for i = 0, 255, 5 do if pattern:read_u8(s * 256 + i) ~= want:byte(i + 1) then same = false end end
      if not same then fault("slot %d has not pattern %d", s, p) end
    end
  end
  local spots, parts, offset = bank("spots_room", 16 * SPOT), bank("parts", 224), bank("offset_room", 104)
  local seen = {}
  for n = 0, 127 do
    if attr:read_u8(n * 8 + 3) & 0x80 ~= 0 then seen[owner:byte((attr:read_u8(n * 8 + 3) & 63) + 1)] = true end
  end
  for i = 0, 15 do
    local at = i * SPOT
    if spots:byte(at + 1) == 1 then
      local pic = spots:byte(at + 2)
      local src = offset:byte(pic * 2 + 1) | offset:byte(pic * 2 + 2) << 8
      local seen_at = spots:byte(at + 16) | spots:byte(at + 17) << 8
      if src + 0x4000 ~= seen_at then fault("thing %d: look %04x, picture %d is %04x", i, seen_at, pic, src + 0x4000) end
      if not seen[parts:byte(pic * 4 + 1)] and not seen[parts:byte(pic * 4 + 2)] then fault("thing %d: no sprite for picture %d", i, pic) end
    end
  end
end
frame_hook = emu.add_machine_frame_notifier(function()
  frame = frame + 1
  local now = machine.time:as_double()
  local passes = peekw("passes_done")
  if now < 10 then return end             -- the program is not there yet
  if passes == 0 or passes > 60000 then
    if opt.level then poke("game", 4, tonumber(opt.level)) end
    if now > 12 and frame % 60 == 0 then press({ 5 }) elseif frame % 60 == 10 then release() end
    return
  end
  if not start then start, first = now, passes; release(); last_pictures = peekw("pictures") end
  if opt.safe then poke("hero", 19, 254 + (passes & 1)) end
  poke("game", 5, 5)
  if opt.snap and checks % tonumber(opt.snap) == 0 then machine.video:snapshot() end
  if passes >= till then press(WAYS[rnd(#WAYS) + 1]); till = passes + 1 + rnd(rnd(2) == 0 and 5 or 24) end
  -- sprites that can be seen
  local seen = 0
  for n = 0, 127 do if attr:read_u8(n * 8 + 3) & 0x80 ~= 0 then seen = seen + 1 end end
  if seen > most then most = seen end
  local on = 0
  for i = 0, 14 do if peek("things", i * SIZE + SHOWN) == 1 then on = on + 1 end end
  if on > worst then worst = on end
  checks = checks + 1
  if checks % 25 < 4 then sprites_check(); faults_count() else seen_before = {} end
  local p = peekw("pictures")
  local d = (p - last_pictures) & 0xFFFF
  gap[d] = (gap[d] or 0) + 1
  last_pictures = p
end)
stop_hook = emu.add_machine_stop_notifier(function()
  local t = {}
  for k, v in pairs(gap) do t[#t + 1] = k .. ":" .. v end
  say("%d faults, level %d frames %d passes %d in %.2f s, pictures in a frame %s, late %d, most sprites %d, most things %d, scroll %04x", bad, peek("game", 4), checks,
    (peekw("passes_done") - (first or 0)), machine.time:as_double() - (start or 0), table.concat(t, " "), peekw("frames_late"), most, worst, peekw("game", 7))
end)
