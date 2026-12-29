-- The time of a picture where most things are: opt.level, opt.scroll (hexadecimal) and opt.seed.
-- Nothing hurts the hero. The time goes from the frame interrupt to the moment when the next picture is ready.
local SIZE, SHOWN = 26, 25
local seed = tonumber(opt.seed or "10")
local function rnd(n) seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF; return (seed >> 16) % n end
local WAYS = { { "P" }, { "P" }, { "P" }, { "P", "Q" }, { "P", "Q" }, {}, {}, { "Q" }, { "P" }, { "P", "SPACE" }, { "O" }, { "O", "Q" } }
local held, till, set, began = {}, 0, false, 0
local times, most, count, sprites, slowest, at_most = {}, 0, 0, 0, 0, 0
local function press(w) for _, k in ipairs(held) do key(k, false) end; for _, k in ipairs(w) do key(k, true) end; held = w end
local function now() return machine.time:as_double() end
frame_tap = mem:install_write_tap(sym["frames"] & 0xFFFF, sym["frames"] & 0xFFFF, "frame", function() began = now() end)
ready_tap = mem:install_write_tap(sym["things.sprites_before"] & 0xFFFF, sym["things.sprites_before"] & 0xFFFF, "ready", function(_, v)
  if not set or cpu.state["PC"].value < 0xC000 then return end
  local t = (now() - began) * 1000
  count = count + 1
  if t > slowest then slowest = t end
  times[#times + 1] = t
  if v > sprites then sprites = v end
end)
frame_hook = emu.add_machine_frame_notifier(function()
  if now() < 10 then return end
  local passes = peekw("passes_done")
  if passes == 0 then
    poke("game", 4, tonumber(opt.level))
    local f = math.floor(now() * 50) % 60
    if now() > 12 then if f < 10 then press({ "SPACE" }) else press({}) end end
    return
  end
  if passes == 2 and not set then
    set = true
    local s = tonumber(opt.scroll, 16)
    local x = s + 0x60
    poke("game", 7, s & 255); poke("game", 8, s >> 8); poke("game", 11, s & 255); poke("game", 12, s >> 8); poke("game", 10, 0x20)
    poke("hero", 3, x & 255); poke("hero", 4, x >> 8); poke("hero", 6, 0x20); poke("hero", 7, 0x20)
  end
  poke("hero", 19, 254 + (passes & 1)); poke("game", 5, 9)
  if passes >= till then press(WAYS[rnd(#WAYS) + 1]); till = passes + 8 end
  local n = 0
  for i = 0, 14 do n = n + peek("things", i * SIZE + SHOWN) end
  if n > most then most = n; machine.video:snapshot() end
end)
stop_hook = emu.add_machine_stop_notifier(function()
  table.sort(times)
  say("level %d: %d pictures, most things %d, most sprites %d, time of a picture %.1f ms in the middle, %.1f for 99 of 100, %.1f at most, late %d", tonumber(opt.level) + 1, count, most, sprites,
    times[#times // 2 + 1] or 0, times[#times * 99 // 100] or 0, slowest, peekw("frames_late"))
end)
