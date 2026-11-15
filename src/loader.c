/*
 * loader.c - the Renegade Loader boss: a power loader with a synthetic
 * driver, a rotary gun on bone 14 and a cannon on bone 13. Between camera
 * stages it picks one of three attacks: a gun burst (move 1), a cannon
 * volley (move 2, needs the cannon) or picking up a crate and throwing it
 * at the camera (move 3). It can only lose armour while it is charging or
 * firing the gun or cannon; once the armour is gone it staggers and its
 * health goes down. The lockdown callbacks "boss intro" and "boss 1".."boss 7"
 * hold the camera until the current attack is over.
 *
 * Original object boundaries: functions 0x447450..0x44AA5F, data
 * 0x9B28D8..0x9B2BC3, bss 0x6910F80..0x6911003. The data has an
 * unreferenced 4-byte gap at 0x9B2B5C; the zeroed 0x98 bytes at 0x9B2BC4 and
 * 0x78 bytes at 0x9B2860 (ending in 1.0f) are unreferenced and their owners
 * unknown.
 */
#include "abh.h"
#include <stdlib.h>

/* Camera stage: the loader walks path when the camera reaches frame. */
typedef struct LSTAGE {
    float frame;
    char path[0x40];
} LSTAGE;

/* Unreferenced; owner unknown. */
// GLOBAL: ABH 0x9b28d0
float g_unk9B28D0 = 1.0f;

// GLOBAL: ABH 0x9b28d8
LSTAGE g_ldStages[8] = {
    { 6780.0f, "BOSS_Entrance_01" },
    { 6879.0f, "BOSS_Entrance_02" },
    { 7052.0f, "BOSS_Entrance_03" },
    { 7195.0f, "BOSS_Entrance_04" },
    { 7490.0f, "BOSS_Entrance_05" },
    { 7600.0f, "BOSS_Entrance_06" },
    { 7880.0f, "BOSS_Entrance_01" },
    { 8200.0f, "BOSS_Entrance_02" },
};

/* Charge animation of each move, indexed by g_ldMove. */
// GLOBAL: ABH 0x9b2af8
QMOVE g_ldCharge[5] = {
    { 0, 0, 0, 0, 0 },
    { 40, 1682.0f, 1742.0f, 1682.0f, 7 },
    { 80, 1551.0f, 1681.0f, 1551.0f, 6 },
    { 100, 1551.0f, 1681.0f, 1551.0f, 2 },
    { 100, 1551.0f, 1681.0f, 1551.0f, 2 },
};

/* Attack animation of each move, indexed by g_ldMove. */
// GLOBAL: ABH 0x9b2b60
QMOVE g_ldAttack[5] = {
    { 0, 0, 0, 0, 0 },
    { 40, 1743.0f, 1883.0f, 1768.0f, 7 },
    { 80, 1259.0f, 1459.0f, 1309.0f, 6 },
    { 100, 182.0f, 322.0f, 234.0f, 2 },
    { 100, 323.0f, 483.0f, 375.0f, 2 },
};

/* Current attack: 1 gun, 2 cannon, 3 crate. */
// GLOBAL: ABH 0x6910f80
int g_ldMove;

// GLOBAL: ABH 0x6910f84
float g_ldArmor;

// GLOBAL: ABH 0x6910f8c
int g_ldUnk8C;

/* Camera stage, set by the lockdown callbacks. */
// GLOBAL: ABH 0x6910f98
int g_ldStage;

/* Release the current lockdown. */
// GLOBAL: ABH 0x6910f9c
int g_ldRelease;

// GLOBAL: ABH 0x6910fa0
ACTOR *g_ldGun;

// GLOBAL: ABH 0x6910fa4
ACTOR *g_ldCannon;

// GLOBAL: ABH 0x6910fa8
ACTOR *g_ldCrate;

// GLOBAL: ABH 0x6910fac
ACTOR *g_ldDriver;

// GLOBAL: ABH 0x6910fb0
ACTOR *g_loader;

// GLOBAL: ABH 0x6910fb4
float g_ldGunSpin;

/* Fire the cannon this frame. */
// GLOBAL: ABH 0x6910fc0
int g_ldFire;

/* Frames left of the cannon's muzzle flash. */
// GLOBAL: ABH 0x6910fc4
int g_ldFlash;

/* Charge glow drawn on the weapon in use. */
// GLOBAL: ABH 0x6910fc8
float g_ldGlowAngle;

// GLOBAL: ABH 0x6910fcc
float g_ldUnkCC;

// GLOBAL: ABH 0x6910fd0
float g_ldGlowSize;

// GLOBAL: ABH 0x6910fd4
float g_ldGlowSpeed;

// GLOBAL: ABH 0x6910fd8
float g_ldGlowMin;

// GLOBAL: ABH 0x6910fdc
float g_ldUnkDC;

