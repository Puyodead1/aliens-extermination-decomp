/*
 * light.c - dynamic lights. Each level loads its lights from .lgt files
 * (LightLevelStart); LightUpdate switches them on and off as the camera
 * moves along its path, and actors, pickups and shots add lights of their
 * own for a frame with LightAdd. Every frame LightFrame adds the camera
 * light, drops the lights that are off screen and LightSelect / LightSort
 * pick the three strongest for the shaders (g_lights). The debug light
 * editor (debug flag 13) moves and recolours the selected light with the
 * mouse and saves the level's lights back to their file.
 *
 * Original object boundaries: functions 0x443DB0..0x446CEF, .rdata
 * 0x512024..0x51246F (strings and 1800.0f); bss 0x6911028 and 0x691936C..0x6942380 (the 0x8340
 * bytes between them are unreferenced).
 */
#include "abh.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* .lgt file header; the records follow. */
typedef struct LIGHTHDR {
    int count;
    int version;                    /* 0x100 */
    int nextId;
    char unk0C[0x20 - 0x0C];
} LIGHTHDR;

/* Next level light to come on (LightUpdate). */
// GLOBAL: ABH 0x6911028
LIGHT *g_lightNext;

// GLOBAL: ABH 0x691936c
int g_lightNextId;

// GLOBAL: ABH 0x6919370
int g_levelLightCount;

/* Last file loaded; LightSave writes it back. */
// GLOBAL: ABH 0x6919374
char *g_lightFile;

/* The level's lights, sorted by start frame. */
// GLOBAL: ABH 0x6919380
LIGHT g_levelLights[0x400];

/* Level 16: four red lights running along the camera path. */
// FUNCTION: ABH 0x443db0
void LightAddChase(void)
{
    int i;
    LIGHT *l;
    int n;
    int count;

    n = 0;
    count = 4;
    for (i = 0; i < count; i++) {
        l = LightNew();
        memset(l, 0, sizeof(LIGHT));
        l->id = LightNextId();
        strcpy(l->name, "CHASE");
        l->start = 0;
        l->flags = 0;
        l->flags |= LIGHT_POINT;
        l->flags |= LIGHT_PATH;
        l->unk84 = 0;
        n++;
        l->end = 2200.0f;
        l->lockTime = 0;
        l->pos.x = 0;
        l->pos.y = 0;
        l->pos.z = 0;
        l->color.x = 1.0f;
        l->color.y = 0;
        l->color.z = 0;
        l->range = 17.0f;
        l->keyStart = 1900 / count * i + 100;
        l->keyEnd = 1900 / count * (i + 1) + 100;
        l->keyStep = 10;
        l->key = l->keyStart;
        LightAdd(l);
    }
}

// FUNCTION: ABH 0x443fb0
void LightInit(void)
{
    g_lightList = malloc(0x80 * sizeof(LIGHT));
    g_dynLights = malloc(0x80 * sizeof(LIGHT));
    g_visLights = malloc(0x80 * sizeof(LIGHT));
}

/* Orders light pointers by weight; unused. */
// FUNCTION: ABH 0x444030
int LightCmpRef(const void *a, const void *b)
{
    LIGHT **la = (LIGHT **)a;
    LIGHT **lb = (LIGHT **)b;

    if ((*la)->weight < (*lb)->weight)
        return -1;
    if ((*la)->weight > (*lb)->weight)
        return 1;
    return 0;
}

/* Weighs the visible lights as seen from pos and puts the three strongest
 * in g_lights. */
