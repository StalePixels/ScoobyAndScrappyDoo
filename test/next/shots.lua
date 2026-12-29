-- Pictures for the project's page: the runners, then a place of a level. opt.level 0 to 3, opt.scroll in
-- hexadecimal, opt.y the hero's line, opt.walk how many passes to go right, opt.fly 0 to 5: how much to fly. A picture each 12 passes.
local set, last = false, -1
frame_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if now < 11 then return end
  local p = peekw("passes_done")
  if p == 0 then
    poke("game", 4, tonumber(opt.level))
    key("SPACE", (now > 12 and now < 12.2) or (now > 14.5 and now < 14.7))
    if now > 13.6 and not order then order = true; machine.video:snapshot() end
    return
  end
  if p == 2 and not set then
    set = true
    local s, x, y = tonumber(opt.scroll, 16), tonumber(opt.scroll, 16) + 0x60, tonumber(opt.y, 16)
    for _, o in ipairs({ 7, 11 }) do poke("game", o, s & 255); poke("game", o + 1, s >> 8) end
    if opt.level == "2" then poke("hero", 11, 4); poke("hero", 9, 0x48) end
    poke("game", 10, y); poke("hero", 3, x & 255); poke("hero", 4, x >> 8); poke("hero", 6, y); poke("hero", 7, y)
  end
  poke("hero", 19, 255)
  local walk = tonumber(opt.walk or "60")
  key("P", p > 3 and p < walk)
  if opt.fly then key("Q", p % 5 < tonumber(opt.fly)) end
  key("SPACE", p % 24 == 23)
  if p ~= last and p % 6 == 0 and p > walk // 2 then machine.video:snapshot() end
  last = p
end)
