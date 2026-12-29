// Shared build-identification helpers for RemyMaster (hook, doctor, launcher).
// Header-only, C++17, x86/Windows.
#pragma once
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <string>
#include <vector>
#include "sites_table.h"

// ---------------------------------------------------------------------------
// SHA-256 (compact, self-contained; avoids an extra DLL dependency)
// ---------------------------------------------------------------------------
struct RmSha256 {
    uint32_t h[8];
    uint64_t total;
    unsigned char buf[64];
    size_t fill;

    static uint32_t ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

    void init() {
        h[0] = 0x6a09e667u; h[1] = 0xbb67ae85u; h[2] = 0x3c6ef372u; h[3] = 0xa54ff53au;
        h[4] = 0x510e527fu; h[5] = 0x9b05688cu; h[6] = 0x1f83d9abu; h[7] = 0x5be0cd19u;
        total = 0;
        fill = 0;
    }
    void block(const unsigned char* p) {
        static const uint32_t k[64] = {
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
            0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
            0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
            0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
            0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
            0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
            0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
            0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
        };
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (uint32_t(p[i * 4]) << 24) | (uint32_t(p[i * 4 + 1]) << 16) | (uint32_t(p[i * 4 + 2]) << 8) | uint32_t(p[i * 4 + 3]);
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const uint32_t S1 = ror(e, 6) ^ ror(e, 11) ^ ror(e, 25);
            const uint32_t ch = (e & f) ^ ((~e) & g);
            const uint32_t t1 = hh + S1 + ch + k[i] + w[i];
            const uint32_t S0 = ror(a, 2) ^ ror(a, 13) ^ ror(a, 22);
            const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t t2 = S0 + maj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    void update(const void* data, size_t n) {
        const unsigned char* p = static_cast<const unsigned char*>(data);
        total += n;
        while (n) {
            size_t take = 64 - fill;
            if (take > n) take = n;
            memcpy(buf + fill, p, take);
            fill += take; p += take; n -= take;
            if (fill == 64) { block(buf); fill = 0; }
        }
    }
    void final(unsigned char out[32]) {
        const uint64_t bits = total * 8;
        const unsigned char one = 0x80, zero = 0;
        update(&one, 1);
        while (fill != 56) update(&zero, 1);
        unsigned char lenb[8];
        for (int i = 0; i < 8; ++i) lenb[i] = static_cast<unsigned char>(bits >> (56 - 8 * i));
        update(lenb, 8);
        for (int i = 0; i < 8; ++i) {
            out[i * 4] = static_cast<unsigned char>(h[i] >> 24);
            out[i * 4 + 1] = static_cast<unsigned char>(h[i] >> 16);
            out[i * 4 + 2] = static_cast<unsigned char>(h[i] >> 8);
            out[i * 4 + 3] = static_cast<unsigned char>(h[i]);
        }
    }
};

inline void rm_hex(const unsigned char* d, size_t n, char* out) {
    static const char* H = "0123456789abcdef";
    for (size_t i = 0; i < n; ++i) {
        out[i * 2] = H[d[i] >> 4];
        out[i * 2 + 1] = H[d[i] & 15];
    }
    out[n * 2] = 0;
}

inline bool rm_sha256_file(const char* path, char out_hex[65], unsigned long long* size_out = nullptr) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    RmSha256 c; c.init();
    unsigned char buf[65536];
    size_t n;
    unsigned long long total = 0;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) { c.update(buf, n); total += n; }
    const bool err = ferror(f) != 0;
    fclose(f);
    if (err) return false;
    unsigned char d[32]; c.final(d); rm_hex(d, 32, out_hex);
    if (size_out) *size_out = total;
    return true;
}

