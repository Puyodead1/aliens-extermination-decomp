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

/* SpawnActor's multi-part props: a child placed by matrix m (CHILD_AT) or
 * by a plain offset (CHILD_OFS). */
#define CHILD_AT(t, ox, oy, oz, yaw) \
    c = SpawnChild(a, t, def); \
    ofs.x = ox; \
    ofs.y = oy; \
    ofs.z = oz; \
    Unk44BFE0(&ofs, m, &c->pos); \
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
    a->unk00C = def->actorFlags;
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
    if (Unk42B150(&a->pos, &down, &hit, &normal))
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
        body->ai.params = body->ai.defParams;
        body->ai.unkA4 = 1;
        body->ai.unkA0 = 0;
        break;
    case 0x20000:
        a->onTouch = Unk4568D0;
        a->health = 0.1f;
        break;
    }

    switch (def->type) {
    case 0x10000:
        a->onTouch = Unk420830;
        a->onUpdate = Unk422AF0;
        a->onInit = Unk41FB00;
        a->onDraw = Unk41FC40;
        a->onHitTest = Unk4206F0;
        SkinAttachShadow(body, 7);
        break;
    case 0x10010:
        a->onTouch = Unk420830;
        a->onUpdate = Unk422AF0;
        a->onInit = Unk41FB00;
        a->onHitTest = Unk4206F0;
        SkinAttachShadow(body, 0x33);
        break;
    case 0x10001:
        a->onTouch = Unk413FA0;
        a->onUpdate = Unk415230;
        a->onInit = Unk4136B0;
        a->onHitTest = Unk413C20;
        a->unk5C8 = Unk413B40;
        SkinAttachShadow(body, 0x12);
        break;
    case 0x10002:
        a->onTouch = Unk410C00;
        a->onUpdate = Unk411390;
        a->onInit = Unk410730;
        a->onHitTest = Unk410A40;
        SkinAttachShadow(body, 0x11);
        c = SpawnChild(a, 0x2001E, def);
        c->state = 4;
        c->parent = NULL;
        break;
    case 0x10003:
        a->onTouch = Unk4489C0;
        a->onUpdate = Unk447F70;
        a->onInit = Unk449DA0;
        a->onDraw = Unk449850;
        a->onHitTest = Unk448910;
        SkinAttachShadow(body, 0x1B);
        break;
    case 0x1000E:
        a->unk5C8 = NULL;
        break;
    case 0x10011:
        a->onTouch = Unk41D0E0;
        a->onUpdate = Unk41E2D0;
        a->onInit = Unk41C700;
        a->onHitTest = Unk41CF40;
        a->onDraw = Unk41C810;
        SkinAttachShadow(body, 0x29);
        Unk478840(a);
        Unk477ED0(a);
        break;
    case 0x10004:
        a->onTouch = Unk416120;
        a->onUpdate = Unk416B40;
        a->onInit = Unk415F70;
        SkinAttachExtra(body, 5);
        SkinAttachShadow(body, 10);
        Unk477FD0(a);
        switch (g_unkA058B8 % 14) {
        case 1:
            Unk477CF0(a);
            Unk477DE0(a);
            break;
        case 5:
            Unk477CF0(a);
            break;
        case 9:
            Unk477DE0(a);
            break;
        default:
            Unk478390(a);
        }
        g_unkA058B8++;
        Unk4780C0(a);
        break;
    case 0x10005:
        a->onTouch = Unk416120;
        a->onUpdate = Unk416B40;
        a->onInit = Unk415F70;
        SkinAttachExtra(body, 0xC);
        SkinAttachShadow(body, 10);
        Unk477FD0(a);
        Unk4781B0(a);
        Unk4782A0(a);
        Unk478390(a);
        Unk478480(a);
        break;
    case 0x10009:
        a->onTouch = Unk416120;
        a->onUpdate = Unk416B40;
        a->onInit = Unk415F70;
        SkinAttachExtra(body, 0xD);
        SkinAttachShadow(body, 10);
        Unk477FD0(a);
        Unk478570(a);
        Unk478390(a);
        break;
    case 0x1000A:
        a->onTouch = Unk416120;
        a->onUpdate = Unk416B40;
        a->onInit = Unk415F70;
        SkinAttachExtra(body, 0xF);
        SkinAttachShadow(body, 10);
        Unk477FD0(a);
        break;
    case 0x10006:
        a->onTouch = Unk408E10;
        a->onUpdate = Unk409680;
        a->onInit = Unk4089D0;
        a->onHitTest = Unk408B00;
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
        a->onTouch = Unk413410;
        a->onUpdate = Unk413530;
        a->onInit = Unk413330;
        SkinAttachShadow(body, 0x15);
        break;
    case 0x1000B:
        a->onEffect = Unk41ECF0;
        a->onTouch = Unk41EE00;
        a->onUpdate = Unk41EE70;
        a->onInit = Unk41EC00;
        SkinAttachShadow(body, 0x17);
        break;
    case 0x1000C:
        a->onTouch = Unk40E630;
        a->onUpdate = Unk40FB40;
        a->onInit = Unk40D9C0;
        a->onDraw = Unk40DDC0;
        a->onHitTest = Unk40E470;
        SkinAttachShadow(body, 0x25);
        break;
    case 0x1000F:
        a->onTouch = Unk40D320;
        a->onUpdate = Unk40D430;
        a->onInit = Unk40CD80;
        a->unk5C8 = Unk40CE40;
        SkinAttachShadow(body, 0x2A);
        break;
    case 0x1000D:
        a->onTouch = Unk41AC70;
        a->onUpdate = Unk41BB70;
        a->onInit = Unk41A740;
        a->unk5C8 = Unk41AA30;
        a->onHitTest = Unk41AB10;
        SkinAttachShadow(body, 0x35);
        break;
    case 0x10012:
        a->onTouch = Unk41F3A0;
        a->onUpdate = Unk41F890;
        a->onInit = Unk41F210;
        a->unk5C8 = NULL;
        break;
    case 0x40004:
        a->onUpdate = Unk40C510;
        a->onInit = Unk40AAD0;
        a->onTouch = Unk40B320;
        a->onDraw = Unk40A970;
        a->onHitTest = Unk40AE90;
        break;
    case 0x40000:
        a->onUpdate = Unk41A0D0;
        a->onInit = Unk419A40;
        a->onTouch = Unk419E90;
        a->onDraw = Unk4198E0;
        a->onHitTest = Unk419DD0;
        break;
    case 0x40001:
        a->onUpdate = Unk4123D0;
        a->onInit = Unk411B70;
        a->onTouch = Unk411EA0;
        a->onDraw = Unk4119A0;
        a->onHitTest = Unk411DE0;
        break;
    case 0x40003:
        a->onUpdate = Unk412FC0;
        a->onInit = Unk412AA0;
        a->onTouch = Unk412D00;
        a->onDraw = Unk4128C0;
        a->onHitTest = Unk412B30;
        break;
    case 0x40002:
        a->onUpdate = Unk407A40;
        a->onInit = Unk407930;
        Unk452C60(a);
        break;
    case 0x20033:
        Unk452B90(a);
        break;
    case 0x20001:
        a->onTouch = Unk4266E0;
        a->onHitTest = Unk4571D0;
        inst = &a->inst;
        inst->unk3D0 = 0x2003B;
        break;
    case 0x20002:
        a->onTouch = Unk4266E0;
        a->onHitTest = Unk4571D0;
        inst = &a->inst;
        inst->unk3D0 = 0x2003F;
        break;
    case 0x20006:
        a->onTouch = Unk4266E0;
        a->onHitTest = Unk4571D0;
        inst = &a->inst;
        inst->unk3D0 = 0x2005C;
        break;
    case 0x20004:
        a->onTouch = Unk42CBA0;
        break;
    case 0x2001D:
        a->onUpdate = Unk456D80;
        break;
    case 0x20073:
        a->onTouch = Unk456250;
        a->onUpdate = Unk456EC0;
        break;
    case 0x20022:
        a->onEffect = Unk452D20;
        inst = &a->inst;
        inst->unk3B8 = 0;
        inst->unk3BC = -1.1f;
        inst->unk3C0 = 0.0f;
        inst->unk3C4 = 0.9f;
        inst->unk3C8 = 0.9f;
        inst->unk3CC = 1.0f;
        inst->unk3D0 = 0x20047;
        a->health = 0.1f;
        a->onTouch = Unk4545A0;
        break;
    case 0x2002D:
        a->onEffect = Unk452D20;
        inst = &a->inst;
        inst->unk3B8 = 0;
        inst->unk3BC = 0.2f;
        inst->unk3C0 = 0.1f;
        inst->unk3C4 = 0.9f;
        inst->unk3C8 = 0.9f;
        inst->unk3CC = 0.5f;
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
        a->onHitTest = Unk4571D0;
        break;
    case 0x20020:
        inst = &a->inst;
        inst->unk3D0 = 0x20055;
        a->onTouch = Unk4545A0;
        a->onHitTest = Unk4571D0;
        break;
    case 0x20021:
        inst = &a->inst;
        inst->unk3D0 = 0x20056;
        a->onTouch = Unk4545A0;
        a->onHitTest = Unk4571D0;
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
        c->onUpdate = Unk456E20;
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
        Unk44BFE0(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        c->onTouch = NULL;
        c->unk5C8 = NULL;
        c = SpawnChild(a, 0x20151, a->def);
        ofs.x = -0.101939f;
        ofs.y = 1.341069f;
        ofs.z = 0.243871f;
        MatrixFromEuler(mat, &a->def->ang);
        Unk44BFE0(&ofs, mat, &ofs);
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
        Unk4391B0(a, inst, &g_unkA05728, (VEC3 *)g_rotY90, 0.41f, 0.41f, g_unkA058BC);
        g_unkA058BC++;
        g_unkA058BC %= 5;
        break;
    case 0x200A0:
        inst = &a->inst;
        a->onTouch = Unk454800;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.068f;
        Unk4391B0(a, inst, &v, &g_unkA05728, 0.351f, 0.351f, g_unkA058BC);
        g_unkA058BC++;
        g_unkA058BC %= 5;
        break;
    case 0x20099:
        inst = &a->inst;
        a->onTouch = Unk454800;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.128f;
        Unk4391B0(a, inst, &v, &g_unkA05728, 0.595f, 0.595f, g_unkA058BC);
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
        a->onUpdate = Unk456D30;
        a->onTouch = Unk456250;
        Unk479130(a, a->def->path);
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
        a->onTouch = Unk456530;
        inst = &a->inst;
        inst->unk3D0 = 0x200CD;
        break;
    case 0x200C5:
        a->onTouch = Unk456530;
        inst = &a->inst;
        inst->unk3D0 = 0x200CE;
        break;
    case 0x200C6:
        a->onTouch = Unk456530;
        inst = &a->inst;
        inst->unk3D0 = 0x200CF;
        break;
    case 0x200C7:
        a->onTouch = Unk456530;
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
        Unk44BFE0(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        Unk41FD20(c);
        c = SpawnChild(a, 0x20176, a->def);
        ofs.x = 0.0f;
        ofs.y = 0.0f;
        ofs.z = 0.0f;
        MatrixFromEuler(mat, &a->def->ang);
        Unk44BFE0(&ofs, mat, &ofs);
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
        Unk44BFE0(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        c->onTouch = Unk45A110;
        c = SpawnChild(a, 0x10001, a->def);
        ofs.x = 0.0f;
        ofs.y = 2.1f;
        ofs.z = 0.0f;
        MatrixFromEuler(mat, &a->def->ang);
        Unk44BFE0(&ofs, mat, &ofs);
        c->pos.x += ofs.x;
        c->pos.y += ofs.y;
        c->pos.z += ofs.z;
        Unk414CA0(c);
        c = SpawnChild(a, 0x20189, a->def);
        ofs.x = 0.0f;
        ofs.y = 2.466f;
        ofs.z = 0.0f;
        MatrixFromEuler(mat, &a->def->ang);
        Unk44BFE0(&ofs, mat, &ofs);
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
        a->onUpdate = Unk456D30;
        Unk479130(a, a->def->path);
        break;
    case 0x201E6:
        a->onTouch = Unk456250;
        break;
    case 0x201E5:
        a->onTouch = Unk456250;
        a->onUpdate = Unk456D30;
        Unk479130(a, a->def->path);
        break;
    case 0x20098:
        Unk44D700(mat, &def->ang, &def->pos);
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
        Unk44D700(mat, &def->ang, &def->pos);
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
            Unk43A540(a);
            a->unk03C = inst->model->unk2C;
            a->unk028 = 0;
            a->unk024 = 0.0f;
            a->unk030 = 0;
            a->unk02C = (float)inst->model->frames;
            Unk4795B0(a);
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
