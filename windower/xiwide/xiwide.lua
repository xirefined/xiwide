--[[
* xiwide - the 3D picture in the shape of the screen, for FFXI on Windower 4.
*
* The game projects some scenes for another screen shape (on a 16:9 screen the character creator for 4:3, the world
* for 1.686). xiwide gives the game's perspective builder the screen's shape, sets the camera's own aspect value to
* match, and corrects any perspective projection still made for another shape as it reaches the graphics card. The
* game's 2D and the characters' shadows are left as they are.
*
*   //xw                 the build running and when it loaded; whether it is on, what it has done, and the shape
*                        the game itself asked for
*   //xw on | off        the 3D picture in the screen's shape / in the game's own (remembered in xiwide.cfg; on by
*                        default)
*   //xw report          what a bug report needs, in report.txt in this folder (no names in it)
*
* Windower's Config plugin has an aspect ratio setting of its own (AdjustAspectRatio): //xw says what shape the game
* asked for, which is what Config left it at.
--]]

_addon.name     = 'xiwide';
_addon.author   = 'petreman';
_addon.version  = '0.4.0';
_addon.commands = { 'xiwide', 'xw' };

local dir = (windower.addon_path:gsub('[\\/]+$', ''));
local dll_name = ('xiwide-%s-windower.dll'):format(_addon.version);
local cfg = dir .. '\\xiwide.cfg';
local N = nil;
local want, on = false, false;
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

local function status()
    local s = N.stats(14);
    -- (the build running, and since when: a screenshot or video checked against a change is of the build that has it)
    say(('xiwide %s running, loaded at %s.'):format(_addon.version, loaded_at));
    say(('The 3D picture in the screen\'s shape is %s%s. The screen is %.3f, the game asked for %.3f (Config\'s setting, if loaded); %d projections rebuilt for the screen\'s shape by the game\'s builder%s, %d corrected at the graphics card; the camera %s.')
        :format(on and 'on' or 'off', (want and not on) and ' (waiting for the game\'s graphics)' or (on and not want) and ' (off at the game\'s next frame)' or '', s[13], s[12], s[9], not on and '' or s[7] == 0 and ' (its builder not found)' or s[9] == 0 and ' (0: the game already asked for it)' or '', s[2], s[10] == 1 and 'found' or 'not found'));
end

-- //xw report: what a bug report needs, in report.txt beside the addon, as the suite's other addons write theirs on
-- Windower (the suite's xireport.lua, Ashita's /xw report, needs ffi). The same lines as Ashita's report: numbers
-- only, no paths or names.
local function report()
    local s = N.stats(14);
    local f = io.open(dir .. '\\report.txt', 'w');
    if (f == nil) then return 'Could not write report.txt.'; end
    f:write(('xiwide %s on Windower 4, loaded at %s\n'):format(_addon.version, loaded_at));
    for _, l in ipairs({
        ('xiwide: %s%s'):format(on and 'on' or 'off', (want and not on) and ' (waiting for the game\'s graphics)' or ''),
        ('the game\'s builder %s, %d built, %d for the screen'):format(s[7] > 0 and ('found (' .. s[7] .. ' calls)') or 'not found', s[8], s[9]),
        ('at the device: %d projections, %d corrected, %d as they were, %d set again'):format(s[1], s[2], s[3], s[4]),
        ('the screen %.3f; the game asked its builder for %.3f; projected for %.3f at the device, the viewport %.3f'):format(s[13], s[12], s[5], s[6]),
        ('the camera %s, its aspect value set %d times'):format(s[10] == 1 and 'found' or 'not found', s[11]),
    }) do f:write(l, '\n'); end
    f:close();
    return 'What a bug report needs is in Windower\\addons\\xiwide\\report.txt (no names in it). Attach it to the issue.';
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
    loaded_at = os.date('%H:%M:%S');
    remove_old_dlls();
    local path = windower.addon_path .. dll_name;
    local open, err = package.loadlib(path, 'luaopen_xiwide');
    if (open == nil) then
        local f = io.open(path, 'rb');
        if (f == nil) then
            say(dll_name .. ' is missing. Extract the whole release zip into the Windower folder (it puts the DLL in addons\\xiwide, beside xiwide.lua), then //lua reload xiwide.');
        else
            f:close();
            say(dll_name .. ' could not be loaded (' .. tostring(err) .. '). If your antivirus quarantined or blocked it, allow it, then //lua reload xiwide.');
        end
        return;
    end
    N = open();
    want = read_on();
end);

-- on() is posted to the thread that draws and made at the game's next frame (src/windower/lua_module.c), never on
-- Windower's own thread, and this Lua never waits for it (Windower's render thread may be waiting for this thread to
-- take an event: a wait held both for 5 s at zone changes, 2026-12-01). It answers -1 until it is made, then 1 done or
-- 0 no device yet. So the switch wanted is asked at each frame until it is made, and a command's reply is said then.
local told = nil;                    -- (a command's reply, said once its switch is made)
local function switch()
    local r = N.on(want);
    if (r ~= -1) then on = want and r == 1; end
    if (told ~= nil and on == want) then say(told); told = nil; end
end
windower.register_event('prerender', function ()
    if (N ~= nil and (want ~= on or told ~= nil)) then switch(); end
end);

-- (the game's own projection and camera value back at the next frame, no one waiting: Windower may hold the game while
-- it unloads an addon)
windower.register_event('unload', function ()
    if (N ~= nil and on and N.later() == 2) then say('Could not hand the switch off to the game\'s next frame: the 3D picture stays in the screen\'s shape until xiwide loads again.'); end
end);

windower.register_event('addon command', function (cmd)
    if (N == nil) then say(dll_name .. ' is not loaded.'); return; end
    cmd = (cmd or ''):lower();
    if (cmd == '' or cmd == 'status') then status();
    elseif (cmd == 'on') then
        want = true; save_on(true);
        told = 'The 3D picture in the shape of the screen (remembered).';
        switch();
    elseif (cmd == 'off') then
        want = false; save_on(false);
        told = 'The 3D picture in the game\'s own shape (remembered).';
        switch();
    elseif (cmd == 'report') then say(report());
    else say('//xiwide (or //xw): on, off, status, report.'); end
end);
