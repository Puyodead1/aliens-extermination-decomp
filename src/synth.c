/*
 * synth.c - the synth (type 0x10011): walks a path, fires bursts from its gun
 * with a muzzle flash, reacts to hits by body zone, gibs, and runs the AI
 * state machine synth_ai.
 *
 * Original object boundaries: functions 0x41C4C0..0x41E88F, constants
 * 0x511678..0x511717, data 0x51BF00..0x51DBBF.
 */
#include "abh.h"
#include <string.h>

#define BONE(n) ((VEC3 *)&body->skel->bones[n][12])

/* Animation ranges of the synth model. Looked up by SynthAnimFind. */
// GLOBAL: ABH 0x51bf00
QANIM g_synthAnims[78] = {    { "078_WALK", 0, 0, 86.0f },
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

/* Death animations, picked by MovePick. */
// GLOBAL: ABH 0x51d628
QMOVE g_synDie[3] = {
    { 33, 5336.0f, 5417.0f, 0, 0 },
    { 66, 5418.0f, 5499.0f, 0, 0 },
    { 100, 5500.0f, 5581.0f, 0, 0 },
};

/* Shooting: start, end and tail of a burst, each with a second set for the
 * other stance (AI_CTRL.unkA0 == 1). */
// GLOBAL: ABH 0x51d668
QMOVE g_synShootStart[1] = {
    { 100, 679.0f, 797.0f, 779.0f, 6 },
};

// GLOBAL: ABH 0x51d680
QMOVE g_synShootEnd[1] = {
    { 100, 1706.0f, 1714.0f, 1710.0f, 6 },
};

// GLOBAL: ABH 0x51d698
QMOVE g_synShootTail[1] = {
    { 100, 3893.0f, 4042.0f, 3893.0f, 6 },
};

// GLOBAL: ABH 0x51d6b0
QMOVE g_synShootStart2[1] = {
    { 100, 839.0f, 879.0f, 939.0f, 6 },
};

// GLOBAL: ABH 0x51d6c8
QMOVE g_synShootEnd2[1] = {
    { 100, 4261.0f, 4269.0f, 4265.0f, 6 },
};

// GLOBAL: ABH 0x51d6e0
QMOVE g_synShootTail2[1] = {
    { 100, 991.0f, 1207.0f, 991.0f, 6 },
};

// FUNCTION: ABH 0x41c4c0
QANIM *SynthAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 78; i++) {
        q = &g_synthAnims[i];
        if (*(int *)q->name == id)
            return &g_synthAnims[i];
    }
    DebugPrintf("Unresolved animation for synth");
    return g_synthAnims;
}

/* Muzzle flash sprite at the gun bone. The light it builds is never added. */
// FUNCTION: ABH 0x41c560
int SynthMuzzle(ACTOR *a)
{
    BODY *body;
    VEC3 ofs;
    LIGHT l;
    VEC3 lpos;
    VEC3 fpos;

    body = a->body;
    ofs.x = -0.75f;
    ofs.y = -0.3f;
    ofs.z = -0.1f;
    MatTransform(&ofs, body->skel->bones[31], &fpos);
    DrawBillboard(&g_sprites[54], 1, &fpos, RandRange(-10.0f, 10.0f), 0.18f, -1);
    MatTransform(&ofs, body->skel->bones[31], &lpos);
    memset(&l, 0, sizeof(l));
    l.pos.x = lpos.x;
    l.pos.y = lpos.y;
    l.pos.z = lpos.z;
    l.color.x = 1.0f;
    l.color.y = 0.7f;
    l.color.z = 0.5f;
    l.flags = LIGHT_TIMED | LIGHT_BLINK | LIGHT_POINT;
    l.flags |= LIGHT_STATIC;
    l.range = 2.0f;
    l.end = 9999.0f;
    l.life = 2;
    l.blink = 4;
    return 0;
}

// FUNCTION: ABH 0x41c700
int SynthInit(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    ai->unk134 = 1;
    a->unk020 = 0;
    GunfxInit(&ai->gun);
    AnimSet(a, 131.0f, 272.0f);
    return 0;
}

