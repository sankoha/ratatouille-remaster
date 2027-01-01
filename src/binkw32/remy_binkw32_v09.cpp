/* remy_binkw32.cpp - v0.9 high-res cutscene proxy around the original RAD binkw32.dll.
 *
 * The original RAD DLL (binkw32_orig.dll) does all decode / timing / audio.
 * We hand the game our own BINK struct (public copy) whose Width/Height are
 * scaled by `scale` from remymaster-bink.ini. For every frame, if an
 * AI-upscaled frame exists at <game>\_cutscenes\<VIDEO>\f<NNNNN>.jpg it is
 * decoded and copied into the game's surface; otherwise the original frame is
 * scaled bilinearly as a fallback. scale=1 = exact passthrough.
 *
 * v0.7: one worker thread decoded upcoming frames into a 6-slot ring ahead of
 * playback (GDI+ JPEG decode).
 * v0.8: larger ring (12) and ahead=8, worker above normal, start at frame 0,
 * bounded wait when the requested frame was already in flight.
 * v0.9: fixes the remaining stutter/black blink in the 01INT / 02RIVER /
 * family-chase cutscenes:
 *   - JPEG decode now goes through the Windows Imaging Component (WIC), which
 *     decodes the 2048x1024 frames in ~5 ms instead of GDI+'s 30-100+ ms on
 *     this workload; GDI+ is kept only as a fallback when WIC fails.
 *   - `prefetch_threads` (default 3, 1-4) worker threads claim frames inside
 *     the ahead window from a shared ring, so the slack is ~2-4x what 30 fps
 *     playback needs even when the game is busy.
 *   - ring 10 slots / default prefetch_ahead 6 (~200 ms cushion at 30 fps);
 *     stale decodes after a seek cannot overwrite a newer slot.
 *   - close summary reports ring/sync/miss counts, slow serves (>8 ms) and
 *     the worst serve time, so a stall is visible in %TEMP%\_binkdebug.log.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <wincodec.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

using namespace Gdiplus;

static HMODULE g_self, g_orig;
static volatile LONG g_state = 0; /* 0 uninit, 1 loading, 2 done */
static char g_logpath[MAX_PATH];
static char g_inipath[MAX_PATH];
static char g_framesdir[MAX_PATH];
static int g_scale = 4;
static int g_use_frames = 1;
static int g_prefetch = 1;
static int g_ahead = 6;
static int g_threads = 3;
static ULONG_PTR g_gdiplusToken = 0;
static void* g_scratch = NULL;
static size_t g_scratch_size = 0;
static LARGE_INTEGER g_freq;

#define PUB_DWORDS 12 /* public copy: W,H,Frames,FrameNum,LastFrm,Rate,RateDiv,ReadErr,OpenFlags,BinkType,Size,FrameSize */
#define RING 10
#define MAX_WORKERS 4

typedef struct {
    DWORD frame;
    volatile LONG state; /* 0 empty, 1 decoding (one worker owns it), 2 ready, 3 missing */
    unsigned char* data;
    size_t cap;
} PBINK_SLOT;

typedef struct {
    DWORD pub[PUB_DWORDS];
    void* orig;
    DWORD realW, realH, realFrames;
    char  name[64];
    CRITICAL_SECTION cs;
    HANDLE stop;
    HANDLE th[MAX_WORKERS];
    int nworkers;
    PBINK_SLOT ring[RING];
    /* v0.9 per-clip stats */
    long long dec_us, dec_n;
    int served, hits, syncs, misses, slow;
    double max_ms;
} PBINK;

