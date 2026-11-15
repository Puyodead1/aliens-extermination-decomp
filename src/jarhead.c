/*
 * jarhead.c - the jarhead (a colonial marine): a scripted extra that walks
 * paths, plays animations and fires its rifle when its script says so.
 * Shooting one is friendly fire: it begs for mercy and dies, and the player
 * is hurt unless this is a fresh game, when a hint is shown instead. Its AI
 * state machine is jarhead_ai, driven by jarhead_script.
 *
 * Original object boundaries: functions 0x415B60..0x416C6F, constants
 * 0x511558..0x5115C7, data 0x519DD8..0x51B4FF.
 */
#include <string.h>
#include "abh.h"

/* Animation ranges, looked up by JarheadAnimFind. The marine model is the
 * synth's. */
// GLOBAL: ABH 0x519dd8
QANIM g_jarheadAnims[78] = {
    { "078_WALK", 0, 0, 86.0f },
    { "079_RUN", 87.0f, 87.0f, 130.0f },
    { "080_STANDINGIDLESTANCE", 131.0f, 131.0f, 272.0f },
    { "081_WADETHRUWATER", 273.0f, 273.0f, 420.0f },
    { "086_STRAFERIGHT", 421.0f, 421.0f, 484.0f },
    { "089_CROUCHWALK", 485.0f, 485.0f, 581.0f },
    { "093A_WEAPONREADYSTANCE", 582.0f, 582.0f, 678.0f },
    { "093B_WEAPONREADYCYCLE", 679.0f, 679.0f, 797.0f },
    { "096A_CROUCH", 798.0f, 798.0f, 838.0f },
    { "096B_CROUCHWEAPONREADY", 839.0f, 839.0f, 879.0f },
    { "097_CROUCHTURNLEFT", 880.0f, 880.0f, 990.0f },
    { "099_CROUCHRELOAD", 991.0f, 991.0f, 1207.0f },
    { "100_MOTIONINGTOCOME", 1208.0f, 1208.0f, 1308.0f },
    { "101_MOTIONINGTOWAIT", 1309.0f, 1309.0f, 1537.0f },
    { "103_PATROLWALK", 1538.0f, 1538.0f, 1705.0f },
    { "105_SHOOTING", 1706.0f, 1706.0f, 1714.0f },
    { "118_HITREATIONFRONTHEADMIDDLE", 1715.0f, 1715.0f, 1798.0f },
    { "119_HITREATIONFRONTLEFTARM", 1799.0f, 1799.0f, 1902.0f },
    { "120_HITREATIONFRONTRIGHTARM", 1903.0f, 1903.0f, 1996.0f },
    { "121_HITREATIONFRONTCHEST", 1997.0f, 1997.0f, 2108.0f },
    { "122_HITREATIONFRONTSTOMACH", 2109.0f, 2109.0f, 2211.0f },
    { "123_HITREATIONFRONTRIGHTLEG", 2212.0f, 2212.0f, 2266.0f },
    { "130_HITREATIONBACKHEAD", 2267.0f, 2267.0f, 2372.0f },
    { "131_HITREATIONBACKLEFTARM", 2373.0f, 2373.0f, 2445.0f },
    { "132_HITREATIONBACKRIGHTARM", 2446.0f, 2446.0f, 2551.0f },
    { "133_HITREATIONBACKUPPERBACK", 2552.0f, 2552.0f, 2660.0f },
    { "082_TAKECOVERAGAINSTWALL", 2661.0f, 2661.0f, 2750.0f },
    { "083_TAKECOVERPEEKTOLEFT", 2751.0f, 2751.0f, 2943.0f },
    { "084_TAKECOVERMOTIONTOPLAYER", 2944.0f, 2944.0f, 3070.0f },
    { "087_TURN90LEFT", 3071.0f, 3071.0f, 3154.0f },
    { "090_CROUCHMOTIONINGTOPLAYER", 3155.0f, 3155.0f, 3295.0f },
    { "091_CROUCHPEERAROUNDCORNER", 3296.0f, 3296.0f, 3460.0f },
    { "092_RUNSTOP", 3461.0f, 3461.0f, 3545.0f },
    { "094_GUNREADYTURN90LEFT", 3546.0f, 3546.0f, 3688.0f },
    { "102_TAKINGCOVERNEARBOX", 3689.0f, 3689.0f, 3892.0f },
    { "104_RELOADGUN", 3893.0f, 3893.0f, 4042.0f },
    { "106_SHOOTINGBACKWARDSRETREATING", 4043.0f, 4043.0f, 4229.0f },
    { "107A_SHOOTINGONONEKNEE", 4230.0f, 4230.0f, 4260.0f },
    { "107B_SHOOTINGONONEKNEECYCLE", 4261.0f, 4261.0f, 4269.0f },
    { "108_REPAIRINGCONTROLPANELONDOOR", 4270.0f, 4270.0f, 4389.0f },
    { "109_RUNAWAYINFEAR", 4390.0f, 4390.0f, 4427.0f },
    { "113_WARRIORDRAGGINGBYONELEG", 4428.0f, 4428.0f, 4525.0f },
    { "115_STRUGGLEWITHFACEHUGGER", 4526.0f, 4526.0f, 5130.0f },
    { "116_WARRIORDRAGSFROMBEHINDMARINE", 5131.0f, 5131.0f, 5207.0f },
    { "124_HITREACTRIGHTLEG", 5208.0f, 5208.0f, 5335.0f },
    { "125_FALLBACK", 5336.0f, 5336.0f, 5417.0f },
    { "126_FLYBACKSPINLEFT", 5418.0f, 5418.0f, 5499.0f },
    { "127_FLYBACKSPINRIGHT", 5500.0f, 5500.0f, 5581.0f },
    { "128_FLYBACKHITWALL", 5582.0f, 5582.0f, 5742.0f },
    { "134_HITREACTBACKLOWERBACK", 5743.0f, 5743.0f, 5867.0f },
    { "135_HITREACTBACKLEFTLEG", 5868.0f, 5868.0f, 6006.0f },
    { "136_HITREACTBACKRIGHTLEG", 6007.0f, 6007.0f, 6137.0f },
    { "137_FALLFORWARD", 6138.0f, 6138.0f, 6238.0f },
    { "138_FALLFORWARDLEFT", 6239.0f, 6239.0f, 6329.0f },
    { "139_FALLFORWARDRIGHT", 6330.0f, 6330.0f, 6420.0f },
    { "140_FLYFORWARDHITWALL", 6421.0f, 6421.0f, 6581.0f },
    { "141_CROUCHIDLE", 6582.0f, 6582.0f, 6701.0f },
    { "142_CROUCHHITREACTIONFACING", 6702.0f, 6702.0f, 6823.0f },
    { "143_CROUCHHITREACTIONFACINGAWAY", 6824.0f, 6824.0f, 6915.0f },
    { "144_CROUCHHITREACTIONCOLLAPSEBACK", 6916.0f, 6916.0f, 7060.0f },
    { "145_CROUCHHITREACTIONCOLLAPSEFORWARD", 7061.0f, 7061.0f, 7203.0f },
    { "147_THANKPLAYERFORSAVINGLIFE", 7204.0f, 7204.0f, 7533.0f },
    { "148_LOOKINGSCARED", 7534.0f, 7534.0f, 7869.0f },
    { "149_BLOCKFROMACIDORBITE", 7870.0f, 7870.0f, 8107.0f },
    { "151_PLEADFORMERCY", 8108.0f, 8108.0f, 8350.0f },
    { "109A_RUNAWAY_TURN", 8351.0f, 8351.0f, 8437.0f },
    { "110A_GRABBEDBYALIENABOVE", 8438.0f, 8438.0f, 8512.0f },
    { "110B_GRABBEDBYALIENABOVE", 8513.0f, 8513.0f, 8711.0f },
    { "110C_GRABBEDBYALIENABOVE", 8712.0f, 8712.0f, 8840.0f },
    { "108A_REPAIRINGCONTROLHIGHSIGN", 8841.0f, 8841.0f, 9038.0f },
    { "112_LOOKINGSCARED", 9039.0f, 9039.0f, 9588.0f },
    { "146A_SARGEISDEAD", 9589.0f, 9589.0f, 9822.0f },
    { "146B_SARGEISDEAD_CYCLE", 9823.0f, 9823.0f, 9898.0f },
    { "151A_PLEADFORMERCY", 9899.0f, 9899.0f, 9996.0f },
    { "151B_PLEADFORMERCY_CYCLE", 9997.0f, 9997.0f, 10206.0f },
    { "160_CROUCHUP", 10207.0f, 10207.0f, 10247.0f },
    { "400_SYNTHJUMPOFF", 10248.0f, 10248.0f, 10268.0f },
    { "401_SYNTHSPREDSHOOT", 10269.0f, 10269.0f, 10359.0f },
};

