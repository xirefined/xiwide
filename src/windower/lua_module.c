// xiwide for Windower 4: the DLL as a Lua C module. Windower's Lua is plain Lua 5.1 (no LuaJIT, no ffi): its addons
// load native code with package.loadlib, and the module calls Lua through Windower's LuaCore.dll (an import library
// made from luacore.def at build time; nothing of Windower's is in the repository). Built only into
// xiwide-<version>-windower.dll (build.sh); the Ashita DLL has none of this.
//   on(true | false)   xiwide on or off for the game's device (found by xi_device, xi_find.h): 1 done, 0 no device yet
//   stats(n)           n numbers (at most 16) from xiwide_stats, as a table indexed from 0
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
#include "../xi_find.h"                // (xi_device: the game's device, found in its own code)

static int l_on(lua_State* L) {
    int on = lua_toboolean(L, 1);
    void* dev = xi_device(NULL);
    lua_pushinteger(L, xiwide(dev, on));
    return 1;
}
static int l_stats(lua_State* L) {
    double v[16] = { 0 };
    int n = (int)luaL_optinteger(L, 1, 13);
    if (n < 1) n = 1;
    if (n > 16) n = 16;
    xiwide_stats(v);
    lua_createtable(L, n, 1);
    for (int i = 0; i < n; i++) { lua_pushnumber(L, v[i]); lua_rawseti(L, -2, i); }
    return 1;
}
static const luaL_Reg FUNCS[] = { { "on", l_on }, { "stats", l_stats }, { NULL, NULL } };

// package.loadlib(<this DLL>, 'luaopen_xiwide')(): the functions, as a table
__declspec(dllexport) int luaopen_xiwide(lua_State* L) {
    luaL_register(L, "xiwide", FUNCS);
    return 1;
}