static void dlog(const char* fmt, ...){
    FILE* f = fopen(g_logpath, "a");
    if(!f) return;
    va_list ap; va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

typedef void* (__stdcall *fn_BinkOpen)(const char*, DWORD);
typedef void  (__stdcall *fn_BinkClose)(void*);
typedef int   (__stdcall *fn_BinkDoFrame)(void*);
typedef void  (__stdcall *fn_BinkNextFrame)(void*);
typedef void  (__stdcall *fn_BinkGoto)(void*, DWORD, int);
typedef int   (__stdcall *fn_BinkPause)(void*, int);
typedef int   (__stdcall *fn_BinkWait)(void*);
typedef int   (__stdcall *fn_BinkShouldSkip)(void*);
typedef int   (__stdcall *fn_BinkCopyToBufferRect)(void*, void*, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD);
typedef int   (__stdcall *fn_BinkSetSoundSystem)(void*, DWORD);
typedef void* (__stdcall *fn_BinkOpenDirectSound)(DWORD);
typedef void  (__stdcall *fn_BinkSetSoundTrack)(DWORD, DWORD*);
typedef void  (__stdcall *fn_BinkSetVolume)(void*, DWORD, int);
typedef const char* (__stdcall *fn_BinkGetError)(void);
typedef void  (__stdcall *fn_BinkSetMemory)(void*, void*);

static fn_BinkOpen p_BinkOpen;
static fn_BinkClose p_BinkClose;
static fn_BinkDoFrame p_BinkDoFrame;
static fn_BinkNextFrame p_BinkNextFrame;
static fn_BinkGoto p_BinkGoto;
static fn_BinkPause p_BinkPause;
static fn_BinkWait p_BinkWait;
static fn_BinkShouldSkip p_BinkShouldSkip;
static fn_BinkCopyToBufferRect p_BinkCopyToBufferRect;
static fn_BinkSetSoundSystem p_BinkSetSoundSystem;
static fn_BinkOpenDirectSound p_BinkOpenDirectSound;
static fn_BinkSetSoundTrack p_BinkSetSoundTrack;
static fn_BinkSetVolume p_BinkSetVolume;
static fn_BinkGetError p_BinkGetError;
static fn_BinkSetMemory p_BinkSetMemory;

static void load_settings(void){
    char path[MAX_PATH];
    GetModuleFileNameA(g_self, path, MAX_PATH);
    char* slash = strrchr(path, '\\');
    if(slash) *slash = 0; /* ...\Rat */
    slash = strrchr(path, '\\');
    if(slash) *slash = 0; /* ...\Ratatouille */
    snprintf(g_inipath, sizeof(g_inipath), "%s\\remymaster-bink.ini", path);
    snprintf(g_framesdir, sizeof(g_framesdir), "%s\\_cutscenes", path);
    g_scale = (int)GetPrivateProfileIntA("bink", "scale", 4, g_inipath);
    if(g_scale < 1) g_scale = 1;
    if(g_scale > 4) g_scale = 4;
    g_use_frames = (int)GetPrivateProfileIntA("bink", "use_frames", 1, g_inipath);
    g_prefetch = (int)GetPrivateProfileIntA("bink", "prefetch", 1, g_inipath);
    g_ahead = (int)GetPrivateProfileIntA("bink", "prefetch_ahead", 6, g_inipath);
    if(g_ahead < 1) g_ahead = 1;
    if(g_ahead > RING - 1) g_ahead = RING - 1;
    g_threads = (int)GetPrivateProfileIntA("bink", "prefetch_threads", 3, g_inipath);
    if(g_threads < 1) g_threads = 1;
    if(g_threads > MAX_WORKERS) g_threads = MAX_WORKERS;
    if(g_threads > g_ahead) g_threads = g_ahead;
    dlog("settings: ini='%s' frames='%s' scale=%d use_frames=%d prefetch=%d ahead=%d threads=%d", g_inipath, g_framesdir, g_scale, g_use_frames, g_prefetch, g_ahead, g_threads);
}

static void ensure_orig(void){
    if(g_state == 2) return;
    if(InterlockedCompareExchange(&g_state, 1, 0) == 0){
        load_settings();
        QueryPerformanceFrequency(&g_freq);
        GdiplusStartupInput gi; gi.GdiplusVersion = 1; gi.DebugEventCallback = NULL; gi.SuppressBackgroundThread = FALSE; gi.SuppressExternalCodecs = FALSE;
        if(GdiplusStartup(&g_gdiplusToken, &gi, NULL) != Ok){ g_gdiplusToken = 0; dlog("GdiplusStartup failed"); }
        char path[MAX_PATH];
        GetModuleFileNameA(g_self, path, MAX_PATH);
        char* slash = strrchr(path, '\\');
        if(slash) strcpy(slash+1, "binkw32_orig.dll");
        else strcpy(path, "binkw32_orig.dll");
        g_orig = LoadLibraryA(path);
        DWORD e = GetLastError();
        dlog("load orig '%s' -> %p (err %lu)", path, g_orig, (unsigned long)e);
        if(g_orig){
            p_BinkOpen             = (fn_BinkOpen)GetProcAddress(g_orig, "_BinkOpen@8");
            p_BinkClose            = (fn_BinkClose)GetProcAddress(g_orig, "_BinkClose@4");
            p_BinkDoFrame          = (fn_BinkDoFrame)GetProcAddress(g_orig, "_BinkDoFrame@4");
            p_BinkNextFrame        = (fn_BinkNextFrame)GetProcAddress(g_orig, "_BinkNextFrame@4");
            p_BinkGoto             = (fn_BinkGoto)GetProcAddress(g_orig, "_BinkGoto@12");
            p_BinkPause            = (fn_BinkPause)GetProcAddress(g_orig, "_BinkPause@8");
            p_BinkWait             = (fn_BinkWait)GetProcAddress(g_orig, "_BinkWait@4");
            p_BinkShouldSkip       = (fn_BinkShouldSkip)GetProcAddress(g_orig, "_BinkShouldSkip@4");
            p_BinkCopyToBufferRect = (fn_BinkCopyToBufferRect)GetProcAddress(g_orig, "_BinkCopyToBufferRect@44");
            p_BinkSetSoundSystem   = (fn_BinkSetSoundSystem)GetProcAddress(g_orig, "_BinkSetSoundSystem@8");
            p_BinkOpenDirectSound  = (fn_BinkOpenDirectSound)GetProcAddress(g_orig, "_BinkOpenDirectSound@4");
            p_BinkSetSoundTrack    = (fn_BinkSetSoundTrack)GetProcAddress(g_orig, "_BinkSetSoundTrack@8");
            p_BinkSetVolume        = (fn_BinkSetVolume)GetProcAddress(g_orig, "_BinkSetVolume@12");
            p_BinkGetError         = (fn_BinkGetError)GetProcAddress(g_orig, "_BinkGetError@0");
            p_BinkSetMemory        = (fn_BinkSetMemory)GetProcAddress(g_orig, "_BinkSetMemory@8");
            dlog("resolved: open=%p close=%p doframe=%p next=%p goto=%p pause=%p wait=%p skip=%p copy=%p sndsys=%p sndopen=%p track=%p vol=%p err=%p mem=%p",
                p_BinkOpen,p_BinkClose,p_BinkDoFrame,p_BinkNextFrame,p_BinkGoto,p_BinkPause,p_BinkWait,p_BinkShouldSkip,
                p_BinkCopyToBufferRect,p_BinkSetSoundSystem,p_BinkOpenDirectSound,p_BinkSetSoundTrack,p_BinkSetVolume,
                p_BinkGetError,p_BinkSetMemory);
        }
        InterlockedExchange(&g_state, 2);
    } else {
        while(g_state != 2) SwitchToThread();
    }
}

static void sync_pub(PBINK* p){
    if(!p || !p->orig) return;
    memcpy(p->pub, p->orig, PUB_DWORDS * 4);
    p->pub[0] = p->realW * (DWORD)g_scale;
    p->pub[1] = p->realH * (DWORD)g_scale;
}

static void free_ring(PBINK* p){
    for(int i = 0; i < RING; ++i){
        if(p->ring[i].data){ HeapFree(GetProcessHeap(), 0, p->ring[i].data); p->ring[i].data = NULL; }
        p->ring[i].cap = 0;
        p->ring[i].state = 0;
    }
}

/* ---- WIC JPEG decode into packed BGRX (alpha 0), w*h pixels ---- */
static IWICImagingFactory* create_wic_factory(void){
    IWICImagingFactory* fac = NULL;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&fac))) fac = NULL;
    return fac;
}

