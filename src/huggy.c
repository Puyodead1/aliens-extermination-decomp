/*
 * huggy.c - the face hugger (type 0x10001): hatches from an egg or jumps out
 * of a tube, crawls towards a point, leaps at the screen and clings to it,
 * biting the player, until it is shot off or slides out of view. Its AI
 * state machine is huggy_ai, driven by huggy_script. The code is a sibling
 * of slug.c.
 *
 * Original object boundaries: functions 0x413610..0x415B5F, constants
 * 0x5114E4..0x511557, data 0x519490..0x519DD7.
 */
#include <stdlib.h>
#include "abh.h"

#define BONE(n) ((VEC3 *)&body->skel->bones[n][12])

/* Lost from view: parked idle in debug mode (g_debugFlags 0x20000),
 * otherwise removed. */
#define HUGGY_LOST(a, ai)                               \
    if (g_debugFlags & 0x20000) {                       \
        AiSetState(ai, 0x200);                          \
        (ai)->unkA4 = 0;                                \
        AnimPlay(a, 110.0f, 170.0f);                   \
        return 0;                                       \
    }                                                   \
    ActorRemove(a);                                     \
    return 0

/* Animation ranges, looked up by HuggyAnimFind. The 0x190 zero bytes after
 * the table, up to the jarhead's, are not referenced. */
// GLOBAL: ABH 0x519490
QANIM g_huggyAnims[26] = {
    { "001_RUN", 0, 0, 48.0f },
    { "002_WALK", 49.0f, 49.0f, 109.0f },
    { "003_IDLE", 110.0f, 110.0f, 170.0f },
    { "004_DEATH", 171.0f, 171.0f, 231.0f },
    { "005_DEATH_ATTACHED_01", 232.0f, 232.0f, 292.0f },
    { "006_DEATH_ATTACHED_IDLE_01", 293.0f, 293.0f, 294.0f },
    { "007_JUMP_01", 295.0f, 295.0f, 325.0f },
    { "008_JUMP_ATTACHED_01", 326.0f, 326.0f, 356.0f },
    { "009_EGGIDLE_01", 357.0f, 357.0f, 358.0f },
    { "010_EGGJUMPTOFACE", 359.0f, 359.0f, 419.0f },
    { "011_EGGJUMPTOGROUND", 420.0f, 420.0f, 480.0f },
    { "012_TUBE_IDLE", 481.0f, 481.0f, 561.0f },
    { "013_ATTACHFACE1", 562.0f, 562.0f, 642.0f },
    { "014_ATTACHFACE2", 643.0f, 643.0f, 723.0f },
    { "015_DEATH_NEW", 724.0f, 724.0f, 794.0f },
    { "016_ELECTRODEATH", 795.0f, 795.0f, 915.0f },
    { "017_FALLFROMCELING", 916.0f, 916.0f, 996.0f },
    { "018_FALLFROMCELINGNOY", 997.0f, 997.0f, 1077.0f },
    { "019_FIREDEATH", 1078.0f, 1078.0f, 1198.0f },
    { "020_GETSHOTL", 1199.0f, 1199.0f, 1299.0f },
    { "021_GETSHOTR", 1300.0f, 1300.0f, 1400.0f },
    { "024_SCREENATTACK1", 1401.0f, 1401.0f, 1521.0f },
    { "025_SCREENATTACK2", 1522.0f, 1522.0f, 1622.0f },
    { "026_SCREENATTACK3", 1623.0f, 1623.0f, 1783.0f },
    { "027_SHOOTOFFSCREEN", 1784.0f, 1784.0f, 1864.0f },
    { "028_JUMPONSCREEN", 1865.0f, 1865.0f, 1945.0f },
};

// FUNCTION: ABH 0x413610
QANIM *HuggyAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 26; i++) {
        q = &g_huggyAnims[i];
        if (*(int *)q->name == id)
            return &g_huggyAnims[i];
    }
    DebugPrintf("Unresolved animation for huggy");
    return g_huggyAnims;
}

