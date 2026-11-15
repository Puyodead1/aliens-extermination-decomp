/*
 * spawn.c - spawn files (.spn): the per-level list of ACTOR_DEF records,
 * sorted by spawn time, the actor setup for each spawned type, and
 * actors following scene paths and keyframes. The original file was
 * probably gameobj.c ("DIV0 gameobj_update_spline_speed").
 */
#include "abh.h"
#include <math.h>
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

/* Next record id (SpawnNewId); the third word of the file header. */
// GLOBAL: ABH 0x6880a60
int g_spawnNextId;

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
        s->skip = SettingGetF(SET_1P_LAGTIME) * 60.0f;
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
        g_spawnNextId = hdr[2];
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
    hdr[2] = g_spawnNextId;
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
    g_spawnNone.endTime = 999999.0f;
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

    d = PoolAlloc(2, sizeof(ACTOR_DEF));
    memcpy(d, def, sizeof(ACTOR_DEF));
    d->id = parent->unk00C & 0x1000000;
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

/* SpawnActor's multi-part props: a child placed by matrix m (CHILD_AT) or
 * by a plain offset (CHILD_OFS). */
#define CHILD_AT(t, ox, oy, oz, yaw) \
    c = SpawnChild(a, t, def); \
    ofs.x = ox; \
    ofs.y = oy; \
    ofs.z = oz; \
    MatTransform(&ofs, m, &c->pos); \
    c->ang.x += 0.0f; \
    c->ang.y += yaw; \
    c->ang.z += 0.0f
#define CHILD_OFS(t, oy, oz) \
    c = SpawnChild(a, t, def); \
    c->pos.x += 0.0f; \
    c->pos.y += oy; \
    c->pos.z += oz; \
    c->ang.x += 0.0f; \
    c->ang.y += 0.0f; \
    c->ang.z += 0.0f

/* Creates the actor a spawn record describes: allocates it, places it,
 * and installs the per-type callbacks (and any child parts). */