/* One rifle shot: muzzle effect and sound at the right hand (bone 31) and a
 * short blinking light there. */
// FUNCTION: ABH 0x415b60
int JarheadFire(ACTOR *a)
{
    BODY *body;
    VEC3 ofs;
    VEC3 ang;
    LIGHT light;
    VEC3 pos;

    body = a->body;
    ofs.x = -0.8f;
    ofs.y = 0;
    ofs.z = -0.1f;
    ang.x = 0;
    ang.y = -1.5707964f;
    ang.z = 0;
    PfxPlayOn(10, a, body->skel->bones[31], &ofs, &ang);
    SoundPlay3D(5, -1, 0, 1.0f, 1.0f, a->pos);
    MatTransform(&ofs, body->skel->bones[31], &pos);
    memset(&light, 0, sizeof(light));
    light.pos.x = pos.x;
    light.pos.y = pos.y;
    light.pos.z = pos.z;
    light.color.x = 1.0f;
    light.color.y = 0.7f;
    light.color.z = 0.5f;
    light.flags = LIGHT_POINT | LIGHT_BLINK | LIGHT_TIMED;
    light.range = 3.0f;
    light.end = 9999.0f;
    light.life = 35;
    light.blink = 3;
    LightAdd(&light);
    return 0;
}

/* Once shot, a marker flashes over it for the first 64 frames, then stays
 * faint. */