/* Faces into the screen and runs. */
// FUNCTION: ABH 0x4136b0
int HuggyInit(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 fwd;

    body = a->body;
    ai = &body->ai;
    fwd.x = 0;
    fwd.y = 0;
    fwd.z = 1.0f;
    CamAlongDir(&ai->target, &fwd);
    ai->target.y = 0;
    a->prey = PlayerNextAlive(a);
    AnimSet(a, 0, 48.0f);
    BodyPose(body);
    ai->unk10 = 0.11666667f;
    body->ai.anim.rootHeight = 0;
    return 0;
}

/* Runs towards ai->target. */
// FUNCTION: ABH 0x4137a0
int HuggyCrawl(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x502);
    AnimPlay(a, 0, 48.0f);
    return 0;
}

/* Jumps out of an opening egg, towards the camera. */
// FUNCTION: ABH 0x413820
int HuggyHatch(ACTOR *a)
{
    BODY *body;
    VEC3 cam;
    VEC3 dir;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    CamGetPos(&cam);
    dir.x = cam.x - a->pos.x;
    dir.y = 0;
    dir.z = cam.z - a->pos.z;
    VecSetLength(&dir.x, 0.02f);
    a->vel.x = dir.x;
    a->vel.y = 0.13f;
    a->vel.z = dir.z;
    a->gravity = -0.005f;
    a->unk194 = 0;
    a->moving = 1;
    a->pos.y += 0.5f;
    AnimPlay(a, 420.0f, 480.0f);
    AiSetState(ai, 0x501);
    return 0;
}

/* The same jump out of a tube (prop.c). */
// FUNCTION: ABH 0x413960
int HuggyJumpOut(ACTOR *a)
{
    BODY *body;
    VEC3 cam;
    VEC3 dir;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    CamGetPos(&cam);
    dir.x = cam.x - a->pos.x;
    dir.y = 0;
    dir.z = cam.z - a->pos.z;
    VecSetLength(&dir.x, 0.02f);
    a->vel.x = dir.x;
    a->vel.y = 0.13f;
    a->vel.z = dir.z;
    a->gravity = -0.005f;
    a->unk194 = 0;
    a->moving = 1;
    a->pos.y += 0.5f;
    AnimPlay(a, 420.0f, 480.0f);
    AiSetState(ai, 0x504);
    return 0;
}

// FUNCTION: ABH 0x413aa0
int HuggyDeathDone(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AnimStop(a);
    a->unk020 = 1;
    return 0;
}

/* End of the shot-off animations: nothing to do. */
// FUNCTION: ABH 0x413b10
int HuggyNop(ACTOR *a)
{
    return 0;
}

/* The player's shot: a sphere round the root, or the body once it clings
 * to the screen. */
// FUNCTION: ABH 0x413b40
int HuggyShot(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;

    body = a->body;
    if (body->ai.state != 0x302) {
        if (SegSphere(&p->gunPos, &p->aimEnd, &body->skel->pos, 0.3f)) {
            hit->actor = a;
            hit->part = 0;
            return 1;
        }
        return 0;
    }
    return ActorShotBody(a, p, hit);
}

/* Caught in a blast centred on p: bursts into pieces. */
// FUNCTION: ABH 0x413c20
int HuggyHitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    VEC3 dir;
    VEC3 pos;
    BODY *body;

    body = a->body;
    if (a->state != 1)
        return 0;
    if (body->ai.state == 0x503)
        return 0;
    if ((d = VecDist(&body->skel->pos, p)) < radius) {
        dir.x = a->pos.x - p->x;
        dir.y = a->pos.y - p->y;
        dir.z = a->pos.z - p->z;
        VecNormalize(&dir.x);
        pos.x = (double)body->skel->pos.x;
        pos.y = (double)body->skel->pos.y;
        pos.z = (double)body->skel->pos.z;
        PlayerScore(a->owner, 2);
        HitFxAdd(&pos, &dir);
        PieceSpawn(4, BONE(0), &g_unkA05728, 0x200FA, 1);
        PieceSpawn(4, BONE(0), &g_unkA05728, 0x200FB, 1);
        PieceSpawn(4, BONE(25), &g_unkA05728, 0x200FA, 1);
        PieceSpawn(4, BONE(25), &g_unkA05728, 0x200FB, 1);
        PieceSpawn(1, BONE(3), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(6), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(9), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(12), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(15), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(18), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(21), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(24), &g_unkA05728, 0x200FC, 1);
        ActorRemove(a);
    }
    return 0;
}

