#pragma once

#define PMM_FRAME_SIZE  4096u
#define PMM_LOW_LIMIT   0x200000u   // everything below 2 MB stays reserved

extern "C" char _kernel_end[];

struct E820Entry {
    unsigned int baseLo, baseHi;
    unsigned int lengthLo, lengthHi;
    unsigned int type;
    unsigned int flags;
};

static unsigned int* g_pmmBitmap = 0;
static unsigned int  g_pmmFrames = 0;   // frames the bitmap covers
static unsigned int  g_pmmFree   = 0;   // frames currently free

static inline void PmmSet(unsigned int f)   { g_pmmBitmap[f >> 5] |=  (1u << (f & 31)); }
static inline void PmmClear(unsigned int f) { g_pmmBitmap[f >> 5] &= ~(1u << (f & 31)); }
static inline bool PmmTest(unsigned int f)  { return (g_pmmBitmap[f >> 5] & (1u << (f & 31))) != 0; }

// End of a region, clamped to 4 GB (we are 32-bit).
static inline unsigned int PmmRegionEnd(const E820Entry& e) {
    if (e.lengthHi != 0) return 0xFFFFFFFFu;
    unsigned int end = e.baseLo + e.lengthLo;
    return (end < e.baseLo) ? 0xFFFFFFFFu : end;
}

static bool PmmInit() {
    const unsigned char* raw = (const unsigned char*)0x500;
    unsigned int count = *(const unsigned int*)raw;
    const E820Entry* map = (const E820Entry*)(raw + 4);
    if (count == 0) return false;
    if (count > 64) count = 64;

    // Pass 1: highest usable address below 4 GB decides how big the bitmap is.
    unsigned int top = 0;
    for (unsigned int i = 0; i < count; i++) {
        if (map[i].type != 1 || map[i].baseHi != 0) continue;
        unsigned int end = PmmRegionEnd(map[i]);
        if (end > top) top = end;
    }
    if (top == 0) return false;

    g_pmmFrames = top >> 12;
    unsigned int words = (g_pmmFrames + 31) >> 5;

    // Bitmap goes right after the kernel (page-aligned); it must stay inside the reserved low area.
    g_pmmBitmap = (unsigned int*)(((unsigned int)_kernel_end + 0xFFF) & ~0xFFFu);
    if ((unsigned int)g_pmmBitmap + words * 4 > PMM_LOW_LIMIT - 0x10000) return false;

    // Pass 2: everything used...
    for (unsigned int w = 0; w < words; w++) g_pmmBitmap[w] = 0xFFFFFFFFu;
    g_pmmFree = 0;

    // ...then free only whole frames inside usable regions.
    for (unsigned int i = 0; i < count; i++) {
        if (map[i].type != 1 || map[i].baseHi != 0) continue;
        if (map[i].baseLo > 0xFFFFF000u) continue;
        unsigned int start = (map[i].baseLo + 0xFFF) & ~0xFFFu;   // round start up
        unsigned int end   = PmmRegionEnd(map[i]) & ~0xFFFu;      // round end down
        for (unsigned int a = start; a < end; a += PMM_FRAME_SIZE) {
            unsigned int f = a >> 12;
            if (f < g_pmmFrames && PmmTest(f)) { PmmClear(f); g_pmmFree++; }
        }
    }

    // Pass 3: re-reserve the low 2 MB.
    for (unsigned int f = 0; f < (PMM_LOW_LIMIT >> 12) && f < g_pmmFrames; f++) {
        if (!PmmTest(f)) { PmmSet(f); g_pmmFree--; }
    }
    return true;
}

// Returns the physical address of a free frame, or 0 if memory is exhausted.
static unsigned int PmmAllocFrame() {
    unsigned int words = (g_pmmFrames + 31) >> 5;
    for (unsigned int w = 0; w < words; w++) {
        if (g_pmmBitmap[w] == 0xFFFFFFFFu) continue;        // whole word used, skip
        for (unsigned int b = 0; b < 32; b++) {
            if (!(g_pmmBitmap[w] & (1u << b))) {
                unsigned int f = (w << 5) | b;
                PmmSet(f);
                g_pmmFree--;
                return f << 12;
            }
        }
    }
    return 0;
}

static inline void PmmFreeFrame(unsigned int addr) {
    unsigned int f = addr >> 12;
    if ((addr & 0xFFF) || f >= g_pmmFrames) return;
    if (f < (PMM_LOW_LIMIT >> 12)) return;   // never hand back reserved low memory
    if (!PmmTest(f)) return;                 // double free
    PmmClear(f);
    g_pmmFree++;
}

static inline unsigned int PmmFreeFrames()  { return g_pmmFree; }
static inline unsigned int PmmTotalFrames() { return g_pmmFrames; }