// xiwide: the 3D picture in the shape of the screen.
//
// The game's perspective projections do not always match the screen they draw onto. On a 2560x1440 (16:9) screen,
// the character creator's scene (about 1040 draws) is projected for 4:3 (m22/m11 = 1.333: everything a third too
// wide), and the world for 1.686 (about 5% too wide), measured in xihdui's captures (2026-11-28). The same 1.686 at
// 3840x2160: the game does not take it from the back buffer.
//
// Two places are corrected:
//
// - At the source: the game's perspective builder is given the screen's aspect (below). The game keeps its own copy
//   of the projection and places some things by it, such as the glow of lamps and lanterns (2D sprites drawn where it
//   projects each lamp), so that copy must be right too, or the glow sits beside its lantern.
// - At the device: SetTransform is hooked, and a perspective projection (_34 not 0, _44 = 0; the game's 2D is drawn
//   with an orthographic one, left alone) gets m11 = m22 * height / width of the viewport it draws into, for anything
//   built another way. m22, the vertical field of view, is kept: the picture keeps its height and shows what it
//   should across. Only while the target is of the screen's shape with a depth buffer: the back buffer, or the surface
//   the game draws the world into and copies to the screen. Not the characters' shadows: the game draws them into a
//   target the screen's size too, but with no depth buffer, and with a square projection whose stretch the shadows'
//   sampling undoes.
//
// The viewport can change after the projection is set (SetViewport, and SetRenderTarget, which sets the viewport to
// the whole target), so those are hooked too, and the projection set again for the new shape. GetTransform gives the
// game back its own projection while the device holds the corrected one. Reset makes the back buffer's shape known
// again. Off puts the game's own projection back.
#include <windows.h>
#include <tlhelp32.h>
#include <d3d8.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define EXPORT __declspec(dllexport)
// the suite's shared code (xihdui's master copies, synced by its tools/suite.py; docs/PROTOCOL.md there): the hook
// chain, with this DLL's registry of its hooks and the exports xi_chain_next/xi_chain_relink, and the pattern finder
#define XI_CHAIN_REGISTRY
#include "xi_chain.c"
#include "xi_find.h"
#include "render_call.h"   // (calls made on the thread that draws: Ashita's unload, Windower's switches)
#define SLOT(name) ((int)(offsetof(IDirect3DDevice8Vtbl, name) / sizeof(void*)))

typedef HRESULT(__stdcall* SetXf_t)(IDirect3DDevice8*, D3DTRANSFORMSTATETYPE, const D3DMATRIX*);
typedef HRESULT(__stdcall* GetXf_t)(IDirect3DDevice8*, D3DTRANSFORMSTATETYPE, D3DMATRIX*);
typedef HRESULT(__stdcall* SetVP_t)(IDirect3DDevice8*, const D3DVIEWPORT8*);
typedef HRESULT(__stdcall* SetRT_t)(IDirect3DDevice8*, IDirect3DSurface8*, IDirect3DSurface8*);
typedef HRESULT(__stdcall* Reset_t)(IDirect3DDevice8*, D3DPRESENT_PARAMETERS*);
enum { A_SETXF, A_GETXF, A_SETVP, A_SETRT, A_RESET, A_N };
static void* g_next[A_N];
static void* g_hook[A_N];
static int g_slot[A_N];
static void** g_dvt;
// each hook still in its chain (placed, and not taken out: a hook without the protocol above it keeps it in, passing
// straight through). Only one that is not is placed again: xi_chain_place cannot see past such a hook to find it, and placed
// again on top it would be in the chain twice, calling itself through the other forever (the game would hang)
static int g_in[A_N];
static int g_on;
#define NEXT(t, i) ((t)g_next[i])

static D3DMATRIX g_game;          // the game's last perspective projection
static D3DMATRIX g_set;           // what was set for it (the corrected one, or the game's)
static int g_have;                // g_game holds one (the device's projection is perspective, from the game)
static float g_set_aspect;        // the viewport shape g_set was made for (0: the game's, unchanged)
static int g_rt_screen = 1;       // the render target is of the screen's shape, with a depth buffer
static double g_seen, g_fixed, g_asis, g_again, g_game_ratio, g_vp_ratio;

