// RemyMaster hook DLL (x86) for Ratatouille PC (overlay.exe, 2007 build).
// Applies our own set of runtime patches: borderless/ultrawide display,
// FOV, frame-cap removal + optional limiter, far view distance / max LOD,
// optional fog/console/popup toggles, disc-free launch, shadow-order bugfix.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdint>
#include <string>
#include <algorithm>
#include <cmath>
#include <vector>
#include "../common/rm_common.h"   // build fingerprint + patch-site signatures

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "gdi32.lib")

extern "C" __declspec(dllimport) UINT __stdcall timeBeginPeriod(UINT);
extern "C" __declspec(dllimport) UINT __stdcall timeEndPeriod(UINT);

// ---------------------------------------------------------------------------
// State shared with the naked asm stubs
// ---------------------------------------------------------------------------
extern "C" {
    DWORD g_ret_cursor;
    DWORD g_clip_cursor_var;      // RVA of the HWND variable used for cursor clipping

    DWORD g_ret_winpos;

    DWORD g_ret_console_enable;
    DWORD g_ret_console_show;

    DWORD g_ret_fpsfix1;
    DWORD g_ret_fpsfix2;
    DWORD g_fpsfix_counter;
    DWORD g_fpsfix_cleanup;

    DWORD g_ret_deferred;

    DWORD g_ret_textdraw;
    DWORD g_ret_textmeasure;
    int g_text_tmp;
    float g_text_scale;
}

static HMODULE g_self = nullptr;
static BYTE* g_base = nullptr;
static FILE* g_log = nullptr;
static std::string g_dir;      // folder containing remymaster.dll (config + log live here)
static std::string g_game_dir; // folder containing overlay.exe (MUSIC/VIDEOS live here)

struct Config {
    std::string mode = "borderless";
    int width = 0;
    int height = 0;
    int fov = 95;
    int uncap_fps = 1;
    int fps_limit = 0;
    int far_view = 1;
    int fog = 1;
    int autosave = 1;
    int popup_menu = 0;
    int console = 0;
    int no_bonks = 0;
    int bugfix_shadows = 1;
    int invert_y = 0;
    int cursor_fix = 1;
    int cursor_autohide = 1; // hide the OS cursor via the game's WM_SETCURSOR handler (menu pointer is drawn by the game)
    int run_unfocused = 1; // keep the game's frame loop running while alt-tabbed
    int hd_textures = 1; // use the HD pack in <suite>\_hd when present
    int hq_audio = 1; // in-game audio remaster from _extras/audio_hq (on; edit remymaster.ini hq_audio=0 to disable)
    float pad_cam_speed = 3.0f; // gamepad right-stick (camera) speed multiplier (applied at camera action level; stick pre-shaped by sqrt)
    int pad_cam_invert_x = 1;   // 1 = swap CAMERA_LEFT/RIGHT pad actions (stock pad camera turns the wrong way horizontally)
    int vsync = 0;       // 1 = present on vblank (D3DPRESENT_INTERVAL_ONE), 0 = immediate
    int aniso = 1;       // 1 = force 16x anisotropic filtering in SetSamplerState
    int fps_counter = 1; // 1 = draw our own FPS counter in the top-left corner
    float text_scale = 2.0f; // UI / subtitle text size at 1440p (1.0 = original; 1080p stays original)
    int compat_mode = 0; // opt-in: relocate patch sites by signature on an unknown build layout
    std::string bbdump; // debug: folder watched for a "trigger" file; dumps the next back buffer to shot_NN.bmp
};
static Config g_cfg;

// Build / layout state (multi-build support). On the verified retail build (or
// a copy with the same patch-site layout) every site resolves to its known
// RVA and behaviour is unchanged. On an unknown layout the hook runs vanilla
// unless compat_mode=1, in which case each site is relocated by its signature
// and anything without a unique match is skipped and logged.
static bool g_build_known = false;
static bool g_compat_active = false;
static DWORD g_image_base = 0x400000;
static DWORD g_image_size = 0;
static unsigned long g_site_rva[256];
static bool g_site_ok[256];
static HWND* g_main_hwnd_ptr = nullptr;

static int site_index(const char* name) {
    for (int i = 0; i < kRmSiteCount; ++i)
        if (strcmp(kRmSites[i].name, name) == 0) return i;
    return -1;
}
#define RM_SITE_SKIPPED 0xFFFFFFFFul
static DWORD resolve_site(const char* name, DWORD retail_rva) {
    const int i = site_index(name);
    if (i < 0) return retail_rva;
    return g_site_ok[i] ? (DWORD)g_site_rva[i] : (DWORD)RM_SITE_SKIPPED;
}
static const RmSiteDef* find_support_sig(const char* name) {
    for (int i = 0; i < kRmSupportCount; ++i)
        if (strcmp(kRmSupportSites[i].name, name) == 0) return &kRmSupportSites[i];
    return nullptr;
}

// The launcher creates and owns the "RemyMasterReady" event before starting
// the game; we only open it long enough to signal that patching is finished.
static void signal_ready() {
    HANDLE ev = OpenEventA(EVENT_MODIFY_STATE, FALSE, "RemyMasterReady");
    if (ev) {
        SetEvent(ev);
        CloseHandle(ev);
    }
}

static void logf(const char* fmt, ...) {
    if (!g_log) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
}

// ---------------------------------------------------------------------------
// Naked hooks (x86)
// ---------------------------------------------------------------------------
__declspec(naked) static void hk_clip_cursor() {
    __asm {
        call GetClientRect
        lea ecx, [esp + 0x1c]
        mov eax, [g_clip_cursor_var]
        mov edx, [eax]
        push 2
        push ecx
        push 0
        push edx
        call MapWindowPoints
        jmp g_ret_cursor
    }
}

// Borderless: shrink/adjust the window rectangle passed to SetWindowPos.
// The game computes cy = clientH + SM_CYMENU(19) + 2*SM_CYDLGFRAME(6); the
// window has no non-client area in borderless mode, so subtract exactly that
// (0x19) or the window ends up 5 px taller than the render target (the "line
// at the top of the intro" bug: 3440x1445 window on a 3440x1440 screen).
__declspec(naked) static void hk_winpos_borderless() {
    __asm {
        push 0
        sub eax, 0x19
        sub ebp, 0x6
        push eax
        push ebp
        jmp g_ret_winpos
    }
}

__declspec(naked) static void hk_winpos_windowed() {
    __asm {
        push 0
        add eax, 0x9
        push eax
        push ebp
        jmp g_ret_winpos
    }
}

__declspec(naked) static void hk_console_enable() {
    __asm {
        or dword ptr ds:[ecx + 0x6c6c], eax
        test byte ptr ds:[ecx + 0x6c6c], 0x40
        jz go_back_e
        mov eax, dword ptr ds:[ecx + 0x6c8c]
        test eax, eax
        jz go_back_e
        push 1
        push eax
        call ShowWindow
        mov eax, dword ptr ss:[esp + 4]
    go_back_e:
        jmp g_ret_console_enable
    }
}

__declspec(naked) static void hk_console_show() {
    __asm {
        and dword ptr ds:[esi + 0x6c6c], ebx
        test byte ptr ds:[esi + 0x6c6c], 0x40
        jnz go_back_s
        mov ebx, dword ptr ds:[esi + 0x6c8c]
        test ebx, ebx
        jz go_back_s
        push 0
        push ebx
        call ShowWindow
    go_back_s:
        jmp g_ret_console_show
    }
}

// Raise the system timer resolution while the game is running (smoother timing
// on modern Windows). Balances the counter increment on the original site.
__declspec(naked) static void hk_fpsfix1() {
    __asm {
        mov eax, [g_fpsfix_counter]
        add dword ptr [eax], 1
        push 1
        call timeBeginPeriod
        jmp g_ret_fpsfix1
    }
}

__declspec(naked) static void hk_fpsfix2() {
    __asm {
        mov eax, [g_fpsfix_cleanup]
        call eax
        push 1
        call timeEndPeriod
        jmp g_ret_fpsfix2
    }
}

// Shadow-ordering bugfix: defer the normal colour draw of shadow-casting meshes.
__declspec(naked) static void hk_deferred_caster() {
    __asm {
        mov eax, [esp + 0x14]
        test dword ptr [eax + 0x68], 0x100
        mov eax, 2
        jz use_order_d
        mov eax, 0x0A
    use_order_d:
        push eax
        mov eax, [esi]
        mov edx, [eax + 0x88]
        mov ecx, esi
        jmp g_ret_deferred
    }
}

// ---------------------------------------------------------------------------
// UI / subtitle text scale
// The engine rasterises every string through drawStringFn (VA 0x5ce060) and
// measures centered text with fn 0x5cdc00. The draw scales all glyph geometry
// by S = [struct+0x50] * [struct+0x4c] at VA 0x5ce25d; we multiply S by
// text_scale there, and the measure fn's result by the same factor so centered
// and right-aligned text stays centered. Nothing else is touched: positions,
// colours, styles and layout stay as the game computes them.
// ---------------------------------------------------------------------------
__declspec(naked) static void hk_text_scale_draw() {
    __asm {
        fld dword ptr [esi + 0x50]
        fmul dword ptr [esi + 0x4c]
        fmul dword ptr [g_text_scale]
        fstp dword ptr [esp + 0x28]
        jmp g_ret_textdraw
    }
}

__declspec(naked) static void hk_text_scale_measure() {
    __asm {
        mov eax, ebp
        pop ebp
        pop ebx
        pop edi
        mov g_text_tmp, eax
        fild dword ptr [g_text_tmp]
        fmul dword ptr [g_text_scale]
        fistp dword ptr [g_text_tmp]
        mov eax, g_text_tmp
        jmp g_ret_textmeasure
    }
}

static bool install_hook(const char* name, DWORD rva, const BYTE* expect, size_t expect_len,
                         void* target, size_t len, DWORD* ret_out);

static bool install_text_scale_hooks(int& ok_count, int& fail_count) {
    g_text_scale = g_cfg.text_scale;
    if (g_text_scale < 0.5f || g_text_scale > 4.0f) {
        logf("note  text.scale         %.2f out of range 0.5..4.0 - using 2.0", g_text_scale);
        g_text_scale = 2.0f;
    }
    // text_scale is the multiplier at 1440p. The game's own UI is authored for
    // 1080p and below, so 1080p keeps the original text size and only taller
    // renders get the extra size, interpolating in between:
    //   1080p -> x1.00, 1260p -> x1.50, 1440p -> x2.00 (with text_scale=2.0).
    // A 1080p fullscreen session (pillarboxed on an ultrawide) is therefore
    // left at the original size instead of getting 1440p-sized text.
    {
        int rh = g_cfg.height;
        if (rh < 200) rh = GetSystemMetrics(SM_CYSCREEN);
        if (rh < 200) rh = 1440;
        const float req = g_text_scale;
        if (req > 1.0f) {
            float t = (static_cast<float>(rh) - 1080.0f) / 360.0f;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            g_text_scale = 1.0f + (req - 1.0f) * t;
        }
        logf("info  text.scale         request x%.2f at 1440p, render height %d -> effective x%.3f", req, rh, g_text_scale);
    }
    if (g_text_scale > 0.999f && g_text_scale < 1.001f) {
        logf("info  text.scale         effective 1.00 = original text size (hooks not installed)");
        return true;
    }
    static const BYTE exp_draw[10] = { 0xD9, 0x46, 0x50, 0xD8, 0x4E, 0x4C, 0xD9, 0x5C, 0x24, 0x28 };
    static const BYTE exp_meas[5]  = { 0x8B, 0xC5, 0x5D, 0x5B, 0x5F };
    const bool a = install_hook("text.scale.draw", 0x1CE25D, exp_draw, 10, &hk_text_scale_draw, 10, &g_ret_textdraw);
    const bool b = install_hook("text.scale.measure", 0x1CDCDA, exp_meas, 5, &hk_text_scale_measure, 5, &g_ret_textmeasure);
    if (a) ok_count++; else fail_count++;
    if (b) ok_count++; else fail_count++;
    logf("info  text.scale         effective x%.3f (all strings drawn and measured by the engine)", g_text_scale);
    return a && b;
}

// ---------------------------------------------------------------------------
// Patching helpers
// ---------------------------------------------------------------------------
static bool write_bytes(const char* name, DWORD rva, const BYTE* expect, size_t expect_len,
                        const BYTE* data, size_t len) {
    rva = resolve_site(name, rva);
    if (rva == RM_SITE_SKIPPED) {
        logf("FAIL  %-24s site has no unique signature on this build - skipped", name);
        return false;
    }
    BYTE* p = g_base + rva;
    if (expect && expect_len && memcmp(p, expect, expect_len) != 0) {
        // A build may already contain the target bytes (for example a
        // pre-patched disc check). Only accept this when the exact bytes we
        // would write are already there; otherwise refuse as before.
        if (len && data && memcmp(p, data, len) == 0) {
            logf("ok    %-24s rva 0x%06X already applied (no change needed)", name, rva);
            return true;
        }
        logf("FAIL  %-24s rva 0x%06X unexpected bytes: %02X %02X %02X %02X (want %02X %02X %02X %02X)",
             name, rva, p[0], p[1], p[2], p[3], expect[0], expect[1], expect[2], expect[3]);
        return false;
    }
    DWORD old = 0;
    if (!VirtualProtect(p, len, PAGE_EXECUTE_READWRITE, &old)) {
        logf("FAIL  %-24s VirtualProtect failed", name);
        return false;
    }
    memcpy(p, data, len);
    FlushInstructionCache(GetCurrentProcess(), p, len);
    VirtualProtect(p, len, old, &old);
    logf("ok    %-24s rva 0x%06X (%u bytes)", name, rva, (unsigned)len);
    return true;
}

static void write_u16(const char* name, DWORD rva, WORD value) {
    rva = resolve_site(name, rva);
    if (rva == RM_SITE_SKIPPED) {
        logf("FAIL  %-24s site has no unique signature on this build - skipped", name);
        return;
    }
    BYTE* p = g_base + rva;
    BYTE oldb[2] = { p[0], p[1] };
    write_bytes(name, rva, oldb, 2, reinterpret_cast<const BYTE*>(&value), 2);
}
static void write_u32(const char* name, DWORD rva, const void* value, size_t len, const void* expect, size_t expect_len) {
    write_bytes(name, rva, reinterpret_cast<const BYTE*>(expect), expect_len,
                reinterpret_cast<const BYTE*>(value), len);
}

static bool install_hook(const char* name, DWORD rva, const BYTE* expect, size_t expect_len,
                         void* target, size_t len, DWORD* ret_out) {
    rva = resolve_site(name, rva);
    if (rva == RM_SITE_SKIPPED) {
        logf("FAIL  %-24s site has no unique signature on this build - skipped", name);
        return false;
    }
    BYTE* p = g_base + rva;
    if (memcmp(p, expect, expect_len) != 0) {
        logf("FAIL  %-24s rva 0x%06X unexpected bytes: %02X %02X %02X %02X",
             name, rva, p[0], p[1], p[2], p[3]);
        return false;
    }
    DWORD old = 0;
    if (!VirtualProtect(p, len, PAGE_EXECUTE_READWRITE, &old)) {
        logf("FAIL  %-24s VirtualProtect failed", name);
        return false;
    }
    memset(p, 0x90, len);
    p[0] = 0xE9;
    const intptr_t delta = reinterpret_cast<intptr_t>(target) - reinterpret_cast<intptr_t>(p + 5);
    reinterpret_cast<int32_t*>(p + 1)[0] = static_cast<int32_t>(delta);
    FlushInstructionCache(GetCurrentProcess(), p, len);
    VirtualProtect(p, len, old, &old);
    *ret_out = reinterpret_cast<DWORD>(p + len);
    logf("ok    %-24s rva 0x%06X hook len %u", name, rva, (unsigned)len);
    return true;
}

static unsigned to_u32(float f) { unsigned u; memcpy(&u, &f, 4); return u; }
static unsigned long long to_u64(double d) { unsigned long long u; memcpy(&u, &d, 8); return u; }

// ---------------------------------------------------------------------------
// D3D9 EndScene vtable hook -> frame limiter
// ---------------------------------------------------------------------------
typedef HRESULT (WINAPI* EndSceneFn)(IDirect3DDevice9*);
static EndSceneFn g_orig_endscene = nullptr;
static LARGE_INTEGER g_qpc_freq{};
static LARGE_INTEGER g_next_frame{};
static bool g_timer_ready = false;
static double g_target_fps = 0.0;
static LONG g_hook_busy = 0;

static void apply_frame_limit() {
    if (!g_timer_ready) {
        QueryPerformanceFrequency(&g_qpc_freq);
        QueryPerformanceCounter(&g_next_frame);
        g_timer_ready = true;
    }
    const LONGLONG ticks = static_cast<LONGLONG>((1.0 / g_target_fps) * static_cast<double>(g_qpc_freq.QuadPart));
    LARGE_INTEGER now{};
    for (;;) {
        QueryPerformanceCounter(&now);
        const LONGLONG remain = g_next_frame.QuadPart - now.QuadPart;
        if (remain <= 0) break;
        const double sec = static_cast<double>(remain) / static_cast<double>(g_qpc_freq.QuadPart);
        if (sec > 0.0015) Sleep(static_cast<DWORD>((sec - 0.0015) * 1000.0));
        else YieldProcessor();
    }
    g_next_frame.QuadPart += ticks;
    QueryPerformanceCounter(&now);
    if (g_next_frame.QuadPart < now.QuadPart - ticks) g_next_frame = now;
}

// ---------------------------------------------------------------------------
// Edge-strip fix
// The engine's full-screen 2D splash screens (boot logos, dining-room intro,
// title plate) are rasterised 1 px right/down: the quad starts at pixel
// (1,1), so screen row 0 and column 0 keep whatever was rendered behind them
// (the 3D main-menu restaurant scene) - the "thin line at the top" during the
// intro. After EndScene we duplicate row 1 into row 0 and column 1 into
// column 0 on the back buffer. One pixel of shift is invisible in 3D gameplay,
// and the splash screens now cover the whole 3440x1440 frame edge to edge.
// ---------------------------------------------------------------------------
static IDirect3DSurface9* g_edge_tmp = nullptr;
static UINT g_edge_w = 0, g_edge_h = 0, g_edge_ms = 0, g_edge_msq = 0;
static bool g_edge_logged = false;

// g_edge_tmp lives in D3DPOOL_DEFAULT (CreateRenderTarget without
// D3DPOOL_MANAGED).  D3D9 requires every default-pool resource to be released
// before IDirect3DDevice9::Reset; if one is still alive the Reset fails with
// D3DERR_INVALIDCALL and the title's renderer re-init then dies with the
// engine's own fatal "Can't create RenderTarget texture" (its CreateTexture
// runs on a device that never got out of the lost state).  So the hook drops
// its surface before any Reset and whenever the game creates a new device.
static void release_edge_tmp() {
    if (g_edge_tmp) { g_edge_tmp->Release(); g_edge_tmp = nullptr; }
    g_edge_w = g_edge_h = g_edge_ms = g_edge_msq = 0;
}

static void fix_edge_strips(IDirect3DDevice9* dev) {
    // Lost device / Reset pending: never touch the swap chain or create a
    // default-pool surface now (it would block the game's own Reset).
    if (dev->TestCooperativeLevel() != D3D_OK) return;
    IDirect3DSurface9* bb = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return;
    D3DSURFACE_DESC d{};
    bb->GetDesc(&d);
    if (d.Width < 4 || d.Height < 4) { bb->Release(); return; }
    if (!g_edge_tmp || g_edge_w != d.Width || g_edge_h != d.Height || g_edge_ms != d.MultiSampleType || g_edge_msq != d.MultiSampleQuality) {
        if (g_edge_tmp) { g_edge_tmp->Release(); g_edge_tmp = nullptr; }
        HRESULT chr = dev->CreateRenderTarget(d.Width, d.Height, d.Format, d.MultiSampleType,
                                              d.MultiSampleQuality, FALSE, &g_edge_tmp, nullptr);
        if (FAILED(chr) || !g_edge_tmp) {
            if (!g_edge_logged) { g_edge_logged = true; logf("FAIL  edge.strip_fix CreateRenderTarget hr=0x%08lX", (unsigned long)chr); }
            g_edge_tmp = nullptr;
            bb->Release();
            return;
        }
        g_edge_w = d.Width; g_edge_h = d.Height; g_edge_ms = d.MultiSampleType; g_edge_msq = d.MultiSampleQuality;
    }
    const LONG W = (LONG)d.Width, H = (LONG)d.Height;
    // Row 1 -> row 0.
    RECT rs{0, 1, W, 2}, rd{0, 0, W, 1};
    HRESULT hr = dev->StretchRect(bb, &rs, g_edge_tmp, &rd, D3DTEXF_NONE);
    if (SUCCEEDED(hr)) hr = dev->StretchRect(g_edge_tmp, &rd, bb, &rd, D3DTEXF_NONE);
    // Column 1 -> column 0 (rows 0..H; row 0 of column 1 is already the fixed copy).
    RECT cs{1, 0, 2, H}, cd{0, 0, 1, H};
    if (SUCCEEDED(hr)) hr = dev->StretchRect(bb, &cs, g_edge_tmp, &cd, D3DTEXF_NONE);
    if (SUCCEEDED(hr)) hr = dev->StretchRect(g_edge_tmp, &cd, bb, &cd, D3DTEXF_NONE);
    if (!g_edge_logged) {
        g_edge_logged = true;
        logf("%s  edge.strip_fix                  row/col 1 -> 0 on %ldx%ld backbuffer (hr=0x%08lX)",
             SUCCEEDED(hr) ? "ok  " : "FAIL", W, H, (unsigned long)hr);
    }
    bb->Release();
}