// GLOBAL: ABH 0x6910fe0
float g_ldCannonHealth;

// GLOBAL: ABH 0x6910fe4
float g_ldCrateHealth;

/* The crate has left the loader's hands. */
// GLOBAL: ABH 0x6910fe8
int g_ldThrown;

// GLOBAL: ABH 0x6910fec
int g_ldAttacks;

// GLOBAL: ABH 0x6910ff0
int g_ldShowBar;

/* The intro lockdown still has to start the first attack. */
// GLOBAL: ABH 0x6910ff4
int g_ldStart;

/* Animation speed and damage divisor; higher with two players and the
 * difficulty settings. */
// GLOBAL: ABH 0x6910ff8
float g_ldSpeed;

// GLOBAL: ABH 0x6910ffc
float g_ldToughness;

// GLOBAL: ABH 0x6911000
int g_ldUnk1000;

int LoaderNextStage(ACTOR *a);
int LoaderCharge(ACTOR *a);
int LoaderAttack(ACTOR *a);
int LoaderRecover(ACTOR *a);
int LoaderIdle(ACTOR *a);
int LoaderGrabCrate(ACTOR *a);
int LoaderChooseMove(ACTOR *a);
int LoaderExplode(ACTOR *a);
int LoaderDamage(ACTOR *a, VEC3 *pos, float damage, float armorDamage);
int LoaderGunDraw(ACTOR *a);
int LoaderCannonDraw(ACTOR *a);
int LoaderCrateTouch(ACTOR *a, PLAYER *p, char *hit);
int LoaderCrateUpdate(ACTOR *a);
int LoaderCrateDraw(ACTOR *a);
int LoaderDrawXray(ACTOR *a);

// FUNCTION: ABH 0x447450
int LoaderShowBar(ACTOR *a)
{
    g_ldShowBar = 1;
    return 0;
}

// FUNCTION: ABH 0x447490
int LoaderStand(ACTOR *a)
{
    AnimPlay(a, 0, 100.0f);
    return 0;
}

// FUNCTION: ABH 0x4474e0
int LoaderIntroDone(ACTOR *a)
{
    BODY *body;

    body = a->body;
    BodyRootYaw(body);
    AnimPlayThen(a, 1088.0f, 1258.0f, LoaderStand);
    return 0;
}

// FUNCTION: ABH 0x447560
int LoaderStrike(ACTOR *a)
{
    a->prey = PlayerNextAlive(a);
    ActorHitPlayer(a, 4.0f, a->unk1BC);
    LoaderRecover(a);
    return 0;
}

/* Animation event of the crate attack: throw it at the camera. */
// FUNCTION: ABH 0x4475e0
int LoaderThrow(ACTOR *a)
{
    VEC3 v;
    VEC3 cam;

    CamGetPos(&cam);
    if (g_ldCrate) {
        v.x = 0;
        v.y = 0;
        v.z = 1.0f;
        MatTransform(&v, g_unk71636FC, &v);
        v.x += cam.x;
        v.y += cam.y;
        v.z += cam.z;
        v.x -= g_ldCrate->pos.x;
        v.y -= g_ldCrate->pos.y;
        v.z -= g_ldCrate->pos.z;
        BallisticByRelAngle(&g_unkA05728.x, &v.x, 0.2617994f, 0.005f, &g_ldCrate->vel.x);
        g_ldCrate->gravity = -0.005f;
        g_ldCrate->unk15C = 0.017453292f;
        g_ldCrate->moving = 1;
        g_ldCrate->parent = NULL;
        g_ldCrate = NULL;
        g_ldThrown = 1;
    }
    return 0;
}

// FUNCTION: ABH 0x447750
int LoaderNextStage(ACTOR *a)
{
    LSTAGE *stage;
    BODY *body;
    AI_CTRL *ai;
    float t;

    t = CamGetTime();
    LoaderChooseMove(a);
    body = a->body;
    ai = &body->ai;
    stage = &g_ldStages[g_ldStage];
    g_ldArmor = 1.0f;
    g_ldUnk8C = 0;
    AiSetState(ai, 0x40A);
    AnimPlay(a, 745.0f, 825.0f);
    AnimSetSpeed(a, 2.0f);
    PathStart(a, stage->path);
    return 0;
}

// FUNCTION: ABH 0x447840
int LoaderCharge(ACTOR *a)
{
    BODY *body;
    QMOVE *m;

    g_ldGlowAngle = 0;
    g_ldUnkCC = 0.17453294f;
    g_ldGlowSize = 2.0f;
    g_ldGlowSpeed = -0.05f;
    g_ldGlowMin = 0.2f;
    if (g_ldMove == 3)
        return LoaderAttack(a);
    BossBarResetTrail(1, a->health, 0.34f);
    body = a->body;
    AiSetState(&body->ai, 0x20A);
    m = &g_ldCharge[g_ldMove];
    if (g_ldMove == 1)
        AttackPointLevel(a, &body->ai.target, 3.5f);
    AnimPlayThen(a, m->start, m->end, LoaderAttack);
    AnimSetSpeed(a, g_ldSpeed);
    return 0;
}