/* Shot. On the screen, a hit on parts 1..24 knocks it off sideways;
 * otherwise it bursts, or one time in ten while leaping or clinging it dies
 * and falls along the shot. */
// FUNCTION: ABH 0x413fa0
int HuggyTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    VEC3 dir;
    int r;
    AI_CTRL *ai;

    if (a->state != 1)
        return 0;
    body = a->body;
    ai = &body->ai;
    if (ai->state == 0x503)
        return 0;
    r = rand() % 2;
    SoundPlay3D(0x7C, -1, 0, 1.0f, 1.0f, a->pos);
    PlayerScore(p, 2);
    dir.x = p->aimDir.x;
    dir.y = p->aimDir.y;
    dir.z = p->aimDir.z;
    BloodBurst(&hit->pos, &dir, 0.08f, g_unk520E88, g_unk520E98);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    BloodBurst(&hit->pos, &dir, 0.03f, g_unk520E88, g_unk520E98);
    HitFxAdd(&hit->pos, &p->aimDir);
    if (body->ai.state == 0x302) {
        switch (hit->part) {
        case 1: case 2: case 3: case 4: case 5: case 6:
        case 7: case 8: case 9: case 10: case 11: case 12:
            SkinAttach(body, 0x20, 0, 9999999.0f);
            PieceSpawn(1, BONE(0), &g_unkA05728, 0x200FA, 1);
            PieceSpawn(1, BONE(0), &g_unkA05728, 0x200FB, 1);
            AnimInterrupt(a, 1300.0f, 1400.0f, HuggyNop);
            return 0;
        case 13: case 14: case 15: case 16: case 17: case 18:
        case 19: case 20: case 21: case 22: case 23: case 24:
            SkinAttach(body, 0x20, 0, 9999999.0f);
            PieceSpawn(1, BONE(0), &g_unkA05728, 0x200FA, 1);
            PieceSpawn(1, BONE(0), &g_unkA05728, 0x200FB, 1);
            AnimInterrupt(a, 1199.0f, 1299.0f, HuggyNop);
            return 0;
        }
    }
    PieceSpawn(1, BONE(0), &g_unkA05728, 0x200FC, 1);
    if ((body->ai.state == 0x301 || body->ai.state == 0x302) && Unk4977F0(10) == 7) {
        AnimPlayThen(a, 171.0f, 231.0f, HuggyDeathDone);
        SkinAttach(body, 0x20, 0, 9999999.0f);
        PieceSpawn(1, BONE(0), &g_unkA05728, 0x200FA, 1);
        PieceSpawn(1, BONE(0), &g_unkA05728, 0x200FB, 1);
    } else {
        ActorRemove(a);
        PieceSpawn(2, BONE(0), &g_unkA05728, 0x200FA, 1);
        PieceSpawn(2, BONE(0), &g_unkA05728, 0x200FB, 1);
        PieceSpawn(2, BONE(25), &g_unkA05728, 0x200FA, 1);
        PieceSpawn(2, BONE(25), &g_unkA05728, 0x200FB, 1);
        PieceSpawn(1, BONE(3), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(6), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(9), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(12), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(15), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(18), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(21), &g_unkA05728, 0x200FC, 1);
        PieceSpawn(1, BONE(24), &g_unkA05728, 0x200FC, 1);
        return 0;
    }
    a->state = 2;
    a->moving = 1;
    a->unk194 = 0;
    a->vel.x = p->aimDir.x;
    a->vel.y = p->aimDir.y;
    a->vel.z = p->aimDir.z;
    VecSetLength(&a->vel.x, 0.1f);
    a->gravity = -0.005f;
    AiSetState(ai, 0xE01);
    return 0;
}

