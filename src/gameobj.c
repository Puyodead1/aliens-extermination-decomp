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

// GLOBAL: ABH 0x69423c0
ACTOR g_actors[256];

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
void ActorHitTestAll(VEC3 *pos, PLAYER *owner, float radius)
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
    Unk431370(a);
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