// FUNCTION: ABH 0x447990
int LoaderAttack(ACTOR *a)
{
    BODY *body;
    QMOVE *m;

    body = a->body;
    AiSetState(&body->ai, 0x300);
    m = &g_ldAttack[g_ldMove];
    switch (g_ldMove) {
    case 2:
        AnimPlayThen(a, m->start, m->end, LoaderRecover);
        AnimSetSpeed(a, g_ldSpeed);
        break;
    case 1:
        AnimPlay(a, m->start, m->end);
        AnimEventOnce(a, m->event, LoaderStrike);
        AnimSetSpeed(a, g_ldSpeed);
        break;
    case 3:
        AnimPlayThen(a, m->start, m->end, LoaderRecover);
        AnimSetSpeed(a, g_ldSpeed);
        AnimEventOnce(a, 234.0f, LoaderThrow);
        break;
    }
    a->unk1BC = m->next;
    return 0;
}

// FUNCTION: ABH 0x447b10
int LoaderRecover(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x20B);
    switch (g_ldMove) {
    case 1:
        AnimPlayThen(a, 1884.0f, 2054.0f, LoaderIdle);
        AnimSetSpeed(a, 2.0f);
        break;
    case 2:
        AnimPlayThen(a, 1460.0f, 1550.0f, LoaderIdle);
        AnimSetSpeed(a, g_ldSpeed);
        break;
    default:
        return LoaderIdle(a);
    }
    return 0;
}

// FUNCTION: ABH 0x447c10
int LoaderIdle(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x20C);
    AnimPlay(a, 0, 100.0f);
    if (LockdownTimer())
        g_ldRelease = 1;
    return 0;
}

// FUNCTION: ABH 0x447cb0
int LoaderGrabCrate(ACTOR *a)
{
    ACTOR *crate;
    ACTOR_INST *inst;

    if (g_ldCrate)
        return 0;
    crate = SpawnChild(a, 0x20020, a->def);
    inst = &crate->inst;
    inst->attach = a;
    inst->bone = 6;
    inst->attachOfs.x = 0;
    inst->attachOfs.y = -0.5f;
    inst->attachOfs.z = 0.7f;
    crate->ang.x = -1.5707964f;
    crate->ang.y = 0;
    crate->ang.z = 0;
    crate->onUpdate = (void (*)(ACTOR *))LoaderCrateUpdate;
    crate->onTouch = LoaderCrateTouch;
    crate->onDraw = LoaderCrateDraw;
    crate->onHitTest = NULL;
    g_ldCrate = crate;
    g_ldThrown = 0;
    g_ldCrateHealth = 1.0f;
    return 0;
}

// FUNCTION: ABH 0x447e10
int LoaderChooseMove(ACTOR *a)
{
    AI_CTRL *ai;
    int r;
    BODY *body;

    body = a->body;
    ai = &body->ai;
    a->prey = PlayerNextAlive(a);
    g_ldMove = 0;
    while (g_ldMove == 0) {
        r = Unk4977F0(100);
        if (r < 33) {
            if (g_ldCannon && g_ldAttacks > 0)
                g_ldMove = 2;
        } else if (r < 66) {
            g_ldMove = 1;
            SoundPlay3D(0xD8, 0x10, 0, 1.0f, 1.0f, g_ldGun->pos);
        } else if (g_ldAttacks > 0) {
            g_ldMove = 3;
            LoaderGrabCrate(a);
        }
    }
    g_ldAttacks++;
    return 0;
}

