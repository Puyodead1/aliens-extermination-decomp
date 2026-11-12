/*
 * scene.c - scene files: a 0x20-byte header, then named records of two
 * kinds, each followed by its data (32-byte items, then 24-byte items).
 * Records of type 1 are areas, which can be drawn for debugging and listed
 * over the debug link (pug.c).
 */
#include "abh.h"
#include <string.h>

// GLOBAL: ABH 0x6880b20
void *g_sceneData[2560];

// GLOBAL: ABH 0x688db40
SCENE_REC g_sceneRecs[2560];

// GLOBAL: ABH 0x68bfb40
int g_sceneCount;

// FUNCTION: ABH 0x46b700
int SceneReadA(FILE *fp, int n)
{
    int i;
    SCENE_REC *rec;
    int size;

    for (i = 0; i < n; i++) {
        rec = &g_sceneRecs[g_sceneCount];
        fread(rec, 1, sizeof(SCENE_REC), fp);
        size = rec->count * 32;
        g_sceneData[g_sceneCount] = PoolAlloc((void *)1, size);
        fread(g_sceneData[g_sceneCount], 1, size, fp);
        g_sceneCount++;
    }
    return 0;
}

// FUNCTION: ABH 0x46b800
int SceneReadB(FILE *fp, int n)
{
    int i;
    SCENE_REC *rec;
    int size;

    for (i = 0; i < n; i++) {
        rec = &g_sceneRecs[g_sceneCount];
        fread(rec, 1, sizeof(SCENE_REC), fp);
        size = rec->count * 24;
        g_sceneData[g_sceneCount] = PoolAlloc((void *)1, size);
        fread(g_sceneData[g_sceneCount], 1, size, fp);
        g_sceneCount++;
    }
    return 0;
}

// FUNCTION: ABH 0x46b900
SCENE_REC *SceneFindId(int id)
{
    int i;
    SCENE_REC *rec;

    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (rec->id == id)
            return rec;
    }
    return 0;
}

// FUNCTION: ABH 0x46b980
int SceneLoad(char *name)
{
    FILE *fp;
    int hdr[8];

    g_sceneCount = 0;
    fp = DataOpen(name, "rb");
    if (!fp) {
        DebugPrintf("ERROR: Could not open scenefile %s", name);
        return -1;
    }
    fread(hdr, 1, sizeof(hdr), fp);
    SceneReadA(fp, hdr[1]);
    SceneReadB(fp, hdr[2]);
    fclose(fp);
    return 0;
}

// FUNCTION: ABH 0x46ba50
void *SceneGetDataA(char *name)
{
    int i;
    SCENE_REC *rec;

    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (!strcmp(rec->name, name))
            return g_sceneData[i];
    }
    return 0;
}

// FUNCTION: ABH 0x46baf0
int SceneGetCountA(char *name)
{
    int i;
    SCENE_REC *rec;

    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (!strcmp(rec->name, name))
            return rec->count;
    }
    return 0;
}

// FUNCTION: ABH 0x46bb90
void *SceneGetDataB(char *name)
{
    int i;
    SCENE_REC *rec;

    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (!strcmp(rec->name, name))
            return g_sceneData[i];
    }
    return 0;
}

// FUNCTION: ABH 0x46bc30
int SceneGetCountB(char *name)
{
    int i;
    SCENE_REC *rec;

    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (!strcmp(rec->name, name))
            return rec->count;
    }
    return 0;
}

// FUNCTION: ABH 0x46bcd0
int SceneGetUnk4C(char *name)
{
    int i;
    SCENE_REC *rec;

    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (!strcmp(rec->name, name))
            return rec->unk4C;
    }
    return 0;
}

// FUNCTION: ABH 0x46bd70
int SceneFindArea(char *name)
{
    int i;
    SCENE_REC *rec;

    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (rec->type == 1 && !strcmp(rec->name, name))
            return i;
    }
    return -1;
}

/* Counts the areas and returns the first one in *first. */
// FUNCTION: ABH 0x46be20
int SceneListAreas(SCENE_REC **first)
{
    int i;
    int n;
    SCENE_REC *rec;

    *first = 0;
    n = 0;
    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (rec->type == 1) {
            if (*first == 0)
                *first = rec;
            n++;
        }
    }
    return n;
}

// FUNCTION: ABH 0x46bed0
void SceneDrawAreas(void)
{
    int i;
    SCENE_REC *rec;

    GlLoadMatrix(g_viewMatrix);
    for (i = 0; i < g_sceneCount; i++) {
        rec = &g_sceneRecs[i];
        if (rec->type == 1)
            Unk42F430(rec, g_unk520E68);
    }
}
