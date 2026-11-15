/*
 * gameobj.c - game objects (actors): the pool of 256, the linked list of
 * live ones, allocation and removal, lookups by id, type and parent, and
 * the per-type setup of a new actor.
 *
 * An actor's list field says where it is: 1 free, 2 allocated, 4 linked,
 * 8 removed (freed by ActorPurge at the end of the frame).
 *
 * Original object boundaries: functions 0x439440..0x43CC4F, .data
 * 0x9AFD18..0x9B00A7 (the type table), .rdata up to 0x511E53 ("GAMEOBJ").
 */
#include "abh.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// GLOBAL: ABH 0x69423c0
ACTOR g_actors[256];

/* The first ten creatures on screen (full detail). */
// GLOBAL: ABH 0x69b3ca0
ACTOR *g_nearCreatures[10];

/* Actors on screen this frame, drawn in this order. */
// GLOBAL: ABH 0x69b3cc8
int g_visCount;

// GLOBAL: ABH 0x69b3ce0
ACTOR *g_visActors[256];

/* Reply buffer of ActorListIds. */
// GLOBAL: ABH 0x69b40e0
int g_actorIds[256];

/* Creature types (ACTOR.type & 0xFF for class 0x10000): skin and LOD
 * distances, animation set, radius. */
// GLOBAL: ABH 0x9afd18
ACTOR_TYPE g_actorTypes[19] = {
    { 0x00, { 9999999.0f, 0, 0, 0 }, 0x0, 1.4f, 0.8f },
    { 0x01, { 9999999.0f, 0, 0, 0 }, 0x1, 0.6f, 0.2f },
    { 0x02, { 9999999.0f, 0, 0, 0 }, 0x2, 1.0f, 0.6f },
    { 0x03, { 9999999.0f, 0, 0, 0 }, 0x3, 2.1f, 1.8f },
    { 0x04, { 9999999.0f, 0, 0, 0 }, 0x4, 1.0f, 1.0f },
    { 0x04, { 9999999.0f, 0, 0, 0 }, 0x4, 1.0f, 1.0f },
    { 0x06, { 9999999.0f, 0, 0, 0 }, 0x5, 1.0f, 0.5f },
    { 0x08, { 9999999.0f, 0, 0, 0 }, 0x6, 3.1f, 2.1f },
    { 0x09, { 9999999.0f, 0, 0, 0 }, 0x7, 2.3f, 1.0f },
    { 0x0E, { 9999999.0f, 0, 0, 0 }, 0x4, 1.0f, 1.0f },
    { 0x04, { 9999999.0f, 0, 0, 0 }, 0x4, 1.0f, 1.0f },
    { 0x16, { 9999999.0f, 0, 0, 0 }, 0x8, 1.1f, 0.5f },
    { 0x1A, { 9999999.0f, 0, 0, 0 }, 0x9, 5.5f, 2.0f },
    { 0x1C, { 9999999.0f, 0, 0, 0 }, 0xA, 0.6f, 0.5f },
    { 0x1D, { 9999999.0f, 0, 0, 0 }, 0xB, 1.0f, 1.0f },
    { 0x26, { 9999999.0f, 0, 0, 0 }, 0xC, 0.6f, 0.2f },
    { 0x27, { 9999999.0f, 0, 0, 0 }, 0x0, 1.4f, 0.8f },
    { 0x28, { 9999999.0f, 0, 0, 0 }, 0x4, 1.0f, 1.0f },
    { 0x34, { 9999999.0f, 0, 0, 0 }, 0xD, 1.0f, 1.0f },
};

// FUNCTION: ABH 0x439440
void Unk439440(void)
{
}

/* The boss of the current stage, by its spawn record id. */
// FUNCTION: ABH 0x439470
ACTOR *ActorBoss(void)
{
    switch (g_gameMode) {
    case 1:
        return ActorById(0x413);
    case 2:
        return ActorById(0xF3);
    case 4:
        return ActorById(0x19E);
    case 8:
        return ActorById(1);
    case 16:
        return ActorById(2);
    }
    return 0;
}

/* Debug: complains if a is not in the list. */
// FUNCTION: ABH 0x439560
void ActorCheck(ACTOR *a)
{
    ACTOR *o;
    int found;

    found = 0;
    o = ActorFirst();
    while (o) {
        if (o == a)
            found = 1;
        o = ActorNext(o);
    }
    if (!found)
        DebugPrintf("FATAL ERROR IN GAMEOBJ");
}

