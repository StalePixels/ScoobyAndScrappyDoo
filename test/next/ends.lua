-- Goes through the game's order: each level ends at once, then the last picture, a new game, and game
-- over. A picture is saved at each stage. The levels must come in their order.
local stage, at, down, order = "menu", 0, false, {}
local function now() return machine.time:as_double() end
local function snap(what) machine.video:snapshot(); say("%.1f %s: level %d lives %d score %02x%02x%02x", now(), what, peek("game", 4) + 1, peek("game", 5), peek("game", 0), peek("game", 1), peek("game", 2)) end
local function go(s) stage, at = s, now() end
local function fire(on) if on ~= down then key("SPACE", on); down = on end end
local passes, over = 0, false
frame_hook = emu.add_machine_frame_notifier(function()
  if now() < 11.5 then return end
  local t, p = now() - at, peekw("passes_done")
  if stage == "menu" then snap("menu"); go("start") return end
  if stage == "start" then fire(t < 0.2); if t > 0.5 then passes = p; go("chase") end return end
  if stage == "chase" then
    if t > 1.3 and not order.chase then snap("chase"); order.chase = true end
    fire(t > 1.5)
    if p ~= passes then fire(false); order.chase, order.look = nil, nil; order[#order + 1] = peek("game", 4) + 1
      go("play") end
    return
  end
  if stage == "play" then
    if t > 0.35 and not order.look then     -- in level 3 he is on the carpet
      order.look = true
      local carpet = peek("hero", 11) & 4 ~= 0
      if carpet ~= (peek("game", 4) == 2) then say("FAULT carpet in level %d: %s", peek("game", 4) + 1, tostring(carpet)) end
      machine.video:snapshot()
    end
    if t < 0.5 then return end
    if over then
      poke("game", 5, 1)
      if peek("hero", 7) < 0x60 and t < 1 then poke("hero", 6, 0x7E); poke("hero", 7, 0x7E) end
    else
      poke("game", 7, 0x28); poke("game", 8, 0x0F); poke("hero", 6, 0x48); poke("hero", 7, 0x48)
      key("P", true)
    end
    if p == passes and t > 1.2 then key("P", false); snap(over and "over" or "complete"); order[#order + 1] = "end"; go("text"); return end
    passes = p
    return
  end
  if stage == "text" then
    fire(t > 0.3 and t < 0.5)
    if t > 0.7 then
      if over then say("order %s", table.concat(order, " ")); go("rest")
      elseif #order == 8 then go("last") else passes = p; go("chase") end
    end
    return
  end
  if stage == "last" then
    fire(t > 1 and t < 1.2)
    if t > 0.7 and not over then snap("the end"); over = true end
    if t > 1.5 then passes = p; go("chase") end
    return
  end
  if stage == "rest" and t > 0.5 then snap("a new game after it"); go("done") end
end)
