/*
 * slug.c - the slug (type 0x1000D): drops or crawls towards a point, leaps
 * at the screen and clings to it, biting the player, until it is shot off or
 * slides out of view. Its AI state machine is slug_ai, driven by
 * slug_script.
 *
 * Original object boundaries: functions 0x41A6A0..0x41C4BF, constants
 * 0x511608..0x511677, data 0x51B9A8..0x51BEFF.
 */
#include "abh.h"

#define BONE(n) ((VEC3 *)&body->skel->bones[n][12])

/* Lost from view: parked idle in debug mode (g_debugFlags 0x20000),
 * otherwise removed. */
#define SLUG_LOST(a, ai)                                \
    if (g_debugFlags & 0x20000) {                       \
        AiSetState(ai, 0x200);                          \
        (ai)->unkA4 = 0;                                \
        AnimPlay(a, 671.0f, 821.0f);                   \
        return 0;                                       \
    }                                                   \
    ActorRemove(a);                                     \
    return 0

/* Animation ranges, looked up by SlugAnimFind. Only 15 of the 18 slots are
 * filled. */
// GLOBAL: ABH 0x51b9a8
QANIM g_slugAnims[18] = {
    { "001_BURNDEATH", 0, 0, 100.0f },
    { "002_CRAWL", 101.0f, 101.0f, 181.0f },
    { "003_ELECTRODEATH", 182.0f, 182.0f, 282.0f },
    { "004_FALL", 283.0f, 283.0f, 363.0f },
    { "005_FALLNOY", 364.0f, 364.0f, 444.0f },
    { "006_HANGCEILING", 445.0f, 445.0f, 570.0f },
    { "007_HANGWALL", 571.0f, 571.0f, 670.0f },
    { "008_IDLE", 671.0f, 671.0f, 821.0f },
    { "009_IDLEOPEN", 822.0f, 822.0f, 1072.0f },
    { "010_JUMPTOSCREEN", 1073.0f, 1073.0f, 1123.0f },
    { "011_OPEN", 1124.0f, 1124.0f, 1224.0f },
    { "012_OPENJUMPTOSCREEN", 1225.0f, 1225.0f, 1305.0f },
    { "013_SHOOTOFFDEATH", 1306.0f, 1306.0f, 1336.0f },
    { "014_SUCKONSCREEN2", 1337.0f, 1337.0f, 1427.0f },
    { "015_SUCKONSCREEN", 1428.0f, 1428.0f, 1468.0f },
};

// FUNCTION: ABH 0x41a6a0
QANIM *SlugAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 15; i++) {
        q = &g_slugAnims[i];
        if (*(int *)q->name == id)
            return &g_slugAnims[i];
    }
    DebugPrintf("Unresolved animation for slug");
    return g_slugAnims;
}

/* Faces into the screen and crawls. */
// FUNCTION: ABH 0x41a740
int SlugInit(ACTOR *a)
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
    AnimSet(a, 101.0f, 181.0f);
    BodyPose(body);
    ai->unk10 = 0.06666667f;
    return 0;
}

/* Crawls towards ai->target. */
// FUNCTION: ABH 0x41a820
int SlugCrawl(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x502);
    AnimPlay(a, 101.0f, 181.0f);
    return 0;
}

/* Nothing calls it. */
// FUNCTION: ABH 0x41a8a0
int SlugDeathDone(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AnimStop(a);
    a->unk020 = 1;
    return 0;
}

/* Lets go and falls. */
// FUNCTION: ABH 0x41a910
int SlugFall(ACTOR *a)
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
    AiSetState(ai, 0x501);
    return 0;
}

/* Nothing calls it. */
// FUNCTION: ABH 0x41aa00
int SlugDraw(ACTOR *a)
{
    return 0;
}

/* The player's shot: a sphere round the root, or the body once it clings
 * to the screen. */
// FUNCTION: ABH 0x41aa30
int SlugShot(ACTOR *a, PLAYER *p, HIT *hit)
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

/* Caught in a blast centred on p. */
// FUNCTION: ABH 0x41ab10
int SlugHitTest(ACTOR *a, VEC3 *p, float radius)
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
        PlayerScore(a->owner, 9);
        HitFxAdd(&pos, &dir);
        ActorRemove(a);
    }
    return 0;
}