// FUNCTION: ABH 0x4395f0
ACTOR *ActorById(int id)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->unk00C == id)
            return a;
        a = ActorNext(a);
    }
    return 0;
}

/* A blast (or the like) at pos: every actor that can be hit tests it. */
// FUNCTION: ABH 0x439670
void ActorHitTestAll(VEC3 *pos, float radius, PLAYER *owner)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->onHitTest) {
            a->owner = owner;
            a->onHitTest(a, pos, radius);
        }
        a = ActorNext(a);
    }
}

// FUNCTION: ABH 0x439720
void Unk439720(int a, int b)
{
    int c;

    c = b;
}

// FUNCTION: ABH 0x439760
ACTOR *ActorById2(int id)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->unk00C == id)
            return a;
        a = ActorNext(a);
    }
    return 0;
}

/* Runs the unk5C4 callback of every actor of a type. */
// FUNCTION: ABH 0x4397e0
void ActorCallType(unsigned int type)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->type == type && a->unk5C4)
            a->unk5C4(a);
        a = ActorNext(a);
    }
}

// FUNCTION: ABH 0x439880
ACTOR *ActorChild(ACTOR *parent, unsigned int type)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->parent == parent && a->type == type)
            return a;
        a = ActorNext(a);
    }
    return 0;
}

/* Marks an actor (and its children) removed; ActorPurge frees it. */
// FUNCTION: ABH 0x439910
void ActorRemove(ACTOR *a)
{
    if (g_unk71638DC == a) {
        g_unk71638DC = 0;
        g_unk71638E0 = 0;
    }
    EffectsRemoveActor(a);
    RocketsForget(a);
    ActorRemoveChildren(a);
    a->list = 8;
}

// FUNCTION: ABH 0x4399a0
void ActorRemoveChildren(ACTOR *parent)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->parent == parent)
            ActorRemove(a);
        a = ActorNext(a);
    }
}

// FUNCTION: ABH 0x439a20
void ActorRemoveAll(void)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        ActorRemove(a);
        a = ActorNext(a);
    }
}

/* Creatures still alive (not flagged 8 in their spawn record). */
// FUNCTION: ABH 0x439a90
int ActorCountAlive(void)
{
    ACTOR *a;
    int n;
    int ok;

    n = 0;
    a = ActorFirst();
    while (a) {
        ok = 1;
        if (a->list != 4 && a->list != 2)
            ok = 0;
        if (a->state != 1)
            ok = 0;
        if (a->def && (a->def->flags & 8))
            ok = 0;
        if (ok) {
            switch (a->type) {
            case 0x10000:
            case 0x10001:
            case 0x10003:
            case 0x10006:
            case 0x10007:
            case 0x1000C:
            case 0x1000D:
            case 0x1000F:
            case 0x10010:
            case 0x10011:
            case 0x40000:
            case 0x40001:
            case 0x40003:
            case 0x40004:
                n++;
                break;
            }
        }
        a = ActorNext(a);
    }
    return n;
}

/* Whether a live actor of a type exists. */
// FUNCTION: ABH 0x439c30
int ActorTypeAlive(unsigned int type)
{
    ACTOR *a;
    int ok;

    a = ActorFirst();
    while (a) {
        ok = 1;
        if (a->list != 4 && a->list != 2)
            ok = 0;
        if (a->state != 1)
            ok = 0;
        if (ok && a->type == type)
            return 1;
        a = ActorNext(a);
    }
    return 0;
}

/* Frees the removed actors and unlinks them. */
// FUNCTION: ABH 0x439cf0
void ActorPurge(void)
{
    ACTOR *a;
    ACTOR *n;
    ACTOR *nn;

    a = g_actorList;
    while (g_actorList && a->list == 8) {
        if (a == g_unk716345C)
            g_unk716345C = 0;
        a->list = 1;
        a = ActorNext(a);
        g_actorList = a;
    }
    if (!g_actorList)
        return;
    a = g_actorList;
    while (a->next != -1) {
        n = ActorNext(a);
        if (n->list == 8) {
            n->list = 1;
            if (n == g_unk716345C)
                g_unk716345C = 0;
            nn = ActorNext(n);
            if (nn)
                a->next = nn->index;
            else
                a->next = -1;
        } else {
            a = ActorNext(a);
        }
    }
}