static void log_input_state();
static DWORD g_fps_t0 = 0;
static int g_fps_frames = 0, g_fps_logs = 0;

// ---------------------------------------------------------------------------
// Debug: back-buffer dump on demand (bbdump_dir=<folder> in remymaster.ini).
// The monitor can be off / asleep while we test, in which case desktop grabs
// are black; reading the D3D9 back buffer through the system-memory copy is
// the only reliable capture. A file named "trigger" dropped into the folder
// makes the next EndScene write shot_<n>.bmp (top-down 24-bit BMP).
// ---------------------------------------------------------------------------
static int g_bb_index = 0;
static int g_bb_fail_logs = 0;

static void maybe_dump_backbuffer(IDirect3DDevice9* dev) {
    if (g_cfg.bbdump.empty()) return;
    char trig[MAX_PATH]{};
    snprintf(trig, sizeof(trig), "%s\\trigger", g_cfg.bbdump.c_str());
    if (GetFileAttributesA(trig) == INVALID_FILE_ATTRIBUTES) return;
    DeleteFileA(trig);

    IDirect3DSurface9* bb = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return;
    D3DSURFACE_DESC d{};
    bb->GetDesc(&d);
    IDirect3DSurface9* sys = nullptr;
    HRESULT hr = dev->CreateOffscreenPlainSurface(d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &sys, nullptr);
    if (SUCCEEDED(hr) && sys) {
        hr = dev->GetRenderTargetData(bb, sys);
        if (FAILED(hr)) {
            // Multisampled or non-readable back buffer: resolve/copy into a plain
            // default-pool render target first, then read that back.
            IDirect3DSurface9* rt = nullptr;
            HRESULT cr = dev->CreateRenderTarget(d.Width, d.Height, d.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &rt, nullptr);
            if (SUCCEEDED(cr) && rt) {
                RECT fr{0, 0, (LONG)d.Width, (LONG)d.Height};
                HRESULT sr = dev->StretchRect(bb, &fr, rt, &fr, D3DTEXF_NONE);
                if (SUCCEEDED(sr)) hr = dev->GetRenderTargetData(rt, sys);
                else hr = sr;
                rt->Release();
            } else {
                hr = cr;
            }
        }
        if (SUCCEEDED(hr)) {
            D3DLOCKED_RECT lr{};
            if (SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
                char path[MAX_PATH]{};
                snprintf(path, sizeof(path), "%s\\shot_%03d.bmp", g_cfg.bbdump.c_str(), g_bb_index++);
                char tmp[MAX_PATH]{};
                snprintf(tmp, sizeof(tmp), "%s.tmp", path);
                FILE* f = fopen(tmp, "wb");
                if (f) {
                    const int W = (int)d.Width, H = (int)d.Height;
                    const int row = (W * 3 + 3) & ~3;
                    BITMAPFILEHEADER bf{};
                    BITMAPINFOHEADER bi{};
                    bf.bfType = 0x4D42;
                    bf.bfOffBits = sizeof(bf) + sizeof(bi);
                    bf.bfSize = bf.bfOffBits + (DWORD)(row * H);
                    bi.biSize = sizeof(bi);
                    bi.biWidth = W;
                    bi.biHeight = H;
                    bi.biPlanes = 1;
                    bi.biBitCount = 24;
                    bi.biSizeImage = (DWORD)(row * H);
                    fwrite(&bf, 1, sizeof(bf), f);
                    fwrite(&bi, 1, sizeof(bi), f);
                    unsigned char* rb = (unsigned char*)malloc(row);
                    if (rb) {
                        const bool is32 = (d.Format == D3DFMT_A8R8G8B8 || d.Format == D3DFMT_X8R8G8B8);
                        const bool is16 = (d.Format == D3DFMT_R5G6B5);
                        for (int y = H - 1; y >= 0; --y) {
                            const unsigned char* src = (const unsigned char*)lr.pBits + (size_t)y * lr.Pitch;
                            memset(rb, 0, row);
                            if (is32) {
                                for (int x = 0; x < W; ++x) {
                                    rb[x * 3 + 0] = src[x * 4 + 0];
                                    rb[x * 3 + 1] = src[x * 4 + 1];
                                    rb[x * 3 + 2] = src[x * 4 + 2];
                                }
                            } else if (is16) {
                                for (int x = 0; x < W; ++x) {
                                    unsigned v = ((const unsigned short*)src)[x];
                                    rb[x * 3 + 0] = (unsigned char)((v & 0x1F) * 255 / 31);
                                    rb[x * 3 + 1] = (unsigned char)(((v >> 5) & 0x3F) * 255 / 63);
                                    rb[x * 3 + 2] = (unsigned char)(((v >> 11) & 0x1F) * 255 / 31);
                                }
                            }
                            fwrite(rb, 1, row, f);
                        }
                        free(rb);
                    }
                    fclose(f);
                    MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING);
                    logf("info  backbuffer.dump              %s %dx%d fmt=%u", path, d.Width, d.Height, (unsigned)d.Format);
                }
                sys->UnlockRect();
            }
        } else if (g_bb_fail_logs < 3) {
            g_bb_fail_logs++;
            logf("FAIL  backbuffer.dump              GetRenderTargetData hr=0x%08lX fmt=%u", (unsigned long)hr, (unsigned)d.Format);
        }
        sys->Release();
    } else if (g_bb_fail_logs < 3) {
        g_bb_fail_logs++;
        logf("FAIL  backbuffer.dump              CreateOffscreenPlainSurface hr=0x%08lX", (unsigned long)hr);
    }
    bb->Release();
}

// ---------------------------------------------------------------------------
// In-game FPS counter overlay.
// Draws "<n> FPS" in the top-left corner from our own D3D9 resources: a
// GDI-rasterised glyph atlas (A8R8G8B8, D3DPOOL_MANAGED) and DrawPrimitiveUP
// quads with pre-transformed vertices. All device state we touch is saved
// before and restored after the draw, so the game's next frame is unaffected.
// ---------------------------------------------------------------------------
static const int FPS_CELL_W = 16, FPS_CELL_H = 28, FPS_ATLAS_W = 2048, FPS_ATLAS_H = 32;
static const int FPS_CH_FIRST = 32, FPS_CH_LAST = 126;
static const int FPS_USED_W = (FPS_CH_LAST - FPS_CH_FIRST + 1) * FPS_CELL_W;
static const float FPS_SCALE_BASE = 1.5f; // glyph scale at a 1080p render height
static IDirect3DDevice9* g_fps_dev = nullptr;
static IDirect3DTexture9* g_fps_tex = nullptr;
static bool g_fps_build_failed = false;
static bool g_fps_ov_failed = false;
static DWORD g_fps_ov_t0 = 0;
static int g_fps_ov_frames = 0, g_fps_ov_value = 0;

static void release_fps_overlay() {
    if (g_fps_tex) { g_fps_tex->Release(); g_fps_tex = nullptr; }
    g_fps_dev = nullptr;
}

static bool build_fps_atlas(IDirect3DDevice9* dev) {
    HDC sdc = GetDC(nullptr);
    if (!sdc) return false;
    HDC mem = CreateCompatibleDC(sdc);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = FPS_ATLAS_W;
    bi.bmiHeader.biHeight = -FPS_ATLAS_H; // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP dib = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!dib || !bits) {
        if (dib) DeleteObject(dib);
        DeleteDC(mem);
        ReleaseDC(nullptr, sdc);
        return false;
    }
    HGDIOBJ oldb = SelectObject(mem, dib);
    RECT all{0, 0, FPS_ATLAS_W, FPS_ATLAS_H};
    HBRUSH black = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(mem, &all, black);
    DeleteObject(black);
    HFONT font = CreateFontW(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             FIXED_PITCH | FF_MODERN, L"Consolas");
    HGDIOBJ oldf = SelectObject(mem, font);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, RGB(255, 255, 255));
    for (int c = FPS_CH_FIRST; c <= FPS_CH_LAST; ++c) {
        wchar_t wch = static_cast<wchar_t>(c);
        RECT rc{(c - FPS_CH_FIRST) * FPS_CELL_W, 0, (c - FPS_CH_FIRST + 1) * FPS_CELL_W, FPS_CELL_H};
        DrawTextW(mem, &wch, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    GdiFlush();
    SelectObject(mem, oldf);
    DeleteObject(font);
    // luminance -> alpha, RGB forced to white (vertex colour tints it)
    DWORD* px = static_cast<DWORD*>(bits);
    const int npix = FPS_ATLAS_W * FPS_ATLAS_H;
    for (int i = 0; i < npix; ++i) {
        const DWORD p = px[i];
        const unsigned r = p & 0xFF, g = (p >> 8) & 0xFF, b = (p >> 16) & 0xFF;
        unsigned lum = r > g ? (r > b ? r : b) : (g > b ? g : b);
        if (lum < 24) lum = 0;
        px[i] = (lum << 24) | 0x00FFFFFFu;
    }
    // Solid white area after the last glyph cell: the backdrop plate samples
    // this known opaque texel through the same texture (u = FPS white cell,
    // v = 0.5) so no second texture or shader is needed for the plate.
    for (int y = 0; y < FPS_ATLAS_H; ++y)
        for (int x = FPS_USED_W; x < FPS_ATLAS_W; ++x)
            px[(size_t)y * FPS_ATLAS_W + x] = 0xFFFFFFFFu;
    if (g_fps_tex) { g_fps_tex->Release(); g_fps_tex = nullptr; }
    HRESULT hr = dev->CreateTexture(FPS_ATLAS_W, FPS_ATLAS_H, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_fps_tex, nullptr);
    if (SUCCEEDED(hr) && g_fps_tex) {
        D3DLOCKED_RECT lr{};
        hr = g_fps_tex->LockRect(0, &lr, nullptr, 0);
        if (SUCCEEDED(hr)) {
            for (int y = 0; y < FPS_ATLAS_H; ++y)
                memcpy(static_cast<unsigned char*>(lr.pBits) + (size_t)y * lr.Pitch,
                       px + (size_t)y * FPS_ATLAS_W, (size_t)FPS_ATLAS_W * 4);
            g_fps_tex->UnlockRect(0);
        }
    }
    if (FAILED(hr) || !g_fps_tex) {
        logf("FAIL fps.counter atlas              CreateTexture/LockRect hr=0x%08lX", static_cast<unsigned long>(hr));
        if (g_fps_tex) { g_fps_tex->Release(); g_fps_tex = nullptr; }
    }
    SelectObject(mem, oldb);
    DeleteObject(dib);
    DeleteDC(mem);
    ReleaseDC(nullptr, sdc);
    return g_fps_tex != nullptr;
}

struct FpsVertex { float x, y, z, rhw; DWORD color; float u, v; };
#define FPS_FVF (D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1)

static void draw_fps_overlay(IDirect3DDevice9* dev) {
    const DWORD now = GetTickCount();
    if (g_fps_ov_t0 == 0) g_fps_ov_t0 = now;
    g_fps_ov_frames++;
    if (now - g_fps_ov_t0 >= 500) {
        const DWORD dt = now - g_fps_ov_t0;
        g_fps_ov_value = static_cast<int>((static_cast<unsigned long long>(g_fps_ov_frames) * 1000ULL + dt / 2) / dt);
        g_fps_ov_t0 = now;
        g_fps_ov_frames = 0;
    }
    if (g_fps_ov_failed || g_fps_build_failed) return;
    // only draw while the active render target is the back buffer
    IDirect3DSurface9* rt = nullptr;
    IDirect3DSurface9* bb = nullptr;
    bool is_back = false;
    if (SUCCEEDED(dev->GetRenderTarget(0, &rt)) && SUCCEEDED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)))
        is_back = (rt == bb);
    if (rt) rt->Release();
    if (bb) bb->Release();
    if (!is_back) return;
    if (!g_fps_tex || g_fps_dev != dev) {
        release_fps_overlay();
        if (!build_fps_atlas(dev)) { g_fps_build_failed = true; return; }
        g_fps_dev = dev;
        logf("ok    fps.counter overlay            glyph atlas %dx%d ready (EndScene draw)", FPS_ATLAS_W, FPS_ATLAS_H);
    }
    char txt[32];
    snprintf(txt, sizeof(txt), "%d FPS", g_fps_ov_value);
    const int len = static_cast<int>(strlen(txt));
    if (len <= 0 || len > 24) return;

    FpsVertex v[24 * 12 + 8];
    int nv = 0;
    // Scale with the render height so the counter keeps the same size relative
    // to the HUD at 1080p, 1440p, 21:9 (1440p tall) and 4K.
    D3DVIEWPORT9 vp{};
    int rh = 1080;
    if (SUCCEEDED(dev->GetViewport(&vp)) && vp.Height > 0) rh = static_cast<int>(vp.Height);
    float ui = static_cast<float>(rh) / 1080.0f;
    if (ui < 0.75f) ui = 0.75f;
    if (ui > 2.4f) ui = 2.4f;
    const float x0 = 26.0f * ui, y0 = 22.0f * ui;
    const float cw = FPS_CELL_W * FPS_SCALE_BASE * ui, chh = FPS_CELL_H * FPS_SCALE_BASE * ui;
    // Opaque dark plate behind the text (samples the solid white area) so the
    // counter stays readable over bright scenes; 60% black, rounded corners are
    // not possible with a single quad, so keep it a clean rectangle.
    {
        const float padx = 9.0f * ui, pady = 6.0f * ui;
        const float px0 = x0 - padx, py0 = y0 - pady, px1 = x0 + len * cw + padx, py1 = y0 + chh + pady;
        const DWORD pcol = 0x99000000u;
        const float wu = (FPS_USED_W + FPS_CELL_W * 0.5f) / static_cast<float>(FPS_ATLAS_W), wv = 0.5f;
        const FpsVertex pa{px0, py0, 0.0f, 1.0f, pcol, wu, wv};
        const FpsVertex pb{px1, py0, 0.0f, 1.0f, pcol, wu, wv};
        const FpsVertex pc{px1, py1, 0.0f, 1.0f, pcol, wu, wv};
        const FpsVertex pd{px0, py1, 0.0f, 1.0f, pcol, wu, wv};
        v[nv++] = pa; v[nv++] = pb; v[nv++] = pc;
        v[nv++] = pa; v[nv++] = pc; v[nv++] = pd;
    }
    for (int pass = 0; pass < 2; ++pass) { // 0 = shadow, 1 = white text (both in one draw call)
        const float ox = x0 + (pass ? 0.0f : 2.5f * ui), oy = y0 + (pass ? 0.0f : 2.5f * ui);
        const DWORD col = pass ? 0xFFFFFFFFu : 0xB4000000u;
        for (int i = 0; i < len; ++i) {
            const int c = static_cast<unsigned char>(txt[i]);
            if (c < FPS_CH_FIRST || c > FPS_CH_LAST) continue;
            const float u0 = (float)((c - FPS_CH_FIRST) * FPS_CELL_W) / (float)FPS_ATLAS_W;
            const float u1 = (float)((c - FPS_CH_FIRST + 1) * FPS_CELL_W) / (float)FPS_ATLAS_W;
            const float left = ox + i * cw, right = left + cw, top = oy, bottom = oy + chh;
            const FpsVertex a{left, top, 0.0f, 1.0f, col, u0, 0.0f};
            const FpsVertex b{right, top, 0.0f, 1.0f, col, u1, 0.0f};
            const FpsVertex d{right, bottom, 0.0f, 1.0f, col, u1, 1.0f};
            const FpsVertex e{left, bottom, 0.0f, 1.0f, col, u0, 1.0f};
            v[nv++] = a; v[nv++] = b; v[nv++] = d;
            v[nv++] = a; v[nv++] = d; v[nv++] = e;
        }
    }
    if (nv == 0) return;

    // ---- save state ----
    IDirect3DVertexShader9* oldvs = nullptr;
    IDirect3DPixelShader9* oldps = nullptr;
    dev->GetVertexShader(&oldvs);
    dev->GetPixelShader(&oldps);
    DWORD oldfvf = 0;
    dev->GetFVF(&oldfvf);
    IDirect3DBaseTexture9* oldtex = nullptr;
    dev->GetTexture(0, &oldtex);
    struct RsSave { D3DRENDERSTATETYPE s; DWORD v; };
    static const D3DRENDERSTATETYPE kRs[] = {
        D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_LIGHTING, D3DRS_CULLMODE, D3DRS_ALPHABLENDENABLE,
        D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_BLENDOP, D3DRS_ALPHATESTENABLE, D3DRS_SCISSORTESTENABLE,
        D3DRS_STENCILENABLE, D3DRS_FOGENABLE, D3DRS_SRGBWRITEENABLE, D3DRS_COLORWRITEENABLE,
        D3DRS_CLIPPING, D3DRS_SEPARATEALPHABLENDENABLE};
    const int nrs = static_cast<int>(sizeof(kRs) / sizeof(kRs[0]));
    DWORD rs_old[sizeof(kRs) / sizeof(kRs[0])];
    for (int i = 0; i < nrs; ++i) { rs_old[i] = 0; dev->GetRenderState(kRs[i], &rs_old[i]); }
    struct TsSave { DWORD stage; D3DTEXTURESTAGESTATETYPE s; DWORD v; };
    static const TsSave kTs[] = {
        {0, D3DTSS_COLOROP, 0}, {0, D3DTSS_COLORARG1, 0}, {0, D3DTSS_COLORARG2, 0},
        {0, D3DTSS_ALPHAOP, 0}, {0, D3DTSS_ALPHAARG1, 0}, {0, D3DTSS_ALPHAARG2, 0},
        {1, D3DTSS_COLOROP, 0}, {1, D3DTSS_ALPHAOP, 0}};
    const int nts = static_cast<int>(sizeof(kTs) / sizeof(kTs[0]));
    TsSave ts_old[sizeof(kTs) / sizeof(kTs[0])];
    for (int i = 0; i < nts; ++i) { ts_old[i] = kTs[i]; dev->GetTextureStageState(kTs[i].stage, kTs[i].s, &ts_old[i].v); }
    struct SsSave { D3DSAMPLERSTATETYPE s; DWORD v; };
    static const D3DSAMPLERSTATETYPE kSs[] = {
        D3DSAMP_MINFILTER, D3DSAMP_MAGFILTER, D3DSAMP_MIPFILTER, D3DSAMP_ADDRESSU, D3DSAMP_ADDRESSV};
    const int nss = static_cast<int>(sizeof(kSs) / sizeof(kSs[0]));
    DWORD ss_old[sizeof(kSs) / sizeof(kSs[0])];
    for (int i = 0; i < nss; ++i) { ss_old[i] = 0; dev->GetSamplerState(0, kSs[i], &ss_old[i]); }

    // ---- draw ----
    dev->SetVertexShader(nullptr);
    dev->SetPixelShader(nullptr);
    dev->SetFVF(FPS_FVF);
    dev->SetTexture(0, g_fps_tex);
    dev->SetRenderState(D3DRS_ZENABLE, FALSE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_LIGHTING, FALSE);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
    dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
    dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0xF);
    dev->SetRenderState(D3DRS_CLIPPING, FALSE);
    dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(nv / 3), v, sizeof(FpsVertex));

    // ---- restore state ----
    for (int i = 0; i < nss; ++i) dev->SetSamplerState(0, kSs[i], ss_old[i]);
    for (int i = 0; i < nts; ++i) dev->SetTextureStageState(ts_old[i].stage, ts_old[i].s, ts_old[i].v);
    for (int i = 0; i < nrs; ++i) dev->SetRenderState(kRs[i], rs_old[i]);
    dev->SetTexture(0, oldtex);
    if (oldtex) oldtex->Release();
    dev->SetFVF(oldfvf);
    dev->SetVertexShader(oldvs);
    if (oldvs) oldvs->Release();
    dev->SetPixelShader(oldps);
    if (oldps) oldps->Release();
}

// SEH guard: an exception in our overlay must never take the game down; the
// overlay switches itself off and logs once instead. No C++ objects here.
static void draw_fps_overlay_safe(IDirect3DDevice9* dev) {
    if (!g_cfg.fps_counter || g_fps_ov_failed || g_fps_build_failed) return;
    __try {
        draw_fps_overlay(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fps_ov_failed = true;
        logf("FAIL fps.counter overlay            exception caught - overlay disabled");
    }
}

static HRESULT WINAPI hk_endscene(IDirect3DDevice9* dev) {
    if (g_target_fps > 0.0 && InterlockedCompareExchange(&g_hook_busy, 1, 0) == 0) {
        apply_frame_limit();
        InterlockedExchange(&g_hook_busy, 0);
    }
    // The FPS overlay must be drawn while the scene is still open (D3D9
    // rejects draw calls outside BeginScene/EndScene), i.e. just before the
    // engine's own EndScene. All state we touch is saved and restored.
    if (g_cfg.fps_counter) draw_fps_overlay_safe(dev);
    const HRESULT hr = g_orig_endscene(dev);
    if (hr != D3DERR_DEVICELOST) {
        fix_edge_strips(dev);
        maybe_dump_backbuffer(dev);
    }
    if (g_fps_logs < 5) {
        const DWORD now = GetTickCount();
        if (g_fps_t0 == 0) g_fps_t0 = now;
        g_fps_frames++;
        if (now - g_fps_t0 >= 2000) {
            logf("info  fps.measured                   ~%d fps", g_fps_frames * 1000 / (int)(now - g_fps_t0));
            log_input_state();
            g_fps_logs++;
            g_fps_t0 = now;
            g_fps_frames = 0;
        }
    }
    return hr;
}

// The D3D9 runtime keeps the device vtable per device object, so a dummy
// device's vtable is not the one the game calls. Instead we intercept the
// game's own `Direct3DCreate9` import (IAT slot) and its `CreateDevice`, and
// hook the vtable that the real game device actually uses.
typedef IDirect3D9* (WINAPI* D3DCreate9Fn)(UINT);
typedef HRESULT (WINAPI* CreateDeviceFn)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);

