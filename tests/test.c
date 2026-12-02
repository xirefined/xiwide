// xiwide's test: the game's code (FFXiMain.dll unpacked, tools/unpack.py) at its own address, a real Direct3D 8
// device (320x240, 4:3, with a depth buffer, as the game's has), and the DLL. Run with the system's d3d8.dll, or with a
// d3d8.dll beside the program (the game's DXVK, a wrapper): the DLL search takes that one.
//   test.exe <image.bin> <xiwide.dll>
#include <windows.h>
#include <d3d8.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(ok, ...) do { printf("%s ", (ok) ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); if (!(ok)) fails++; } while (0)

// another DLL's SetTransform hook, without the chain protocol: calls what it found; counts its calls, and a call that
// comes back into it while it is still in one (a chain that loops) is refused instead of going round forever
static void* g_fx_next;
static int g_fx_calls, g_fx_again, g_fx_depth;
static HRESULT __stdcall ForeignSetXf(IDirect3DDevice8* dev, D3DTRANSFORMSTATETYPE t, const D3DMATRIX* m) {
    g_fx_calls++;
    if (g_fx_depth) { g_fx_again++; return E_FAIL; }
    g_fx_depth++;
    HRESULT hr = ((HRESULT(__stdcall*)(IDirect3DDevice8*, D3DTRANSFORMSTATETYPE, const D3DMATRIX*))g_fx_next)(dev, t, m);
    g_fx_depth--;
    return hr;
}