// FUNCTION: ABH 0x4440d0
void LightSelect(VEC3 *pos, float s)
{
    LIGHT *l;
    int i;
    float d;
    int n;
    float k;
    VEC3 cam;
    VEC3 eye;

    if (g_visLightCount > 3)
        n = 3;
    else
        n = g_visLightCount;
    CamGetPos(&cam);
    g_lights[0] = 0;
    g_lights[1] = 0;
    g_lights[2] = 0;
    for (i = 0; i < g_visLightCount; i++) {
        l = &g_visLights[i];
        if (l->flags & LIGHT_SUN) {
            l->weight = 1000.0f;
            l->dir.x = l->pos.x;
            l->dir.y = l->pos.y;
            l->dir.z = l->pos.z;
        } else {
            if ((d = VecDist(&l->pos, pos)) < 1.0f)
                l->weight = l->range * l->range;
            else
                l->weight = l->range * l->range / (d * d);
            l->dir.x = l->pos.x - pos->x;
            l->dir.y = l->pos.y - pos->y;
            l->dir.z = l->pos.z - pos->z;
            MatRotate(&l->dir, g_viewMatrix, &l->dir);
            if ((d = VecNormalize(&l->dir.x)) == 0.0f)
                CamGetDir(&l->dir);
        }
        k = l->weight;
        if (k > 1.0f)
            k = 1.0f;
        l->lit.x = k * l->color.x;
        l->lit.y = k * l->color.y;
        l->lit.z = k * l->color.z;
        MatTransform(pos, g_viewMatrix, &eye);
        l->half.x = -eye.x + l->dir.x;
        l->half.y = -eye.y + l->dir.y;
        l->half.z = -eye.z + l->dir.z;
        if ((d = VecNormalize(&l->half.x)) == 0.0f)
            CamGetDir(&l->half);
        if (g_lights[0] == 0 || l->weight > g_lights[0]->weight) {
            g_lights[2] = g_lights[1];
            g_lights[1] = g_lights[0];
            g_lights[0] = l;
        } else if (g_lights[1] == 0 || l->weight > g_lights[1]->weight) {
            g_lights[2] = g_lights[1];
            g_lights[1] = l;
        } else if (g_lights[2] == 0 || l->weight > g_lights[2]->weight) {
            g_lights[2] = l;
        }
    }
}

/* Matrix projecting onto plane from the point light. */
// FUNCTION: ABH 0x4444b0
void ShadowMatrix(float *m, float *plane, float *light)
{
    float dot;
    float w;

    w = 1.0f;
    dot = plane[0] * light[0] + plane[1] * light[1] + plane[2] * light[2] + w * plane[3];
    m[0] = dot - light[0] * plane[0];
    m[1] = 0.0f - light[1] * plane[0];
    m[2] = 0.0f - light[2] * plane[0];
    m[3] = 0.0f - w * plane[0];
    m[4] = 0.0f - light[0] * plane[1];
    m[5] = dot - light[1] * plane[1];
    m[6] = 0.0f - light[2] * plane[1];
    m[7] = 0.0f - w * plane[1];
    m[8] = 0.0f - light[0] * plane[2];
    m[9] = 0.0f - light[1] * plane[2];
    m[10] = dot - light[2] * plane[2];
    m[11] = 0.0f - w * plane[2];
    m[12] = 0.0f - light[0] * plane[3];
    m[13] = 0.0f - light[1] * plane[3];
    m[14] = 0.0f - light[2] * plane[3];
    m[15] = dot - w * plane[3];
}

/* Plane through p with normal n. */
// FUNCTION: ABH 0x4446f0
void PlaneFromPoint(float *plane, float *p, float *n)
{
    plane[0] = n[0];
    plane[1] = n[1];
    plane[2] = n[2];
    plane[3] = -VecDot(p, n);
}

/* Shadow matrix for an actor at pos standing on the ground at height
 * ground; the shadow is cast from just above the camera, light only has to
 * be set. */
// FUNCTION: ABH 0x444780
int LightShadowMatrix(VEC3 *pos, LIGHT *light, float *m, float ground)
{
    float plane[4];
    VEC3 p;
    VEC3 v;

    if (!light)
        return 0;
    CamGetDir(&v);
    v.x += pos->x;
    v.y += pos->y;
    v.z += pos->z;
    v.y += 10.0f;
    p.x = pos->x;
    p.y = ground + 0.05f;
    p.z = pos->z;
    PlaneFromPoint(plane, &p.x, g_axisY);
    ShadowMatrix(m, plane, &v.x);
    return 1;
}

/* Switches level lights on as the camera moves from prev to frame and
 * drops the active lights whose end has passed. */
// FUNCTION: ABH 0x444870
void LightUpdate(float prev, float frame)
{
    int i;
    int n;
    LIGHT *src;
    LIGHT *dst;

    while (prev - 60.0f > g_lightNext->start)
        g_lightNext++;
    while (frame >= g_lightNext->start && (float)LockdownTimer() >= g_lightNext->lockTime
           && g_lightNext < &g_levelLights[g_levelLightCount]) {
        if (frame < g_lightNext->end)
            LightAdd(g_lightNext);
        g_lightNext++;
    }
    n = g_lightCount;
    src = g_lightList;
    dst = src;
    for (i = 0; i < n; i++) {
        if (frame > src->end) {
            src++;
            g_lightCount--;
        } else {
            if (dst != src)
                memcpy(dst, src, sizeof(LIGHT));
            dst++;
            src++;
        }
    }
}

