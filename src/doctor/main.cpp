// RemyMaster Doctor - build fingerprint + installation diagnostics.
// Writes a plain-text report (no game files, only hashes / site bytes) that
// owners of untested game builds can attach to a GitHub issue so the build can
// be supported.
//
// Usage: RemyMaster-Doctor.exe [overlay.exe | game folder] [--out <file>]
//        [--quiet] [--no-wait]
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include "../common/rm_common.h"

static FILE* g_rep = nullptr;
static bool g_echo = true;

static void out(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    if (g_echo) {
        va_list a1; va_copy(a1, ap);
        vfprintf(stdout, fmt, a1); fputc('\n', stdout); fflush(stdout);
        va_end(a1);
    }
    if (g_rep) {
        va_list a2; va_copy(a2, ap);
        vfprintf(g_rep, fmt, a2); fputc('\n', g_rep); fflush(g_rep);
        va_end(a2);
    }
    va_end(ap);
}

static std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)tolower(c); });
    return s;
}
static bool file_exists(const std::string& p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static bool dir_exists(const std::string& p) {
    DWORD a = GetFileAttributesA(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}
static unsigned long long file_size(const std::string& p) {
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExA(p.c_str(), GetFileExInfoStandard, &d)) return 0;
    return ((unsigned long long)d.nFileSizeHigh << 32) | d.nFileSizeLow;
}
static int count_files(const std::string& dir, const char* ext) {
    int n = 0;
    std::string pat = dir + "\\*";
    if (ext && *ext) pat += ext;
    WIN32_FIND_DATAA fd{};
    HANDLE h = FindFirstFileA(pat.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) ++n; } while (FindNextFileA(h, &fd));
    FindClose(h);
    return n;
}
static std::string strip_name(const std::string& p) {
    size_t k = p.find_last_of("\\/");
    return k == std::string::npos ? p : p.substr(k + 1);
}
static std::string dir_name(const std::string& p) {
    size_t k = p.find_last_of("\\/");
    return k == std::string::npos ? std::string(".") : p.substr(0, k);
}

static void file_line(const char* label, const std::string& path) {
    if (!file_exists(path)) { out("  %-28s MISSING", label); return; }
    char sha[65]{};
    unsigned long long sz = 0;
    bool ok = rm_sha256_file(path.c_str(), sha, &sz);
    if (ok) out("  %-28s %12llu bytes  sha256 %s", label, sz, sha);
    else out("  %-28s %12llu bytes  (hash failed)", label, file_size(path));
}

static void print_log_summary(const std::string& log_path) {
    FILE* f = fopen(log_path.c_str(), "rb");
    if (!f) { out("  (no remymaster.log - start the game once with RemyMaster.exe)"); return; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    long start = sz > 20000 ? sz - 20000 : 0;
    fseek(f, start, SEEK_SET);
    std::string raw((size_t)(sz - start), '\0');
    if (raw.size()) fread(&raw[0], 1, raw.size(), f);
    fclose(f);
    out("  log size: %ld bytes (showing key lines from the end)", sz);
    std::vector<std::string> lines;
    size_t p = 0;
    while (p < raw.size()) {
        size_t nl = raw.find('\n', p);
        std::string ln = raw.substr(p, nl == std::string::npos ? std::string::npos : nl - p);
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == '\n')) ln.pop_back();
        if (!ln.empty()) lines.push_back(ln);
        if (nl == std::string::npos) break;
        p = nl + 1;
    }
    int shown = 0;
    static const char* keys[] = { "build:", "build check", "build layout", "compat_mode", "reloc ", "done:", "READY",
                                  "WARNING unknown", "FATAL", "FAIL ", "d3d9 device:", "requested resolution", "backbuffer.dump", "config:" };
    for (const std::string& ln : lines) {
        bool key = false;
        for (const char* k : keys) if (ln.find(k) != std::string::npos) { key = true; break; }
        if (key) { out("  | %s", ln.c_str()); ++shown; }
    }
    if (!shown) {
        size_t from = lines.size() > 12 ? lines.size() - 12 : 0;
        for (size_t i = from; i < lines.size(); ++i) out("  | %s", lines[i].c_str());
    }
}

static void analyze_sites(const RmBuildAnalysis& a, bool verbose) {
    out("  patch sites: %d/%d match the verified RVA, %d/%d have a unique signature somewhere",
        a.sites_at_rva, a.sites_total, a.sites_relocatable, a.sites_total);
    if (a.layout == 2 || (a.layout == 1 && a.sites_at_rva == a.sites_total)) return;
    out("  sites that do NOT match the verified RVA:");
    int shown = 0;
    for (int i = 0; i < a.sites_total; ++i) {
        const RmSiteCheck& c = a.checks[i];
        if (c.at_rva) continue;
        const RmSiteDef& s = kRmSites[i];
        if (c.scan_hits == 1)
            out("    %-26s verified rva 0x%06lX -> signature found once at 0x%06lX", s.name, s.rva, c.found_rva);
        else
            out("    %-26s verified rva 0x%06lX -> signature hits: %d", s.name, s.rva, (int)c.scan_hits);
        if (verbose && shown < 24) {
            const unsigned char* p = rm_pe_ptr(&a.pe, s.rva, 16);
            if (p) {
                char hex[16 * 3 + 1]{};
                for (int k = 0; k < 16; ++k) snprintf(hex + k * 3, 4, "%02X ", p[k]);
                out("      bytes at verified rva: %s", hex);
            }
            ++shown;
        }
    }
}

