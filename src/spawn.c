/*
 * spawn.c - spawn files (.spn): the per-level list of ACTOR_DEF records,
 * sorted by spawn time, and the actor setup for each spawned type.
 */
#include "abh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Next record to spawn (SpawnRewind, SpawnSkipTo). */
// GLOBAL: ABH 0x66c46a8
ACTOR_DEF *g_spawnNext;

// GLOBAL: ABH 0x670e74c
int g_spawnCount;

/* Blank record: ACTOR.def of actors not spawned from a file. */
// GLOBAL: ABH 0x670e760
ACTOR_DEF g_spawnNone;

// GLOBAL: ABH 0x670ea44
int g_spawnUnk44;

/* Name of the loaded spawn file, for SpawnSave(NULL). */
// GLOBAL: ABH 0x670ea48
char *g_spawnFile;

// GLOBAL: ABH 0x670ea4c
int g_spawnUnk4C;

// GLOBAL: ABH 0x670ea60
ACTOR_DEF g_spawns[2048];

/* Third word of the file header, kept for SpawnSave. */
// GLOBAL: ABH 0x6880a60
int g_spawnHdr2;

// FUNCTION: ABH 0x473470
int SpawnCount(void)
{
    return g_spawnCount;
}

// FUNCTION: ABH 0x4734a0
ACTOR_DEF *SpawnGet(int i)
{
    return &g_spawns[i];
}

/* qsort order: by time, then by order. */
// FUNCTION: ABH 0x4734e0
int __cdecl SpawnCompare(const void *pa, const void *pb)
{
    ACTOR_DEF *a;
    ACTOR_DEF *b;

    a = (ACTOR_DEF *)pa;
    b = (ACTOR_DEF *)pb;
    if (a->time < b->time)
        return -1;
    if (a->time > b->time)
        return 1;
    if (a->order < b->order)
        return -1;
    if (a->order > b->order)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x4735a0
void SpawnSort(void)
{
    qsort(g_spawns, g_spawnCount, sizeof(ACTOR_DEF), SpawnCompare);
}

/* Looks up the names stored in each record. */
// FUNCTION: ABH 0x473600
void SpawnResolve(void)
{
    ACTOR_DEF *s;
    int i;

    for (i = 0; i < g_spawnCount; i++) {
        s = &g_spawns[i];
        s->skip = SettingGetF(0x30) * 60.0f;
        s->lockdownId = LockdownFind(s->lockdown);
        s->pathData = SceneGetDataB(s->path);
    }
}

// FUNCTION: ABH 0x4736d0
void SpawnLoad(char *name)
{
    FILE *fp;
    int hdr[8];

    g_spawnFile = name;
    fp = DataOpen(name, "rb");
    if (fp == NULL) {
        DebugPrintf("No spawnfile found: %s", name);
        g_spawnCount = 0;
    } else {
        fread(hdr, sizeof(hdr), 1, fp);
        g_spawnCount = hdr[0];
        g_spawnHdr2 = hdr[2];
        fread(g_spawns, sizeof(ACTOR_DEF), g_spawnCount, fp);
        fclose(fp);
        SpawnSort();
        SpawnResolve();
    }
}

/* Writes the records back (editor), plus a copy in the temp folder. */
// FUNCTION: ABH 0x4737d0
void SpawnSave(char *name)
{
    FILE *fp;
    int hdr[8];

    if (name == NULL)
        name = g_spawnFile;
    if (name == NULL)
        return;
    fp = DataOpen(name, "wb");
    if (fp == NULL) {
        DebugPrintf("Error opening spawnfile for writing: %s", name);
        return;
    }
    hdr[0] = g_spawnCount;
    hdr[1] = 0x100;
    hdr[2] = g_spawnHdr2;
    fwrite(hdr, sizeof(hdr), 1, fp);
    fwrite(g_spawns, sizeof(ACTOR_DEF), g_spawnCount, fp);
    fclose(fp);
    name = MakeTempFileName("spawn");
    fp = fopen(name, "wb");
    if (fp) {
        fwrite(hdr, sizeof(hdr), 1, fp);
        fwrite(g_spawns, sizeof(ACTOR_DEF), g_spawnCount, fp);
        fclose(fp);
    }
    SoundPlay3D(0x1B, -1, 0, 1.0f, 1.0f, g_listenerPos);
    ConsolePrint("SPAWNFILE SAVED");
}

// FUNCTION: ABH 0x4739a0
void SpawnRewind(void)
{
    g_spawnNext = g_spawns;
}

// FUNCTION: ABH 0x4739e0
void SpawnReset(void)
{
    g_spawnUnk4C = -1;
    g_spawnUnk44 = 0;
    memset(&g_spawnNone, 0, sizeof(ACTOR_DEF));
    g_spawnNone.unk054 = 999999.0f;
}

/* level is one of the level-select bits. */
// FUNCTION: ABH 0x473a60
void SpawnGameStart(int level)
{
    g_spawnCount = 0;
    switch (level) {
    case 1:
        SpawnLoad("c01.spn");
        break;
    case 2:
        SpawnLoad("c02.spn");
        break;
    case 4:
        SpawnLoad("c03.spn");
        break;
    case 8:
        SpawnLoad("c04.spn");
        break;
    case 16:
        SpawnLoad("c05.spn");
        break;
    default:
        DebugPrintf("Unknown level in spawn_gamestart");
        break;
    }
    SpawnRewind();
}

/* Appends a record (editor). */
// FUNCTION: ABH 0x473b70
ACTOR_DEF *SpawnNew(void)
{
    ACTOR_DEF *s;

    s = &g_spawns[g_spawnCount];
    g_spawnCount++;
    return s;
}

/* Spawns an actor of the given type from a copy of def, attached to
 * parent (queen guards and the like). */
// FUNCTION: ABH 0x473bd0
ACTOR *SpawnChild(ACTOR *parent, int type, ACTOR_DEF *def)
{
    ACTOR_DEF *d;
    ACTOR *a;

    d = PoolAlloc((void *)2, sizeof(ACTOR_DEF));
    memcpy(d, def, sizeof(ACTOR_DEF));
    d->actorFlags = parent->unk00C & 0x1000000;
    strcpy(d->name, "CHILD");
    d->type = type;
    d->ai.unk00 = 0;
    a = SpawnActor(d);
    if (a) {
        a->scale[0] = parent->scale[0];
        a->scale[1] = parent->scale[1];
        a->scale[2] = parent->scale[2];
        a->parent = parent;
    }
    return a;
}

/* Moves g_spawnNext past the records due before time. */
// FUNCTION: ABH 0x476c80
void SpawnSkipTo(float time)
{
    while (time > g_spawnNext->time)
        g_spawnNext++;
}

/* Nonzero if def is not spawned with this many players. */
// FUNCTION: ABH 0x476ce0
int SpawnSkip(ACTOR_DEF *def, int players)
{
    if (def->maxPlayers == 0)
        return 0;
    if (def->maxPlayers > 9 && players != 0)
        return 1;
    if (players > def->maxPlayers)
        return 1;
    if (g_activePlayers == 1) {
        if (def->skip < 0)
            return 0;
        def->skip--;
        return 1;
    }
    return 0;
}
