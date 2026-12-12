// xiwide for Windower 4: the DLL as a Lua C module. Windower's Lua is plain Lua 5.1 (no LuaJIT, no ffi): its addons
// load native code with package.loadlib, and the module calls Lua through Windower's LuaCore.dll (an import library
// made from luacore.def at build time; nothing of Windower's is in the repository). Built only into
// xiwide-<version>-windower.dll (build.sh); the Ashita DLL has none of this.
//   on(true | false)   xiwide on or off for the game's device (found by xi_device, xi_find.h): 1 done, 0 no device yet,
//                      -1 not made yet (posted to the next frame: asked again at the addon's next frame)
//   later()            off at the game's next frame, no one waiting (the unload; a switch posted and not made is
//                      dropped): 1 asked, 0 no device, 2 not asked
//   stats(n)           n numbers (at most 16; 14 if not given) from xiwide_stats, as a table indexed from 0
#include <windows.h>
#include <stddef.h>

typedef struct lua_State lua_State;
typedef double lua_Number;
typedef ptrdiff_t lua_Integer;
typedef int (*lua_CFunction)(lua_State* L);
typedef struct { const char* name; lua_CFunction func; } luaL_Reg;
extern int lua_toboolean(lua_State* L, int idx);
extern void lua_pushnumber(lua_State* L, lua_Number n);
extern void lua_pushinteger(lua_State* L, lua_Integer n);
extern void lua_createtable(lua_State* L, int narr, int nrec);
extern void lua_rawseti(lua_State* L, int idx, int n);
extern void luaL_register(lua_State* L, const char* libname, const luaL_Reg* l);
extern lua_Integer luaL_optinteger(lua_State* L, int narg, lua_Integer def);

int xiwide(void* dev, int on);       // xiwide.c
void xiwide_stats(double* out);
int xiwide_later(void* dev);
int xiwide_switch(void* dev, int on);
void xiwide_switch_forget(void);
#include "../xi_find.h"                // (xi_device: the game's device, found in its own code)

// --- on and off are made on the game's render thread. Windower runs its addons' Lua on a thread of its own while the
// game draws, and the game's device is not made for two threads: xiwide's switch hooks the device's vtable, and off
// reads and sets the device's projection. So the switch is posted to the next Present and made there (xiwide_switch:
// the suite's render_call.h), never here, and the Lua never waits for it (Windower's render thread may be waiting for
// the Lua). on() answers -1 until it is made, and the addon asks again at each of its frames. With no device it is 0,
// as nothing can be switched yet.
static int l_on(lua_State* L) {
    void* dev = xi_device(NULL);
    lua_pushinteger(L, dev ? xiwide_switch(dev, lua_toboolean(L, 1)) : 0);
    return 1;
}
// the unload: off at the next frame, no one waiting; a switch posted before it is not made
static int l_later(lua_State* L) { xiwide_switch_forget(); lua_pushinteger(L, xiwide_later(xi_device(NULL))); return 1; }
static int l_stats(lua_State* L) {
    double v[16] = { 0 };
    int n = (int)luaL_optinteger(L, 1, 14);
    if (n < 1) n = 1;
    if (n > 16) n = 16;
    xiwide_stats(v);
    lua_createtable(L, n, 1);
    for (int i = 0; i < n; i++) { lua_pushnumber(L, v[i]); lua_rawseti(L, -2, i); }
    return 1;
}
static const luaL_Reg FUNCS[] = { { "on", l_on }, { "later", l_later }, { "stats", l_stats }, { NULL, NULL } };

// package.loadlib(<this DLL>, 'luaopen_xiwide')(): the functions, as a table
__declspec(dllexport) int luaopen_xiwide(lua_State* L) {
    xiwide_switch_forget();          // (a new Lua state: a switch the last one posted and did not see made is not)
    luaL_register(L, "xiwide", FUNCS);
    return 1;
}
