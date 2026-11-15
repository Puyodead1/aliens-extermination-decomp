/*
 * apc.c - the APC (type 0x40002), a hierarchy (hier.c) that rocks into
 * place and then keeps its guns (nodes 1 and 3) turned on the camera. Its
 * AI state machine prints "gunbase_ai" (the code was copied from
 * gunbase.c) and the attract-mode ride prints "apc_ai".
 *
 * Original object boundaries: functions 0x407930..0x407F7F, constants
 * 0x51103C..0x5110AF (the strings and floats; 0.0 is pooled with an earlier
 * copy); no data.
 */
#include "abh.h"

/* Turns node n towards the camera. */
#define APC_AIM(n)                                      \
    node = &h->nodes[n];                                \
    dir.x = cam.x - node->matrix[12];                   \
    dir.y = cam.y - node->matrix[13] - 0.4f;            \
    dir.z = cam.z - node->matrix[14];                   \
    VecNormalize((float *)&dir);                        \
    DirToAngles(&ang, &dir);                            \
    node->angOfs.x = ang.x;                             \
    node->angOfs.y = ang.y;                             \
    node->angOfs.z = ang.z

// FUNCTION: ABH 0x407930
int ApcInit(ACTOR *a)
{
    HIER *h;
    AI_CTRL *ai;

    h = a->hier;
    ai = &h->ai;
    ai->unk134 = 0;
    h->ai.state = 0x200;
    return 0;
}

/* The player's shot: the hit effect, and dead once its health is gone.
 * Nothing calls it. */
// FUNCTION: ABH 0x4079a0
int ApcShot(ACTOR *a, PLAYER *p)
{
    HIER *h;

    h = a->hier;
    PfxPlayHit(2, &p->shot);
    if (a->state != 1)
        return 0;
    if (a->health <= 0)
        a->state = 4;
    return 0;
}

// FUNCTION: ABH 0x407a40
int ApcUpdate(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    AI_CTRL *ai;
    VEC3 cam;
    VEC3 dir;
    VEC3 ang;

    h = a->hier;
    ai = &h->ai;
    CamGetPos(&cam);
    switch (ai->state) {
    case 1:
        /* rocks to a stop */
        ai->unk134++;
        if (ai->unk134 <= 35) {
            a->ang.y += 0.182f;
            a->pos.y += 0.103;
        } else if (ai->unk134 <= 65) {
            a->ang.y -= 0.0029f;
            a->pos.y -= 0.0014;
        } else if (ai->unk134 <= 80) {
            a->pos.y += 0.004;
        } else {
            ai->unk134 = 0;
            AiSetState(ai, 0x502);
        }
        break;
    case 0x200:
        break;
    case 0x502:
        APC_AIM(1);
        ai->unk134++;
        if (ai->unk134 > 180)
            ai->unk134 = 0;
        break;
    case 0x300:
        a->prey = PlayerNextAlive(a);
        ActorHitPlayer(a, 99999.9f, 6);
        ai->unk134 = 0;
        AiSetState(ai, 0x502);
        break;
    case 0xD01:
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("gunbase_ai: bad ai state");
    }
    APC_AIM(1);
    APC_AIM(3);
    HierPose(a);
    return 0;
}

/* Rides its path (attract mode, prop.c). */
// FUNCTION: ABH 0x407e70
int ApcRide(ACTOR *a)
{
    HIER *h;
    AI_CTRL *ai;
    VEC3 cam;

    h = a->hier;
    ai = &h->ai;
    CamGetPos(&cam);
    switch (ai->state) {
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x200:
        break;
    case 0xD01:
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("apc_ai: bad ai state");
    }
    PathSync(a);
    a->pos.y -= 1.4f;
    HierPose(a);
    return 0;
}