// FUNCTION: ABH 0x415d30
int JarheadDraw(ACTOR *a)
{
    int ret;
    BODY *body;

    body = a->body;
    ret = ActorDrawCreature(a);
    if (body->ai.timer < 0x40) {
        if (body->ai.timer & 4)
            DrawBillboard(&g_sprites[10], 1, &body->skel->pos, 0, 0.5f, 0xFFFFFFFF);
    } else {
        DrawBillboard(&g_sprites[10], 1, &body->skel->pos, 0, 0.5f, 0x55FFFFFF);
    }
    return ret;
}

// FUNCTION: ABH 0x415e10
QANIM *JarheadAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 78; i++) {
        q = &g_jarheadAnims[i];
        if (*(int *)q->name == id)
            return &g_jarheadAnims[i];
    }
    DebugPrintf("Unresolved animation for jarhead");
    return g_jarheadAnims;
}

/* Update of the jarhead carried by actor 0x133 (game mode 8): once that is
 * gone, it drops and updates normally. */
// FUNCTION: ABH 0x415eb0
int JarheadCarried(ACTOR *a)
{
    ACTOR *t;

    t = ActorById(0x133);
    if (!t || t->state != 1) {
        a->unk194 = 0;
        a->moving = 1;
        a->gravity = -0.005f;
        a->onUpdate = (void (*)(ACTOR *))JarheadUpdate;
        return 1;
    }
    JarheadUpdate(a);
    return 0;
}

// FUNCTION: ABH 0x415f70
int JarheadInit(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AnimSet(a, 0, 10360.0f);
    if (a->def->pathData)
        PathStart(a, a->def->path);
    switch (g_gameMode) {
    case 4:
        if (a->unk00C == 0x212)
            a->state = 8;
        if (a->unk00C == 0x213)
            a->state = 8;
        if (a->unk00C == 0x214)
            a->state = 8;
        break;
    case 8:
        if (a->unk00C == 0x134)
            a->onUpdate = (void (*)(ACTOR *))JarheadCarried;
        break;
    }
    return 0;
}

/* End of the plea for mercy. */
// FUNCTION: ABH 0x416090
int JarheadDeathDone(ACTOR *a)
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