static bool wic_read_rgb(const char* fp, unsigned char* dst, DWORD w, DWORD h, IWICImagingFactory* fac){
    if(!fac) return false;
    WCHAR wpath[MAX_PATH];
    if(!MultiByteToWideChar(CP_ACP, 0, fp, -1, wpath, MAX_PATH)) return false;
    IWICBitmapDecoder* dec = NULL;
    IWICBitmapFrameDecode* fr = NULL;
    IWICFormatConverter* cv = NULL;
    bool ok = false;
    HRESULT h1 = fac->CreateDecoderFromFilename(wpath, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec);
    HRESULT h2 = E_FAIL, h3 = E_FAIL, h4 = E_FAIL, h5 = E_FAIL; UINT bw = 0, bh = 0;
    if(SUCCEEDED(h1) && dec){
        h2 = dec->GetFrame(0, &fr);
        if(SUCCEEDED(h2) && fr){
            h3 = fac->CreateFormatConverter(&cv);
            if(SUCCEEDED(h3) && cv){
                h4 = cv->Initialize(fr, GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom);
                if(SUCCEEDED(h4)){
                    cv->GetSize(&bw, &bh);
                    if(bw == w && bh == h){
                        h5 = cv->CopyPixels(NULL, w * 4, w * h * 4, dst);
                        if(SUCCEEDED(h5)) ok = true;
                    }
                }
            }
        }
    }
    if(!ok){
        static volatile LONG once = 0;
        if(InterlockedIncrement(&once) <= 3)
            dlog("wic fail fp='%s' want=%ux%u got=%ux%u fac=%p dec=%p fr=%p cv=%p h1=0x%08lX h2=0x%08lX h3=0x%08lX h4=0x%08lX h5=0x%08lX",
                 fp, (unsigned)w, (unsigned)h, (unsigned)bw, (unsigned)bh, fac, dec, fr, cv, (unsigned long)h1, (unsigned long)h2, (unsigned long)h3, (unsigned long)h4, (unsigned long)h5);
    }
    if(cv) cv->Release();
    if(fr) fr->Release();
    if(dec) dec->Release();
    if(ok){
        /* WIC leaves the unused alpha byte at 255; the X8R8G8B8 style buffers
           the game passes expect what v0.7/v0.8 wrote (top byte 0). */
        DWORD* d = (DWORD*)dst;
        size_t n = (size_t)w * (size_t)h;
        for(size_t i = 0; i < n; ++i) d[i] &= 0x00FFFFFFu;
    }
    return ok;
}

