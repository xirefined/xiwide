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

// --- on and off run on the game's render thread. Windower runs its addons' Lua on a thread of its own while the game
// draws, and the game's device is not made for two threads: xiwide's switch hooks the device's vtable, and off reads
// and sets the device's projection. So the switch is handed to the next Present and run there while the Lua waits: a
// Present hook of its own goes on top for the call and comes off after it (left in, passing through, when another
// hook went over it meanwhile, and never put in twice, or it would call itself). No frame in 300 ms: then nothing is
// drawing (Windower holds the game while it loads or unloads an addon), and the switch is made here.
typedef HRESULT(__stdcall* Present_t)(void*, const RECT*, const RECT*, HWND, const void*);
#define V_PRESENT 15
typedef struct { void* dev; int on, r; volatile LONG state; } Job;   // state: 0 waiting, 1 running, 2 done, 3 taken back
static Job* volatile g_job;
static volatile DWORD g_render_tid;
static void** g_vt; static void* g_orig;
static int g_left;   // 1: another hook went over it, so it stays in, passing through
static void put(void* fn) {
    DWORD old;
    VirtualProtect(&g_vt[V_PRESENT], sizeof(void*), PAGE_EXECUTE_READWRITE, &old);
    g_vt[V_PRESENT] = fn;
    VirtualProtect(&g_vt[V_PRESENT], sizeof(void*), old, &old);
}
static HRESULT __stdcall rc_present(void* self, const RECT* a, const RECT* b, HWND w, const void* r) {
    Present_t orig = (Present_t)g_orig;
    g_render_tid = GetCurrentThreadId();
    Job* j = (Job*)InterlockedExchangePointer((PVOID volatile*)&g_job, NULL);
    if (j && InterlockedCompareExchange(&j->state, 1, 0) == 0) { j->r = xiwide(j->dev, j->on); InterlockedExchange(&j->state, 2); }
    return orig(self, a, b, w, r);
}
static int on_render(void* dev, int on) {
    if (!dev || GetCurrentThreadId() == g_render_tid) return xiwide(dev, on);
    void** vt = *(void***)dev;
    int mine = 0;
    if (!g_left && vt[V_PRESENT] != (void*)rc_present) { g_vt = vt; g_orig = vt[V_PRESENT]; put((void*)rc_present); mine = 1; }
    Job j = { dev, on, 0, 0 };
    InterlockedExchangePointer((PVOID volatile*)&g_job, &j);
    DWORD t0 = GetTickCount();
    while (j.state != 2) {
        if (GetTickCount() - t0 > 300 && InterlockedCompareExchange(&j.state, 3, 0) == 0) {
            InterlockedCompareExchangePointer((PVOID volatile*)&g_job, NULL, &j);
            j.r = xiwide(dev, on);   // (nothing is drawing)
            break;
        }
        Sleep(1);
    }
    if (mine) { if (g_vt[V_PRESENT] == (void*)rc_present) put(g_orig); else g_left = 1; }
    return j.r;
}

static int l_on(lua_State* L) {
    int on = lua_toboolean(L, 1);
    lua_pushinteger(L, on_render(xi_device(NULL), on));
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
