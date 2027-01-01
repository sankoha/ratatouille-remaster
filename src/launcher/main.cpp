// RemyMaster launcher for Ratatouille PC (overlay.exe, 2007 build).
// A fully custom-drawn "Paris bistro" themed settings window: no native
// controls, GDI+ anti-aliased double-buffered painting, own dropdowns /
// slider / checkboxes. It edits remymaster.ini, then injects remymaster.dll
// into a suspended overlay.exe and shows the hook log live.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>
#include <algorithm>
#include "../common/rm_common.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "gdiplus.lib")

using namespace Gdiplus;

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------
static HINSTANCE g_inst = nullptr;
static HWND g_hwnd = nullptr;
static std::string g_dir;      // folder of RemyMaster.exe (ini, dll, log live here)
static std::string g_game_dir; // folder of overlay.exe (either g_dir or g_dir\Rat)
static std::wstring g_dir_w;   // wide version for GDI+ image paths

static Font* g_fTitle = nullptr;
static Font* g_fScript = nullptr;
static Font* g_fCardTitle = nullptr;
static Font* g_fBody = nullptr;
static Font* g_fBodyBold = nullptr;
static Font* g_fSmall = nullptr;
static Font* g_fSmallBold = nullptr;
static Font* g_fValue = nullptr;
static Font* g_fButton = nullptr;
static Font* g_fButtonSmall = nullptr;
static Font* g_fLog = nullptr;
static Font* g_fChip = nullptr;
static Font* g_fCaps = nullptr;
static Font* g_fDDItem = nullptr;
static Image* g_remy = nullptr;
static HICON g_icon = nullptr;

static const int W = 820, H = 862;

// Palette (bistro / cookbook)
static inline Color RGBA(int r, int g, int b, int a = 255) { return Color((BYTE)a, (BYTE)r, (BYTE)g, (BYTE)b); }
static const Color C_BANNER_A = RGBA(56, 11, 10);
static const Color C_BANNER_B = RGBA(138, 36, 25);
static const Color C_GOLD = RGBA(214, 168, 80);
static const Color C_GOLD_LIGHT = RGBA(243, 216, 152);
static const Color C_GOLD_DIM = RGBA(150, 116, 62);
static const Color C_BURG = RGBA(122, 28, 24);
static const Color C_RED = RGBA(170, 44, 30);
static const Color C_RED_LIGHT = RGBA(200, 64, 44);
static const Color C_CREAM = RGBA(252, 242, 222);
static const Color C_INK = RGBA(58, 38, 28);
static const Color C_MUTED = RGBA(132, 108, 82);
static const Color C_TAN = RGBA(170, 144, 100);
static const Color C_GREEN = RGBA(46, 110, 56);

