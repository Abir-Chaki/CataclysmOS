#pragma once
#include "vmm.h"

#define HEAP_START 0x40000000u
#define HEAP_MAX   0x44000000u      // 64 MB ceiling for now

struct HeapBlock {
    unsigned int size;              // payload bytes (not counting this header)
    unsigned int free;              // 1 = free, 0 = in use
};

static unsigned int g_heapEnd = HEAP_START;   // first unmapped byte after the heap

// Map `bytes` more of heap (rounded up to whole pages). Returns false if out of memory or past HEAP_MAX.
static bool HeapGrow(unsigned int bytes) {
    bytes = (bytes + 0xFFF) & ~0xFFFu;
    if (g_heapEnd + bytes > HEAP_MAX) return false;
    for (unsigned int off = 0; off < bytes; off += 0x1000) {
        unsigned int frame = PmmAllocFrame();
        if (!frame || !VmmMap(g_heapEnd + off, frame, VMM_WRITE)) return false;
    }
    // One block header covers the new space; it will be merged with a free tail below.
    HeapBlock* b = (HeapBlock*)g_heapEnd;
    b->size = bytes - sizeof(HeapBlock);
    b->free = 1;
    g_heapEnd += bytes;
    return true;
}

static void HeapMerge() {
    HeapBlock* b = (HeapBlock*)HEAP_START;
    while ((unsigned int)b < g_heapEnd) {
        HeapBlock* next = (HeapBlock*)((unsigned char*)b + sizeof(HeapBlock) + b->size);
        if ((unsigned int)next < g_heapEnd && b->free && next->free)
            b->size += sizeof(HeapBlock) + next->size;     // swallow neighbor, re-check same b
        else
            b = next;
    }
}

static bool HeapInit() { return HeapGrow(0x1000); }
static unsigned int HeapUsedBytes() {
    unsigned int used = 0;
    HeapBlock* b = (HeapBlock*)HEAP_START;
    while ((unsigned int)b < g_heapEnd) {
        if (!b->free) used += b->size;
        b = (HeapBlock*)((unsigned char*)b + sizeof(HeapBlock) + b->size);
    }
    return used;
}

static void* kmalloc(unsigned int size) {
    if (size == 0) return 0;
    size = (size + 7) & ~7u;                                // 8-byte alignment

    for (int attempt = 0; attempt < 2; attempt++) {
        HeapBlock* b = (HeapBlock*)HEAP_START;
        while ((unsigned int)b < g_heapEnd) {
            if (b->free && b->size >= size) {
                // Split if the leftover can hold a header plus a minimal payload.
                if (b->size >= size + sizeof(HeapBlock) + 8) {
                    HeapBlock* rest = (HeapBlock*)((unsigned char*)b + sizeof(HeapBlock) + size);
                    rest->size = b->size - size - sizeof(HeapBlock);
                    rest->free = 1;
                    b->size = size;
                }
                b->free = 0;
                return (unsigned char*)b + sizeof(HeapBlock);
            }
            b = (HeapBlock*)((unsigned char*)b + sizeof(HeapBlock) + b->size);
        }
        // Nothing fit: grow once (enough for header + request) and merge into the free tail.
        if (attempt == 0) {
            if (!HeapGrow(size + sizeof(HeapBlock))) return 0;
            HeapMerge();
        }
    }
    return 0;
}

static void kfree(void* ptr) {
    if (!ptr) return;
    HeapBlock* b = (HeapBlock*)((unsigned char*)ptr - sizeof(HeapBlock));
    b->free = 1;
    HeapMerge();
}

// ---- C++ operators on top of kmalloc/kfree ----
typedef __SIZE_TYPE__ size_t;

void* operator new(size_t size)    { return kmalloc(size); }
void* operator new[](size_t size)  { return kmalloc(size); }
void operator delete(void* p)      { kfree(p); }
void operator delete[](void* p)    { kfree(p); }
void operator delete(void* p, size_t)   { kfree(p); }   // sized forms, which newer compilers may call
void operator delete[](void* p, size_t) { kfree(p); }

// Placement new: construct an object at an address you already have.
inline void* operator new(size_t, void* where) { return where; }