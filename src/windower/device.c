// xiwide for Windower: the game's Direct3D 8 device, found by the DLL itself (Windower gives its addons none). The game
// keeps its graphics object in a global, the device at +0x0C in it; the global is found by the game's own code that
// reads it (SetTexture(0, NULL) at the end of a function; a second site if that one moved). NULL before the game has
// made it, or when what is there is not a device (its vtable not in a loaded module's code).
#include <windows.h>
#include <stdint.h>
#include <d3d8.h>

uint8_t* xi_find(uint8_t* b, const char* pat);

static const char* DEVICE_SITES[] = {
    "a1 ? ? ? ? 6a 00 6a 00 8b 40 0c 50 8b 08 ff 91 f4 00 00 00 5e 81 c4 94 00 00 00 c3",
    "a1 ? ? ? ? 6a 00 6a 00 8b 40 0c 50 8b 08 ff 91 f4 00 00 00 83",
};
static void** g_holder;                  // the global's address, once found

// code of a loaded module: what a vtable entry must point into
static int InModuleCode(const void* p) {
    MEMORY_BASIC_INFORMATION mi;
    if (!p || !VirtualQuery(p, &mi, sizeof(mi)) || mi.State != MEM_COMMIT || mi.Type != MEM_IMAGE) return 0;
    return (mi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}
static int Readable(const void* p, size_t n) { return p && !IsBadReadPtr(p, n); }

// the global's address in the image at b (the game's code that reads it), or NULL
static void** FindHolder(uint8_t* b) {
    for (int i = 0; i < 2; i++) {
        uint8_t* at = xi_find(b, DEVICE_SITES[i]);
        if (at) return *(void***)(at + 1);
    }
    return NULL;
}
// the device behind the global at holder, checked; NULL if none
static void* DeviceAt(void** holder) {
    if (!Readable(holder, 4)) return NULL;
    uint8_t* gfx = (uint8_t*)*holder;
    if (!Readable(gfx, 0x10)) return NULL;
    void** dev = *(void***)(gfx + 0x0C);
    if (!Readable(dev, 4)) return NULL;
    void** vt = (void**)*dev;
    // (a device's vtable: its entries code, the first (QueryInterface) and the ones the fixes hook among them)
    // (IDirect3DDevice8 has 97 entries, DeletePatch the last)
    if (!Readable(vt, 97 * sizeof(void*)) || !InModuleCode(vt[0]) || !InModuleCode(vt[61]) || !InModuleCode(vt[96])) return NULL;
    return dev;
}
void* xiwide_device(void) {
    if (!g_holder) g_holder = FindHolder((uint8_t*)GetModuleHandleA("FFXiMain.dll"));
    return g_holder ? DeviceAt(g_holder) : NULL;
}