/* Draws the gun prop it carries. */
// FUNCTION: ABH 0x41c7a0
int SynthDrawGun(ACTOR *a)
{
    ACTOR *gun;

    gun = ActorChild(a, 0x20043);
    if (gun)
        PropDraw(gun);
    return 0;
}

// FUNCTION: ABH 0x41c810
int SynthDraw(ACTOR *a)
{
    BODY *body;
    GUNFX *gun;
    AI_CTRL *ai;
    int r;
    VEC3 ofs;
    VEC3 ang;
    float m[16];

    body = a->body;
    ai = &body->ai;
    gun = &body->ai.gun;
    r = ActorDrawCreature(a);
    if (gun->active) {
        switch (ai->state) {
        case 0x20A:
            ofs.x = -0.75f;
            ofs.y = -0.3f;
            ofs.z = -0.1f;
            ang.x = 0;
            ang.y = 0;
            ang.z = 0;
            MatFromEulerPos(m, &ang, &ofs);
            MatMul(body->skel->bones[31], m, m);
            ofs.x = m[12];
            ofs.y = m[13];
            ofs.z = m[14];
            DrawBillboard(&g_sprites[16], 1, &ofs, gun->angle, gun->size, -1);
            break;
        }
    }
    if (ai->timer % 2 == 0)
        ai->unk134 ^= 1;
    if (ai->unk134 && ai->state == 0x300)
        SynthMuzzle(a);
    if (ai->unk134 && ai->state == 0x302 && ai->timer < 50)
        SynthMuzzle(a);
    return r;
}

// FUNCTION: ABH 0x41ca00
int SynthDeathDone(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AnimStop(a);
    a->unk020 = 1;
    return 0;
}

/* End of a stagger: back to what it was doing. */
// FUNCTION: ABH 0x41ca70
int SynthStaggerDone(ACTOR *a)
{
    BODY *body;

    body = a->body;
    body->ai.state = body->ai.prevState;
    return 0;
}

/* Blown to pieces. */
// FUNCTION: ABH 0x41cad0
int SynthGib(ACTOR *a)
{
    BODY *body;

    body = a->body;
    SoundPlay3D(Unk4977F0(2) + 0x87, -1, 0, 1.0f, 1.0f, a->pos);
    PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E8, 2);
    PieceSpawn(1, BONE(12), &g_unkA05728, 0x201E9, 2);
    PieceSpawn(1, BONE(17), &g_unkA05728, 0x201EA, 2);
    PieceSpawn(1, BONE(42), &g_unkA05728, 0x201EB, 2);
    PieceSpawn(1, BONE(27), &g_unkA05728, 0x201EC, 2);
    PieceSpawn(1, BONE(46), &g_unkA05728, 0x201ED, 2);
    PieceSpawn(1, BONE(2), &g_unkA05728, 0x201EE, 2);
    PieceSpawn(1, BONE(31), &g_unkA05728, 0x201E2, 2);
    PieceSpawn(1, BONE(16), &g_unkA05728, 0x201E3, 2);
    PieceSpawn(1, BONE(8), &g_unkA05728, 0x201E2, 2);
    PieceSpawn(1, BONE(5), &g_unkA05728, 0x201E3, 2);
    PieceSpawn(1, BONE(3), &g_unkA05728, 0x201E2, 2);
    PieceSpawn(1, BONE(1), &g_unkA05728, 0x201E3, 2);
    PieceSpawn(1, BONE(9), &g_unkA05728, 0x201E2, 2);
    PieceSpawn(1, BONE(10), &g_unkA05728, 0x201E3, 2);
    PieceSpawn(1, BONE(21), &g_unkA05728, 0x201E2, 2);
    PieceSpawn(1, BONE(35), &g_unkA05728, 0x201E3, 2);
    PieceSpawn(1, BONE(34), &g_unkA05728, 0x201E2, 2);
    PieceSpawn(1, BONE(31), &g_unkA05728, 0x201E3, 2);
    PieceSpawn(1, BONE(7), &g_unkA05728, 0x201E2, 2);
    PieceSpawn(1, BONE(33), &g_unkA05728, 0x201E3, 2);
    ActorRemove(a);
    return 0;
}