/* Shot by the player. */
// FUNCTION: ABH 0x416120
int JarheadTouch(ACTOR *a, PLAYER *p, char *hit)
{
    BODY *body;
    AI_CTRL *ai;
    int sounds[4] = { 0x8A, 0x9A, 0xA1, 0x94 };

    if (a->state != 1)
        return 0;
    body = a->body;
    ai = &body->ai;
    if (a->unk048)
        return 0;
    a->state = 2;
    body->ai.unk104 = 0xFF;
    a->onDraw = JarheadDraw;
    AiSetState(ai, 0xE01);
    ai->unkA4 = 0;
    a->prey = p;
    PlayerScore(p, 3);
    p->stats[8]++;
    if (!p->credits && p->stats[0] < 1800) {
        HintShow(p, 2);
    } else {
        ActorHitPlayer(a, 99999.0f, 5);
        PopupAdd(p, 1, (VEC3 *)(hit + 0x2C));
    }
    SoundPlay3D(sounds[Unk4977F0(4)], -1, 0, 1.0f, 1.0f, g_listenerPos);
    AnimPlayThen(a, 8108.0f, 8350.0f, JarheadDeathDone);
    return 0;
}

// FUNCTION: ABH 0x416320
int JarheadIdle(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x200);
    return 0;
}

/* Runs the jarhead's script; see WarriorScript for the format. */
// FUNCTION: ABH 0x416390
int JarheadScript(ACTOR *a)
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
            JarheadIdle(a);
            break;
        case 3:
            if (g_debugFlags & 0x20000) {
                AiSetState(ai, 0x200);
                ai->unkA4 = 0;
                return 0;
            }
            ai->unkA4 = 0;
            ActorRemove(a);
            return 0;
        case 1:
            AnimPlayKeep(a, 131.0f, 272.0f);
            AiSetState(ai, 0x200);
            break;
        case 9:
            a->unk048 = 1;
            AnimStop(a);
            break;
        case 0x10020:
            PathStart(a, a->def->paths[p1]);
            break;
        case 0x21:
            a->pathSpeed = 0.16666667f;
            AiSetState(ai, 0x408);
            AnimPlay(a, 87.0f, 130.0f);
            break;
        case 0x10025:
            AiSetState(ai, 0x408);
            a->pathSpeed = p1 / 60.0f;
            break;
        case 0x24:
            AiSetState(ai, 0x600);
            break;
        case 0x10100:
            if ((int)((t = a->pathT / a->pathEnd) * 100.0f) < (int)p1)
                cont = 0;
            break;
        case 0x101:
            ai->waitLoops = 1;
            return 1;
        case 0x10109:
            if ((int)CamGetTime() < (int)p1)
                cont = 0;
            break;
        case 0x10110:
            AiScriptGoto(a, p1);
            return 1;
        case 0x10030:
            q = JarheadAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            break;
        case 0x10033:
            q = JarheadAnimFind(p1);
            AnimSetHold(a, q->start, q->end);
            BodyPose(body);
            AiSetState(ai, 0x600);
            break;
        case 0x10031:
            q = JarheadAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = 1;
            return 1;
        case 0x20032:
            q = JarheadAnimFind(p2);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = p1;
            return 1;
        case 0x10050:
            SoundPlay3D(p1 + 0x8A, -1, 0, 1.0f, 1.0f, a->pos);
            break;
        case 0x51:
            JarheadFire(a);
            break;
        default:
            DebugPrintf("unknown command in jarhead_script");
            ai->unkA4 = 0;
            break;
        }
    }
    if (cont) {
        nargs++;
        ai->script = ai->script + nargs;
        JarheadScript(a);
    }
    return 1;
}

// FUNCTION: ABH 0x416b40
int JarheadUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;

    body = a->body;
    ai = &body->ai;
    ai->timer++;
    JarheadScript(a);
    switch (ai->state) {
    case 0x600:
        break;
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x200:
    case 0x300:
        break;
    case 0x408:
        if (PathUpdateSpeed(a))
            JarheadIdle(a);
        break;
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("jarhead_ai: bad ai state\n");
    }
    return 0;
}