/* ---- GDI+ fallback decode (v0.7/v0.8 path) ---- */
static bool read_jpg_gdi_once(const char* fp, unsigned char* dst, DWORD w, DWORD h){
    WCHAR wpath[MAX_PATH];
    if(!MultiByteToWideChar(CP_ACP, 0, fp, -1, wpath, MAX_PATH)) return false;
    Bitmap bm(wpath, FALSE);
    if(bm.GetLastStatus() != Ok) return false;
    if(bm.GetWidth() != w || bm.GetHeight() != h) return false;
    Rect r(0, 0, (INT)w, (INT)h);
    BitmapData bd;
    if(bm.LockBits(&r, ImageLockModeRead, PixelFormat32bppARGB, &bd) != Ok) return false;
    const unsigned char* src = (const unsigned char*)bd.Scan0;
    for(DWORD y = 0; y < h; y++){
        const DWORD* s = (const DWORD*)(src + (size_t)y * (size_t)bd.Stride);
        DWORD* o = (DWORD*)(dst + (size_t)y * (size_t)w * 4);
        for(DWORD x = 0; x < w; x++) o[x] = s[x] & 0x00FFFFFF;
    }
    bm.UnlockBits(&bd);
    return true;
}

static bool read_jpg_gdi(const char* fp, unsigned char* dst, DWORD w, DWORD h){
    if(!g_gdiplusToken) return false;
    if(read_jpg_gdi_once(fp, dst, w, h)) return true;
    Sleep(1);
    return read_jpg_gdi_once(fp, dst, w, h);
}

static bool decode_jpg(const char* fp, unsigned char* dst, DWORD w, DWORD h, IWICImagingFactory* fac){
    if(fac && wic_read_rgb(fp, dst, w, h, fac)) return true;
    return read_jpg_gdi(fp, dst, w, h);
}

static bool frame_path(PBINK* p, DWORD frame, char* fp, size_t cap){
    if(!p->name[0]) return false;
    snprintf(fp, cap, "%s\\%s\\f%05u.jpg", g_framesdir, p->name, (unsigned)frame);
    return true;
}

/* ---- prefetch worker: claims upcoming frames in [target, target+ahead) ---- */
static DWORD WINAPI prefetch_proc(LPVOID arg){
    PBINK* p = (PBINK*)arg;
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    IWICImagingFactory* fac = create_wic_factory();
    long long my_dec_us = 0, my_n = 0;
    while(WaitForSingleObject(p->stop, 0) == WAIT_TIMEOUT){
        if(!g_use_frames || g_scale <= 1 || !p->name[0]){ Sleep(5); continue; }
        DWORD target = *(volatile DWORD*)&p->pub[3];
        DWORD w = *(volatile DWORD*)&p->pub[0], h = *(volatile DWORD*)&p->pub[1];
        if(w == 0 || h == 0 || target > p->realFrames){ Sleep(2); continue; }
        DWORD f = 0;
        PBINK_SLOT* s = NULL;
        int claimed = 0;
        EnterCriticalSection(&p->cs);
        for(int i = 0; i < g_ahead; ++i){
            DWORD ff = target + (DWORD)i;
            if(ff > p->realFrames) break;
            PBINK_SLOT* ss = &p->ring[ff % RING];
            if(ss->state == 1) continue;                 /* another worker owns this slot buffer */
            if(ss->frame == ff && ss->state != 0) continue; /* already ready or known missing */
            ss->frame = ff;
            ss->state = 1;
            f = ff; s = ss; claimed = 1;
            break;
        }
        LeaveCriticalSection(&p->cs);
        if(!claimed){ Sleep(1); continue; }
        size_t need = (size_t)w * (size_t)h * 4;
        if(s->cap < need){
            if(s->data) HeapFree(GetProcessHeap(), 0, s->data);
            s->data = (unsigned char*)HeapAlloc(GetProcessHeap(), 0, need);
            s->cap = s->data ? need : 0;
        }
        bool ok = false;
        if(s->data){
            char fp[MAX_PATH];
            if(frame_path(p, f, fp, sizeof(fp))){
                LARGE_INTEGER t0, t1;
                QueryPerformanceCounter(&t0);
                ok = decode_jpg(fp, s->data, w, h, fac);
                QueryPerformanceCounter(&t1);
                long long us = (long long)((t1.QuadPart - t0.QuadPart) * 1000000LL / g_freq.QuadPart);
                my_dec_us += us; my_n++;
                EnterCriticalSection(&p->cs);
                p->dec_us += us; p->dec_n++;
                LeaveCriticalSection(&p->cs);
            }
        }
        EnterCriticalSection(&p->cs);
        if(s->frame == f) s->state = ok ? 2 : 3; /* drop stale result after a seek */
        LeaveCriticalSection(&p->cs);
    }
    if(my_n > 0) dlog("prefetch worker exit: %s decoded=%lld avg=%.1f ms/frame", p->name, my_n, (double)my_dec_us / 1000.0 / (double)my_n);
    if(fac) fac->Release();
    CoUninitialize();
    return 0;
}