// FUNCTION: ABH 0x447f70
int LoaderUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    VEC3 cam;
    BODY *body;
    int armorBar;
    int period;

    body = a->body;
    ai = &body->ai;
    if (!g_paused)
        ai->timer++;
    if (g_activePlayers == 1) {
        g_ldToughness = 1.0f;
        g_ldSpeed = 1.0f;
    } else {
        g_ldToughness = 1.5f;
        g_ldSpeed = 1.5f;
    }
    g_ldToughness *= SettingGetF(0x28);
    g_ldSpeed *= SettingGetF(0x27);
    period = 60.0f / g_ldSpeed;
    CamGetPos(&cam);
    armorBar = 1;
    if ((g_ldMove == 1 || g_ldMove == 2) &&
        (ai->state == 0x20A || ai->state == 0x300))
        armorBar = 0;
    if (g_ldShowBar)
        BossBarDraw(1, a->health, g_ldArmor, armorBar, 0);
    switch (ai->state) {
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x40A:
        a->pathSpeed = 0.07575f;
        if (PathUpdateSpeed(a))
            LoaderCharge(a);
        break;
    case 0x20A:
        if (!g_freeCam)
            LoaderTurnToward(a, &cam, 0.08726646f);
        if (g_ldMove == 1) {
            if (ActorInRange(a, &ai->target, 0.3f))
                LoaderAttack(a);
            else
                ActorMoveTo(a, &ai->target, 0.13333334f);
        }
        g_ldGlowSize += g_ldGlowSpeed;
        g_ldGlowAngle += g_ldGlowSpeed;
        if (g_ldGlowSize < g_ldGlowMin)
            g_ldGlowSize = g_ldGlowMin;
        break;
    case 0x300:
        if (!g_freeCam)
            LoaderTurnToward(a, &cam, 0.034906585f);
        g_ldGlowSize += g_ldGlowSpeed;
        g_ldGlowAngle += g_ldGlowSpeed;
        if (g_ldGlowSize < g_ldGlowMin)
            g_ldGlowSize = g_ldGlowMin;
        g_ldFire = 0;
        if (g_ldMove == 2 && ai->timer % period == 1)
            g_ldFire = 1;
        break;
    case 0x20B:
        break;
    case 0x20C:
        if (CamGetTime() >= g_ldStages[g_ldStage].frame)
            LoaderNextStage(a);
        break;
    case 0x207:
        break;
    case 0x101:
    case 0x102:
    case 0x200:
        break;
    case 0x103:
        if (ai->timer > 0xF0)
            a->unk1C4 = 0;
        break;
    case 0x104:
        LoaderCharge(a);
        LoaderShowBar(a);
        break;
    case 0x206:
        break;
    case 0xE01:
        if ((int)ai->anim.frame % 30 == 15)
            LoaderExplode(a);
        break;
    case 0xF01:
        break;
    default:
        DebugPrintf("loader_ai: bad ai state");
    }
    return 0;
}

/* Thirty explosions along the skeleton, the later bones delayed. */
// FUNCTION: ABH 0x4484b0
int LoaderExplode(ACTOR *a)
{
    BLAST *blast;
    BODY *body;
    int i;

    body = a->body;
    for (i = 0; i < 30; i++) {
        blast = BlastAdd((VEC3 *)&body->skel->bones[i][12], 1.0f, 0, NULL);
        blast->frame -= i * 2;
    }
    return 0;
}

// FUNCTION: ABH 0x448560
int LoaderDie(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->state = 4;
    AnimStop(a);
    AnimStop(g_ldDriver);
    AiSetState(ai, 0xF01);
    g_bossDead = 1;
    return 0;
}

// FUNCTION: ABH 0x448600
int LoaderDamage(ACTOR *a, VEC3 *pos, float damage, float armorDamage)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 chest;
    int armorHit;
    VEC3 at;

    body = a->body;
    ai = &body->ai;
    damage /= g_ldToughness;
    armorDamage /= g_ldToughness;
    BossBarHold();
    armorHit = 0;
    if ((g_ldMove == 1 || g_ldMove == 2) &&
        (ai->state == 0x20A || ai->state == 0x300))
        armorHit = 1;
    a->health -= damage;
    if (a->health <= 0.0f && a->state == 1) {
        a->state = 2;
        a->health = 0;
        AiSetState(ai, 0xE01);
        AnimPlayThen(a, 826.0f, 1026.0f, LoaderDie);
        LoaderExplode(a);
        CamStop();
    } else if (armorHit && g_ldArmor > 0.0f && (g_ldArmor -= armorDamage) <= 0.0f) {
        BlastAdd(pos, 1.0f, 0, NULL);
        at.x = pos->x;
        at.y = pos->y;
        at.z = pos->z;
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, at);
        /* Unused; the original converts through double (fld/fstp). */
        chest.x = (double)body->skel->bones[2][12];
        chest.y = (double)body->skel->bones[2][13];
        chest.z = (double)body->skel->bones[2][14];
        g_ldArmor = 0;
        AiSetState(ai, 0x206);
        AnimPlayThen(a, 1027.0f, 1087.0f, LoaderIdle);
        LoaderExplode(a);
        SoundPlay3D(Unk4977F0(2) + 0x87, -1, 0, 1.0f, 1.0f, a->pos);
    }
    return 0;
}

// FUNCTION: ABH 0x448910
int LoaderHitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    BODY *body;

    body = a->body;
    if (a->state != 1)
        return 0;
    if ((d = VecDist(&body->skel->pos, p)) < radius)
        LoaderDamage(a, p, 0.008f, 0.08f);
    return 0;
}