static D3DCreate9Fn g_orig_d3dcreate9 = nullptr;
static CreateDeviceFn g_orig_createdevice = nullptr;
static bool g_device_hooked = false;
static void** g_hooked_device_vt = nullptr;
static HWND g_game_hwnd = nullptr;
static bool g_game_hook_ok = false;

typedef HRESULT (WINAPI* ResetFn)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
static ResetFn g_orig_reset = nullptr;
typedef HRESULT (WINAPI* SetSamplerStateFn)(IDirect3DDevice9*, DWORD, D3DSAMPLERSTATETYPE, DWORD);
static SetSamplerStateFn g_orig_setsampler = nullptr;

// VSync policy: overwrite the presentation interval the engine asks for.
static void apply_present_interval(D3DPRESENT_PARAMETERS* pp, const char* where) {
    if (!pp) return;
    const DWORD want = g_cfg.vsync ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
    if (pp->PresentationInterval != want) {
        logf("info  vsync                        %s: interval 0x%lX -> 0x%lX (vsync=%d)", where,
             static_cast<unsigned long>(pp->PresentationInterval), static_cast<unsigned long>(want), g_cfg.vsync);
        pp->PresentationInterval = want;
    } else {
        logf("info  vsync                        %s: interval 0x%lX (engine default, vsync=%d)", where,
             static_cast<unsigned long>(want), g_cfg.vsync);
    }
}

// HD text Path A (v0.13 / 1.4): the engine loads its two bitmap-font pages
// through the D3DX hook below. The HD overrides are uncompressed A8R8G8B8
// atlases with a full mip chain; their pointers are remembered here so the
// sampler state hook can force trilinear filtering on the stage that holds a
// font page (the engine creates the font page with MipLevels=1 and no mip
// filtering). Pointer list is filled in hk_d3dx_tex_from_mem_ex.
static const int kFontMax = 16;
static IDirect3DBaseTexture9* g_font_tex[kFontMax];
static int g_font_tex_n = 0;
static bool g_stage_font[16];
static bool g_font_sampler_logged = false;
static int g_font_filter_logs = 0;

static bool font_tex_known(const IDirect3DBaseTexture9* tex) {
    if (!tex) return false;
    for (int i = 0; i < g_font_tex_n; ++i) if (g_font_tex[i] == tex) return true;
    return false;
}
static bool font_tex_hash(const char* hash) {
    return hash && (!strcmp(hash, "276e45a35bc0ecea") || !strcmp(hash, "5c33c32cec50b832"));
}

// 16x anisotropic filtering: bump linear min/mag filters to anisotropic and
// raise the anisotropy level to 16 on every sampler the game configures.
// The MIPFILTER is left valid (NONE/POINT/LINEAR only): v0.12 also mapped
// MIPFILTER=LINEAR to D3DTEXF_ANISOTROPIC, which D3D9 rejects, so the call
// failed and those samplers silently lost their mip chain. Fixed in v0.13.
static HRESULT WINAPI hk_setsamplerstate(IDirect3DDevice9* dev, DWORD sampler, D3DSAMPLERSTATETYPE type, DWORD value) {
    if (g_cfg.aniso) {
        if (type == D3DSAMP_MAXANISOTROPY) {
            if (value < 16) value = 16;
        } else if ((type == D3DSAMP_MINFILTER || type == D3DSAMP_MAGFILTER) &&
                   value == D3DTEXF_LINEAR) {
            value = D3DTEXF_ANISOTROPIC;
        }
    }
    // HD text Path A: trilinear on the font-page stage (regardless of the
    // aniso setting), so the uncompressed atlas minifies through its mips.
    if (sampler < 16 && g_stage_font[sampler]) {
        if (type == D3DSAMP_MIPFILTER && value != D3DTEXF_LINEAR) {
            if (g_font_filter_logs < 8) { g_font_filter_logs++; logf("info  font.sampler                stage %lu mipfilter %lu -> LINEAR (HD font page)", (unsigned long)sampler, (unsigned long)value); }
            value = D3DTEXF_LINEAR;
        } else if (g_cfg.aniso && (type == D3DSAMP_MINFILTER || type == D3DSAMP_MAGFILTER) && value == D3DTEXF_POINT) {
            value = D3DTEXF_ANISOTROPIC;
        }
    }
    return g_orig_setsampler ? g_orig_setsampler(dev, sampler, type, value) : D3DERR_INVALIDCALL;
}

static HRESULT WINAPI hk_reset(IDirect3DDevice9* dev, D3DPRESENT_PARAMETERS* pp) {
    // Release the hook's default-pool surface first: Reset fails with
    // D3DERR_INVALIDCALL while any default-pool resource is still referenced.
    release_edge_tmp();
    release_fps_overlay();
    apply_present_interval(pp, "reset");
    const DWORD w = pp ? pp->BackBufferWidth : 0, h = pp ? pp->BackBufferHeight : 0;
    const HRESULT hr = g_orig_reset ? g_orig_reset(dev, pp) : E_FAIL;
    logf("info  d3d9 reset                     %ux%u windowed=%d -> hr=0x%08lX",
         w, h, pp ? (pp->Windowed ? 1 : 0) : 0, (unsigned long)hr);
    if (SUCCEEDED(hr)) g_edge_logged = false; // log creation again on the reset back buffer
    return hr;
}


// ===========================================================================
// 2D / UI runtime texture hook (v0.7)
// The engine's own 2D bitmap loader does not use D3DXCreateTextureFromFileInMemoryEx:
// it creates ordinary managed D3D9 textures through IDirect3DDevice9::CreateTexture
// and fills them with LockRect/UnlockRect. We hash the level-0 pixels on unlock and,
// when <hd2d>\<hash>.dds exists for that source bitmap, substitute the cached HD
// texture in IDirect3DDevice9::SetTexture (the engine draws with UV 0..1, so the
// replacement may be any resolution / format). REMYMASTER_2DDUMP=<dir> dumps every
// distinct non-video 2D texture as <hash>.dds (source art extraction).
// ===========================================================================
typedef HRESULT (WINAPI* DevCreateTextureFn)(IDirect3DDevice9*, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DTexture9**, HANDLE*);
typedef HRESULT (WINAPI* DevUpdateTextureFn)(IDirect3DDevice9*, IDirect3DBaseTexture9*, IDirect3DBaseTexture9*);
typedef HRESULT (WINAPI* DevSetTextureFn)(IDirect3DDevice9*, DWORD, IDirect3DBaseTexture9*);
typedef HRESULT (WINAPI* TexLockRectFn)(IDirect3DTexture9*, UINT, D3DLOCKED_RECT*, const RECT*, DWORD);
typedef HRESULT (WINAPI* TexUnlockRectFn)(IDirect3DTexture9*, UINT);
static DevCreateTextureFn g_orig_dev_createtex = nullptr;
static DevUpdateTextureFn g_orig_dev_updatetex = nullptr;
static DevSetTextureFn g_orig_settexture = nullptr;
static TexLockRectFn g_orig_tex_lock = nullptr;
static TexUnlockRectFn g_orig_tex_unlock = nullptr;
static bool g_in_d3dx_tex = false;
static bool g_texvt_hooked = false;
static std::string g_hd2d_dir, g_twodump_dir;
static int g_twodump_count = 0, g_twod_create_logs = 0, g_twod_dump_fail = 0, g_hd2d_hits = 0, g_hd2d_logs = 0, g_twod_vfail = 0, g_twod_vok = 0, g_twod_bind_logs = 0;
static std::vector<unsigned long long> g_twod_dumped;

struct TwoDEntry {
    IDirect3DTexture9* tex; unsigned w, h, levels; D3DFORMAT fmt; D3DPOOL pool; int id;
    void* lock_bits; int lock_pitch; bool locked;
    bool probed; bool hd_match; char hd_hash[20];
    IDirect3DTexture9* hd_tex; IDirect3DDevice9* hd_dev; unsigned hd_w, hd_h;
};
static TwoDEntry g_twod[1024];
static int g_twod_n = 0;

static TwoDEntry* twod_find(IDirect3DTexture9* t) {
    for (int i = 0; i < g_twod_n; ++i) if (g_twod[i].tex == t) return &g_twod[i];
    return nullptr;
}

static unsigned twod_fmt_bpp(D3DFORMAT f) {
    switch ((unsigned)f) {
    case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: case D3DFMT_A8B8G8R8: case D3DFMT_X8B8G8R8:
    case D3DFMT_A2R10G10B10: case D3DFMT_A2B10G10R10: case D3DFMT_G16R16: case D3DFMT_G16R16F:
    case D3DFMT_R32F: return 4;
    case D3DFMT_R5G6B5: case D3DFMT_X1R5G5B5: case D3DFMT_A1R5G5B5: case D3DFMT_A4R4G4B4:
    case D3DFMT_R16F: case D3DFMT_L16: return 2;
    case D3DFMT_A8: case D3DFMT_L8: case D3DFMT_A4L4: return 1;
    default: return 0;
    }
}

static void twod_write_dds(const char* path, const unsigned char* data, unsigned w, unsigned h, D3DFORMAT fmt, int pitch) {
    unsigned char hdr[128]; memset(hdr, 0, sizeof(hdr));
    memcpy(hdr, "DDS ", 4);
    unsigned pf_flags = 0, fourcc = 0, bits = 0, rm = 0, gm = 0, bm = 0, am = 0, rowbytes = 0, rows = h;
    switch ((unsigned)fmt) {
    case D3DFMT_A8R8G8B8: pf_flags = 0x41; bits = 32; rm = 0x00ff0000; gm = 0x0000ff00; bm = 0x000000ff; am = 0xff000000; rowbytes = w * 4; break;
    case D3DFMT_X8R8G8B8: pf_flags = 0x40; bits = 32; rm = 0x00ff0000; gm = 0x0000ff00; bm = 0x000000ff; rowbytes = w * 4; break;
    case D3DFMT_A8B8G8R8: pf_flags = 0x41; bits = 32; rm = 0x000000ff; gm = 0x0000ff00; bm = 0x00ff0000; am = 0xff000000; rowbytes = w * 4; break;
    case D3DFMT_X8B8G8R8: pf_flags = 0x40; bits = 32; rm = 0x000000ff; gm = 0x0000ff00; bm = 0x00ff0000; rowbytes = w * 4; break;
    case D3DFMT_R5G6B5: pf_flags = 0x40; bits = 16; rm = 0xf800; gm = 0x07e0; bm = 0x001f; rowbytes = w * 2; break;
    case D3DFMT_A1R5G5B5: pf_flags = 0x41; bits = 16; rm = 0x7c00; gm = 0x03e0; bm = 0x001f; am = 0x8000; rowbytes = w * 2; break;
    case D3DFMT_X1R5G5B5: pf_flags = 0x40; bits = 16; rm = 0x7c00; gm = 0x03e0; bm = 0x001f; rowbytes = w * 2; break;
    case D3DFMT_A4R4G4B4: pf_flags = 0x41; bits = 16; rm = 0x0f00; gm = 0x00f0; bm = 0x000f; am = 0xf000; rowbytes = w * 2; break;
    case D3DFMT_A8: pf_flags = 0x2; bits = 8; am = 0xff; rowbytes = w; break;
    case D3DFMT_L8: pf_flags = 0x20000; bits = 8; rm = 0xff; rowbytes = w; break;
    case D3DFMT_DXT1: pf_flags = 0x4; fourcc = 0x31545844; rowbytes = ((w + 3) / 4) * 8; rows = (h + 3) / 4; break;
    case D3DFMT_DXT3: pf_flags = 0x4; fourcc = 0x33545844; rowbytes = ((w + 3) / 4) * 16; rows = (h + 3) / 4; break;
    case D3DFMT_DXT5: pf_flags = 0x4; fourcc = 0x35545844; rowbytes = ((w + 3) / 4) * 16; rows = (h + 3) / 4; break;
    default: {
        unsigned bpp = twod_fmt_bpp(fmt);
        if (!bpp) return;
        pf_flags = 0x40; bits = bpp * 8; rm = 0xff; rowbytes = w * bpp; break;
    }
    }
    unsigned hsz = 124, flags = 0x00081007, pitchv = rowbytes, one = 1;
    unsigned pfs = 32, ff2 = pf_flags, fc2 = fourcc, bits2 = bits, rm2 = rm, gm2 = gm, bm2 = bm, am2 = am, caps = 0x1000;
    memcpy(hdr + 4, &hsz, 4); memcpy(hdr + 8, &flags, 4);
    memcpy(hdr + 12, &h, 4); memcpy(hdr + 16, &w, 4); memcpy(hdr + 20, &pitchv, 4); memcpy(hdr + 28, &one, 4);
    memcpy(hdr + 76, &pfs, 4); memcpy(hdr + 80, &ff2, 4); memcpy(hdr + 84, &fc2, 4); memcpy(hdr + 88, &bits2, 4);
    memcpy(hdr + 92, &rm2, 4); memcpy(hdr + 96, &gm2, 4); memcpy(hdr + 100, &bm2, 4); memcpy(hdr + 104, &am2, 4);
    memcpy(hdr + 108, &caps, 4);
    FILE* f = fopen(path, "wb");
    if (!f) return;
    fwrite(hdr, 1, 128, f);
    for (unsigned y = 0; y < rows; ++y) fwrite(data + (size_t)y * pitch, 1, rowbytes, f);
    fclose(f);
}

// Hash the level-0 pixels, look for an HD override, optionally dump the source.
// Re-evaluated on every unlock: the engine reuses 2D texture objects for
// different bitmaps (one 512x512 plate object carries the legal screen and is
// later repainted as the menu pointer), so the match must follow the current
// pixels, not just the first ones seen.
static void twod_process(IDirect3DTexture9* tex, TwoDEntry* e, void* bits, int pitch) {
    if (!e || !bits) return;
    const unsigned fmt = (unsigned)e->fmt;
    unsigned rowbytes, rows;
    if (fmt == D3DFMT_DXT1) { rowbytes = ((e->w + 3) / 4) * 8; rows = (e->h + 3) / 4; }
    else if (fmt == D3DFMT_DXT3 || fmt == D3DFMT_DXT5) { rowbytes = ((e->w + 3) / 4) * 16; rows = (e->h + 3) / 4; }
    else {
        unsigned bpp = twod_fmt_bpp(e->fmt);
        if (!bpp) { if (g_twod_dump_fail < 20) { g_twod_dump_fail++; logf("info  tex2d                         skip unsupported fmt=%lu %ux%u", (unsigned long)fmt, e->w, e->h); } return; }
        rowbytes = e->w * bpp; rows = e->h;
    }
    if (pitch <= 0 || rowbytes > (unsigned)pitch || rows > 8192 || e->w > 8192 || (size_t)rowbytes * rows > 64u * 1024 * 1024) {
        if (g_twod_dump_fail < 20) { g_twod_dump_fail++; logf("info  tex2d                         skip bad pitch=%d rowbytes=%u %ux%u fmt=%lu", pitch, rowbytes, e->w, e->h, (unsigned long)fmt); }
        return;
    }
    std::vector<unsigned char> buf((size_t)rowbytes * rows);
    for (unsigned y = 0; y < rows; ++y) memcpy(&buf[(size_t)y * rowbytes], static_cast<const unsigned char*>(bits) + (size_t)y * pitch, rowbytes);
    unsigned long long h = 1469598103934665603ULL;
    for (size_t i = 0; i < buf.size(); ++i) { h ^= buf[i]; h *= 1099511628211ULL; }
    char hash[20]; snprintf(hash, sizeof(hash), "%016llx", h);
    const bool was_probed = e->probed, was_match = e->hd_match;
    bool match = false;
    if (!g_hd2d_dir.empty()) {
        char path[MAX_PATH]{};
        snprintf(path, sizeof(path), "%s\\%s.dds", g_hd2d_dir.c_str(), hash);
        if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) match = true;
    }
    e->probed = true;
    if (!was_probed || !was_match || !match || strcmp(e->hd_hash, hash) != 0) {
        if (e->hd_tex) { e->hd_tex->Release(); e->hd_tex = nullptr; e->hd_dev = nullptr; e->hd_w = 0; e->hd_h = 0; }
        e->hd_match = match;
        e->hd_hash[0] = 0;
        if (match) {
            snprintf(e->hd_hash, sizeof(e->hd_hash), "%s", hash);
            if (g_hd2d_logs < 80) { g_hd2d_logs++; logf("info  tex2d.match                %s %ux%u fmt=%lu -> HD override", hash, e->w, e->h, (unsigned long)fmt); }
        } else if (was_match) {
            if (g_hd2d_logs < 80) { g_hd2d_logs++; logf("info  tex2d.unmatch              %s %ux%u -> original bitmap", hash, e->w, e->h); }
        }
    }
    if (!g_twodump_dir.empty()) {
        bool dup = false;
        for (size_t i = 0; i < g_twod_dumped.size(); ++i) if (g_twod_dumped[i] == h) { dup = true; break; }
        if (!dup) {
            g_twod_dumped.push_back(h);
            ++g_twodump_count;
            logf("info  tex2d.dump                   %s %ux%u fmt=%lu pool=%u pitch=%d bytes=%u #%d", hash, e->w, e->h, (unsigned long)fmt, (unsigned)e->pool, pitch, (unsigned)buf.size(), g_twodump_count);
            char path[MAX_PATH]{};
            snprintf(path, sizeof(path), "%s\\%s.dds", g_twodump_dir.c_str(), hash);
            twod_write_dds(path, buf.data(), e->w, e->h, e->fmt, (int)rowbytes);
        }
    }
}

static HRESULT WINAPI hk_tex_lockrect(IDirect3DTexture9* tex, UINT level, D3DLOCKED_RECT* lr, const RECT* rect, DWORD flags) {
    HRESULT hr = g_orig_tex_lock ? g_orig_tex_lock(tex, level, lr, rect, flags) : E_FAIL;
    TwoDEntry* e = twod_find(tex);
    if (SUCCEEDED(hr) && e && level == 0 && lr && !(flags & D3DLOCK_READONLY)) {
        e->lock_bits = lr->pBits; e->lock_pitch = lr->Pitch; e->locked = true;
    }
    return hr;
}

static HRESULT WINAPI hk_tex_unlockrect(IDirect3DTexture9* tex, UINT level) {
    TwoDEntry* e = twod_find(tex);
    if (e && level == 0 && e->locked && e->lock_bits) {
        twod_process(tex, e, e->lock_bits, e->lock_pitch);
        e->locked = false; e->lock_bits = nullptr;
    }
    return g_orig_tex_unlock ? g_orig_tex_unlock(tex, level) : E_FAIL;
}

static void twod_try_hook_texvt(IDirect3DTexture9* tex) {
    if (g_texvt_hooked || !tex) return;
    void** tvt = *reinterpret_cast<void***>(tex);
    if (!tvt) return;
    DWORD old = 0;
    if (VirtualProtect(&tvt[19], sizeof(void*) * 2, PAGE_READWRITE, &old)) {
        g_orig_tex_lock = reinterpret_cast<TexLockRectFn>(tvt[19]);
        g_orig_tex_unlock = reinterpret_cast<TexUnlockRectFn>(tvt[20]);
        tvt[19] = reinterpret_cast<void*>(&hk_tex_lockrect);
        tvt[20] = reinterpret_cast<void*>(&hk_tex_unlockrect);
        VirtualProtect(&tvt[19], sizeof(void*) * 2, old, &old);
        FlushInstructionCache(GetCurrentProcess(), &tvt[19], sizeof(void*) * 2);
        g_texvt_hooked = true;
        logf("ok    tex2d vtable hook              IDirect3DTexture9[19..20] -> %p/%p (orig %p/%p)", &hk_tex_lockrect, &hk_tex_unlockrect, g_orig_tex_lock, g_orig_tex_unlock);
    }
}

static HRESULT WINAPI hk_dev_createtexture(IDirect3DDevice9* dev, UINT w, UINT h, UINT levels, DWORD usage, D3DFORMAT fmt, D3DPOOL pool, IDirect3DTexture9** out, HANDLE* shared) {
    const HRESULT hr = g_orig_dev_createtex ? g_orig_dev_createtex(dev, w, h, levels, usage, fmt, pool, out, shared) : E_FAIL;
    if (!g_in_d3dx_tex && out && *out) {
        const bool want = SUCCEEDED(hr) && usage == 0 && pool == D3DPOOL_MANAGED && w <= 1024 && h <= 1024;
        if (g_twod_create_logs < 300) {
            g_twod_create_logs++;
            logf("info  tex2d.create                 %ux%u lv=%u usage=0x%lX fmt=%lu pool=%u%s", w, h, levels, (unsigned long)usage, (unsigned long)fmt, (unsigned)pool, want ? " tracked" : "");
        }
        if (want) {
            TwoDEntry* pe = twod_find(*out);
            if (!pe && g_twod_n < 1024) { pe = &g_twod[g_twod_n]; memset(pe, 0, sizeof(*pe)); pe->tex = *out; pe->id = g_twod_n; ++g_twod_n; }
            if (pe && pe->tex == *out) {
                if (pe->w && g_twod_bind_logs < 200) { g_twod_bind_logs++; logf("info  tex2d.reuse                id=%d addr=%p was %ux%u now %ux%u", pe->id, (void*)*out, pe->w, pe->h, w, h); }
                pe->w = w; pe->h = h; pe->levels = levels; pe->fmt = fmt; pe->pool = pool;
                pe->lock_bits = nullptr; pe->lock_pitch = 0; pe->locked = false; pe->probed = false; pe->hd_match = false;
                pe->hd_hash[0] = 0; pe->hd_tex = nullptr; pe->hd_dev = nullptr;
                twod_try_hook_texvt(*out);
            }
        }
    }
    return hr;
}