struct Box { int x, y, w, h; };
static inline bool in_rect(const Box& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

struct Settings {
    std::string mode = "borderless";
    int width = 0, height = 0;
    int fov = 100;
    int uncap_fps = 1;
    int fps_limit = 165;
    int far_view = 1, fog = 1, autosave = 1, bugfix_shadows = 1, cursor_fix = 1;
    int invert_y = 0, no_bonks = 0, popup_menu = 0, console = 0;
    int run_unfocused = 1;
    int hd_textures = 1;
    int vsync = 0;
    int aniso = 1;
    int fps_counter = 1;
    int hq_audio = 1;          // preserved from INI (no checkbox, hook default on)
    float pad_cam_speed = 3.0f; // preserved from INI (no control, hook default 3.0)
    int pad_cam_invert_x = 1;   // preserved from INI (no control; 1 fixes the stock reversed horizontal pad camera)
    float text_scale = 1.0f;    // original engine text (2x glyph scaling broke fixed menu boxes: clipping + right shift)
    int compat_mode = 0;        // opt-in signature relocation on unknown overlay.exe builds
    int res_idx = 0;
};
static Settings g_s;

// Layout
static const Box rClose{778, 12, 28, 28};
static const Box rPresetCard{24, 600, 772, 42};
static const Box rPreset[3]{{150, 608, 108, 26}, {264, 608, 96, 26}, {366, 608, 88, 26}};
static const Box rPlay{24, 650, 260, 54};
static const Box rSave{298, 660, 128, 34};
static const Box rReset{434, 660, 112, 34};
static const Box rScaleWarn{40, 278, 352, 26};
static const Box rDDMode{210, 180, 182, 28};
static const Box rDDRes{210, 216, 182, 28};
static const Box rStepWM{96, 250, 24, 26}, rStepWP{172, 250, 24, 26}, rStepHM{218, 250, 24, 26}, rStepHP{294, 250, 24, 26};
static const Box rWval{122, 250, 48, 26}, rHval{244, 250, 48, 26};
static const Box rSlider{40, 370, 328, 34};
static const int SL_X0 = 56, SL_X1 = 356, SL_Y = 386, SL_MIN = 60, SL_MAX = 130;
static const Box rFovChip[3] = {{40, 420, 106, 24}, {155, 420, 106, 24}, {270, 420, 106, 24}};
static const Box rUncap{40, 498, 320, 26};
static const Box rFpsChip[5] = {{112, 540, 44, 24}, {162, 540, 42, 24}, {210, 540, 46, 24}, {262, 540, 44, 24}, {314, 540, 44, 24}};
static const int kFpsChipVal[5] = {0, 60, 120, 165, 240};
static const int CHK_X = 446, CHK_Y0 = 180, CHK_DY = 21; // first row must clear the card divider (y = card.y + 31)
static const int kChkCount = 15;
static const wchar_t* kChkLabel[kChkCount] = {
    L"HD texture pack (4\u00D7 upscale)", L"Far view distance + max LOD", L"Distance fog", L"Automatic saving",
    L"Shadow draw-order bugfix", L"Cursor fixes (clip + auto-hide)", L"Invert vertical look", L"Disable bonks",
    L"Developer pop-up menu", L"Developer console", L"Keep running when alt-tabbed",
    L"VSync (lock to display refresh)", L"16\u00D7 anisotropic filtering", L"In-game FPS counter",
    L"Compatibility mode (untested builds)"};
static int g_chk_dummy = 0;
static const Box rDiag{100, 716, 170, 18}; // "Save build report" link in the log header
static const wchar_t* kLauncherVer = L"v1.0";

// Build fingerprint state (multi-build support). The launcher reads overlay.exe
// once at startup to show the build verdict; "Save build report" writes the
// same kind of plain-text report as RemyMaster-Doctor.exe (hashes + site
// bytes only, never game files).
static RmBuildAnalysis g_build;
static bool g_build_checked = false;
static int g_build_kind = 0;          // 0 = missing/unreadable, 1 = verified build, 2 = same layout new hash, 3 = unknown layout
static std::wstring g_build_line = L"Build: checking overlay.exe ...";

// Hover / interaction ids
enum {
    H_NONE = 0, H_CLOSE, H_PLAY, H_SAVE, H_DDMODE, H_DDRES,
    H_STEP_WM, H_STEP_WP, H_STEP_HM, H_STEP_HP, H_SLIDER,
    H_CHK0,                     // H_CHK0 + 0..kChkCount-1
    H_FOV0 = H_CHK0 + kChkCount, // H_FOV0 + 0..2
    H_UNC = H_FOV0 + 3,
    H_FPS0 = H_UNC + 1,         // H_FPS0 + 0..4
    H_DIAG = H_FPS0 + 5,
    H_PRESET0 = H_DIAG + 1,     // H_PRESET0 + 0..2 (Performance / Balanced / Quality)
    H_RESET = H_PRESET0 + 3,    // profile reset button
    H_SCALEWARN = H_RESET + 1   // display-scaling warning line in the Display card
};
static int g_hover = H_NONE;
static int g_down = H_NONE;
static int g_dd = 0;       // 0 = closed, 1 = mode list open, 2 = resolution list open
static int g_dd_hover = -1;
static bool g_dragging = false;
static bool g_tracking_leave = false;

static std::wstring g_status = L"Ready when you are, chef.";
static int g_status_kind = 0; // 0 neutral, 1 good, 2 error
static std::wstring g_log_text;
static std::string g_last_log_raw;
static HANDLE g_proc = nullptr;
static DWORD g_pid = 0;
static std::string g_launch_msg;
static HANDLE g_launch_thread = nullptr;
static bool g_was_running_at_start = false;

static const wchar_t* kModeNames[3] = {L"Borderless", L"Windowed", L"Fullscreen"};
struct ResPreset { const wchar_t* label; const wchar_t* shortLabel; int w, h; };
static const ResPreset kRes[] = {
    {L"Desktop resolution (auto)", L"Desktop (auto)", 0, 0},
    {L"3840 \u00D7 2160  \u00B7  4K UHD 16:9", L"3840 \u00D7 2160  (4K)", 3840, 2160},
    {L"3440 \u00D7 1440  \u00B7  21:9 ultrawide", L"3440 \u00D7 1440  (21:9)", 3440, 1440},
    {L"2560 \u00D7 1440  \u00B7  16:9", L"2560 \u00D7 1440  (16:9)", 2560, 1440},
    {L"1920 \u00D7 1080  \u00B7  16:9", L"1920 \u00D7 1080  (16:9)", 1920, 1080},
    {L"1600 \u00D7 900  \u00B7  16:9", L"1600 \u00D7 900  (16:9)", 1600, 900},
    {L"1280 \u00D7 720  \u00B7  16:9", L"1280 \u00D7 720  (16:9)", 1280, 720},
    {L"Custom size", L"Custom", 0, 0},
};
static const int kResCount = 8, kResCustom = 7;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------
static std::string exe_dir() {
    char path[MAX_PATH]{};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string s(path);
    size_t p = s.find_last_of("\\/");
    return p == std::string::npos ? s : s.substr(0, p);
}
static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return {};
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
static std::wstring widen(const std::string& s) {
    std::wstring w;
    w.reserve(s.size());
    for (char c : s) w += (wchar_t)(unsigned char)c;
    return w;
}
static void set_status(const std::wstring& s, int kind = 0) {
    g_status = s;
    g_status_kind = kind;
    if (g_hwnd) InvalidateRect(g_hwnd, nullptr, FALSE);
}
static bool file_exists(const std::string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

// ---------------------------------------------------------------------------
// INI
// ---------------------------------------------------------------------------
static void load_ini(Settings& s) {
    FILE* f = fopen((g_dir + "\\remymaster.ini").c_str(), "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        std::string t = trim(line);
        if (t.empty() || t[0] == ';' || t[0] == '#' || t[0] == '[') continue;
        size_t eq = t.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(t.substr(0, eq));
        std::string v = trim(t.substr(eq + 1));
        size_t c = v.find_first_of(";#");
        if (c != std::string::npos) v = trim(v.substr(0, c));
        std::transform(k.begin(), k.end(), k.begin(), [](unsigned char ch) { return (char)tolower(ch); });
        if (k == "mode") s.mode = v;
        else if (k == "width") s.width = atoi(v.c_str());
        else if (k == "height") s.height = atoi(v.c_str());
        else if (k == "fov") s.fov = atoi(v.c_str());
        else if (k == "uncap_fps") s.uncap_fps = atoi(v.c_str());
        else if (k == "fps_limit") s.fps_limit = atoi(v.c_str());
        else if (k == "far_view") s.far_view = atoi(v.c_str());
        else if (k == "fog") s.fog = atoi(v.c_str());
        else if (k == "autosave") s.autosave = atoi(v.c_str());
        else if (k == "popup_menu") s.popup_menu = atoi(v.c_str());
        else if (k == "console") s.console = atoi(v.c_str());
        else if (k == "no_bonks") s.no_bonks = atoi(v.c_str());
        else if (k == "bugfix_shadows") s.bugfix_shadows = atoi(v.c_str());
        else if (k == "invert_y") s.invert_y = atoi(v.c_str());
        else if (k == "cursor_fix" || k == "cursor_autohide") s.cursor_fix = atoi(v.c_str()) ? 1 : 0;
        else if (k == "run_unfocused") s.run_unfocused = atoi(v.c_str());
        else if (k == "hd_textures") s.hd_textures = atoi(v.c_str());
        else if (k == "vsync") s.vsync = atoi(v.c_str());
        else if (k == "aniso") s.aniso = atoi(v.c_str());
        else if (k == "fps_counter") s.fps_counter = atoi(v.c_str());
        else if (k == "hq_audio") s.hq_audio = atoi(v.c_str());
        else if (k == "pad_cam_speed") s.pad_cam_speed = static_cast<float>(atof(v.c_str()));
        else if (k == "pad_cam_invert_x") s.pad_cam_invert_x = atoi(v.c_str()) ? 1 : 0;
        else if (k == "compat_mode") s.compat_mode = atoi(v.c_str()) ? 1 : 0;
        else if (k == "text_scale") { /* ignored: 2x text overflowed the fixed menu boxes */ }
    }
    fclose(f);
    s.text_scale = 1.0f; // always original engine text size and layout
}

static void sync_res_idx(Settings& s) {
    int sel = kResCustom;
    for (int i = 0; i < kResCustom; ++i)
        if (kRes[i].w == s.width && kRes[i].h == s.height) { sel = i; break; }
    s.res_idx = sel;
}

static bool save_ini(const Settings& s) {
    FILE* f = fopen((g_dir + "\\remymaster.ini").c_str(), "w");
    if (!f) return false;
    fprintf(f,
        "; RemyMaster configuration - written by the RemyMaster launcher.\n"
        "; You can edit this file by hand; the launcher reads it on start.\n"
        "\n"
        "; borderless | windowed | fullscreen\n"
        "mode=%s\n"
        "; 0 = desktop size. 3840x2160 = 4K UHD 16:9, 3440x1440 = 21:9, 2560x1440 = 16:9.\n"
        "width=%d\n"
        "height=%d\n"
        "; Field of view in degrees: 95 = original, 100 = 16:9, 112 = 21:9 Hor+.\n"
        "fov=%d\n"
        "; Remove the engine's frame cap (1 = on).\n"
        "uncap_fps=%d\n"
        "; Frame limiter, 0 = unlimited.\n"
        "fps_limit=%d\n"
        "; Far view distance, culling off, max LOD.\n"
        "far_view=%d\n"
        "fog=%d\n"
        "autosave=%d\n"
        "popup_menu=%d\n"
        "console=%d\n"
        "no_bonks=%d\n"
        "bugfix_shadows=%d\n"
        "invert_y=%d\n"
        "; Cursor fixes: confine the cursor to the window in borderless and hide the OS\n"
        "; cursor during gameplay; the game draws its own menu pointer (1 = on).\n"
        "cursor_fix=%d\n"
        "cursor_autohide=%d\n"
        "; Keep the game running when alt-tabbed (1 = on).\n"
        "run_unfocused=%d\n"
        "; HD texture pack: 4x upscaled textures from the _hd folder (1 = on).\n"
        "hd_textures=%d\n"
        "; VSync: present on display refresh (1 = on), 0 = immediate.\n"
        "vsync=%d\n"
        "; Force 16x anisotropic texture filtering (1 = on).\n"
        "aniso=%d\n"
        "; In-game FPS counter overlay, top-left corner (1 = on).\n"
        "fps_counter=%d\n"
        "; In-game audio remaster from _extras\\audio_hq (1 = on).\n"
        "hq_audio=%d\n"
        "; Gamepad camera (right stick) speed multiplier.\n"
        "pad_cam_speed=%.2f\n"
        "; Gamepad horizontal camera: 1 = swap left/right (fixes the stock reversed turn).\n"
        "pad_cam_invert_x=%d\n"
        "; UI text size: keep 1.00 (original engine layout). Values above 1 scale glyphs without\n"
        "; reflowing the fixed menu boxes, so menu text clips and drifts to the right.\n"
        "text_scale=%.2f\n"
        "; Compatibility mode: experimental signature relocation for untested overlay.exe builds.\n"
        "; On the verified 2007 PC builds (or a copy with the same layout) this has no effect.\n"
        "compat_mode=%d\n",
        s.mode == "windowed" ? "windowed" : (s.mode == "fullscreen" ? "fullscreen" : "borderless"),
        s.width, s.height, s.fov, s.uncap_fps ? 1 : 0, std::max(0, s.fps_limit),
        s.far_view ? 1 : 0, s.fog ? 1 : 0, s.autosave ? 1 : 0, s.popup_menu ? 1 : 0,
        s.console ? 1 : 0, s.no_bonks ? 1 : 0, s.bugfix_shadows ? 1 : 0, s.invert_y ? 1 : 0,
        s.cursor_fix ? 1 : 0, s.cursor_fix ? 1 : 0, s.run_unfocused ? 1 : 0, s.hd_textures ? 1 : 0,
        s.vsync ? 1 : 0, s.aniso ? 1 : 0, s.fps_counter ? 1 : 0, s.hq_audio ? 1 : 0, s.pad_cam_speed,
        s.pad_cam_invert_x ? 1 : 0, s.text_scale,
        s.compat_mode ? 1 : 0);
    fclose(f);
    return true;
}

static int mode_index(const Settings& s) { return s.mode == "windowed" ? 1 : (s.mode == "fullscreen" ? 2 : 0); }
static int* chk_field(int i) {
    switch (i) {
    case 0: return &g_s.hd_textures;
    case 1: return &g_s.far_view;
    case 2: return &g_s.fog;
    case 3: return &g_s.autosave;
    case 4: return &g_s.bugfix_shadows;
    case 5: return &g_s.cursor_fix;
    case 6: return &g_s.invert_y;
    case 7: return &g_s.no_bonks;
    case 8: return &g_s.popup_menu;
    case 9: return &g_s.console;
    case 10: return &g_s.run_unfocused;
    case 11: return &g_s.vsync;
    case 12: return &g_s.aniso;
    case 13: return &g_s.fps_counter;
    case 14: return &g_s.compat_mode;
    default: return &g_chk_dummy;
    }
}
static bool chk_is_on(int i) {
    return *chk_field(i) != 0;
}

// ---------------------------------------------------------------------------
// Quick presets + profile reset
// ---------------------------------------------------------------------------
// Presets only touch the option groups that belong together; window mode,
// resolution, FOV, saving and the gamepad options are left alone.
static void apply_preset(int p) {
    if (p == 0) {            // Performance: original textures, shorter view, unlimited FPS
        g_s.hd_textures = 0; g_s.far_view = 0; g_s.aniso = 0;
        g_s.uncap_fps = 1; g_s.fps_limit = 0; g_s.vsync = 0;
    } else if (p == 1) {     // Balanced (launcher defaults): HD art on, 165 FPS limiter
        g_s.hd_textures = 1; g_s.far_view = 1; g_s.aniso = 1;
        g_s.uncap_fps = 1; g_s.fps_limit = 165; g_s.vsync = 0;
    } else {                 // Quality: HD art, max LOD, VSync, uncapped
        g_s.hd_textures = 1; g_s.far_view = 1; g_s.aniso = 1;
        g_s.uncap_fps = 1; g_s.fps_limit = 0; g_s.vsync = 1;
    }
}
static int active_preset(const Settings& s) {
    if (!s.hd_textures && !s.far_view && !s.aniso && s.uncap_fps && s.fps_limit == 0 && !s.vsync) return 0;
    if (s.hd_textures && s.far_view && s.aniso && s.uncap_fps && s.fps_limit == 165 && !s.vsync) return 1;
    if (s.hd_textures && s.far_view && s.aniso && s.uncap_fps && s.fps_limit == 0 && s.vsync) return 2;
    return -1;
}
static void reset_profile(Settings& s) {
    s = Settings();
    s.text_scale = 1.0f;
    sync_res_idx(s);
}

// ---------------------------------------------------------------------------
// Display scaling check
// ---------------------------------------------------------------------------
// The launcher is DPI-aware (SetProcessDPIAware), so GetSystemMetrics returns
// the real panel pixels. The 2007 game is not DPI-aware: in "Desktop (auto)"
// Windows hands it the virtualised (scaled) desktop instead, e.g. 2560x1440
// on a 3840x2160 panel at 150%. Warn about that and offer the full panel size.
static int g_force_scale_pct = 0; // REMYMASTER_UI_DUMP_SCALE: simulate scaling in UI dumps
struct DeskInfo { int phys_w, phys_h, scale_pct, game_w, game_h; };
static DeskInfo get_desk_info() {
    DeskInfo d{};
    d.phys_w = GetSystemMetrics(SM_CXSCREEN);
    d.phys_h = GetSystemMetrics(SM_CYSCREEN);
    int dpi = 0;
    typedef UINT(WINAPI * GetDpiForSystemFn)();
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    GetDpiForSystemFn fn = u32 ? reinterpret_cast<GetDpiForSystemFn>(GetProcAddress(u32, "GetDpiForSystem")) : nullptr;
    if (fn) dpi = (int)fn();
    if (dpi <= 0) {
        HDC dc = GetDC(nullptr);
        dpi = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
        if (dc) ReleaseDC(nullptr, dc);
    }
    if (dpi <= 0) dpi = 96;
    int scale = MulDiv(100, dpi, 96);
    if (scale < 100) scale = 100;
    if (g_force_scale_pct >= 100) scale = g_force_scale_pct;
    d.scale_pct = scale;
    d.game_w = MulDiv(d.phys_w, 100, scale);
    d.game_h = MulDiv(d.phys_h, 100, scale);
    return d;
}
static bool desktop_shrunk(const DeskInfo& d) {
    return d.scale_pct >= 110 && (d.game_w + 8 < d.phys_w || d.game_h + 8 < d.phys_h);
}

// ---------------------------------------------------------------------------
// Build fingerprint + diagnostics report
// ---------------------------------------------------------------------------
static void check_build() {
    g_build_checked = true;
    g_build_kind = 0;
    const std::string exe = g_game_dir.empty() ? std::string() : g_game_dir + "\\overlay.exe";
    if (exe.empty() || !file_exists(exe)) {
        g_build_line = L"Build: overlay.exe not found";
        return;
    }
    if (!rm_analyze_file(exe.c_str(), &g_build)) {
        g_build_line = L"Build: overlay.exe unreadable - see doctor";
        return;
    }
    if (g_build.known_idx >= 0) {
        g_build_kind = 1;
        wchar_t buf[160];
        const std::wstring wl = widen(g_build.label);
        swprintf(buf, 160, L"Build verified: %ls (%d/%d sites)", wl.c_str(), g_build.sites_at_rva, g_build.sites_total);
        g_build_line = buf;
    } else if (g_build.layout == 2) {
        g_build_kind = 2;
        g_build_line = L"Build: verified layout, untested file hash";
    } else {
        g_build_kind = 3;
        wchar_t buf[160];
        swprintf(buf, 160, L"Build: unknown layout (%d/%d) - vanilla safe mode", g_build.sites_at_rva, g_build.sites_total);
        g_build_line = buf;
    }
}
static bool save_build_report(std::string& err, std::string& out_path) {
    out_path = g_dir + "\\RemyMaster-diagnostics.txt";
    if (!g_build_checked) check_build();
    if (g_build_kind == 0) { err = g_build.error[0] ? g_build.error : "overlay.exe was not found"; return false; }
    FILE* f = fopen(out_path.c_str(), "wb");
    if (!f) { err = "cannot write " + out_path; return false; }
    SYSTEMTIME st{}; GetLocalTime(&st);
    char self[MAX_PATH]{}; GetModuleFileNameA(nullptr, self, MAX_PATH);
    char self_sha[65]{}; unsigned long long self_size = 0;
    rm_sha256_file(self, self_sha, &self_size);
    OSVERSIONINFOA os{}; os.dwOSVersionInfoSize = sizeof(os); GetVersionExA(&os);
    fprintf(f, "RemyMaster build report (launcher)\n");
    fprintf(f, "Generated: %04d-%02d-%02d %02d:%02d:%02d (local time)\n", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    fprintf(f, "Launcher:  RemyMaster.exe v1.0 (RemyMaster 1.4) (%llu bytes, sha256 %s)\n", self_size, self_sha);
    fprintf(f, "System:    Windows %lu.%lu build %lu  |  desktop %dx%d\n", os.dwMajorVersion, os.dwMinorVersion, os.dwBuildNumber, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    fprintf(f, "Suite dir: %s\n", g_dir.c_str());
    fprintf(f, "Game dir:  %s\n", g_game_dir.c_str());
    fprintf(f, "\n== GAME BUILD ==\n");
    fprintf(f, "  file: %s\\overlay.exe\n", g_game_dir.c_str());
    fprintf(f, "  size: %llu bytes   sha256: %s\n", g_build.file_size, g_build.sha256);
    fprintf(f, "  PE: image base 0x%08lX, size_of_image 0x%lX, timestamp 0x%08lX, checksum 0x%08lX\n",
            (unsigned long)g_build.pe.image_base, (unsigned long)g_build.pe.size_of_image, (unsigned long)g_build.pe.timestamp, (unsigned long)g_build.pe.checksum);
    fprintf(f, "  sites: %d/%d match the verified layout at the expected RVAs (%d/%d have a unique signature elsewhere)\n",
            g_build.sites_at_rva, g_build.sites_total, g_build.sites_relocatable, g_build.sites_total);
    char verdict[320]{};
    if (g_build_kind == 1) snprintf(verdict, sizeof(verdict), "VERIFIED BUILD - %s", g_build.label);
    else if (g_build_kind == 2) snprintf(verdict, sizeof(verdict), "SAME PATCH-SITE LAYOUT AS THE VERIFIED BUILDS (file hash differs) - patches enabled");
    else snprintf(verdict, sizeof(verdict), "UNKNOWN BUILD LAYOUT - runs vanilla by default; enable Compatibility mode to try signature relocation, or share this report");
    fprintf(f, "  VERDICT: %s\n", verdict);
    if (g_build_kind != 1 || g_build.sites_at_rva < g_build.sites_total) {
        fprintf(f, "  sites that do NOT match the verified RVA:\n");
        for (int i = 0; i < g_build.sites_total; ++i) {
            if (g_build.checks[i].at_rva) continue;
            const RmSiteDef& s = kRmSites[i];
            if (g_build.checks[i].scan_hits == 1)
                fprintf(f, "    %-26s verified rva 0x%06lX -> signature found once at 0x%06lX\n", s.name, (unsigned long)s.rva, g_build.checks[i].found_rva);
            else
                fprintf(f, "    %-26s verified rva 0x%06lX -> no unique signature (%d hits elsewhere)\n", s.name, (unsigned long)s.rva, (int)g_build.checks[i].scan_hits);
        }
    }
    fprintf(f, "\n== INSTALLED FILES ==\n");
    const char* files[] = {"remymaster.dll", "RemyMaster-Doctor.exe", "remymaster.ini", "remymaster-art.png"};
    for (const char* fn : files) {
        const std::string p = g_dir + "\\" + fn;
        if (!file_exists(p)) { fprintf(f, "  %-28s MISSING\n", fn); continue; }
        char sha[65]{}; unsigned long long sz = 0;
        if (rm_sha256_file(p.c_str(), sha, &sz)) fprintf(f, "  %-28s %llu bytes  sha256 %s\n", fn, sz, sha);
        else fprintf(f, "  %-28s unreadable\n", fn);
    }
    const char* dirs[] = {"_hd", "_hd_2d", "_extras\\audio_hq", "_bink_proxy"};
    for (const char* dn : dirs) {
        DWORD at = GetFileAttributesA((g_dir + "\\" + dn).c_str());
        fprintf(f, "  %-28s %s\n", dn, (at != INVALID_FILE_ATTRIBUTES && (at & FILE_ATTRIBUTE_DIRECTORY)) ? "present" : "not installed");
    }
    fprintf(f, "  rat\\binkw32_orig.dll         %s\n", file_exists(g_game_dir + "\\binkw32_orig.dll") ? "present (original Bink backup)" : "not present");
    fprintf(f, "  compatibility mode (ini)     %s\n", g_s.compat_mode ? "ON (experimental)" : "off");
    fprintf(f, "\nThis report contains only hashes, file sizes and patch-site signatures; no game files.\n");
    fclose(f);
    return true;
}

// ---------------------------------------------------------------------------
// GDI+ primitives
// ---------------------------------------------------------------------------
static void round_path(GraphicsPath& p, float x, float y, float w, float h, float r) {
    float d = r * 2.0f;
    if (r <= 0.01f) { p.AddRectangle(RectF(x, y, w, h)); return; }
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}
static void fill_round(Graphics& g, float x, float y, float w, float h, float r, const Color& c) {
    GraphicsPath p; round_path(p, x, y, w, h, r);
    SolidBrush b(c);
    g.FillPath(&b, &p);
}
static void fill_round_grad(Graphics& g, float x, float y, float w, float h, float r, const Color& c1, const Color& c2) {
    GraphicsPath p; round_path(p, x, y, w, h, r);
    LinearGradientBrush b(PointF(x, y), PointF(x, y + h), c1, c2);
    g.FillPath(&b, &p);
}
static void stroke_round(Graphics& g, float x, float y, float w, float h, float r, const Color& c, float width) {
    float i = width * 0.5f;
    GraphicsPath p; round_path(p, x + i, y + i, w - width, h - width, std::max(0.0f, r - i));
    Pen pen(c, width);
    g.DrawPath(&pen, &p);
}
static void fill_circle(Graphics& g, float cx, float cy, float r, const Color& c) {
    SolidBrush b(c);
    g.FillEllipse(&b, cx - r, cy - r, r * 2, r * 2);
}
static void dtext(Graphics& g, const std::wstring& s, Font* f, const Color& c, float x, float y, float w, float h,
                  StringAlignment ha = StringAlignmentNear, StringAlignment va = StringAlignmentCenter, bool ellipsis = false) {
    if (s.empty()) return;
    StringFormat sf;
    sf.SetAlignment(ha);
    sf.SetLineAlignment(va);
    sf.SetFormatFlags(StringFormatFlagsNoWrap);
    if (ellipsis) sf.SetTrimming(StringTrimmingEllipsisCharacter);
    RectF r(x, y, w, h);
    SolidBrush b(c);
    g.DrawString(s.c_str(), (INT)s.size(), f, r, &sf, &b);
}

// ---------------------------------------------------------------------------
// Theme widgets
// ---------------------------------------------------------------------------
static void draw_card(Graphics& g, const Box& r, const std::wstring& title) {
    fill_round(g, r.x + 1.0f, r.y + 3.0f, (float)r.w, (float)r.h, 12, RGBA(120, 96, 56, 34));
    fill_round_grad(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, RGBA(255, 252, 246), RGBA(250, 243, 229));
    stroke_round(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, 12, RGBA(204, 178, 128), 1.2f);
    {
        float cx = r.x + 22.0f, cy = r.y + 15.5f, d = 7.0f;
        PointF pts[4] = {PointF(cx, cy - d), PointF(cx + d, cy), PointF(cx, cy + d), PointF(cx - d, cy)};
        SolidBrush gb(RGBA(222, 178, 92));
        Pen gp(RGBA(150, 116, 62), 1.0f);
        g.FillPolygon(&gb, pts, 4);
        g.DrawPolygon(&gp, pts, 4);
    }
    dtext(g, title, g_fCardTitle, C_BURG, (float)r.x + 35.0f, (float)r.y + 5.5f, (float)r.w - 48.0f, 20.0f, StringAlignmentNear, StringAlignmentCenter);
    Pen lp(RGBA(226, 203, 162), 1.0f);
    g.DrawLine(&lp, (float)r.x + 14.0f, (float)r.y + 31.0f, (float)(r.x + r.w - 14), (float)r.y + 31.0f);
}

static void draw_check_mark(Graphics& g, float bx, float by, const Color& c) {
    Pen pen(c, 2.2f);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    pen.SetLineJoin(LineJoinRound);
    PointF pts[3] = {PointF(bx + 4.5f, by + 9.4f), PointF(bx + 7.9f, by + 13.0f), PointF(bx + 14.3f, by + 6.0f)};
    g.DrawLines(&pen, pts, 3);
}
static void draw_checkbox_at(Graphics& g, float bx, float by, bool on, bool hov) {
    if (on) {
        fill_round_grad(g, bx, by, 18.0f, 18.0f, 4.5f, hov ? RGBA(206, 72, 48) : RGBA(174, 46, 32), hov ? RGBA(160, 40, 28) : RGBA(130, 28, 22));
        stroke_round(g, bx, by, 18.0f, 18.0f, 4.5f, C_GOLD, 1.2f);
        draw_check_mark(g, bx, by, C_CREAM);
    } else {
        fill_round(g, bx, by, 18.0f, 18.0f, 4.5f, hov ? RGBA(255, 247, 230) : RGBA(255, 252, 246));
        stroke_round(g, bx, by, 18.0f, 18.0f, 4.5f, hov ? C_RED : C_TAN, 1.1f);
    }
}
static void draw_checkbox(Graphics& g, int idx) {
    float bx = (float)CHK_X, by = (float)(CHK_Y0 + idx * CHK_DY);
    bool hov = (g_hover == H_CHK0 + idx);
    draw_checkbox_at(g, bx, by, chk_is_on(idx), hov);
    dtext(g, kChkLabel[idx], g_fBody, hov ? C_BURG : C_INK, bx + 29.0f, by - 3.0f, 320.0f, 24.0f, StringAlignmentNear, StringAlignmentCenter);
}

static void draw_dropdown(Graphics& g, const Box& r, const std::wstring& text, bool hover, bool open) {
    bool hot = hover || open;
    fill_round(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, 7.0f, hot ? RGBA(255, 247, 231) : RGBA(255, 252, 246));
    stroke_round(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, 7.0f, hot ? C_RED : RGBA(170, 144, 100), 1.2f);
    dtext(g, text, g_fBody, C_INK, (float)r.x + 12.0f, (float)r.y - 1.0f, (float)r.w - 36.0f, (float)r.h, StringAlignmentNear, StringAlignmentCenter, true);
    Pen pen(C_BURG, 2.0f);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    float cx = r.x + r.w - 17.0f, cy = r.y + r.h * 0.5f;
    PointF pts[3] = {PointF(cx - 4.5f, cy - 2.2f), PointF(cx, cy + 2.6f), PointF(cx + 4.5f, cy - 2.2f)};
    g.DrawLines(&pen, pts, 3);
}

struct DdItem { std::wstring text; };
static Box dd_list_rect() {
    if (g_dd == 1) return {rDDMode.x, rDDMode.y + rDDMode.h + 3, rDDMode.w, 3 * 26 + 8};
    return {rDDRes.x, rDDRes.y + rDDRes.h + 3, 256, kResCount * 26 + 8};
}
static void draw_dropdown_list(Graphics& g, const std::vector<std::wstring>& items, int sel) {
    Box lr = dd_list_rect();
    fill_round(g, lr.x + 2.0f, lr.y + 3.0f, (float)lr.w, (float)lr.h, 9.0f, RGBA(120, 96, 56, 60));
    fill_round(g, (float)lr.x, (float)lr.y, (float)lr.w, (float)lr.h, 9.0f, RGBA(255, 251, 243));
    stroke_round(g, (float)lr.x, (float)lr.y, (float)lr.w, (float)lr.h, 9.0f, C_BURG, 1.2f);
    for (int i = 0; i < (int)items.size(); ++i) {
        float ix = lr.x + 4.0f, iy = lr.y + 4.0f + i * 26.0f, iw = lr.w - 8.0f, ih = 26.0f;
        bool hov = (i == g_dd_hover);
        if (hov) fill_round(g, ix, iy, iw, ih, 5.0f, C_BURG);
        if (i == sel && !hov) {
            Pen pn(C_GOLD, 2.2f);
            pn.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
            pn.SetLineJoin(LineJoinRound);
            PointF pts[3] = {PointF(ix + 8.0f, iy + 13.0f), PointF(ix + 11.5f, iy + 16.5f), PointF(ix + 18.0f, iy + 8.5f)};
            g.DrawLines(&pn, pts, 3);
        }
        dtext(g, items[i], g_fDDItem, hov ? C_CREAM : (i == sel ? C_BURG : C_INK), ix + 26.0f, iy - 1.0f, iw - 30.0f, ih, StringAlignmentNear, StringAlignmentCenter, true);
    }
}

static void draw_chip(Graphics& g, const Box& r, const std::wstring& text, bool selected, bool hover) {
    float rad = r.h * 0.5f;
    if (selected) {
        fill_round_grad(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, rad, hover ? C_RED_LIGHT : C_RED, hover ? RGBA(150, 36, 26) : RGBA(122, 26, 20));
        stroke_round(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, rad, C_GOLD, 1.2f);
    } else {
        fill_round(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, rad, hover ? RGBA(255, 246, 228) : RGBA(255, 252, 246));
        stroke_round(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, rad, hover ? C_RED : C_TAN, 1.1f);
    }
    dtext(g, text, g_fChip, selected ? C_CREAM : (hover ? C_BURG : C_INK), (float)r.x, (float)r.y - 1.0f, (float)r.w, (float)r.h, StringAlignmentCenter, StringAlignmentCenter);
}

static void draw_step(Graphics& g, const Box& r, const wchar_t* sign, bool hover) {
    if (hover) fill_round_grad(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, 6.0f, C_RED_LIGHT, RGBA(136, 32, 24));
    else fill_round(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, 6.0f, RGBA(248, 240, 224));
    stroke_round(g, (float)r.x, (float)r.y, (float)r.w, (float)r.h, 6.0f, hover ? C_GOLD : RGBA(176, 150, 106), 1.1f);
    dtext(g, sign, g_fBodyBold, hover ? C_CREAM : C_BURG, (float)r.x, (float)r.y - 1.0f, (float)r.w, (float)r.h, StringAlignmentCenter, StringAlignmentCenter);
}

static int slider_x(int v) {
    v = std::clamp(v, SL_MIN, SL_MAX);
    return SL_X0 + (v - SL_MIN) * (SL_X1 - SL_X0) / (SL_MAX - SL_MIN);
}

// ---------------------------------------------------------------------------
// Chef's-seal medallion (Remy inside a gold ring). Drawn supersampled at 4x
// into an offscreen ARGB bitmap once, then downscaled into the banner, so the
// ring outlines and Remy's silhouette stay smooth instead of stair-stepping.
// ---------------------------------------------------------------------------
static Bitmap* g_medal = nullptr;
static void draw_medallion(Graphics& g, Image* remy, float cx, float cy, float R) {
    const float pad = 10.0f;
    const float SS = 4.0f;
    const float span = (R + pad) * 2.0f;
    const int size = (int)(span * SS + 0.5f);
    if (!g_medal) {
        g_medal = new Bitmap(size, size, PixelFormat32bppPARGB);
        if (g_medal->GetLastStatus() != Ok) { delete g_medal; g_medal = nullptr; return; }
        Graphics tg(g_medal);
        tg.SetSmoothingMode(SmoothingModeAntiAlias);
        tg.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        tg.SetPixelOffsetMode(PixelOffsetModeHighQuality);
        tg.SetCompositingQuality(CompositingQualityHighQuality);
        tg.Clear(Color(0, 0, 0, 0));
        Matrix m;
        m.Scale(SS, SS);
        m.Translate(-(cx - R - pad), -(cy - R - pad));
        tg.SetTransform(&m);

        fill_circle(tg, cx + 1.0f, cy + 3.0f, R + 1.5f, RGBA(18, 5, 4, 100));
        {
            LinearGradientBrush gb(PointF(cx, cy - R), PointF(cx, cy + R), RGBA(246, 222, 162), RGBA(188, 138, 62));
            tg.FillEllipse(&gb, cx - R, cy - R, R * 2, R * 2);
        }
        {
            LinearGradientBrush plate(PointF(cx, cy - R + 5.0f), PointF(cx, cy + R - 5.0f), RGBA(255, 250, 238), RGBA(230, 210, 170));
            tg.FillEllipse(&plate, cx - R + 5.0f, cy - R + 5.0f, (R - 5.0f) * 2, (R - 5.0f) * 2);
        }
        // Remy clipped to the inner plate
        GraphicsPath clip;
        clip.AddEllipse(cx - R + 6.0f, cy - R + 6.0f, (R - 6.0f) * 2, (R - 6.0f) * 2);
        tg.SetClip(&clip, CombineModeReplace);
        ImageAttributes ia;
        ia.SetWrapMode(WrapModeTileFlipXY);
        tg.DrawImage(remy, RectF(cx - 46.0f, cy - 50.0f, 95.0f, 95.0f), 0.0f, 0.0f, (float)remy->GetWidth(), (float)remy->GetHeight(), UnitPixel, &ia);
        tg.ResetClip();
        Pen inner(RGBA(150, 116, 62), 1.5f);
        tg.DrawEllipse(&inner, cx - R + 5.0f, cy - R + 5.0f, (R - 5.0f) * 2, (R - 5.0f) * 2);
        Pen outer(RGBA(38, 11, 9), 2.0f);
        tg.DrawEllipse(&outer, cx - R - 0.8f, cy - R - 0.8f, (R + 0.8f) * 2, (R + 0.8f) * 2);
        // specular highlight on the gold ring (top-left)
        Pen hi(RGBA(255, 244, 210, 130), 1.8f);
        tg.DrawArc(&hi, cx - R + 2.2f, cy - R + 2.2f, (R - 2.2f) * 2, (R - 2.2f) * 2, 196.0f, 56.0f);
        tg.Flush(FlushIntentionSync);
    }
    ImageAttributes ia;
    ia.SetWrapMode(WrapModeTileFlipXY);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.DrawImage(g_medal, RectF(cx - R - pad, cy - R - pad, span, span), 0.0f, 0.0f, (float)size, (float)size, UnitPixel, &ia);
}

// ---------------------------------------------------------------------------
// Paint
// ---------------------------------------------------------------------------
static void paint(HDC hdc) {
    Graphics g(hdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    // Grayscale anti-aliasing (not ClearType): smooth on every display and
    // independent of the Windows "smooth edges of screen fonts" setting, so the
    // launcher text stays clean even with performance-tuned visual effects.
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.SetCompositingQuality(CompositingQualityHighQuality);

    // ---- parchment background ----
    {
        LinearGradientBrush bg(PointF(0, 132), PointF(0, (float)H), RGBA(252, 246, 234), RGBA(234, 217, 186));
        g.FillRectangle(&bg, 0, 132, W, H - 132);
    }

    // ---- banner ----
    {
        LinearGradientBrush b1(PointF(0, 0), PointF((float)W, 0), C_BANNER_A, C_BANNER_B);
        g.FillRectangle(&b1, 0, 0, W, 132);
        LinearGradientBrush b2(PointF(0, 0), PointF(0, 132), RGBA(0, 0, 0, 0), RGBA(20, 6, 2, 46));
        g.FillRectangle(&b2, 0, 0, W, 132);
        // warm glow behind Remy
        for (int i = 0; i < 7; ++i) {
            float rr = 70.0f - i * 6.0f;
            SolidBrush glow(RGBA(255, 208, 130, 8 + i * 4));
            g.FillEllipse(&glow, 84.0f - rr, 66.0f - rr, rr * 2, rr * 2);
        }
        // bottom rules: gold + dark trim
        SolidBrush gold(C_GOLD); g.FillRectangle(&gold, 0, 125, W, 2);
        SolidBrush goldL(C_GOLD_LIGHT); g.FillRectangle(&goldL, 0, 125, W, 1);
        SolidBrush trim(RGBA(88, 20, 14)); g.FillRectangle(&trim, 0, 127, W, 5);
    }
    if (g_remy) {
        // Round "chef's seal" logo: Remy inside a gold ring on a cream plate.
        draw_medallion(g, g_remy, 84.0f, 66.0f, 51.0f);
    }
    // title with soft shadow
    dtext(g, L"RemyMaster", g_fTitle, RGBA(120, 16, 6, 4), 157.0f, 8.0f, 470.0f, 68.0f, StringAlignmentNear, StringAlignmentNear);
    dtext(g, L"RemyMaster", g_fTitle, C_GOLD_LIGHT, 155.0f, 6.0f, 470.0f, 68.0f, StringAlignmentNear, StringAlignmentNear);
    dtext(g, L"RATATOUILLE (2007)   \u00B7   PC REMASTER SUITE", g_fCaps, RGBA(236, 214, 180), 160.0f, 73.0f, 470.0f, 18.0f, StringAlignmentNear, StringAlignmentCenter);
    dtext(g, L"Chef's Remaster Edition", g_fScript, C_GOLD_LIGHT, 470.0f, 26.0f, 300.0f, 32.0f, StringAlignmentFar, StringAlignmentCenter);
    {
        wchar_t ver[128];
        wchar_t res[48];
        if (g_s.width <= 0 || g_s.height <= 0) wcscpy_s(res, L"Desktop");
        else swprintf(res, 48, L"%d \u00D7 %d", g_s.width, g_s.height);
        wchar_t fps[48];
        if (g_s.fps_limit > 0) swprintf(fps, 48, L"%d FPS CAP", g_s.fps_limit);
        else wcscpy_s(fps, L"UNCAPPED");
        swprintf(ver, 128, L"%ls  \u00B7   %ls   \u00B7   %ls", kLauncherVer, res, fps);
        dtext(g, ver, g_fCaps, RGBA(214, 184, 142), 470.0f, 62.0f, 300.0f, 16.0f, StringAlignmentFar, StringAlignmentCenter);
    }
    // close button
    {
        bool hov = (g_hover == H_CLOSE);
        if (hov) {
            fill_round(g, (float)rClose.x, (float)rClose.y, (float)rClose.w, (float)rClose.h, 7.0f, RGBA(176, 50, 36));
            stroke_round(g, (float)rClose.x, (float)rClose.y, (float)rClose.w, (float)rClose.h, 7.0f, C_GOLD, 1.2f);
        }
        Pen pen(hov ? C_CREAM : RGBA(226, 198, 160), 2.0f);
        pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        float cx = rClose.x + 14.0f, cy = rClose.y + 14.0f;
        g.DrawLine(&pen, cx - 5.0f, cy - 5.0f, cx + 5.0f, cy + 5.0f);
        g.DrawLine(&pen, cx + 5.0f, cy - 5.0f, cx - 5.0f, cy + 5.0f);
    }

    // ---- cards ----
    draw_card(g, {24, 144, 384, 168}, L"DISPLAY");
    draw_card(g, {24, 320, 384, 136}, L"FIELD OF VIEW");
    draw_card(g, {24, 464, 384, 132}, L"PERFORMANCE");
    draw_card(g, {428, 144, 368, 356}, L"ENHANCEMENTS");

    // Display card
    dtext(g, L"Window mode", g_fBody, C_INK, 40.0f, 180.0f, 160.0f, 28.0f);
    draw_dropdown(g, rDDMode, kModeNames[mode_index(g_s)], g_hover == H_DDMODE, g_dd == 1);
    dtext(g, L"Resolution", g_fBody, C_INK, 40.0f, 216.0f, 160.0f, 28.0f);
    draw_dropdown(g, rDDRes, kRes[std::clamp(g_s.res_idx, 0, kResCount - 1)].shortLabel, g_hover == H_DDRES, g_dd == 2);
    dtext(g, L"Size", g_fBody, C_INK, 40.0f, 250.0f, 50.0f, 26.0f);
    draw_step(g, rStepWM, L"\u2212", g_hover == H_STEP_WM);
    draw_step(g, rStepWP, L"+", g_hover == H_STEP_WP);
    draw_step(g, rStepHM, L"\u2212", g_hover == H_STEP_HM);
    draw_step(g, rStepHP, L"+", g_hover == H_STEP_HP);
    dtext(g, std::to_wstring(g_s.width), g_fBodyBold, g_s.width == 0 ? C_MUTED : C_INK, (float)rWval.x, (float)rWval.y - 1.0f, (float)rWval.w, (float)rWval.h, StringAlignmentCenter, StringAlignmentCenter);
    dtext(g, std::to_wstring(g_s.height), g_fBodyBold, g_s.height == 0 ? C_MUTED : C_INK, (float)rHval.x, (float)rHval.y - 1.0f, (float)rHval.w, (float)rHval.h, StringAlignmentCenter, StringAlignmentCenter);
    dtext(g, L"\u00D7", g_fBody, C_MUTED, 198.0f, 250.0f, 16.0f, 26.0f, StringAlignmentCenter, StringAlignmentCenter);
    {
        const DeskInfo desk = get_desk_info();
        if ((g_s.width == 0 || g_s.height == 0) && desktop_shrunk(desk)) {
            wchar_t l1[128], l2[128];
            swprintf(l1, 128, L"Windows display scaling %d%%  \u00B7  Desktop (auto) = %d \u00D7 %d", desk.scale_pct, desk.game_w, desk.game_h);
            swprintf(l2, 128, L"Click to use the full panel: %d \u00D7 %d", desk.phys_w, desk.phys_h);
            dtext(g, l1, g_fSmall, C_RED, 40.0f, 279.0f, 352.0f, 13.0f, StringAlignmentNear, StringAlignmentCenter, true);
            dtext(g, l2, g_fSmallBold, g_hover == H_SCALEWARN ? C_RED : C_BURG, 40.0f, 292.0f, 352.0f, 13.0f, StringAlignmentNear, StringAlignmentCenter, true);
        } else {
            dtext(g, L"Pixels  \u00B7  0 = desktop resolution", g_fSmall, C_MUTED, 40.0f, 289.0f, 340.0f, 16.0f);
        }
    }

    // FOV card
    dtext(g, std::to_wstring(g_s.fov) + L"\u00B0", g_fValue, C_BURG, 316.0f, 323.0f, 76.0f, 24.0f, StringAlignmentFar, StringAlignmentCenter);
    {
        float y = (float)SL_Y;
        fill_round(g, (float)SL_X0, y - 3.0f, (float)(SL_X1 - SL_X0), 6.0f, 3.0f, RGBA(224, 206, 172));
        int hx = slider_x(g_s.fov);
        if (hx > SL_X0 + 1) {
            fill_round_grad(g, (float)SL_X0, y - 3.0f, (float)(hx - SL_X0) < 6.0f ? 6.0f : (float)(hx - SL_X0), 6.0f, 3.0f, C_RED_LIGHT, C_RED);
        }
        // small tick marks at 95 / 100 / 112
        static const int ticks[3] = {95, 100, 112};
        for (int t : ticks) {
            float tx = (float)slider_x(t);
            Pen tp(RGBA(150, 116, 62), 1.0f);
            g.DrawLine(&tp, tx, y + 8.0f, tx, y + 12.0f);
        }
        bool hov = (g_hover == H_SLIDER || g_dragging);
        if (hov) fill_circle(g, (float)hx, y, 13.5f, RGBA(170, 44, 30, 40));
        fill_circle(g, (float)hx, y, 9.5f, RGBA(255, 252, 246));
        {
            Pen kp(hov ? C_RED_LIGHT : C_BURG, 2.6f);
            g.DrawEllipse(&kp, (float)hx - 9.0f, y - 9.0f, 18.0f, 18.0f);
        }
        fill_circle(g, (float)hx, y, 3.0f, hov ? C_RED_LIGHT : C_BURG);
        dtext(g, L"60", g_fSmall, C_MUTED, (float)SL_X0 - 12.0f, (float)SL_Y + 12.0f, 24.0f, 14.0f, StringAlignmentCenter, StringAlignmentCenter);
        dtext(g, L"130", g_fSmall, C_MUTED, (float)SL_X1 - 12.0f, (float)SL_Y + 12.0f, 24.0f, 14.0f, StringAlignmentCenter, StringAlignmentCenter);
    }
    draw_chip(g, rFovChip[0], L"95 Original", g_s.fov == 95, g_hover == H_FOV0);
    draw_chip(g, rFovChip[1], L"100  \u00B7  16:9", g_s.fov == 100, g_hover == H_FOV0 + 1);
    draw_chip(g, rFovChip[2], L"112  \u00B7  21:9", g_s.fov == 112, g_hover == H_FOV0 + 2);

    // Performance card
    {
        bool hov = (g_hover == H_UNC);
        draw_checkbox_at(g, 40.0f, 502.0f, g_s.uncap_fps != 0, hov);
        dtext(g, L"Remove internal frame cap (uncap FPS)", g_fBody, hov ? C_BURG : C_INK, 69.0f, 498.0f, 320.0f, 26.0f);
    }
    dtext(g, L"FPS limit", g_fBody, C_INK, 40.0f, 540.0f, 68.0f, 24.0f);
    {
        static const wchar_t* fl[5] = {L"Off", L"60", L"120", L"165", L"240"};
        for (int i = 0; i < 5; ++i)
            draw_chip(g, rFpsChip[i], fl[i], g_s.fps_limit == kFpsChipVal[i], g_hover == H_FPS0 + i);
    }
    dtext(g, L"165 matches your 165 Hz monitor  \u00B7  lower if needed", g_fSmall, C_MUTED, 40.0f, 569.0f, 350.0f, 16.0f);

    // Enhancements
    for (int i = 0; i < kChkCount; ++i) draw_checkbox(g, i);
    dtext(g, L"Changes apply on Play", g_fSmall, C_MUTED, 590.0f, 150.0f, 194.0f, 20.0f, StringAlignmentFar, StringAlignmentCenter);

    // Kitchen status card
    {
        Box kc{428, 508, 368, 64};
        fill_round(g, kc.x + 1.0f, kc.y + 3.0f, (float)kc.w, (float)kc.h, 11.0f, RGBA(120, 96, 56, 30));
        fill_round_grad(g, (float)kc.x, (float)kc.y, (float)kc.w, (float)kc.h, 11.0f, RGBA(251, 243, 226), RGBA(245, 232, 206));
        stroke_round(g, (float)kc.x, (float)kc.y, (float)kc.w, (float)kc.h, 11.0f, RGBA(204, 178, 128), 1.2f);
        bool exe_ok = !g_game_dir.empty() && file_exists(g_game_dir + "\\overlay.exe");
        fill_circle(g, 446.0f, 527.0f, 4.6f, exe_ok ? C_GREEN : C_RED);
        fill_circle(g, 446.0f, 527.0f, 2.0f, RGBA(255, 255, 255, 150));
        dtext(g, exe_ok ? L"Game ready  \u00B7  Rat\\overlay.exe  \u00B7  patched on launch" : L"Game not found  \u00B7  overlay.exe missing",
              g_fSmallBold, exe_ok ? C_GREEN : C_RED, 458.0f, 517.0f, 326.0f, 18.0f);
        const Color bc = g_build_kind == 1 ? C_GREEN : (g_build_kind == 2 ? C_BURG : (g_build_kind == 3 ? C_RED : C_MUTED));
        dtext(g, g_build_line, g_fSmallBold, bc, 458.0f, 537.0f, 328.0f, 18.0f, StringAlignmentNear, StringAlignmentCenter, true);
    }

    // ---- quick presets strip ----
    {
        const Box& pc = rPresetCard;
        fill_round(g, pc.x + 1.0f, pc.y + 3.0f, (float)pc.w, (float)pc.h, 11.0f, RGBA(120, 96, 56, 30));
        fill_round_grad(g, (float)pc.x, (float)pc.y, (float)pc.w, (float)pc.h, 11.0f, RGBA(251, 243, 226), RGBA(245, 232, 206));
        stroke_round(g, (float)pc.x, (float)pc.y, (float)pc.w, (float)pc.h, 11.0f, RGBA(204, 178, 128), 1.2f);
        dtext(g, L"QUICK PRESETS", g_fCaps, C_BURG, 40.0f, 608.0f, 106.0f, 26.0f);
        static const wchar_t* pn[3] = {L"Performance", L"Balanced", L"Quality"};
        const int act = active_preset(g_s);
        for (int i = 0; i < 3; ++i)
            draw_chip(g, rPreset[i], pn[i], act == i, g_hover == H_PRESET0 + i);
        dtext(g, act < 0 ? L"Custom profile (no preset matches)" : L"One click sets a coherent group of options", g_fSmall, C_MUTED, 466.0f, 608.0f, 318.0f, 26.0f);
    }

    // ---- bottom bar ----
    {
        bool hov = (g_hover == H_PLAY) && !g_proc, down = (g_down == H_PLAY) && !g_proc;
        const Box& pr = rPlay;
        fill_round(g, pr.x + 1.0f, pr.y + 3.0f, (float)pr.w, (float)pr.h, 12.0f, RGBA(70, 30, 10, 60));
        Color top = g_proc ? RGBA(140, 126, 112) : (down ? RGBA(108, 22, 18) : (hov ? RGBA(212, 76, 52) : RGBA(190, 56, 38)));
        Color bot = g_proc ? RGBA(110, 98, 88) : (down ? RGBA(84, 16, 14) : (hov ? RGBA(158, 38, 28) : RGBA(130, 26, 20)));
        fill_round_grad(g, (float)pr.x, (float)pr.y, (float)pr.w, (float)pr.h, 12.0f, top, bot);
        stroke_round(g, (float)pr.x, (float)pr.y, (float)pr.w, (float)pr.h, 12.0f, hov ? C_GOLD_LIGHT : C_GOLD, 2.0f);
        // play triangle
        {
            float tx = pr.x + 32.0f, ty = pr.y + 27.0f;
            PointF tri[3] = {PointF(tx, ty - 11.0f), PointF(tx, ty + 11.0f), PointF(tx + 19.0f, ty)};
            SolidBrush tb(g_proc ? RGBA(224, 214, 198) : C_CREAM);
            g.FillPolygon(&tb, tri, 3);
        }
        dtext(g, g_proc ? L"Game running" : L"Play Ratatouille", g_fButton, g_proc ? RGBA(232, 222, 206) : C_CREAM,
              (float)pr.x + 62.0f, (float)pr.y - 1.0f, (float)pr.w - 72.0f, (float)pr.h, StringAlignmentNear, StringAlignmentCenter);
    }
    {
        bool hov = (g_hover == H_SAVE);
        if (hov) fill_round_grad(g, (float)rSave.x, (float)rSave.y, (float)rSave.w, (float)rSave.h, 9.0f, RGBA(150, 36, 28), RGBA(112, 24, 20));
        else fill_round(g, (float)rSave.x, (float)rSave.y, (float)rSave.w, (float)rSave.h, 9.0f, RGBA(255, 252, 246));
        stroke_round(g, (float)rSave.x, (float)rSave.y, (float)rSave.w, (float)rSave.h, 9.0f, hov ? C_GOLD : RGBA(170, 144, 100), 1.2f);
        dtext(g, L"Save settings", g_fButtonSmall, hov ? C_CREAM : C_BURG, (float)rSave.x, (float)rSave.y - 1.0f, (float)rSave.w, (float)rSave.h, StringAlignmentCenter, StringAlignmentCenter);
    }
    {
        bool hov = (g_hover == H_RESET);
        if (hov) fill_round_grad(g, (float)rReset.x, (float)rReset.y, (float)rReset.w, (float)rReset.h, 9.0f, RGBA(150, 36, 28), RGBA(112, 24, 20));
        else fill_round(g, (float)rReset.x, (float)rReset.y, (float)rReset.w, (float)rReset.h, 9.0f, RGBA(255, 252, 246));
        stroke_round(g, (float)rReset.x, (float)rReset.y, (float)rReset.w, (float)rReset.h, 9.0f, hov ? C_GOLD : RGBA(170, 144, 100), 1.2f);
        dtext(g, L"Reset profile", g_fButtonSmall, hov ? C_CREAM : C_BURG, (float)rReset.x, (float)rReset.y - 1.0f, (float)rReset.w, (float)rReset.h, StringAlignmentCenter, StringAlignmentCenter);
    }
    dtext(g, g_status, g_fSmall, g_status_kind == 1 ? C_GREEN : (g_status_kind == 2 ? RGBA(170, 36, 24) : C_MUTED), 556.0f, 650.0f, 240.0f, 54.0f, StringAlignmentNear, StringAlignmentCenter, true);

    // ---- log panel ----
    {
        Box lp{24, 712, 772, 136};
        fill_round(g, lp.x + 1.0f, lp.y + 3.0f, (float)lp.w, (float)lp.h, 9.0f, RGBA(120, 96, 56, 40));
        fill_round_grad(g, (float)lp.x, (float)lp.y, (float)lp.w, (float)lp.h, 9.0f, RGBA(40, 26, 20), RGBA(26, 17, 13));
        stroke_round(g, (float)lp.x, (float)lp.y, (float)lp.w, (float)lp.h, 9.0f, C_GOLD_DIM, 1.2f);
        dtext(g, L"LOG", g_fCaps, C_GOLD, 38.0f, 718.0f, 60.0f, 14.0f);
        {
            bool hov = (g_hover == H_DIAG);
            dtext(g, L"Save build report", g_fSmallBold, hov ? C_GOLD_LIGHT : C_GOLD, (float)rDiag.x, (float)rDiag.y, (float)rDiag.w, (float)rDiag.h, StringAlignmentNear, StringAlignmentCenter);
            if (hov) {
                Pen up(C_GOLD_LIGHT, 1.0f);
                g.DrawLine(&up, (float)rDiag.x, (float)(rDiag.y + rDiag.h - 1), (float)(rDiag.x + rDiag.w - 4), (float)(rDiag.y + rDiag.h - 1));
            }
        }
        dtext(g, L"remymaster.log", g_fSmall, RGBA(150, 124, 96), (float)lp.x + lp.w - 176.0f, 718.0f, 162.0f, 14.0f, StringAlignmentFar, StringAlignmentCenter);
        Pen sp(RGBA(74, 54, 40), 1.0f);
        g.DrawLine(&sp, 38.0f, 738.0f, (float)(lp.x + lp.w - 14), 738.0f);

        std::vector<std::wstring> ls;
        if (g_log_text.empty()) ls.push_back(L"(no remymaster.log yet - it is written when the game starts)");
        else {
            size_t p = 0;
            while (p <= g_log_text.size()) {
                size_t nl = g_log_text.find(L'\n', p);
                if (nl == std::wstring::npos) { ls.push_back(g_log_text.substr(p)); break; }
                ls.push_back(g_log_text.substr(p, nl - p));
                p = nl + 1;
            }
            while (!ls.empty() && ls.back().empty()) ls.pop_back();
        }
        const int line_h = 15, max_lines = 6;
        while ((int)ls.size() > max_lines) ls.erase(ls.begin());
        for (size_t i = 0; i < ls.size(); ++i) {
            Color c = RGBA(232, 214, 180);
            if (ls[i].rfind(L"FAIL", 0) == 0) c = RGBA(255, 140, 120);
            else if (ls[i].rfind(L"ok", 0) == 0) c = RGBA(190, 220, 170);
            else if (ls[i].rfind(L"READY", 0) == 0) c = C_GOLD_LIGHT;
            else if (ls[i].rfind(L"config:", 0) == 0) c = RGBA(186, 164, 132);
            SolidBrush tb(c);
            g.DrawString(ls[i].c_str(), (INT)ls[i].size(), g_fLog, PointF(38.0f, 744.0f + i * (float)line_h), &tb);
        }
    }

    // ---- open dropdown list on top ----
    if (g_dd == 1) {
        std::vector<std::wstring> items;
        for (int i = 0; i < 3; ++i) items.push_back(kModeNames[i]);
        draw_dropdown_list(g, items, mode_index(g_s));
    } else if (g_dd == 2) {
        std::vector<std::wstring> items;
        for (int i = 0; i < kResCount; ++i) items.push_back(kRes[i].label);
        draw_dropdown_list(g, items, g_s.res_idx);
    }
}

// ---------------------------------------------------------------------------
// Log + status
// ---------------------------------------------------------------------------
static void refresh_log() {
    FILE* f = fopen((g_dir + "\\remymaster.log").c_str(), "rb");
    std::string raw;
    if (f) {
        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        long start = size > 4000 ? size - 4000 : 0;
        fseek(f, start, SEEK_SET);
        raw.resize((size_t)(size - start));
        if (!raw.empty()) fread(&raw[0], 1, raw.size(), f);
        fclose(f);
        if (start > 0) {
            size_t nl = raw.find('\n');
            if (nl != std::string::npos) raw = "[...]\n" + raw.substr(nl + 1);
        }
    }
    if (raw == g_last_log_raw) return;
    g_last_log_raw = raw;
    std::wstring w;
    for (char c : raw) {
        if (c == '\r') continue;
        w += (wchar_t)(unsigned char)c;
    }
    g_log_text = w;
    if (g_hwnd) InvalidateRect(g_hwnd, nullptr, FALSE);
}

static void tick() {
    if (g_proc) {
        if (WaitForSingleObject(g_proc, 0) == WAIT_OBJECT_0) {
            CloseHandle(g_proc);
            g_proc = nullptr;
            g_pid = 0;
            set_status(L"Game closed. Ready when you are.", 1);
        }
    }
    refresh_log();
}

// ---------------------------------------------------------------------------
// Launching
// ---------------------------------------------------------------------------
static bool overlay_already_running() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    bool found = false;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"overlay.exe") == 0) { found = true; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

static bool launch_game(std::string& err) {
    const std::string exe = g_game_dir + "\\overlay.exe";
    const std::string dll = g_dir + "\\remymaster.dll";
    if (exe.empty() || !file_exists(exe)) {
        err = "overlay.exe was not found next to RemyMaster.exe or in the Rat\\ subfolder.";
        return false;
    }
    if (!file_exists(dll)) {
        err = "remymaster.dll is missing next to RemyMaster.exe.";
        return false;
    }

    HANDLE ready = CreateEventA(nullptr, TRUE, FALSE, "RemyMasterReady");
    if (!ready) { err = "Could not create the startup event."; return false; }

    SetCurrentDirectoryA(g_game_dir.c_str());
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(exe.c_str(), nullptr, nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr, g_game_dir.c_str(), &si, &pi)) {
        CloseHandle(ready);
        err = "Could not start overlay.exe.";
        return false;
    }

    const SIZE_T dll_bytes = dll.size() + 1;
    void* remote = VirtualAllocEx(pi.hProcess, nullptr, dll_bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote || !WriteProcessMemory(pi.hProcess, remote, dll.c_str(), dll_bytes, nullptr)) {
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseHandle(ready);
        err = "Could not write into the game process.";
        return false;
    }

    auto load_library = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA"));
    HANDLE th = CreateRemoteThread(pi.hProcess, nullptr, 0, load_library, remote, 0, nullptr);
    if (!th) {
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess); CloseHandle(ready);
        err = "Could not start the hook loader thread.";
        return false;
    }
    WaitForSingleObject(th, 8000);
    CloseHandle(th);
    VirtualFreeEx(pi.hProcess, remote, 0, MEM_RELEASE);

    HANDLE waits[2] = {ready, pi.hProcess};
    DWORD w = WaitForMultipleObjects(2, waits, FALSE, 15000);
    CloseHandle(ready);
    if (w != WAIT_OBJECT_0) {
        TerminateProcess(pi.hProcess, 1);
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
        err = "remymaster.dll did not finish initializing. Check remymaster.log for FAIL lines.";
        return false;
    }

    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    g_proc = pi.hProcess;
    g_pid = pi.dwProcessId;
    return true;
}

static DWORD WINAPI launch_thread(LPVOID) {
    std::string err;
    bool ok = launch_game(err);
    g_launch_msg = ok ? "" : err;
    PostMessageW(g_hwnd, WM_APP + 1, ok ? 1 : 0, 0);
    return 0;
}

static void start_launch() {
    if (g_proc) return;
    if (overlay_already_running()) {
        set_status(L"overlay.exe is already running - close it first, then press Play.", 2);
        return;
    }
    if (!save_ini(g_s)) {
        set_status(L"Could not write remymaster.ini next to the launcher.", 2);
        return;
    }
    if (g_launch_thread) { CloseHandle(g_launch_thread); g_launch_thread = nullptr; }
    set_status(L"Launching Ratatouille...", 0);
    g_launch_thread = CreateThread(nullptr, 0, launch_thread, nullptr, 0, nullptr);
}

// ---------------------------------------------------------------------------
// Hit testing + interaction
// ---------------------------------------------------------------------------
static int hit_test(int x, int y) {
    if (in_rect(rClose, x, y)) return H_CLOSE;
    if (in_rect(rPlay, x, y)) return H_PLAY;
    if (in_rect(rSave, x, y)) return H_SAVE;
    if (in_rect(rDiag, x, y)) return H_DIAG;
    if (in_rect(rDDMode, x, y)) return H_DDMODE;
    if (in_rect(rDDRes, x, y)) return H_DDRES;
    if (in_rect(rStepWM, x, y)) return H_STEP_WM;
    if (in_rect(rStepWP, x, y)) return H_STEP_WP;
    if (in_rect(rStepHM, x, y)) return H_STEP_HM;
    if (in_rect(rStepHP, x, y)) return H_STEP_HP;
    if (in_rect(rSlider, x, y)) return H_SLIDER;
    for (int i = 0; i < 3; ++i) if (in_rect(rFovChip[i], x, y)) return H_FOV0 + i;
    if (in_rect(rUncap, x, y)) return H_UNC;
    for (int i = 0; i < 5; ++i) if (in_rect(rFpsChip[i], x, y)) return H_FPS0 + i;
    for (int i = 0; i < 3; ++i) if (in_rect(rPreset[i], x, y)) return H_PRESET0 + i;
    if (in_rect(rReset, x, y)) return H_RESET;
    if ((g_s.width == 0 || g_s.height == 0) && desktop_shrunk(get_desk_info()) && in_rect(rScaleWarn, x, y)) return H_SCALEWARN;
    for (int i = 0; i < kChkCount; ++i) {
        Box row{CHK_X - 6, CHK_Y0 + i * CHK_DY - 3, 356, CHK_DY};
        if (in_rect(row, x, y)) return H_CHK0 + i;
    }
    return H_NONE;
}

static int dd_item_at(int x, int y) {
    Box lr = dd_list_rect();
    if (!in_rect(lr, x, y)) return -1;
    int idx = (y - lr.y - 4) / 26;
    if (idx < 0) return -1;
    int count = (g_dd == 1) ? 3 : kResCount;
    return idx < count ? idx : -1;
}

static void set_fov_from_x(int x) {
    int v = SL_MIN + (int)((long long)(x - SL_X0) * (SL_MAX - SL_MIN) / (SL_X1 - SL_X0));
    g_s.fov = std::clamp(v, SL_MIN, SL_MAX);
}

static void click(int x, int y) {
    if (g_dd) {
        int item = dd_item_at(x, y);
        if (g_dd == 1 && item >= 0) g_s.mode = item == 1 ? "windowed" : (item == 2 ? "fullscreen" : "borderless");
        if (g_dd == 2 && item >= 0) {
            g_s.res_idx = item;
            if (item < kResCustom) { g_s.width = kRes[item].w; g_s.height = kRes[item].h; }
        }
        g_dd = 0;
        g_dd_hover = -1;
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    int h = hit_test(x, y);
    if (h == H_CLOSE) { PostMessageW(g_hwnd, WM_CLOSE, 0, 0); return; }
    if (h == H_PLAY) { start_launch(); return; }
    if (h == H_SAVE) {
        sync_res_idx(g_s);
        bool ok = save_ini(g_s);
        set_status(ok ? L"Settings saved to remymaster.ini." : L"Could not write remymaster.ini.", ok ? 1 : 2);
        return;
    }
    if (h == H_DIAG) {
        std::string err, path;
        if (save_build_report(err, path)) {
            set_status(L"Build report saved: diagnostics.txt", 1);
        } else {
            std::wstring werr(err.begin(), err.end());
            set_status(L"Could not save build report: " + werr, 2);
        }
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    if (h >= H_PRESET0 && h < H_PRESET0 + 3) {
        static const wchar_t* pn[3] = {L"Performance", L"Balanced", L"Quality"};
        const int idx = h - H_PRESET0;
        apply_preset(idx);
        set_status(std::wstring(L"Preset applied: ") + pn[idx] + L". Press Play or Save settings to keep it.", 1);
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    if (h == H_RESET) {
        reset_profile(g_s);
        const bool ok = save_ini(g_s);
        set_status(ok ? L"Profile reset to launcher defaults (saved)." : L"Profile reset, but remymaster.ini could not be written.", ok ? 1 : 2);
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    if (h == H_SCALEWARN) {
        const DeskInfo d = get_desk_info();
        if (d.phys_w > 0 && d.phys_h > 0) {
            g_s.width = d.phys_w;
            g_s.height = d.phys_h;
            sync_res_idx(g_s);
            wchar_t buf[128];
            swprintf(buf, 128, L"Resolution set to %d \u00D7 %d (full panel). Press Play or Save settings.", d.phys_w, d.phys_h);
            set_status(buf, 1);
        }
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    if (h == H_DDMODE) { g_dd = 1; g_dd_hover = -1; InvalidateRect(g_hwnd, nullptr, FALSE); return; }
    if (h == H_DDRES) { g_dd = 2; g_dd_hover = -1; InvalidateRect(g_hwnd, nullptr, FALSE); return; }
    if (h == H_STEP_WM || h == H_STEP_WP || h == H_STEP_HM || h == H_STEP_HP) {
        if (g_s.width == 0 || g_s.height == 0) {
            g_s.width = GetSystemMetrics(SM_CXSCREEN);
            g_s.height = GetSystemMetrics(SM_CYSCREEN);
            if (g_s.width < 640) g_s.width = 1920;
            if (g_s.height < 360) g_s.height = 1080;
        }
        if (h == H_STEP_WM) g_s.width = std::max(640, g_s.width - 80);
        if (h == H_STEP_WP) g_s.width = std::min(7680, g_s.width + 80);
        if (h == H_STEP_HM) g_s.height = std::max(360, g_s.height - 40);
        if (h == H_STEP_HP) g_s.height = std::min(4320, g_s.height + 40);
        sync_res_idx(g_s);
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    if (h == H_SLIDER) {
        g_dragging = true;
        SetCapture(g_hwnd);
        set_fov_from_x(x);
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    if (h >= H_FOV0 && h <= H_FOV0 + 2) {
        static const int fv[3] = {95, 100, 112};
        g_s.fov = fv[h - H_FOV0];
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    if (h == H_UNC) { g_s.uncap_fps = !g_s.uncap_fps; InvalidateRect(g_hwnd, nullptr, FALSE); return; }
    if (h >= H_FPS0 && h < H_FPS0 + 5) { g_s.fps_limit = kFpsChipVal[h - H_FPS0]; InvalidateRect(g_hwnd, nullptr, FALSE); return; }
    if (h >= H_CHK0 && h < H_CHK0 + kChkCount) {
        const int idx = h - H_CHK0;
        int* f = chk_field(idx);
        *f = !*f;
        InvalidateRect(g_hwnd, nullptr, FALSE);
        return;
    }
    // banner drag (nothing interactive under the cursor)
    if (y < 125) {
        ReleaseCapture();
        SendMessageW(g_hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
    }
}

static void mouse_move(int x, int y) {
    if (g_dd) {
        int item = dd_item_at(x, y);
        if (item != g_dd_hover) { g_dd_hover = item; InvalidateRect(g_hwnd, nullptr, FALSE); }
        return;
    }
    if (g_dragging) { set_fov_from_x(x); InvalidateRect(g_hwnd, nullptr, FALSE); return; }
    int h = hit_test(x, y);
    if (h != g_hover) { g_hover = h; InvalidateRect(g_hwnd, nullptr, FALSE); }
}

// ---------------------------------------------------------------------------
// Window proc
// ---------------------------------------------------------------------------
static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        g_hwnd = hwnd;
        SetTimer(hwnd, 1, 600, nullptr);
        if (g_was_running_at_start) set_status(L"overlay.exe is already running - close it first, then press Play.", 2);
        refresh_log();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, W, H);
        HGDIOBJ old = SelectObject(mem, bmp);
        paint(mem);
        BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        if (!g_tracking_leave) {
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            g_tracking_leave = true;
        }
        mouse_move(x, y);
        return 0;
    }
    case WM_MOUSELEAVE:
        g_tracking_leave = false;
        if (!g_dd && !g_dragging && g_hover != H_NONE) { g_hover = H_NONE; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;

    case WM_LBUTTONDOWN: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        g_down = g_dd ? H_NONE : hit_test(x, y);
        click(x, y);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_LBUTTONUP:
        g_down = H_NONE;
        if (g_dragging) { g_dragging = false; if (GetCapture() == hwnd) ReleaseCapture(); }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_CAPTURECHANGED:
        if (g_dragging) { g_dragging = false; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;

    case WM_KEYDOWN:
        if (wp == VK_RETURN) { start_launch(); return 0; }
        if (wp == VK_ESCAPE) {
            if (g_dd) { g_dd = 0; InvalidateRect(hwnd, nullptr, FALSE); }
            else { PostMessageW(hwnd, WM_CLOSE, 0, 0); }
            return 0;
        }
        break;

    case WM_TIMER:
        if (wp == 1) { tick(); return 0; }
        break;

    case WM_APP + 1:
        if (wp) {
            wchar_t buf[128]{};
            swprintf(buf, 128, L"Game running (pid %lu) - close this window anytime.", g_pid);
            set_status(buf, 1);
            refresh_log();
        } else {
            set_status(L"Launch failed - see message.", 2);
            MessageBoxA(hwnd, g_launch_msg.c_str(), "RemyMaster", MB_OK | MB_ICONERROR);
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && g_hover != H_NONE) {
            SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32649))); // IDC_HAND
            return TRUE;
        }
        break;

    case WM_CLOSE:
        if (g_proc) {
            int r = MessageBoxW(hwnd, L"The game is still running.\nClose the launcher anyway? (The game keeps running.)",
                                L"RemyMaster", MB_YESNO | MB_ICONQUESTION);
            if (r != IDYES) return 0;
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        if (g_proc) CloseHandle(g_proc);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// Fonts + images + startup
// ---------------------------------------------------------------------------
static Font* mkfont(const wchar_t* fam, float px, int style, const wchar_t* fallback = L"Segoe UI") {
    FontFamily ff(fam);
    const wchar_t* use = (ff.GetLastStatus() == Ok && ff.IsAvailable()) ? fam : fallback;
    return new Font(use, px, style, UnitPixel);
}
static Image* load_image(const std::wstring& path) {
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return nullptr;
    Image* img = new Image(path.c_str());
    if (img->GetLastStatus() != Ok || img->GetWidth() == 0) { delete img; return nullptr; }
    return img;
}
static void create_theme() {
    // Integer pixel sizes: fractional sizes get snapped unpredictably by the
    // grid-fitting rasteriser and end up with uneven stroke weights.
    g_fTitle = mkfont(L"Gabriola", 68.0f, FontStyleRegular, L"Georgia");
    g_fScript = mkfont(L"Gabriola", 27.0f, FontStyleRegular, L"Georgia");
    g_fCardTitle = mkfont(L"Georgia", 13.0f, FontStyleBold);
    g_fBody = mkfont(L"Segoe UI", 15.0f, FontStyleRegular);
    g_fBodyBold = mkfont(L"Segoe UI", 15.0f, FontStyleBold);
    g_fSmall = mkfont(L"Segoe UI", 12.0f, FontStyleRegular);
    g_fSmallBold = mkfont(L"Segoe UI", 12.0f, FontStyleBold);
    g_fValue = mkfont(L"Georgia", 22.0f, FontStyleBold);
    g_fButton = mkfont(L"Segoe UI", 20.0f, FontStyleBold);
    g_fButtonSmall = mkfont(L"Segoe UI", 15.0f, FontStyleBold);
    g_fLog = mkfont(L"Consolas", 13.0f, FontStyleRegular, L"Courier New");
    g_fChip = mkfont(L"Segoe UI", 13.0f, FontStyleBold);
    g_fCaps = mkfont(L"Segoe UI", 11.0f, FontStyleBold);
    g_fDDItem = mkfont(L"Segoe UI", 14.0f, FontStyleRegular);

    // Remy art: shipped next to the launcher; fall back to the original game art
    g_remy = load_image(g_dir_w + L"\\remymaster-art.png");
    if (!g_remy) g_remy = load_image(g_dir_w + L"\\_extras\\original-launcher\\thumb.png");
    if (!g_remy) g_remy = load_image(g_dir_w + L"\\ratatouille-art.png");

    std::string ico = g_dir + "\\_extras\\original-launcher\\Rat.ico";
    if (file_exists(ico)) g_icon = (HICON)LoadImageA(nullptr, ico.c_str(), IMAGE_ICON, 0, 0, LR_LOADFROMFILE);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int) {
    g_inst = inst;
    g_dir = exe_dir();
    g_dir_w = widen(g_dir);
    // Layout: RemyMaster.exe lives next to overlay.exe (old layout) or one level
    // above it, with the game in Rat\ (new layout).
    if (file_exists(g_dir + "\\overlay.exe")) g_game_dir = g_dir;
    else if (file_exists(g_dir + "\\Rat\\overlay.exe")) g_game_dir = g_dir + "\\Rat";
    check_build();
    SetProcessDPIAware();
    {
        char sc[16]{};
        if (GetEnvironmentVariableA("REMYMASTER_UI_DUMP_SCALE", sc, sizeof(sc)) > 0) g_force_scale_pct = atoi(sc);
    }

    {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32W pe{};
            pe.dwSize = sizeof(pe);
            if (Process32FirstW(snap, &pe)) {
                do {
                    if (_wcsicmp(pe.szExeFile, L"overlay.exe") == 0) { g_was_running_at_start = true; break; }
                } while (Process32NextW(snap, &pe));
            }
            CloseHandle(snap);
        }
    }

    load_ini(g_s);
    g_s.fov = std::clamp(g_s.fov, SL_MIN, SL_MAX);
    g_s.fps_limit = std::max(0, g_s.fps_limit);
    sync_res_idx(g_s);

    GdiplusStartupInput gsi;
    ULONG_PTR gdip_token = 0;
    GdiplusStartup(&gdip_token, &gsi, nullptr);
    create_theme();

    // Tooling hook: REMYMASTER_UI_DUMP=<file.bmp> paints the launcher into a
    // memory bitmap and exits without creating a window (no focus steal).
    {
        wchar_t dump[MAX_PATH]{};
        if (GetEnvironmentVariableW(L"REMYMASTER_UI_DUMP", dump, MAX_PATH) > 0) {
            HDC sdc = GetDC(nullptr);
            HDC mem = CreateCompatibleDC(sdc);
            BITMAPINFO bi{};
            bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bi.bmiHeader.biWidth = W;
            bi.bmiHeader.biHeight = -H; // top-down rows, matches BMP layout below
            bi.bmiHeader.biPlanes = 1;
            bi.bmiHeader.biBitCount = 32;
            bi.bmiHeader.biCompression = BI_RGB;
            void* bits = nullptr;
            HBITMAP dib = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (dib && bits) {
                HGDIOBJ old = SelectObject(mem, dib);
                refresh_log(); // no window/timer in dump mode: load the log before painting
                paint(mem);
                GdiFlush();
                FILE* f = _wfopen(dump, L"wb");
                if (f) {
                    BITMAPFILEHEADER bf{};
                    bf.bfType = 0x4D42;
                    bf.bfOffBits = sizeof(bf) + sizeof(BITMAPINFOHEADER);
                    bf.bfSize = bf.bfOffBits + (DWORD)W * H * 4;
                    fwrite(&bf, sizeof(bf), 1, f);
                    fwrite(&bi.bmiHeader, sizeof(BITMAPINFOHEADER), 1, f);
                    fwrite(bits, 1, (size_t)W * H * 4, f);
                    fclose(f);
                }
                SelectObject(mem, old);
            }
            if (dib) DeleteObject(dib);
            DeleteDC(mem);
            ReleaseDC(nullptr, sdc);
            GdiplusShutdown(gdip_token);
            return 0;
        }
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DROPSHADOW;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hIcon = g_icon ? g_icon : LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"RemyMasterWnd";
    RegisterClassExW(&wc);

    RECT wa{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int x = wa.left + std::max(0, (int)(wa.right - wa.left - W) / 2);
    int y = wa.top + std::max(0, (int)(wa.bottom - wa.top - H) / 2);
    HWND hwnd = CreateWindowExW(0, L"RemyMasterWnd", L"RemyMaster - Ratatouille Remaster", WS_POPUP | WS_SYSMENU, x, y, W, H,
                                nullptr, nullptr, inst, nullptr);
    if (!hwnd) { GdiplusShutdown(gdip_token); return 1; }

    // rounded corners on Windows 11 (ignored on older systems)
    {
        typedef HRESULT(WINAPI * DwmSetWindowAttributeFn)(HWND, DWORD, LPCVOID, DWORD);
        HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
        if (dwm) {
            auto fn = reinterpret_cast<DwmSetWindowAttributeFn>(GetProcAddress(dwm, "DwmSetWindowAttribute"));
            DWORD pref = 2; // DWMWCP_ROUND
            if (fn) fn(hwnd, 33, &pref, sizeof(pref));
        }
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    GdiplusShutdown(gdip_token);
    return 0;
}