// --- at the source ---
// The game's perspective builder is D3DX's right-handed PerspectiveFov, linked into FFXiMain.dll (__stdcall: out,
// fovy, aspect, zn, zf; _34 = -1). The game's camera builds its projection with it from fields of its own
// (aspect = 1 / (camera+0x2e8 * camera+0x2f0)) and keeps the result (camera+0x154). Its calls are pointed at xiwide's,
// which passes the screen's aspect instead, except for an aspect of 1 (the shadows' square projection, fovy pi/16).
// Off points them back.
static const char kPersp[] =
    "55 8b ec 83 ec 10 d9 45 0c 8d 45 0c d8 0d ? ? ? ? 89 45 f4 8d 45 fc 89 45 f0 d9 5d f8 8b 45 f0 8b 55 f4 d9 45 f8 "
    "d9 fb d9 1a d9 18 d9 45 0c 8b 45 08 d8 75 fc c7 40 2c 00 00 80 bf";
// n bytes written over the game's code (made writable for the write, then put back; the instruction cache flushed)
static int xi_write(void* at, const void* b, int n) {
    DWORD old;
    if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old)) return 0;
    memcpy(at, b, n);
    VirtualProtect(at, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, n);
    return 1;
}
typedef D3DMATRIX*(__stdcall* Persp_t)(D3DMATRIX*, float, float, float, float);
#define AS_CALLS 16
static uint8_t* g_image;          // the game's image (FFXiMain.dll, or what xiwide_image set: the tests)
static Persp_t g_persp;           // its builder
static uint8_t* g_call[AS_CALLS]; // the calls to it, pointed at xiwide's
static int32_t g_call_rel[AS_CALLS];
static int g_ncall;
static float g_bb_aspect;         // the back buffer's width / height
static double g_built, g_built_fixed;
static float g_asked;             // the aspect the game last asked its builder for (before xiwide's): what it would draw
static D3DMATRIX* __stdcall as_persp(D3DMATRIX* out, float fovy, float aspect, float zn, float zf) {
    g_built++;
    if (fabsf(aspect - 1.0f) > 0.01f) g_asked = aspect;
    if (g_on && g_bb_aspect > 0 && fabsf(aspect - 1.0f) > 0.01f && fabsf(aspect - g_bb_aspect) > 0.001f * g_bb_aspect) {
        aspect = g_bb_aspect; g_built_fixed++;
    }
    return g_persp(out, fovy, aspect, zn, zf);
}
// --- the camera's own field ---
// The camera builds its aspect from two fields of its own: 1 / (+0x2e8 * +0x2f0). The builder above is given the
// screen's aspect whatever they hold, but the game may read them elsewhere too (what is at the edges of the view), so
// +0x2f0 is set to match the screen as well: 1 / (+0x2e8 * aspect). (Ashita's aspect addon writes the same field each
// frame from the window size in the boot config, with a factor that gave 1.686 here: not needed with xiwide.) The game
// may set the field again (a zone change): what it set is kept as its own, and put back when xiwide is turned off.
// The camera is found by the game's code that reads it before building the projection.
static const char kCamera[] = "a1 ? ? ? ? 83 ec 0c 8b 15 ? ? ? ? d9 80 e0 02 00 00 8b 88 dc 02 00 00";
static uint8_t** g_cam_global;    // the global holding the camera
static uint8_t* g_cam;            // the camera last written (its field's address checked once per camera)
static float g_cam_game, g_cam_set; // the field as the game set it, and as xiwide set it
static int g_cam_have;
static double g_cam_writes;
static void CameraFix(void) {
    if (!g_on || !g_cam_global || g_bb_aspect <= 0) return;
    uint8_t* cam = *g_cam_global;
    if (!cam) return;
    if (cam != g_cam) {   // (a new camera object: checked once that its fields are there)
        if (IsBadWritePtr(cam + 0x2e8, 12)) return;
        g_cam = cam; g_cam_have = 0;
    }
    float e = *(float*)(cam + 0x2e8), cur = *(float*)(cam + 0x2f0);
    if (!(e > 0.01f && e < 100.0f)) return;
    float want = 1.0f / (e * g_bb_aspect);
    if (!g_cam_have || cur != g_cam_set) { g_cam_game = cur; g_cam_have = 1; }   // (the game's own, set again)
    if (cur != want) { *(float*)(cam + 0x2f0) = want; g_cam_writes++; }
    g_cam_set = want;
}
static void CameraBack(void) {
    if (g_cam && g_cam_have && g_cam_global && *g_cam_global == g_cam && *(float*)(g_cam + 0x2f0) == g_cam_set)
        *(float*)(g_cam + 0x2f0) = g_cam_game;
    g_cam = NULL; g_cam_have = 0;
}