static HRESULT WINAPI hk_dev_updatetexture(IDirect3DDevice9* dev, IDirect3DBaseTexture9* src, IDirect3DBaseTexture9* dst) {
    const HRESULT hr = g_orig_dev_updatetex ? g_orig_dev_updatetex(dev, src, dst) : E_FAIL;
    if (!g_in_d3dx_tex && SUCCEEDED(hr) && src && dst && g_orig_tex_lock && g_texvt_hooked) {
        TwoDEntry* e = twod_find(reinterpret_cast<IDirect3DTexture9*>(dst));
        if (e) {
            // hash what actually landed in the tracked bitmap (texture or surface source)
            D3DLOCKED_RECT lr{};
            IDirect3DTexture9* dt = reinterpret_cast<IDirect3DTexture9*>(dst);
            if (SUCCEEDED(g_orig_tex_lock(dt, 0, &lr, nullptr, D3DLOCK_READONLY))) {
                twod_process(dt, e, lr.pBits, lr.Pitch);
                if (g_orig_tex_unlock) g_orig_tex_unlock(dt, 0);
            }
        }
    }
    return hr;
}

// Load an HD override DDS (our pack format: uncompressed A8R8G8B8/R5G6B5/... or DXT1/3/5, level 0).
static IDirect3DTexture9* twod_load_hd(IDirect3DDevice9* dev, const std::string& path, unsigned* ow, unsigned* oh) {
    if (!g_orig_dev_createtex) return nullptr;
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return nullptr;
    fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
    if (n < 128) { fclose(f); return nullptr; }
    std::vector<unsigned char> d((size_t)n);
    const size_t got = fread(d.data(), 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n || memcmp(d.data(), "DDS ", 4) != 0) return nullptr;
    unsigned h = 0, w = 0, pfflags = 0, fourcc = 0, bits = 0, rm = 0, gm = 0, bm = 0, am = 0;
    memcpy(&h, d.data() + 12, 4); memcpy(&w, d.data() + 16, 4);
    memcpy(&pfflags, d.data() + 80, 4); memcpy(&fourcc, d.data() + 84, 4); memcpy(&bits, d.data() + 88, 4);
    memcpy(&rm, d.data() + 92, 4); memcpy(&gm, d.data() + 96, 4); memcpy(&bm, d.data() + 100, 4); memcpy(&am, d.data() + 104, 4);
    D3DFORMAT fmt = D3DFMT_UNKNOWN; unsigned rowbytes = 0, rows = h;
    if (pfflags & 0x4) {
        if (fourcc == 0x31545844) { fmt = D3DFMT_DXT1; rowbytes = ((w + 3) / 4) * 8; rows = (h + 3) / 4; }
        else if (fourcc == 0x33545844) { fmt = D3DFMT_DXT3; rowbytes = ((w + 3) / 4) * 16; rows = (h + 3) / 4; }
        else if (fourcc == 0x35545844) { fmt = D3DFMT_DXT5; rowbytes = ((w + 3) / 4) * 16; rows = (h + 3) / 4; }
    } else if ((pfflags & 0x40) && bits == 32) {
        if (rm == 0x00ff0000 && bm == 0x000000ff) { fmt = am ? D3DFMT_A8R8G8B8 : D3DFMT_X8R8G8B8; rowbytes = w * 4; }
        else if (rm == 0x000000ff && bm == 0x00ff0000) { fmt = am ? D3DFMT_A8B8G8R8 : D3DFMT_X8B8G8R8; rowbytes = w * 4; }
    } else if ((pfflags & 0x40) && bits == 16) {
        if (rm == 0xf800 && gm == 0x07e0) { fmt = D3DFMT_R5G6B5; rowbytes = w * 2; }
        else if (rm == 0x7c00 && gm == 0x03e0) { fmt = am ? D3DFMT_A1R5G5B5 : D3DFMT_X1R5G5B5; rowbytes = w * 2; }
        else if (rm == 0x0f00 && gm == 0x00f0) { fmt = D3DFMT_A4R4G4B4; rowbytes = w * 2; }
    }
    if (fmt == D3DFMT_UNKNOWN || w == 0 || h == 0 || w > 8192 || h > 8192) return nullptr;
    if ((size_t)128 + (size_t)rowbytes * rows > d.size()) return nullptr;
    IDirect3DTexture9* t = nullptr;
    const HRESULT hr = g_orig_dev_createtex(dev, w, h, 1, 0, fmt, D3DPOOL_MANAGED, &t, nullptr);
    if (FAILED(hr) || !t) return nullptr;
    D3DLOCKED_RECT lr{};
    if (FAILED(t->LockRect(0, &lr, nullptr, 0))) { t->Release(); return nullptr; }
    for (unsigned y = 0; y < rows; ++y) memcpy(static_cast<unsigned char*>(lr.pBits) + (size_t)y * lr.Pitch, d.data() + 128 + (size_t)y * rowbytes, rowbytes);
    t->UnlockRect(0);
    *ow = w; *oh = h;
    return t;
}

static int menu_dialog_index();  // defined in the pad-mirror block below

// State-gated 2D overrides (hook v0.9).
// The engine reuses one bitmap object for several pictures: the legal-plate
// object is repainted as the red "Checking for Ratatouille saved games" dialog,
// and the title-logo objects are reused for overlays in menus/world UI. An HD
// bitmap may therefore only be bound while the screen that owns it is up.
// Dialog indexes: 3 = LEGALTEXT, 4 = PRESSSTART, 5 = RAT_LOGO title plate,
// -1 = loading/boot screens. Everything else gets the original bitmap.
static bool twod_gate_allows(const char* hash, int dialog) {
    if (!strcmp(hash, "9eaa1a5ce6655ec7")) return dialog == 3 || dialog == 4;   // legal notice plate
    if (!strcmp(hash, "f1bf31a63d5bc82c")) return dialog == 4 || dialog == 5;   // title logo plate
    if (!strcmp(hash, "267b6b4fe4f81c2c")) return dialog == 4 || dialog == 5;   // title logo plate variant
    if (!strcmp(hash, "1eaa597811864692")) return dialog == -1;                 // loading-screen farm painting
    return true;                                                                // chef hat icon, gold frame
}
static int g_twod_gate_logs = 0, g_twod_gate_blocked = 0;
struct GateSeen { char hash[20]; int dialog; int allow; };
static GateSeen g_gate_seen[96];
static int g_gate_n = 0;
static void twod_gate_log(const char* hash, int dialog, bool allow) {
    for (int i = 0; i < g_gate_n; ++i)
        if (g_gate_seen[i].dialog == dialog && !strcmp(g_gate_seen[i].hash, hash)) {
            if (!allow) g_twod_gate_blocked++;
            return;
        }
    if (!allow) g_twod_gate_blocked++;
    if (g_gate_n < 96) {
        snprintf(g_gate_seen[g_gate_n].hash, sizeof(g_gate_seen[g_gate_n].hash), "%s", hash);
        g_gate_seen[g_gate_n].dialog = dialog; g_gate_seen[g_gate_n].allow = allow ? 1 : 0; g_gate_n++;
        if (g_twod_gate_logs < 80) { g_twod_gate_logs++; logf("info  tex2d.gate                 %s dialog=%d allow=%d", hash, dialog, allow ? 1 : 0); }
    }
}

static HRESULT WINAPI hk_settexture(IDirect3DDevice9* dev, DWORD stage, IDirect3DBaseTexture9* tex) {
    // HD text Path A: remember which stage carries a font page. Set the sampler
    // state here as well, in case the engine configured the sampler once at
    // startup (before any font page was bound) and never touches it again.
    const bool is_font = font_tex_known(tex);
    if (stage < 16) g_stage_font[stage] = is_font;
    if (is_font && g_orig_setsampler) {
        g_orig_setsampler(dev, stage, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        if (g_cfg.aniso) {
            g_orig_setsampler(dev, stage, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);
            g_orig_setsampler(dev, stage, D3DSAMP_MAGFILTER, D3DTEXF_ANISOTROPIC);
            g_orig_setsampler(dev, stage, D3DSAMP_MAXANISOTROPY, 16);
        }
        if (!g_font_sampler_logged) {
            g_font_sampler_logged = true;
            logf("ok    font.sampler                stage %lu -> trilinear%s (HD font page)", (unsigned long)stage,
                 g_cfg.aniso ? " + anisotropic" : "");
        }
    }
    if (tex && g_texvt_hooked) {
        TwoDEntry* e = twod_find(reinterpret_cast<IDirect3DTexture9*>(tex));
        if (e && e->hd_match && g_orig_tex_lock) {
            // Validate at bind time. The engine reuses 2D bitmap objects and may repaint
            // them through paths that are not hooked (surface -> UpdateTexture, StretchRect,
            // ...), so a cached match must never be trusted without checking the pixels.
            // Only bitmaps that currently match are re-hashed, so normal play costs nothing.
            D3DLOCKED_RECT lr{};
            IDirect3DTexture9* t9 = reinterpret_cast<IDirect3DTexture9*>(tex);
            HRESULT vlr = g_orig_tex_lock(t9, 0, &lr, nullptr, D3DLOCK_READONLY);
            if (SUCCEEDED(vlr)) {
                ++g_twod_vok;
                twod_process(t9, e, lr.pBits, lr.Pitch);
                if (g_orig_tex_unlock) g_orig_tex_unlock(t9, 0);
            } else if (g_twod_vfail < 20) {
                ++g_twod_vfail;
                logf("info  tex2d.vlock_fail           %s hr=0x%08lX -> keeping cached state", e->hd_hash, (unsigned long)vlr);
            }
        }
        if (e && e->hd_match) {
            const int dlg = menu_dialog_index();
            const bool allow = twod_gate_allows(e->hd_hash, dlg);
            twod_gate_log(e->hd_hash, dlg, allow);
            if (allow) {
                if (!e->hd_tex || e->hd_dev != dev) {
                    char path[MAX_PATH]{};
                    snprintf(path, sizeof(path), "%s\\%s.dds", g_hd2d_dir.c_str(), e->hd_hash);
                    unsigned ow = 0, oh = 0;
                    IDirect3DTexture9* nt = twod_load_hd(dev, path, &ow, &oh);
                    if (nt) {
                        e->hd_tex = nt; e->hd_dev = dev; e->hd_w = ow; e->hd_h = oh;
                        ++g_hd2d_hits;
                        if (g_hd2d_logs < 80) { g_hd2d_logs++; logf("info  tex2d.hd                   %s %ux%u -> %ux%u", e->hd_hash, e->w, e->h, ow, oh); }
                    } else if (g_hd2d_logs < 80) { g_hd2d_logs++; logf("FAIL  tex2d.hd                   %s could not load %s", e->hd_hash, path); }
                }
                if (e->hd_tex) {
                    tex = reinterpret_cast<IDirect3DBaseTexture9*>(e->hd_tex);
                    if (g_twod_bind_logs < 120) { g_twod_bind_logs++; logf("info  tex2d.bind                 %s id=%d %ux%u dialog=%d stage=%lu", e->hd_hash, e->id, e->w, e->h, dlg, (unsigned long)stage); }
                }
            }
        }
    }
    return g_orig_settexture ? g_orig_settexture(dev, stage, tex) : D3DERR_INVALIDCALL;
}

static void hook_device_vtable(IDirect3DDevice9* dev, const D3DPRESENT_PARAMETERS* pp) {
    if (!dev) return;
    void** vt = *reinterpret_cast<void***>(dev);
    if (pp) {
        logf("info  d3d9 device: %ux%u fmt=%u windowed=%d hwnd=%p swap=%u",
             pp->BackBufferWidth, pp->BackBufferHeight, (unsigned)pp->BackBufferFormat,
             pp->Windowed ? 1 : 0, pp->hDeviceWindow, (unsigned)pp->SwapEffect);
    }
    // Any (re)created device invalidates whatever surface we held: its
    // device may be gone, and a new device's size can equal the old one.
    release_edge_tmp();
    release_fps_overlay();
    if (vt == g_hooked_device_vt) return;
    // IDirect3DDevice9::SetSamplerState is vtable slot 69. Hooked when
    // anisotropic filtering or the HD texture pack is on (HD font pages need
    // trilinear mip filtering even with aniso=0).
    if (g_cfg.aniso || g_cfg.hd_textures) {
        DWORD so = 0;
        if (VirtualProtect(&vt[69], sizeof(void*), PAGE_READWRITE, &so)) {
            g_orig_setsampler = reinterpret_cast<SetSamplerStateFn>(vt[69]);
            vt[69] = reinterpret_cast<void*>(&hk_setsamplerstate);
            VirtualProtect(&vt[69], sizeof(void*), so, &so);
            FlushInstructionCache(GetCurrentProcess(), &vt[69], sizeof(void*));
            logf("ok    aniso.sampler hook              device vtable[69] -> %p (%s, orig %p)", &hk_setsamplerstate,
                 g_cfg.aniso ? "16x anisotropic + font trilinear" : "font trilinear", g_orig_setsampler);
        }
    }
    DWORD old = 0;
    if (VirtualProtect(&vt[42], sizeof(void*), PAGE_READWRITE, &old)) {
        g_orig_endscene = reinterpret_cast<EndSceneFn>(vt[42]);
        vt[42] = reinterpret_cast<void*>(&hk_endscene);
        VirtualProtect(&vt[42], sizeof(void*), old, &old);
        FlushInstructionCache(GetCurrentProcess(), &vt[42], sizeof(void*));
        g_device_hooked = true;
        g_hooked_device_vt = vt;
        logf("ok    endscene hook                     device vtable[42] -> %p (orig %p)", &hk_endscene, g_orig_endscene);
    }
    // IDirect3DDevice9::Reset is vtable slot 16 (same index as IDirect3D9::CreateDevice).
    if (VirtualProtect(&vt[16], sizeof(void*), PAGE_READWRITE, &old)) {
        if (vt[16] != reinterpret_cast<void*>(&hk_reset)) {
            g_orig_reset = reinterpret_cast<ResetFn>(vt[16]);
            vt[16] = reinterpret_cast<void*>(&hk_reset);
            VirtualProtect(&vt[16], sizeof(void*), old, &old);
            FlushInstructionCache(GetCurrentProcess(), &vt[16], sizeof(void*));
            logf("ok    d3d9 reset hook                   device vtable[16] -> %p (orig %p)", &hk_reset, g_orig_reset);
        } else {
            VirtualProtect(&vt[16], sizeof(void*), old, &old);
        }
    }
    // 2D runtime texture hook: CreateTexture (slot 23), UpdateTexture (slot 31) and
    // SetTexture (slot 65, substitutes the HD override for matched 2D bitmaps).
    if (VirtualProtect(&vt[23], sizeof(void*), PAGE_READWRITE, &old)) {
        if (vt[23] != reinterpret_cast<void*>(&hk_dev_createtexture)) {
            g_orig_dev_createtex = reinterpret_cast<DevCreateTextureFn>(vt[23]);
            vt[23] = reinterpret_cast<void*>(&hk_dev_createtexture);
            VirtualProtect(&vt[23], sizeof(void*), old, &old);
            FlushInstructionCache(GetCurrentProcess(), &vt[23], sizeof(void*));
            logf("ok    tex2d create hook              device vtable[23] -> %p (orig %p)", &hk_dev_createtexture, g_orig_dev_createtex);
        } else {
            VirtualProtect(&vt[23], sizeof(void*), old, &old);
        }
    }
    if (VirtualProtect(&vt[31], sizeof(void*), PAGE_READWRITE, &old)) {
        if (vt[31] != reinterpret_cast<void*>(&hk_dev_updatetexture)) {
            g_orig_dev_updatetex = reinterpret_cast<DevUpdateTextureFn>(vt[31]);
            vt[31] = reinterpret_cast<void*>(&hk_dev_updatetexture);
            VirtualProtect(&vt[31], sizeof(void*), old, &old);
            FlushInstructionCache(GetCurrentProcess(), &vt[31], sizeof(void*));
            logf("ok    tex2d update hook              device vtable[31] -> %p (orig %p)", &hk_dev_updatetexture, g_orig_dev_updatetex);
        } else {
            VirtualProtect(&vt[31], sizeof(void*), old, &old);
        }
    }
    if (VirtualProtect(&vt[65], sizeof(void*), PAGE_READWRITE, &old)) {
        if (vt[65] != reinterpret_cast<void*>(&hk_settexture)) {
            g_orig_settexture = reinterpret_cast<DevSetTextureFn>(vt[65]);
            vt[65] = reinterpret_cast<void*>(&hk_settexture);
            VirtualProtect(&vt[65], sizeof(void*), old, &old);
            FlushInstructionCache(GetCurrentProcess(), &vt[65], sizeof(void*));
            logf("ok    tex2d settexture hook          device vtable[65] -> %p (orig %p)", &hk_settexture, g_orig_settexture);
        } else {
            VirtualProtect(&vt[65], sizeof(void*), old, &old);
        }
    }
    if (g_target_fps > 0.0) logf("ok    fps.limit=%.0f (EndScene limiter active on game device)", g_target_fps);
}

static HRESULT WINAPI hk_createdevice(IDirect3D9* self, UINT adapter, D3DDEVTYPE type, HWND hwnd, DWORD flags,
                                      D3DPRESENT_PARAMETERS* pp, IDirect3DDevice9** dev) {
    apply_present_interval(pp, "create");
    HRESULT hr = g_orig_createdevice(self, adapter, type, hwnd, flags, pp, dev);
    logf("info  CreateDevice hr=0x%08lX adapter=%u type=%u hwnd=%p", static_cast<unsigned long>(hr), adapter, (unsigned)type, hwnd);
    if (SUCCEEDED(hr) && dev && *dev) {
        if (hwnd) g_game_hwnd = hwnd;
        hook_device_vtable(*dev, pp);
        g_game_hook_ok = g_device_hooked;
    }
    return hr;
}

static IDirect3D9* WINAPI hk_d3dcreate9(UINT sdk) {
    IDirect3D9* d3d = g_orig_d3dcreate9(sdk);
    if (d3d) {
        void** vt = *reinterpret_cast<void***>(d3d);
        DWORD old = 0;
        // IDirect3D9::CreateDevice is vtable slot 16 (slots 9..13 are the
        // CheckDevice* query methods, 14 GetDeviceCaps, 15 GetAdapterMonitor).
        if (VirtualProtect(&vt[16], sizeof(void*), PAGE_READWRITE, &old)) {
            g_orig_createdevice = reinterpret_cast<CreateDeviceFn>(vt[16]);
            vt[16] = reinterpret_cast<void*>(&hk_createdevice);
            VirtualProtect(&vt[16], sizeof(void*), old, &old);
            FlushInstructionCache(GetCurrentProcess(), &vt[16], sizeof(void*));
            logf("ok    d3d9 create hook                 IDirect3D9::CreateDevice vtable[16] -> %p (orig %p)", &hk_createdevice, g_orig_createdevice);
        }
    }
    return d3d;
}

static bool install_d3d_hooks() {
    // Retail IAT slot RVA 0x3083B4. Resolved through the PE import table so a
    // rebuilt or shifted overlay.exe still finds Direct3DCreate9.
    void** iat = rm_find_iat_mem(g_base, "d3d9.dll", "Direct3DCreate9");
    if (!iat) {
        logf("FAIL  d3d9 import hook                 Direct3DCreate9 not found in import table");
        return false;
    }
    void* cur = *iat;
    logf("info  Direct3DCreate9 IAT slot            %p -> %p", iat, cur);
    DWORD old = 0;
    if (!VirtualProtect(iat, sizeof(void*), PAGE_READWRITE, &old)) {
        logf("FAIL  d3d9 import hook: VirtualProtect failed");
        return false;
    }
    g_orig_d3dcreate9 = reinterpret_cast<D3DCreate9Fn>(cur);
    *iat = reinterpret_cast<void*>(&hk_d3dcreate9);
    VirtualProtect(iat, sizeof(void*), old, &old);
    FlushInstructionCache(GetCurrentProcess(), iat, sizeof(void*));
    logf("ok    d3d9 import hook                 Direct3DCreate9 -> %p (orig %p)", &hk_d3dcreate9, g_orig_d3dcreate9);
    return true;
}

// ---------------------------------------------------------------------------
// Texture pipeline: the engine loads every texture through
// D3DXCreateTextureFromFileInMemoryEx (single call site 0x676127, IAT slot
// 0x7083C4) with a DDS image in memory. Hooking that import gives us
//   * extraction: REMYMASTER_TEXDUMP=<dir> writes each distinct source DDS to
//     <dir>\<hash>.dds (hash = FNV-1a 64 of the original bytes);
//   * HD override: REMYMASTER_TEXDIR=<dir> substitutes <dir>\<hash>.dds (any
//     resolution / format D3DX understands) for the original image.
// ---------------------------------------------------------------------------
typedef HRESULT (WINAPI* D3DXCreateTexFromMemExFn)(IDirect3DDevice9*, LPCVOID, UINT, UINT, UINT, UINT, DWORD,
                                                   D3DFORMAT, D3DPOOL, DWORD, DWORD, D3DCOLOR, void*, void*, IDirect3DTexture9**);
static D3DXCreateTexFromMemExFn g_orig_d3dx_tex = nullptr;
static std::string g_texdump_dir, g_texdir;
static int g_tex_calls = 0, g_tex_logs = 0, g_tex_override_hits = 0;

static unsigned long long fnv1a64(const void* data, size_t len) {
    const unsigned char* p = static_cast<const unsigned char*>(data);
    unsigned long long h = 1469598103934665603ULL;
    for (size_t i = 0; i < len; ++i) { h ^= p[i]; h *= 1099511628211ULL; }
    return h;
}

static bool read_whole_file(const std::string& path, void** out, size_t* out_len) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); return false; }
    void* buf = malloc((size_t)n);
    if (!buf) { fclose(f); return false; }
    const size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n) { free(buf); return false; }
    *out = buf; *out_len = got;
    return true;
}