/* Render-thread WIC factory for the synchronous fallback path. */
static IWICImagingFactory* sync_factory(void){
    static volatile LONG init = 0;
    static IWICImagingFactory* fac = NULL;
    if(InterlockedCompareExchange(&init, 1, 0) == 0){
        HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
        (void)hr; /* RPC_E_CHANGED_MODE is fine: COM is already up on this thread */
        fac = create_wic_factory();
        InterlockedExchange(&init, 2);
    } else {
        while(init != 2) SwitchToThread();
    }
    return fac;
}

static double qpc_ms(LARGE_INTEGER a, LARGE_INTEGER b){
    return (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)g_freq.QuadPart;
}

/* Try to serve an AI-upscaled frame for the current FrameNum.
 * returns 1 = served (ring or sync decode), 0 = miss (caller falls back). */
static int serve_jpg_frame(PBINK* p, void* dest, int destpitch, DWORD destx, DWORD desty, DWORD outW, DWORD outH){
    if(!g_use_frames || g_scale <= 1 || !p->name[0]) return 0;
    DWORD f = *(volatile DWORD*)&p->pub[3];
    LARGE_INTEGER t0, t1; QueryPerformanceCounter(&t0);
    PBINK_SLOT* s = &p->ring[f % RING];
    int mode = 0; /* 1 ring hit, 2 sync decode, -1 miss */
    const size_t need = (size_t)outW * (size_t)outH * 4;
    EnterCriticalSection(&p->cs);
    if(s->frame == f && s->state == 2 && s->cap >= need){
        unsigned char* d = (unsigned char*)dest + (size_t)desty * (size_t)destpitch + (size_t)destx * 4;
        for(DWORD y = 0; y < outH; y++)
            memcpy(d + (size_t)y * (size_t)destpitch, s->data + (size_t)y * (size_t)outW * 4, (size_t)outW * 4);
        mode = 1;
    }
    LeaveCriticalSection(&p->cs);
    if(mode == 0){
        /* synchronous decode on the caller thread (WIC first, GDI+ fallback) */
        char fp[MAX_PATH];
        if(frame_path(p, f, fp, sizeof(fp))){
            IWICImagingFactory* fac = sync_factory();
            unsigned char* d = (unsigned char*)dest + (size_t)desty * (size_t)destpitch + (size_t)destx * 4;
            if((DWORD)destpitch == outW * 4){
                if(decode_jpg(fp, d, outW, outH, fac)) mode = 2;
            } else {
                static unsigned char* tmp = NULL; static size_t tmpcap = 0;
                if(tmpcap < need){ if(tmp) HeapFree(GetProcessHeap(), 0, tmp); tmp = (unsigned char*)HeapAlloc(GetProcessHeap(), 0, need); tmpcap = tmp ? need : 0; }
                if(tmp && decode_jpg(fp, tmp, outW, outH, fac)){
                    for(DWORD y = 0; y < outH; y++) memcpy(d + (size_t)y * (size_t)destpitch, tmp + (size_t)y * (size_t)outW * 4, (size_t)outW * 4);
                    mode = 2;
                }
            }
        }
        if(mode == 0) mode = -1;
    }
    QueryPerformanceCounter(&t1);
    const double ms = qpc_ms(t0, t1);
    EnterCriticalSection(&p->cs);
    p->served++;
    if(mode == 1) p->hits++; else if(mode == 2) p->syncs++; else p->misses++;
    if(ms > p->max_ms) p->max_ms = ms;
    if(ms > 8.0) p->slow++;
    const int n = p->served;
    const int hits = p->hits, syncs = p->syncs, misses = p->misses, slow = p->slow;
    LeaveCriticalSection(&p->cs);
    if(n <= 3 || (n % 300) == 0){
        dlog("serve jpg #%d: %s frame=%u %ux%u %s in %.2f ms (ring hits %d, sync %d, miss %d, slow>8ms %d)", n, p->name, (unsigned)f, (unsigned)outW, (unsigned)outH,
             mode == 1 ? "RING" : (mode == 2 ? "SYNC" : "MISS"), ms, hits, syncs, misses, slow);
    }
    if(ms > 8.0 && slow <= 12){
        dlog("slow serve: %s frame=%u %s in %.2f ms (ring=%d sync=%d miss=%d)", p->name, (unsigned)f,
             mode == 1 ? "RING" : (mode == 2 ? "SYNC" : "MISS"), ms, hits, syncs, misses);
    }
    return mode > 0 ? 1 : 0;
}