// FUNCTION: ABH 0x4489c0
int LoaderTouch(ACTOR *a, PLAYER *p, char *hit)
{
    BODY *body;
    AI_CTRL *ai;
    float damage;
    float armorDamage;
    int r;

    if (a->state != 1)
        return 0;
    if (g_ldStage == 0)
        return 0;
    body = a->body;
    ai = &body->ai;
    PfxPlayHit(2, (HIT *)hit);
    r = rand() % 2;
    SoundPlay3D(Unk4977F0(2) + 0x24, -1, 0, 1.0f, 1.0f, g_listenerPos);
    damage = 0.004f;
    armorDamage = 0.04f;
    body->parts[((HIT *)hit)->part].flash = 5;
    switch (((HIT *)hit)->part) {
    case 12:
    case 13:
    case 14:
    case 15:
        damage = 0.008f;
        armorDamage = 0.08f;
    }
    LoaderDamage(a, &p->shot.pos, damage, armorDamage);
    return 0;
}

// FUNCTION: ABH 0x448b40
int LoaderGunTouch(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    float damage;
    float armorDamage;

    inst = &a->inst;
    a->wobble = 0;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    damage = 0.004f;
    armorDamage = 0.04f;
    if (g_ldMove == 1)
        armorDamage *= 3.0f;
    LoaderDamage(g_loader, &p->shot.pos, damage, armorDamage);
    return 0;
}

// FUNCTION: ABH 0x448c70
int LoaderGunUpdate(ACTOR *a)
{
    ACTOR_INST *inst;
    BODY *body;

    inst = &a->inst;
    MatFromAnglesPosScale(inst->matrix, &a->ang, &inst->attachOfs, a->scale);
    if (g_ldMove != 1)
        g_ldGunSpin = 0;
    else
        g_ldGunSpin = 0.08726646f;
    a->ang.x = g_ldGunSpin + a->ang.x;
    body = inst->attach->body;
    MatMul(body->skel->bones[inst->bone], inst->matrix, inst->matrix);
    a->pos.x = inst->matrix[12];
    a->pos.y = inst->matrix[13];
    a->pos.z = inst->matrix[14];
    SoundSetPos(0x10, &a->pos.x);
    MatGetRotation(inst->matrix2, inst->matrix);
    return 0;
}

// FUNCTION: ABH 0x448dc0
int LoaderCannonTouch(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    float damage;
    float armorDamage;

    inst = &a->inst;
    a->wobble = 6;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    damage = 0.004f;
    armorDamage = 0.04f;
    if (g_ldMove == 2)
        armorDamage *= 3.0f;
    LoaderDamage(g_loader, &p->shot.pos, damage, armorDamage);
    if ((g_ldCannonHealth -= 0.025f) < 0.0f) {
        PieceFromMatrix(inst->matrix, inst->model, 0);
        ActorRemove(a);
        g_ldCannon = NULL;
    }
    return 0;
}

// FUNCTION: ABH 0x448f40
int LoaderCannonUpdate(ACTOR *a)
{
    ACTOR_INST *inst;
    BODY *body;
    VEC3 muzzle;

    inst = &a->inst;
    MatFromAnglesPosScale(inst->matrix, &a->ang, &inst->attachOfs, a->scale);
    body = inst->attach->body;
    MatMul(body->skel->bones[inst->bone], inst->matrix, inst->matrix);
    a->pos.x = inst->matrix[12];
    a->pos.y = inst->matrix[13];
    a->pos.z = inst->matrix[14];
    MatGetRotation(inst->matrix2, inst->matrix);
    muzzle.x = 0;
    muzzle.y = 0.1f;
    muzzle.z = 0;
    if (g_ldFire) {
        g_ldFlash = 50.0f / g_ldSpeed;
        a->prey = PlayerNextAlive(a);
        GunbaseFire(a, &muzzle, inst->matrix);
        SoundPlay3D(0xD5, -1, 0, 1.0f, 1.0f, a->pos);
    }
    return 0;
}

// FUNCTION: ABH 0x4490e0
int LoaderNull(ACTOR *a)
{
    return 0;
}

// FUNCTION: ABH 0x449110
int LoaderCannonDraw(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 pos;

    body = g_loader->body;
    ai = &body->ai;
    PropDraw(a);
    switch (g_ldMove) {
    case 2:
        pos.x = 0.92f;
        pos.y = 0.05f;
        pos.z = 0.26f;
        MatTransform(&pos, body->skel->bones[13], &pos);
        switch (ai->state) {
        case 0x20A:
        case 0x300:
            DrawBillboard(&g_sprites[16], 1, &pos, g_ldGlowAngle, g_ldGlowSize, 0xFFFFFFFF);
        }
    }
    if (g_ldFlash) {
        if (g_ldFlash & 1)
            DrawBillboard(&g_sprites[12], 1, &pos,
                          g_ldFlash * -0.005f + RandF(0.17453294f), 0.4f, 0xB2FFFFFF);
        else
            DrawBillboard(&g_sprites[12], 1, &pos,
                          g_ldFlash * -0.005f + 3.1415927f + RandF(0.08726646f), 0.2f,
                          0x7FFFFFFF);
        g_ldFlash--;
    }
    return 0;
}