static bool gamepad_connected();

static HRESULT WINAPI hk_d3dx_tex_from_mem_ex(IDirect3DDevice9* dev, LPCVOID src, UINT src_size, UINT width, UINT height,
                                              UINT mips, DWORD usage, D3DFORMAT fmt, D3DPOOL pool, DWORD filter, DWORD mipfilter,
                                              D3DCOLOR colorkey, void* info, void* palette, IDirect3DTexture9** out_tex) {
    void* hd = nullptr;
    size_t hd_len = 0;
    bool font_hd = false;
    char font_hash[20] = {};
    if (src && src_size >= 4) {
        const unsigned long long h = fnv1a64(src, src_size);
        char hash[20];
        snprintf(hash, sizeof(hash), "%016llx", h);
        const bool dds = (memcmp(src, "DDS ", 4) == 0);
        if (g_tex_logs < 400) {
            g_tex_logs++;
            if (dds && src_size >= 128) {
                const unsigned char* b = static_cast<const unsigned char*>(src);
                unsigned dw = 0, dh = 0, dm = 0, fourcc = 0, bits = 0;
                memcpy(&dh, b + 12, 4); memcpy(&dw, b + 16, 4); memcpy(&dm, b + 28, 4);
                memcpy(&fourcc, b + 84, 4); memcpy(&bits, b + 88, 4);
                char fcc[5] = {(char)(fourcc & 0xff), (char)((fourcc >> 8) & 0xff), (char)((fourcc >> 16) & 0xff), (char)((fourcc >> 24) & 0xff), 0};
                logf("info  tex.load                     %s %ux%u mips=%u fmt=%s bits=%u size=%u", hash, dw, dh, dm, fcc[0] ? fcc : "rgb", bits, src_size);
            } else {
                logf("info  tex.load                     %s size=%u (not DDS: %02X %02X %02X %02X)", hash, src_size,
                     static_cast<const unsigned char*>(src)[0], static_cast<const unsigned char*>(src)[1],
                     static_cast<const unsigned char*>(src)[2], static_cast<const unsigned char*>(src)[3]);
            }
        }
        if (!g_texdump_dir.empty()) {
            char path[MAX_PATH]{};
            snprintf(path, sizeof(path), "%s\\%s.dds", g_texdump_dir.c_str(), hash);
            if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) {
                FILE* f = fopen(path, "wb");
                if (f) { fwrite(src, 1, src_size, f); fclose(f); }
            }
        }
        if (!g_texdir.empty()) {
            char path[MAX_PATH]{};
            snprintf(path, sizeof(path), "%s\\%s.dds", g_texdir.c_str(), hash);
            if (read_whole_file(path, &hd, &hd_len)) {
                g_tex_override_hits++;
                const bool is_font = font_tex_hash(hash);
                // 5c33 page = second codepage + the four arrow-prompt glyphs.
                // When an XInput pad is connected, load the gamepad variant
                // (same page, A/B/X/Y badges in the four arrow cells) if it
                // exists next to the normal page: <texdir>\<hash>.pad.dds.
                bool font_pad = false;
                if (is_font && !strcmp(hash, "5c33c32cec50b832") && gamepad_connected()) {
                    char padpath[MAX_PATH]{};
                    snprintf(padpath, sizeof(padpath), "%s\\%s.pad.dds", g_texdir.c_str(), hash);
                    void* hd2 = nullptr; size_t hd2_len = 0;
                    if (read_whole_file(padpath, &hd2, &hd2_len)) {
                        free(hd); hd = hd2; hd_len = hd2_len;
                        font_pad = true;
                        logf("info  font.hd                    %s gamepad detected -> pad variant (%u bytes)", hash, (unsigned)hd2_len);
                    }
                }
                if (is_font && hd_len >= 128 && memcmp(hd, "DDS ", 4) == 0) {
                    // HD text Path A: the engine asks D3DX for one mip level
                    // (MipLevels=1 at the 0x676127 call site). Ask for the
                    // complete chain instead so the HD atlas keeps its mips and
                    // the sampler hook can filter through them.
                    if (mips != 0) {
                        logf("info  font.hd                    %s engine requested mips=%u -> full chain", hash, mips);
                        mips = 0; // D3DX_DEFAULT: complete mip chain
                    }
                    font_hd = true;
                    snprintf(font_hash, sizeof(font_hash), "%s", hash);
                }
                if (g_tex_override_hits <= 60 || is_font)
                    logf("info  tex.hd                     %s -> %u bytes (was %u)%s", hash, (unsigned)hd_len, src_size,
                         is_font ? (font_pad ? " [font page pad]" : " [font page]") : "");
                src = hd; src_size = (UINT)hd_len;
            }
        }
    }
    g_tex_calls++;
    g_in_d3dx_tex = true;
    const HRESULT hr = g_orig_d3dx_tex(dev, src, src_size, width, height, mips, usage, fmt, pool, filter, mipfilter, colorkey, info, palette, out_tex);
    g_in_d3dx_tex = false;
    if (hd) free(hd);
    if (FAILED(hr) && g_tex_logs < 400) logf("FAIL  tex.load                     hr=0x%08lX", (unsigned long)hr);
    if (SUCCEEDED(hr) && font_hd && out_tex && *out_tex) {
        IDirect3DTexture9* ft = *out_tex;
        if (g_font_tex_n < kFontMax) {
            g_font_tex[g_font_tex_n++] = reinterpret_cast<IDirect3DBaseTexture9*>(ft);
            D3DSURFACE_DESC sd{};
            if (SUCCEEDED(ft->GetLevelDesc(0, &sd)))
                logf("ok    font.hd                    %s %ux%u fmt=%u levels=%lu (uncompressed atlas, Path A)", font_hash,
                     sd.Width, sd.Height, (unsigned)sd.Format, (unsigned long)ft->GetLevelCount());
            else
                logf("ok    font.hd                    %s levels=%lu (Path A)", font_hash, (unsigned long)ft->GetLevelCount());
        }
    } else if (FAILED(hr) && font_hd) {
        logf("FAIL  font.hd                    %s could not load HD font page hr=0x%08lX", font_hash, (unsigned long)hr);
    }
    return hr;
}

static bool install_texture_hook() {
    // Retail IAT slot RVA 0x3083C4; looked up by name (any d3dx9_*.dll).
    void** iat = rm_find_iat_mem(g_base, nullptr, "D3DXCreateTextureFromFileInMemoryEx");
    if (!iat) {
        logf("note  tex import hook                  D3DXCreateTextureFromFileInMemoryEx not found - HD textures off");
        return false;
    }
    DWORD old = 0;
    if (!VirtualProtect(iat, sizeof(void*), PAGE_READWRITE, &old)) return false;
    g_orig_d3dx_tex = reinterpret_cast<D3DXCreateTexFromMemExFn>(*iat);
    *iat = reinterpret_cast<void*>(&hk_d3dx_tex_from_mem_ex);
    VirtualProtect(iat, sizeof(void*), old, &old);
    FlushInstructionCache(GetCurrentProcess(), iat, sizeof(void*));
    logf("ok    tex import hook                  D3DXCreateTextureFromFileInMemoryEx -> %p (orig %p)", &hk_d3dx_tex_from_mem_ex, g_orig_d3dx_tex);
    return true;
}

// ---------------------------------------------------------------------------
// DirectInput instrumentation
// The game's input manager calls Poll + Acquire + GetDeviceState on its
// keyboard and mouse every frame, but only reads them when
// GetForegroundWindow() == its own main window (global 0x7DF95C). This hook
// logs what DirectInput actually returns so dead keyboard/mouse input can be
// diagnosed on real hardware (wireless mice, controllers connected, ...).
// ---------------------------------------------------------------------------
typedef HRESULT (WINAPI* DInput8CreateFn)(HINSTANCE, DWORD, const void*, void**, void*);
typedef HRESULT (WINAPI* DICreateDeviceFn)(void* self, const void* rguid, void** out, void* outer);
typedef HRESULT (WINAPI* DIAcquireFn)(void* self);
typedef HRESULT (WINAPI* DIGetDeviceStateFn)(void* self, DWORD cb, void* data);
typedef HRESULT (WINAPI* DISetCoopFn)(void* self, HWND hwnd, DWORD flags);
typedef HRESULT (WINAPI* DIPollFn)(void* self);

static DInput8CreateFn g_orig_dinput8create = nullptr;
static DICreateDeviceFn g_orig_dicreatedevice = nullptr;

struct DiVt { void** vt; DIAcquireFn acq; DIGetDeviceStateFn gs; DISetCoopFn coop; DIPollFn poll; };
static DiVt g_di_vts[8];
static int g_di_nvt = 0;

struct DiDev {
    void* dev; void** vt; int kind; // 0 keyboard, 1 mouse, 2 other
    int acq_ok, acq_fail, gs_ok, gs_fail;
    HRESULT last_acq, last_gs;
    bool logged;
    DWORD last_mask;      // keyboard: DIKs 0..31 down
    BYTE last_mouse[8];   // mouse: buttons + first deltas
    int key_logs;
    int confirm_down;     // keyboard: Enter/NumpadEnter/Space held (edge detect)
};
static DiDev g_di_devs[12];
static int g_di_ndev = 0;

static const char* di_kind_name(int k) { return k == 0 ? "keyboard" : k == 1 ? "mouse" : "other"; }
static int di_kind_from_guid(const void* g) {
    const unsigned char* b = static_cast<const unsigned char*>(g);
    if (!b) return 2;
    const DWORD d1 = (DWORD)b[0] | ((DWORD)b[1] << 8) | ((DWORD)b[2] << 16) | ((DWORD)b[3] << 24);
    if (d1 == 0x6F1D2B61) return 0; // GUID_SysKeyboard
    if (d1 == 0x6F1D2B60) return 1; // GUID_SysMouse
    return 2;
}
static DiDev* di_find(void* self) {
    for (int i = 0; i < g_di_ndev; ++i) if (g_di_devs[i].dev == self) return &g_di_devs[i];
    return nullptr;
}
static DiVt* di_vt_for(void** vt) {
    for (int i = 0; i < g_di_nvt; ++i) if (g_di_vts[i].vt == vt) return &g_di_vts[i];
    return nullptr;
}

static HRESULT WINAPI hk_di_acquire(void* self) {
    DiDev* d = di_find(self);
    if (!d) return E_FAIL;
    DiVt* v = di_vt_for(d->vt);
    const HRESULT hr = v ? v->acq(self) : E_FAIL;
    if (SUCCEEDED(hr)) d->acq_ok++; else d->acq_fail++;
    if (hr != d->last_acq) {
        d->last_acq = hr;
        logf("info  dinput %-8s Acquire hr=0x%08lX", di_kind_name(d->kind), (unsigned long)hr);
    }
    return hr;
}

static DWORD g_hook_start_tick = 0;
static volatile LONG g_pad_a_down = 0; // XInput A held (mirrored to DIK_RETURN on the title plate only)
// Pad A -> synthetic left-button press while the OS cursor is hidden. The
// startup title plate waits for a mouse click whenever it shows "Press the
// MOUSE button to begin" (cursor hidden, no menu cursor on screen); when the
// cursor is visible (profile keyboard, book, in-game menus) A stays Enter only.
static volatile LONG g_pad_click_phase = 0;

// Title-plate detection. The menu manager (global [0x7caf54] = VA 0x7CAF54)
// keeps the index of the active dialog at +0x1418; the dialog table at
// +0x12E0 is indexed by the resource ids built at startup (0x6FF070). Pad A
// only mirrors Enter / a left click while a boot-only dialog is active:
//   index 4  = PRESSSTART   ("Press the MOUSE button to begin" title plate)
//   index 3  = LEGALTEXT    (legal notice shown during boot)
//   index 66 = SPLASHSCREEN (promo splash card)
// Every other screen keeps the game's native pad mapping: A = MENU_VALID in
// menus and A = JUMP in gameplay. Without this gate the Enter keystroke that
// starts the title plate also opens the pause menu when A is pressed in game.
static int menu_dialog_index() {
    void* mgr = *reinterpret_cast<void**>(g_base + 0x3caf54);
    if (!mgr || reinterpret_cast<uintptr_t>(mgr) < 0x10000) return -1;
    return *reinterpret_cast<int*>(static_cast<char*>(mgr) + 0x1418);
}
static int g_test_title_a = 0;
static bool title_confirm_allowed() {
    const int idx = menu_dialog_index();
    return idx == 4 || idx == 3 || idx == 66 || (g_test_title_a && idx == 5);
}

// In-game TUTORIAL popup ("Info" / "Valid button Continue", dialog index 46).
// It is the only modal shown while playing that draws no cursor, and its lone
// HELP button is the generic pad VALID action: Rat\Input\input.PC binds
// MENU_VALID to A with NO keyboard key ("InputDefAdd MENU_VALID A NULL"), so a
// keyboard/mouse player got stuck on it. While that dialog is up, a fresh
// Enter (DIK 0x1C / numpad 0x9C) or Space (0x39) on the DirectInput keyboard,
// or a left click, arms a real XInput A pulse (see hk_xinput_getstate); the
// game's own pad path then closes the popup exactly like a controller does.
static const int DIALOG_TUTORIAL = 46;
static volatile LONG g_kb_confirm_pending = 0;
static volatile LONG g_pad_synth_until = 0;
static DWORD g_synth_logs = 0;

static HRESULT WINAPI hk_di_getstate(void* self, DWORD cb, void* data) {
    DiDev* d = di_find(self);
    if (!d) return E_FAIL;
    DiVt* v = di_vt_for(d->vt);
    const HRESULT hr = v ? v->gs(self, cb, data) : E_FAIL;
    if (SUCCEEDED(hr)) d->gs_ok++; else d->gs_fail++;
    if (hr != d->last_gs || (d->gs_ok + d->gs_fail) <= 3) {
        d->last_gs = hr;
        logf("info  dinput %-8s GetDeviceState hr=0x%08lX cb=%lu caller=%p", di_kind_name(d->kind), (unsigned long)hr, (unsigned long)cb, _ReturnAddress());
    }
    if (SUCCEEDED(hr) && data) {
        BYTE* b = static_cast<BYTE*>(data);
        // Gamepad A -> keyboard Enter (DIK_RETURN = 0x1C) only while the boot
        // title plate / legal / splash dialog is active (see title_confirm_allowed).
        if (d->kind == 0 && cb >= 0x100 && g_pad_a_down && title_confirm_allowed()) b[0x1c] |= 0x80;
        // Keyboard confirm (Enter / numpad Enter / Space) on the in-game
        // TUTORIAL popup: edge-detect and let the XInput hook pulse pad A.
        if (d->kind == 0 && cb >= 0x100) {
            const bool confirm = (b[0x1c] & 0x80) || (b[0x9c] & 0x80) || (b[0x39] & 0x80);
            if (confirm && !d->confirm_down && menu_dialog_index() == DIALOG_TUTORIAL)
                g_kb_confirm_pending = 1;
            d->confirm_down = confirm ? 1 : 0;
        }
        if (d->kind == 1 && cb >= 12 && g_pad_click_phase > 0) {
            if (g_pad_click_phase > 3) b[8] |= 0x80; // DIMOUSE_LBUTTON
            g_pad_click_phase = g_pad_click_phase - 1;
        }
        if (d->kind == 0 && cb >= 32) {
            DWORD mask = 0;
            for (int i = 0; i < 32; ++i) if (b[i] & 0x80) mask |= (1u << i);
            if (mask != d->last_mask) {
                d->last_mask = mask;
                if (d->key_logs < 24) {
                    char tmp[160]{}; size_t off = 0;
                    for (int i = 0; i < 32 && off + 8 < sizeof(tmp); ++i)
                        if (mask & (1u << i)) off += (size_t)snprintf(tmp + off, sizeof(tmp) - off, "%s%02X", off ? "," : "", i);
                    logf("info  dinput keyboard down=[%s] (buffer changed)", tmp);
                    d->key_logs++;
                }
            }
        } else if (d->kind == 1 && cb >= 8) {
            BYTE m[8]; memcpy(m, b, 8);
            if (memcmp(m, d->last_mouse, 8) != 0) {
                const bool any = (m[0] | m[1] | m[2] | m[3] | m[4] | m[5] | m[6] | m[7]) != 0;
                if (any && d->key_logs < 24) {
                    logf("info  dinput mouse changed              bytes=%02X %02X %02X %02X %02X %02X %02X %02X", m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7]);
                    d->key_logs++;
                }
                memcpy(d->last_mouse, m, 8);
            }
        }
    }
    return hr;
}

// Virtual Update() of the game's input manager: vtable slot at VA 0x731590
// (RVA 0x331590) -> function VA 0x6705B0. Hooked only to count/trace calls.
typedef BYTE (__fastcall* InputUpdateFn)(void* self, void* edx, float dt);
static InputUpdateFn g_orig_input_update = nullptr;
static DWORD g_iu_t0 = 0;
static int g_iu_count = 0, g_iu_logs = 0;
static void* g_iu_caller = nullptr;

static BYTE __fastcall hk_input_update(void* self, void* edx, float dt) {
    void* caller = _ReturnAddress();
    const BYTE ret = g_orig_input_update(self, edx, dt);
    g_iu_caller = caller;
    g_iu_count++;
    const DWORD now = GetTickCount();
    if (g_iu_t0 == 0) g_iu_t0 = now;
    if (now - g_iu_t0 >= 2000 && g_iu_logs < 8) {
        const DWORD map_count = (*reinterpret_cast<DWORD*>(static_cast<char*>(self) + 4)) >> 14;
        const DWORD dev_count = (*reinterpret_cast<DWORD*>(static_cast<char*>(self) + 0x6c)) >> 14;
        logf("info  inputmgr.update                %d calls/2s, ret=%u caller=%p map_count=%lu dev_count=%lu",
             g_iu_count, (unsigned)ret, caller, (unsigned long)map_count, (unsigned long)dev_count);
        g_iu_logs++;
        g_iu_t0 = now;
        g_iu_count = 0;
    }
    return ret;
}

// The input manager keeps 0x60 action values per player as floats at
// player+0x0C+action*8. With an XInput pad connected, the pad pass (0x6703F0)
// fills them from the pad, then the DirectInput pass (0x66FD90 per action)
// recomputes them from keyboard/mouse - overwriting every pad value. Now that
// the DirectInput pass always runs, we restore the pad values by max()ing them
// with the keyboard result: both devices stay live at the same time.
typedef void (__fastcall* ActionEvalFn)(void* self, void* edx, int player_idx, void* player, int action);
static ActionEvalFn g_orig_action_eval = nullptr;
static volatile LONG g_pad_last_ok_tick = 0;
static float g_pad_max_val = 0.0f;
static DWORD g_pad_val_logs = 0;

// Action indices from Rat\Input\input.PC (order of InputDefAdd lines):
// 0 LEFT, 1 RIGHT, 2 UP, 3 DOWN, 4 CAMERA_LEFT, 5 CAMERA_RIGHT, 6 CAMERA_UP,
// 7 CAMERA_DOWN. The pad pass (0x6703F0) stores its values in these slots.
static float* action_slot(void* player, int action) {
    if (!player || action < 0 || action >= 0x60) return nullptr;
    return reinterpret_cast<float*>(static_cast<char*>(player) + 0xc + action * 8);
}

static DWORD g_pad_cam_logs = 0;
static float g_pad_cam_max = 0.0f;