// --- what xiwide does, for other addons ---
// xiwide reshapes the 3D picture only: perspective projections, never the 2D, so xihdui's HD interface is untouched
// without either asking the other. These two say what xiwide does, for any addon that wants to know; none calls them
// today (xihdui included), and xiwide asks no other addon anything.
EXPORT float xw_aspect(void) { return g_on ? g_bb_aspect : 0.0f; }   // the screen shape xiwide projects for; 0 off
EXPORT int xw_shapes(const char* what) {                              // 1 for what xiwide reshapes now
    if (!g_on || !what) return 0;
    if (!strcmp(what, "3d")) return 1;
    return 0;
}

// the builder found and its calls pointed at xiwide's (1), or put back (0)
static void Source(int on) {
    if (!on) {
        for (int i = 0; i < g_ncall; i++) xi_write(g_call[i] + 1, &g_call_rel[i], 4);
        g_ncall = 0;
        return;
    }
    if (g_ncall) return;
    if (!g_image) g_image = (uint8_t*)GetModuleHandleA("FFXiMain.dll");
    if (!g_image) return;
    uint8_t* cg = xi_find(g_image, kCamera);    // (the camera's global, for its own field)
    g_cam_global = cg ? *(uint8_t***)(cg + 1) : NULL;
    uint8_t* fn = xi_find(g_image, kPersp);
    if (!fn) return;
    g_persp = (Persp_t)fn;
    const IMAGE_NT_HEADERS32* nt = (const IMAGE_NT_HEADERS32*)(g_image + *(const uint32_t*)(g_image + 0x3c));
    const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    for (int s = 0; s < nt->FileHeader.NumberOfSections; s++) {
        if (!(sec[s].Characteristics & IMAGE_SCN_MEM_EXECUTE) || sec[s].Misc.VirtualSize < 5) continue;
        uint8_t *p = g_image + sec[s].VirtualAddress, *end = p + sec[s].Misc.VirtualSize - 5;
        for (; p <= end && g_ncall < AS_CALLS; p++) {
            if (*p != 0xE8 || p + 5 + *(int32_t*)(p + 1) != fn) continue;
            int32_t rel = (int32_t)((uint8_t*)as_persp - (p + 5));
            g_call_rel[g_ncall] = *(int32_t*)(p + 1);
            if (xi_write(p + 1, &rel, 4)) g_call[g_ncall++] = p;
        }
    }
}
// (for the tests: the image the builder is found in, instead of FFXiMain.dll)
EXPORT void xiwide_image(void* base) { g_image = (uint8_t*)base; }
EXPORT void* xiwide_builder(void) { return (void*)as_persp; }   // (the tests: what the calls are pointed at)
EXPORT void* xiwide_camera_global(void) { return (void*)g_cam_global; }   // (the tests: where the camera is held)