// FUNCTION: ABH 0x4492f0
int LoaderGunDraw(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 pos;

    body = g_loader->body;
    ai = &body->ai;
    PropDraw(a);
    if (g_ldMove == 1) {
        switch (ai->state) {
        case 0x20A:
        case 0x300:
            pos.x = 0.43f;
            pos.y = 0;
            pos.z = 0;
            MatTransform(&pos, body->skel->bones[14], &pos);
            DrawBillboard(&g_sprites[16], 1, &pos, g_ldGlowAngle, g_ldGlowSize, 0xFFFFFFFF);
        }
    }
    return 0;
}

// FUNCTION: ABH 0x449400
int LoaderCrateTouch(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    if ((g_ldCrateHealth -= 0.15f / g_ldSpeed) <= 0.0f) {
        BlastAdd(&a->pos, 1.0f, 1.0f, NULL);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        ActorRemove(a);
    }
    return 0;
}

// FUNCTION: ABH 0x449570
int LoaderCrateUpdate(ACTOR *a)
{
    ACTOR_INST *inst;
    BODY *body;
    VEC3 cam;

    CamGetPos(&cam);
    inst = &a->inst;
    if (g_ldThrown) {
        PropMatrix(a);
        if (VecDist(&a->pos, &cam) < 1.0f) {
            BlastAdd(&a->pos, 1.0f, 1.0f, NULL);
            SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
            a->prey = PlayerNextAlive(a);
            ActorHitPlayer(a, 2.0f, 6);
            ActorRemove(a);
        }
    } else {
        MatFromAnglesPosScale(inst->matrix, &a->ang, &inst->attachOfs, a->scale);
        body = inst->attach->body;
        MatMul(body->skel->bones[inst->bone], inst->matrix, inst->matrix);
        a->pos.x = inst->matrix[12];
        a->pos.y = inst->matrix[13];
        a->pos.z = inst->matrix[14];
    }
    return 0;
}

// FUNCTION: ABH 0x449740
int LoaderCrateDraw(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    ACTOR_INST *inst;
    VEC3 pos;

    body = g_loader->body;
    ai = &body->ai;
    inst = &a->inst;
    PropDraw(a);
    switch (g_ldMove) {
    case 3:
        pos.x = 0;
        pos.y = 0.7f;
        pos.z = 0;
        MatTransform(&pos, inst->matrix, &pos);
        switch (ai->state) {
        case 0x20A:
        case 0x300:
            DrawBillboard(&g_sprites[16], 1, &pos, g_ldGlowAngle, g_ldGlowSize, 0xFFFFFFFF);
        }
    }
    return 0;
}

// FUNCTION: ABH 0x449850
int LoaderDraw(ACTOR *a)
{
    int r;
    BODY *body;
    BODY *driver;
    VEC3 seat;
    float m[16];
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    if ((ai->state & 0xF00) == 0x100)
        return LoaderDrawXray(a);
    r = ActorDrawParts(a);
    driver = g_ldDriver->body;
    driver->ai.anim.frame = body->ai.anim.frame;
    g_ldDriver->ang = a->ang;
    seat.x = 0;
    seat.y = -1.6f;
    seat.z = 0.3f;
    MatFromEulerPos(m, &a->ang, &a->pos);
    MatTransform(&seat, m, &g_ldDriver->pos);
    ActorDrawCreature(g_ldDriver);
    if (g_ldGun)
        LoaderGunDraw(g_ldGun);
    if (g_ldCannon)
        LoaderCannonDraw(g_ldCannon);
    return r;
}