/* Whether a live actor guards lockdown lock. */
// FUNCTION: ABH 0x439e30
int ActorLockdownAlive(int lock)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->def && a->def->lockdownId == lock && a->list == 4 && a->state == 1)
            return 1;
        a = ActorNext(a);
    }
    return 0;
}

// FUNCTION: ABH 0x439ed0
int ActorIdAlive(int id)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->unk00C == id && a->list == 4 && a->state == 1)
            return 1;
        a = ActorNext(a);
    }
    return 0;
}

// FUNCTION: ABH 0x439f60
ACTOR *ActorFreeSlot(void)
{
    int i;
    ACTOR *a;

    for (i = 0; i < 256; i++) {
        a = &g_actors[i];
        if (a->list == 1)
            return a;
    }
    DebugPrintf("ERROR: No available gameobjs!");
    return g_actors;
}

/* Links an actor at the head of the list. */
// FUNCTION: ABH 0x43a000
int ActorLink(ACTOR *a)
{
    ACTOR *head;

    head = g_actorList;
    if (head) {
        a->next = head->index;
        g_actorList = a;
    } else {
        a->next = -1;
        g_actorList = a;
    }
    a->list = 4;
    return 0;
}

// FUNCTION: ABH 0x43a080
ACTOR *ActorAlloc(int type)
{
    ACTOR *a;

    if (g_actorCount >= 256) {
        DebugPrintf("gameobj list full");
        return 0;
    }
    a = ActorFreeSlot();
    ActorInit(a, type);
    a->list = 2;
    ActorLink(a);
    return a;
}

/* ActorAlloc onto an existing body. */
// FUNCTION: ABH 0x43a110
ACTOR *ActorAllocBody(int type, BODY *body)
{
    ACTOR *a;

    if (g_actorCount >= 256) {
        DebugPrintf("gameobj list full");
        return 0;
    }
    a = ActorFreeSlot();
    ActorInitBody(a, type, body);
    a->list = 2;
    ActorLink(a);
    return a;
}

// FUNCTION: ABH 0x43a1b0
int ActorReset(void)
{
    int i;
    ACTOR *a;

    for (i = 0; i < 256; i++) {
        a = &g_actors[i];
        a->next = -1;
        a->list = 1;
        a->index = i;
    }
    g_actorList = 0;
    g_actorCount = 0;
    return 0;
}

// FUNCTION: ABH 0x43a260
ACTOR *ActorFirst(void)
{
    return g_actorList;
}

// FUNCTION: ABH 0x43a290
ACTOR *ActorNext(ACTOR *a)
{
    if (a->next == -1)
        return 0;
    return &g_actors[a->next];
}

/* Culling extents for the types that need other than the defaults. */
// FUNCTION: ABH 0x43a2f0
int ActorSetCull(ACTOR *a)
{
    switch (a->type) {
    case 0x40001:
    case 0x20008:
        a->unkA8 = 3.5f;
        break;
    case 0x2003A:
        a->unkA4 = 4.0f;
        a->unkA8 = 4.0f;
        break;
    case 0x40002:
    case 0x20007:
    case 0x2004D:
    case 0x2004E:
    case 0x2004F:
    case 0x2007F:
    case 0x20085:
    case 0x20086:
        a->unkA4 = 4.0f;
        a->unkA8 = 4.0f;
        break;
    case 0x200D1:
    case 0x201E5:
        a->unkA4 = 1000.0f;
        a->unkA8 = 1000.0f;
        break;
    case 0x201E6:
    case 0x200FE:
        a->unkAC = 100.0f;
        break;
    case 0x20140:
        a->unkAC = 100.0f;
        break;
    }
    return 0;
}

/* Remembers the position and angles as the base (PathAnimate). */
// FUNCTION: ABH 0x43a540
void ActorSaveBase(ACTOR *a)
{
    memcpy(&a->basePos, &a->pos, 0x24);
}

/* Resets an actor and sets it up by type class: a creature gets a new
 * body with its skins, a prop its model, a hierarchy its copy. */