/* Shot: bursts into pieces. */
// FUNCTION: ABH 0x41ac70
int SlugTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    VEC3 dir;
    AI_CTRL *ai;

    if (a->state != 1)
        return 0;
    body = a->body;
    ai = &body->ai;
    if (ai->state == 0x503)
        return 0;
    SoundPlay3D(0x82, -1, 0, 1.0f, 1.0f, a->pos);
    PlayerScore(p, 9);
    dir.x = p->aimDir.x;
    dir.y = p->aimDir.y;
    dir.z = p->aimDir.z;
    BloodBurst(&hit->pos, &dir, 0.08f, g_unk520E88, g_unk520E98);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    BloodBurst(&hit->pos, &dir, 0.03f, g_unk520E88, g_unk520E98);
    HitFxAdd(&hit->pos, &p->aimDir);
    PieceSpawn(1, BONE(0), &g_unkA05728, 0x201E0, 1);
    PieceSpawn(1, BONE(0), &g_unkA05728, 0x201E1, 1);
    PieceSpawn(1, BONE(1), &g_unkA05728, 0x201E0, 1);
    PieceSpawn(1, BONE(2), &g_unkA05728, 0x201E1, 1);
    PieceSpawn(1, BONE(3), &g_unkA05728, 0x201E0, 1);
    PieceSpawn(1, BONE(4), &g_unkA05728, 0x201E1, 1);
    PieceSpawn(1, BONE(5), &g_unkA05728, 0x201E0, 1);
    PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E1, 1);
    PieceSpawn(1, BONE(7), &g_unkA05728, 0x201E0, 1);
    PieceSpawn(1, BONE(9), &g_unkA05728, 0x201E1, 1);
    PieceSpawn(1, BONE(11), &g_unkA05728, 0x201E0, 1);
    PieceSpawn(1, BONE(19), &g_unkA05728, 0x201E1, 1);
    ActorRemove(a);
    return 0;
}

/* Leaps at the screen from where it is now. */
// FUNCTION: ABH 0x41b030
int SlugLeap(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    SoundPlay3D(Unk4977F0(2) + 0x7A, -1, 0, 1.0f, 1.0f, a->pos);
    AiSetState(ai, 0x301);
    body->ai.anim.rate = 2.0f;
    AttackPoint(a, &ai->target, 1.5f);
    AnimSetThen(a, 1073.0f, 1123.0f, SlugLand);
    body->ai.jumpFrom.x = a->pos.x;
    body->ai.jumpFrom.y = a->pos.y;
    body->ai.jumpFrom.z = a->pos.z;
    return 0;
}

/* A bite while it clings to the screen. */
// FUNCTION: ABH 0x41b170
int SlugBite(ACTOR *a)
{
    VEC3 scr;
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    SoundPlay3D(Unk4977F0(2) + 0x80, -1, 0, 1.0f, 1.0f, a->pos);
    ActorHitPlayer(a, 10.0f, 4);
    CamWorldToScreen(&body->skel->pos, &scr);
    if (scr.x < 0 || scr.x > 800.0f || scr.y < 0 || scr.y > 600.0f) {
        SLUG_LOST(a, ai);
    }
    return 0;
}

/* End of the leap: sticks to the screen if it is in view and reaches the
 * player. */
// FUNCTION: ABH 0x41b300
int SlugLand(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 scr;

    body = a->body;
    ai = &body->ai;
    CamWorldToScreen(&body->skel->pos, &scr);
    if (scr.x < 0 || scr.x > 800.0f || scr.y < 0 || scr.y > 600.0f) {
        SLUG_LOST(a, ai);
    }
    if (!a->unk04C) {
        SLUG_LOST(a, ai);
    }
    if (ActorHitPlayer(a, 2.0f, 4)) {
        SoundPlay3D(Unk4977F0(2) + 0x7E, -1, 0, 1.0f, 1.0f, a->pos);
        AiSetState(ai, 0x302);
        a->moving = 0;
        AnimPlay(a, 1337.0f, 1468.0f);
        AnimEvent(a, 1342.0f, SlugBite);
        MatTransform(&ai->target, g_unk716363C, &ai->camPos);
    } else {
        if (g_debugFlags & 0x20000) {
            AiSetState(ai, 0x200);
            ai->unkA4 = 0;
            AnimPlay(a, 671.0f, 821.0f);
            return 0;
        }
        ActorRemove(a);
    }
    return 0;
}