// Raw pad camera slots (actions 4..7) snapshotted when action 4 is evaluated,
// before any of them is overwritten for this frame. Needed because swapping
// CAMERA_LEFT/RIGHT writes into the sibling slot; action 5 must still read the
// untouched pad values from the start of the pass.
static void* g_pad_cam_snap_player = nullptr;
static DWORD g_pad_cam_snap_tick = 0;
static float g_pad_cam_raw[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

static void __fastcall action_eval_c(void* self, void* edx, int player_idx, void* player, int action) {
    const bool valid = (action >= 0 && action < 0x60);
    float* slot = valid ? action_slot(player, action) : nullptr;
    // Stock pad camera: horizontal turns the wrong way (stick left = camera
    // right) and the analog rate is very slow even at full tilt (the raw
    // XInput value is already clamped at 32767, so scaling the stick alone
    // cannot exceed stock full-tilt speed). Swap CAMERA_LEFT/CAMERA_RIGHT and
    // scale the camera action values here instead. Values are read before
    // g_orig_action_eval runs (the DirectInput pass overwrites the slot).
    const bool cam_action = valid && action >= 4 && action <= 7;
    const DWORD now = GetTickCount();
    if (valid && action == 4) {
        for (int i = 0; i < 4; ++i) {
            float* s = action_slot(player, 4 + i);
            g_pad_cam_raw[i] = s ? *s : 0.0f;
        }
        g_pad_cam_snap_player = player;
        g_pad_cam_snap_tick = now;
    }
    int src_action = action;
    if (valid && g_cfg.pad_cam_invert_x) {
        if (action == 4) src_action = 5;
        else if (action == 5) src_action = 4;
    }
    float pad_val = 0.0f;
    if (cam_action) {
        if (g_pad_cam_snap_player == player && (now - g_pad_cam_snap_tick) < 50) {
            pad_val = g_pad_cam_raw[src_action - 4];
        } else {
            float* s = action_slot(player, src_action);
            pad_val = s ? *s : 0.0f;
        }
    } else if (valid) {
        pad_val = slot ? *slot : 0.0f;
    }
    g_orig_action_eval(self, edx, player_idx, player, action);
    if (valid && g_pad_last_ok_tick) {
        if ((now - static_cast<DWORD>(g_pad_last_ok_tick)) < 500) {
            if (cam_action) {
                if (pad_val > 0.01f) {
                    float v = pad_val * (g_cfg.pad_cam_speed > 0.1f ? g_cfg.pad_cam_speed : 1.0f);
                    if (v > *slot) {
                        if (g_pad_cam_logs < 20 || (g_pad_cam_logs % 900) == 0) {
                            g_pad_cam_logs++;
                            logf("info  pad.cam                      player=%d action=%d src=%d pad=%.3f kb=%.3f -> %.3f",
                                 player_idx, action, src_action, pad_val, *slot, v);
                        }
                        *slot = v;
                        if (pad_val > g_pad_cam_max + 0.05f) g_pad_cam_max = pad_val;
                    }
                }
            } else if (pad_val > *slot) {
                if (pad_val > 0.01f) {
                    if (pad_val > g_pad_max_val + 0.05f && g_pad_val_logs < 24) {
                        g_pad_max_val = pad_val;
                        g_pad_val_logs++;
                        logf("info  pad.action                    player=%d action=%d pad=%.3f kb=%.3f (kept pad)", player_idx, action, pad_val, *slot);
                    }
                }
                *slot = pad_val;
            }
        }
    }
}

typedef DWORD (WINAPI* XInputGetStateFn)(DWORD idx, void* state);
static XInputGetStateFn g_orig_xinput_getstate = nullptr;
static DWORD g_x_last_btn = 0xFFFFFFFF;

// Slot-0 pad present right now? Calls the original XInputGetState directly
// (or the already-imported xinput DLL if our IAT hook is not installed yet).
static bool gamepad_connected() {
    struct { DWORD pkt; BYTE pad[16]; } st{};
    if (g_orig_xinput_getstate) return g_orig_xinput_getstate(0, &st) == 0;
    static XInputGetStateFn dyn = nullptr;
    if (!dyn) {
        const char* dlls[] = { "xinput1_3.dll", "xinput1_4.dll", "xinput9_1_0.dll" };
        for (const char* d : dlls) {
            HMODULE m = GetModuleHandleA(d);
            if (m) {
                FARPROC f = GetProcAddress(m, reinterpret_cast<LPCSTR>(2));
                if (f) { dyn = reinterpret_cast<XInputGetStateFn>(f); break; }
            }
        }
    }
    if (dyn) return dyn(0, &st) == 0;
    const DWORD now = GetTickCount();
    return g_pad_last_ok_tick && (now - static_cast<DWORD>(g_pad_last_ok_tick)) < 5000;
}
static DWORD g_x_logs = 0;

static int g_sim_pad_a = 0; // debug only: REMYMASTER_PAD_SIM=1 pulses virtual pad A
static bool g_pad_a_sent = false;
static volatile DWORD g_pad_mouse_up_tick = 0;

// Synthesise a genuine Enter key stroke (scan code 0x1C) through SendInput.
// Merely OR-ing DIK_RETURN into the DirectInput buffer is not enough for the
// title screen: it follows the real keyboard path (window key messages /
// async key state), so pad A reproduces a real Enter press instead.
static void send_enter_key(bool down) {
    INPUT in{};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = 0;
    in.ki.wScan = 0x1C;
    in.ki.dwFlags = static_cast<DWORD>(KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP));
    SendInput(1, &in, sizeof(INPUT));
}

static DWORD WINAPI hk_xinput_getstate(DWORD idx, void* state) {
    DWORD hr = g_orig_xinput_getstate(idx, state);
    if (g_pad_mouse_up_tick && static_cast<LONG>(GetTickCount() - g_pad_mouse_up_tick) >= 0) {
        g_pad_mouse_up_tick = 0;
        INPUT mi{};
        mi.type = INPUT_MOUSE;
        mi.mi.dwFlags = MOUSEEVENTF_LEFTUP;
        SendInput(1, &mi, sizeof(INPUT));
    }
    if (idx != 0 || !state) return hr;

    static int last_dialog_idx = -2;
    static bool lb_prev = false;
    const int dialog_idx = menu_dialog_index();
    const bool synth_fg = (g_game_hwnd != nullptr && GetForegroundWindow() == g_game_hwnd);

    // TUTORIAL popup ("Info ... Valid button Continue"): its VALID action only
    // exists on the pad map, so Enter / numpad Enter / Space / left click is
    // turned into a real XInput A pulse for the game to consume through its
    // native pad path. Edge-triggered (armed in hk_di_getstate for keys, tracked
    // here for the mouse), only while the dialog is up and the game is
    // foreground; the pulse ends the moment the dialog leaves 46 so A can never
    // leak into gameplay as a jump.
    if (dialog_idx == DIALOG_TUTORIAL && synth_fg) {
        const DWORD now_t = GetTickCount();
        const bool lb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        const bool lb_edge = lb && !lb_prev;
        lb_prev = lb;
        if (g_kb_confirm_pending || lb_edge) {
            const int kb_armed = (int)g_kb_confirm_pending;
            g_kb_confirm_pending = 0;
            g_pad_synth_until = static_cast<LONG>(now_t + 130);
            if (g_synth_logs < 12) {
                g_synth_logs++;
                logf("info  pad.synth tutorial             kb_confirm=%d click=%d -> A pulse", kb_armed, lb_edge ? 1 : 0);
            }
        }
    } else {
        lb_prev = false;
        g_kb_confirm_pending = 0;
        g_pad_synth_until = 0;
    }
    const bool pulse = dialog_idx == DIALOG_TUTORIAL && synth_fg &&
        static_cast<LONG>(g_pad_synth_until - static_cast<LONG>(GetTickCount())) > 0;

    if (hr != 0) {
        // No controller connected. Normally pass the error through, but while a
        // keyboard/mouse confirm pulse is armed on the TUTORIAL popup present a
        // minimal connected pad frame so the game's pad-only VALID action fires.
        if (!pulse) {
            g_x_last_btn = 0xFFFFFFFF;
            return hr;
        }
        memset(state, 0, 16);
        static DWORD pkt = 0;
        *reinterpret_cast<DWORD*>(state) = ++pkt;
        *reinterpret_cast<WORD*>(static_cast<char*>(state) + 4) = 0x1000;
        g_pad_last_ok_tick = static_cast<LONG>(GetTickCount());
        if (g_x_last_btn != 0x1000 && g_x_logs < 32) {
            g_x_last_btn = 0x1000;
            g_x_logs++;
            logf("info  xinput slot0                    buttons=0x1000 (virtual, no pad)");
        }
        return 0;
    }

    g_pad_last_ok_tick = static_cast<LONG>(GetTickCount());
    WORD btn = *reinterpret_cast<WORD*>(static_cast<char*>(state) + 4);
    // Gamepad right thumbstick drives the camera; the engine's camera
    // speed for the stick is fixed low and ignores the sensitivity slider,
    // so raise it by pad_cam_speed (right stick = camera only, safe to scale).
    if (g_cfg.pad_cam_speed > 1.001f) {
        // Only a pre-shape here: the raw axis clamps at 32767, so the real
        // speed boost happens on the camera action values in action_eval_c.
        // sqrt keeps small deflections controllable (total mid-stick gain is
        // sqrt(speed) * speed, full tilt is speed x stock).
        const float pre = (float)sqrt((double)g_cfg.pad_cam_speed);
        short* rxx = reinterpret_cast<short*>(static_cast<char*>(state) + 12);
        short* ryy = reinterpret_cast<short*>(static_cast<char*>(state) + 14);
        int x = (int)((float)(*rxx) * pre);
        int y = (int)((float)(*ryy) * pre);
        if (x > 32767) x = 32767; else if (x < -32768) x = -32768;
        if (y > 32767) y = 32767; else if (y < -32768) y = -32768;
        *rxx = (short)x; *ryy = (short)y;
    }

    if (g_sim_pad_a) {
        const DWORD ph = GetTickCount() % 1500;
        const WORD sim = (ph < 140) ? 0x1000 : 0x0000;
        btn = static_cast<WORD>((btn & ~0x1000) | sim);
        *reinterpret_cast<WORD*>(static_cast<char*>(state) + 4) = btn;
    }
    // XINPUT_GAMEPAD_A (0x1000) opens the game on the boot title plate:
    // the plate shows either "Press the ENTER key to begin" or "Press the
    // MOUSE button to begin" depending on how the menu detected the mouse
    // at boot, and only accepts that device (the mouse path listens to
    // window messages, not DirectInput). Mirroring is gated to the boot
    // dialogs (PRESSSTART / LEGALTEXT / SPLASHSCREEN). In every menu and in
    // gameplay the native pad mapping handles A (MENU_VALID / JUMP), so we
    // must not inject Enter there: Enter opens the pause menu in game.
    if (dialog_idx != last_dialog_idx) {
        last_dialog_idx = dialog_idx;
        logf("info  menu.dialog                  idx=%d title_mirror=%d", dialog_idx, title_confirm_allowed() ? 1 : 0);
    }
    const bool allowed = title_confirm_allowed();
    const bool a_down = (btn & 0x1000) != 0;
    const bool foreground = (GetForegroundWindow() == g_game_hwnd || g_game_hwnd == nullptr);
    const bool want_mirror = a_down && allowed && foreground;
    g_pad_a_down = want_mirror ? 1 : 0;
    if (want_mirror != g_pad_a_sent) {
        g_pad_a_sent = want_mirror;
        if (want_mirror) {
            send_enter_key(true);
            // Press now, release ~90 ms later from a later poll: the title
            // polls the button state once per frame, so an instantaneous
            // down+up in the same frame would be missed.
            INPUT mi{};
            mi.type = INPUT_MOUSE;
            mi.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
            SendInput(1, &mi, sizeof(INPUT));
            g_pad_mouse_up_tick = GetTickCount() + 90;
            logf("info  pad.click                     left down (title plate, uptime=%lu)", (unsigned long)(GetTickCount() - g_hook_start_tick));
        } else {
            // A released, focus lost, or the title plate is gone: always
            // lift the synthetic Enter so it can never stay stuck down.
            send_enter_key(false);
        }
    }
    if (pulse) {
        btn |= 0x1000;
        *reinterpret_cast<WORD*>(static_cast<char*>(state) + 4) = btn;
    }
    if (btn != g_x_last_btn && g_x_logs < 32) {
        g_x_last_btn = btn;
        g_x_logs++;
        logf("info  xinput slot0                    buttons=0x%04X", btn);
    }
    return hr;
}

static bool install_xinput_hook() {
    // Retail IAT slot RVA 0x30836C: XInputGetState is exported by ordinal 2
    // from xinput1_3.dll (or another xinput*.dll), so match on that.
    void** iat = rm_find_iat_mem(g_base, "xinput", nullptr, 2);
    if (!iat) {
        logf("note  xinput import hook               XInputGetState not found - pad trace off");
        return false;
    }
    DWORD old = 0;
    if (!VirtualProtect(iat, sizeof(void*), PAGE_READWRITE, &old)) return false;
    g_orig_xinput_getstate = reinterpret_cast<XInputGetStateFn>(*iat);
    *iat = reinterpret_cast<void*>(&hk_xinput_getstate);
    VirtualProtect(iat, sizeof(void*), old, &old);
    FlushInstructionCache(GetCurrentProcess(), iat, sizeof(void*));
    logf("ok    xinput import hook               XInputGetState -> %p (orig %p)", &hk_xinput_getstate, g_orig_xinput_getstate);
    return true;
}

static bool install_action_eval_hook() {
    // Retail: the only caller of the action evaluator is `call 0x66FD90` at
    // RVA 0x2706D5. In compat mode locate that call by signature and derive
    // the callee from its rel32 operand.
    DWORD call_rva = 0x2706D5;
    if (g_compat_active) {
        const RmSiteDef* sc = find_support_sig("support.action_merge_call");
        unsigned long found = 0;
        if (!sc || rm_scan_site_mem(g_base, g_image_size, sc, &found) != 1) {
            logf("FAIL  input.action_merge             signature not unique (compat mode)");
            return false;
        }
        call_rva = static_cast<DWORD>(found);
        long rel = 0;
        memcpy(&rel, g_base + call_rva + 1, 4);
        g_orig_action_eval = reinterpret_cast<ActionEvalFn>(g_base + static_cast<DWORD>(call_rva + 5 + rel));
        logf("reloc support.action_merge_call      rva 0x2706D5 -> 0x%06lX (callee 0x%06lX)", found, (unsigned long)(call_rva + 5 + rel));
    } else {
        g_orig_action_eval = reinterpret_cast<ActionEvalFn>(g_base + 0x26FD90);
    }
    BYTE* p = g_base + call_rva;
    static const BYTE exp[] = { 0xE8, 0xB6, 0xF6, 0xFF, 0xFF };
    if (memcmp(p, exp, 5) != 0) {
        logf("FAIL  input.action_merge             rva 0x%06lX unexpected bytes: %02X %02X %02X %02X %02X", (unsigned long)call_rva, p[0], p[1], p[2], p[3], p[4]);
        return false;
    }
    DWORD old = 0;
    if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    const intptr_t delta = reinterpret_cast<intptr_t>(&action_eval_c) - reinterpret_cast<intptr_t>(p + 5);
    p[0] = 0xE8;
    reinterpret_cast<int32_t*>(p + 1)[0] = static_cast<int32_t>(delta);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
    VirtualProtect(p, 5, old, &old);
    logf("ok    input.action_merge             call 0x66FD90 -> %p (orig %p)", &action_eval_c, g_orig_action_eval);
    return true;
}

static void install_inputmgr_hook() {
    if (g_compat_active) {
        logf("skip  inputmgr update hook           (compat mode: vtable address unknown)");
        return;
    }
    void** slot = reinterpret_cast<void**>(g_base + 0x331590);
    DWORD old = 0;
    if (VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) {
        g_orig_input_update = reinterpret_cast<InputUpdateFn>(*slot);
        *slot = reinterpret_cast<void*>(&hk_input_update);
        VirtualProtect(slot, sizeof(void*), old, &old);
        FlushInstructionCache(GetCurrentProcess(), slot, sizeof(void*));
        logf("ok    inputmgr update hook           slot 0x731590 -> %p (orig %p)", &hk_input_update, g_orig_input_update);
    }
}

static HRESULT WINAPI hk_di_coop(void* self, HWND hwnd, DWORD flags) {
    DiDev* d = di_find(self);
    if (!d) return E_FAIL;
    DiVt* v = di_vt_for(d->vt);
    const HRESULT hr = v ? v->coop(self, hwnd, flags) : E_FAIL;
    logf("%s  dinput %-8s SetCooperativeLevel hwnd=%p flags=0x%lX hr=0x%08lX",
         SUCCEEDED(hr) ? "ok  " : "FAIL", di_kind_name(d->kind), hwnd, (unsigned long)flags, (unsigned long)hr);
    return hr;
}

static HRESULT WINAPI hk_di_poll(void* self) {
    DiDev* d = di_find(self);
    if (!d) return E_FAIL;
    DiVt* v = di_vt_for(d->vt);
    return v ? v->poll(self) : E_FAIL;
}

// Readable at any time by the diagnostics block (index 0 = keyboard, 1 = mouse).
static DiDev* di_kind(int kind) {
    for (int i = 0; i < g_di_ndev; ++i) if (g_di_devs[i].kind == kind) return &g_di_devs[i];
    return nullptr;
}

static HRESULT WINAPI hk_di_createdevice(void* self, const void* rguid, void** out, void* outer) {
    const HRESULT hr = g_orig_dicreatedevice(self, rguid, out, outer);
    if (SUCCEEDED(hr) && out && *out) {
        void* dev = *out;
        void** vt = *reinterpret_cast<void***>(dev);
        const int kind = di_kind_from_guid(rguid);
        DiVt* pv = di_vt_for(vt);
        if (!pv && g_di_nvt < 8) {
            pv = &g_di_vts[g_di_nvt];
            pv->vt = vt;
            pv->acq = reinterpret_cast<DIAcquireFn>(vt[7]);
            pv->gs = reinterpret_cast<DIGetDeviceStateFn>(vt[9]);
            pv->coop = reinterpret_cast<DISetCoopFn>(vt[13]);
            pv->poll = reinterpret_cast<DIPollFn>(vt[25]);
            DWORD old = 0;
            if (VirtualProtect(vt, 32 * sizeof(void*), PAGE_EXECUTE_READWRITE, &old)) {
                vt[7] = reinterpret_cast<void*>(&hk_di_acquire);
                vt[9] = reinterpret_cast<void*>(&hk_di_getstate);
                vt[13] = reinterpret_cast<void*>(&hk_di_coop);
                VirtualProtect(vt, 32 * sizeof(void*), old, &old);
                FlushInstructionCache(GetCurrentProcess(), vt, 32 * sizeof(void*));
            }
            g_di_nvt++;
        }
        if (pv && g_di_ndev < 12) {
            DiDev& d = g_di_devs[g_di_ndev++];
            memset(&d, 0, sizeof(d));
            d.dev = dev; d.vt = vt; d.kind = kind;
            d.last_acq = 1; d.last_gs = 1;
            logf("ok    dinput device #%d                %s dev=%p vt=%p", g_di_ndev - 1, di_kind_name(kind), dev, vt);
        }
    }
    return hr;
}

static HRESULT WINAPI hk_dinput8create(HINSTANCE hinst, DWORD ver, const void* riid, void** out, void* outer) {
    const HRESULT hr = g_orig_dinput8create(hinst, ver, riid, out, outer);
    logf("info  DirectInput8Create hr=0x%08lX ver=0x%lX obj=%p", (unsigned long)hr, (unsigned long)ver, (out && SUCCEEDED(hr)) ? *out : nullptr);
    if (SUCCEEDED(hr) && out && *out) {
        void** vt = *reinterpret_cast<void***>(*out);
        DWORD old = 0;
        if (VirtualProtect(&vt[3], sizeof(void*), PAGE_READWRITE, &old)) {
            g_orig_dicreatedevice = reinterpret_cast<DICreateDeviceFn>(vt[3]);
            vt[3] = reinterpret_cast<void*>(&hk_di_createdevice);
            VirtualProtect(&vt[3], sizeof(void*), old, &old);
            FlushInstructionCache(GetCurrentProcess(), &vt[3], sizeof(void*));
        }
    }
    return hr;
}

static bool install_dinput_hooks() {
    // Retail IAT slot RVA 0x308050; resolved by name through the import table.
    void** iat = rm_find_iat_mem(g_base, "dinput8.dll", "DirectInput8Create");
    if (!iat) {
        logf("note  dinput import hook               DirectInput8Create not found - input trace off");
        return false;
    }
    void* cur = *iat;
    DWORD old = 0;
    if (!VirtualProtect(iat, sizeof(void*), PAGE_READWRITE, &old)) return false;
    g_orig_dinput8create = reinterpret_cast<DInput8CreateFn>(cur);
    *iat = reinterpret_cast<void*>(&hk_dinput8create);
    VirtualProtect(iat, sizeof(void*), old, &old);
    FlushInstructionCache(GetCurrentProcess(), iat, sizeof(void*));
    logf("ok    dinput import hook               DirectInput8Create -> %p (orig %p)", &hk_dinput8create, g_orig_dinput8create);
    return true;
}

static void process_image_name(DWORD pid, char* out, size_t n);

// Called from EndScene diagnostics: foreground window vs the game's own window.
static void log_input_state() {
    HWND fg = GetForegroundWindow();
    HWND main = g_main_hwnd_ptr ? *g_main_hwnd_ptr : nullptr;
    char fgname[MAX_PATH]{}; DWORD fgpid = 0;
    if (fg) { GetWindowThreadProcessId(fg, &fgpid); process_image_name(fgpid, fgname, sizeof(fgname)); }
    DiDev* kb = di_kind(0);
    DiDev* ms = di_kind(1);
    logf("info  input state: fg=%p (%s) main=%p match=%d | kbd acq ok/fail=%d/%d gs ok/fail=%d/%d | mouse acq ok/fail=%d/%d gs ok/fail=%d/%d",
         fg, fgname[0] ? fgname : "?", main, fg == main ? 1 : 0,
         kb ? kb->acq_ok : -1, kb ? kb->acq_fail : -1, kb ? kb->gs_ok : -1, kb ? kb->gs_fail : -1,
         ms ? ms->acq_ok : -1, ms ? ms->acq_fail : -1, ms ? ms->gs_ok : -1, ms ? ms->gs_fail : -1);
}

// ---------------------------------------------------------------------------
// Config
// ---------------------------------------------------------------------------
static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

