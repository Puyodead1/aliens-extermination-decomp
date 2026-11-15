/*
 * bursty.c - the chestburster (type 0x10006): bursts out of a victim's
 * chest (victim.c), either biting at the chest or crawling out and leaping
 * at the screen, and hits the player when it lands there. Its AI state
 * machine is bursty_ai, driven by bursty_script. The code is a sibling of
 * huggy.c.
 *
 * Original object boundaries: functions 0x407F80..0x409CDF, constants
 * 0x5110B0..0x511147, data 0x517A30..0x517D67 (its nine animation ranges,
 * then 0x8C unreferenced zero bytes).
 */
#include "abh.h"

#define BONE(n) ((VEC3 *)&body->skel->bones[n][12])

/* Lost from view: parked idle in debug mode (g_debugFlags 0x20000),
 * otherwise removed. */
#define BURSTY_LOST(a, ai)                              \
    if (g_debugFlags & 0x20000) {                       \
        AiSetState(ai, 0x200);                          \
        (ai)->unkA4 = 0;                                \
        AnimPlay(a, 582.0f, 682.0f);                   \
        return 0;                                       \
    }                                                   \
    ActorRemove(a);                                     \
    return 0

/* The pieces it bursts into. */
#define BURSTY_PIECES()                                         \
    PieceSpawn(1, BONE(13), &g_unkA05728, 0x201A5, 1);          \
    PieceSpawn(1, BONE(10), &g_unkA05728, 0x201A4, 1);          \
    PieceSpawn(1, BONE(11), &g_unkA05728, 0x201A3, 1);          \
    PieceSpawn(1, BONE(8), &g_unkA05728, 0x201A4, 1);           \
    PieceSpawn(1, BONE(9), &g_unkA05728, 0x201A3, 1);           \
    PieceSpawn(1, BONE(1), &g_unkA05728, 0x201A3, 1);           \
    PieceSpawn(1, BONE(2), &g_unkA05728, 0x201A4, 1);           \
    PieceSpawn(1, BONE(3), &g_unkA05728, 0x201A3, 1);           \
    PieceSpawn(1, BONE(4), &g_unkA05728, 0x201A4, 1);           \
    PieceSpawn(1, BONE(5), &g_unkA05728, 0x201A3, 1)

/* Animation ranges, looked up by BurstyAnimFind. */
// GLOBAL: ABH 0x517a30
QANIM g_burstyAnims[9] = {
    { "001_CRAWL", 0, 0, 50.0f },
    { "002_BITE1", 51.0f, 51.0f, 76.0f },
    { "004_BITE3", 77.0f, 77.0f, 102.0f },
    { "005_BITE4", 103.0f, 103.0f, 128.0f },
    { "007_CHESTCOMEOUT1", 129.0f, 129.0f, 329.0f },
    { "009_CRAWL2", 330.0f, 330.0f, 380.0f },
    { "010_IDLE2", 381.0f, 381.0f, 581.0f },
    { "011_IDLE", 582.0f, 582.0f, 682.0f },
    { "017_HISS", 683.0f, 683.0f, 883.0f },
};

// FUNCTION: ABH 0x407f80
QANIM *BurstyAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 9; i++) {
        q = &g_burstyAnims[i];
        if (*(int *)q->name == id)
            return &g_burstyAnims[i];
    }
    DebugPrintf("Unresolved animation for bursty");
    return g_burstyAnims;
}

/* Picks its prey and aims at a point 2.5 in front of the camera. */
// FUNCTION: ABH 0x408020
int BurstyAim(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 fwd;

    body = a->body;
    ai = &body->ai;
    ActorCheckPrey(a);
    fwd.x = 0;
    fwd.y = 0;
    fwd.z = 2.5f;
    CamAlongDir(&ai->target, &fwd);
    ai->target.y = 0;
    return 0;
}

