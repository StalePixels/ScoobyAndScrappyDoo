-- Pictures of the screen, and the state then. opt.at has the times in seconds, opt.keys what to press:
-- TIME:KEY or TIME:KEY:SECONDS. opt.level starts at a level, opt.lives gives lives.
local at, done = {}, 0
for t in (opt.at or "24"):gmatch("[%d.]+") do at[#at + 1] = tonumber(t) end
frame_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if at[done + 1] and now >= at[done + 1] then
    done = done + 1
    machine.video:snapshot()
    say("%.1f pc %04x frames %d passes %d pictures %d late %d scroll %04x hero y %02x level %d lives %d", now, cpu.state["PC"].value,
      peek("frames"), peekw("passes_done"), peekw("pictures"), peekw("frames_late"), peekw("game", 7), peek("hero", 7), peek("game", 4), peek("game", 5))
  end
  if opt.level and peekw("passes_done") == 0 then poke("game", 4, tonumber(opt.level)) end
  if opt.lives then poke("game", 5, tonumber(opt.lives)) end
end)