/* Caught in a blast centred on p: gibs if the root is within radius. */
// FUNCTION: ABH 0x41cf40
int SynthHitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    VEC3 dir;
    VEC3 pos;
    BODY *body;

    body = a->body;
    if (a->state != 1)
        return 0;
    if ((d = VecDist(&body->skel->pos, p)) < radius) {
        dir.x = a->pos.x - p->x;
        dir.y = a->pos.y - p->y;
        dir.z = a->pos.z - p->z;
        VecNormalize(&dir.x);
        pos.x = (double)body->skel->pos.x;
        pos.y = (double)body->skel->pos.y;
        pos.z = (double)body->skel->pos.z;
        HitFxAdd(&pos, &dir);
        PlayerScore(a->owner, 7);
        SynthGib(a);
    }
    return 0;
}

/* Drops the gun prop. */
// FUNCTION: ABH 0x41d080
void SynthDropGun(ACTOR *a)
{
    ACTOR *gun;

    gun = ActorChild(a, 0x2013F);
    if (gun)
        ActorRemove(gun);
}

/* A shot: blood both ways, then damage by body zone. Dies (often in pieces)
 * or staggers once below half health. */
// FUNCTION: ABH 0x41d0e0
int SynthHit(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    AI_CTRL *ai;
    unsigned int savedBlink;
    float start;
    float end;
    float damage;
    QMOVE *m;
    VEC3 dir;
    int heavy;
    int medium;

    heavy = 0;
    medium = 0;
    SoundPlay3D(Unk4977F0(3) + 0x6F, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state & 6)
        return 0;
    body = a->body;
    ai = &body->ai;
    savedBlink = g_blinkFlags;
    dir.x = p->aimDir.x;
    dir.y = p->aimDir.y;
    dir.z = p->aimDir.z;
    BloodBurst(&hit->pos, &dir, 0.08f, g_unk520EC8, g_unk520ED8);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    BloodBurst(&hit->pos, &dir, 0.03f, g_unk520EC8, g_unk520ED8);
    HitFxAdd(&hit->pos, &p->aimDir);
    start = 0;
    switch (hit->part) {
    case 0: case 1: case 2: case 3: case 4:
        damage = 0.21f;
        start = 1997.0f;
        end = 2108.0f;
        break;
    case 5: case 6: case 7: case 8: case 9: case 10:
        damage = 0.34f;
        heavy = 1;
        start = 1715.0f;
        end = 1798.0f;
        break;
    case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18:
    case 19: case 20: case 21: case 22: case 23: case 24: case 25:
        damage = 0.21f;
        start = 1799.0f;
        end = 1902.0f;
        break;
    case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 33:
    case 34: case 35: case 36: case 37: case 38: case 39: case 40:
        damage = 0.21f;
        start = 1903.0f;
        end = 1996.0f;
        break;
    case 41: case 42: case 43: case 44:
        damage = 0.08f;
        start = 5868.0f;
        end = 6006.0f;
        break;
    case 45: case 46: case 47: case 48:
        damage = 0.08f;
        start = 2212.0f;
        end = 2266.0f;
        break;
    }
    a->health = a->health - damage;
    if (a->health <= 0.0f) {
        PlayerScore(p, 7);
        if (hit->unk1C == 2)
            SynthGib(a);
        if (a->def->flags & 4)
            return SynthGib(a);
        if (Unk4977F0(100) < 50)
            return SynthGib(a);
        if (heavy) {
            SkinAttach(body, 0x36, 0, 9999999.0f);
            PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E4, 2);
            PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E2, 2);
            PieceSpawn(1, BONE(5), &g_unkA05728, 0x201E2, 2);
            PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E3, 2);
            PieceSpawn(1, BONE(5), &g_unkA05728, 0x201E3, 2);
            SynthDropGun(a);
        }
        if (medium) {
            SkinAttach(body, 0x38, 0, 9999999.0f);
            PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E4, 2);
            PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E2, 2);
            PieceSpawn(1, BONE(5), &g_unkA05728, 0x201E2, 2);
            PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E3, 2);
            PieceSpawn(1, BONE(5), &g_unkA05728, 0x201E3, 2);
        }
        m = MovePick(g_synDie);
        if (body->ai.unkA0 == 1)
            AnimPlayThen(a, 6916.0f, 7060.0f, SynthDeathDone);
        else
            AnimPlayThen(a, m->start, m->end, SynthDeathDone);
        a->state = 2;
        AiSetState(ai, 0xE01);
        ai->unkA4 = 0;
        SoundPlay3D(Unk4977F0(2) + 0x87, -1, 0, 1.0f, 1.0f, a->pos);
    } else if (ai->unk130 && !(ai->state & 0x1000) && start != 0.0f
               && a->health < 0.5f && damage + a->health >= 0.5f) {
        AiSetState(ai, 0xD01);
        if (body->ai.unkA0 == 1)
            AnimInterrupt(a, 6702.0f, 6823.0f, SynthStaggerDone);
        else
            AnimInterrupt(a, start, end, SynthStaggerDone);
        body->unk270 = savedBlink;
        if (heavy) {
            SkinAttach(body, 0x37, 0, 9999999.0f);
            SynthDropGun(a);
        }
        PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E2, 2);
        PieceSpawn(1, BONE(5), &g_unkA05728, 0x201E2, 2);
        PieceSpawn(1, BONE(6), &g_unkA05728, 0x201E3, 2);
        PieceSpawn(1, BONE(5), &g_unkA05728, 0x201E3, 2);
    }
    return 0;
}