static int Perspective(const D3DMATRIX* m) { return m->_34 != 0.0f && m->_44 == 0.0f && m->_11 != 0.0f && m->_22 != 0.0f; }
static float AspectOf(IDirect3DSurface8* s) {
    D3DSURFACE_DESC d;
    return s && SUCCEEDED(IDirect3DSurface8_GetDesc(s, &d)) && d.Height ? (float)d.Width / (float)d.Height : 0.0f;
}
// whether the target now is of the screen's shape with a depth buffer bound (the back buffer's shape; the shadows'
// target has no depth buffer)
static void ReadScreen(IDirect3DDevice8* d) {
    IDirect3DSurface8 *bb = NULL, *rt = NULL, *z = NULL;
    IDirect3DDevice8_GetBackBuffer(d, 0, D3DBACKBUFFER_TYPE_MONO, &bb);
    IDirect3DDevice8_GetRenderTarget(d, &rt);
    if (FAILED(IDirect3DDevice8_GetDepthStencilSurface(d, &z))) z = NULL;
    float a = AspectOf(bb), b = AspectOf(rt);
    if (a > 0) g_bb_aspect = a;
    g_rt_screen = rt && z && a && b && (rt == bb || fabsf(a - b) < 0.01f * a);
    if (bb) IDirect3DSurface8_Release(bb);
    if (rt) IDirect3DSurface8_Release(rt);
    if (z) IDirect3DSurface8_Release(z);
}
// the projection for the viewport now: g_game, its m11 made m22 * height / width where it should be. *aspect: the
// viewport's shape it was made for, 0 when it is the game's as it was.
static D3DMATRIX Corrected(IDirect3DDevice8* d, float* aspect) {
    D3DMATRIX m = g_game;
    D3DVIEWPORT8 vp;
    *aspect = 0;
    if (!g_rt_screen || FAILED(IDirect3DDevice8_GetViewport(d, &vp)) || !vp.Width || !vp.Height) return m;
    float a = (float)vp.Width / (float)vp.Height;
    float want = g_game._22 / a;
    g_vp_ratio = a; g_game_ratio = g_game._22 / g_game._11;
    if (fabsf(want - g_game._11) <= 0.001f * fabsf(want)) return m;   // (the game's is right already)
    m._11 = g_game._11 < 0 ? -fabsf(want) : fabsf(want);
    *aspect = a;
    return m;
}

static HRESULT __stdcall as_setxf(IDirect3DDevice8* d, D3DTRANSFORMSTATETYPE t, const D3DMATRIX* m) {
    if (!g_on || t != D3DTS_PROJECTION || !m) return NEXT(SetXf_t, A_SETXF)(d, t, m);
    if (!Perspective(m)) { g_have = 0; return NEXT(SetXf_t, A_SETXF)(d, t, m); }
    g_seen++;
    CameraFix();
    g_game = *m; g_have = 1;
    g_set = Corrected(d, &g_set_aspect);
    if (g_set_aspect) g_fixed++; else g_asis++;
    return NEXT(SetXf_t, A_SETXF)(d, t, &g_set);
}
static HRESULT __stdcall as_getxf(IDirect3DDevice8* d, D3DTRANSFORMSTATETYPE t, D3DMATRIX* m) {
    HRESULT hr = NEXT(GetXf_t, A_GETXF)(d, t, m);
    // (the game's own back while the device holds what xiwide made of it)
    if (g_on && g_have && t == D3DTS_PROJECTION && m && SUCCEEDED(hr) && !memcmp(m, &g_set, sizeof *m)) *m = g_game;
    return hr;
}
// the viewport changed: the projection set again for its shape, when that changes what it should be
static void Again(IDirect3DDevice8* d) {
    if (!g_have) return;
    float a;
    D3DMATRIX m = Corrected(d, &a);
    if (a == g_set_aspect) return;
    g_set = m; g_set_aspect = a; g_again++;
    NEXT(SetXf_t, A_SETXF)(d, D3DTS_PROJECTION, &g_set);
}
static HRESULT __stdcall as_setvp(IDirect3DDevice8* d, const D3DVIEWPORT8* vp) {
    HRESULT hr = NEXT(SetVP_t, A_SETVP)(d, vp);
    if (g_on && SUCCEEDED(hr)) Again(d);
    return hr;
}
static HRESULT __stdcall as_setrt(IDirect3DDevice8* d, IDirect3DSurface8* rt, IDirect3DSurface8* z) {
    HRESULT hr = NEXT(SetRT_t, A_SETRT)(d, rt, z);
    if (g_on && SUCCEEDED(hr)) { ReadScreen(d); Again(d); }
    return hr;
}
static HRESULT __stdcall as_reset(IDirect3DDevice8* d, D3DPRESENT_PARAMETERS* pp) {
    HRESULT hr = NEXT(Reset_t, A_RESET)(d, pp);
    if (g_on) { g_have = 0; if (SUCCEEDED(hr)) ReadScreen(d); }   // (the device's projection is its default again)
    return hr;
}

