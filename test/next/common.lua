local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local function say(...) print("probe: " .. string.format(...)) end
-- A variable in main memory, by its name in C.
local function peek(name, at) return mem:read_u8((sym[name] & 0xFFFF) + (at or 0)) end
local function peekw(name, at) return peek(name, at) | peek(name, (at or 0) + 1) << 8 end
local function poke(name, at, v) mem:write_u8((sym[name] & 0xFFFF) + at, v) end
local keymap = {}
for tag, port in pairs(machine.ioport.ports) do
  for n, field in pairs(port.fields) do keymap[tag .. "|" .. n] = field end
end
local down = {}
local function find(c)
  for n, field in pairs(keymap) do
    local t = n:match("|(.*)$")
    if t == c or t:match("^" .. c:gsub("%p", "%%%0") .. "%s") or (#c == 1 and t:match("^" .. c:lower() .. "%s+" .. c .. "%s")) then return field end
  end
end
local function key(c, on)
  local f = find(c)
  if not f then say("no key %s", c) return end
  if on then f:set_value(1) else f:clear_value() end
end
local iosp = cpu.spaces["io"]
local function nextreg(n)
  local was = iosp:read_u8(0x243B)
  iosp:write_u8(0x243B, n)
  local v = iosp:read_u8(0x253B)
  iosp:write_u8(0x243B, was)
  return v
end
-- opt.keys: what to press, TIME:KEY or TIME:KEY:SECONDS.
local presses = {}
for t, k, d in (opt.keys or ""):gmatch("([%d.]+):(%w+):?([%d.]*)") do presses[#presses + 1] = { tonumber(t), k, tonumber(d) or 0.2 } end
keys_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  for _, p in ipairs(presses) do
    if not p[4] and now >= p[1] then p[4] = now + p[3]; key(p[2], true)
    elseif p[4] and p[4] > 0 and now >= p[4] then p[4] = -1; key(p[2], false) end
  end
end)
-- opt.hz=60 changes the video while the program starts.
if opt.hz == "60" then
  local set = false
  hz_hook = emu.add_machine_frame_notifier(function()
    if not set and machine.time:as_double() > 7.5 then
      set = true
      local was = iosp:read_u8(0x243B)
      iosp:write_u8(0x243B, 5)
      iosp:write_u8(0x253B, iosp:read_u8(0x253B) | 4)
      iosp:write_u8(0x243B, was)
    end
  end)
end