// ---------------------------------------------------------------------------
// Known / tested builds. Add an entry after a build has been tested.
// ---------------------------------------------------------------------------
struct RmKnownBuild {
    const char* id;
    const char* label;
    unsigned long long size;
    const char* sha256;
    unsigned long size_of_image;
    const char* notes;
};
static const RmKnownBuild kRmKnownBuilds[] = {
    {
        "pc-2007-nocd",
        "2007 PC no-CD variant",
        4339232ULL,
        "93b29ac6df5f12a1c2af894cb2b44fe037d39e26c7fa08a50137410d4d943a47",
        0x45E000u,
        "Common 2007 PC no-CD executable (TNT Forever! header marker); all 50 sites at the verified RVAs; stability matrix 4/4."
    },
    {
        "pc-2007-disc",
        "2007 PC original disc",
        4339232ULL,
        "62488a0178be255bb15e37d2d88c90746b0f6602ddccd3340575e0728437ca73",
        0x45E000u,
        "Unmodified 2007 PC disc executable; 49/50 sites at the verified RVAs; disc.bypass3 is already applied (EB); stability matrix 4/4."
    },
};
static const int kRmKnownBuildCount = static_cast<int>(sizeof(kRmKnownBuilds) / sizeof(kRmKnownBuilds[0]));

inline int rm_find_known_build(unsigned long long size, const char* sha256_lower) {
    for (int i = 0; i < kRmKnownBuildCount; ++i) {
        if (kRmKnownBuilds[i].size == size && strcmp(kRmKnownBuilds[i].sha256, sha256_lower) == 0) return i;
    }
    return -1;
}

// ---------------------------------------------------------------------------
// PE32 helpers
// ---------------------------------------------------------------------------
struct RmSec { DWORD va, vs, rs, ro; };

struct RmPeInfo {
    DWORD image_base, size_of_image, timestamp, checksum;
    DWORD import_rva, import_size;
    int nsec;
    RmSec sec[16];
    unsigned char* buf;      // analysis-owned file image (set by rm_analyze_file)
    size_t buf_size;

    bool parse(const unsigned char* d, size_t n) {
        image_base = size_of_image = timestamp = checksum = import_rva = import_size = 0;
        nsec = 0;
        if (!d || n < 0x100 || d[0] != 'M' || d[1] != 'Z') return false;
        const DWORD lf = *reinterpret_cast<const DWORD*>(d + 0x3C);
        if (static_cast<size_t>(lf) + 24 > n || memcmp(d + lf, "PE\0\0", 4) != 0) return false;
        const DWORD coff = lf + 4;
        timestamp = *reinterpret_cast<const DWORD*>(d + coff + 4);
        const WORD nsc = *reinterpret_cast<const WORD*>(d + coff + 2);
        const WORD optsz = *reinterpret_cast<const WORD*>(d + coff + 16);
        const DWORD opt = coff + 20;
        if (static_cast<size_t>(opt) + optsz > n || optsz < 96 || *reinterpret_cast<const WORD*>(d + opt) != 0x10B) return false;
        image_base = *reinterpret_cast<const DWORD*>(d + opt + 28);
        size_of_image = *reinterpret_cast<const DWORD*>(d + opt + 56);
        checksum = *reinterpret_cast<const DWORD*>(d + opt + 64);
        const DWORD nrva = *reinterpret_cast<const DWORD*>(d + opt + 92);
        if (nrva > 1 && optsz >= 96 + 16) {
            import_rva = *reinterpret_cast<const DWORD*>(d + opt + 96 + 8);
            import_size = *reinterpret_cast<const DWORD*>(d + opt + 96 + 12);
        }
        nsec = nsc > 16 ? 16 : nsc;
        const DWORD st = opt + optsz;
        for (int i = 0; i < nsec; ++i) {
            const DWORD o = st + i * 40;
            if (static_cast<size_t>(o) + 40 > n) { nsec = i; break; }
            sec[i].vs = *reinterpret_cast<const DWORD*>(d + o + 8);
            sec[i].va = *reinterpret_cast<const DWORD*>(d + o + 12);
            sec[i].rs = *reinterpret_cast<const DWORD*>(d + o + 16);
            sec[i].ro = *reinterpret_cast<const DWORD*>(d + o + 20);
        }
        return nsec > 0;
    }
    DWORD fo(DWORD rva) const {
        for (int i = 0; i < nsec; ++i) {
            const DWORD span = sec[i].vs > sec[i].rs ? sec[i].vs : sec[i].rs;
            if (rva >= sec[i].va && rva < sec[i].va + span) {
                const DWORD off = rva - sec[i].va;
                if (off >= sec[i].rs) return 0xFFFFFFFFu;
                return sec[i].ro + off;
            }
        }
        return 0xFFFFFFFFu;
    }
};