/* A bite at the screen; gone once it is out of view. */
// FUNCTION: ABH 0x4080d0
int BurstyBite(ACTOR *a)
{
    VEC3 scr;
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    SoundPlay3D(Unk4977F0(2) + 0x83, -1, 0, 1.0f, 1.0f, a->pos);
    ActorHitPlayer(a, 10.0f, 8);
    CamWorldToScreen(&body->skel->pos, &scr);
    if (scr.x < 0 || scr.x > 800.0f || scr.y < 0 || scr.y > 600.0f) {
        BURSTY_LOST(a, ai);
    }
    return 0;
}

/* End of the leap: hits the player if it landed on the screen, and is gone
 * either way. */
// FUNCTION: ABH 0x408260
int BurstyLand(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 scr;

    body = a->body;
    ai = &body->ai;
    CamWorldToScreen(&body->skel->pos, &scr);
    if (scr.x < 0 || scr.x > 800.0f || scr.y < 0 || scr.y > 600.0f) {
        BURSTY_LOST(a, ai);
    }
    if (!a->unk04C) {
        BURSTY_LOST(a, ai);
    }
    if (ActorHitPlayer(a, 2.5f, 8)) {
        SoundPlay3D(Unk4977F0(2) + 0x7E, -1, 0, 1.0f, 1.0f, a->pos);
        if (g_debugFlags & 0x20000) {
            AiSetState(ai, 0x200);
            ai->unkA4 = 0;
            AnimPlay(a, 582.0f, 682.0f);
            return 0;
        }
        ActorRemove(a);
    } else {
        if (g_debugFlags & 0x20000) {
            AiSetState(ai, 0x200);
            ai->unkA4 = 0;
            AnimPlay(a, 582.0f, 682.0f);
            return 0;
        }
        ActorRemove(a);
    }
    return 0;
}

/* Leaps from where it is at the point in front of the camera. */
// FUNCTION: ABH 0x408520
int BurstyLeap(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    BurstyAim(a);
    SoundPlay3D(Unk4977F0(2) + 0x83, -1, 0, 1.0f, 1.0f, a->pos);
    AiSetState(ai, 0x301);
    AttackPoint(a, &ai->target, 2.0f);
    AnimSetThen(a, 77.0f, 102.0f, BurstyLand);
    body->ai.jumpFrom.x = a->pos.x;
    body->ai.jumpFrom.y = a->pos.y;
    body->ai.jumpFrom.z = a->pos.z;
    return 0;
}

/* Crawls towards its target (state 0x502). */
// FUNCTION: ABH 0x408660
int BurstyCrawl(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x502);
    AnimPlay(a, 330.0f, 380.0f);
    return 0;
}

/* Comes out of the chest at pos and then leaps. The camera-ward step it
 * works out and dir are not used. */
// FUNCTION: ABH 0x4086e0
int BurstyEmerge(ACTOR *a, VEC3 *pos, VEC3 *dir)
{
    BODY *body;
    VEC3 cam;
    VEC3 v;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    CamGetPos(&cam);
    v.x = cam.x - a->pos.x;
    v.y = 0;
    v.z = cam.z - a->pos.z;
    if (VecLength((float *)&v) > 0.04f)
        VecSetLength((float *)&v, 0.04f);
    a->unk194 = 0;
    a->pos.x = pos->x;
    a->pos.y = pos->y;
    a->pos.z = pos->z;
    AnimPlayThen(a, 129.0f, 329.0f, BurstyLeap);
    AiSetState(ai, 0x501);
    a->parent = 0;
    return 0;
}

/* Stays in the chest at pos, biting. dir is not used. */
// FUNCTION: ABH 0x408820
int BurstyEmergeBite(ACTOR *a, VEC3 *pos, VEC3 *dir)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->pos.x = pos->x;
    a->pos.y = pos->y;
    a->pos.z = pos->z;
    AnimPlay(a, 51.0f, 128.0f);
    AiSetState(ai, 0x303);
    a->parent = 0;
    return 0;
}

