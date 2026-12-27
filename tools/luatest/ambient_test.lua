-- /ambient as addons\vanacore\vana\zonelight.lua takes it: a strength is saved, Ashita's colour (<r> <g> <b>) never is.
--   luarun ambient_test.lua <zonelight.lua>
local KEY = 'graphics.effects/ambient_force'
local config, handlers, reloads = {}, {}, 0
vana = {
    config = {
        get = function (s, k) return config[s .. '/' .. k] end,
        set = function (s, k, v) config[s .. '/' .. k] = v end,
        hold = function () end, release = function () return 0 end,
    },
    graphics = { reload = function () reloads = reloads + 1 end },
    events = { on = function (event, fn) handlers[event] = fn end },
    log = function () end,
}
local say = print
print = function () end
assert(loadfile(arg[1]))({})
local failures, checks = 0, 0
local function try(line, before, taken, after)
    config = { [KEY] = before }
    reloads = 0
    local was = handlers.command({ command = line })
    checks = checks + 1
    if was ~= taken or config[KEY] ~= after or (before == after and reloads > 0 and line:find('%d+ %d+')) then
        failures = failures + 1
        say(('FAIL %s: taken %s, %s -> %s, wanted %s'):format(line, tostring(was), tostring(before), tostring(config[KEY]), tostring(after)))
    end
end
try('/ambient 255 255 255', '0.45', true, '0.45')
try('/ambient  0  0  0', '0.45', true, '0.45')
try('/ambient 255 255 255', nil, true, nil)
try('/ambient 50', '0.45', true, '0.5')
try('/ambient 50%', nil, true, '0.5')
try('/ambient 0.3', '0.45', true, '0.3')
try('/ambient 0', '0.45', true, nil)
try('/ambient off', '0.45', true, nil)
try('/ambient', '0.45', true, nil)
try('/ambient on', nil, true, '0.5')
try('/ambientx 1 2 3', '0.45', false, '0.45')
say(('ambient: %d checks, %d failed'):format(checks, failures))
os.exit(failures == 0 and 0 or 1)