/* Runs the slug's script; see WarriorScript for the format. */
// FUNCTION: ABH 0x41b5e0
int SlugScript(ACTOR *a)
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
            SlugCrawl(a);
            break;
        case 3:
            if (g_debugFlags & 0x20000) {
                AiSetState(ai, 0x200);
                ai->unkA4 = 0;
                AnimPlay(a, 671.0f, 821.0f);
                return 0;
            }
            ai->unkA4 = 0;
            ActorRemove(a);
            return 0;
        case 1:
            AnimPlayKeep(a, 671.0f, 821.0f);
            AiSetState(ai, 0x200);
            ai->unkA4 = 0;
            cont = 0;
            break;
        case 0xB:
            SlugFall(a);
            break;
        case 0x10020:
            PathStart(a, a->def->paths[p1]);
            BodyPose(body);
            break;
        case 0x21:
            a->pathSpeed = 0.06666667f;
            AiSetState(ai, 0x408);
            AnimPlay(a, 101.0f, 181.0f);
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
            q = SlugAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            break;
        case 0x10033:
            q = SlugAnimFind(p1);
            AnimSetHold(a, q->start, q->end);
            BodyPose(body);
            break;
        case 0x20032:
            q = SlugAnimFind(p2);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = p1;
            return 1;
        case 0x10031:
            q = SlugAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = 1;
            AiSetState(ai, 0x600);
            return 1;
        default:
            DebugPrintf("unknown command in slug_script");
            ai->unkA4 = 0;
            break;
        }
    }
    if (cont) {
        nargs++;
        ai->script = ai->script + nargs;
        SlugScript(a);
    }
    return 1;
}

// FUNCTION: ABH 0x41bb70
int SlugUpdate(ACTOR *a)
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
    SlugScript(a);
    switch (ai->state) {
    case 0x600:
        break;
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x202:
        SlugLeap(a);
        break;
    case 0x502:
        AttackPointLevel(a, &ai->target, 1.1f);
        d = VecDist(&a->pos, &ai->target);
        ActorTurnTo(a, &ai->target, 0.08726646f);
        if (d > 4.0f) {
            if (ActorWalkTo(a, &ai->target, ai->unk10) == 0.0f) {
                if (a->unk12C > 60)
                    ActorMoveTo(a, &ai->target, ai->unk10);
                AnimPlayKeep(a, 671.0f, 821.0f);
            } else {
                AnimPlayKeep(a, 101.0f, 181.0f);
            }
        } else {
            SlugLeap(a);
        }
        break;
    case 0x401:
        AnimPlayKeep(a, 101.0f, 181.0f);
        PathStep(a);
        break;
    case 0x402:
        AnimPlayKeep(a, 101.0f, 181.0f);
        PathStep(a);
        if (a->pathT >= a->pathEnd)
            a->pathT = a->pathStart;
        break;
    case 0x403:
        AnimPlayKeep(a, 101.0f, 181.0f);
        PathStep(a);
        if (a->pathT >= a->pathEnd)
            ActorRemove(a);
        break;
    case 0x408:
        PathUpdateSpeed(a);
        break;
    case 0x405:
        AnimPlayKeep(a, 101.0f, 181.0f);
        PathStep(a);
        AttackPoint(a, &ai->target, 1.5f);
        if ((d = VecDistXZ(&a->pos, &ai->target)) < 5.0f)
            SlugLeap(a);
        break;
    case 0x301:
        d = (d = 1123.0f - body->ai.anim.frame) / 50.0f;
        v.x = body->ai.target.x - body->ai.jumpFrom.x;
        v.y = body->ai.target.y - body->ai.jumpFrom.y;
        v.z = body->ai.target.z - body->ai.jumpFrom.z;
        v.x = v.x * d;
        v.y = v.y * d;
        v.z = v.z * d;
        a->pos.x = body->ai.target.x - v.x;
        a->pos.y = body->ai.target.y - v.y;
        a->pos.z = body->ai.target.z - v.z;
        if (!g_paused)
            ActorFaceCamera(a);
        break;
    case 0x302:
        if (!a->unk04C) {
            if (g_debugFlags & 0x20000) {
                AiSetState(ai, 0x200);
                ai->unkA4 = 0;
                AnimPlay(a, 671.0f, 821.0f);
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
                AnimPlay(a, 671.0f, 821.0f);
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
        if (a->unk194 >= 1 || !a->moving) {
            AiSetState(ai, 0x205);
            AnimPlay(a, 671.0f, 821.0f);
        }
        break;
    case 0x504:
        if (a->unk194 >= 1 || !a->moving) {
            AiSetState(ai, 0x205);
            AnimPlay(a, 671.0f, 821.0f);
        }
        break;
    case 0x205:
        AnimPlayKeep(a, 101.0f, 181.0f);
        if (ActorTurnTo(a, &ai->target, 0.05235988f))
            SlugCrawl(a);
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
        DebugPrintf("slug_ai: bad ai state");
    }
    return 0;
}