// FUNCTION: ABH 0x43a5a0
void ActorInit(ACTOR *a, int type)
{
    int i;
    MESH *m;
    BODY *body;
    ACTOR_TYPE *t;
    ACTOR_INST *inst;
    HIER *h;
    BODY_PART *part;

    a->unk058 = 1;
    a->unk048 = 0;
    a->unk050 = 1;
    a->age = 0;
    a->parent = 0;
    a->pos.x = 0;
    a->pos.y = 0;
    a->pos.z = 0;
    a->ang.x = a->ang.y = a->ang.z = 0;
    a->scale[0] = a->scale[1] = a->scale[2] = 1.0f;
    a->unkA4 = 2.0f;
    a->unkA8 = 2.0f;
    a->unkAC = -2.0f;
    a->unk17C = 0;
    a->unk180 = a->pos.y;
    a->unk184 = 0;
    a->type = type;
    a->unk014 = type & 0xFF0000;
    a->unk020 = 0;
    a->unk00C = -1;
    a->pathT = 0;
    a->pathKeys = 0;
    a->onUpdate = 0;
    a->onShot = 0;
    a->onDraw = 0;
    a->unk5C4 = 0;
    a->onInit = 0;
    a->unk5E0 = 0;
    a->onTouch = 0;
    a->onDrawShadow = 0;
    a->onHitTest = 0;
    a->onEffect = 0;
    a->unk1AC = 0;
    a->moving = 0;
    a->unk194 = 0;
    a->vel.x = 0;
    a->vel.y = 0;
    a->vel.z = 0;
    a->unk140 = a->gravity = a->unk148 = 0;
    a->unk158 = a->unk15C = a->unk160 = 0;
    a->unk164 = a->unk168 = a->unk16C = 0;
    a->pathKeys = 0;
    a->health = 1.0f;
    a->unk12C = 0;
    a->unk1C8 = 0;
    a->unk1CC = 0;
    a->spin[0] = 0;
    a->spin[1] = 0;
    a->unk188 = 0.75f;
    a->channel = SoundNextChannel();
    a->unk198 = 0.3f;
    a->unk19C = a->unk198 * a->unk198;
    switch (a->unk014) {
    case 0x10000:
        t = &g_actorTypes[a->type & 0xFF];
        a->body = PoolAlloc(2, sizeof(BODY));
        body = a->body;
        body->actor = a;
        for (i = 0; i < 4; i++) {
            if (t->lodDist[i] != 0.0f)
                SkinAttach(body, t->skin + i, i, t->lodDist[i]);
        }
        body->shadow = 0;
        body->extra = 0;
        m = body->meshes[0];
        body->skel = PoolAlloc(2, m->bones * 64);
        body->ai.anim.quats = PoolAlloc(2, m->bones * 16);
        body->ai.anim.bonePos = PoolAlloc(2, m->bones * 12);
        body->ai.anim.fromQuats = PoolAlloc(2, m->bones * 16);
        body->ai.anim.toQuats = PoolAlloc(2, m->bones * 16);
        body->ai.anim.fromPos = PoolAlloc(2, m->bones * 12);
        body->ai.anim.toPos = PoolAlloc(2, m->bones * 12);
        body->boneData = PoolAlloc(2, m->bones * 0x60);
        body->parts = PoolAlloc(2, m->bones * 8);
        memcpy(body->boneData, body->meshes[0]->boneData, m->bones * 0x60);
        BodySetAnim(body, t->anim);
        body->ai.anim.unk04 = 1.0f;
        Unk4062B0(a, 0, 10.0f);
        BodyPose(body);
        body->unk268 = 0;
        body->unk258 = 0;
        body->ai.unk10 = 0.016666668f;
        body->ai.unk04 = 200.0f;
        body->ai.unk18 = 1.0f;
        body->ai.unk08 = 0;
        body->ai.waitLoops = 0;
        body->ai.unk11C = 0;
        body->ai.onPath = 0;
        body->ai.attackAnim = 0;
        body->ai.unk12C = 0;
        body->ai.unk128 = 0;
        body->ai.unk130 = 1;
        body->unk270 = 0;
        for (i = 0; i < m->bones; i++) {
            part = &body->parts[i];
            part->unk0 = 0;
            part->flash = 0;
        }
        Unk406AE0(body);
        body->ai.anim.rootHeight = 1;
        BodyCollInit(body, t->radius);
        body->coll.unk08 = t->unk1C;
        if (t->onDraw)
            a->onDraw = t->onDraw;
        else
            a->onDraw = ActorDrawCreature;
        a->onDrawShadow = ActorDrawShadow;
        if (t->onShot)
            a->onShot = t->onShot;
        else
            a->onShot = ActorShotBody;
        break;
    case 0x20000:
        inst = &a->inst;
        memset(inst, 0, sizeof(ACTOR_INST));
        inst->texFlags = 0;
        inst->actor = a;
        InstSetModel(inst, a->type);
        a->onUpdate = (void (*)(ACTOR *))PropMatrix;
        a->onDraw = PropDraw;
        a->onShot = ActorShotModel;
        a->onTouch = Unk456840;
        a->onHitTest = PropHitKnock;
        break;
    case 0x40000:
        a->hier = PoolAlloc(2, sizeof(HIER));
        h = a->hier;
        h->unk05C = 0;
        h->actor = a;
        HierCopy(h, a->type);
        a->onUpdate = (void (*)(ACTOR *))HierPose;
        a->onDraw = HierDraw;
        a->onShot = HierHitTest;
        a->onTouch = HierTouch;
        break;
    default:
        DebugPrintf("Unknown type in gameobj_init");
        break;
    }
    ActorSetCull(a);
}

