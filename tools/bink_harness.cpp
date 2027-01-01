/* bink_harness - isolated playback benchmark for the RemyMaster Bink proxy.
 * Loads a binkw32.dll (proxy) from the given Rat dir, opens a real .BIK and
 * plays N frames at the clip's own frame rate, copying into a Bink-sized
 * buffer exactly like the game's cutscene player. No window, no D3D.
 *
 * usage: bink_harness <rat_dir> <bik_path> <frames> [fps_override]
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mmsystem.h>

typedef void* (__stdcall *fn_BinkOpen)(const char*, DWORD);
typedef void  (__stdcall *fn_BinkClose)(void*);
typedef int   (__stdcall *fn_BinkDoFrame)(void*);
typedef void  (__stdcall *fn_BinkNextFrame)(void*);
typedef int   (__stdcall *fn_BinkWait)(void*);
typedef int   (__stdcall *fn_BinkCopyToBufferRect)(void*, void*, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD);

static LARGE_INTEGER g_freq;
static LARGE_INTEGER g_t0;
static double now_ms(void){
    LARGE_INTEGER t; QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - g_t0.QuadPart) * 1000.0 / (double)g_freq.QuadPart;
}
static void sleep_until(double target_ms){
    for(;;){
        double remain = target_ms - now_ms();
        if(remain <= 0.0) break;
        if(remain > 2.0) Sleep((DWORD)(remain - 1.0));
        else SwitchToThread();
    }
}

int main(int argc, char** argv){
    if(argc < 4){ printf("usage: bink_harness <rat_dir> <bik_path> <frames> [fps_override]\n"); return 2; }
    const char* rat = argv[1];
    const char* bik = argv[2];
    int frames = atoi(argv[3]);
    double fps_override = argc > 4 ? atof(argv[4]) : 0.0;

    SetCurrentDirectoryA(rat);
    HMODULE h = LoadLibraryA("binkw32.dll");
    if(!h){ printf("LoadLibrary binkw32.dll failed err=%lu\n", (unsigned long)GetLastError()); return 1; }
    fn_BinkOpen pOpen = (fn_BinkOpen)GetProcAddress(h, "_BinkOpen@8");
    fn_BinkClose pClose = (fn_BinkClose)GetProcAddress(h, "_BinkClose@4");
    fn_BinkDoFrame pDoFrame = (fn_BinkDoFrame)GetProcAddress(h, "_BinkDoFrame@4");
    fn_BinkNextFrame pNext = (fn_BinkNextFrame)GetProcAddress(h, "_BinkNextFrame@4");
    fn_BinkWait pWait = (fn_BinkWait)GetProcAddress(h, "_BinkWait@4");
    fn_BinkCopyToBufferRect pCopy = (fn_BinkCopyToBufferRect)GetProcAddress(h, "_BinkCopyToBufferRect@44");
    if(!pOpen || !pClose || !pDoFrame || !pNext || !pWait || !pCopy){ printf("missing exports\n"); return 1; }

    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_t0);
    timeBeginPeriod(1);

    void* b = pOpen(bik, 0x4000);
    if(!b){ printf("BinkOpen failed\n"); return 1; }
    DWORD* pub = (DWORD*)b;
    DWORD w = pub[0], hgt = pub[1], nframes = pub[2], rate = pub[5], ratediv = pub[6];
    double fps = fps_override > 0.0 ? fps_override : (ratediv ? (double)rate / (double)ratediv : 30.0);
    if(fps < 1.0 || fps > 240.0) fps = 30.0;
    printf("open: reported=%ux%u frames=%u rate=%u/%u fps=%.3f play=%d\n", w, hgt, nframes, rate, ratediv, fps, frames);
    fflush(stdout);

    size_t bytes = (size_t)w * (size_t)hgt * 4;
    unsigned char* dest = (unsigned char*)malloc(bytes);
    if(!dest){ printf("oom %zu\n", bytes); return 1; }
    memset(dest, 0, bytes);

    int sync_frames = 0, slow_frames = 0; /* slow = copy call took > 8 ms */
    double max_copy = 0.0, sum_copy = 0.0;
    int first_frames = 8;
    double next = now_ms();
    for(int i = 0; i < frames && (DWORD)i < nframes; ++i){
        pDoFrame(b);
        while(pWait(b)) { SwitchToThread(); }
        double c0 = now_ms();
        pCopy(b, dest, (int)w * 4, hgt, 0, 0, 0, 0, w, hgt, 0x3);
        double c1 = now_ms();
        double dt = c1 - c0;
        sum_copy += dt; if(dt > max_copy) max_copy = dt;
        if(dt > 8.0) slow_frames++;
        if(i < first_frames) printf("  frame %d: FrameNum=%u copy %.2f ms (first bytes %02X %02X %02X %02X)\n", i, pub[3], dt, dest[0], dest[1], dest[2], dest[3]);
        pNext(b);
        next += 1000.0 / fps;
        sleep_until(next);
    }
    double total = now_ms();
    pClose(b);
    free(dest);
    timeEndPeriod(1);
    printf("done: %d frames in %.1f ms (%.2f ms/frame), copy avg %.2f ms, max %.2f ms, copy>8ms %d\n",
           frames, total, total / (double)frames, sum_copy / (double)frames, max_copy, slow_frames);
    return 0;
}