// Pointer inside the analysis-owned file buffer for a given RVA (used by doctor).
inline const unsigned char* rm_pe_ptr(const RmPeInfo* pe, DWORD rva, DWORD len) {
    if (!pe || !pe->buf) return nullptr;
    const DWORD f = pe->fo(rva);
    if (f == 0xFFFFFFFFu || static_cast<size_t>(f) + len > pe->buf_size) return nullptr;
    return pe->buf + f;
}

// ---------------------------------------------------------------------------
// Site signatures
// ---------------------------------------------------------------------------
inline bool rm_sig_matches(const unsigned char* p, const RmSiteDef* s) {
    for (int i = 0; i < s->sig_len; ++i) {
        if (s->mask[i] && p[i] != s->sig[i]) return false;
    }
    return true;
}

// Count how many known sites match the verified layout at their expected RVAs.
inline int rm_layout_matches(const unsigned char* base, DWORD size) {
    int hits = 0;
    for (int i = 0; i < kRmSiteCount; ++i) {
        const RmSiteDef& s = kRmSites[i];
        if (static_cast<unsigned long>(s.rva) + s.sig_len <= size && rm_sig_matches(base + s.rva, &s)) ++hits;
    }
    return hits;
}

// Scan a mapped image (memory) for one site signature. Returns hit count
// (capped at 8); *first_found receives the first hit RVA.
inline int rm_scan_site_mem(const unsigned char* base, DWORD size, const RmSiteDef* s, unsigned long* first_found) {
    if (first_found) *first_found = 0;
    int hits = 0;
    const int sl = s->sig_len;
    if (!base || size < static_cast<DWORD>(sl)) return 0;
    int anchor = -1;
    for (int i = 0; i < sl; ++i) if (s->mask[i]) { anchor = i; break; }
    if (anchor < 0) return 0;
    const unsigned char a = s->sig[anchor];
    const DWORD limit = size - static_cast<DWORD>(sl);
    for (DWORD r = 0; r <= limit; ++r) {
        const unsigned char* p = base + r;
        if (p[anchor] != a) continue;
        int i = 0;
        for (; i < sl; ++i) if (s->mask[i] && p[i] != s->sig[i]) break;
        if (i == sl) {
            if (hits == 0 && first_found) *first_found = static_cast<unsigned long>(r);
            if (++hits >= 8) break;
        }
    }
    return hits;
}

// Scan a PE file image on disk (section raw data only).
inline int rm_scan_site_file(const unsigned char* data, size_t size, const RmPeInfo& pe, const RmSiteDef* s, unsigned long* first_rva) {
    if (first_rva) *first_rva = 0;
    int hits = 0;
    const int sl = s->sig_len;
    int anchor = -1;
    for (int i = 0; i < sl; ++i) if (s->mask[i]) { anchor = i; break; }
    if (anchor < 0) return 0;
    const unsigned char a = s->sig[anchor];
    for (int si = 0; si < pe.nsec && hits < 8; ++si) {
        const RmSec& sc = pe.sec[si];
        if (sc.rs < static_cast<DWORD>(sl) || static_cast<size_t>(sc.ro) + sc.rs > size) continue;
        const unsigned char* blob = data + sc.ro;
        const DWORD limit = sc.rs - static_cast<DWORD>(sl);
        for (DWORD r = 0; r <= limit; ++r) {
            const unsigned char* p = blob + r;
            if (p[anchor] != a) continue;
            int i = 0;
            for (; i < sl; ++i) if (s->mask[i] && p[i] != s->sig[i]) break;
            if (i == sl) {
                if (hits == 0 && first_rva) *first_rva = static_cast<unsigned long>(sc.va + r);
                if (++hits >= 8) break;
            }
        }
    }
    return hits;
}