static void blit_scale(PBINK* p, void* dest, int destpitch, DWORD destx, DWORD desty){
    DWORD sw = p->realW, sh = p->realH;
    DWORD dw = sw * (DWORD)g_scale, dh = sh * (DWORD)g_scale;
    const unsigned char* src = (const unsigned char*)g_scratch;
    unsigned char* d = (unsigned char*)dest + (size_t)desty * (size_t)destpitch + (size_t)destx * 4;
    for(DWORD y = 0; y < dh; y++){
        int syf = (int)((((long long)y * 2 + 1) * sh * 32768) / dh - 32768);
        int y0 = syf >> 16; unsigned fy = (unsigned)(syf & 0xFFFF);
        if(y0 < 0){ y0 = 0; fy = 0; }
        unsigned y1 = (unsigned)y0 + 1; if(y1 >= sh) y1 = sh - 1;
        const DWORD* r0 = (const DWORD*)(src + (size_t)y0 * sw * 4);
        const DWORD* r1 = (const DWORD*)(src + (size_t)y1 * sw * 4);
        DWORD* out = (DWORD*)(d + (size_t)y * (size_t)destpitch);
        unsigned wy0 = 65536 - fy, wy1 = fy;
        for(DWORD x = 0; x < dw; x++){
            int sxf = (int)((((long long)x * 2 + 1) * sw * 32768) / dw - 32768);
            int x0 = sxf >> 16; unsigned fx = (unsigned)(sxf & 0xFFFF);
            if(x0 < 0){ x0 = 0; fx = 0; }
            unsigned x1 = (unsigned)x0 + 1; if(x1 >= sw) x1 = sw - 1;
            DWORD p00 = r0[x0], p10 = r0[x1], p01 = r1[x0], p11 = r1[x1];
            unsigned w00 = ((65536 - fx) * wy0) >> 16, w10 = (fx * wy0) >> 16;
            unsigned w01 = ((65536 - fx) * wy1) >> 16, w11 = (fx * wy1) >> 16;
            unsigned r = (((p00 >> 16) & 0xFF) * w00 + ((p10 >> 16) & 0xFF) * w10 + ((p01 >> 16) & 0xFF) * w01 + ((p11 >> 16) & 0xFF) * w11) >> 16;
            unsigned g = (((p00 >> 8) & 0xFF) * w00 + ((p10 >> 8) & 0xFF) * w10 + ((p01 >> 8) & 0xFF) * w01 + ((p11 >> 8) & 0xFF) * w11) >> 16;
            unsigned b = ((p00 & 0xFF) * w00 + (p10 & 0xFF) * w10 + (p01 & 0xFF) * w01 + (p11 & 0xFF) * w11) >> 16;
            out[x] = (r << 16) | (g << 8) | b;
        }
    }
}

#define EXPORT extern "C" __declspec(dllexport)
#define O(h) ((h) ? ((PBINK*)(h))->orig : NULL)