/* ActorInit onto an existing body (or hierarchy, for class 0x40000). */
// FUNCTION: ABH 0x43afc0
void ActorInitBody(ACTOR *a, int type, void *data)
{
    int i;
    MESH *m;
    BODY *body;
    ACTOR_TYPE *t;
    ACTOR_INST *inst;
    HIER *h;
    BODY_PART *part;

    a->unk058 = 1;
    a->unk048 = 0;
    a->unk050 = 1;
    a->age = 0;
    a->parent = 0;
    a->pos.x = 0;
    a->pos.y = 0;
    a->pos.z = 0;
    a->ang.x = a->ang.y = a->ang.z = 0;
    a->scale[0] = a->scale[1] = a->scale[2] = 1.0f;
    a->unkA4 = 2.0f;
    a->unkA8 = 2.0f;
    a->unkAC = -2.0f;
    a->unk17C = 0;
    a->unk180 = a->pos.y;
    a->unk184 = 0;
    a->type = type;
    a->unk014 = type & 0xFF0000;
    a->unk020 = 0;
    a->unk00C = -1;
    a->pathT = 0;
    a->pathKeys = 0;
    a->onUpdate = 0;
    a->onShot = 0;
    a->onDraw = 0;
    a->unk5C4 = 0;
    a->onInit = 0;
    a->unk5E0 = 0;
    a->onTouch = 0;
    a->onDrawShadow = 0;
    a->onHitTest = 0;
    a->onEffect = 0;
    a->unk1AC = 0;
    a->moving = 0;
    a->unk194 = 0;
    a->vel.x = 0;
    a->vel.y = 0;
    a->vel.z = 0;
    a->unk140 = a->gravity = a->unk148 = 0;
    a->unk158 = a->unk15C = a->unk160 = 0;
    a->unk164 = a->unk168 = a->unk16C = 0;
    a->pathKeys = 0;
    a->health = 1.0f;
    a->unk12C = 0;
    a->unk1C8 = 0;
    a->unk1CC = 0;
    a->spin[0] = 0;
    a->spin[1] = 0;
    a->unk188 = 0.75f;
    a->channel = SoundNextChannel();
    a->unk198 = 0.3f;
    a->unk19C = a->unk198 * a->unk198;
    switch (a->unk014) {
    case 0x10000:
        t = &g_actorTypes[a->type & 0xFF];
        a->body = data;
        body = a->body;
        body->actor = a;
        for (i = 0; i < 4; i++) {
            if (t->lodDist[i] != 0.0f)
                SkinAttach(body, t->skin + i, i, t->lodDist[i]);
        }
        body->shadow = 0;
        body->extra = 0;
        m = body->meshes[0];
        memcpy(body->boneData, body->meshes[0]->boneData, m->bones * 0x60);
        BodySetAnim(body, t->anim);
        body->ai.anim.unk04 = 1.0f;
        Unk4062B0(a, 0, 10.0f);
        BodyPose(body);
        body->unk268 = 0;
        body->unk258 = 0;
        body->ai.unk10 = 0.016666668f;
        body->ai.unk04 = 200.0f;
        body->ai.unk18 = 1.0f;
        body->ai.unk08 = 0;
        body->ai.waitLoops = 0;
        body->ai.unk11C = 0;
        body->ai.onPath = 0;
        body->ai.attackAnim = 0;
        body->ai.unk12C = 0;
        body->ai.unk128 = 0;
        body->ai.unk130 = 1;
        body->unk270 = 0;
        for (i = 0; i < m->bones; i++) {
            part = &body->parts[i];
            part->unk0 = 0;
            part->flash = 0;
        }
        Unk406AE0(body);
        body->ai.anim.rootHeight = 1;
        body->coll.unk08 = t->unk1C;
        if (t->onDraw)
            a->onDraw = t->onDraw;
        else
            a->onDraw = ActorDrawCreature;
        a->onDrawShadow = ActorDrawShadow;
        if (t->onShot)
            a->onShot = t->onShot;
        else
            a->onShot = ActorShotBody;
        break;
    case 0x20000:
        inst = &a->inst;
        memset(inst, 0, sizeof(ACTOR_INST));
        inst->texFlags = 0;
        inst->actor = a;
        InstSetModel(inst, a->type);
        a->onUpdate = (void (*)(ACTOR *))PropMatrix;
        a->onDraw = PropDraw;
        a->onShot = ActorShotModel;
        a->onTouch = Unk456840;
        a->onHitTest = PropHitKnock;
        break;
    case 0x40000:
        a->hier = data;
        h = a->hier;
        h->unk05C = 0;
        h->actor = a;
        HierCopy(h, a->type);
        a->onUpdate = (void (*)(ACTOR *))HierPose;
        a->onDraw = HierDraw;
        a->onShot = HierHitTest;
        a->onTouch = HierTouch;
        break;
    default:
        DebugPrintf("Unknown type in gameobj_init");
        break;
    }
    ActorSetCull(a);
}

