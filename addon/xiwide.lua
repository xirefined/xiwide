--[[
* xiwide - the 3D picture in the shape of the screen, for FFXI on Ashita v4.
*
* The game projects some scenes for another screen shape: on a 16:9 screen the character creator's scene is
* projected for 4:3 (the model and the landscape drawn a third too wide), and the world for 1.686 (about 5% too wide).
* xiwide gives the game's perspective builder the screen's shape, so the game's own copy of its projection, and what
* the game places by it (the glow of lamps and lanterns), match the picture; and corrects any perspective projection
* still made for another shape as it reaches the graphics card. The game's 2D and the characters' shadows are left
* as they are. Each projection keeps its height (the vertical field of view): the picture is as tall as before, and
* things across it are their right width.
*
*   /xiwide or /xw         the build running and when it loaded; whether it is on, and what isn't working
*   /xw status all         the same, then what a bug report needs (what it has done, the shapes asked for)
*   /xw on | off           the 3D picture in the screen's shape / in the game's own (remembered in xiwide.cfg; on by
*                          default)
*   /xw report             a bug report (xireport.lua, the suite's): to report.txt and the clipboard
*   /xw update [on|off|now]   the check for a newer release on GitHub (xiupdate.lua, the suite's: once a day, a line
*                          in the chat when there is one; nothing is downloaded)
--]]

addon.name      = 'xiwide';
addon.author    = 'xirefined';
addon.version   = '0.4.0';
addon.desc      = 'The 3D picture in the shape of the screen: the world and the character creator no longer stretched.';
addon.link      = 'https://github.com/xirefined/xiwide';

require 'common';
local chat   = require 'chat';
local ffi    = require 'ffi';
local update = require 'xiupdate';   -- (the suite's update notice: a newer release on GitHub said once in game)
local report = require 'xireport';   -- (the suite's bug report: /xw report)

ffi.cdef[[
    int xiwide(void* dev, int on);
    void xiwide_stats(double* out);
    int xiwide_later(void* dev);
    int xiwide_settle(void);
]]

local dir = addon.path:gsub('[\\/]+$', '');
local cfg = dir .. '\\xiwide.cfg';
local dll_name = ('xiwide-%s.dll'):format(addon.version);
local lib = nil;
local on = false;
-- What changes the game is made on the thread that draws (d3d_present). Ashita runs load, unload and commands on the
-- thread the command came on, while another draws (2026-11-30: a command on thread 42716, the game drawing on 35420),
-- and on and off hook the device's vtables and set its projection. So on goes at the first frame after loading, a
-- command waits for the next frame, and the unload is handed to the DLL (it stays loaded), which turns off at its next
-- Present.
local started = false;   -- (the first frame done: on made, if remembered)
local queued = {};       -- (commands waiting for the next frame)
local loaded_at = '?';   -- (when this build loaded: /xw says it first)
local function say(msg) print(chat.header(addon.name):append(chat.message(msg))); end
local function device() return ffi.cast('void*', AshitaCore:GetDirect3DDevice()); end

-- The remembered choice (xiwide.cfg: on=on or on=off; on unless turned off).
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

local function set(v, nosave)
    if (lib.xiwide(device(), v and 1 or 0) ~= 1) then return 'Couldn\'t switch: the game has no graphics yet. Try again in a moment.'; end
    on = v;
    if (not nosave) then save_on(v); end
    return v and 'On: the 3D picture fits your screen.' or 'Off: the 3D picture is in the game\'s own shape.';
end

-- a number with no trailing zeros, to 3 places (1.778, 1.5)
local function num(x) local t = ('%.3f'):format(x):gsub('0+$', ''):gsub('%.$', ''); return t; end

local stats = ffi.new('double[14]');
local function lines()
    lib.xiwide_stats(stats);
    local s = stats;
    return {
        ('xiwide: %s'):format(on and 'on' or 'off'),
        ('builder: %s, %d built, %d for the screen'):format(s[7] > 0 and ('found (%d calls)'):format(s[7]) or 'not found', s[8], s[9]),
        ('at the device: %d projections, %d corrected, %d as they were, %d set again'):format(s[1], s[2], s[3], s[4]),
        ('aspect: the screen %s, the game asked its builder for %s'):format(num(s[13]), num(s[12])),
        ('aspect at the device: projected for %s, the viewport %s'):format(num(s[5]), num(s[6])),
        ('camera: %s, its aspect value set %d times'):format(s[10] == 1 and 'found' or 'not found', s[11]),
    };
end
-- /xw: the build line, then what a player needs (on or off, and what isn't working: a line each). /xw status all adds
-- what a bug report or the maintainer needs: on or off with what the counts mean, then the report's lines (short
-- label: values lines).
local function status(all)
    lib.xiwide_stats(stats);
    local s = stats;
    -- (the build running, and since when: a screenshot or video checked against a change is of the build that has it)
    say(('%s, loaded at %s.'):format(addon.version, loaded_at));
    say(on and 'On: the 3D picture fits your screen.' or 'Off. Type /xw on to switch it on.');
    if (on and s[7] == 0) then say('Partly on: the game\'s projection builder wasn\'t found. Lamp glows may sit off.'); end
    if (on and s[10] ~= 1) then say('Partly on: the game\'s camera wasn\'t found. The picture is still corrected.'); end
    if (not all) then return; end
    say(('picture: %s%s'):format(on and 'on' or 'off', not on and '' or s[7] == 0 and ', the game\'s builder not found' or s[9] == 0 and ', none rebuilt: the game already asked for the screen\'s shape' or ''));
    local l = lines();
    for i = 2, #l do say(l[i]); end   -- (the report's lines; its first, on or off, is said above)
end

-- older versions' DLLs in the folder (a reload loads only this version's): deleted when not this one
local function remove_old_dlls()
    local ok, files = pcall(function () return ashita.fs.get_dir(dir, 'xiwide.*\\.dll', false); end);
    if (not ok or type(files) ~= 'table') then return; end
    for _, n in ipairs(files) do
        if (n:lower() ~= dll_name:lower() and n:lower():match('^xiwide%-[%d%.]+%.dll$')) then os.remove(dir .. '\\' .. n); end
    end
end

ashita.events.register('load', 'load_cb', function ()
    loaded_at = os.date('%H:%M');
    update.start('xirefined/xiwide');
    local ok, l = pcall(ffi.load, dir .. '\\' .. dll_name);
    if (not ok) then   -- (what a player can do about it: the file missing, or there and refused by Windows)
        local f = io.open(dir .. '\\' .. dll_name, 'rb');
        if (f == nil) then
            say('Couldn\'t start: ' .. dll_name .. ' is missing. Extract the whole release zip into the Ashita folder, then type /addon reload xiwide.');
        else
            f:close();
            say('Couldn\'t load ' .. dll_name .. ' (' .. tostring(l) .. '). If your antivirus blocked it, allow it, then type /addon reload xiwide.');
        end
        return;
    end
    lib = l;
    remove_old_dlls();
end);

ashita.events.register('unload', 'unload_cb', function ()
    -- (the game's own projection back, at the next frame)
    if (lib ~= nil and on and lib.xiwide_later(device()) == 2) then say('Couldn\'t switch off at the next frame: the 3D picture stays in your screen\'s shape until xiwide loads again.'); end
end);

local function command(a2, a3)
    if (a2 == 'all') then status(true);   -- (/xw all: the same as /xw status all)
    elseif (a2 == '' or (a2 == 'status' and (a3 == '' or a3 == 'all'))) then status(a2 == 'status' and a3 == 'all');
    elseif (a2 == 'status') then say('/xw status takes all, or nothing.');
    elseif (a2 == 'on' or a2 == 'off') then say(set(a2 == 'on'));
    elseif (a2 == 'report') then say(report.run({ name = 'xiwide', version = addon.version, dir = dir, lines = lines() }));
    else say('Type /xw on, off, status, report or update (the README\'s Commands).'); end
end

ashita.events.register('d3d_present', 'present_cb', function ()
    update.step();
    if (lib == nil) then return; end
    if (not started) then
        started = true;
        lib.xiwide_settle();   -- (a reload: the old unload's off, if its frame has not come yet, made first)
        -- (the one line at load: the build and whether it is on, or what went wrong in its place)
        if (not read_on()) then say(('%s, switched off. /xw on to switch it on.'):format(addon.version));
        else
            local msg = set(true, true);
            say(on and ('%s on. /xw for its status.'):format(addon.version) or msg);
        end
    end
    if (#queued > 0) then
        local q = queued; queued = {};
        for _, a in ipairs(q) do command(a[1], a[2]); end
    end
end);

ashita.events.register('command', 'command_cb', function (e)
    local args = e.command:args();
    if (#args == 0) then return; end
    local cmd = args[1]:lower();
    if (cmd ~= '/xiwide' and cmd ~= '/xw') then return; end
    e.blocked = true;
    local a2 = (args[2] or ''):lower();
    if (update.command({ a2, args[3] and args[3]:lower() }, say)) then return; end   -- (works without the DLL)
    if (lib == nil) then say('Couldn\'t run that: ' .. dll_name .. ' is not loaded (the line at load says why).'); return; end
    queued[#queued + 1] = { a2, (args[3] or ''):lower() };   -- (made at the next frame, on the thread that draws)
end);