/* Attack event of a burst: hurts the player. */
// FUNCTION: ABH 0x41d930
int SynthFire(ACTOR *a)
{
    a->unk1BC = 6;
    a->prey = PlayerNextAlive(a);
    ActorHitPlayer(a, 999.9f, a->unk1BC);
    return 0;
}

/* The spread shot, looping. */
// FUNCTION: ABH 0x41d9b0
int SynthSpread(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    SoundPlay3D(0x89, -1, 0, 1.0f, 1.0f, a->pos);
    AiSetState(ai, 0x302);
    AnimSetThen(a, 10269.0f, 10359.0f, SynthSpread);
    return 0;
}

// FUNCTION: ABH 0x41da80
int SynthShootStart(ACTOR *a)
{
    BODY *body;
    QMOVE *m;
    GUNFX *gun;
    AI_ANIM *anim;

    body = a->body;
    AiSetState(&body->ai, 0x20A);
    anim = &body->ai.anim;
    gun = &body->ai.gun;
    gun->size = 2.0f;
    gun->angle = 0;
    if (body->ai.unkA0 == 1)
        m = MovePick(g_synShootStart2);
    else
        m = MovePick(g_synShootStart);
    AnimPlayThen(a, m->start, m->end, SynthShoot);
    return 0;
}

// FUNCTION: ABH 0x41db70
int SynthShoot(ACTOR *a)
{
    BODY *body;
    QMOVE *m;
    AI_ANIM *anim;

    body = a->body;
    SoundPlay3D(0x89, -1, 0, 1.0f, 1.0f, a->pos);
    AiSetState(&body->ai, 0x300);
    anim = &body->ai.anim;
    if (body->ai.unkA0 == 1)
        m = MovePick(g_synShootEnd2);
    else
        m = MovePick(g_synShootEnd);
    AnimPlay(a, m->start, m->end);
    return 0;
}

// FUNCTION: ABH 0x41dc70
int SynthShootTail(ACTOR *a)
{
    BODY *body;
    QMOVE *m;
    AI_ANIM *anim;

    body = a->body;
    AiSetState(&body->ai, 0x20B);
    anim = &body->ai.anim;
    if (body->ai.unkA0 == 1)
        m = MovePick(g_synShootTail2);
    else
        m = MovePick(g_synShootTail);
    AnimSetThen(a, m->start, m->end, SynthShootAgain);
    return 0;
}

// FUNCTION: ABH 0x41dd40
int SynthShootAgain(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;

    body = a->body;
    ai = &body->ai;
    SynthShootStart(a);
    ai->gun.active = 1;
    return 0;
}

