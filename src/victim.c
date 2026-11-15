/*
 * victim.c - the cocooned victim (type 0x10012): hangs on the wall or lies
 * on a bed until a chestburster bursts out of it, either on a script command
 * or when the camera comes close (state 0x506), and the AI state machine
 * victim_ai.
 *
 * Original object boundaries: functions 0x41EF30..0x41F9EF, constants
 * 0x511798..0x51181B, data 0x51E118..0x51E22F.
 */
#include "abh.h"
#include <stdlib.h>

/* Animation ranges of the victim model. Looked up by VictimAnimFind. */
// GLOBAL: ABH 0x51e118
QANIM g_victimAnims[3] = {
    { "001_ONWALL", 0, 0, 200.0f },
    { "004_SHOT", 201.0f, 201.0f, 301.0f },
    { "002_VICTIMONBED", 302.0f, 302.0f, 502.0f },
};

/* The chestburster comes out: blood from the chest bone along the facing
 * and a child actor (type 0x10006) that leaps from there. */
// FUNCTION: ABH 0x41ef30
int VictimBurst(ACTOR *a)
{
    BODY *body;
    ACTOR *child;
    VEC3 dir;
    VEC3 *bone;
    float m[16];
    float s;

    body = a->body;
    body->texId = 0x37C;
    a->onDraw = ActorDrawAnim;
    bone = (VEC3 *)&body->skel->bones[6][12];
    MatrixFromEuler(m, &a->ang);
    dir.x = m[2];
    dir.y = m[6];
    dir.z = m[10];
    for (s = 0.005f; s < 0.04f; s += 0.004f)
        BloodBurst(bone, &dir, s, g_unk520EA8, g_unk520EB8);
    child = SpawnChild(a, 0x10006, a->def);
    SoundPlay3D(Unk4977F0(2) + 0x73, -1, 0, 1.0f, 1.0f, a->pos);
    if (body->ai.state == 0x506)
        BurstyEmergeBite(child, bone, &dir);
    else
        BurstyEmerge(child, bone, &dir);
    AnimStop(a);
    a->state = 8;
    return 0;
}

/* Script command 4: plays the shot animation, bursting at frame 120. */
// FUNCTION: ABH 0x41f100
int VictimShot(ACTOR *a)
{
    AnimPlayThen(a, 0, 200.0f, VictimDeathDone);
    AnimEventOnce(a, 120.0f, VictimBurst);
    return 0;
}

// FUNCTION: ABH 0x41f170
QANIM *VictimAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 3; i++) {
        q = &g_victimAnims[i];
        if (*(int *)q->name == id)
            return &g_victimAnims[i];
    }
    DebugPrintf("Unresolved animation for victim");
    return g_victimAnims;
}

/* Late in the attract loop the victim waits for the camera instead. */
// FUNCTION: ABH 0x41f210
int VictimInit(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AnimSet(a, 0, 503.0f);
    if (g_gameMode == 4 && CamGetTime() > 4910.0f) {
        AiSetState(ai, 0x506);
        AnimPlay(a, 0, 200.0f);
        ai->unkA4 = 0;
    }
    return 0;
}

// FUNCTION: ABH 0x41f2e0
int VictimDeathDone(ACTOR *a)
{
    BODY *body;
    int r;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AnimStop(a);
    AiSetState(ai, 0xF01);
    r = rand() % 2;
    return 0;
}

// FUNCTION: ABH 0x41f370
int VictimDraw(ACTOR *a)
{
    return 0;
}

// FUNCTION: ABH 0x41f3a0
int VictimTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    int r;

    r = rand() % 2;
    if (a->state & 6)
        return 0;
    body = a->body;
    HitFxAdd(&hit->pos, &p->aimDir);
    return 0;
}

/* Runs the victim's script; see WarriorScript for the format. */
// FUNCTION: ABH 0x41f440
int VictimScript(ACTOR *a)
{
    unsigned int cmd;
    unsigned int p1;
    unsigned int p2;
    int nargs;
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
    if (nargs >= 1)
        p1 = ai->script[1];
    if (nargs >= 2)
        p2 = ai->script[2];
    if (!resumed) {
        switch (cmd) {
        case 0:
        case 2:
            ai->unkA4 = 0;
            cont = 0;
            break;
        case 4:
            VictimShot(a);
            ai->waitLoops = 1;
            return 1;
        case 1:
            AnimStop(a);
            AiSetState(ai, 0x200);
            cont = 0;
            break;
        case 0x101:
            ai->waitLoops = 1;
            return 1;
        case 0x106:
            if (!LockdownActive())
                cont = 0;
            break;
        case 0x10109:
            if ((int)CamGetTime() < (int)p1)
                cont = 0;
            break;
        case 0x10033:
            q = VictimAnimFind(p1);
            AnimSetHold(a, q->start, q->end);
            AiSetState(ai, 0x600);
            BodyPose(body);
            break;
        case 0x10030:
            q = VictimAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            break;
        case 0x10031:
            q = VictimAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = 1;
            return 1;
        case 0x20032:
            q = VictimAnimFind(p2);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = p1;
            return 1;
        default:
            DebugPrintf("unknown command in victim_script");
            ai->unkA4 = 0;
            break;
        }
    }
    if (cont) {
        nargs++;
        ai->script = ai->script + nargs;
        VictimScript(a);
    }
    return 1;
}

// FUNCTION: ABH 0x41f890
int VictimUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;
    VEC3 cam;
    float d;

    body = a->body;
    ai = &body->ai;
    if (ai->anim.saved)
        return 0;
    VictimScript(a);
    switch (ai->state) {
    case 0x506:
        CamGetPos(&cam);
        if ((d = VecDist(&cam, &a->pos)) < 8.0f) {
            VictimBurst(a);
            AiSetState(ai, 0x200);
        }
        break;
    case 0x600:
        break;
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x200:
        break;
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("victim_ai: bad ai state 0x%08X", ai->state);
    }
    return 0;
}
