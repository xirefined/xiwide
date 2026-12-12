--[[
* xiwide - the 3D picture in the shape of the screen, for FFXI on Windower 4.
*
* The game projects some scenes for another screen shape (on a 16:9 screen the character creator for 4:3, the world
* for 1.686). xiwide gives the game's perspective builder the screen's shape, sets the camera's own aspect value to
* match, and corrects any perspective projection still made for another shape as it reaches the graphics card. The
* game's 2D and the characters' shadows are left as they are.
*
*   //xw                 the build running and when it loaded; whether it is on, and what isn't working
*   //xw status all      the same, then what a bug report needs (what it has done, and the shape the game itself
*                        asked for)
*   //xw on | off        the 3D picture in the screen's shape / in the game's own (remembered in xiwide.cfg; on by
*                        default)
*   //xw report          what a bug report needs, in report.txt in this folder (no names in it)
*
* Windower's Config plugin has an aspect ratio setting of its own (AdjustAspectRatio): //xw status all says what shape
* the game asked for, which is what Config left it at.
--]]

_addon.name     = 'xiwide';
_addon.author   = 'xirefined';
_addon.version  = '0.4.0';
_addon.commands = { 'xiwide', 'xw' };

local dir = (windower.addon_path:gsub('[\\/]+$', ''));
local dll_name = ('xiwide-%s-windower.dll'):format(_addon.version);
local cfg = dir .. '\\xiwide.cfg';
local N = nil;
local want, on = false, false;
local told = nil;   -- (a reply, the load line or a command's, said once its switch is made: see switch below)
local loaded_at = '?';   -- (when this build loaded: //xw says it first)
local function say(msg) windower.add_to_chat(207, '[xiwide] ' .. msg); end

local function read_on()
    local f = io.open(cfg, 'r');
    if (f == nil) then return true; end
    local t = f:read('*a') or ''; f:close();
    return t:find('on=off', 1, true) == nil;
end
local function save_on(v)
    local f = io.open(cfg, 'w');
    if (f ~= nil) then f:write(('on=%s\n'):format(v and 'on' or 'off')); f:close(); end
end

-- a number with no trailing zeros, to 3 places (1.778, 1.5)
local function num(x) local t = ('%.3f'):format(x):gsub('0+$', ''):gsub('%.$', ''); return t; end

-- The report's lines (the same as Ashita's: numbers only, no paths or names), also said by //xw status all.
local function lines(s)
    return {
        ('xiwide: %s%s'):format(on and 'on' or 'off', (want and not on) and ' (waiting for the game\'s graphics)' or ''),
        ('builder: %s, %d built, %d for the screen'):format(s[7] > 0 and ('found (%d calls)'):format(s[7]) or 'not found', s[8], s[9]),
        ('at the device: %d projections, %d corrected, %d as they were, %d set again'):format(s[1], s[2], s[3], s[4]),
        ('aspect: the screen %s, the game asked its builder for %s'):format(num(s[13]), num(s[12])),
        ('aspect at the device: projected for %s, the viewport %s'):format(num(s[5]), num(s[6])),
        ('camera: %s, its aspect value set %d times'):format(s[10] == 1 and 'found' or 'not found', s[11]),
    };
end

-- //xw: the build line, then what a player needs (on or off, and what isn't working: a line each). //xw status all
-- adds what a bug report or the maintainer needs: on or off with what the counts mean, then the report's lines (short
-- label: values lines).
local function status(all)
    local s = N.stats(14);
    -- (the build running, and since when: a screenshot or video checked against a change is of the build that has it)
    say(('%s, loaded at %s.'):format(_addon.version, loaded_at));
    if (want and not on) then say('Switching on: waiting for the game\'s graphics.');
    elseif (on and not want) then say('Switching off: at the game\'s next frame.');
    elseif (on) then say('On: the 3D picture fits your screen.');
    else say('Off. Type //xw on to switch it on.'); end
    if (on and s[7] == 0) then say('Partly on: the game\'s projection builder wasn\'t found. Lamp glows may sit off.'); end
    if (on and s[10] ~= 1) then say('Partly on: the game\'s camera wasn\'t found. The picture is still corrected.'); end
    if (not all) then return; end
    -- (the game asks for Config's setting, if Config is loaded)
    say(('picture: %s%s%s'):format(on and 'on' or 'off', (want and not on) and ', waiting for the game\'s graphics' or (on and not want) and ', off at the game\'s next frame' or '',
        not on and '' or s[7] == 0 and ', the game\'s builder not found' or s[9] == 0 and ', none rebuilt: the game already asked for the screen\'s shape' or ''));
    local l = lines(s);
    for i = 2, #l do say(l[i]); end   -- (its first, on or off, is said above)
end

-- //xw report: what a bug report needs, in report.txt beside the addon, as the suite's other addons write theirs on
-- Windower (the suite's xireport.lua, Ashita's /xw report, needs ffi).
local function report()
    local s = N.stats(14);
    local f = io.open(dir .. '\\report.txt', 'w');
    if (f == nil) then return 'Couldn\'t write report.txt.'; end
    f:write(('xiwide %s on Windower 4, loaded at %s\n'):format(_addon.version, loaded_at));
    for _, l in ipairs(lines(s)) do f:write(l, '\n'); end
    f:close();
    return 'Report written to Windower\\addons\\xiwide\\report.txt (no names in it). Attach it to the issue.';
end

-- older versions' DLLs in the folder (a reload loads only this version's): deleted when not this one (one the game still
-- holds, loaded by an earlier version, fails to delete and goes at a later load), as on Ashita
local function remove_old_dlls()
    for _, n in ipairs(windower.get_dir(windower.addon_path) or {}) do
        local l = n:lower();
        if (l ~= dll_name:lower() and l:match('^xiwide%-[%d%.]+%-windower%.dll$')) then os.remove(windower.addon_path .. n); end
    end