/* Removes the actors that have finished dying. */
// FUNCTION: ABH 0x43b880
void ActorRemoveDead(void)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->state == 4)
            ActorRemove(a);
        a = ActorNext(a);
    }
}

/* qsort order of the visible actors: two prop types first, children
 * before their parents, then far to near. */
// FUNCTION: ABH 0x43b8f0
int __cdecl ActorCompareDepth(const void *x, const void *y)
{
    ACTOR **pa;
    ACTOR **pb;

    pa = (ACTOR **)x;
    pb = (ACTOR **)y;
    if ((*pa)->type == 0x20031)
        return 1;
    if ((*pb)->type == 0x20031)
        return -1;
    if ((*pa)->type == 0x2018A)
        return 1;
    if ((*pb)->type == 0x2018A)
        return -1;
    if ((*pa)->parent == *pb)
        return 1;
    if ((*pb)->parent == *pa)
        return -1;
    if ((*pa)->viewPos.z > (*pb)->viewPos.z)
        return -1;
    if ((*pa)->viewPos.z < (*pb)->viewPos.z)
        return 1;
    return 0;
}

/* Collects and sorts the actors on screen; the first ten creatures get
 * full detail. Off-screen actors flagged unk020 are removed. */
// FUNCTION: ABH 0x43ba30
void ActorSortVisible(void)
{
    ACTOR *a;
    int n;
    BODY *body;
    MESH *m;

    g_visCount = 0;
    a = ActorFirst();
    while (a) {
        a->unk04C = 0;
        a->lod = 0;
        if (a->unk058 && !ActorCulled(a)) {
            a->unk04C = 1;
            if (g_unk71638DC == a) {
                g_unk71638DC = 0;
                g_unk71638E0 = 0;
            }
            g_visActors[g_visCount] = a;
            g_visCount++;
        } else if (a->unk020) {
            ActorRemove(a);
        }
        a = ActorNext(a);
    }
    if (g_visCount)
        qsort(g_visActors, g_visCount, 4, ActorCompareDepth);
    a = ActorFirst();
    n = 0;
    while (a) {
        if (a->unk04C && a->type == 0x10000) {
            if (n < 10) {
                g_nearCreatures[n] = a;
                n++;
            } else {
                a->lod = 0;
            }
        }
        if (a->unk04C && a->type == 0x10001) {
            body = a->body;
            m = body->meshes[0];
            a->lod = 0;
        }
        a = ActorNext(a);
    }
    if (n)
        CreatureLodPick(g_nearCreatures, n);
}

/* Draws the shadows, then the visible actors. */
// FUNCTION: ABH 0x43bc60
void ActorDrawVisible(void)
{
    int i;
    ACTOR *a;
    VEC3 color;

    color.x = 0;
    color.y = 1.0f;
    color.z = 0;
    if (!g_visionTex) {
        for (i = 0; i < g_visCount; i++) {
            a = g_visActors[i];
            if (a->onDrawShadow && !a->unk1C8)
                a->onDrawShadow(a);
        }
    }
    for (i = 0; i < g_visCount; i++) {
        a = g_visActors[i];
        if (a->onDraw)
            a->onDraw(a);
        if (a == g_unk716345C && (g_unk71637D0 & 0x10))
            DebugSphere(&a->pos, 0.1f, &color);
        DebugDrawActor(a);
    }
}