// on 1 / off 0, for the game's device. Off sets the game's own projection back (if the device holds one xiwide made)
// and takes the hooks out of the chains where it can (else they stay, passing everything straight through).
// Returns 1, or 0 without a device.
EXPORT int xiwide(void* dev, int on) {
    IDirect3DDevice8* d = (IDirect3DDevice8*)dev;
    if (on) {
        if (g_on) return 1;
        if (!d) return 0;
        HMODULE self;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCSTR)&xiwide, &self);
        g_dvt = *(void***)d;
        g_slot[A_SETXF] = SLOT(SetTransform);    g_hook[A_SETXF] = (void*)as_setxf;
        g_slot[A_GETXF] = SLOT(GetTransform);    g_hook[A_GETXF] = (void*)as_getxf;
        g_slot[A_SETVP] = SLOT(SetViewport);     g_hook[A_SETVP] = (void*)as_setvp;
        g_slot[A_SETRT] = SLOT(SetRenderTarget); g_hook[A_SETRT] = (void*)as_setrt;
        g_slot[A_RESET] = SLOT(Reset);           g_hook[A_RESET] = (void*)as_reset;
        for (int i = 0; i < A_N; i++) {          // (a hook still in its chain from before stays where it is)
            if (!g_in[i]) { xi_chain_place(g_dvt, g_slot[i], g_hook[i], &g_next[i]); g_in[i] = 1; }
            xi_chain_register(g_hook[i], &g_next[i]);
        }
        ReadScreen(d);
        g_have = 0;
        g_on = 1;
        Source(1);                               // (the game's builder given the screen's aspect)
        return 1;
    }
    if (!g_on) return 1;
    g_on = 0;
    Source(0);
    CameraBack();
    if (d && g_have && g_set_aspect) {           // (the device holds a projection xiwide made: the game's back)
        D3DMATRIX cur;
        if (SUCCEEDED(NEXT(GetXf_t, A_GETXF)(d, D3DTS_PROJECTION, &cur)) && !memcmp(&cur, &g_set, sizeof cur))
            NEXT(SetXf_t, A_SETXF)(d, D3DTS_PROJECTION, &g_game);
    }
    g_have = 0;
    for (int i = 0; i < A_N; i++) if (g_in[i] && xi_chain_unhook(g_dvt, g_slot[i], g_hook[i], g_next[i])) g_in[i] = 0;
    return 1;
}
// --- the unload, on the thread that draws. Ashita unloads an addon (and runs its commands) on the thread the command
// came on, not the one drawing (2026-11-30: a command on thread 42716, the game drawing on 35420); Windower runs all of
// an addon's Lua on a thread of its own, and may hold the game while it unloads one. Off takes hooks out of the
// device's vtables and sets the device's projection back, which must not happen while the game draws. The addon's Lua
// is gone once it has unloaded, but this DLL stays (pinned once on), so off is handed to it: render_later (the suite's
// render_call.h) turns it off at the next frame, with no one waiting (a wait could hold the thread that holds the
// addon's Lua while Ashita's own Present runs that Lua). A load settles a waiting off first, this DLL's and any other
// xiwide-*.dll's. (Windower's switches, posted to their frame, nothing waiting: xiwide_switch below.)
static void off_run(void* dev) { xiwide(dev, 0); }
static rc_job_t g_off = RC_JOB(off_run, NULL);
// the addon unloading: off handed to the next frame (1); no device: nothing is hooked on one, off made here (0); 2 if
// it could not be handed over (then not made: it would run beside the game's drawing)
EXPORT int xiwide_later(void* dev) {
    if (!dev) { xiwide(NULL, 0); return 0; }
    g_off.ctx = dev;
    return render_later(dev, &g_off) ? 1 : 2;
}
// this DLL's off still waiting, made now (on the thread that draws)
EXPORT int xiwide_settle_own(void) { return render_settle(&g_off); }
// Windower's switch (lua_module.c's on()): posted to the next frame, made there, nothing waiting for it (render_post).
// Windower's Lua thread must never wait for a frame: its render thread may be waiting, in Windower's own hook, for that
// thread to take an event, and a wait held both until it ran out (frames of exactly 5 s at zone changes, 2026-12-01).
// So on() is asked at each of its frames until the switch is made: -1 while it is not (posted, or its frame not come),
// then xiwide()'s answer. A switch posted before the addon unloaded (xiwide_switch_forget) is not made.
typedef struct { void* dev; int on, r; LONG gen; } Switch;
EXPORT int xiwide_settle(void);
static rc_post_t* g_sw;              // the switch posted, its answer not taken yet
static volatile LONG g_sw_gen;       // (one more at each unload and load: what was posted before is not made)
// (on: a waiting off settled first, as Ashita's first frame does: a reload to another version leaves the old DLL's off
// waiting, and made after this on it would point the game's builder back at the game's own)
static void switch_run(void* p) {
    Switch* s = (Switch*)p;
    if (s->gen != g_sw_gen) { s->r = -1; return; }
    if (s->on) xiwide_settle();
    s->r = xiwide(s->dev, s->on);
}
EXPORT int xiwide_switch(void* dev, int on) {
    if (g_sw) {
        if (!render_post_done(g_sw)) return -1;
        Switch* s = (Switch*)render_post_data(g_sw);
        int r = s->r, was = s->on;
        render_post_free(g_sw); g_sw = NULL;
        if (was == on && r != -1) return r;   // (-1: not made, posted before an unload: posted again)
    }
    rc_post_t* p = render_post_new(sizeof(Switch));
    if (!p) return -1;
    Switch* s = (Switch*)render_post_data(p);
    s->dev = dev; s->on = on; s->r = -1; s->gen = g_sw_gen;
    if (!render_post(dev, p, switch_run, 1)) { render_post_free(p); render_post_free(p); return -1; }   // (kept: two hold it)
    g_sw = p;
    return -1;
}
EXPORT void xiwide_switch_forget(void) { InterlockedIncrement(&g_sw_gen); }
// the addon loading, at its first frame: a waiting off made now, this DLL's and any other xiwide DLL's in the game (a
// reload to another version loads a DLL of another name; the old one's late off would take the new one's place in
// the chains and the game's builder). The number made.
EXPORT int xiwide_settle(void) {
    int n = xiwide_settle_own();
    HMODULE self = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&xiwide_settle, &self);
    HANDLE sn = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (sn == INVALID_HANDLE_VALUE) return n;
    MODULEENTRY32 me = { .dwSize = sizeof me };
    for (BOOL ok = Module32First(sn, &me); ok; ok = Module32Next(sn, &me)) {
        if (me.hModule == self || _strnicmp(me.szModule, "xiwide-", 7)) continue;
        int (*other)(void) = (int (*)(void))GetProcAddress(me.hModule, "xiwide_settle_own");
        if (other) n += other();
    }
    CloseHandle(sn);
    return n;
}
EXPORT int xiwide_later_pending(void) { return g_off.state == RC_WAITING; }   // (the tests)

// out[0] on, [1] perspective projections the game set, [2] of them corrected, [3] passed as they were (right already,
// or a target not of the screen's shape), [4] set again after the viewport or target changed, [5] the game's last
// m22 / m11 (the shape it projected for), [6] the viewport's last width / height, [7] the game's builder's calls
// pointed at xiwide's (0: it was not found), [8] projections it built, [9] of them given the screen's aspect, [10] the
// camera found, [11] its field set, [12] the aspect the game last asked its builder for, before xiwide's (what it
// would draw without xiwide; the shadows' 1 left out), [13] the screen's shape (its back buffer's width / height; 0
// before the first look: [6] is only the last corrected viewport's) (pass at least 14 doubles)
EXPORT void xiwide_stats(double* out) {
    out[0] = g_on; out[1] = g_seen; out[2] = g_fixed; out[3] = g_asis; out[4] = g_again; out[5] = g_game_ratio; out[6] = g_vp_ratio;
    out[7] = g_ncall; out[8] = g_built; out[9] = g_built_fixed; out[10] = g_cam_global != NULL; out[11] = g_cam_writes;
    out[12] = g_asked; out[13] = g_bb_aspect;
}