int main(int argc, char** argv) {
    setvbuf(stdout, NULL, _IONBF, 0);   // (all of it shown, even if it crashes)
    if (argc < 3) { printf("usage: test image.bin xiwide.dll\n"); return 2; }
    FILE* f = fopen(argv[1], "rb");
    if (!f) { printf("cannot open %s\n", argv[1]); return 2; }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t* base = (uint8_t*)VirtualAlloc((void*)0x10000000, n, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (base != (uint8_t*)0x10000000) { printf("could not map the image at 0x10000000\n"); return 2; }
    fread(base, 1, n, f); fclose(f);
    HMODULE m = LoadLibraryA(argv[2]);
    typedef int (*OnFn)(void*, int);
    typedef void (*StatsFn)(double*);
    typedef void (*ImgFn)(void*);
    typedef void* (*BuilderFn)(void);
    OnFn wide = m ? (OnFn)GetProcAddress(m, "xiwide") : NULL;
    StatsFn stats = m ? (StatsFn)GetProcAddress(m, "xiwide_stats") : NULL;
    ImgFn image = m ? (ImgFn)GetProcAddress(m, "xiwide_image") : NULL;
    BuilderFn builder = m ? (BuilderFn)GetProcAddress(m, "xiwide_builder") : NULL;
    if (!wide || !stats || !image || !builder) { printf("cannot load %s\n", argv[2]); return 2; }
    image(base);   // (the game's builder found in this image)

    WNDCLASSA wc = { 0 }; wc.lpfnWndProc = DefWindowProcA; wc.hInstance = GetModuleHandleA(NULL); wc.lpszClassName = "xiwide";
    RegisterClassA(&wc);
    HWND w = CreateWindowA("xiwide", "xiwide", WS_OVERLAPPEDWINDOW, 0, 0, 320, 240, NULL, NULL, wc.hInstance, NULL);
    typedef IDirect3D8*(WINAPI * CreateFn)(UINT);
    HMODULE d8 = LoadLibraryA("d3d8.dll");
    CreateFn create = d8 ? (CreateFn)GetProcAddress(d8, "Direct3DCreate8") : NULL;
    IDirect3D8* d3d = create ? create(D3D_SDK_VERSION) : NULL;
    if (!d3d) { printf("FAIL no Direct3D 8\n1 failed\n"); return 1; }
    D3DDISPLAYMODE dm; IDirect3D8_GetAdapterDisplayMode(d3d, 0, &dm);
    D3DPRESENT_PARAMETERS pp = { 0 };
    pp.BackBufferWidth = 320; pp.BackBufferHeight = 240; pp.BackBufferFormat = dm.Format; pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.Windowed = TRUE; pp.hDeviceWindow = w;
    pp.EnableAutoDepthStencil = TRUE; pp.AutoDepthStencilFormat = D3DFMT_D16;
    IDirect3DDevice8* dev = NULL;
    if (FAILED(IDirect3D8_CreateDevice(d3d, 0, D3DDEVTYPE_HAL, w, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev))) { printf("FAIL no device\n1 failed\n"); return 1; }
    {
        char path[MAX_PATH] = "?"; GetModuleFileNameA(d8, path, MAX_PATH);
        printf("d3d8: %s%s\n", path, GetModuleHandleA("d3d9.dll") ? " (on d3d9)" : "");
    }

    void** dvt = *(void***)dev;
    int sx = (int)(offsetof(IDirect3DDevice8Vtbl, SetTransform) / sizeof(void*));
    int gx = (int)(offsetof(IDirect3DDevice8Vtbl, GetTransform) / sizeof(void*));
    int sv = (int)(offsetof(IDirect3DDevice8Vtbl, SetViewport) / sizeof(void*));
    void *sx0 = dvt[sx], *gx0 = dvt[gx], *sv0 = dvt[sv];
    typedef HRESULT(__stdcall * GetXf)(IDirect3DDevice8*, D3DTRANSFORMSTATETYPE, D3DMATRIX*);
    GetXf held = (GetXf)gx0;   // (the device's own GetTransform: what it holds, past xiwide's hook)
    D3DVIEWPORT8 vp0;
    IDirect3DDevice8_GetViewport(dev, &vp0);
    double st[16] = { 0 };   // (xiwide_stats writes 14: room to spare, as its comment asks)
    // the calls to xiwide's builder in the game's code
    #define SITES(n) do { uint8_t* t_ = (uint8_t*)builder(); n = 0; for (uint8_t* q_ = base + 0x1000; q_ < base + 0x500000; q_++) \
        if (*q_ == 0xE8 && q_ + 5 + *(int32_t*)(q_ + 1) == t_) n++; } while (0)
    int nsite;

    CHECK(wide(dev, 1) == 1 && dvt[sx] != sx0 && dvt[gx] != gx0 && dvt[sv] != sv0, "on: SetTransform, GetTransform and SetViewport hooked");
    // at the source: the game's builder's calls go to xiwide's, which builds with the screen's aspect (an aspect of 1,
    // the shadows', as it is)
    SITES(nsite);
    stats(st);
    CHECK(st[7] == 6 && nsite == 6, "the game's perspective builder found, its 6 calls pointed at xiwide's (%g, %d found)", st[7], nsite);
    {
        typedef D3DMATRIX*(__stdcall * PerspFn)(D3DMATRIX*, float, float, float, float);
        PerspFn fn = (PerspFn)builder();
        D3DMATRIX wm = { 0 }, sm = { 0 };
        fn(&wm, 1.0f, 1.6857f, 0.1f, 1000.0f);   // (the world's: m22/m11 = 1.686)
        fn(&sm, 0.19635f, 1.0f, 0.1f, 1000.0f);  // (the shadows': square)
        float a = (float)vp0.Width / vp0.Height;
        CHECK(fabsf(wm._22 / wm._11 - a) < 1e-4f && wm._34 == -1.0f, "the game's builder, given 1.686, builds for the screen's %g (%g)", a, wm._22 / wm._11);
        CHECK(fabsf(sm._11 - sm._22) < 1e-4f && fabsf(sm._22 - 10.153f) < 0.01f, "an aspect of 1 (the shadows') built as it is (%g, %g)", sm._11, sm._22);
    }
    // the camera's own field: a stand-in camera in the game's global (+0x2e8 0.5, +0x2f0 1: the game's aspect 2) gets
    // +0x2f0 = 1 / (0.5 * the screen's aspect) on the next projection set; off puts the game's 1 back
    typedef void* (*CamFn)(void);
    CamFn camg = (CamFn)GetProcAddress(m, "xiwide_camera_global");
    uint8_t** cg = camg ? (uint8_t**)camg() : NULL;
    static uint8_t fakecam[0x400];
    *(float*)(fakecam + 0x2e8) = 0.5f; *(float*)(fakecam + 0x2f0) = 1.0f;
    uint8_t* was_cam = cg ? *cg : NULL;
    if (cg) *cg = fakecam;
    {
        D3DMATRIX q = { 0 };
        q._11 = 2.0f; q._22 = 2.0f; q._33 = 1.0f; q._34 = 1.0f; q._43 = -1.0f;
        IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &q);
        float a = (float)vp0.Width / vp0.Height, f2f0 = *(float*)(fakecam + 0x2f0);
        stats(st);
        CHECK(cg && st[10] == 1 && fabsf(f2f0 - 1.0f / (0.5f * a)) < 1e-4f, "the camera's field made the screen's shape: 1 / (0.5 * %g) = %g (%g writes)", a, f2f0, st[11]);
        CHECK(fabs(st[13] - a) < 1e-4, "the screen's shape in the stats: %g (%g)", st[13], a);
    }
    // at the device: a perspective projection for a square screen (m11 = m22) made the screen's shape
    D3DMATRIX p = { 0 };
    p._11 = 2.0f; p._22 = 2.0f; p._33 = 1.0f; p._34 = 1.0f; p._43 = -1.0f;
    IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &p);
    D3DMATRIX in = { 0 }, back = { 0 };
    held(dev, D3DTS_PROJECTION, &in);
    IDirect3DDevice8_GetTransform(dev, D3DTS_PROJECTION, &back);
    CHECK(fabsf(in._11 - 2.0f * vp0.Height / vp0.Width) < 1e-4f && in._22 == 2.0f && in._34 == 1.0f && in._43 == -1.0f,
          "the device holds m11 = m22 * %lu / %lu (%g), the rest as set", vp0.Height, vp0.Width, in._11);
    CHECK(!memcmp(&back, &p, sizeof p), "GetTransform gives the game its own projection back (%g)", back._11);
    D3DMATRIX o = { 0 };   // (an orthographic one, as for the game's 2D: left as it is)
    o._11 = 0.01f; o._22 = 0.02f; o._33 = 1.0f; o._44 = 1.0f;
    IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &o);
    held(dev, D3DTS_PROJECTION, &in);
    CHECK(!memcmp(&in, &o, sizeof o), "an orthographic projection left as it is");
    IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &p);
    D3DVIEWPORT8 sq = vp0; sq.Width = sq.Height;
    IDirect3DDevice8_SetViewport(dev, &sq);
    held(dev, D3DTS_PROJECTION, &in);
    CHECK(fabsf(in._11 - 2.0f) < 1e-4f, "a square viewport: the projection set again for it (%g)", in._11);
    IDirect3DDevice8_SetViewport(dev, &vp0);
    held(dev, D3DTS_PROJECTION, &in);
    CHECK(fabsf(in._11 - 1.5f) < 1e-4f, "back to 4:3: set again (%g)", in._11);
    // an off-screen target the screen's size: with a depth buffer (the world's) corrected; with none (the shadows')
    // left as it is; the screen bound again: corrected again
    IDirect3DSurface8 *bb = NULL, *zs = NULL, *off = NULL;
    IDirect3DDevice8_GetRenderTarget(dev, &bb);
    IDirect3DDevice8_GetDepthStencilSurface(dev, &zs);
    D3DSURFACE_DESC bd = { 0 };
    if (bb) IDirect3DSurface8_GetDesc(bb, &bd);
    HRESULT ho = bb ? IDirect3DDevice8_CreateRenderTarget(dev, bd.Width, bd.Height, bd.Format, D3DMULTISAMPLE_NONE, FALSE, &off) : E_FAIL;
    if (SUCCEEDED(ho) && off) {
        IDirect3DDevice8_SetRenderTarget(dev, off, zs);
        IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &p);
        held(dev, D3DTS_PROJECTION, &in);
        CHECK(zs && fabsf(in._11 - 1.5f) < 1e-4f, "an off-screen target the screen's size with a depth buffer (the world's): corrected (%g)", in._11);
        IDirect3DDevice8_SetRenderTarget(dev, off, NULL);
        IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &p);
        held(dev, D3DTS_PROJECTION, &in);
        CHECK(!memcmp(&in, &p, sizeof p), "the same target with no depth buffer (the shadows'): left as it is (%g)", in._11);
        IDirect3DDevice8_SetRenderTarget(dev, bb, zs);
        held(dev, D3DTS_PROJECTION, &in);
        CHECK(fabsf(in._11 - 1.5f) < 1e-4f, "the screen bound again: corrected again (%g)", in._11);
        IDirect3DSurface8_Release(off);
    } else CHECK(0, "an off-screen target made (%08lx)", (unsigned long)ho);
    if (zs) IDirect3DSurface8_Release(zs);
    if (bb) IDirect3DSurface8_Release(bb);
    // off: the hooks out, the game's projection back, the builder's calls the game's own
    CHECK(wide(dev, 0) == 1 && dvt[sx] == sx0 && dvt[gx] == gx0 && dvt[sv] == sv0, "off: the hooks out");
    held(dev, D3DTS_PROJECTION, &in);
    CHECK(!memcmp(&in, &p, sizeof p), "off: the device holds the game's own projection again (%g)", in._11);
    SITES(nsite);
    CHECK(nsite == 0, "off: the game's builder's calls its own again (%d still xiwide's)", nsite);
    CHECK(*(float*)(fakecam + 0x2f0) == 1.0f, "off: the camera's field as the game set it (%g)", *(float*)(fakecam + 0x2f0));
    if (cg) *cg = was_cam;
    // the protocol: xw_aspect and xw_shapes, and no xihdui here (no answer: xiwide does its own)
    typedef float (*AspFn)(void);
    typedef int (*ShFn)(const char*);
    AspFn xwa = (AspFn)GetProcAddress(m, "xw_aspect");
    ShFn xws = (ShFn)GetProcAddress(m, "xw_shapes");
    CHECK(xwa && xws && xwa() == 0.0f && xws("3d") == 0, "off: xw_aspect 0, xw_shapes(\"3d\") 0");
    wide(dev, 1);
    CHECK(xwa && xws && fabsf(xwa() - (float)vp0.Width / vp0.Height) < 1e-4f && xws("3d") == 1 && xws("nothing") == 0,
          "on: xw_aspect the screen's (%g), xw_shapes(\"3d\") 1, an unknown name 0", xwa ? xwa() : 0);
    wide(dev, 0);
    IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &p);
    held(dev, D3DTS_PROJECTION, &in);
    CHECK(!memcmp(&in, &p, sizeof p), "off: a projection goes through as it is");
    CHECK(wide(dev, 1) == 1 && dvt[sx] != sx0 && wide(dev, 0) == 1 && dvt[sx] == sx0, "on and off again");
    {   // Ashita's unload: off handed to the next frame, made at the device's Present by a hook of its own, then out
        typedef int (*LaterFn)(void*); typedef int (*IntFn)(void);
        LaterFn later = (LaterFn)GetProcAddress(m, "xiwide_later");
        IntFn settle = (IntFn)GetProcAddress(m, "xiwide_settle"), pending = (IntFn)GetProcAddress(m, "xiwide_later_pending");
        void* pres = dvt[15];
        wide(dev, 1);
        int r = later ? later(dev) : -1;
        CHECK(r == 1 && pending() == 1 && dvt[sx] != sx0 && dvt[15] != pres, "unload: off waits for the next frame (still on, a Present hook in)");
        IDirect3DDevice8_Present(dev, NULL, NULL, NULL, NULL);
        CHECK(pending && pending() == 0 && dvt[sx] == sx0 && dvt[15] == pres, "unload: off made at the Present, its hook out again");
        wide(dev, 1);
        r = later ? later(dev) : -1;
        int s = settle ? settle() : -1;
        CHECK(r == 1 && s >= 1 && pending() == 0 && dvt[sx] == sx0, "unload: a load first settles it at once (off made)");
        IDirect3DDevice8_Present(dev, NULL, NULL, NULL, NULL);
        CHECK(dvt[15] == pres && settle && settle() == 0, "unload: its hook out at the next Present; nothing left to settle");
        // Windower's switch: posted, nothing waiting (-1 until made), made at the next Present; one posted before an
        // unload (forget) is not made
        typedef int (*SwitchFn)(void*, int); typedef void (*VoidFn)(void);
        SwitchFn sw = (SwitchFn)GetProcAddress(m, "xiwide_switch"); VoidFn forget = (VoidFn)GetProcAddress(m, "xiwide_switch_forget");
        int a = sw ? sw(dev, 1) : 0, b = sw ? sw(dev, 1) : 0;
        CHECK(a == -1 && b == -1 && dvt[sx] == sx0, "switch: posted at once, not made before its frame");
        IDirect3DDevice8_Present(dev, NULL, NULL, NULL, NULL);
        int c = sw ? sw(dev, 1) : 0;   // (each answer taken once: CHECK evaluates its test twice)
        CHECK(c == 1 && dvt[sx] != sx0, "switch: made at the Present, its answer taken after");
        c = sw ? sw(dev, 0) : 0;
        CHECK(c == -1, "switch off: posted");
        if (forget) forget();
        IDirect3DDevice8_Present(dev, NULL, NULL, NULL, NULL);
        c = sw ? sw(dev, 0) : 0;
        CHECK(c == -1 && dvt[sx] != sx0, "switch posted before an unload: not made (asked again: posted again)");
        IDirect3DDevice8_Present(dev, NULL, NULL, NULL, NULL);
        c = sw ? sw(dev, 0) : 0;
        CHECK(c == 1 && dvt[sx] == sx0 && dvt[15] == pres, "switch off: made at the next Present, the hook out (%d, %d, %d)", c, dvt[sx] == sx0, dvt[15] == pres);
    }
    // a hook without the chain protocol put in above xiwide's (an Ashita plugin's): off leaves xiwide's in, passing
    // through; on again must not place it a second time (it would be in the chain twice, calling itself: a hang)
    DWORD op;
    wide(dev, 1);
    int fx = VirtualProtect(&dvt[sx], sizeof(void*), PAGE_READWRITE, &op);
    if (fx) { g_fx_next = dvt[sx]; dvt[sx] = (void*)ForeignSetXf; }
    wide(dev, 0);
    wide(dev, 1);
    g_fx_calls = g_fx_again = 0;
    IDirect3DDevice8_SetTransform(dev, D3DTS_PROJECTION, &p);
    held(dev, D3DTS_PROJECTION, &in);
    CHECK(fx && g_fx_calls == 1 && g_fx_again == 0 && fabsf(in._11 - 1.5f) < 1e-4f,
          "off and on under another's hook: in the chain once, working (%d calls, %d of them again, %g)", g_fx_calls, g_fx_again, in._11);
    wide(dev, 0);
    if (fx) dvt[sx] = g_fx_next;       // (the other hook taken out: xiwide's on top again, passing through)
    wide(dev, 1); wide(dev, 0);        // (on: in its chain still, not placed; off: on top, so out)
    if (fx) VirtualProtect(&dvt[sx], sizeof(void*), op, &op);
    CHECK(dvt[sx] == sx0, "the other hook gone, xiwide's out too");
    printf("%d failed\n", fails);
    return fails ? 1 : 0;
}
