/*
 * dburster.c - the dragon's escort (type 0x1000F): a small flyer that comes
 * in with the Alien Dragon on its own path and dives at the camera. It
 * bursts into pieces when shot, and on reaching the camera it hits the
 * player and is gone. The dragon keeps count of its escorts (DragonEscortSet,
 * DragonEscortIn). Its AI state machine is dburster_ai.
 *
 * Original object boundaries: functions 0x40CCE0..0x40D6DF, constants
 * 0x51122C..0x51127F (the strings, then 3.5), data 0x517F58..0x517FB7 (its
 * one animation range, then 0x14 unreferenced zero bytes).
 */
#include <stdlib.h>
#include "abh.h"

/* Where bone n sits, from its matrix. */
#define BONE(n) ((VEC3 *)&body->skel->bones[n][12])

// GLOBAL: ABH 0x517f58
QANIM g_dbursterAnims[1] = {
    { "DBFLY", 0, 0, 25.0f },
};

// FUNCTION: ABH 0x40cce0
QANIM *DbursterAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 1; i++) {
        q = &g_dbursterAnims[i];
        if (*(int *)q->name == id)
            return &g_dbursterAnims[i];
    }
    DebugPrintf("Unresolved animation for dburster");
    return g_dbursterAnims;
}

/* Flies; follows its path when it has one, otherwise waits for the dragon
 * to send it in. */
// FUNCTION: ABH 0x40cd80
int DbursterInit(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    Unk4062B0(a, 0, 26.0f);
    if (a->def->pathData) {
        PathStart(a, a->def->path);
        AiSetState(ai, 0x401);
    } else {
        AiSetState(ai, 0x406);
    }
    return 0;
}

/* The player's shot: a sphere round the root. */
// FUNCTION: ABH 0x40ce40
int DbursterShot(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;

    body = a->body;
    if (SegSphere(&p->gunPos, &p->aimEnd, &body->skel->pos, 0.5f)) {
        hit->actor = a;
        hit->part = 0;
        return 1;
    }
    return 0;
}

/* Nothing calls it. */
// FUNCTION: ABH 0x40cef0
int DbursterDie(ACTOR *a)
{
    BODY *body;
    int r;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->state = 4;
    Unk406990(a);
    AiSetState(ai, 0xF01);
    r = rand() % 2;
    return 0;
}

/* Nothing calls it. */
// FUNCTION: ABH 0x40cf90
int DbursterNop(ACTOR *a)
{
    return 0;
}

/* Bursts into pieces at its bones; the hit effect points along dir unless
 * quiet. */
// FUNCTION: ABH 0x40cfc0
void DbursterBurst(ACTOR *a, VEC3 *dir, int quiet)
{
    BODY *body;
    AI_CTRL *ai;

    if (a->state & 6)
        return;
    body = a->body;
    ai = &body->ai;
    SoundPlay3D(Unk4977F0(2) + 0x75, -1, 0, 1.0f, 1.0f, a->pos);
    a->state = 4;
    if (!quiet)
        HitFxAdd(&a->pos, dir);
    PieceSpawn(1, BONE(0), &g_unkA05728, 0x2016D, 1);
    PieceSpawn(1, BONE(8), &g_unkA05728, 0x2016E, 1);
    PieceSpawn(1, BONE(5), &g_unkA05728, 0x2016D, 1);
    PieceSpawn(1, BONE(7), &g_unkA05728, 0x2016E, 1);
    PieceSpawn(1, BONE(1), &g_unkA05728, 0x2016D, 1);
    PieceSpawn(1, BONE(3), &g_unkA05728, 0x2016E, 1);
    PieceSpawn(1, BONE(18), &g_unkA05728, 0x2016F, 1);
    AiSetState(ai, 0xF01);
}

/* Caught in a blast: drops a pickup and bursts, wherever the blast is.
 * Nothing calls it. */
// FUNCTION: ABH 0x40d200
int DbursterHitTest(ACTOR *a, VEC3 *p, float radius)
{
    BODY *body;
    int r;
    VEC3 pos;

    r = rand() % 2;
    if (a->state & 6)
        return 0;
    body = a->body;
    a->health = 0;
    pos.x = (double)BONE(8)->x;
    pos.y = (double)BONE(8)->y;
    pos.z = (double)BONE(8)->z;
    DragonDrop(pos);
    PlayerScore(a->owner, 0x11);
    DbursterBurst(a, &a->pos, 1);
    return 0;
}

/* Shot: drops a pickup and bursts. */
// FUNCTION: ABH 0x40d320
int DbursterTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    VEC3 pos;

    if (a->state & 6)
        return 0;
    body = a->body;
    a->health = 0;
    pos.x = (double)BONE(8)->x;
    pos.y = (double)BONE(8)->y;
    pos.z = (double)BONE(8)->z;
    DragonDrop(pos);
    PlayerScore(p, 0x11);
    DbursterBurst(a, &p->aimDir, 0);
    return 0;
}

// FUNCTION: ABH 0x40d430
int DbursterUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;
    VEC3 cam;

    body = a->body;
    ai = &body->ai;
    switch (ai->state) {
    case 1:
        AiSetState(ai, 0x401);
        break;
    case 0x200:
        break;
    case 0x401:
        /* on its own path: strikes once it is close */
        CamGetPos(&cam);
        PathSync(a);
        if (VecDist(&a->pos, &cam) < 3.5f)
            AiSetState(ai, 0x300);
        break;
    case 0x406:
        /* waiting for the dragon */
        if (PathUpdateSpeed(a))
            DragonEscortIn(a);
        break;
    case 0x405:
        /* on the dragon's escort path */
        CamGetPos(&cam);
        if (PathUpdateSpeed(a) || VecDist(&a->pos, &cam) < 1.0f)
            AiSetState(ai, 0x300);
        break;
    case 0x300:
        SoundPlay3D(Unk4977F0(2) + 0x83, -1, 0, 1.0f, 1.0f, a->pos);
        a->prey = PlayerNextAlive(a);
        ActorHitPlayer(a, 9999.0f, 8);
        AiSetState(ai, 0xE01);
        break;
    case 0xE01:
        AiSetState(ai, 0xF01);
        break;
    case 0xF01:
        DragonEscortSet(a, 1);
        ActorRemove(a);
        break;
    default:
        DebugPrintf("dburster_ai: bad ai state 0x%08X", ai->state);
    }
    return 0;
}