// FUNCTION: ABH 0x444a30
void LightAdd(LIGHT *l)
{
    if (g_lightCount >= 0x80) {
        DebugPrintf("Light overflow, ignoring...");
    } else {
        memcpy(&g_lightList[g_lightCount], l, sizeof(LIGHT));
        g_lightList[g_lightCount].age = 0;
        g_lightList[g_lightCount].src = l;
        g_lightCount++;
    }
}

/* Nonzero when l cannot light anything on screen. */
// FUNCTION: ABH 0x444b20
int LightCulled(LIGHT *l)
{
    VEC3 v;
    float s;
    float x;
    float y;
    float r;

    if (l->flags & LIGHT_SUN)
        return 0;
    if (l->flags & LIGHT_CAMERA)
        return 0;
    if ((l->flags & LIGHT_PATH) && l->range < 0.5f)
        return 1;
    if ((l->flags & LIGHT_BLINK) && l->age % (l->blink * 2) >= l->blink)
        return 1;
    MatTransform(&l->pos, g_unk716363C, &v);
    r = l->range * 2.0f;
    if (v.z + r < 0.0f)
        return 1;
    if (v.z - r > g_frustFar)
        return 1;
    s = FAbs(1.0f / v.z);
    x = v.x * s;
    r = r * s;
    if (x + r < -1.0f)
        return 1;
    if (x - r > 1.0f)
        return 1;
    if ((y = v.y * s) + r < -1.0f)
        return 1;
    if (y - r > 1.0f)
        return 1;
    return 0;
}

/* Once a frame: the camera light, actor lights, ageing and moving the
 * active lights, then the visible and dynamic lists. */
// FUNCTION: ABH 0x444d40
void LightFrame(void)
{
    LIGHT cam;
    int i;
    GUN *g1;
    GUN *g2;
    ACTOR *a;
    LIGHT *l;
    CAMKEY *k;
    LIGHT *v;

    if (g_gameFlags == 1 || g_gameFlags == 0x8000) {
        g1 = &g_players[0].guns[0];
        g2 = &g_players[1].guns[0];
        memset(&cam, 0, sizeof(cam));
        CamGetPos(&cam.pos);
        cam.flags = LIGHT_POINT;
        cam.end = -1.0f;
        if ((g1->unk04 & 1) || (g2->unk04 & 1)) {
            cam.color.x = 0.8f;
            cam.color.y = 0.7f;
            cam.color.z = 0.6f;
            cam.range = 8.0f;
        } else {
            cam.color.x = 0.8f;
            cam.color.y = 0.7f;
            cam.color.z = 0.6f;
            cam.range = 3.0f;
        }
        if (!(g_debugFlags & 0x1000000)) {
            strcpy(cam.name, "CAMERA");
            cam.flags |= LIGHT_CAMERA;
            switch (g_gameMode) {
            case 1:
                cam.range *= SettingGetF(SET_L1_CAMERA_LIGHT);
                break;
            case 2:
                cam.range *= SettingGetF(SET_L2_CAMERA_LIGHT);
                break;
            case 4:
                cam.range *= SettingGetF(SET_L3_CAMERA_LIGHT);
                break;
            case 8:
                cam.range *= SettingGetF(SET_L4_CAMERA_LIGHT);
                break;
            }
            LightAdd(&cam);
        }
    }
    a = ActorFirst();
    while (a) {
        if (a->onEffect)
            a->onEffect(a);
        a = ActorNext(a);
    }
    BlastLights();
    FlameLights();
    for (i = 0; i < g_lightCount; i++) {
        l = &g_lightList[i];
        l->age += g_unk7162420;
        if ((l->flags & LIGHT_TIMED) && l->age > l->life)
            l->end = -1.0f;
        if (l->flags & LIGHT_PATH) {
            k = CamKey(l->key);
            l->pos.x = k->pos.x;
            l->pos.y = k->pos.y + 5.0f;
            l->pos.z = k->pos.z;
            l->range = 20.0f;
            l->key += l->keyStep;
            if (l->key > l->keyEnd)
                l->key = l->keyStart;
        }
    }
    g_dynLightCount = 0;
    g_visLightCount = 0;
    for (i = 0; i < g_lightCount; i++) {
        v = &g_lightList[i];
        if (!LightCulled(v)) {
            memcpy(&g_visLights[g_visLightCount], v, sizeof(LIGHT));
            g_visLightCount++;
            if (!(v->flags & LIGHT_STATIC)) {
                memcpy(&g_dynLights[g_dynLightCount], v, sizeof(LIGHT));
                g_dynLightCount++;
            }
        }
    }
}