end

windower.register_event('load', function ()
    loaded_at = os.date('%H:%M');
    remove_old_dlls();
    local path = windower.addon_path .. dll_name;
    local open, err = package.loadlib(path, 'luaopen_xiwide');
    if (open == nil) then
        local f = io.open(path, 'rb');
        if (f == nil) then
            say('Couldn\'t start: ' .. dll_name .. ' is missing. Extract the whole release zip into the Windower folder, then type //lua reload xiwide.');
        else
            f:close();
            say('Couldn\'t load ' .. dll_name .. ' (' .. tostring(err) .. '). If your antivirus blocked it, allow it, then type //lua reload xiwide.');
        end
        return;
    end
    N = open();
    want = read_on();
    -- (the one line at load: the build and whether it is on; on is said once the game's next frame has made it)
    if (want) then told = ('%s on. //xw for its status.'):format(_addon.version);
    else say(('%s, switched off. //xw on to switch it on.'):format(_addon.version)); end
end);

-- on() is posted to the thread that draws and made at the game's next frame (src/windower/lua_module.c), never on
-- Windower's own thread, and this Lua never waits for it (Windower's render thread may be waiting for this thread to
-- take an event: a wait held both for 5 s at zone changes, 2026-12-01). It answers -1 until it is made, then 1 done or
-- 0 no device yet. So the switch wanted is asked at each frame until it is made, and a command's reply is said then.
local function switch()
    local r = N.on(want);
    if (r ~= -1) then on = want and r == 1; end
    if (told ~= nil and on == want) then say(told); told = nil; end
end
windower.register_event('prerender', function ()
    if (N ~= nil and (want ~= on or told ~= nil)) then switch(); end
end);

-- (the game's own projection and camera value back at the next frame, no one waiting: Windower may hold the game while
-- it unloads an addon. Asked even when not on yet: later() also drops a switch on posted and not made, which would
-- otherwise turn xiwide on after the addon is gone)
windower.register_event('unload', function ()
    if (N ~= nil and N.later() == 2 and on) then say('Couldn\'t switch off at the next frame: the 3D picture stays in your screen\'s shape until xiwide loads again.'); end
end);

windower.register_event('addon command', function (cmd, arg)
    if (N == nil) then say('Couldn\'t run that: ' .. dll_name .. ' is not loaded (the line at load says why).'); return; end
    cmd = (cmd or ''):lower();
    arg = (arg or ''):lower();
    if (cmd == 'all') then status(true);   -- (//xw all: the same as //xw status all)
    elseif (cmd == '' or (cmd == 'status' and (arg == '' or arg == 'all'))) then status(cmd == 'status' and arg == 'all');
    elseif (cmd == 'status') then say('//xw status takes all, or nothing.');
    elseif (cmd == 'on') then
        want = true; save_on(true);
        told = 'On: the 3D picture fits your screen.';
        switch();
    elseif (cmd == 'off') then
        want = false; save_on(false);
        told = 'Off: the 3D picture is in the game\'s own shape.';
        switch();
    elseif (cmd == 'report') then say(report());
    else say('Type //xw on, off, status or report. Every command is in the README\'s Commands.'); end
end);