EXPORT void* __stdcall BinkOpen(const char* name, DWORD flags){
    ensure_orig();
    if(!p_BinkOpen) return NULL;
    void* orig = p_BinkOpen(name, flags);
    if(!orig){ dlog("BinkOpen('%s', 0x%X) FAILED", name?name:"(null)", (unsigned)flags); return NULL; }
    PBINK* p = (PBINK*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(PBINK));
    if(!p){ if(p_BinkClose) p_BinkClose(orig); return NULL; }
    p->orig = orig;
    DWORD* d = (DWORD*)orig;
    p->realW = d[0]; p->realH = d[1]; p->realFrames = d[2];
    const char* base = name ? name : "";
    const char* s1 = strrchr(base, '\\'); if(s1) base = s1 + 1;
    base = strrchr(base, '/') ? strrchr(base, '/') + 1 : base;
    strncpy(p->name, base, sizeof(p->name) - 1);
    char* dot = strrchr(p->name, '.'); if(dot) *dot = 0;
    sync_pub(p);
    InitializeCriticalSection(&p->cs);
    p->stop = CreateEventA(NULL, TRUE, FALSE, NULL);
    if(g_prefetch && g_use_frames && g_scale > 1 && p->stop){
        int want = g_threads;
        for(int i = 0; i < want; ++i){
            HANDLE th = CreateThread(NULL, 0, prefetch_proc, p, 0, NULL);
            if(!th) break;
            SetThreadPriority(th, THREAD_PRIORITY_NORMAL);
            p->th[p->nworkers++] = th;
        }
    }
    if(p->nworkers > 0){
        /* v0.9: wait briefly for the first ahead frames before returning, so
           cold-cache / anti-virus first reads and JPEG warm-up happen at
           cutscene open (usually hidden by a fade) instead of as a sync stall
           on the first frames of playback. */
        LARGE_INTEGER t0, t1;
        QueryPerformanceCounter(&t0);
        DWORD first = *(volatile DWORD*)&p->pub[3];
        if(first == 0) first = 1;
        for(;;){
            int ready = 0, total = 0;
            EnterCriticalSection(&p->cs);
            for(int i = 0; i < g_ahead; ++i){
                DWORD ff = first + (DWORD)i;
                if(ff > p->realFrames) break;
                total++;
                PBINK_SLOT* ss = &p->ring[ff % RING];
                if(ss->frame == ff && (ss->state == 2 || ss->state == 3)) ready++;
            }
            LeaveCriticalSection(&p->cs);
            if(ready >= total) break;
            QueryPerformanceCounter(&t1);
            if(qpc_ms(t0, t1) > 500.0) break;
            Sleep(1);
        }
    }
    dlog("BinkOpen('%s', 0x%X) orig=%p pub=%p real=%ux%u frames=%u -> reported=%ux%u (scale=%d) name=%s prefetch=%s workers=%d",
         name?name:"(null)", (unsigned)flags, orig, p, (unsigned)p->realW, (unsigned)p->realH,
         (unsigned)p->realFrames, (unsigned)p->pub[0], (unsigned)p->pub[1], g_scale, p->name,
         p->nworkers ? "on" : "off", p->nworkers);
    return p;
}

EXPORT void __stdcall BinkClose(void* h){
    if(!h) return;
    PBINK* p = (PBINK*)h;
    dlog("BinkClose(%p) name=%s FrameNum=%u", h, p->name, (unsigned)p->pub[3]);
    ensure_orig();
    if(p->stop) SetEvent(p->stop);
    if(p->nworkers > 0){
        WaitForMultipleObjects((DWORD)p->nworkers, p->th, TRUE, 3000);
        for(int i = 0; i < p->nworkers; ++i){ CloseHandle(p->th[i]); p->th[i] = NULL; }
        p->nworkers = 0;
    }
    if(p->stop){ CloseHandle(p->stop); p->stop = NULL; }
    if(p->served > 0)
        dlog("close summary: %s served=%d ring=%d sync=%d miss=%d slow>8ms=%d max_serve=%.2f ms | worker decoded=%lld avg=%.1f ms/frame",
             p->name, p->served, p->hits, p->syncs, p->misses, p->slow, p->max_ms,
             p->dec_n, p->dec_n ? (double)p->dec_us / 1000.0 / (double)p->dec_n : 0.0);
    free_ring(p);
    DeleteCriticalSection(&p->cs);
    if(p->orig && p_BinkClose) p_BinkClose(p->orig);
    HeapFree(GetProcessHeap(), 0, p);
}

EXPORT int __stdcall BinkDoFrame(void* h){
    ensure_orig();
    PBINK* p = (PBINK*)h;
    if(!p || !p_BinkDoFrame) return 0;
    int r = p_BinkDoFrame(p->orig);
    sync_pub(p);
    return r;
}

EXPORT void __stdcall BinkNextFrame(void* h){
    ensure_orig();
    PBINK* p = (PBINK*)h;
    if(!p || !p_BinkNextFrame) return;
    p_BinkNextFrame(p->orig);
    sync_pub(p);
}

EXPORT void __stdcall BinkGoto(void* h, DWORD frame, int flags){
    ensure_orig();
    PBINK* p = (PBINK*)h;
    if(!p || !p_BinkGoto) return;
    p_BinkGoto(p->orig, frame, flags);
    sync_pub(p);
    dlog("BinkGoto(%p, name=%s frame=%u, flags=%d)", h, p->name, (unsigned)frame, flags);
}

EXPORT int __stdcall BinkPause(void* h, int pause){
    ensure_orig();
    PBINK* p = (PBINK*)h;
    if(!p || !p_BinkPause) return 0;
    int r = p_BinkPause(p->orig, pause);
    sync_pub(p);
    return r;
}

EXPORT int __stdcall BinkWait(void* h){
    ensure_orig();
    PBINK* p = (PBINK*)h;
    if(!p || !p_BinkWait) return 0;
    int r = p_BinkWait(p->orig);
    sync_pub(p);
    return r;
}