/* Debug panel for the picked actor. */
// FUNCTION: ABH 0x43bdd0
void ActorDebugInfo(void)
{
    ACTOR *a;

    a = g_unk716345C;
    if (!a)
        return;
    DebugTitle("GAMEOBJ");
    sprintf(g_tmpStr, "ID:%08X  %s", a->type, a->def->name);
    DebugLine(g_tmpStr);
    sprintf(g_tmpStr, "X:%.3f Y:%.3f Z:%.3f", a->pos.x, a->pos.y, a->pos.z);
    DebugLine(g_tmpStr);
    if (a->pathKeys) {
        sprintf(g_tmpStr, "%s %f", a->def->path, 100.0f * a->pathT / a->pathEnd);
        DebugLine(g_tmpStr);
    } else {
        sprintf(g_tmpStr, "ROTY:%.3f", a->ang.y);
        DebugLine(g_tmpStr);
    }
}

/* Editor: picks an actor and sends its spawn record to the tool. */
// FUNCTION: ABH 0x43bf50
void ActorPick(ACTOR *a)
{
    g_debugFlags |= 0x80000;
    g_unk716345C = a;
    PugSend(0x13, 0x2E4, (char *)a->def);
}

// FUNCTION: ABH 0x43bfc0
void ActorPickToggle(void)
{
    DebugFlagToggle(0x13);
    if (g_debugFlags & 0x80000)
        ActorPick(ActorFirst());
    else
        g_unk716345C = 0;
}

// FUNCTION: ABH 0x43c040
void ActorPickNext(int unused)
{
    ACTOR *a;

    a = g_unk716345C;
    if (!a)
        return;
    a = ActorNext(a);
    if (!a)
        a = ActorFirst();
    g_unk716345C = a;
}

// FUNCTION: ABH 0x43c0c0
void ActorPickId(int id)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->unk00C == id) {
            ActorPick(a);
            break;
        }
        a = ActorNext(a);
    }
}

/* Moves the picked actor to its (edited) spawn record and sends it. */
// FUNCTION: ABH 0x43c140
void ActorApplyDef(void)
{
    ACTOR *a;

    a = g_unk716345C;
    if (!a)
        return;
    a->pos.x = a->def->pos.x;
    a->pos.y = a->def->pos.y;
    a->pos.z = a->def->pos.z;
    a->ang.x = a->def->ang.x;
    a->ang.y = a->def->ang.y;
    a->ang.z = a->def->ang.z;
    ActorSaveBase(a);
    PugSend(0x13, 0x2E4, (char *)a->def);
}

/* Editor: moves the picked actor along the camera axes. */
// FUNCTION: ABH 0x43c220
void ActorMoveView(float x, float y, float z)
{
    ACTOR *a;
    VEC3 v;
    VEC3 w;

    a = g_unk716345C;
    if (!a)
        return;
    v.x = x;
    v.y = y;
    v.z = z;
    MatTransform(&v, g_unk71636FC, &w);
    a->def->pos.x = w.x + a->def->pos.x;
    a->def->pos.y = w.y + a->def->pos.y;
    a->def->pos.z = w.z + a->def->pos.z;
    ActorApplyDef();
}

// FUNCTION: ABH 0x43c2f0
void ActorRotate(float x, float y, float z)
{
    ACTOR *a;

    a = g_unk716345C;
    if (!a)
        return;
    a->def->ang.x = x + a->def->ang.x;
    a->def->ang.y = y + a->def->ang.y;
    a->def->ang.z = z + a->def->ang.z;
    ActorApplyDef();
}

// FUNCTION: ABH 0x43c3a0
void ActorClearRot(void)
{
    ACTOR *a;

    a = g_unk716345C;
    if (!a)
        return;
    a->def->ang.x = 0;
    a->def->ang.y = 0;
    a->def->ang.z = 0;
    ActorApplyDef();
}

/* Editor: drops the picked actor onto the ground below. */
// FUNCTION: ABH 0x43c420
void ActorDropDown(void)
{
    ACTOR *a;
    VEC3 dir;
    VEC3 hit;
    VEC3 normal;

    a = g_unk716345C;
    if (!a)
        return;
    dir.x = 0;
    dir.y = -100.0f;
    dir.z = 0;
    if (ChunkRay(&a->pos, &dir, &hit, &normal)) {
        a->def->pos.x = hit.x;
        a->def->pos.y = hit.y;
        a->def->pos.z = hit.z;
        ActorApplyDef();
    }
}