static bool is_interactive() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    return h && h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode);
}

int main(int argc, char** argv) {
    std::string exe_dir;
    {
        char p[MAX_PATH]{};
        GetModuleFileNameA(nullptr, p, MAX_PATH);
        exe_dir = dir_name(p);
    }
    std::string out_path = exe_dir + "\\RemyMaster-diagnostics.txt";
    std::string arg_path;
    bool no_wait = false, verbose = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) out_path = argv[++i];
        else if (a == "--quiet") g_echo = false;
        else if (a == "--no-wait") no_wait = true;
        else if (a == "--verbose") verbose = true;
        else if (a == "--help" || a == "-h") {
            printf("RemyMaster-Doctor [overlay.exe | game folder] [--out <file>] [--quiet] [--no-wait]\n");
            return 0;
        } else if (!a.empty() && a[0] != '-') arg_path = a;
    }

    // Locate overlay.exe: explicit path, or next to the doctor / in Rat\.
    std::string overlay, game_dir;
    auto try_overlay = [&](const std::string& cand) -> bool {
        std::string lo = lower(cand);
        if (file_exists(cand) && lo.size() >= 12 && lo.compare(lo.size() - 12, 12, "\\overlay.exe") == 0) {
            overlay = cand; game_dir = dir_name(cand); return true;
        }
        return false;
    };
    if (!arg_path.empty()) {
        if (file_exists(arg_path) && !dir_exists(arg_path)) {
            overlay = arg_path; game_dir = dir_name(arg_path);
        } else {
            std::string base = arg_path;
            while (!base.empty() && (base.back() == '\\' || base.back() == '/')) base.pop_back();
            if (!try_overlay(base + "\\overlay.exe")) try_overlay(base + "\\Rat\\overlay.exe");
        }
    } else {
        if (!try_overlay(exe_dir + "\\Rat\\overlay.exe")) try_overlay(exe_dir + "\\overlay.exe");
    }
    if (overlay.empty()) {
        // The user may have placed the doctor in the game folder itself.
        if (!try_overlay(exe_dir + "\\Rat\\overlay.exe")) try_overlay(exe_dir + "\\overlay.exe");
    }
    // Suite dir is where remymaster.dll/config live (may differ from doctor dir).
    std::string suite_dir = exe_dir;
    if (!file_exists(suite_dir + "\\remymaster.dll") && !game_dir.empty()) {
        std::string parent = dir_name(game_dir);
        if (file_exists(parent + "\\remymaster.dll")) suite_dir = parent;
    }

    g_rep = fopen(out_path.c_str(), "w");
    if (!g_rep) {
        fprintf(stderr, "Cannot write %s\n", out_path.c_str());
        return 2;
    }

    SYSTEMTIME st{};
    GetLocalTime(&st);
    out("RemyMaster Doctor - diagnostics report");
    out("Generated: %04d-%02d-%02d %02d:%02d:%02d (local time)", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    out("Doctor:    RemyMaster-Doctor.exe v1.4 (build fingerprint + diagnostics)");
    {
        char self[MAX_PATH]{};
        GetModuleFileNameA(nullptr, self, MAX_PATH);
        char sha[65]{};
        if (rm_sha256_file(self, sha)) out("           RemyMaster-Doctor.exe sha256 %s", sha);
    }
    OSVERSIONINFOA vi{}; vi.dwOSVersionInfoSize = sizeof(vi);
    GetVersionExA(&vi);
    out("System:    Windows %lu.%lu build %lu  |  desktop %dx%d",
        (unsigned long)vi.dwMajorVersion, (unsigned long)vi.dwMinorVersion, (unsigned long)vi.dwBuildNumber,
        GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    out("Suite dir: %s", suite_dir.c_str());
    out("Game dir:  %s", game_dir.empty() ? "(not found)" : game_dir.c_str());
    out("");

    out("== GAME BUILD ==");
    if (overlay.empty()) {
        out("  overlay.exe NOT FOUND. Put RemyMaster-Doctor.exe in your Ratatouille suite folder");
        out("  (next to RemyMaster.exe) or pass the full path to overlay.exe.");
    } else {
        out("  file: %s", overlay.c_str());
        RmBuildAnalysis a{};
        if (!rm_analyze_file(overlay.c_str(), &a)) {
            out("  ERROR: %s", a.error);
            out("  VERDICT: NOT A READABLE 32-BIT GAME EXECUTABLE");
            rm_free_analysis(&a);
        } else {
            out("  size: %llu bytes   sha256: %s", a.file_size, a.sha256);
            out("  PE: image base 0x%08lX, size_of_image 0x%lX, timestamp 0x%08lX, checksum 0x%08lX",
                a.pe.image_base, a.pe.size_of_image, a.pe.timestamp, a.pe.checksum);
            out("  sites: %d/%d match the verified layout at the expected RVAs", a.sites_at_rva, a.sites_total);
            if (a.layout == 1) out("  VERDICT: VERIFIED BUILD - %s", a.label);
            else if (a.layout == 2) out("  VERDICT: SUPPORTED LAYOUT - %s", a.label);
            else out("  VERDICT: UNKNOWN BUILD LAYOUT - runs vanilla by default; share this report to get it supported");
            out("");
            analyze_sites(a, true);
            rm_free_analysis(&a);
        }
    }
    out("");

    out("== INSTALLED FILES ==");
    file_line("RemyMaster.exe", suite_dir + "\\RemyMaster.exe");
    file_line("remymaster.dll", suite_dir + "\\remymaster.dll");
    file_line("remymaster.ini", suite_dir + "\\remymaster.ini");
    file_line("_bink_proxy\\binkw32.dll", suite_dir + "\\_bink_proxy\\binkw32.dll");
    if (!game_dir.empty()) {
        file_line("Rat\\overlay.exe", overlay);
        file_line("Rat\\binkw32.dll", game_dir + "\\binkw32.dll");
        file_line("Rat\\binkw32_orig.dll", game_dir + "\\binkw32_orig.dll");
        file_line("Rat\\thumb.png", game_dir + "\\thumb.png");
    }
    out("  HD texture pack (_hd)        %s", dir_exists(suite_dir + "\\_hd") ? (std::to_string(count_files(suite_dir + "\\_hd", ".dds")) + " dds files").c_str() : "not installed");
    out("  HD 2D pack (_hd_2d)          %s", dir_exists(suite_dir + "\\_hd_2d") ? (std::to_string(count_files(suite_dir + "\\_hd_2d", ".dds")) + " dds files").c_str() : "not installed");
    out("  HQ audio pack                %s", file_exists(suite_dir + "\\_extras\\audio_hq\\audio_hq.dat") ? "installed" : "not installed");
    out("  optional cutscenes (_cutscenes) %s", dir_exists(suite_dir + "\\_cutscenes") ? (std::to_string(count_files(suite_dir + "\\_cutscenes", ".bik")) + " bik files").c_str() : "not installed (native cutscenes)");
    // Is Rat\binkw32.dll the RemyMaster proxy, the original, or neither?
    {
        std::string cur = game_dir + "\\binkw32.dll", proxy = suite_dir + "\\_bink_proxy\\binkw32.dll", orig = game_dir + "\\binkw32_orig.dll";
        if (!game_dir.empty() && file_exists(cur)) {
            char hc[65]{}, hp[65]{}, ho[65]{};
            rm_sha256_file(cur.c_str(), hc);
            bool is_proxy = file_exists(proxy) && rm_sha256_file(proxy.c_str(), hp) && strcmp(hc, hp) == 0;
            bool is_orig = file_exists(orig) && rm_sha256_file(orig.c_str(), ho) && strcmp(hc, ho) == 0;
            out("  binkw32 state: %s", is_proxy ? "RemyMaster HD-cutscene proxy installed" : (is_orig ? "original game DLL" : "other/unknown DLL"));
        }
    }
    out("");

    out("== CONFIG (remymaster.ini) ==");
    {
        FILE* f = fopen((suite_dir + "\\remymaster.ini").c_str(), "r");
        if (!f) out("  (missing)");
        else {
            char line[512];
            while (fgets(line, sizeof(line), f)) {
                std::string s = line;
                while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
                if (s.empty() || s[0] == ';' || s[0] == '#') continue;
                out("  %s", s.c_str());
            }
            fclose(f);
        }
    }
    out("");

    out("== LAST LOG (remymaster.log) ==");
    print_log_summary(suite_dir + "\\remymaster.log");
    out("");
    out("== NOTES ==");
    out("  * This report contains no game data or personal paths beyond the install folders.");
    out("  * Attach this file to the RemyMaster GitHub issue for unsupported builds; also");
    out("    mention which store/edition/language your Ratatouille PC copy came from.");
    out("  * Verified builds: 2007 PC no-CD variant (4,339,232 bytes, sha256");
    out("    93b29ac6df5f12a1c2af894cb2b44fe037d39e26c7fa08a50137410d4d943a47) and");
    out("    2007 PC original disc (4,339,232 bytes, sha256");
    out("    62488a0178be255bb15e37d2d88c90746b0f6602ddccd3340575e0728437ca73).");
    out("    Other builds run vanilla by default; Compatibility mode is experimental.");
    fclose(g_rep);
    g_rep = nullptr;

    if (!g_echo) {
        // quiet mode: still report the output path on stdout
        printf("%s\n", out_path.c_str());
    } else {
        printf("\nReport written to: %s\n", out_path.c_str());
        if (!no_wait && is_interactive()) {
            printf("Press Enter to close...");
            (void)getchar();
        }
    }
    return 0;
}