// FUNCTION: ABH 0x4499d0
int LoaderLockIntro(ACTOR *a)
{
    if (g_ldStart) {
        g_ldStart = 0;
        LoaderChooseMove(g_loader);
        LoaderCharge(g_loader);
    }
    g_ldStage = 0;
    if (g_ldRelease) {
        g_ldRelease = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x449a70
int LoaderLock1(ACTOR *a)
{
    g_ldStage = 1;
    if (g_ldRelease) {
        g_ldRelease = 0;
        g_ldUnk8C = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x449ae0
int LoaderLock2(ACTOR *a)
{
    g_ldStage = 2;
    if (g_ldRelease) {
        g_ldRelease = 0;
        g_ldUnk8C = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x449b50
int LoaderLock3(ACTOR *a)
{
    g_ldStage = 3;
    if (g_ldRelease) {
        g_ldRelease = 0;
        g_ldUnk8C = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x449bc0
int LoaderLock4(ACTOR *a)
{
    g_ldStage = 4;
    if (g_ldRelease) {
        g_ldRelease = 0;
        g_ldUnk8C = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x449c30
int LoaderLock5(ACTOR *a)
{
    g_ldStage = 5;
    if (g_ldRelease) {
        g_ldRelease = 0;
        g_ldUnk8C = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x449ca0
int LoaderLock6(ACTOR *a)
{
    g_ldStage = 6;
    if (g_ldRelease) {
        g_ldRelease = 0;
        g_ldUnk8C = 0;
        return 0;
    }
    return 1;
}

/* The last stage loops the camera back to the first one. */
// FUNCTION: ABH 0x449d10
int LoaderLock7(ACTOR *a)
{
    g_ldStage = 7;
    if (g_ldRelease) {
        g_ldRelease = 0;
        g_ldUnk8C = 0;
        g_ldStage = 1;
        ScriptSeek(6801.0f);
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x449da0
int LoaderInit(ACTOR *a)
{
    BODY *body;
    ACTOR_INST *inst;

    g_loader = a;
    body = a->body;
    a->health = 1.0f;
    LockdownSetCallback("boss intro", LoaderLockIntro);
    LockdownSetCallback("boss 1", LoaderLock1);
    LockdownSetCallback("boss 2", LoaderLock2);
    LockdownSetCallback("boss 3", LoaderLock3);
    LockdownSetCallback("boss 4", LoaderLock4);
    LockdownSetCallback("boss 5", LoaderLock5);
    LockdownSetCallback("boss 6", LoaderLock6);
    LockdownSetCallback("boss 7", LoaderLock7);
    g_ldArmor = 1.0f;
    g_ldMove = 0;
    g_ldStage = 0;
    g_ldRelease = 0;
    g_ldUnk8C = 0;
    g_ldFire = 0;
    g_ldFlash = 0;
    g_ldUnkDC = 1.0f;
    g_ldCannonHealth = 1.0f;
    g_ldAttacks = 0;
    g_ldShowBar = 0;
    g_ldStart = 1;
    g_ldSpeed = 1.0f;
    g_ldToughness = 1.0f;
    g_ldUnk1000 = 0;

    g_ldGun = SpawnChild(a, 0x2001D, a->def);
    inst = &g_ldGun->inst;
    inst->attach = a;
    inst->bone = 14;
    inst->attachOfs.x = 0.43f;
    inst->attachOfs.y = 0;
    inst->attachOfs.z = 0;
    g_ldGun->ang.x = 0;
    g_ldGun->ang.y = 1.5707964f;
    g_ldGun->ang.z = 0;
    g_ldGun->onUpdate = (void (*)(ACTOR *))LoaderGunUpdate;
    g_ldGun->onTouch = LoaderGunTouch;
    g_ldGun->onDraw = NULL;

    g_ldCannon = SpawnChild(a, 0x200BF, a->def);
    inst = &g_ldCannon->inst;
    inst->attach = a;
    inst->bone = 13;
    inst->attachOfs.x = 0.4f;
    inst->attachOfs.y = -0.054f;
    inst->attachOfs.z = 0.247f;
    g_ldCannon->ang.x = 0;
    g_ldCannon->ang.y = 1.5707964f;
    g_ldCannon->ang.z = 0;
    g_ldCannon->onUpdate = (void (*)(ACTOR *))LoaderCannonUpdate;
    g_ldCannon->onTouch = LoaderCannonTouch;
    g_ldCannon->onDraw = NULL;

    g_ldDriver = SpawnChild(a, 0x1000E, a->def);
    g_ldDriver->onDraw = NULL;
    AnimStop(g_ldDriver);
    g_ldCrate = NULL;
    AiSetState(&body->ai, 0x207);
    AnimSet(a, 0, 1.0f);
    BodyPose(body);
    AnimSetThen(a, 484.0f, 744.0f, LoaderIntroDone);
    BodyPose(body);
    BossBarResetTrail(1, a->health, 0.34f);
    return 0;
}

/* Wireframe view while the camera scans the loader (states 0x1xx). */
// FUNCTION: ABH 0x44a1f0
int LoaderDrawXray(ACTOR *a)
{
    float rect[4];
    AI_CTRL *ai;
    BODY *body;
    BODY *driver;
    VEC3 seat;
    float m[16];
    unsigned int color;
    float x;
    float y;
    float w;
    float h;
    float line;

    body = a->body;
    ai = &body->ai;
    BossCamGetRect(rect);
    SetOrtho();
    DrawBorderRect(rect[0], rect[3], rect[2], rect[1], 0xFF00, 0xB0000000, 1.0f);
    SetPerspective();
    rect[1] = 600.0f - rect[1];
    rect[3] = 600.0f - rect[3];
    ActorDrawHighlight(a, rect);
    driver = g_ldDriver->body;
    driver->ai.anim.frame = body->ai.anim.frame;
    g_ldDriver->ang = a->ang;
    seat.x = 0;
    seat.y = -1.6f;
    seat.z = 0.3f;
    MatFromEulerPos(m, &a->ang, &a->pos);
    MatTransform(&seat, m, &g_ldDriver->pos);
    ActorDrawHighlight(g_ldDriver, rect);
    color = 0xFF00;
    if (ai->state == 0x102 || ai->state == 0x103) {
        if (g_blinkFlags & 8)
            color = 0xFF0000FF;
        else
            color = 0xFF000088;
    }
    if (g_ldGun)
        PropDrawXray(g_ldGun, rect, color & 0xFFFFFF);
    if (g_ldCannon)
        PropDrawXray(g_ldCannon, rect, color);
    if (ai->state == 0x103) {
        SetOrtho();
        if (g_unk7163F7C == 1) {
            x = 560.0f;
            y = 300.0f;
            DrawAtlasImage(3, (int)x, (int)y);
        } else {
            x = 500.0f;
            w = 290.0f;
            h = 150.0f;
            y = 300.0f - h * 0.5f;
            line = 35.0f;
            DrawBorderRect(x, y, x + w, y + h, 0xFF00, 0xB0000000, 1.0f);
            x += 5.0f;
            y += 5.0f;
            TextDraw(3, "RENEGADE LOADER", x, y);
            y += line;
            TextDraw(3, "SYNTHETIC DRIVER", x, y);
            y += line;
            TextDraw(3, "ANALYSIS COMPLETE", x, y);
            y += line;
            if (g_blinkFlags & 8)
                TextColor(0xFF0000FF);
            else
                TextColor(0xFF000088);
            TextDraw(3, "WEAK POINT", x, y);
        }
        TextColor(0xFFFFFFFF);
        SetPerspective();
    }
    return 0;
}

/* Turns the loader about Y by step towards target. Returns 1 when it already
 * faces it best. A loader that has flipped over (both X and Z beyond 135
 * degrees) is first turned back upright. */
// FUNCTION: ABH 0x44a5f0
int LoaderTurnToward(ACTOR *a, VEC3 *target, float step)
{
    float d0;
    float d1;
    float d2;
    float m[16];
    VEC3 zAxis;
    VEC3 dir;
    VEC3 f0;
    VEC3 f1;
    VEC3 f2;
    VEC3 ang;
    VEC3 up;

    if (FAbs(a->ang.x) > 2.3561945f && FAbs(a->ang.z) > 2.3561945f) {
        a->ang.x += 3.1415927f;
        a->ang.y = 3.1415927f - a->ang.y;
        a->ang.z += 3.1415927f;
        while (a->ang.x > 3.1415927f)
            a->ang.x -= 6.2831855f;
        while (a->ang.y > 3.1415927f)
            a->ang.y -= 6.2831855f;
        while (a->ang.z > 3.1415927f)
            a->ang.z -= 6.2831855f;
    }
    dir.x = target->x - a->pos.x;
    dir.y = 0;
    dir.z = target->z - a->pos.z;
    VecNormalize(&dir.x);
    zAxis.x = 0;
    zAxis.y = 0;
    zAxis.z = 1.0f;
    ang.x = a->ang.x;
    ang.y = a->ang.y;
    ang.z = a->ang.z;
    MatrixFromEuler(m, &ang);
    up.x = m[4];
    up.y = m[5];
    up.z = m[6];
    if (up.y < 0.8f && up.y > -0.8f)
        return 0;
    f0.x = m[8];
    f0.y = m[9];
    f0.z = m[10];
    f0.y = 0;
    d0 = VecDot(&dir.x, &f0.x);
    ang.y += step;
    MatrixFromEuler(m, &ang);
    f1.x = m[8];
    f1.y = m[9];
    f1.z = m[10];
    f1.y = 0;
    d1 = VecDot(&dir.x, &f1.x);
    ang.y -= 2.0f * step;
    MatrixFromEuler(m, &ang);
    f2.x = m[8];
    f2.y = m[9];
    f2.z = m[10];
    f2.y = 0;
    d2 = VecDot(&dir.x, &f2.x);
    if (d0 > d1 && d0 > d2)
        return 1;
    if (d1 > d2) {
    } else {
        step = -step;
    }
    a->ang.y += step;
    while (a->ang.y > 3.1415927f)
        a->ang.y -= 6.2831855f;
    return 0;
}

/* Points the actor at the camera. */
// FUNCTION: ABH 0x44a9d0
void ActorFaceCamera(ACTOR *a)
{
    VEC3 dir;

    CamGetPos(&dir);
    dir.x -= a->pos.x;
    dir.y -= a->pos.y;
    dir.z -= a->pos.z;
    VecNormalize(&dir.x);
    DirToAngles(&a->ang, &dir);
}