static void load_config(const std::string& path) {
    FILE* f = fopen(path.c_str(), "r");
    if (!f) { logf("note  no config at %s, using defaults", path.c_str()); return; }
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        std::string s = trim(line);
        if (s.empty() || s[0] == ';' || s[0] == '#' || s[0] == '[') continue;
        size_t eq = s.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(s.substr(0, eq));
        std::string v = trim(s.substr(eq + 1));
        size_t c = v.find_first_of(";#");
        if (c != std::string::npos) v = trim(v.substr(0, c));
        std::transform(k.begin(), k.end(), k.begin(), [](unsigned char ch) { return static_cast<char>(tolower(ch)); });
        if (k == "mode") g_cfg.mode = v;
        else if (k == "width") g_cfg.width = atoi(v.c_str());
        else if (k == "height") g_cfg.height = atoi(v.c_str());
        else if (k == "fov") g_cfg.fov = atoi(v.c_str());
        else if (k == "uncap_fps") g_cfg.uncap_fps = atoi(v.c_str());
        else if (k == "fps_limit") g_cfg.fps_limit = atoi(v.c_str());
        else if (k == "far_view") g_cfg.far_view = atoi(v.c_str());
        else if (k == "fog") g_cfg.fog = atoi(v.c_str());
        else if (k == "autosave") g_cfg.autosave = atoi(v.c_str());
        else if (k == "popup_menu") g_cfg.popup_menu = atoi(v.c_str());
        else if (k == "console") g_cfg.console = atoi(v.c_str());
        else if (k == "no_bonks") g_cfg.no_bonks = atoi(v.c_str());
        else if (k == "bugfix_shadows") g_cfg.bugfix_shadows = atoi(v.c_str());
        else if (k == "invert_y") g_cfg.invert_y = atoi(v.c_str());
        else if (k == "cursor_fix") g_cfg.cursor_fix = atoi(v.c_str());
        else if (k == "cursor_autohide") g_cfg.cursor_autohide = atoi(v.c_str());
        else if (k == "run_unfocused") g_cfg.run_unfocused = atoi(v.c_str());
        else if (k == "hd_textures") g_cfg.hd_textures = atoi(v.c_str());
        else if (k == "hq_audio") g_cfg.hq_audio = atoi(v.c_str());
        else if (k == "pad_cam_speed") g_cfg.pad_cam_speed = static_cast<float>(atof(v.c_str()));
        else if (k == "pad_cam_invert_x") g_cfg.pad_cam_invert_x = atoi(v.c_str());
        else if (k == "vsync") g_cfg.vsync = atoi(v.c_str());
        else if (k == "aniso") g_cfg.aniso = atoi(v.c_str());
        else if (k == "fps_counter") g_cfg.fps_counter = atoi(v.c_str());
        else if (k == "text_scale") g_cfg.text_scale = static_cast<float>(atof(v.c_str()));
        else if (k == "compat_mode") g_cfg.compat_mode = atoi(v.c_str());
        else if (k == "bbdump_dir") g_cfg.bbdump = v;
    }
    fclose(f);
}

// ---------------------------------------------------------------------------
// Patch passes
// ---------------------------------------------------------------------------
static void patch_display(int& ok_count, int& fail_count) {
    auto P = [&](bool r) { (r ? ok_count : fail_count)++; };
    const bool borderless = (g_cfg.mode == "borderless");
    const bool windowed = (g_cfg.mode == "windowed");

    if (borderless || windowed) {
        // Make the game create a windowed device at our resolution.
        static const BYTE exp_je[] = { 0x0E };
        static const BYTE b_zero = 0x00;
        P(write_bytes("res.branch", 0x257E58, exp_je, 1, &b_zero, 1));

        WORD w = static_cast<WORD>(g_cfg.width > 0 ? g_cfg.width : GetSystemMetrics(SM_CXSCREEN));
        WORD h = static_cast<WORD>(g_cfg.height > 0 ? g_cfg.height : GetSystemMetrics(SM_CYSCREEN));
        if (w < 320) w = 640;
        if (h < 200) h = 480;
        write_u16("res.width", 0x257E5E, w);
        write_u16("res.height", 0x257E65, h);
        logf("info  requested resolution %ux%u, mode=%s", w, h, g_cfg.mode.c_str());

        static const BYTE exp_w1[] = { 0x89, 0x8D };
        static const BYTE new_w1[] = { 0xFE, 0x85 };
        P(write_bytes("display.windowed", 0x274750, exp_w1, 2, new_w1, 2));

        if (borderless) {
            static const BYTE exp_pos[] = { 0xAE, 0x01, 0x00, 0x00 };
            static const BYTE new_pos[] = { 0x00, 0x00, 0x00, 0x00 };
            P(write_bytes("display.pos", 0x27A9D9, exp_pos, 4, new_pos, 4));
            static const BYTE exp_bl[] = { 0xCA };
            static const BYTE new_bl[] = { 0x0A };
            P(write_bytes("display.borderless", 0x27A9EF, exp_bl, 1, new_bl, 1));
        } else {
            static const BYTE exp_pos[] = { 0xAE, 0x01, 0x00, 0x00 };
            static const BYTE new_pos[] = { 0xFE, 0xFF, 0xFF, 0xFF };
            P(write_bytes("display.pos", 0x27A9D9, exp_pos, 4, new_pos, 4));
        }
    }

    // Window position / creation tweaks (safe for all modes).
    static const BYTE exp_b80[] = { 0x80 };
    static const BYTE exp_b10[] = { 0x10 };
    static const BYTE b0 = 0x00;
    P(write_bytes("window.initpos", 0x258D05, exp_b80, 1, &b0, 1));
    P(write_bytes("window.notshow1", 0x258D00, exp_b80, 1, &b0, 1));
    P(write_bytes("window.notshow2", 0x258D0A, exp_b10, 1, &b0, 1));

    // DirectInput flag: let the Windows key work in borderless/windowed.
    static const BYTE exp_key[] = { 0x16 };
    static const BYTE new_key[] = { 0x06 };
    P(write_bytes("window.winkey", 0x2A91C6, exp_key, 1, new_key, 1));
}

