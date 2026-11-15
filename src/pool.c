/*
 * pool.c - the three memory banks (stack allocators): PERM (textures and
 * data kept for the whole run), WAVE (sounds and per-level data) and HEAP
 * (spawn definitions). Allocation bumps the top; release rewinds it.
 *
 * Original object: functions 0x495E40..0x49625F, .data 0xA019A8 (bank
 * table); the banks themselves are in .bss. The next object (zsys, the
 * main loop and loading screen) starts at 0x496260.
 */
#include "abh.h"

#define POOL_COUNT  3

typedef struct POOL {
    char name[16];
    int size;                       /* 0x10 */
    char *base;                     /* 0x14 */
    int used;                       /* 0x18 */
    char *top;                      /* 0x1C */
} POOL;

/* The banks. Their ranges cover constants such as 0x2400000 and colours;
   reccmp needs tools/patches/reccmp-reloc-immediates.patch to keep those
   from being read as addresses inside them. */
// GLOBAL: ABH 0xa0a980
char g_permMem[0x2400000];

// GLOBAL: ABH 0x3c71000
char g_heapMem[0x800000];

// GLOBAL: ABH 0x4471020
char g_waveMem[0x1C00000];

// GLOBAL: ABH 0xa019a8
POOL g_pools[POOL_COUNT] = {
    { "PERM", 0x2400000, g_permMem },
    { "WAVE", 0x1C00000, g_waveMem },
    { "HEAP", 0x800000, g_heapMem },
};

// FUNCTION: ABH 0x495e40
int PoolAlign(int n)
{
    n += 31;
    n &= ~31;
    return n;
}

/* Frees everything in the WAVE bank and the textures loaded into it. */
// FUNCTION: ABH 0x495e90
int PoolResetWave(void)
{
    POOL *p;

    p = &g_pools[1];
    p->top = p->base;
    p->used = 0;
    TexFreePool(1);
    GlFreeAll(1);
    return 0;
}

// FUNCTION: ABH 0x495f10
int PoolResetHeap(void)
{
    POOL *p;

    p = &g_pools[2];
    p->top = p->base;
    p->used = 0;
    TexFreePool(2);
    return 0;
}

// FUNCTION: ABH 0x495f80
int PoolResetAll(void)
{
    unsigned int i;
    POOL *p;

    for (i = 0; i < POOL_COUNT; i++) {
        p = &g_pools[i];
        p->top = p->base;
        p->used = 0;
    }
    return 0;
}

// FUNCTION: ABH 0x496000
void *PoolAlloc(int pool, int size)
{
    POOL *p;
    char *mem;

    if (pool < 0 || pool > 2) {
        DebugPrintf("MALLOC TROUBLE");
        return NULL;
    }
    p = &g_pools[pool];
    if (p->used + size > p->size) {
        DebugPrintf("Out of memory in bank %d", pool);
        return NULL;
    }
    mem = p->top;
    p->top += size;
    p->used += size;
    if (p->used < 0 || p->used > 0x2400000)
        return NULL;
    return mem;
}

/* Rewinds a bank to top (an earlier PoolAlloc result); returns the number
   of bytes freed. */
// FUNCTION: ABH 0x496100
int PoolRelease(int pool, void *top)
{
    POOL *p;
    char *to;
    char *from;
    int n;

    if (pool < 0 || pool > 2) {
        DebugPrintf("MALLOC TROUBLE");
        return 0;
    }
    p = &g_pools[pool];
    to = top;
    from = p->top;
    n = from - to;
    p->top = top;
    p->used -= n;
    if (p->used < 0 || p->used > 0x2400000)
        return 0;
    return n;
}

// FUNCTION: ABH 0x4961e0
int PoolUsed(int pool)
{
    POOL *p;

    if (pool < 0 || pool > 2) {
        DebugPrintf("MALLOC TROUBLE");
        return 0;
    }
    p = &g_pools[pool];
    return p->used;
}