// FUNCTION: ABH 0x473ce0
ACTOR *SpawnActor(ACTOR_DEF *def)
{
    ACTOR *a;
    BODY *body;
    ACTOR *c;
    ACTOR_INST *inst;
    VEC3 ofs;
    VEC3 v;
    float *m;
    float mat[16];
    VEC3 down;
    VEC3 hit;
    VEC3 normal;

    if ((g_debugFlags & 4) && (def->type & 0x10000))
        return NULL;
    a = ActorAlloc(def->type);
    if (a == NULL)
        return NULL;
    def->actor = a;
    a->unk00C = def->id;
    a->def = def;
    a->pos.x = def->pos.x;
    a->pos.y = def->pos.y;
    a->pos.z = def->pos.z;
    a->ang.x = def->ang.x;
    a->ang.y = def->ang.y;
    a->ang.z = def->ang.z;
    down.x = 0.0f;
    down.y = -50.0f;
    down.z = 0.0f;
    if (ChunkRay(&a->pos, &down, &hit, &normal))
        a->unk180 = hit.y;
    else
        a->unk180 = a->pos.y;
    if (def->flags & 0x20)
        a->unk1C8 = 1;
    a->state = 1;

    switch (a->unk014) {
    case 0x10000:
        body = a->body;
        body->ai.state = 1;
        body->ai.defParams = &def->ai;
        body->ai.script = (unsigned int *)body->ai.defParams;
        body->ai.unkA4 = 1;
        body->ai.unkA0 = 0;
        break;
    case 0x20000:
        a->onTouch = PropTouchKnock;
        a->health = 0.1f;
        break;
    }

    switch (def->type) {
    case 0x10000:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))WarriorHit;
        a->onUpdate = WarriorUpdate;
        a->onInit = WarriorInit;
        a->onDraw = WarriorDraw;
        a->onHitTest = WarriorHitTest;
        SkinAttachShadow(body, 7);
        break;
    case 0x10010:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))WarriorHit;
        a->onUpdate = WarriorUpdate;
        a->onInit = WarriorInit;
        a->onHitTest = WarriorHitTest;
        SkinAttachShadow(body, 0x33);
        break;
    case 0x10001:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))HuggyTouch;
        a->onUpdate = (void (*)(ACTOR *))HuggyUpdate;
        a->onInit = HuggyInit;
        a->onHitTest = HuggyHitTest;
        a->onShot = HuggyShot;
        SkinAttachShadow(body, 0x12);
        break;
    case 0x10002:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))EggTouch;
        a->onUpdate = (void (*)(ACTOR *))EggUpdate;
        a->onInit = EggInit;
        a->onHitTest = EggHitTest;
        SkinAttachShadow(body, 0x11);
        c = SpawnChild(a, 0x2001E, def);
        c->state = 4;
        c->parent = NULL;
        break;
    case 0x10003:
        a->onTouch = LoaderTouch;
        a->onUpdate = (void (*)(ACTOR *))LoaderUpdate;
        a->onInit = LoaderInit;
        a->onDraw = LoaderDraw;
        a->onHitTest = LoaderHitTest;
        SkinAttachShadow(body, 0x1B);
        break;
    case 0x1000E:
        a->onShot = NULL;
        break;
    case 0x10011:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))SynthHit;
        a->onUpdate = SynthUpdate;
        a->onInit = SynthInit;
        a->onHitTest = SynthHitTest;
        a->onDraw = SynthDraw;
        SkinAttachShadow(body, 0x29);
        SpawnAttach2013F(a);
        SpawnAttach20043_477ED0(a);
        break;
    case 0x10004:
        a->onTouch = JarheadTouch;
        a->onUpdate = (void (*)(ACTOR *))JarheadUpdate;
        a->onInit = JarheadInit;
        SkinAttachExtra(body, 5);
        SkinAttachShadow(body, 10);
        SpawnAttach20043_477FD0(a);
        switch (g_unkA058B8 % 14) {
        case 1:
            SpawnAttach20070(a);
            SpawnAttach20071(a);
            break;
        case 5:
            SpawnAttach20070(a);
            break;
        case 9:
            SpawnAttach20071(a);
            break;
        default:
            SpawnAttach20041(a);
        }
        g_unkA058B8++;
        SpawnAttach20044(a);
        break;
    case 0x10005:
        a->onTouch = JarheadTouch;
        a->onUpdate = (void (*)(ACTOR *))JarheadUpdate;
        a->onInit = JarheadInit;
        SkinAttachExtra(body, 0xC);
        SkinAttachShadow(body, 10);
        SpawnAttach20043_477FD0(a);
        SpawnAttach20045(a);
        SpawnAttach20046(a);
        SpawnAttach20041(a);
        SpawnAttach20072(a);
        break;
    case 0x10009:
        a->onTouch = JarheadTouch;
        a->onUpdate = (void (*)(ACTOR *))JarheadUpdate;
        a->onInit = JarheadInit;
        SkinAttachExtra(body, 0xD);
        SkinAttachShadow(body, 10);
        SpawnAttach20043_477FD0(a);
        SpawnAttach20092(a);
        SpawnAttach20041(a);
        break;
    case 0x1000A:
        a->onTouch = JarheadTouch;
        a->onUpdate = (void (*)(ACTOR *))JarheadUpdate;
        a->onInit = JarheadInit;
        SkinAttachExtra(body, 0xF);
        SkinAttachShadow(body, 10);
        SpawnAttach20043_477FD0(a);
        break;
    case 0x10006:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))BurstyTouch;
        a->onUpdate = (void (*)(ACTOR *))BurstyUpdate;
        a->onInit = BurstyInit;
        a->onHitTest = BurstyHitTest;
        SkinAttachShadow(body, 0x10);
        break;
    case 0x10007:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))QueenHit;
        a->onUpdate = (void (*)(ACTOR *))QueenUpdate;
        a->onInit = QueenInit;
        a->onDraw = QueenDraw;
        a->onHitTest = (int (*)(ACTOR *, VEC3 *, float))QueenShot;
        SkinAttachShadow(body, 0xB);
        if (g_gameMode == 0x10) {
            a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))Queen2Hit;
            a->onUpdate = (void (*)(ACTOR *))Queen2Update;
            a->onInit = Queen2Init;
            a->onDraw = Queen2Draw;
            a->onHitTest = NULL;
        }
        break;
    case 0x10008:
        a->onTouch = HoseTouch;
        a->onUpdate = (void (*)(ACTOR *))HoseUpdate;
        a->onInit = HoseInit;
        SkinAttachShadow(body, 0x15);
        break;
    case 0x1000B:
        a->onEffect = UtilLightEffect;
        a->onTouch = UtilLightTouch;
        a->onUpdate = UtilLightUpdate;
        a->onInit = UtilLightInit;
        SkinAttachShadow(body, 0x17);
        break;
    case 0x1000C:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))DragonTouch;
        a->onUpdate = (void (*)(ACTOR *))DragonUpdate;
        a->onInit = DragonInit;
        a->onDraw = DragonDraw;
        a->onHitTest = DragonHitTest;
        SkinAttachShadow(body, 0x25);
        break;
    case 0x1000F:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))DbursterTouch;
        a->onUpdate = (void (*)(ACTOR *))DbursterUpdate;
        a->onInit = DbursterInit;
        a->onShot = DbursterShot;
        SkinAttachShadow(body, 0x2A);
        break;
    case 0x1000D:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))SlugTouch;
        a->onUpdate = SlugUpdate;
        a->onInit = SlugInit;
        a->onShot = SlugShot;
        a->onHitTest = SlugHitTest;
        SkinAttachShadow(body, 0x35);
        break;
    case 0x10012:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))VictimTouch;
        a->onUpdate = VictimUpdate;
        a->onInit = VictimInit;
        a->onShot = NULL;
        break;
    case 0x40004:
        a->onUpdate = (void (*)(ACTOR *))CtowerUpdate;
        a->onInit = CtowerInit;
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))CtowerTouch;
        a->onDraw = CtowerDraw;
        a->onHitTest = CtowerHitTest;
        break;
    case 0x40000:
        a->onUpdate = RoverUpdate;
        a->onInit = RoverInit;
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))RoverTouch;
        a->onDraw = RoverDraw;
        a->onHitTest = RoverHitTest;
        break;
    case 0x40001:
        a->onUpdate = (void (*)(ACTOR *))GunbaseUpdate;
        a->onInit = GunbaseInit;
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))GunbaseTouch;
        a->onDraw = GunbaseDraw;
        a->onHitTest = GunbaseHitTest;
        break;
    case 0x40003:
        a->onUpdate = (void (*)(ACTOR *))GuntriUpdate;
        a->onInit = GuntriInit;
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))GuntriTouch;
        a->onDraw = GuntriDraw;
        a->onHitTest = GuntriHitTest;
        break;
    case 0x40002:
        a->onUpdate = (void (*)(ACTOR *))ApcUpdate;
        a->onInit = ApcInit;
        Unk452C60(a);
        break;
    case 0x20033:
        Unk452B90(a);
        break;
    case 0x20001:
        a->onTouch = PropTouchExplode;
        a->onHitTest = PropHitExplode;
        inst = &a->inst;
        inst->unk3D0 = 0x2003B;
        break;
    case 0x20002:
        a->onTouch = PropTouchExplode;
        a->onHitTest = PropHitExplode;
        inst = &a->inst;
        inst->unk3D0 = 0x2003F;
        break;
    case 0x20006:
        a->onTouch = PropTouchExplode;
        a->onHitTest = PropHitExplode;
        inst = &a->inst;
        inst->unk3D0 = 0x2005C;
        break;
    case 0x20004:
        a->onTouch = Unk42CBA0;
        break;
    case 0x2001D:
        a->onUpdate = PropSpinX;
        break;
    case 0x20073:
        a->onTouch = Unk456250;
        a->onUpdate = PropSpinZ;
        break;
    case 0x20022:
        a->onEffect = Unk452D20;
        inst = &a->inst;
        inst->glowPos.x = 0;
        inst->glowPos.y = -1.1f;
        inst->glowPos.z = 0.0f;
        inst->glowColor.x = 0.9f;
        inst->glowColor.y = 0.9f;
        inst->glowColor.z = 1.0f;
        inst->unk3D0 = 0x20047;
        a->health = 0.1f;
        a->onTouch = Unk4545A0;
        break;
    case 0x2002D:
        a->onEffect = Unk452D20;
        inst = &a->inst;
        inst->glowPos.x = 0;
        inst->glowPos.y = 0.2f;
        inst->glowPos.z = 0.1f;
        inst->glowColor.x = 0.9f;
        inst->glowColor.y = 0.9f;
        inst->glowColor.z = 0.5f;
        inst->unk3D0 = 0x20049;
        a->health = 0.1f;
        a->onTouch = Unk4545A0;
        break;
    case 0x20029:
        inst = &a->inst;
        inst->unk3D0 = 0x2004B;
        a->onTouch = Unk4545A0;
        break;
    case 0x2000C:
        inst = &a->inst;
        inst->unk3D0 = 0x20054;
        a->onTouch = Unk4545A0;
        a->onHitTest = PropHitExplode;
        break;
    case 0x20020:
        inst = &a->inst;
        inst->unk3D0 = 0x20055;
        a->onTouch = Unk4545A0;
        a->onHitTest = PropHitExplode;
        break;
    case 0x20021:
        inst = &a->inst;
        inst->unk3D0 = 0x20056;
        a->onTouch = Unk4545A0;
        a->onHitTest = PropHitExplode;
        break;
    case 0x2002C:
        inst = &a->inst;
        inst->unk3D0 = 0x20048;
        a->onTouch = Unk454B00;
        break;
    case 0x2000D:
        inst = &a->inst;
        inst->unk3D0 = 0x2004A;
        a->onTouch = Unk4545A0;
        c = SpawnChild(a, 0x2000E, def);
        inst = &c->inst;
        c->pos.y -= 1.0f;
        c->onUpdate = PropSpinY;
        break;
    case 0x20009:
        a->health = 1.0f;
        a->onTouch = Unk45B640;
        c = SpawnChild(a, 0x20152, a->def);
        inst = &c->inst;
        ofs.x = -0.102931f;
        ofs.y = 1.341843f;
        ofs.z = 0.243421f;
        MatrixFromEuler(mat, &a->def->ang);
        MatTransform(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        c->onTouch = NULL;
        c->onShot = NULL;
        c = SpawnChild(a, 0x20151, a->def);
        ofs.x = -0.101939f;
        ofs.y = 1.341069f;
        ofs.z = 0.243871f;
        MatrixFromEuler(mat, &a->def->ang);
        MatTransform(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        c->onTouch = Unk457460;
        break;
    case 0x20087:
    case 0x20088:
    case 0x20151:
        a->onTouch = Unk457460;
        break;
    case 0x20028:
        a->onTouch = Unk456430;
        break;
    case 0x20050:
        inst = &a->inst;
        inst->unk3D0 = 0x20051;
        inst->unk3D4 = 0x20052;
        a->onTouch = Unk454CB0;
        break;
    case 0x2002B:
        inst = &a->inst;
        inst->unk3D0 = 0x20053;
        a->onTouch = Unk456170;
        break;
    case 0x20018:
        inst = &a->inst;
        inst->unk3D0 = 0x20057;
        a->onTouch = Unk4545A0;
        break;
    case 0x2000B:
        inst = &a->inst;
        inst->unk3D0 = 0x20058;
        a->onTouch = Unk4545A0;
        break;
    case 0x2002F:
        inst = &a->inst;
        inst->unk3D0 = 0x20059;
        a->onTouch = Unk454970;
        TvAdd(a, inst, &g_unkA05728, (VEC3 *)g_rotY90, 0.41f, 0.41f, g_unkA058BC);
        g_unkA058BC++;
        g_unkA058BC %= 5;
        break;
    case 0x200A0:
        inst = &a->inst;
        a->onTouch = Unk454800;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.068f;
        TvAdd(a, inst, &v, &g_unkA05728, 0.351f, 0.351f, g_unkA058BC);
        g_unkA058BC++;
        g_unkA058BC %= 5;
        break;
    case 0x20099:
        inst = &a->inst;
        a->onTouch = Unk454800;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.128f;
        TvAdd(a, inst, &v, &g_unkA05728, 0.595f, 0.595f, g_unkA058BC);
        g_unkA058BC++;
        g_unkA058BC %= 5;
        break;
    case 0x20038:
        inst = &a->inst;
        inst->unk3D0 = 0x20003;
        a->onTouch = Unk42CA60;
        break;
    case 0x2001F:
        inst = &a->inst;
        inst->unk3D0 = 0x20019;
        a->onTouch = Unk456430;
        break;
    case 0x20008:
        inst = &a->inst;
        inst->unk3D0 = 0x2005B;
        a->onTouch = Unk453480;
        break;
    case 0x20000: case 0x20005: case 0x20007: case 0x2001A: case 0x2003A:
    case 0x2004D: case 0x2004E: case 0x2004F: case 0x2005D: case 0x2005E:
    case 0x20074: case 0x2007B: case 0x2007D: case 0x2007E: case 0x2007F:
    case 0x20080: case 0x20081: case 0x20082: case 0x20083: case 0x20085:
    case 0x20086: case 0x200A1: case 0x200A2: case 0x200A6: case 0x200A7:
    case 0x200A8: case 0x200BE: case 0x200D1: case 0x200E8: case 0x20123:
    case 0x20124: case 0x20134: case 0x20135: case 0x20168: case 0x20169:
    case 0x2016A: case 0x2016B: case 0x20170: case 0x20171: case 0x20172:
    case 0x20173: case 0x20174:
        a->onTouch = Unk456250;
        break;
    case 0x20140:
        a->onUpdate = PropPathSync;
        a->onTouch = Unk456250;
        PathStart(a, a->def->path);
        break;
    case 0x20011:
        inst = &a->inst;
        inst->unk3D0 = 0x2010B;
        a->onTouch = Unk45C140;
        break;
    case 0x201D5:
        inst = &a->inst;
        inst->unk3D0 = 0x201DF;
        a->onTouch = Unk45C140;
        break;
    case 0x20010:
        inst = &a->inst;
        inst->unk3D0 = 0x20097;
        a->onTouch = Unk45CD80;
        break;
    case 0x20012: case 0x20026: case 0x20027: case 0x2005F: case 0x20060:
    case 0x20094: case 0x20095: case 0x20096: case 0x2009A: case 0x2009B:
    case 0x2009C: case 0x2009D: case 0x2009E: case 0x2009F: case 0x200C8:
    case 0x200C9: case 0x200CA: case 0x200CB:
        a->onTouch = Unk456340;
        break;
    case 0x200C4:
        a->onTouch = PropTouchDamage;
        inst = &a->inst;
        inst->unk3D0 = 0x200CD;
        break;
    case 0x200C5:
        a->onTouch = PropTouchDamage;
        inst = &a->inst;
        inst->unk3D0 = 0x200CE;
        break;
    case 0x200C6:
        a->onTouch = PropTouchDamage;
        inst = &a->inst;
        inst->unk3D0 = 0x200CF;
        break;
    case 0x200C7:
        a->onTouch = PropTouchDamage;
        inst = &a->inst;
        inst->unk3D0 = 0x200D0;
        break;
    case 0x2000A: case 0x20013: case 0x20014: case 0x20015: case 0x20016:
    case 0x20017: case 0x20037:
        a->onTouch = Unk456430;
        break;
    case 0x20039:
        inst = &a->inst;
        inst->unk3D0 = 0x2003C;
        a->onTouch = Unk4545A0;
        break;
    case 0x20175:
        a->onTouch = Unk456250;
        c = SpawnChild(a, 0x10010, a->def);
        ofs.x = 0.0f;
        ofs.y = 0.1f;
        ofs.z = -0.3f;
        MatrixFromEuler(mat, &a->def->ang);
        MatTransform(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        WarriorWake(c);
        c = SpawnChild(a, 0x20176, a->def);
        ofs.x = 0.0f;
        ofs.y = 0.0f;
        ofs.z = 0.0f;
        MatrixFromEuler(mat, &a->def->ang);
        MatTransform(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        c->onTouch = NULL;
        break;
    case 0x20188:
        inst = &a->inst;
        inst->unk3D0 = 0x2018B;
        a->onTouch = Unk455F80;
        a->onUpdate = Unk456060;
        inst->timer = 0;
        c = SpawnChild(a, 0x2018A, a->def);
        ofs.x = 0.0f;
        ofs.y = 0.0f;
        ofs.z = 0.0f;
        MatrixFromEuler(mat, &a->def->ang);
        MatTransform(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        c->onTouch = Unk45A110;
        c = SpawnChild(a, 0x10001, a->def);
        ofs.x = 0.0f;
        ofs.y = 2.1f;
        ofs.z = 0.0f;
        MatrixFromEuler(mat, &a->def->ang);
        MatTransform(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        HuggyInTube(c);
        c = SpawnChild(a, 0x20189, a->def);
        ofs.x = 0.0f;
        ofs.y = 2.466f;
        ofs.z = 0.0f;
        MatrixFromEuler(mat, &a->def->ang);
        MatTransform(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        c->onTouch = Unk456250;
        inst = &c->inst;
        inst->unk3D0 = 0x2018C;
        break;
    case 0x201A6:
        a->onTouch = NULL;
        break;
    case 0x2001B:
        inst = &a->inst;
        inst->unk3D0 = 0x200BD;
        a->onTouch = Unk45A170;
        break;
    case 0x20126: case 0x20127: case 0x20128: case 0x20129: case 0x2012A:
    case 0x2012B: case 0x2012C:
        a->onTouch = Unk456250;
        inst = &a->inst;
        break;
    case 0x20125:
        a->onTouch = Unk453C10;
        inst = &a->inst;
        inst->unk3D0 = 0x2012D;
        break;
    case 0x20077:
        a->health = 0.6f;
        a->onTouch = Unk4541B0;
        break;
    case 0x200FE:
        a->onTouch = Unk456250;
        a->onUpdate = PropPathSync;
        PathStart(a, a->def->path);
        break;
    case 0x201E6:
        a->onTouch = Unk456250;
        break;
    case 0x201E5:
        a->onTouch = Unk456250;
        a->onUpdate = PropPathSync;
        PathStart(a, a->def->path);
        break;
    case 0x20098:
        MatFromEulerPos(mat, &def->ang, &def->pos);
        m = mat;
        CHILD_AT(0x2009B, -0.584054f, 0.511294f, 0.0f, 0.0f);
        CHILD_AT(0x2009A, 0.0f, 0.509889f, 0.0f, 0.0f);
        CHILD_AT(0x20099, 0.624961f, 2.002406f, -0.411921f, -0.3940481f);
        CHILD_AT(0x200A0, -0.834498f, 1.891563f, -0.202658f, 0.591597f);
        CHILD_AT(0x2009F, 0.0f, 1.326118f, 0.058111f, 0.0f);
        CHILD_AT(0x2009E, -0.680261f, 1.217429f, 0.166718f, 0.0f);
        CHILD_AT(0x2009D, 0.819165f, 1.218599f, 0.219684f, 0.0f);
        CHILD_AT(0x2009C, 0.579357f, 0.509889f, 0.0f, 0.0f);
        a->onTouch = Unk456250;
        break;
    case 0x200C3:
        CHILD_OFS(0x200C4, 0.0f, 0.0f);
        CHILD_OFS(0x200C7, 0.0f, 0.0f);
        CHILD_OFS(0x200C6, 0.0f, 0.0f);
        CHILD_OFS(0x200C5, 0.0f, 0.0f);
        CHILD_OFS(0x200C9, 0.717358f, 0.246587f);
        CHILD_OFS(0x200CA, 0.718688f, -0.246778f);
        CHILD_OFS(0x200CB, 1.787012f, -0.246858f);
        a->onTouch = Unk456250;
        break;
    case 0x201D2:
        a->onTouch = Unk456250;
        MatFromEulerPos(mat, &def->ang, &def->pos);
        m = mat;
        CHILD_AT(0x201D4, -1.119967f, 0.0f, 1.380533f, 0.0f);
        c->onTouch = Unk456250;
        m = mat;
        CHILD_AT(0x201D3, 1.190493f, 0.0f, 1.380533f, 0.0f);
        c->onTouch = Unk456250;
        break;
    case 0x20137: case 0x20138: case 0x20139: case 0x2013A: case 0x2013B:
    case 0x2013C: case 0x2013D: case 0x2013E:
    case 0x201BD: case 0x201BE: case 0x201BF: case 0x201C0: case 0x201C1:
    case 0x201C2: case 0x201C3: case 0x201C4: case 0x201C5: case 0x201C6:
    case 0x201C7: case 0x201C8: case 0x201C9: case 0x201CA: case 0x201CB:
    case 0x201CC: case 0x201CD: case 0x201CE: case 0x201CF: case 0x201D0:
    case 0x201D1:
        a->onTouch = Unk457460;
        break;
    case 0x200A9: case 0x200AA: case 0x200AB: case 0x200AC: case 0x20141:
        a->onDraw = PickupDraw;
        a->onUpdate = PickupAnimate;
        a->onTouch = PickupTouch;
        a->onInit = PickupInit;
        break;
    }

    if (a->onInit)
        a->onInit(a);
    if (a->unk014 == 0x20000) {
        inst = &a->inst;
        if (inst->model->frames) {
            ActorSaveBase(a);
            a->pathKeys = inst->model->keys;
            a->pathStart = 0.0f;
            a->pathT = 0.0f;
            a->pathStep = 0.0f;
            a->pathEnd = (float)inst->model->frames;
            PathAnimate(a);
        }
    }
    if (g_debugFlags & 0x2000000) {
        if (a->unk014 == 0x20000 || a->type == 0x10002 || a->type == 0x10008) {
            inst = &a->inst;
            if (!ActorCulled(a) && def->time > 1.0f) {
                DebugPrintf("Pop-in detected. Adjusting...");
                def->time -= 60.0f;
                if (def->time < 1.0f)
                    def->time = 1.0f;
            }
        }
    }
    return a;
}

#undef CHILD_AT
#undef CHILD_OFS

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

/* Steps g_spawnNext past records flagged 0x10. */
// FUNCTION: ABH 0x476d90
void SpawnSkipFlagged(void)
{
    while ((g_spawnNext->flags & 0x10) && g_spawnNext < g_spawns + g_spawnCount)
        g_spawnNext++;
}

/* Which HLV seat (1..6) a record occupies: opcode 0x1002B in its AI
 * stream, else the path name. 0 = none. */
// FUNCTION: ABH 0x476e10
int SpawnHlvSlot(ACTOR_DEF *def)
{
    int *p;
    unsigned int op;
    int n;

    p = (int *)&def->ai;
    while (*p) {
        op = *p;
        p++;
        n = (op & 0xF0000) >> 16;
        if (op == 0x1002B)
            return *p;
        p += n;
    }
    if (!strcmp(def->path, "HLV_BACK_1"))
        return 1;
    if (!strcmp(def->path, "HLV_BACK_2"))
        return 2;
    if (!strcmp(def->path, "HLV_BACK_3"))
        return 3;
    if (!strcmp(def->path, "HLV_FRONT_3"))
        return 4;
    if (!strcmp(def->path, "HLV_FRONT_2"))
        return 5;
    if (!strcmp(def->path, "HLV_FRONT_1"))
        return 6;
    return 0;
}

/* Nonzero when a live creature already holds def's HLV seat. */
// FUNCTION: ABH 0x476fc0
int SpawnHlvTaken(ACTOR_DEF *def)
{
    int slot;
    int other;
    ACTOR *a;

    slot = SpawnHlvSlot(def);
    a = ActorFirst();
    while (a) {
        if (a->type == 0x10000 && a->state == 1) {
            other = SpawnHlvSlot(a->def);
            if (slot == other)
                return 1;
        }
        a = ActorNext(a);
    }
    return 0;
}

/* Per-frame spawning: drops records more than 60 frames overdue, spawns
 * the ones due by frame, and removes actors whose end time has passed. */
// FUNCTION: ABH 0x477070
void SpawnUpdate(float prev, float frame)
{
    ACTOR *a;
    int n;
    int ok;
    ACTOR_DEF *d;

    n = ActorCountAlive();
    if (g_spawnNext < g_spawns + g_spawnCount) {
        if (g_spawnNext->flags & 0x10)
            goto due;
        while ((g_spawnNext->flags & 1) || prev - 60.0f > g_spawnNext->time) {
            if (g_spawnNext->flags & 1)
                ;
            else
                DebugPrintf("OOD SPAWN");
            g_spawnNext++;
        }
due:
        while (frame >= g_spawnNext->time && LockdownTimer() >= g_spawnNext->order
               && !SpawnSkip(g_spawnNext, n) && g_spawnNext < g_spawns + g_spawnCount) {
            ok = 1;
            if (g_spawnNext->flags & 1)
                ok = 0;
            if (frame >= g_spawnNext->endTime)
                ok = 0;
            if ((g_spawnNext->flags & 2) && g_activePlayers < 2)
                ok = 0;
            if (g_spawnNext->flags & 0x40) {
                if (g_activePlayers == 1) {
                    if (n >= 2)
                        ok = 0;
                } else {
                    if (n >= 3)
                        ok = 0;
                }
                if (SpawnHlvTaken(g_spawnNext))
                    ok = 0;
            }
            if (ok)
                SpawnActor(g_spawnNext);
            g_spawnNext++;
            n = ActorCountAlive();
        }
    }
    a = ActorFirst();
    while (a) {
        if (a->def && frame > a->def->endTime) {
            ActorRemove(a);
            if ((g_debugFlags & 0x2000000) && 1 && a->unk04C) {
                d = a->def;
                DebugPrintf("Pop-out detected. Adjusting...");
                d->endTime += 60.0f;
            }
        }
        a = ActorNext(a);
    }
}

/* Nonzero when a record due by frame waits on lockdown lock. */
// FUNCTION: ABH 0x4773a0
int SpawnLockdownDue(float frame, int lock)
{
    ACTOR_DEF *d;

    d = g_spawnNext;
    while (d < g_spawns + g_spawnCount && d->time <= frame) {
        if (d->lockdownId == lock)
            return 1;
        d++;
    }
    return 0;
}

/* Meant to look a few records ahead for id; the count is never
 * decremented, so it scans to the end. Unused. */
// FUNCTION: ABH 0x477440
int SpawnPending(int id)
{
    int n;
    ACTOR_DEF *d;

    n = 10;
    d = g_spawnNext;
    while (d < g_spawns + g_spawnCount && n > 0) {
        if (d->id == id)
            return 1;
        d++;
    }
    return 0;
}

// FUNCTION: ABH 0x4774d0
ACTOR_DEF *SpawnFind(int id)
{
    int i;
    ACTOR_DEF *d;

    for (i = 0; i < g_spawnCount; i++) {
        d = &g_spawns[i];
        if (d->id == id)
            return d;
    }
    return NULL;
}

/* Editor (PUG 20): overwrites the record with src's id and moves the
 * picked actor to match. */
// FUNCTION: ABH 0x477550
void SpawnEdit(ACTOR_DEF *src)
{
    ACTOR_DEF *d;
    unsigned int type;
    char path[32];

    d = SpawnFind(src->id);
    if (d == NULL)
        return;
    type = d->type;
    strcpy(path, d->path);
    memcpy(d, src, sizeof(ACTOR_DEF));
    if (g_unk716345C) {
        if (g_unk716345C->def == d && src->type != type)
            ActorRetype(src->type);
        g_unk716345C->pos.x = d->pos.x;
        g_unk716345C->pos.y = d->pos.y;
        g_unk716345C->pos.z = d->pos.z;
        g_unk716345C->ang.x = d->ang.x;
        g_unk716345C->ang.y = d->ang.y;
        g_unk716345C->ang.z = d->ang.z;
    }
}

/* Editor (PUG 161/162): copies record id to out. */
// FUNCTION: ABH 0x477690
int SpawnCopy(int id, void *out)
{
    ACTOR_DEF *d;

    d = SpawnFind(id);
    if (d == NULL)
        return 0;
    memcpy(out, d, sizeof(ACTOR_DEF));
    return 1;
}

/* Editor (PUG 24). */
// FUNCTION: ABH 0x477710
void SpawnSetUnk4C(int v)
{
    g_spawnUnk4C = v;
}

/* Editor: places a new actor of type (default 0x20000) and picks it. */
// FUNCTION: ABH 0x477750
void SpawnPlace(int type)
{
    ACTOR *a;

    if (type == 0)
        type = 0x20000;
    a = SpawnAtCamera(type);
    if (a)
        ActorPick(a);
}

/* Editor (PUG 25): clones the picked actor half a unit to its right. */
// FUNCTION: ABH 0x4777c0
void SpawnDuplicate(void)
{
    ACTOR *a;
    VEC3 ofs;
    int type;

    if (g_unk716345C == NULL)
        return;
    type = g_unk716345C->def->type;
    a = SpawnAtCamera(type);
    if (a) {
        ofs.x = 0.5f;
        ofs.y = 0.0f;
        ofs.z = 0.0f;
        MatTransform(&ofs, g_unk71636FC, &ofs);
        a->pos.x = ofs.x + g_unk716345C->pos.x;
        a->def->pos.x = a->pos.x;
        a->pos.y = ofs.y + g_unk716345C->pos.y;
        a->def->pos.y = a->pos.y;
        a->pos.z = ofs.z + g_unk716345C->pos.z;
        a->def->pos.z = a->pos.z;
        a->def->ang.x = g_unk716345C->ang.x;
        a->def->ang.y = g_unk716345C->ang.y;
        a->def->ang.z = g_unk716345C->ang.z;
        a->def->time = g_unk716345C->def->time;
        a->def->endTime = g_unk716345C->def->endTime;
        memcpy(&a->def->ai, &g_unk716345C->def->ai, sizeof(AI_PARAMS));
        g_unk716345C = a;
    }
}

// FUNCTION: ABH 0x477990
int SpawnNewId(void)
{
    int id;

    id = g_spawnNextId++;
    return id;
}

/* Editor: a new record five units in front of the camera, due 20 frames
 * ago, spawned at once. */
// FUNCTION: ABH 0x4779e0
ACTOR *SpawnAtCamera(int type)
{
    ACTOR_DEF *d;
    VEC3 cam;
    float frame;

    CamGetPos(&cam);
    frame = CamGetTime();
    d = SpawnNew();
    d->id = SpawnNewId();
    d->unk000 = 0x2000000;
    strcpy(d->name, "NEW SPAWN");
    d->time = frame - 20.0f;
    if (d->time < 2.0f)
        d->time = 2.0f;
    d->endTime = frame + 400.0f;
    d->order = 0.0f;
    d->type = type;
    d->pos.x = 0.0f;
    d->pos.y = 0.0f;
    d->pos.z = 5.0f;
    MatTransform(&d->pos, g_unk71636FC, &d->pos);
    d->pos.x = cam.x + d->pos.x;
    d->pos.y = cam.y + d->pos.y;
    d->pos.z = cam.z + d->pos.z;
    d->lockdownId = -1;
    d->pos.y -= 1.0f;
    d->ang.x = 0.0f;
    d->ang.y = 0.0f;
    d->ang.z = 0.0f;
    d->ai.unk00 = 1;
    d->ai.unk04 = 0;
    return SpawnActor(d);
}

/* Editor (PUG 23): deletes record id and its actor. */
// FUNCTION: ABH 0x477bc0
void SpawnDelete(int id)
{
    ACTOR_DEF *d;
    ACTOR *a;
    int n;

    d = SpawnFind(id);
    if (d == NULL)
        return;
    n = (int)&g_spawns[g_spawnCount - 1] - (int)d;
    n /= sizeof(ACTOR_DEF);
    if (n)
        memmove(d, d + 1, n * sizeof(ACTOR_DEF));
    g_spawnCount--;
    if (g_spawnNext == d && g_spawnNext < g_spawns + g_spawnCount)
        d++;
    a = ActorById(id);
    if (a)
        ActorRemove(a);
}

/* Parts pinned to a bone of a creature (weapons, gear); PropFollowBone keeps
 * them there. */
// FUNCTION: ABH 0x477cf0
void SpawnAttach20070(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20070, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 6;
    inst->attachOfs.x = 0.081f;
    inst->attachOfs.y = 0.026f;
    inst->attachOfs.z = 0.0f;
    c->ang.x = 1.0531666f;
    c->ang.y = 1.5707964f;
    c->ang.z = 0.0f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x477de0
void SpawnAttach20071(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20071, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 6;
    inst->attachOfs.x = 0.046f;
    inst->attachOfs.y = 0.034f;
    inst->attachOfs.z = 0.0f;
    c->ang.x = 1.0531666f;
    c->ang.y = 1.5707964f;
    c->ang.z = 0.0f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x477ed0
void SpawnAttach20043_477ED0(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20043, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 31;
    inst->attachOfs.x = -0.127f;
    inst->attachOfs.y = 0.013f;
    inst->attachOfs.z = -0.051f;
    c->ang.x = -1.6010778f;
    c->ang.y = -0.010855948f;
    c->ang.z = 2.05f;
    c->onUpdate = PropFollowBone;
    c->state = 8;
}

// FUNCTION: ABH 0x477fd0
void SpawnAttach20043_477FD0(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20043, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 31;
    inst->attachOfs.x = -0.127f;
    inst->attachOfs.y = 0.013f;
    inst->attachOfs.z = -0.051f;
    c->ang.x = -1.6010778f;
    c->ang.y = -0.010855948f;
    c->ang.z = 1.85f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x4780c0
void SpawnAttach20044(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20044, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 2;
    inst->attachOfs.x = 0.032f;
    inst->attachOfs.y = -0.147f;
    inst->attachOfs.z = 0.134f;
    c->ang.x = 0.3567802f;
    c->ang.y = 1.220055f;
    c->ang.z = -1.4336833f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x4781b0
void SpawnAttach20045(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20045, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 4;
    inst->attachOfs.x = -0.029f;
    inst->attachOfs.y = 0.111f;
    inst->attachOfs.z = 0.16f;
    c->ang.x = -3.1415927f;
    c->ang.y = -0.021659538f;
    c->ang.z = 2.005907f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x4782a0
void SpawnAttach20046(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20046, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 0;
    inst->attachOfs.x = 0.009f;
    inst->attachOfs.y = 0.04f;
    inst->attachOfs.z = -0.228f;
    c->ang.x = 2.26364f;
    c->ang.y = 1.2754344f;
    c->ang.z = 0.7041706f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x478390
void SpawnAttach20041(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20041, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 6;
    inst->attachOfs.x = 0.07f;
    inst->attachOfs.y = 0.029f;
    inst->attachOfs.z = 0.0f;
    c->ang.x = 1.0531666f;
    c->ang.y = 1.5707964f;
    c->ang.z = 0.0f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x478480
void SpawnAttach20072(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20072, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 16;
    inst->attachOfs.x = -0.016f;
    inst->attachOfs.y = 0.003f;
    inst->attachOfs.z = -0.004f;
    c->ang.x = 2.65496f;
    c->ang.y = -0.11922344f;
    c->ang.z = -0.2822721f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x478570
void SpawnAttach20092(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20092, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 7;
    inst->attachOfs.x = 0.104f;
    inst->attachOfs.y = 0.038f;
    inst->attachOfs.z = 0.024f;
    c->ang.x = 0.0f;
    c->ang.y = 1.181553f;
    c->ang.z = 0.72703433f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x478660
void SpawnAttach20040(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x20040, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 20;
    inst->attachOfs.x = -0.1f;
    inst->attachOfs.y = 0.104f;
    inst->attachOfs.z = 0.0f;
    c->ang.x = -0.09669124f;
    c->ang.y = 1.5707964f;
    c->ang.z = 0.0f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x478750
void SpawnAttach2001D(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x2001D, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 14;
    inst->attachOfs.x = 0.43f;
    inst->attachOfs.y = 0.0f;
    inst->attachOfs.z = 0.0f;
    c->ang.x = -0.09669124f;
    c->ang.y = 1.5707964f;
    c->ang.z = 0.0f;
    c->onUpdate = PropFollowBone;
}

// FUNCTION: ABH 0x478840
void SpawnAttach2013F(ACTOR *a)
{
    ACTOR *c;
    ACTOR_INST *inst;

    c = SpawnChild(a, 0x2013F, a->def);
    inst = &c->inst;
    inst->attach = a;
    inst->bone = 6;
    inst->attachOfs.x = 0.117f;
    inst->attachOfs.y = -0.075f;
    inst->attachOfs.z = 0.036f;
    c->ang.x = 1.0531666f;
    c->ang.y = 1.5707964f;
    c->ang.z = 0.0f;
    c->onUpdate = PropFollowBone;
    c->state = 8;
}

/* SpawnActor for a body that already exists (queen guards): only the
 * types that can be respawned that way get callbacks. */
// FUNCTION: ABH 0x478940
ACTOR *SpawnActorBody(ACTOR_DEF *def, BODY *body)
{
    ACTOR *a;
    BODY *b;
    VEC3 down;
    VEC3 hit;
    VEC3 normal;

    a = ActorAllocBody(def->type, body);
    if (a == NULL)
        return NULL;
    def->actor = a;
    a->unk00C = def->id;
    a->def = def;
    a->pos.x = def->pos.x;
    a->pos.y = def->pos.y;
    a->pos.z = def->pos.z;
    a->ang.x = def->ang.x;
    a->ang.y = def->ang.y;
    a->ang.z = def->ang.z;
    down.x = 0.0f;
    down.y = -50.0f;
    down.z = 0.0f;
    if (ChunkRay(&a->pos, &down, &hit, &normal))
        a->unk180 = hit.y;
    else
        a->unk180 = a->pos.y;
    if (def->flags & 0x20)
        a->unk1C8 = 1;
    a->state = 1;

    switch (a->unk014) {
    case 0x10000:
        b = a->body;
        b->ai.state = 1;
        b->ai.defParams = &def->ai;
        b->ai.script = (unsigned int *)b->ai.defParams;
        b->ai.unkA4 = 1;
        b->ai.unkA0 = 0;
        break;
    case 0x20000:
        a->onTouch = PropTouchKnock;
        a->health = 0.1f;
        break;
    }

    switch (def->type) {
    case 0x1000F:
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))DbursterTouch;
        a->onUpdate = (void (*)(ACTOR *))DbursterUpdate;
        a->onInit = DbursterInit;
        a->onShot = DbursterShot;
        SkinAttachShadow(b, 0x2A);
        break;
    case 0x40000:
        a->onUpdate = RoverUpdate;
        a->onInit = RoverInit;
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))RoverTouch;
        a->onDraw = RoverDraw;
        a->onHitTest = RoverHitTest;
        break;
    case 0x40001:
        a->onUpdate = (void (*)(ACTOR *))GunbaseUpdate;
        a->onInit = GunbaseInit;
        a->onTouch = (int (*)(ACTOR *, PLAYER *, char *))GunbaseTouch;
        a->onDraw = GunbaseDraw;
        a->onHitTest = GunbaseHitTest;
        break;
    case 0x200A9: case 0x200AA: case 0x200AB: case 0x200AC: case 0x20141:
        a->onDraw = PickupDraw;
        a->onUpdate = PickupAnimate;
        a->onTouch = PickupTouch;
        a->onInit = PickupInit;
        break;
    }

    if (a->onInit)
        a->onInit(a);
    return a;
}

/* Places a on its path at pathT: position lerped, angles slerped between
 * the two nearest keys. */
// FUNCTION: ABH 0x478d50
void PathSlerp(ACTOR *a)
{
    PATH_KEY *k0;
    PATH_KEY *k1;
    int hi;
    int lo;
    float q0[4];
    float q1[4];
    float q[4];
    float f;
    VEC3 ang;

    if (g_paused)
        return;
    if (a->pathKeys == NULL) {
        DebugPrintf("Spline set to NULL");
        return;
    }
    lo = (int)floor(a->pathT);
    k0 = &a->pathKeys[lo];
    QuatFromEuler(q0, &k0->ang);
    hi = (int)ceil(a->pathT);
    k1 = &a->pathKeys[hi];
    QuatFromEuler(q1, &k1->ang);
    f = fmod(a->pathT, 1.0);
    QuatSlerp(q0, q1, q, f);
    QuatToEuler(&ang, q);
    a->pos.x = (1.0f - f) * k0->pos.x + f * k1->pos.x;
    a->pos.y = (1.0f - f) * k0->pos.y + f * k1->pos.y;
    a->pos.z = (1.0f - f) * k0->pos.z + f * k1->pos.z;
    a->ang.x = ang.x;
    a->ang.y = ang.y;
    a->ang.z = ang.z;
}

/* PathSlerp with the angles lerped too. */
// FUNCTION: ABH 0x478f40
void PathLerp(ACTOR *a)
{
    PATH_KEY *k0;
    PATH_KEY *k1;
    int hi;
    int lo;
    float f;

    if (g_paused)
        return;
    if (a->pathKeys == NULL) {
        DebugPrintf("Spline set to NULL");
        return;
    }
    lo = (int)floor(a->pathT);
    k0 = &a->pathKeys[lo];
    hi = (int)ceil(a->pathT);
    k1 = &a->pathKeys[hi];
    f = fmod(a->pathT, 1.0);
    a->pos.x = (1.0f - f) * k0->pos.x + f * k1->pos.x;
    a->pos.y = (1.0f - f) * k0->pos.y + f * k1->pos.y;
    a->pos.z = (1.0f - f) * k0->pos.z + f * k1->pos.z;
    a->ang.x = (1.0f - f) * k0->ang.x + f * k1->ang.x;
    a->ang.y = (1.0f - f) * k0->ang.y + f * k1->ang.y;
    a->ang.z = (1.0f - f) * k0->ang.z + f * k1->ang.z;
}

/* Puts a at the start of scene path name. */
// FUNCTION: ABH 0x479130
void PathStart(ACTOR *a, char *name)
{
    a->pathKeys = SceneGetDataB(name);
    if (a->pathKeys == NULL)
        return;
    a->pathStart = 0.0f;
    a->pathEnd = SceneGetCountB(name) - 1;
    a->pathT = 0.0f;
    a->pathStep = 1.0f;
    a->pathSpeed = 0.016666668f;
    a->pathFrame = SceneGetUnk4C(name);
    PathSlerp(a);
}

/* One key per frame; wraps to pathStart. Nonzero on wrap. */
// FUNCTION: ABH 0x479200
int PathStep(ACTOR *a)
{
    int done;

    done = 0;
    PathSlerp(a);
    if (!g_paused)
        a->pathT += a->pathStep;
    if (a->pathT >= a->pathEnd) {
        done = 1;
        a->pathT = a->pathStart;
    }
    return done;
}

/* Keys locked to the camera frame since PathStart. Nonzero at the end. */
// FUNCTION: ABH 0x4792b0
int PathSync(ACTOR *a)
{
    float t;
    int done;

    done = 0;
    t = CamGetTime();
    if ((t -= a->pathFrame) < 0.0f)
        t = 0.0f;
    if (t >= a->pathEnd) {
        t = a->pathEnd - 1.0f;
        done = 1;
    }
    a->pathT = t;
    PathSlerp(a);
    return done;
}

// FUNCTION: ABH 0x479370
int PathSyncLerp(ACTOR *a)
{
    float t;
    int done;

    done = 0;
    t = CamGetTime();
    if ((t -= a->pathFrame) < 0.0f)
        t = 0.0f;
    if (t >= a->pathEnd) {
        t = a->pathEnd - 1.0f;
        done = 1;
    }
    a->pathT = t;
    PathLerp(a);
    return done;
}

/* Moves at pathSpeed units per frame whatever the key spacing. Nonzero
 * at the end (or without a path). */
// FUNCTION: ABH 0x479430
int PathUpdateSpeed(ACTOR *a)
{
    PATH_KEY *k0;
    PATH_KEY *k1;
    int i;
    float d;

    PathSlerp(a);
    if (a->pathKeys == NULL) {
        DebugPrintf("Spline set to NULL");
        return 1;
    }
    if (a->pathT >= a->pathEnd) {
        a->pathStep = 0.0f;
    } else {
        i = (int)a->pathT;
        k0 = &a->pathKeys[i];
        k1 = &a->pathKeys[i + 1];
        if ((d = VecDist(&k0->pos, &k1->pos)) != 0.0f) {
            a->pathStep = a->pathSpeed / d;
        } else {
            DebugPrintf("DIV0 gameobj_update_spline_speed");
            a->pathStep = 0.1f;
        }
    }
    if (!g_paused)
        a->pathT += a->pathStep;
    if (a->pathT >= a->pathEnd) {
        a->pathT = a->pathEnd;
        return 1;
    }
    return 0;
}

/* Model keyframes relative to the spawn pose (basePos/baseAng).
 * Nonzero at the last key. */
// FUNCTION: ABH 0x4795b0
int PathAnimate(ACTOR *a)
{
    PATH_KEY *k;
    int i;
    VEC3 p;
    float mat[16];

    i = (int)a->pathT;
    k = &a->pathKeys[i];
    p.x = k->pos.x;
    p.y = k->pos.y;
    p.z = k->pos.z;
    a->ang.x = a->baseAng.x + k->ang.x;
    a->ang.y = a->baseAng.y + k->ang.y;
    a->ang.z = a->baseAng.z + k->ang.z;
    MatrixFromEuler(mat, &a->baseAng);
    MatTransform(&p, mat, &p);
    a->pos.x = p.x + a->basePos.x;
    a->pos.y = p.y + a->basePos.y;
    a->pos.z = p.z + a->basePos.z;
    a->pathT += g_unk7162420 * a->pathStep;
    if (a->pathT >= a->pathEnd) {
        a->pathT = a->pathEnd - 1.0f;
        return 1;
    }
    return 0;
}

/* PathAnimate keeping the current angles. */
// FUNCTION: ABH 0x479750
int PathAnimateFixed(ACTOR *a)
{
    PATH_KEY *k;
    int i;
    VEC3 p;
    float mat[16];

    i = (int)a->pathT;
    k = &a->pathKeys[i];
    p.x = k->pos.x;
    p.y = k->pos.y;
    p.z = k->pos.z;
    MatrixFromEuler(mat, &a->ang);
    MatTransform(&p, mat, &p);
    a->pos.x = p.x + a->basePos.x;
    a->pos.y = p.y + a->basePos.y;
    a->pos.z = p.z + a->basePos.z;
    a->pathT += g_unk7162420 * a->pathStep;
    if (a->pathT >= a->pathEnd) {
        a->pathT = a->pathEnd - 1.0f;
        return 1;
    }
    return 0;
}