static void patch_disc_free(int& ok_count, int& fail_count) {
    auto P = [&](bool r) { (r ? ok_count : fail_count)++; };
    static const BYTE nops6[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
    static const BYTE nops2[] = { 0x90, 0x90 };

    static const BYTE exp1[] = { 0x0F, 0x85, 0xBF, 0x00, 0x00, 0x00 };
    P(write_bytes("disc.bypass1", 0x254F52, exp1, 6, nops6, 6));
    static const BYTE exp2[] = { 0x74, 0x3E };
    P(write_bytes("disc.bypass2", 0x254FD7, exp2, 2, nops2, 2));
    static const BYTE exp3[] = { 0x74 };
    static const BYTE new3[] = { 0xEB };
    P(write_bytes("disc.bypass3", 0x255015, exp3, 1, new3, 1));

    // Point the game's video/music directory at the folder this DLL lives in.
    // The target is an uninitialised data buffer, so it cannot be relocated by
    // signature; compat mode runs with the launcher's working directory instead.
    if (g_compat_active) {
        logf("skip  disc.media_dir                 (compat mode: data buffer address unknown)");
    } else {
        char buf[200]{};
        strncpy_s(buf, sizeof(buf), g_game_dir.c_str(), _TRUNCATE);
        DWORD old = 0;
        BYTE* dst = g_base + 0x3DF135;
        if (VirtualProtect(dst, strlen(buf) + 1, PAGE_READWRITE, &old)) {
            memcpy(dst, buf, strlen(buf) + 1);
            VirtualProtect(dst, strlen(buf) + 1, old, &old);
            logf("ok    disc.media_dir                 -> \"%s\"", buf);
            ok_count++;
        } else {
            logf("FAIL  disc.media_dir                 VirtualProtect failed");
            fail_count++;
        }
    }

    static const BYTE exp_ow[] = { 0x88, 0x9E, 0x9D, 0x08, 0x00, 0x00 };
    P(write_bytes("disc.dir_no_overwrite", 0x254D8D, exp_ow, 6, nops6, 6));
}

static void patch_visuals(int& ok_count, int& fail_count) {
    auto P = [&](bool r) { (r ? ok_count : fail_count)++; };

    // FOV: bypass the overflow check and rewrite the three FOV constants.
    static const BYTE exp_ov[] = { 0x74, 0x2B };
    static const BYTE new_ov[] = { 0xEB, 0x2B };
    P(write_bytes("fov.bypass_overflow", 0x180C7C, exp_ov, 2, new_ov, 2));

    int fov = std::clamp(g_cfg.fov, 30, 150);
    const float f_normal = static_cast<float>(fov);
    const float f_climb = static_cast<float>(fov) * (110.0f / 95.0f);
    const double d_run = static_cast<double>(fov) * (110.0 / 95.0);
    static const float exp_normal = 95.0f, exp_climb = 110.0f;
    static const double exp_run = 110.0;
    write_u32("fov.normal", 0x30A7D8, &f_normal, 4, &exp_normal, 4);
    write_u32("fov.climbing", 0x30A7A4, &f_climb, 4, &exp_climb, 4);
    write_u32("fov.running_sliding", 0x30A798, &d_run, 8, &exp_run, 8);
    logf("info  fov=%d (climbing %.1f, running/sliding %.1f)", fov, f_climb, static_cast<float>(d_run));

    // Unlock the internal frame cap.
    if (g_cfg.uncap_fps) {
        static const BYTE exp_fps[] = { 0x6A, 0x01, 0xFF, 0x15, 0x28, 0x81, 0x70, 0x00 };
        static const BYTE nops8[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
        P(write_bytes("fps.uncap", 0x2589D7, exp_fps, 8, nops8, 8));
    }

    if (g_cfg.far_view) {
        static const BYTE nops2[] = { 0x90, 0x90 };
        static const BYTE exp_fv1[] = { 0x75, 0x0A };
        static const BYTE exp_fv2[] = { 0x74, 0x1A };
        P(write_bytes("view.far1", 0x002326, exp_fv1, 2, nops2, 2));
        P(write_bytes("view.default_far2", 0x002337, exp_fv2, 2, nops2, 2));
        const float orig_far = 100.0f, new_far = 500.0f;
        write_u32("view.far_value", 0x30A5B0, &new_far, 4, &orig_far, 4);

        static const BYTE exp_c1[] = { 0x75 }; static const BYTE new_c1[] = { 0xEB };
        P(write_bytes("view.culling1", 0x278FD3, exp_c1, 1, new_c1, 1));
        static const BYTE exp_c2[] = { 0x0F, 0x84, 0x25, 0x04, 0x00, 0x00 };
        static const BYTE nops6[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
        P(write_bytes("view.culling2", 0x278FB1, exp_c2, 6, nops6, 6));
        static const BYTE exp_c3[] = { 0x7A, 0x28 };
        P(write_bytes("view.culling3", 0x2175D2, exp_c3, 2, nops2, 2));
        static const BYTE exp_c4[] = { 0x7A, 0x1B };
        P(write_bytes("view.culling4", 0x2175DF, exp_c4, 2, nops2, 2));
        static const BYTE exp_c5[] = { 0x7A }; static const BYTE new_c5[] = { 0xEB };
        P(write_bytes("view.culling5", 0x2EDB57, exp_c5, 1, new_c5, 1));
        static const BYTE exp_c6[] = { 0x7A, 0x14 };
        P(write_bytes("view.culling6", 0x2EDB61, exp_c6, 2, nops2, 2));

        static const BYTE exp_lod[] = { 0x7E, 0x52 };
        static const BYTE new_lod[] = { 0xEB, 0x52 };
        P(write_bytes("view.max_lod", 0x217655, exp_lod, 2, new_lod, 2));
        static const BYTE exp_if[] = { 0x75, 0x3B };
        static const BYTE new_if[] = { 0xEB, 0x3B };
        P(write_bytes("view.item_unfreeze", 0x09CA91, exp_if, 2, new_if, 2));
    }

    if (!g_cfg.fog) {
        static const BYTE exp_fog[] = { 0x0F, 0x84, 0x8E, 0x00, 0x00, 0x00 };
        static const BYTE new_fog[] = { 0xE9, 0x8F, 0x00, 0x00, 0x00, 0x90 };
        P(write_bytes("fog.disable", 0x278593, exp_fog, 6, new_fog, 6));
    }
}

static void patch_misc(int& ok_count, int& fail_count) {
    auto P = [&](bool r) { (r ? ok_count : fail_count)++; };

    if (!g_cfg.autosave) {
        const DWORD save_rva = resolve_site("misc.no_autosave", 0x1599F8);
        BYTE* p = g_base + save_rva;
        static const BYTE exp_tail[] = { 0xC6, 0x82, 0x58, 0x63, 0x00, 0x00, 0x01 };
        if (memcmp(p + 6, exp_tail, 7) == 0) {
            DWORD old = 0;
            if (VirtualProtect(p, 13, PAGE_EXECUTE_READWRITE, &old)) {
                memset(p, 0x90, 13);
                FlushInstructionCache(GetCurrentProcess(), p, 13);
                VirtualProtect(p, 13, old, &old);
                logf("ok    %-24s rva 0x%06lX (13 bytes)", "misc.no_autosave", (unsigned long)save_rva);
                ok_count++;
            } else { fail_count++; }
        } else {
            logf("FAIL  misc.no_autosave unexpected bytes");
            fail_count++;
        }
    }

    if (g_cfg.popup_menu) {
        static const BYTE exp_p0[] = { 0x74, 0x1D };
        static const BYTE nops2[] = { 0x90, 0x90 };
        P(write_bytes("misc.popup1", 0x270983, exp_p0, 2, nops2, 2));
        static const BYTE exp_p1[] = { 0x09, 0x05, 0x3C, 0xF9, 0x7D, 0x00 };
        static const BYTE nops6[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
        P(write_bytes("misc.popup2", 0x274738, exp_p1, 6, nops6, 6));
    }

    // Keyboard/mouse are only polled while no XInput controller is connected.
    // The input-manager gate at 0x6703F0 returns true only when every XInput
    // slot is empty, and 0x6705F4 skips the DirectInput poll when it returns
    // false. With an Xbox pad plugged in, keyboard and mouse go dead.
    // Always fall through to the DirectInput poll; the XInput/controller path
    // further down the function still runs as before.
    {
        static const BYTE exp_in[] = { 0x0F, 0x84, 0xC4, 0x03, 0x00, 0x00 };
        static const BYTE nops6[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
        P(write_bytes("input.pad_fix", 0x2705F4, exp_in, 6, nops6, 6));
    }

    if (g_cfg.no_bonks) {
        static const BYTE exp_nb[] = { 0x0F, 0x85, 0x15, 0x01, 0x00, 0x00 };
        static const BYTE new_nb[] = { 0xE9, 0x16, 0x01, 0x00, 0x00, 0x90 };
        P(write_bytes("misc.no_bonks", 0x03DD76, exp_nb, 6, new_nb, 6));
    }

    if (g_cfg.invert_y) {
        // 0x006DB4: `je` (use the normal Y sign) -> `jne` (flip it).
        static const BYTE exp_iy[] = { 0x74, 0x06 };
        static const BYTE new_iy[] = { 0x75, 0x06 };
        P(write_bytes("misc.invert_y", 0x006DB4, exp_iy, 2, new_iy, 2));
    }

    // Alt-tab without the game freezing itself.
    // The per-frame app tick (0x5c68d0) calls a message pump at 0x6589d0.
    // While the game window is foreground the pump only drains the queue with
    // PeekMessage and returns 0 so the caller renders the next frame. When the
    // window is NOT foreground ([0x7dfa90], the active flag maintained by
    // WM_ACTIVATE / WM_SETFOCUS / WM_KILLFOCUS, is 0) the pump takes the
    // GetMessage branch at 0x658a2a and blocks until some window message
    // arrives - the whole game sleeps, which is the "freeze" on alt-tab. Two
    // `je 0x658a2a` instructions pick that branch (first call, and after the
    // queue has been drained). NOP them so the pump always uses the
    // PeekMessage path and returns; the frame loop then keeps rendering and
    // simulating while another app is in front. The engine's own active flag
    // is left untouched, so DirectInput keyboard/mouse stay unacquired in the
    // background while the XInput gamepad keeps working.
    if (g_cfg.run_unfocused) {
        static const BYTE exp_up1[] = { 0x74, 0x11 }; // 0x658a17 je 0x658a2a
        static const BYTE exp_up2[] = { 0x74, 0xAD }; // 0x658a7b je 0x658a2a
        static const BYTE nops2[] = { 0x90, 0x90 };
        P(write_bytes("unfocused.pump1", 0x258A17, exp_up1, 2, nops2, 2));
        P(write_bytes("unfocused.pump2", 0x258A7B, exp_up2, 2, nops2, 2));
    }
}

static void patch_console(int& ok_count, int& fail_count) {
    auto P = [&](bool r) { (r ? ok_count : fail_count)++; };
    static const BYTE nops3[] = { 0x90, 0x90, 0x90 };
    static const BYTE exp_c[] = { 0x83, 0xE0, 0xBF };
    P(write_bytes("console.unlock", 0x26A2E4, exp_c, 3, nops3, 3));

    static const BYTE exp_e[] = { 0x09, 0x81, 0x6C, 0x6C, 0x00, 0x00 };
    if (install_hook("console.enable_hook", 0x26A2E7, exp_e, 6, &hk_console_enable, 6, &g_ret_console_enable)) ok_count++; else fail_count++;
    static const BYTE exp_s[] = { 0x21, 0x9E, 0x6C, 0x6C, 0x00, 0x00 };
    if (install_hook("console.show_hook", 0x1FBD0B, exp_s, 6, &hk_console_show, 6, &g_ret_console_show)) ok_count++; else fail_count++;
}

static void install_core_hooks(int& ok_count, int& fail_count, const bool is_windowed) {
    auto P = [&](bool r) { (r ? ok_count : fail_count)++; };

    // Cursor clipping follows the client area instead of the desktop.
    // The hook site is `call dword ptr [IAT]`; 0xC bytes earlier sits
    // `mov edx, [main_hwnd_global]`, whose operand gives us that global.
    const DWORD clip_rva = resolve_site("hook.cursor_clip", 0x270991);
    DWORD hwnd_var = 0;
    bool clip_data_ok = false;
    if (clip_rva >= 0x10) {
        const BYTE* mov = g_base + clip_rva - 0xC;
        if (mov[0] == 0x8B && mov[1] == 0x15) {
            memcpy(&hwnd_var, mov + 2, 4);
            clip_data_ok = true;
        }
    }
    if (clip_data_ok) {
        g_clip_cursor_var = static_cast<DWORD>(reinterpret_cast<uintptr_t>(g_base) + (hwnd_var - g_image_base));
        g_main_hwnd_ptr = reinterpret_cast<HWND*>(g_base + (hwnd_var - g_image_base));
    } else {
        g_clip_cursor_var = 0;
        g_main_hwnd_ptr = nullptr;
    }
    // Site is `call dword ptr [0x7082e0]`; only the opcode bytes are stable under ASLR.
    if (g_cfg.cursor_fix && clip_data_ok) {
        static const BYTE exp_cur[] = { 0xFF, 0x15 };
        P(install_hook("hook.cursor_clip", 0x270991, exp_cur, 2, &hk_clip_cursor, 6, &g_ret_cursor));
    } else if (!g_cfg.cursor_fix) {
        logf("skip  hook.cursor_clip            (cursor_fix=0)");
    } else {
        logf("FAIL  hook.cursor_clip            main-window global not found before the site");
    }

    // Auto-hide the OS cursor. The game's own WM_SETCURSOR handler at
    // 0x254711 (verified builds, identical bytes at the same RVA) does
    //   test byte ptr [0x7df93c], 1     ; gameplay flag
    //   je   DefWindowProc              ; not in gameplay -> class arrow
    //   push 0 / call SetCursor(NULL)   ; hide + return TRUE
    // NOP the test and the branch so every WM_SETCURSOR hides the OS cursor
    // and returns TRUE. The game draws its own pointer (golden leaf) where a
    // pointer is needed and Windows still reports mouse positions/clicks, so
    // menus keep working. Disable with cursor_autohide=0 if a screen needs
    // the OS arrow. Counts as one patch site (ok total 35 instead of 34).
    if (g_cfg.cursor_autohide) {
        static const BYTE exp_ch[] = { 0xF6, 0x05, 0x3C, 0xF9, 0x7D, 0x00, 0x01, 0x74, 0x44 };
        static const BYTE nops9[] = { 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
        P(write_bytes("cursor.auto_hide", 0x254711, exp_ch, 9, nops9, 9));
    } else {
        logf("skip  cursor.auto_hide         (cursor_autohide=0)");
    }

    // Window position adjustments for borderless / windowed.
    if (is_windowed) {
        static const BYTE exp_wp[] = { 0x6A, 0x00, 0x03, 0xC7, 0x50, 0x55 };
        void* target = (g_cfg.mode == "borderless") ? reinterpret_cast<void*>(&hk_winpos_borderless)
                                                     : reinterpret_cast<void*>(&hk_winpos_windowed);
        P(install_hook("hook.window_pos", 0x27A9D0, exp_wp, 6, target, 6, &g_ret_winpos));
    }

    // Timer resolution boost around the game's main loop.
    const DWORD timer_start_rva = resolve_site("hook.timer_start", 0x1C6914);
    DWORD counter_va = 0;
    memcpy(&counter_va, g_base + timer_start_rva + 2, 4);
    g_fpsfix_counter = static_cast<DWORD>(reinterpret_cast<uintptr_t>(g_base) + (counter_va - g_image_base));
    bool timer_hooks = true;
    if (g_compat_active) {
        const RmSiteDef* sc = find_support_sig("support.timer_cleanup");
        unsigned long found = 0;
        if (sc && rm_scan_site_mem(g_base, g_image_size, sc, &found) == 1) {
            g_fpsfix_cleanup = static_cast<DWORD>(reinterpret_cast<uintptr_t>(g_base) + found);
            logf("reloc support.timer_cleanup          rva 0x%06lX -> 0x%06lX", sc->rva, found);
        } else {
            timer_hooks = false;
            logf("FAIL  support.timer_cleanup          signature not unique (compat mode)");
        }
    } else {
        g_fpsfix_cleanup = static_cast<DWORD>(reinterpret_cast<uintptr_t>(g_base) + 0x1C5170);
    }
    if (timer_hooks) {
        static const BYTE exp_ff1[] = { 0x83, 0x05 };   // operand contains an absolute address; check opcode only
        P(install_hook("hook.timer_start", 0x1C6914, exp_ff1, 2, &hk_fpsfix1, 7, &g_ret_fpsfix1));
        static const BYTE exp_ff2[] = { 0xE8, 0x39, 0xE8, 0xFF, 0xFF };
        P(install_hook("hook.timer_stop", 0x1C6932, exp_ff2, 5, &hk_fpsfix2, 5, &g_ret_fpsfix2));
    } else {
        fail_count++;
    }

    if (g_cfg.bugfix_shadows) {
        static const BYTE exp_dc[] = { 0x8B, 0x06, 0x8B, 0x90, 0x88, 0x00, 0x00, 0x00, 0x6A, 0x02 };
        P(install_hook("bugfix.shadow_order", 0x2792E7, exp_dc, 10, &hk_deferred_caster, 10, &g_ret_deferred));
    }
}

// ---------------------------------------------------------------------------
// Focus fix
// When the launcher starts the game, Windows keeps the foreground on the
// launcher window. The game's DirectInput keyboard/mouse are created with
// DISCL_FOREGROUND, so they deliver nothing until the game window is active.
// Once the game's own top-level window ("SDK") shows up, bring it to the
// foreground (only if the launcher or the desktop still owns the foreground,
// so we never steal focus from another app the player switched to).
// ---------------------------------------------------------------------------
struct FindWndCtx { DWORD pid; HWND hwnd; const char* cls; };
static BOOL CALLBACK find_wnd_cb(HWND h, LPARAM lp) {
    FindWndCtx* c = reinterpret_cast<FindWndCtx*>(lp);
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != c->pid || !IsWindowVisible(h)) return TRUE;
    char cls[64]{};
    GetClassNameA(h, cls, sizeof(cls));
    if (strcmp(cls, c->cls) == 0) { c->hwnd = h; return FALSE; }
    return TRUE;
}
static HWND find_game_window() {
    FindWndCtx c{ GetCurrentProcessId(), nullptr, "SDK" };
    EnumWindows(find_wnd_cb, reinterpret_cast<LPARAM>(&c));
    return c.hwnd;
}
static void process_image_name(DWORD pid, char* out, size_t n) {
    out[0] = 0;
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return;
    char full[MAX_PATH]{};
    DWORD sz = MAX_PATH;
    if (QueryFullProcessImageNameA(p, 0, full, &sz)) {
        const char* base = strrchr(full, '\\');
        strncpy_s(out, n, base ? base + 1 : full, _TRUNCATE);
    }
    CloseHandle(p);
}
static DWORD WINAPI focus_thread(LPVOID) {
    bool announced = false, skipped = false;
    int stable = 0;
    char other[MAX_PATH]{};
    for (int i = 0; i < 300 && stable < 16 && !skipped; ++i) {
        Sleep(120);
        HWND w = find_game_window();
        if (!w) continue;
        HWND fg = GetForegroundWindow();
        if (fg == w) { stable++; continue; }
        // Who owns the foreground? Only take it from the launcher or the desktop.
        DWORD fgpid = 0;
        if (fg) GetWindowThreadProcessId(fg, &fgpid);
        char fgname[MAX_PATH]{};
        if (fgpid) process_image_name(fgpid, fgname, sizeof(fgname));
        const bool ours_to_take = (fg == nullptr) || (_stricmp(fgname, "RemyMaster.exe") == 0) ||
                                  (_stricmp(fgname, "explorer.exe") == 0);
        if (!ours_to_take) {
            // Somebody else is in front (the player switched apps): leave it alone.
            strncpy_s(other, sizeof(other), fgname[0] ? fgname : "another app", _TRUNCATE);
            skipped = true;
            break;
        }
        const DWORD fg_tid = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
        const DWORD my_tid = GetCurrentThreadId();
        if (fg_tid) AttachThreadInput(my_tid, fg_tid, TRUE);
        ShowWindow(w, SW_SHOW);
        BringWindowToTop(w);
        SetForegroundWindow(w);
        SetFocus(w);
        if (fg_tid) AttachThreadInput(my_tid, fg_tid, FALSE);
        stable = 0;
        if (GetForegroundWindow() == w && !announced) {
            announced = true;
            logf("ok    focus.game_window_activated     hwnd=%p (took focus from %s)", w, fgname[0] ? fgname : "desktop");
        }
    }
    if (!announced && skipped) logf("note  focus.game_window_activated     left '%s' in front", other);
    else if (!announced) logf("note  focus.game_window_activated     game already foreground");
    return 0;
}

// ---------------------------------------------------------------------------
// Entry
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// HQ audio remaster (in-game)
// The engine decodes .AIF (music, stereo 32 kHz) / .SDX (dialog, mono 28 kHz)
// through two IMA-ADPCM codec functions selected via a data vtable in
// overlay.exe (.data RVA 0x331FF4/0x331FF8 -> VA 0x731FF4/0x731FF8). We swap
// those two pointers for our own cdecl wrappers; each wrapper runs the
// original decoder (so stream framing is exactly preserved) then scales the
// freshly-written PCM in place with the per-clip gain/offset that reproduce
// the declipped / DC-removed / loudness-normalized masters shipped in
// _extras\audio_hq. A block->clip lookup file (_extras\audio_hq\audio_hq.dat)
// tells us which clip each decoded block belongs to. Safe by design: without
// the dat file, or on any mismatch, the original audio is passed through.
// ---------------------------------------------------------------------------
typedef int(__cdecl* CodecFn)(const unsigned char* src, void* dst, int a3, int a4, int a5,
                              const void* a6, const void* a7);
static CodecFn            g_orig_codec_mono   = nullptr;
static CodecFn            g_orig_codec_stereo = nullptr;
static std::vector<std::pair<float, float>>                 g_aclips;  // clipId -> (gain, offset)
static std::vector<std::pair<unsigned long long, unsigned short>> g_ablock; // sorted by hash -> clipId
static bool              g_audio_ok = false;

static unsigned long long audio_fnv1a64(const unsigned char* p, unsigned n) {
    unsigned long long h = 0xcbf29ce484222325ULL;
    const unsigned long long prm = 0x100000001b3ULL;
    for (unsigned i = 0; i < n; i++) { h ^= p[i]; h *= prm; }
    return h;
}

static int __cdecl hk_codec_core(const unsigned char* src, void* dst, int a3, int a4, int a5,
                                 const void* a6, const void* a7, CodecFn orig, int nch) {
    int r = orig(src, dst, a3, a4, a5, a6, a7);
    if (r && src && dst && g_audio_ok && a3 > 0 && a3 < (1 << 18)) {
        unsigned long long h = audio_fnv1a64(src, (nch == 1) ? 36u : 72u);
        std::vector<std::pair<unsigned long long, unsigned short>>::const_iterator lo =
            std::lower_bound(g_ablock.begin(), g_ablock.end(), h,
                             [](const std::pair<unsigned long long, unsigned short>& e, unsigned long long v) {
                                 return e.first < v;
                             });
        if (lo != g_ablock.end() && lo->first == h && lo->second < g_aclips.size()) {
            float g = g_aclips[lo->second].first;
            float o = g_aclips[lo->second].second;
            if (g > 0.05f && g < 20.0f) {
                long count = (long)a3 * 64 * nch; // int16 samples the decoder just wrote
                short* p = static_cast<short*>(dst);
                for (long i = 0; i < count; i++) {
                    int v = (int)((float)p[i] * g + o);
                    if (v > 32767) v = 32767; else if (v < -32768) v = -32768;
                    p[i] = (short)v;
                }
            }
        }
    }
    return r;
}

static int __cdecl hk_codec_mono(const unsigned char* s0, void* d0, int a3, int a4, int a5,
                                 const void* a6, const void* a7) {
    return hk_codec_core(s0, d0, a3, a4, a5, a6, a7, g_orig_codec_mono, 1);
}
static int __cdecl hk_codec_stereo(const unsigned char* s0, void* d0, int a3, int a4, int a5,
                                   const void* a6, const void* a7) {
    return hk_codec_core(s0, d0, a3, a4, a5, a6, a7, g_orig_codec_stereo, 2);
}

static bool install_audio_hook() {
    if (!g_cfg.hq_audio) { logf("skip  audio.hq        disabled (hq_audio=0)"); return false; }
    if (g_compat_active) { logf("skip  audio.hq        (compat mode: codec table address unknown)"); return false; }
    std::string path = g_dir + "\\_extras\\audio_hq\\audio_hq.dat";
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) {
        logf("note  audio.hq        no pack (%s) - original audio", path.c_str());
        return false;
    }
    unsigned int magic = 0, nclips = 0, nblocks = 0;
    bool ok = fread(&magic, 4, 1, f) == 1 && fread(&nclips, 4, 1, f) == 1 && fread(&nblocks, 4, 1, f) == 1 &&
              magic == 0x51515548;
    if (ok && nclips) { g_aclips.resize(nclips); if (fread(g_aclips.data(), 8, nclips, f) != nclips) ok = false; }
    if (ok && nblocks) {
        g_ablock.reserve(nblocks);
        for (unsigned int i = 0; i < nblocks && ok; i++) {
            unsigned long long hv; unsigned short ci;
            if (fread(&hv, 8, 1, f) != 1 || fread(&ci, 2, 1, f) != 1) { ok = false; break; }
            g_ablock.push_back(std::make_pair(hv, ci));
        }
    }
    fclose(f);
    if (!ok || !nclips || !nblocks) {
        logf("note  audio.hq        bad/empty pack (%s) - original audio", path.c_str());
        return false;
    }
    std::sort(g_ablock.begin(), g_ablock.end(),
              [](const std::pair<unsigned long long, unsigned short>& x,
                 const std::pair<unsigned long long, unsigned short>& y) { return x.first < y.first; });
    g_audio_ok = true;

    void** slot = reinterpret_cast<void**>(g_base + 0x331FF4);
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*) * 2, PAGE_READWRITE, &old)) {
        logf("note  audio.hq        could not patch codec table (VirtualProtect)");
        return false;
    }
    g_orig_codec_mono   = reinterpret_cast<CodecFn>(slot[0]);
    g_orig_codec_stereo = reinterpret_cast<CodecFn>(slot[1]);
    slot[0] = reinterpret_cast<void*>(&hk_codec_mono);
    slot[1] = reinterpret_cast<void*>(&hk_codec_stereo);
    VirtualProtect(slot, sizeof(void*) * 2, old, &old);
    FlushInstructionCache(GetCurrentProcess(), slot, sizeof(void*) * 2);
    logf("ok    audio.hq        codec hook installed (clips=%u blocks=%u) orig mono=%p stereo=%p",
         nclips, nblocks, (void*)g_orig_codec_mono, (void*)g_orig_codec_stereo);
    return true;
}

static DWORD WINAPI init_thread(LPVOID) {
    g_hook_start_tick = GetTickCount();
    char log_path[MAX_PATH]{};
    snprintf(log_path, sizeof(log_path), "%s\\remymaster.log", g_dir.c_str());
    g_log = fopen(log_path, "w");
    if (!g_log) { signal_ready(); return 0; }

    g_base = reinterpret_cast<BYTE*>(GetModuleHandleA(nullptr));
    {
        // The media folder is wherever overlay.exe lives (the game may sit in a
        // Rat\ subfolder while the launcher lives one level up).
        char exe_path[MAX_PATH]{};
        GetModuleFileNameA(nullptr, exe_path, MAX_PATH);
        std::string e(exe_path);
        size_t p = e.find_last_of("\\/");
        g_game_dir = (p == std::string::npos) ? g_dir : e.substr(0, p);
    }
    logf("RemyMaster hook v0.14 starting");
    logf("module base = %p  game dir = %s  suite dir = %s", g_base, g_game_dir.c_str(), g_dir.c_str());

    // sanity: overlay.exe has PE header at base and expected size of image
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(g_base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        logf("FATAL not running inside overlay.exe");
        signal_ready();
        return 0;
    }
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(g_base + dos->e_lfanew);
    g_image_base = nt->OptionalHeader.ImageBase;
    g_image_size = nt->OptionalHeader.SizeOfImage;
    logf("size_of_image = 0x%lX (expected 0x45E000)", (unsigned long)g_image_size);

    char cfg_path[MAX_PATH]{};
    snprintf(cfg_path, sizeof(cfg_path), "%s\\remymaster.ini", g_dir.c_str());
    load_config(cfg_path);
    {
        // Debug-only override: the launcher rewrites remymaster.ini without unknown keys.
        { char envc[8]{}; if (GetEnvironmentVariableA("REMYMASTER_COMPAT", envc, sizeof(envc)) > 0) g_cfg.compat_mode = atoi(envc) ? 1 : 0; }
        char envbb[MAX_PATH]{};
        if (GetEnvironmentVariableA("REMYMASTER_BBDUMP", envbb, MAX_PATH) > 0) g_cfg.bbdump = envbb;
        char envsim[16]{};
        if (GetEnvironmentVariableA("REMYMASTER_PAD_SIM", envsim, sizeof(envsim)) > 0) g_sim_pad_a = atoi(envsim);
        if (g_sim_pad_a) logf("info  debug pad sim                  virtual XInput A pulse every 1500 ms");
        { char envt[8]{}; if (GetEnvironmentVariableA("REMYMASTER_TEST_TITLE_A", envt, sizeof(envt)) > 0 && atoi(envt) != 0) { g_test_title_a = 1; logf("info  test.title_a enabled"); } }
        char env2d[MAX_PATH]{};
        if (GetEnvironmentVariableA("REMYMASTER_2DDUMP", env2d, MAX_PATH) > 0) { g_twodump_dir = env2d; logf("info  tex2d dump dir                 %s", g_twodump_dir.c_str()); }
        char envhd2d[MAX_PATH]{};
        if (GetEnvironmentVariableA("REMYMASTER_HD2D", envhd2d, MAX_PATH) > 0) g_hd2d_dir = envhd2d;
        char envtex[MAX_PATH]{};
        if (GetEnvironmentVariableA("REMYMASTER_TEXDUMP", envtex, MAX_PATH) > 0) g_texdump_dir = envtex;
        if (GetEnvironmentVariableA("REMYMASTER_TEXDIR", envtex, MAX_PATH) > 0) g_texdir = envtex;
        if (!g_texdump_dir.empty()) logf("info  tex dump dir                   %s", g_texdump_dir.c_str());
        if (!g_texdir.empty()) logf("info  tex override dir               %s", g_texdir.c_str());
        // First-class HD texture pack: <suite>\_hd next to the launcher, on by
        // default (hd_textures=1 in remymaster.ini). Missing folder = silent
        // fallback to the original textures.
        if (g_texdir.empty() && g_cfg.hd_textures) {
            std::string cand = g_dir + "\\_hd";
            DWORD attr = GetFileAttributesA(cand.c_str());
            if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
                g_texdir = cand;
                logf("info  HD texture pack enabled        %s", g_texdir.c_str());
            } else {
                logf("info  HD texture pack                not installed (%s missing) - original textures", cand.c_str());
            }
        } else if (!g_cfg.hd_textures && g_texdir.empty()) {
            logf("info  HD texture pack                disabled in remymaster.ini");
        }
        // 2D / UI runtime texture pack: <suite>\_hd_2d next to the launcher, on
        // with the same hd_textures switch; REMYMASTER_HD2D=<dir> forces a folder.
        if (g_hd2d_dir.empty() && g_cfg.hd_textures) {
            std::string cand2 = g_dir + "\\_hd_2d";
            DWORD attr2 = GetFileAttributesA(cand2.c_str());
            if (attr2 != INVALID_FILE_ATTRIBUTES && (attr2 & FILE_ATTRIBUTE_DIRECTORY)) g_hd2d_dir = cand2;
        }
        if (!g_hd2d_dir.empty()) logf("info  2D texture pack enabled        %s", g_hd2d_dir.c_str());
        else if (g_cfg.hd_textures) logf("info  2D texture pack                not installed (_hd_2d missing) - original 2D art");
    }

    // ---- build fingerprint + site layout (multi-build support) ----
    {
        char overlay_path[MAX_PATH]{};
        snprintf(overlay_path, sizeof(overlay_path), "%s\\overlay.exe", g_game_dir.c_str());
        char sha[65]{};
        unsigned long long fsize = 0;
        const bool have_sha = rm_sha256_file(overlay_path, sha, &fsize);
        const RmKnownBuild* known = nullptr;
        if (have_sha) {
            for (int i = 0; i < kRmKnownBuildCount; ++i)
                if (kRmKnownBuilds[i].size == fsize && strcmp(kRmKnownBuilds[i].sha256, sha) == 0) { known = &kRmKnownBuilds[i]; break; }
        }
        const int layout_matches = rm_layout_matches(g_base, g_image_size);
        g_build_known = (known != nullptr) || (layout_matches == kRmSiteCount);
        for (int i = 0; i < kRmSiteCount; ++i) { g_site_rva[i] = kRmSites[i].rva; g_site_ok[i] = true; }
        if (known) {
            logf("build: %s (sha256 %s, %llu bytes)", known->label, sha, fsize);
        } else if (have_sha) {
            logf("build: hash not in tested list (sha256 %s, %llu bytes)", sha, fsize);
            logf("note  build check                    %d/%d patch sites match the verified layout at the expected RVAs", layout_matches, kRmSiteCount);
        } else {
            logf("build: overlay.exe hash unavailable; %d/%d patch sites match the verified layout at the expected RVAs", layout_matches, kRmSiteCount);
        }
        if (g_build_known) {
            if (!known) logf("info  build layout                same patch-site layout as the verified builds -> normal mode");
        } else if (!g_cfg.compat_mode) {
            logf("WARNING unknown build layout - all patches skipped, game runs vanilla");
            logf("note  build check                    run RemyMaster-Doctor.exe and share RemyMaster-diagnostics.txt so this build can be added");
            logf("done: 0 ok, 0 failed");
            logf("READY");
            signal_ready();
            HANDLE fth0 = CreateThread(nullptr, 0, focus_thread, nullptr, 0, nullptr);
            if (fth0) CloseHandle(fth0);
            Sleep(500);
            return 0;
        } else {
            // Opt-in compat mode: relocate every patch site by signature before
            // any bytes are written (signatures need the pristine image).
            g_compat_active = true;
            int reloc = 0, missing = 0;
            for (int i = 0; i < kRmSiteCount; ++i) {
                const RmSiteDef& s = kRmSites[i];
                if ((unsigned long)s.rva + s.sig_len <= g_image_size && rm_sig_matches(g_base + s.rva, &s)) continue;
                unsigned long found = 0;
                if (rm_scan_site_mem(g_base, g_image_size, &s, &found) == 1) {
                    g_site_rva[i] = found;
                    ++reloc;
                    logf("reloc %-26s rva 0x%06lX -> 0x%06lX (signature)", s.name, s.rva, found);
                } else {
                    g_site_ok[i] = false;
                    ++missing;
                    logf("FAIL  %-26s signature %s - site skipped", s.name,
                         rm_scan_site_mem(g_base, g_image_size, &s, &found) == 0 ? "not found" : "matches more than once");
                }
            }
            logf("info  compat_mode                  ON: relocated %d sites, %d skipped (experimental - report results)", reloc, missing);
        }
    }

    logf("config: mode=%s %dx%d fov=%d uncap_fps=%d fps_limit=%d far_view=%d fog=%d autosave=%d popup=%d console=%d no_bonks=%d shadow_fix=%d invert_y=%d cursor_fix=%d cursor_autohide=%d run_unfocused=%d hd_textures=%d vsync=%d aniso=%d fps_counter=%d text_scale=%.2f pad_cam_speed=%.2f pad_cam_invert_x=%d",
         g_cfg.mode.c_str(), g_cfg.width, g_cfg.height, g_cfg.fov, g_cfg.uncap_fps, g_cfg.fps_limit,
         g_cfg.far_view, g_cfg.fog, g_cfg.autosave, g_cfg.popup_menu, g_cfg.console, g_cfg.no_bonks, g_cfg.bugfix_shadows,
         g_cfg.invert_y, g_cfg.cursor_fix, g_cfg.cursor_autohide, g_cfg.run_unfocused, g_cfg.hd_textures,
         g_cfg.vsync, g_cfg.aniso, g_cfg.fps_counter, g_cfg.text_scale, g_cfg.pad_cam_speed, g_cfg.pad_cam_invert_x);

    const bool windowed_mode = (g_cfg.mode == "borderless" || g_cfg.mode == "windowed");
    int ok_count = 0, fail_count = 0;

    patch_display(ok_count, fail_count);
    patch_disc_free(ok_count, fail_count);
    patch_visuals(ok_count, fail_count);
    patch_misc(ok_count, fail_count);
    install_text_scale_hooks(ok_count, fail_count);
    if (g_cfg.console) patch_console(ok_count, fail_count);
    install_core_hooks(ok_count, fail_count, windowed_mode);

    // Frame limiter + per-frame fixups go through the real game device; install
    // the import hook before the game creates its device.
    if (g_cfg.fps_limit > 0) g_target_fps = static_cast<double>(g_cfg.fps_limit);
    if (install_d3d_hooks()) {
        ok_count++;
    } else {
        fail_count++;
    }

    logf("done: %d ok, %d failed", ok_count, fail_count);
    // Texture pipeline (extraction / HD override); diagnostic, opt-in via env.
    install_texture_hook();
    install_audio_hook();

    // DirectInput instrumentation is diagnostic; it does not count as a patch.
    install_dinput_hooks();
    install_inputmgr_hook();
    install_xinput_hook();
    install_action_eval_hook();
    logf("READY");

    signal_ready();

    // Bring the game window to the foreground once it exists so DirectInput
    // (foreground cooperative level) starts receiving keyboard/mouse input.
    HANDLE fth = CreateThread(nullptr, 0, focus_thread, nullptr, 0, nullptr);
    if (fth) CloseHandle(fth);

    // The launcher resumes the game's main thread once it sees the event; give
    // it a moment before this thread goes away.
    Sleep(500);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = module;
        DisableThreadLibraryCalls(module);
        char path[MAX_PATH]{};
        GetModuleFileNameA(module, path, MAX_PATH);
        std::string s(path);
        size_t p = s.find_last_of("\\/");
        g_dir = (p == std::string::npos) ? s : s.substr(0, p);
        HANDLE th = CreateThread(nullptr, 0, init_thread, nullptr, 0, nullptr);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
