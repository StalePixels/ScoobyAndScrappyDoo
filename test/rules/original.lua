-- Runs the original in a 48K Spectrum in MAME, from the memory that its tape
-- leaves, and writes the time of each pass.
--   SCOOBY_IMAGE  64K of its memory    SCOOBY_LOG  the file to write
--   SCOOBY_PLAN   "pass:joystick,..." the Kempston value from that pass on
--   SCOOBY_LEVEL  0 to 3               SCOOBY_SNAPS  passes to take a picture of
local out = assert(io.open(os.getenv("SCOOBY_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, iosp = cpu.spaces["program"], cpu.spaces["io"]
local f = assert(io.open(os.getenv("SCOOBY_IMAGE"), "rb"))
local image = f:read("a"); f:close()
local plan, snaps = {}, {}
for p, v in (os.getenv("SCOOBY_PLAN") or ""):gmatch("(%d+):(%d+)") do plan[tonumber(p)] = tonumber(v) end
for p in (os.getenv("SCOOBY_SNAPS") or ""):gmatch("%d+") do snaps[tonumber(p)] = true end
local level = tonumber(os.getenv("SCOOBY_LEVEL") or "0")
local frame, joy, pass, stage = 0, 0, -1, 0
local r8 = function(a) return mem:read_u8(a) end
frames = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if stage == 0 and frame == 5 then
        for a = 0x4000, 0xFFFF do mem:write_u8(a, image:byte(a + 1)) end
        for n = 0, 7 do mem:write_u8(0x5BA8 + n, image:byte(0xF035 + n + 1)) end
        cpu.state["PC"].value = 0xF045
        stage = 1
    elseif stage == 1 and frame == 20 then joy = 16
    elseif stage == 1 and frame == 30 then joy = 0 end
end)
ports = iosp:install_read_tap(0, 0xFFFF, "joystick", function(a, v)
    if a & 0xFF == 0x1F then return joy end
end)
-- Calls fn when the instruction near `pc` writes to `a`.
local function at(a, pc, name, fn)
    _G["tap" .. name] = mem:install_write_tap(a, a, name, function()
        local now = cpu.state["PC"].value
        if now >= pc and now <= pc + 5 then return fn() end
    end)
end
at(0x5B94, 0xD97E, "level", function() return level * 5 end)
at(0xDA1B, 0xDA1F, "intro", function()
    out:write(string.format("intro %.4f\n", m.time:as_double() * 50.08))
    if frame > 180 then joy = 16 end
end)
at(0x5B9B, 0xDF54, "pass", function()
    if pass < 0 then joy = 0 end
    pass = pass + 1
    if plan[pass] then joy = plan[pass] end
    if snaps[pass] then m.video:snapshot() end
    local n = 0
    for i = 0, 14 do n = n + (r8(0x5DA0 + 32 * i) & 1) end
    out:write(string.format("%d %.3f x%04x y%02x ph%02x things%d\n", pass, m.time:as_double() * 50.08, mem:read_u16(0x5B97), r8(0x5D87), r8(0x5B96), n))
    out:flush()
end)