EXPORT int __stdcall BinkShouldSkip(void* h){
    ensure_orig();
    PBINK* p = (PBINK*)h;
    if(!p || !p_BinkShouldSkip) return 0;
    int r = p_BinkShouldSkip(p->orig);
    sync_pub(p);
    return r;
}

EXPORT int __stdcall BinkCopyToBufferRect(void* h, void* dest, int destpitch, DWORD destheight, DWORD destx, DWORD desty, DWORD srcx, DWORD srcy, DWORD srcw, DWORD srch, DWORD flags){
    ensure_orig();
    PBINK* p = (PBINK*)h;
    if(!p || !p_BinkCopyToBufferRect) return 0;
    static int n = 0; n++;
    if(n <= 3 || (n % 2000) == 0)
        dlog("CopyRect #%d: name=%s dest=%p pitch=%d desth=%u dxy=%u,%u sxy=%u,%u wh=%u,%u flags=0x%X FrameNum=%u | real=%ux%u reported=%ux%u",
             n, p->name, dest, destpitch, (unsigned)destheight, (unsigned)destx, (unsigned)desty, (unsigned)srcx, (unsigned)srcy,
             (unsigned)srcw, (unsigned)srch, (unsigned)flags, (unsigned)p->pub[3],
             (unsigned)p->realW, (unsigned)p->realH, (unsigned)p->pub[0], (unsigned)p->pub[1]);
    if(g_scale <= 1 || (flags & 0xF) != 3 || !dest || destpitch <= 0)
        return p_BinkCopyToBufferRect(p->orig, dest, destpitch, destheight, destx, desty, srcx, srcy, srcw, srch, flags);
    if(serve_jpg_frame(p, dest, destpitch, destx, desty, p->pub[0], p->pub[1]))
        return 0;
    static int miss = 0; miss++;
    if(miss <= 3 || (miss % 300) == 0)
        dlog("jpg miss #%d name=%s frame=%u -> bilinear fallback", miss, p->name, (unsigned)p->pub[3]);
    size_t need = (size_t)p->realW * p->realH * 4;
    if(!g_scratch || g_scratch_size < need){
        if(g_scratch) HeapFree(GetProcessHeap(), 0, g_scratch);
        g_scratch = HeapAlloc(GetProcessHeap(), 0, need);
        g_scratch_size = g_scratch ? need : 0;
    }
    if(!g_scratch) return p_BinkCopyToBufferRect(p->orig, dest, destpitch, destheight, destx, desty, srcx, srcy, srcw, srch, flags);
    int r = p_BinkCopyToBufferRect(p->orig, g_scratch, (int)p->realW * 4, p->realH, 0, 0, 0, 0, p->realW, p->realH, flags);
    blit_scale(p, dest, destpitch, destx, desty);
    return r;
}

EXPORT int __stdcall BinkSetSoundSystem(void* fn, DWORD param){
    ensure_orig();
    if(!p_BinkSetSoundSystem) return 0;
    return p_BinkSetSoundSystem(fn, param);
}

EXPORT void* __stdcall BinkOpenDirectSound(DWORD param){
    ensure_orig();
    if(!p_BinkOpenDirectSound) return NULL;
    return p_BinkOpenDirectSound(param);
}

EXPORT void __stdcall BinkSetSoundTrack(DWORD total, DWORD* tracks){
    ensure_orig();
    if(p_BinkSetSoundTrack) p_BinkSetSoundTrack(total, tracks);
}

EXPORT void __stdcall BinkSetVolume(void* h, DWORD track, int vol){
    ensure_orig();
    if(p_BinkSetVolume) p_BinkSetVolume(O(h), track, vol);
}

EXPORT const char* __stdcall BinkGetError(void){
    ensure_orig();
    if(!p_BinkGetError) return "";
    return p_BinkGetError();
}

EXPORT void __stdcall BinkSetMemory(void* a, void* b){
    ensure_orig();
    if(p_BinkSetMemory) p_BinkSetMemory(a, b);
}

BOOL APIENTRY DllMain(HMODULE m, DWORD r, LPVOID l){
    (void)l;
    if(r == DLL_PROCESS_ATTACH){
        g_self = m;
        DWORD n = GetTempPathA(MAX_PATH, g_logpath);
        if(n == 0 || n >= MAX_PATH) lstrcpyA(g_logpath, "C:\\Users\\ICY\\AppData\\Local\\Temp\\");
        lstrcatA(g_logpath, "_binkdebug.log");
        FILE* f = fopen(g_logpath, "w");
        if(f){ SYSTEMTIME st; GetLocalTime(&st); fprintf(f, "=== remy bink proxy v0.9 run %04d-%02d-%02d %02d:%02d:%02d ===\n", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond); fclose(f); }
    }
    return TRUE;
}