// FUNCTION: ABH 0x4452d0
int __cdecl LightCmpStart(const void *a, const void *b)
{
    LIGHT *la = (LIGHT *)a;
    LIGHT *lb = (LIGHT *)b;

    if (la->start < lb->start)
        return -1;
    if (la->start > lb->start)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x445350
void LightSortLevel(void)
{
    qsort(g_levelLights, g_levelLightCount, sizeof(LIGHT), LightCmpStart);
}

/* Appends the lights of a .lgt file to the level's. */
// FUNCTION: ABH 0x4453b0
void LightLoad(char *name)
{
    FILE *fp;
    LIGHTHDR hdr;

    g_lightFile = name;
    fp = DataOpen(name, "rb");
    if (!fp) {
        DebugPrintf("No lightfile found: %s", name);
        g_levelLightCount = 0;
        return;
    }
    fread(&hdr, sizeof(hdr), 1, fp);
    if (g_levelLightCount + hdr.count >= 0x400) {
        DebugPrintf("Too many lights loaded: %s", name);
        fclose(fp);
        return;
    }
    fread(&g_levelLights[g_levelLightCount], sizeof(LIGHT), hdr.count, fp);
    fclose(fp);
    g_levelLightCount += hdr.count;
    g_lightNextId += hdr.nextId;
}

/* Writes the level's lights to name (default: the last file loaded) and a
 * backup copy to a temporary file. */
// FUNCTION: ABH 0x4454f0
void LightSave(char *name)
{
    FILE *fp;
    LIGHTHDR hdr;

    if (!name)
        name = g_lightFile;
    if (!name)
        return;
    fp = DataOpen(name, "wb");
    if (!fp) {
        DebugPrintf("Error opening lightfile for writing: %s", name);
        return;
    }
    hdr.count = g_levelLightCount;
    hdr.version = 0x100;
    hdr.nextId = g_lightNextId;
    fwrite(&hdr, sizeof(hdr), 1, fp);
    fwrite(g_levelLights, sizeof(LIGHT), g_levelLightCount, fp);
    fclose(fp);
    name = MakeTempFileName("light");
    fp = fopen(name, "wb");
    if (fp) {
        fwrite(&hdr, sizeof(hdr), 1, fp);
        fwrite(g_levelLights, sizeof(LIGHT), g_levelLightCount, fp);
        fclose(fp);
    }
    ConsolePrint("LIGHTFILE SAVED");
}

/* Gives each level light the camera frames between which the camera is
 * within its range (plus 40), doubles the range and applies the dynamic
 * lighting setting. */
// FUNCTION: ABH 0x445680
void LightPlaceLevel(void)
{
    LIGHT *l;
    int n;
    int i;
    int j;
    CAMKEY *k;

    n = CamGetEnd();
    for (i = 0; i < g_levelLightCount; i++) {
        l = &g_levelLights[i];
        l->start = 0;
        l->end = 0;
        l->flags |= LIGHT_STATIC;
        for (j = 0; j < n; j++) {
            k = CamKey(j);
            if (VecDist(&k->pos, &l->pos) < l->range + 40.0f) {
                l->start = j;
                break;
            }
        }
        for (; j < n; j++) {
            k = CamKey(j);
            if (VecDist(&k->pos, &l->pos) < l->range + 40.0f)
                l->end = j;
        }
        l->range *= 2.0f;
        switch (g_gameMode) {
        case 1:
            l->range *= SettingGetF(SET_L1_DYNAMIC_LIGHT);
            break;
        case 2:
            l->range *= SettingGetF(SET_L2_DYNAMIC_LIGHT);
            break;
        case 4:
            l->range *= SettingGetF(SET_L3_DYNAMIC_LIGHT);
            break;
        case 8:
            l->range *= SettingGetF(SET_L4_DYNAMIC_LIGHT);
            break;
        }
    }
}

// FUNCTION: ABH 0x4458e0
void LightReset(void)
{
    g_lightCount = 0;
    g_lightNext = g_levelLights;
}

/* Level 1: two blue sun lights, the first one on at once. */
// FUNCTION: ABH 0x445930
void LightAddKarl(void)
{
    VEC3 ang;
    LIGHT *l;
    float m[16];

    l = LightNew();
    memset(l, 0, sizeof(LIGHT));
    l->id = LightNextId();
    strcpy(l->name, "KARL");
    l->start = 0;
    l->end = 400.0f;
    l->lockTime = 0;
    l->flags = 0;
    l->flags |= LIGHT_SUN;
    ang.x = -1.5707964f;
    ang.y = 0;
    ang.z = -0.13718288f;
    MatrixFromEuler(m, &ang);
    l->pos.x = m[8];
    l->pos.y = m[9];
    l->pos.z = m[10];
    l->color.x = 0.354f;
    l->color.y = 0.421f;
    l->color.z = 0.967f;
    l->age = 0;
    l->range = -1.0f;
    l->flags |= LIGHT_STATIC;
    LightAdd(l);

    l = LightNew();
    l->id = LightNextId();
    strcpy(l->name, "KARL");
    l->start = 10400.0f;
    l->end = 15000.0f;
    l->lockTime = 0;
    l->flags = 0;
    l->flags |= LIGHT_SUN;
    ang.x = -1.5707964f;
    ang.y = 0;
    ang.z = -0.13718288f;
    MatrixFromEuler(m, &ang);
    l->pos.x = m[8];
    l->pos.y = m[9];
    l->pos.z = m[10];
    l->color.x = 0.354f;
    l->color.y = 0.421f;
    l->color.z = 0.967f;
    l->age = 0;
    l->range = -1.0f;
    l->flags |= LIGHT_STATIC;
}

/* Loads the lights and sets the clear colour and fog of a level (1, 2, 4,
 * 8 or 16). */
// FUNCTION: ABH 0x445bc0
void LightLevelStart(int level)
{
    g_levelLightCount = 0;
    g_lightNextId = 0;
    switch (level) {
    case 1:
        ZgSetClearColor(0xB57750);
        ZgSetFogStart(0.22f);
        ZgSetFogEnd(1.0f);
        LightLoad("C01Entrance_Charlight.lgt");
        LightLoad("C0104Storeroom_Charlight.lgt");
        LightLoad("C01meatlocker_Charlight.lgt");
        LightLoad("C01kitchen_Charlight.lgt");
        LightLoad("C0107Vent_Charlight.lgt");
        LightLoad("C01gally08_Charlight.lgt");
        LightLoad("C01_hallway01_lightgroup.lgt");
        LightLoad("C01_Hall02_charlite.lgt");
        LightLoad("C01_Hall03_charlite.lgt");
        LightLoad("c01Outside09_charlite.lgt");
        break;
    case 2:
        ZgSetClearColor(0x3B2A2A);
        ZgSetFogStart(0.17f);
        ZgSetFogEnd(1.0f);
        LightLoad("C0201Garage_charlite.lgt");
        LightLoad("C0203warehouseBottom_charlite.lgt");
        LightLoad("C0202WarehouseTop_Charlite.lgt");
        break;
    case 4:
        ZgSetClearColor(0x3535AF);
        ZgSetFogStart(0.01f);
        ZgSetFogEnd(1.0f);
        LightLoad("301Tunnel_charlite.lgt");
        LightLoad("302Tunnel_charlite.lgt");
        LightLoad("303_tunnel_charlite.lgt");
        LightLoad("304TunnelGiger_Charlite.lgt");
        LightLoad("305Bridge_charlite.lgt");
        break;
    case 8:
        ZgSetClearColor(0xFF010101);
        ZgSetFogStart(0.01f);
        ZgSetFogEnd(1.0f);
        LightLoad("402_Hall_Charlit.lgt");
        LightLoad("403_MedLab_Charlit.lgt");
        LightLoad("404_BioDome_Charlit.lgt");
        LightLoad("405_StasisLabCharlit.lgt");
        LightLoad("407_Nest_charlight.lgt");
        LightLoad("406_Hall_charlight.lgt");
        break;
    case 16:
        ZgSetClearColor(0xFF010101);
        ZgSetFogStart(0.01f);
        ZgSetFogEnd(1.0f);
        break;
    default:
        DebugPrintf("Unknown level in light_gamestart");
        LightAddXmas();
        break;
    }
    LightPlaceLevel();
    LightSortLevel();
    LightReset();
    if (level == 1)
        LightAddKarl();
    if (level == 16)
        LightAddChase();
}

/* A new level light record. */
// FUNCTION: ABH 0x445ec0
LIGHT *LightNew(void)
{
    LIGHT *l;

    l = &g_levelLights[g_levelLightCount];
    g_levelLightCount++;
    return l;
}

/* Debug flag 16: marks each point light with two spheres. */
// FUNCTION: ABH 0x445f20
void LightDrawDebug(void)
{
    int i;
    LIGHT *l;

    for (i = 0; i < g_lightCount; i++) {
        l = &g_lightList[i];
        if ((g_debugFlags & 0x10000) && (l->flags & LIGHT_POINT)) {
            DebugSphere(&l->pos, l->range * 0.01f, &l->color);
            DebugSphere(&l->pos, l->range * 0.1f, &l->color);
        }
    }
}

/* Debug panel for the selected light. */
// FUNCTION: ABH 0x446010
void LightDrawInfo(void)
{
    LIGHT *l;

    if (!g_lightSel)
        return;
    l = g_lightSel;
    DebugTitle("LIGHT");
    sprintf(g_tmpStr, "FLAGS:%08X I:%.1f", l->flags, l->range);
    DebugLine(g_tmpStr);
    sprintf(g_tmpStr, "X:%.2f Y:%.2f Z:%.2f", l->pos.x, l->pos.y, l->pos.z);
    DebugLine(g_tmpStr);
    sprintf(g_tmpStr, "R:%.2f G:%.2f B:%.2f", l->color.x, l->color.y, l->color.z);
    DebugLine(g_tmpStr);
}

/* Debug flag 13 turns the light editor on and off. */
// FUNCTION: ABH 0x446150
void LightEditToggle(void)
{
    DebugFlagToggle(13);
    if (g_debugFlags & 0x2000) {
        if (g_lightCount > 0)
            g_lightSel = g_lightList;
        else
            g_lightSel = 0;
    } else {
        g_lightSel = 0;
    }
}

/* The active light with the given id, or 0. */
// FUNCTION: ABH 0x4461e0
LIGHT *LightFind(int id)
{
    int i;

    for (i = 0; i < g_lightCount; i++) {
        if (g_lightList[i].id == id)
            return &g_lightList[i];
    }
    return 0;
}

/* Copies the edits of the selected light to its active copy. */
// FUNCTION: ABH 0x446270
void LightEditSync(void)
{
    LIGHT *sel;
    LIGHT *l;

    sel = g_lightSel;
    if (!sel)
        return;
    l = LightFind(sel->id);
    if (l) {
        l->pos.x = sel->pos.x;
        l->pos.y = sel->pos.y;
        l->pos.z = sel->pos.z;
        l->color.x = sel->color.x;
        l->color.y = sel->color.y;
        l->color.z = sel->color.z;
        l->range = sel->range;
    }
}

/* Moves the selected light by (x, y, z) in camera space. */
// FUNCTION: ABH 0x446340
void LightEditMove(float x, float y, float z)
{
    LIGHT *l;
    VEC3 d;
    VEC3 w;

    if (!g_lightSel)
        return;
    l = g_lightSel;
    d.x = x;
    d.y = y;
    d.z = z;
    MatTransform(&d, g_unk71636FC, &w);
    l->pos.x = w.x + l->pos.x;
    l->pos.y = w.y + l->pos.y;
    l->pos.z = w.z + l->pos.z;
    LightEditSync();
}

/* Changes the colour of the selected light, clamped to 0..1. */
// FUNCTION: ABH 0x446400
void LightEditColor(float r, float g, float b)
{
    LIGHT *l;

    if (!g_lightSel)
        return;
    l = g_lightSel;
    l->color.x = r + l->color.x;
    l->color.y = g + l->color.y;
    l->color.z = b + l->color.z;
    if (l->color.x < 0)
        l->color.x = 0;
    if (l->color.y < 0)
        l->color.y = 0;
    if (l->color.z < 0)
        l->color.z = 0;
    if (l->color.x > 1.0f)
        l->color.x = 1.0f;
    if (l->color.y > 1.0f)
        l->color.y = 1.0f;
    if (l->color.z > 1.0f)
        l->color.z = 1.0f;
    LightEditSync();
}

/* Light editor mouse: left and middle together change red or blue, left
 * moves across and along, middle up and down, right changes green and the
 * range. */
// FUNCTION: ABH 0x446570
void LightEditMouse(MOUSE *m)
{
    float move;
    LIGHT *l;
    float col;
    float dx;
    float dy;

    if (!g_lightSel)
        return;
    l = g_lightSel;
    move = 0.02f;
    col = 0.01f;
    dx = m->prevX - m->x;
    dy = m->prevY - m->y;
    if (m->left & m->middle) {
        if (fabs(dx) > fabs(dy))
            dy = 0;
        else
            dx = 0;
        LightEditColor(dx * col, 0, 0);
        LightEditColor(0, 0, dy * col);
    } else if (m->left) {
        LightEditMove(-dx * move, 0, 0);
        LightEditMove(0, 0, dy * move);
    } else if (m->middle) {
        LightEditMove(0, -dy * move, 0);
    } else if (m->right) {
        LightEditColor(0, -dx * col, 0);
        l->range += dy * col;
        LightEditSync();
    }
}

// FUNCTION: ABH 0x446750
int LightNextId(void)
{
    int id;

    id = g_lightNextId;
    g_lightNextId++;
    return id;
}

/* Light editor: a new white light in front of the camera, selected. */
// FUNCTION: ABH 0x4467a0
LIGHT *LightEditNew(void)
{
    LIGHT *l;
    VEC3 cam;
    float t;

    CamGetPos(&cam);
    t = CamGetTime();
    l = LightNew();
    l->id = LightNextId();
    strcpy(l->name, "NEW LIGHT");
    l->start = t;
    if (l->start < 2.0f)
        l->start = 2.0f;
    l->flags = 0;
    l->flags |= LIGHT_POINT;
    l->end = t + 400.0f;
    l->lockTime = 0;
    l->pos.x = 0;
    l->pos.y = 0;
    l->pos.z = 5.0f;
    MatTransform(&l->pos, g_unk71636FC, &l->pos);
    l->pos.x = cam.x + l->pos.x;
    l->pos.y = cam.y + l->pos.y;
    l->pos.z = cam.z + l->pos.z;
    l->color.x = 1.0f;
    l->color.y = 1.0f;
    l->color.z = 1.0f;
    l->age = 0;
    l->range = 10.0f;
    LightAdd(l);
    g_debugFlags |= 0x2000;
    g_lightSel = l;
    return l;
}

// FUNCTION: ABH 0x446970
void LightNull(void *p)
{
}

/* Levels without a light list: a light of random colour every 500 keys
 * along the camera path. */
// FUNCTION: ABH 0x4469a0
void LightAddXmas(void)
{
    int i;
    CAMKEY *k;
    LIGHT *l;
    float f;

    for (i = 0; i < 17000; i += 500) {
        k = CamKey(i);
        f = i;
        l = LightNew();
        l->id = LightNextId();
        strcpy(l->name, "XMAS");
        l->start = f - 1200.0f;
        if (l->start < 2.0f)
            l->start = 2.0f;
        l->flags = 0;
        l->flags |= LIGHT_POINT;
        l->end = f + 1800.0f;
        l->lockTime = 0;
        l->pos.x = k->pos.x;
        l->pos.y = k->pos.y + 2.0f;
        l->pos.z = k->pos.z;
        RandDir(&l->color.x);
        l->range = 20.0f;
        LightAdd(l);
    }
}

// FUNCTION: ABH 0x446b20
int __cdecl LightCmpWeight(const void *a, const void *b)
{
    LIGHT *la = (LIGHT *)a;
    LIGHT *lb = (LIGHT *)b;

    if (la->weight < lb->weight)
        return -1;
    if (la->weight > lb->weight)
        return 1;
    return 0;
}

/* Puts the three dynamic lights nearest to pos (relative to their range)
 * in g_lights. */
// FUNCTION: ABH 0x446bb0
void LightSort(VEC3 *pos)
{
    LIGHT *l;
    int i;
    float d;

    for (i = 0; i < g_dynLightCount; i++) {
        l = &g_dynLights[i];
        l->weight = (d = VecDist(&l->pos, pos)) * d / (l->range * l->range);
    }
    qsort(g_dynLights, g_dynLightCount, sizeof(LIGHT), LightCmpWeight);
    for (i = 0; i < 3; i++) {
        if (g_dynLightCount > i)
            g_lights[i] = &g_dynLights[i];
        else
            g_lights[i] = 0;
    }
}