// Case-insensitive substring test (used for import DLL name matching).
inline bool rm_contains_ci(const char* hay, const char* needle) {
    if (!needle || !*needle) return true;
    if (!hay) return false;
    const size_t nl = strlen(needle);
    for (const char* p = hay; *p; ++p) {
        size_t i = 0;
        while (i < nl && p[i] && tolower(static_cast<unsigned char>(p[i])) == tolower(static_cast<unsigned char>(needle[i]))) ++i;
        if (i == nl) return true;
    }
    return false;
}

// Find an imported function's IAT slot by walking the import directory.
// dll: substring of the import DLL name (e.g. "d3d9.dll", "xinput"); nullptr = any.
// name: import name; nullptr when matching by ordinal.
// ordinal: import ordinal when name == nullptr (e.g. XInputGetState ordinal 2).
inline void** rm_find_iat_mem(const unsigned char* base, const char* dll, const char* name, int ordinal = 0) {
    if (!base) return nullptr;
    const IMAGE_DOS_HEADER* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
    const DWORD lf = static_cast<DWORD>(dos->e_lfanew);
    const IMAGE_NT_HEADERS32* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + lf);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return nullptr;
    const DWORD size = nt->OptionalHeader.SizeOfImage;
    const IMAGE_DATA_DIRECTORY& dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dd.VirtualAddress || dd.VirtualAddress + 20 > size) return nullptr;
    const IMAGE_IMPORT_DESCRIPTOR* imp = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dd.VirtualAddress);
    for (; imp->Name && reinterpret_cast<const unsigned char*>(imp) + sizeof(*imp) <= base + size; ++imp) {
        if (imp->Name >= size) continue;
        const char* mod = reinterpret_cast<const char*>(base + imp->Name);
        if (dll && !rm_contains_ci(mod, dll)) continue;
        const DWORD thunk_rva = imp->OriginalFirstThunk ? imp->OriginalFirstThunk : imp->FirstThunk;
        if (!thunk_rva || !imp->FirstThunk || thunk_rva >= size || imp->FirstThunk >= size) continue;
        const IMAGE_THUNK_DATA32* names = reinterpret_cast<const IMAGE_THUNK_DATA32*>(base + thunk_rva);
        IMAGE_THUNK_DATA32* iat = reinterpret_cast<IMAGE_THUNK_DATA32*>(const_cast<unsigned char*>(base) + imp->FirstThunk);
        for (DWORD i = 0; reinterpret_cast<const unsigned char*>(&names[i]) + 4 <= base + size; ++i) {
            const DWORD v = names[i].u1.AddressOfData;
            if (!v) break;
            if (v & IMAGE_ORDINAL_FLAG32) {
                if (!name && ordinal > 0 && static_cast<int>(v & 0xFFFF) == ordinal) {
                    return reinterpret_cast<void**>(&iat[i].u1.Function);
                }
                continue;
            }
            if (!name) continue;
            if (v + 3 > size) continue;
            const IMAGE_IMPORT_BY_NAME* ibn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + v);
            if (strcmp(reinterpret_cast<const char*>(ibn->Name), name) == 0) {
                return reinterpret_cast<void**>(&iat[i].u1.Function);
            }
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// File analysis (doctor)
// ---------------------------------------------------------------------------
struct RmSiteCheck {
    unsigned char at_rva;     // 1 = signature matches at the retail RVA
    unsigned char scan_hits;  // signature hits elsewhere (capped at 8)
    unsigned long found_rva;  // first relocated hit when scan_hits == 1
};

struct RmBuildAnalysis {
    bool ok;
    char error[200];
    unsigned long long file_size;
    char sha256[65];
    char label[128];
    int known_idx;
    int layout;               // 1 = verified hash, 2 = same site layout (hash differs), 0 = unknown
    RmPeInfo pe;
    int sites_total, sites_at_rva, sites_relocatable;
    RmSiteCheck checks[128];
    std::vector<unsigned char> buf;
};

inline void rm_free_analysis(RmBuildAnalysis* a) {
    if (!a) return;
    a->buf.clear();
    a->buf.shrink_to_fit();
    a->pe.buf = nullptr;
    a->pe.buf_size = 0;
    a->ok = false;
}

inline bool rm_analyze_file(const char* exe_path, RmBuildAnalysis* a) {
    a->ok = false;
    a->error[0] = 0;
    a->file_size = 0;
    a->sha256[0] = 0;
    a->label[0] = 0;
    a->known_idx = -1;
    a->layout = 0;
    a->sites_total = a->sites_at_rva = a->sites_relocatable = 0;
    a->pe = RmPeInfo{};
    memset(a->checks, 0, sizeof(a->checks));
    a->buf.clear();
    FILE* f = fopen(exe_path, "rb");
    if (!f) {
        snprintf(a->error, sizeof(a->error), "cannot open %s", exe_path);
        return false;
    }
    fseek(f, 0, SEEK_END);
    const long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) {
        fclose(f);
        snprintf(a->error, sizeof(a->error), "cannot read %s", exe_path);
        return false;
    }
    a->buf.resize(static_cast<size_t>(sz));
    const size_t got = fread(a->buf.data(), 1, a->buf.size(), f);
    fclose(f);
    if (got != a->buf.size()) {
        rm_free_analysis(a);
        snprintf(a->error, sizeof(a->error), "short read on %s", exe_path);
        return false;
    }
    a->file_size = static_cast<unsigned long long>(a->buf.size());
    {
        RmSha256 c; c.init(); c.update(a->buf.data(), a->buf.size());
        unsigned char d[32]; c.final(d); rm_hex(d, 32, a->sha256);
    }
    if (!a->pe.parse(a->buf.data(), a->buf.size())) {
        rm_free_analysis(a);
        snprintf(a->error, sizeof(a->error), "overlay.exe is not a valid 32-bit PE file");
        return false;
    }
    a->pe.buf = a->buf.data();
    a->pe.buf_size = a->buf.size();
    a->known_idx = rm_find_known_build(a->file_size, a->sha256);
    a->sites_total = kRmSiteCount < 128 ? kRmSiteCount : 128;
    for (int i = 0; i < a->sites_total; ++i) {
        const RmSiteDef& s = kRmSites[i];
        const unsigned char* p = rm_pe_ptr(&a->pe, s.rva, s.sig_len);
        if (p && rm_sig_matches(p, &s)) {
            a->checks[i].at_rva = 1;
            a->sites_at_rva++;
        } else {
            unsigned long frva = 0;
            const int hits = rm_scan_site_file(a->buf.data(), a->buf.size(), a->pe, &s, &frva);
            a->checks[i].scan_hits = static_cast<unsigned char>(hits > 255 ? 255 : hits);
            a->checks[i].found_rva = frva;
            if (hits == 1) a->sites_relocatable++;
        }
    }
    if (a->known_idx >= 0) {
        a->layout = 1;
        snprintf(a->label, sizeof(a->label), "%s", kRmKnownBuilds[a->known_idx].label);
    } else if (a->sites_at_rva == a->sites_total) {
        a->label[0] = 0;
        a->layout = 2;
        snprintf(a->label, sizeof(a->label), "Same patch-site layout as the verified 2007 PC builds (file hash differs)");
    } else {
        a->layout = 0;
        snprintf(a->label, sizeof(a->label), "Unknown build layout (%d/%d sites match the verified RVA)", a->sites_at_rva, a->sites_total);
    }
    a->ok = true;
    return true;
}