/* Editor: lifts the picked actor to the ceiling above. */
// FUNCTION: ABH 0x43c4e0
void ActorDropUp(void)
{
    ACTOR *a;
    VEC3 dir;
    VEC3 hit;
    VEC3 normal;

    a = g_unk716345C;
    if (!a)
        return;
    dir.x = 0;
    dir.y = 100.0f;
    dir.z = 0;
    if (ChunkRay(&a->pos, &dir, &hit, &normal)) {
        a->def->pos.x = hit.x;
        a->def->pos.y = hit.y;
        a->def->pos.z = hit.z;
        ActorApplyDef();
    }
}

/* Editor: times the picked actor's spawn to its path. */
// FUNCTION: ABH 0x43c5a0
void ActorFitPath(void)
{
    ACTOR *a;

    a = g_unk716345C;
    if (!a)
        return;
    a->def->time = SceneGetUnk4C(a->def->path);
    a->def->endTime = a->def->time + (SceneGetCountB(a->def->path) - 1) + 1000.0f;
    ActorApplyDef();
}

/* Editor: left drag moves the picked actor across the view, middle drag
 * moves it up and down, right drag turns it, left and middle together
 * tilt it. */
// FUNCTION: ABH 0x43c660
void ActorMouse(MOUSE *m)
{
    float move;
    float rot;
    float dx;
    float dy;
    ACTOR *a;
    VEC3 v;

    a = g_unk716345C;
    if (!a)
        return;
    MatTransform(&a->pos, g_unk716363C, &v);
    move = 0.02f;
    rot = 0.01f;
    dx = m->prevX - m->x;
    dy = m->prevY - m->y;
    if (m->left & m->middle) {
        if (fabs(dx) > fabs(dy))
            dy = 0;
        else
            dx = 0;
        ActorRotate(dx * rot, 0, 0);
        ActorRotate(0, 0, dy * rot);
    } else if (m->left) {
        ActorMoveView(-dx * move, 0, 0);
        ActorMoveView(0, 0, dy * move);
    } else if (m->middle) {
        ActorMoveView(0, -dy * move, 0);
    } else if (m->right) {
        ActorRotate(0, -dx * rot, 0);
    }
}

/* Whether an actor passes an editor list filter: a type (top bit set) or
 * one of the filter bits. */
// FUNCTION: ABH 0x43c840
int ActorFilter(ACTOR *a, unsigned int filter)
{
    unsigned int type;

    if (filter & 0x80000000) {
        type = filter & 0x7FFFFFFF;
        if (a->type == type)
            return 1;
        return 0;
    }
    switch (filter) {
    case 1:
        if (a->parent)
            return 0;
        return 1;
    case 2:
        if (a->unk014 == 0x10000)
            return 1;
        return 0;
    case 4:
        if (a->unk014 == 0x20000)
            return 1;
        return 0;
    case 8:
        return 1;
    case 16:
        if (a->type == 0x10000)
            return 1;
        if (a->type == 0x10010)
            return 1;
        return 0;
    case 32:
        if (a->type == 0x10004)
            return 1;
        if (a->type == 0x10005)
            return 1;
        if (a->type == 0x10009)
            return 1;
        if (a->type == 0x1000A)
            return 1;
        return 0;
    case 64:
        if (a->unk04C)
            return 1;
        return 0;
    case 128:
        if (a == g_unk716345C)
            return 1;
        return 0;
    }
    return 0;
}

/* Editor: ids of the actors passing a filter. */
// FUNCTION: ABH 0x43cb10
void ActorListIds(char **data, int *count, unsigned int filter)
{
    ACTOR *a;
    int n;

    a = ActorFirst();
    *data = (char *)g_actorIds;
    n = 0;
    while (a) {
        if (ActorFilter(a, filter)) {
            g_actorIds[n] = a->unk00C;
            n++;
        }
        a = ActorNext(a);
    }
    *count = n;
}

/* Editor: gives the picked actor's spawn record another type and has it
 * respawned. */
// FUNCTION: ABH 0x43cbd0
void ActorRetype(int type)
{
    ACTOR *a;
    ACTOR_DEF *d;

    if (!g_unk716345C)
        return;
    a = g_unk716345C;
    d = a->def;
    d->type = type;
    g_spawnUnk44 = (int)d;
    ActorRemove(a);
}