/* Script command 0xB: drops to the ground (state 0x505). */
// FUNCTION: ABH 0x4088e0
int BurstyDrop(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->vel.x = 0;
    a->vel.y = 0;
    a->vel.z = 0;
    a->unk140 = 0;
    a->gravity = -0.005f;
    a->unk148 = 0;
    a->unk194 = 0;
    a->moving = 1;
    AiSetState(ai, 0x505);
    return 0;
}

// FUNCTION: ABH 0x4089d0
int BurstyInit(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    BurstyAim(a);
    AnimSet(a, 582.0f, 682.0f);
    BodyPose(body);
    ai->unk10 = 0.1f;
    return 0;
}

// FUNCTION: ABH 0x408a70
int BurstyDie(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->state = 4;
    AnimStop(a);
    AiSetState(ai, 0xF01);
    ActorRemove(a);
    return 0;
}

/* Caught in a blast within radius: bursts into pieces. */
// FUNCTION: ABH 0x408b00
int BurstyHitTest(ACTOR *a, VEC3 *p, float radius)
{
    BODY *body;
    AI_CTRL *ai;
    float d;

    body = a->body;
    ai = &body->ai;
    if (a->state != 1)
        return 0;
    if ((d = VecDist(&body->skel->pos, p)) > radius)
        return 0;
    SoundPlay3D(Unk4977F0(2) + 0x85, -1, 0, 1.0f, 1.0f, a->pos);
    a->state = 2;
    AnimStop(a);
    AiSetState(ai, 0xE01);
    PlayerScore(a->owner, 8);
    BURSTY_PIECES();
    ActorRemove(a);
    return 0;
}

/* Shot: bursts into pieces. */
// FUNCTION: ABH 0x408e10
int BurstyTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    AI_CTRL *ai;

    if (a->state != 1)
        return 0;
    SoundPlay3D(Unk4977F0(2) + 0x85, -1, 0, 1.0f, 1.0f, a->pos);
    PlayerScore(p, 8);
    body = a->body;
    ai = &body->ai;
    a->state = 2;
    AiSetState(ai, 0xE01);
    HitFxAdd(&a->pos, &p->aimDir);
    BURSTY_PIECES();
    ActorRemove(a);
    return 0;
}

/* Runs the chestburster's script; see WarriorScript for the format. */
// FUNCTION: ABH 0x409100
int BurstyScript(ACTOR *a)
{
    unsigned int cmd;
    unsigned int p1;
    unsigned int p2;
    int nargs;
    float t;
    BODY *body;
    AI_CTRL *ai;
    QANIM *q;
    int cont;
    int resumed;

    cont = 1;
    resumed = 0;
    if (g_debugFlags & 0x100000)
        return 0;
    body = a->body;
    ai = &body->ai;
    if (!ai->unkA4)
        return 0;
    if (ai->waitLoops) {
        if (ai->anim.loops < ai->waitLoops)
            return 0;
        ai->waitLoops = 0;
        resumed = 1;
    }
    cmd = *ai->script;
    nargs = (cmd & 0xF0000) >> 16;
    p1 = ai->script[1];
    if (nargs >= 2)
        p2 = ai->script[2];
    if (!resumed) {
        switch (cmd) {
        case 0:
            ai->unkA4 = 0;
            cont = 0;
            break;
        case 2:
            ai->unkA4 = 0;
            cont = 0;
            BurstyCrawl(a);
            break;
        case 3:
            if (g_debugFlags & 0x20000) {
                AiSetState(ai, 0x200);
                ai->unkA4 = 0;
                AnimPlay(a, 582.0f, 682.0f);
                return 0;
            }
            ai->unkA4 = 0;
            ActorRemove(a);
            return 0;
        case 0xB:
            BurstyDrop(a);
            break;
        case 1:
            AnimPlayKeep(a, 582.0f, 682.0f);
            AiSetState(ai, 0x200);
            ai->unkA4 = 0;
            cont = 0;
            break;
        case 0x10020:
            PathStart(a, a->def->paths[p1]);
            BodyPose(body);
            break;
        case 0x21:
            a->pathSpeed = 0.1f;
            AiSetState(ai, 0x408);
            AnimPlay(a, 0, 50.0f);
            break;
        case 0x10100:
            if ((int)((t = a->pathT / a->pathEnd) * 100.0f) < (int)p1)
                cont = 0;
            break;
        case 0x101:
            if (ai->anim.loops < 1)
                cont = 0;
            break;
        case 0x10030:
            AiSetState(ai, 0x600);
            q = BurstyAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            break;
        case 0x10033:
            q = BurstyAnimFind(p1);
            AnimSetHold(a, q->start, q->end);
            BodyPose(body);
            break;
        case 0x20032:
            q = BurstyAnimFind(p2);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = p1;
            return 1;
        case 0x10031:
            q = BurstyAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = 1;
            return 1;
        default:
            DebugPrintf("unknown command in bursty_script");
            ai->unkA4 = 0;
            break;
        }
    }
    if (cont) {
        nargs++;
        ai->script = ai->script + nargs;
        BurstyScript(a);
    }
    return 1;
}

