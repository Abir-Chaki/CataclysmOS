#pragma once
#include "pmm.h"

#define VMM_PRESENT 0x1u
#define VMM_WRITE   0x2u

static unsigned int* g_pageDir = 0;

// Grab a frame from the PMM and zero it (a fresh frame holds garbage).
static unsigned int* VmmNewTable() {
    unsigned int frame = PmmAllocFrame();
    if (!frame) return 0;
    unsigned int* t = (unsigned int*)frame;
    for (int i = 0; i < 1024; i++) t[i] = 0;
    return t;
}

static bool VmmInit() {
    g_pageDir = VmmNewTable();
    if (!g_pageDir) return false;

    // Identity-map every frame the PMM knows about: virtual == physical.
    unsigned int pages = PmmTotalFrames();
    for (unsigned int p = 0; p < pages; p++) {
        unsigned int di = p >> 10;                          // which directory entry
        if (!(g_pageDir[di] & VMM_PRESENT)) {
            unsigned int* t = VmmNewTable();
            if (!t) return false;
            g_pageDir[di] = (unsigned int)t | VMM_PRESENT | VMM_WRITE;
        }
        unsigned int* table = (unsigned int*)(g_pageDir[di] & ~0xFFFu);
        table[p & 1023] = (p << 12) | VMM_PRESENT | VMM_WRITE;
    }

    // Point CR3 at the directory, then set the paging bit (31) in CR0.
    __asm__ volatile("mov %0, %%cr3" :: "r"((unsigned int)g_pageDir));
    unsigned int cr0;
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000u;
    __asm__ volatile("mov %0, %%cr0" :: "r"(cr0));
    return true;
}

// Drop the CPU's cached translation for one page (the TLB would otherwise keep the old mapping).
static inline void VmmFlush(unsigned int virt) {
    __asm__ volatile("invlpg (%0)" :: "r"(virt) : "memory");
}

// Make virtual page `virt` point at physical frame `phys`. Both must be 4 KB aligned.
static bool VmmMap(unsigned int virt, unsigned int phys, unsigned int flags) {
    if ((virt | phys) & 0xFFF) return false;
    unsigned int di = virt >> 22;
    unsigned int ti = (virt >> 12) & 1023;

    if (!(g_pageDir[di] & VMM_PRESENT)) {                 // no page table for this 4 MB region yet
        unsigned int* t = VmmNewTable();
        if (!t) return false;
        g_pageDir[di] = (unsigned int)t | VMM_PRESENT | VMM_WRITE;
    }
    unsigned int* table = (unsigned int*)(g_pageDir[di] & ~0xFFFu);
    table[ti] = phys | (flags & 0xFFF) | VMM_PRESENT;
    VmmFlush(virt);
    return true;
}

// Remove the mapping; returns the physical frame it pointed at (0 if nothing was mapped),
// so the caller can hand it back to the PMM.
static unsigned int VmmUnmap(unsigned int virt) {
    unsigned int di = virt >> 22;
    unsigned int ti = (virt >> 12) & 1023;
    if (!(g_pageDir[di] & VMM_PRESENT)) return 0;
    unsigned int* table = (unsigned int*)(g_pageDir[di] & ~0xFFFu);
    if (!(table[ti] & VMM_PRESENT)) return 0;
    unsigned int phys = table[ti] & ~0xFFFu;
    table[ti] = 0;
    VmmFlush(virt);
    return phys;
}