/* Leaps at the screen from where it is now. */
// FUNCTION: ABH 0x4146c0
int HuggyLeap(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    int r;

    body = a->body;
    ai = &body->ai;
    r = rand() % 2;
    SoundPlay3D(r + 0x7A, -1, 0, 1.0f, 1.0f, a->pos);
    AiSetState(ai, 0x301);
    body->ai.anim.rate = 2.0f;
    AttackPoint(a, &ai->target, 0.7f);
    AnimSetThen(a, 1865.0f, 1945.0f, HuggyLand);
    body->ai.jumpFrom.x = a->pos.x;
    body->ai.jumpFrom.y = a->pos.y;
    body->ai.jumpFrom.z = a->pos.z;
    return 0;
}

/* A bite while it clings to the screen. */
// FUNCTION: ABH 0x414810
int HuggyBite(ACTOR *a)
{
    int r;
    VEC3 scr;
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    r = rand() % 2;
    SoundPlay3D(r + 0x80, -1, 0, 1.0f, 1.0f, a->pos);
    ActorHitPlayer(a, 10.0f, 4);
    CamWorldToScreen(&body->skel->pos, &scr);
    if (scr.x < 0 || scr.x > 800.0f || scr.y < 0 || scr.y > 600.0f) {
        HUGGY_LOST(a, ai);
    }
    return 0;
}

/* End of the leap: sticks to the screen if it is in view and reaches the
 * player. */
// FUNCTION: ABH 0x4149b0
int HuggyLand(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    int r;
    VEC3 scr;

    body = a->body;
    ai = &body->ai;
    CamWorldToScreen(&body->skel->pos, &scr);
    if (scr.x < 0 || scr.x > 800.0f || scr.y < 0 || scr.y > 600.0f) {
        HUGGY_LOST(a, ai);
    }
    if (!a->unk04C) {
        HUGGY_LOST(a, ai);
    }
    if (ActorHitPlayer(a, 1.0f, 4)) {
        r = rand() % 2;
        SoundPlay3D(r + 0x7E, -1, 0, 1.0f, 1.0f, a->pos);
        AiSetState(ai, 0x302);
        a->moving = 0;
        AnimPlay(a, 1401.0f, 1783.0f);
        AnimEvent(a, 1406.0f, HuggyBite);
        MatTransform(&ai->target, g_unk716363C, &ai->camPos);
    } else {
        if (g_debugFlags & 0x20000) {
            AiSetState(ai, 0x200);
            ai->unkA4 = 0;
            AnimPlay(a, 110.0f, 170.0f);
            return 0;
        }
        ActorRemove(a);
    }
    return 0;
}

/* Sits in a tube (spawn.c), out of reach of shots and blasts until
 * HuggyJumpOut. */
// FUNCTION: ABH 0x414ca0
int HuggyInTube(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x503);
    AnimSet(a, 481.0f, 561.0f);
    return 0;
}

/* Runs the face hugger's script; see WarriorScript for the format. */
// FUNCTION: ABH 0x414d20
int HuggyScript(ACTOR *a)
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
            HuggyCrawl(a);
            break;
        case 3:
            if (g_debugFlags & 0x20000) {
                AiSetState(ai, 0x200);
                ai->unkA4 = 0;
                AnimPlay(a, 110.0f, 170.0f);
                return 0;
            }
            ai->unkA4 = 0;
            ActorRemove(a);
            return 0;
        case 1:
            AnimPlayKeep(a, 110.0f, 170.0f);
            AiSetState(ai, 0x200);
            ai->unkA4 = 0;
            cont = 0;
            break;
        case 0x10020:
            PathStart(a, a->def->paths[p1]);
            BodyPose(body);
            break;
        case 0x21:
            a->pathSpeed = 0.11666667f;
            AiSetState(ai, 0x408);
            AnimPlay(a, 0, 48.0f);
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
            q = HuggyAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            break;
        case 0x10033:
            q = HuggyAnimFind(p1);
            AnimSetHold(a, q->start, q->end);
            BodyPose(body);
            break;
        case 0x20032:
            q = HuggyAnimFind(p2);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = p1;
            return 1;
        default:
            DebugPrintf("unknown command in huggy_script");
            ai->unkA4 = 0;
            break;
        }
    }
    if (cont) {
        nargs++;
        ai->script = ai->script + nargs;
        HuggyScript(a);
    }
    return 1;
}