// FUNCTION: ABH 0x409680
int BurstyUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    float d;
    VEC3 v;
    VEC3 scr;
    BODY *body;

    body = a->body;
    ai = &body->ai;
    if (a->state != 1)
        return 0;
    BurstyScript(a);
    switch (ai->state) {
    case 0x505:
        /* dropping: settles, then hisses and crawls */
        a->ang.x *= 0.8f;
        a->ang.z *= 0.8f;
        ActorTurnTo(a, &ai->target, 0.05235988f);
        if (a->unk194 >= 1 || !a->moving) {
            a->vel.x *= 0.2f;
            a->vel.y *= 0.2f;
            a->vel.z *= 0.2f;
            AiSetState(ai, 0x205);
            AnimPlayThen(a, 683.0f, 883.0f, BurstyCrawl);
        }
        break;
    case 0x501:
        break;
    case 0x205:
        ActorTurnTo(a, &ai->target, 0.05235988f);
        break;
    case 0x502:
        AttackPointLevel(a, &ai->target, 1.1f);
        d = VecDist(&a->pos, &ai->target);
        ActorTurnTo(a, &ai->target, 0.08726646f);
        if (d > 4.0f) {
            if (ActorWalkTo(a, &ai->target, ai->unk10) == 0.0f) {
                if (a->unk12C > 60)
                    ActorMoveTo(a, &ai->target, ai->unk10);
                AnimPlayKeep(a, 381.0f, 581.0f);
            } else {
                AnimPlayKeep(a, 330.0f, 380.0f);
            }
        } else {
            BurstyLeap(a);
        }
        break;
    case 0x301:
        d = (d = 102.0f - body->ai.anim.frame) / 25.0f;
        v.x = body->ai.target.x - body->ai.jumpFrom.x;
        v.y = body->ai.target.y - body->ai.jumpFrom.y;
        v.z = body->ai.target.z - body->ai.jumpFrom.z;
        v.x = v.x * d;
        v.y = v.y * d;
        v.z = v.z * d;
        a->pos.x = body->ai.target.x - v.x;
        a->pos.y = body->ai.target.y - v.y;
        a->pos.z = body->ai.target.z - v.z;
        ActorFaceCamera(a);
        break;
    case 0x302:
        if (!a->unk04C) {
            BURSTY_LOST(a, ai);
        }
        CamWorldToScreen(&a->pos, &scr);
        if (scr.y < -400.0f || scr.y > 1000.0f || scr.x < -400.0f || scr.x > 1200.0f) {
            BURSTY_LOST(a, ai);
        }
        ActorFaceCamera(a);
        MatTransform(&ai->camPos, g_unk716367C, &a->pos);
        BodyPose(body);
        break;
    case 0x303:
        break;
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x408:
        PathUpdateSpeed(a);
        break;
    case 0x600:
        break;
    case 0x300:
        break;
    case 0x200:
        AnimPlayKeep(a, 0, 884.0f);
        break;
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("bursty_ai: bad ai state");
    }
    return 0;
}
