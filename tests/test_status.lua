-- /xw (and Windower's //xw) start with the build running and when it loaded: a screenshot or video checked against a
-- change is of the build that has it. Each entry is loaded here as an installed copy is (its version line stamped, as
-- install.ps1 does with tools/xiver.py stamp), with the loader and the DLL stood in for, and its status read. The
-- messages are short (the suite's style, polish/MESSAGES.md): one line at load, at most 6 for /xw, the numbers in
-- /xw status all, help one line, and the author xirefined.
-- Run from tests\ with LuaJIT.
local fails = 0
local function check(ok, what)
    if (not ok) then fails = fails + 1; io.write('FAIL ' .. what .. '\n'); end
end
local function short(said, n, who)
    check(#said >= 1 and #said <= n, who .. ': 1 to ' .. n .. ' lines, not ' .. #said);
    for _, l in ipairs(said) do check(#l <= 80, who .. ': a short line, not: ' .. l); end
end
-- status all: the detail for bug reports, no line over about 100 characters
local function long(said, who)
    for _, l in ipairs(said) do check(#l <= 100, who .. ': no line over 100 characters, not: ' .. l); end
end
local function has(said, text)
    for _, l in ipairs(said) do if (l:find(text, 1, true) ~= nil) then return true; end end
    return false;
end

local STAMP = '9.8.7.6';   -- (a build's version, as the installer writes it into the copy)
local function stamped(path, line)
    local f = assert(io.open(path, 'rb')); local src = f:read('*a'); f:close();
    local out, n = src:gsub('(' .. line .. '%s*=%s*)\'[^\']*\'', '%1\'' .. STAMP .. '\'', 1);
    assert(n == 1, path .. ': no version line');
    return out;
end
local function first_line_ok(said, who)
    local l = said[1] or '(nothing said)';
    local t = l:match('^' .. STAMP:gsub('%.', '%%.') .. ', loaded at (%d%d:%d%d)%.$');
    check(t ~= nil, who .. ': the first line says the build and when it loaded, not: ' .. l);
    check(#said >= 2, who .. ': the status follows it');
end

-- The stats the DLL fills (14 values: what /xw reports)
local function fill(t) for i = 0, 13 do t[i] = 0; end t[6] = 1.778; t[12] = 1.686; t[13] = 1.778; end

-- Ashita: the addon table, its events, chat, ffi (the DLL), the suite's update and report
do
    local events, said = {}, {};
    local saved = { ffi = package.loaded.ffi, print = print };
    _G.addon = { path = os.tmpname() .. '_none\\' };
    _G.ashita = { events = { register = function (ev, _, fn) events[ev] = fn; end }, fs = { get_dir = function () return {}; end } };
    _G.AshitaCore = { GetDirect3DDevice = function () return 1; end };
    _G.print = function (s) said[#said + 1] = s; end
    function string.args(s) local t = {}; for w in s:gmatch('%S+') do t[#t + 1] = w; end return t; end
    package.loaded.common = true;
    package.loaded.chat = { header = function () return { append = function (_, m) return m; end }; end, message = function (m) return m; end };
    package.loaded.xiupdate = { start = function () end, step = function () end, command = function () return false; end };
    package.loaded.xireport = { run = function () return ''; end };
    local lib = { xiwide = function () return 1; end, xiwide_stats = fill, xiwide_later = function () end, xiwide_settle = function () end };
    package.loaded.ffi = { cdef = function () end, load = function () return lib; end, cast = function (_, v) return v; end,
                           new = function () return {}; end };
    local chunk = assert(loadstring(stamped('../addon/xiwide.lua', 'addon%.version'), '=addon/xiwide.lua'));
    chunk();
    check(_G.addon.author == 'xirefined', 'Ashita: the author is xirefined');
    events.load();
    events.d3d_present();   -- (the first frame: on, as remembered)
    check(#said == 1 and said[1] == STAMP .. ' on. /xw for its status.', 'Ashita: one line at load, not: ' .. table.concat(said, ' | '));
    said = {};
    local e = { command = '/xw', blocked = false };
    events.command(e);
    events.d3d_present();   -- (the command made at the next frame)
    check(e.blocked, 'Ashita: /xw is taken');
    first_line_ok(said, 'Ashita /xw');
    short(said, 6, 'Ashita /xw');
    check(has(said, 'On: the 3D picture fits your screen.'), 'Ashita /xw: says it is on');
    check(not has(said, 'aspect: '), 'Ashita /xw: the numbers only in /xw status all');
    said = {};
    events.command({ command = '/xw status' }); events.d3d_present();
    first_line_ok(said, 'Ashita /xw status');
    short(said, 6, 'Ashita /xw status');
    said = {};
    events.command({ command = '/xw status all' }); events.d3d_present();
    first_line_ok(said, 'Ashita /xw status all');
    check(has(said, 'aspect: the screen 1.778, the game asked its builder for 1.686'), 'Ashita /xw status all: the screen\'s shape and the one the game asked for, not the last viewport\'s');
    check(has(said, 'picture: on') and has(said, 'builder: not found, 0 built, 0 for the screen'), 'Ashita /xw status all: on, and the projection counts');
    check(has(said, 'at the device: 0 projections'), 'Ashita /xw status all: the report\'s lines');
    long(said, 'Ashita /xw status all');
    local n = #said;
    said = {};
    events.command({ command = '/xw all' }); events.d3d_present();
    check(#said == n and has(said, 'picture: on'), 'Ashita /xw all: the same as /xw status all');
    said = {};
    events.command({ command = '/xw status x' }); events.d3d_present();
    check(#said == 1 and said[1] == '/xw status takes all, or nothing.', 'Ashita /xw status x: refused, not: ' .. table.concat(said, ' | '));
    said = {};
    events.command({ command = '/xw nonsense' }); events.d3d_present();
    short(said, 1, 'Ashita /xw help');
    package.loaded.ffi = saved.ffi; _G.print = saved.print;
    _G.addon, _G.ashita, _G.AshitaCore = nil, nil, nil;
end

-- Windower: its windower table and package.loadlib (the DLL as a Lua module)
do
    local events, said = {}, {};
    local saved = package.loadlib;
    _G._addon = {};
    _G.windower = { addon_path = 'none\\', add_to_chat = function (_, s) said[#said + 1] = (s:gsub('^%[xiwide%] ', '')); end,
                    register_event = function (ev, fn) events[ev] = fn; end, get_dir = function () return {}; end };
    local N = { stats = function () local t = {}; fill(t); return t; end, on = function () return 1; end };
    package.loadlib = function () return function () return N; end; end
    local chunk = assert(loadstring(stamped('../windower/xiwide/xiwide.lua', '_addon%.version'), '=windower/xiwide/xiwide.lua'));
    chunk();
    check(_G._addon.author == 'xirefined', 'Windower: the author is xirefined');
    events.load();
    events.prerender();   -- (on made at the game's next frame, and the load line said then)
    check(#said == 1 and said[1] == STAMP .. ' on. //xw for its status.', 'Windower: one line at load, not: ' .. table.concat(said, ' | '));
    said = {};
    events['addon command']();
    first_line_ok(said, 'Windower //xw');
    short(said, 6, 'Windower //xw');
    check(has(said, 'On: the 3D picture fits your screen.'), 'Windower //xw: says it is on');
    check(not has(said, 'aspect: '), 'Windower //xw: the numbers only in //xw status all');
    said = {};
    events['addon command']('status');
    first_line_ok(said, 'Windower //xw status');
    short(said, 6, 'Windower //xw status');
    said = {};
    events['addon command']('status', 'all');
    first_line_ok(said, 'Windower //xw status all');
    check(has(said, 'aspect: the screen 1.778, the game asked its builder for 1.686'), 'Windower //xw status all: the screen\'s shape and the one the game asked for');
    check(has(said, 'picture: on') and has(said, 'builder: not found, 0 built, 0 for the screen'), 'Windower //xw status all: on, and the projection counts');
    long(said, 'Windower //xw status all');
    local n = #said;
    said = {};
    events['addon command']('all');
    check(#said == n and has(said, 'picture: on'), 'Windower //xw all: the same as //xw status all');
    said = {};
    events['addon command']('status', 'x');
    check(#said == 1 and said[1] == '//xw status takes all, or nothing.', 'Windower //xw status x: refused, not: ' .. table.concat(said, ' | '));
    said = {};
    events['addon command']('nonsense');
    short(said, 1, 'Windower //xw help');
    -- //xw report: report.txt beside the addon, the build and the status lines in it (the file stood in for)
    local real_open, wrote, path = io.open, {}, nil;
    io.open = function (p, m)
        if (m == 'w') then path = p; return { write = function (_, ...) for _, v in ipairs({ ... }) do wrote[#wrote + 1] = v; end end, close = function () end }; end
        return real_open(p, m);
    end
    said = {};
    events['addon command']('report');
    io.open = real_open;
    local text = table.concat(wrote);
    check(path == 'none\\report.txt', 'Windower //xw report: report.txt in the addon\'s folder (got ' .. tostring(path) .. ')');
    check(text:find('^xiwide ' .. STAMP:gsub('%.', '%%.') .. ' on Windower 4') ~= nil and text:find('aspect: the screen 1.778, the game asked its builder for 1.686', 1, true) ~= nil,
          'Windower //xw report: the build and the status in it');
    check((said[1] or ''):find('report.txt', 1, true) ~= nil, 'Windower //xw report: says where it is');
    package.loadlib = saved; _G.windower, _G._addon = nil, nil;
end

io.write(('test_status.lua: %s\n'):format(fails == 0 and 'one line at load, the status short and starting with the build, the numbers in status all' or (fails .. ' FAILED')));
os.exit(fails == 0 and 0 or 1);