/* Runs the synth's script; see WarriorScript for the format. */
// FUNCTION: ABH 0x41ddc0
int SynthScript(ACTOR *a)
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
            SynthShootAgain(a);
            break;
        case 0x40:
            body->ai.unkA0 = 1;
            break;
        case 1:
            AiSetState(ai, 0x200);
            cont = 0;
            break;
        case 0x10110:
            AiScriptGoto(a, p1);
            return 1;
        case 0x101:
            ai->waitLoops = 1;
            return 1;
        case 0x10020:
            PathStart(a, a->def->paths[p1]);
            BodyPose(body);
            break;
        case 0x21:
            a->pathSpeed = 0.23333333f;
            AnimPlay(a, 87.0f, 130.0f);
            AiSetState(ai, 0x408);
            break;
        case 0x10100:
            if ((int)((t = a->pathT / a->pathEnd) * 100.0f) < (int)p1)
                cont = 0;
            break;
        case 0x10030:
            q = SynthAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            break;
        case 0x10033:
            q = SynthAnimFind(p1);
            AnimSetHold(a, q->start, q->end);
            AiSetState(ai, 0x600);
            BodyPose(body);
            break;
        case 0x10031:
            q = SynthAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = 1;
            return 1;
        case 0x20032:
            q = SynthAnimFind(p2);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = p1;
            return 1;
        case 0x51:
            SynthSpread(a);
            ai->unkA4 = 0;
            cont = 0;
            break;
        default:
            DebugPrintf("unknown command in synth_script");
            ai->unkA4 = 0;
            break;
        }
    }
    if (cont) {
        nargs++;
        ai->script = ai->script + nargs;
        SynthScript(a);
    }
    return 1;
}

// FUNCTION: ABH 0x41e2d0
int SynthUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;
    GUNFX *gun;
    VEC3 cam;

    if (g_paused)
        return 0;
    body = a->body;
    ai = &body->ai;
    gun = &ai->gun;
    ai->timer++;
    if (ai->anim.saved)
        return 0;
    ai->camDist = VecDist(&cam, &a->pos);
    SynthScript(a);
    switch (ai->state) {
    case 0x600:
        break;
    case 1:
        AiSetState(ai, 0x600);
        break;
    case 0x20A:
        gun->size += -0.025;
        gun->angle += -0.05;
        if (gun->size < 0.175)
            gun->size = 0.175f;
        break;
    case 0x300:
        gun->size += -0.025;
        gun->angle += -0.05;
        if (gun->size < 0.175)
            gun->size = 0.175f;
        gun->wobble += RandRange(-0.145f, 0.145f);
        gun->unk48 = 0.3f;
        if (ai->timer == 30)
            SynthFire(a);
        if (ai->timer > 40)
            SynthShootTail(a);
        break;
    case 0x20B:
        gun->active = 0;
        break;
    case 0x302:
        if (ai->timer == 40)
            SynthFire(a);
        break;
    case 0x408:
        PathUpdateSpeed(a);
        break;
    case 0x200:
        break;
    case 0xE01:
        if (!a->moving && a->unk020) {
            a->state = 4;
            AiSetState(&body->ai, 0xF01);
        }
        break;
    case 0xD01:
    case 0xF01:
        break;
    default:
        DebugPrintf("synth_ai: bad ai state 0x%08X", ai->state);
    }
    return 0;
}

/* Draws the muzzle flash at pos while the gun fires, flickering out over
 * its last 60 frames. Nothing calls it. */
// FUNCTION: ABH 0x41e650
void SynthFlash(ACTOR *a, VEC3 *pos)
{
    BODY *body;
    AI_CTRL *ai;
    GUNFX *gun;

    body = a->body;
    ai = &body->ai;
    gun = &body->ai.gun;
    gun->unk40 = 0;
    if (ai->timer > gun->life - 60) {
        if (ai->timer % 4 == 0)
            gun->flicker ^= 1;
        if (ai->timer % 3 == 0)
            gun->flicker2 ^= 1;
        if (gun->flicker2 && ai->timer > gun->life - 30)
            gun->unk40 = 1;
        if (gun->flicker && ai->timer < gun->life - 30)
            DrawBillboard(&g_sprites[16], 1, pos, gun->angle, gun->size, -1);
        if (ai->timer >= gun->life - 1) {
            gun->active = 0;
            gun->angle = 0;
            gun->size = 1.2f;
        }
    } else {
        DrawBillboard(&g_sprites[16], 1, pos, gun->angle, gun->size, -1);
        gun->angle += 0.07f;
        gun->size -= 0.0075f;
        if (gun->size < 0.0f)
            gun->size = 0;
    }
    gun->wobble += RandRange(-0.045f, 0.045f);
}