// FUNCTION: ABH 0x415230
int HuggyUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    float d;
    BODY *body;
    VEC3 v;
    VEC3 scr;

    body = a->body;
    ai = &body->ai;
    if (a->state != 1)
        return 0;
    HuggyScript(a);
    switch (ai->state) {
    case 0x600:
        break;
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x202:
        HuggyLeap(a);
        break;
    case 0x502:
        AttackPointLevel(a, &ai->target, 1.1f);
        d = VecDist(&a->pos, &ai->target);
        ActorTurnTo(a, &ai->target, 0.08726646f);
        if (d > 4.0f) {
            if (ActorWalkTo(a, &ai->target, ai->unk10) == 0.0f) {
                if (a->unk12C > 60)
                    ActorMoveTo(a, &ai->target, ai->unk10);
                AnimPlayKeep(a, 110.0f, 170.0f);
            } else {
                AnimPlayKeep(a, 0, 48.0f);
            }
        } else {
            HuggyLeap(a);
        }
        break;
    case 0x401:
        AnimPlayKeep(a, 0, 48.0f);
        PathStep(a);
        break;
    case 0x402:
        AnimPlayKeep(a, 0, 48.0f);
        PathStep(a);
        if (a->pathT >= a->pathEnd)
            a->pathT = a->pathStart;
        break;
    case 0x403:
        AnimPlayKeep(a, 0, 48.0f);
        PathStep(a);
        if (a->pathT >= a->pathEnd)
            ActorRemove(a);
        break;
    case 0x408:
        PathUpdateSpeed(a);
        break;
    case 0x405:
        AnimPlayKeep(a, 0, 48.0f);
        PathStep(a);
        AttackPoint(a, &ai->target, 0.7f);
        if ((d = VecDistXZ(&a->pos, &ai->target)) < 5.0f)
            HuggyLeap(a);
        break;
    case 0x301:
        d = (d = 1945.0f - body->ai.anim.frame) / 80.0f;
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
            if (g_debugFlags & 0x20000) {
                AiSetState(ai, 0x200);
                ai->unkA4 = 0;
                AnimPlay(a, 110.0f, 170.0f);
                return 0;
            }
            ActorRemove(a);
            return 0;
        }
        CamWorldToScreen(&a->pos, &scr);
        if (scr.y < -400.0f || scr.y > 1000.0f || scr.x < -400.0f || scr.x > 1200.0f) {
            if (g_debugFlags & 0x20000) {
                AiSetState(ai, 0x200);
                ai->unkA4 = 0;
                AnimPlay(a, 110.0f, 170.0f);
                return 0;
            }
            ActorRemove(a);
            return 0;
        }
        ActorFaceCamera(a);
        MatTransform(&ai->camPos, g_unk716367C, &a->pos);
        BodyPose(body);
        break;
    case 0x501:
        if (a->unk194 >= 2 || !a->moving) {
            AiSetState(ai, 0x205);
            AnimPlay(a, 110.0f, 170.0f);
        }
        break;
    case 0x504:
        if (a->unk194 >= 1 || !a->moving) {
            AiSetState(ai, 0x205);
            AnimPlay(a, 110.0f, 170.0f);
        }
        break;
    case 0x205:
        AnimPlayKeep(a, 0, 48.0f);
        if (ActorTurnTo(a, &ai->target, 0.05235988f))
            HuggyCrawl(a);
        break;
    case 0x503:
        break;
    case 0xE01:
        if (!a->moving && a->unk020) {
            a->state = 4;
            AiSetState(ai, 0xF01);
        }
        break;
    case 0xF01:
        break;
    case 0x200:
        break;
    default:
        DebugPrintf("huggy_ai: bad ai state");
    }
    return 0;
}
