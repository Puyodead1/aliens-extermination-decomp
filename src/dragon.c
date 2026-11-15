/*
 * dragon.c - the Alien Dragon boss (type 0x1000C) of level 3. It flies in,
 * is scanned (the "ANALYSIS COMPLETE / WEAK POINT" box), then circles
 * between attack runs in four stages. Each stage has its own set of flight
 * paths, and every run brings two escort drones (dburster, type 0x1000F)
 * along paths of their own. It can only be hurt while it flies an attack
 * run (armour first, then health); a quarter of its health ends a stage,
 * and below 5% it flies its death entrance and dives at the camera. Its AI
 * state machine is dragon_ai.
 *
 * Original object boundaries: functions 0x40D6E0..0x41068F, data
 * 0x517FB8..0x519177 (animation ranges, flight paths, moves and drops,
 * then 0x318 unreferenced zero bytes), bss 0x71656A0..0x716570F.
 */
#include <stdlib.h>
#include <string.h>
#include "abh.h"

/* One attack run: the dragon's paths and its two escorts' paths. */
typedef struct DRAGON_PATH {
    char in[0x20];                  /* 0x00: attack approach */
    char entrance[0x20];            /* 0x20: circling in */
    char escort1Entrance[0x20];     /* 0x40 */
    char escort1In[0x20];           /* 0x60 */
    char escort2Entrance[0x20];     /* 0x80 */
    char escort2In[0x20];           /* 0xA0 */
} DRAGON_PATH;

/* Animation ranges, looked up by DragonAnimFind. */
// GLOBAL: ABH 0x517fb8
QANIM g_dragonAnims[21] = {
    { "DRDIVE", 0, 0, 60.0f },
    { "DRDIVETOFLY", 61.0f, 61.0f, 111.0f },
    { "DRFLY", 112.0f, 112.0f, 157.0f },
    { "DRFLYL", 158.0f, 158.0f, 203.0f },
    { "DRFLYR", 204.0f, 204.0f, 249.0f },
    { "DRFLYVERTICAL", 250.0f, 250.0f, 295.0f },
    { "DRBITE", 296.0f, 296.0f, 386.0f },
    { "DRDIE", 387.0f, 387.0f, 437.0f },
    { "DRFALL", 438.0f, 438.0f, 528.0f },
    { "DRHITHEAD", 529.0f, 529.0f, 709.0f },
    { "DRHITL", 710.0f, 710.0f, 760.0f },
    { "DRHITR", 761.0f, 761.0f, 811.0f },
    { "DRHITSTOM", 812.0f, 812.0f, 862.0f },
    { "DRHOVER", 863.0f, 863.0f, 943.0f },
    { "DRMARINEAIR", 944.0f, 944.0f, 1141.0f },
    { "DRMARINEKILL", 1142.0f, 1142.0f, 1322.0f },
    { "DRMARINEPICK", 1323.0f, 1323.0f, 1497.0f },
    { "DRSCRACH", 1498.0f, 1558.0f, 1598.0f },
    { "DRSPIT", 1599.0f, 1629.0f, 1644.0f },
    { "DRSPITLONG", 1645.0f, 1675.0f, 1690.0f },
    { "DRTAILATTACK", 1691.0f, 1791.0f, 1841.0f },
};

/* Attack runs of each stage. */
// GLOBAL: ABH 0x5185f8
DRAGON_PATH g_dragonPaths1[3] = {
    { "BOSS_LD1_01_in", "BOSS_LD1_01_Entrance",
      "ESCORT_01_01_01_entrance", "ESCORT_01_01_01_in",
      "ESCORT_01_01_02_entrance", "ESCORT_01_01_02_in" },
    { "BOSS_LD1_02_in", "BOSS_LD1_02_Entrance",
      "ESCORT_01_02_01_entrance", "ESCORT_01_02_01_in",
      "ESCORT_01_02_02_entrance", "ESCORT_01_02_02_in" },
    { "BOSS_LD1_03_in", "BOSS_LD1_03_Entrance",
      "ESCORT_01_03_01_entrance", "ESCORT_01_03_01_in",
      "ESCORT_01_03_02_entrance", "ESCORT_01_03_02_in" },
};

// GLOBAL: ABH 0x518838
DRAGON_PATH g_dragonPaths2[3] = {
    { "BOSS_LD2_01_in", "BOSS_LD2_01_entrance",
      "ESCORT_02_01_01_entrance", "ESCORT_02_01_01_in",
      "ESCORT_02_01_02_entrance", "ESCORT_02_01_02_in" },
    { "BOSS_LD2_02_in", "BOSS_LD2_02_entrance",
      "ESCORT_02_02_01_entrance", "ESCORT_02_02_01_in",
      "ESCORT_02_02_02_entrance", "ESCORT_02_02_02_in" },
    { "BOSS_LD2_03_in", "BOSS_LD2_03_entrance",
      "ESCORT_02_03_01_entrance", "ESCORT_02_03_01_in",
      "ESCORT_02_03_02_entrance", "ESCORT_02_03_02_in" },
};

// GLOBAL: ABH 0x518a78
DRAGON_PATH g_dragonPaths3[3] = {
    { "BOSS_LD_03_01_in", "BOSS_LD_03_01_Entrance",
      "ESCORT_03_01_01_entrance", "ESCORT_03_01_01_in",
      "ESCORT_03_01_02_entrance", "ESCORT_03_01_02_in" },
    { "BOSS_LD_03_02_in", "BOSS_LD_03_02_Entrance",
      "ESCORT_03_02_01_entrance", "ESCORT_03_02_01_in",
      "ESCORT_03_02_02_entrance", "ESCORT_03_02_02_in" },
    { "BOSS_LD_03_03_in", "BOSS_LD_03_03_Entrance",
      "ESCORT_03_03_01_entrance", "ESCORT_03_03_01_in",
      "ESCORT_03_03_02_entrance", "ESCORT_03_03_02_in" },
};

// GLOBAL: ABH 0x518cb8
DRAGON_PATH g_dragonPaths4[2] = {
    { "BOSS_LD_04_01_in1", "BOSS_LD_04_entrance_1",
      "ESCORT_04_01_01_entrance", "ESCORT_04_01_01_in1",
      "ESCORT_04_02_01_entrance", "ESCORT_04_02_01_in1" },
    { "BOSS_LD_04_01_in2", "BOSS_LD_04_entrance_2",
      "ESCORT_04_01_01_entrance", "ESCORT_04_01_01_in1",
      "ESCORT_04_02_01_entrance", "ESCORT_04_02_01_in1" },
};

/* Bites at the end of an attack run, picked by MovePick. */
// GLOBAL: ABH 0x518e38
QMOVE g_dragonMoves[2] = {
    { 75, 1599.0f, 1644.0f, 1629.0f, 3 },
    { 100, 1498.0f, 1598.0f, 1558.0f, 1 },
};

/* Pickups dropped by the escorts (DragonDrop). */
// GLOBAL: ABH 0x518e60
DROP g_dragonDrops[4] = {
    { 50, 0x200A9 },
    { 85, 0x200AA },
    { 90, 0x200AC },
    { 100, 0x20141 },
};

// GLOBAL: ABH 0x71656a0
float g_drArmor;

/* 1 to 4, then past the last stage. */
// GLOBAL: ABH 0x71656a4
int g_drStage;

/* Set while a lockdown waits for the dragon to finish something. */
// GLOBAL: ABH 0x71656a8
int g_drBusy;

// GLOBAL: ABH 0x71656ac
int g_drPrevPath;

// GLOBAL: ABH 0x71656b0
int g_drPath;

/* The stage's share of health is gone: move on after this run. */
// GLOBAL: ABH 0x71656b8
static int g_drNextStage;

/* Camera frame each stage's circling ends at. Read as g_drTimes[stage - 1],
 * which reaches back across g_drNextStage: the two are file statics so they
 * stay together, in this order. */
// GLOBAL: ABH 0x71656bc
static int g_drTimes[4];

// GLOBAL: ABH 0x71656cc
DRAGON_PATH *g_drPathTab;

// GLOBAL: ABH 0x71656d0
ACTOR *g_drEscorts[2];

// GLOBAL: ABH 0x71656d8
BODY *g_drEscortBody[2];

// GLOBAL: ABH 0x71656e0
ACTOR_DEF *g_drEscortDef[2];

/* Set when the escort was shot down (DragonEscortSet). */
// GLOBAL: ABH 0x71656e8
int g_drEscortDead[2];

/* Below 5% health: the death entrance is next. */
// GLOBAL: ABH 0x71656f0
int g_drDying;

/* The death entrance has been flown: it can be hurt again. */
// GLOBAL: ABH 0x71656f4
int g_drFinal;

// GLOBAL: ABH 0x71656f8
int g_drActive;

/* The scanner prop riding on the dragon's head. */
// GLOBAL: ABH 0x71656fc
ACTOR *g_drScanner;

// GLOBAL: ABH 0x7165700
int g_drUnk700;

// GLOBAL: ABH 0x7165704
float g_drSpeed;

// GLOBAL: ABH 0x7165708
float g_drToughness;

// GLOBAL: ABH 0x716570c
int g_drUnk70C;

// FUNCTION: ABH 0x40d6e0
QANIM *DragonAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 21; i++) {
        q = &g_dragonAnims[i];
        if (*(int *)q->name == id)
            return &g_dragonAnims[i];
    }
    DebugPrintf("Unresolved animation for dragon");
    return g_dragonAnims;
}

/* The boss camera has reached the dragon (camera.c). */
// FUNCTION: ABH 0x40d780
int DragonActivate(ACTOR *a)
{
    g_drActive = 1;
    return 0;
}

/* Lockdown "49A_Dragon_Scan": holds until the scan is over, then drops
 * the scanner. */
// FUNCTION: ABH 0x40d7c0
int DragonScanHold(ACTOR *a)
{
    if (g_drBusy) {
        ActorRemove(g_drScanner);
        g_drScanner = 0;
        g_drBusy = 0;
        return 0;
    }
    return 1;
}

/* Lockdowns "50_BOSS_LD_01".."53_BOSS_LD_04": hold until the stage ends. */
// FUNCTION: ABH 0x40d840
int DragonStageHold1(ACTOR *a)
{
    if (g_drBusy) {
        g_drBusy = 0;
        g_drNextStage = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x40d8a0
int DragonStageHold2(ACTOR *a)
{
    if (g_drBusy) {
        g_drBusy = 0;
        g_drNextStage = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x40d900
int DragonStageHold3(ACTOR *a)
{
    if (g_drBusy) {
        g_drBusy = 0;
        g_drNextStage = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x40d960
int DragonStageHold4(ACTOR *a)
{
    if (g_drBusy) {
        g_drBusy = 0;
        g_drNextStage = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x40d9c0
int DragonInit(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    ACTOR_INST *inst;

    body = a->body;
    ai = &body->ai;
    AnimSet(a, 250.0f, 295.0f);
    g_drArmor = 1.0f;
    g_drBusy = 0;
    g_drPrevPath = -1;
    g_drPath = -1;
    g_drNextStage = 0;
    g_drStage = 1;
    a->state = 1;
    g_drTimes[0] = 6217;
    g_drTimes[1] = 6363;
    g_drTimes[2] = 6765;
    g_drTimes[3] = 7100;
    g_drDying = 0;
    g_drFinal = 0;
    g_drActive = 0;
    g_drUnk700 = 0;
    g_drSpeed = 1.0f;
    g_drToughness = 1.0f;
    g_drUnk70C = 0;
    g_drEscortDead[0] = 1;
    g_drEscortDead[1] = 1;
    g_drEscorts[0] = 0;
    g_drEscorts[1] = 0;
    g_drEscortBody[0] = 0;
    g_drEscortBody[1] = 0;
    g_drEscortDef[0] = 0;
    g_drEscortDef[1] = 0;
    LockdownSetCallback("49A_Dragon_Scan", DragonScanHold);
    LockdownSetCallback("50_BOSS_LD_01", DragonStageHold1);
    LockdownSetCallback("51_BOSS_LD_02", DragonStageHold2);
    LockdownSetCallback("52_BOSS_LD_03", DragonStageHold3);
    LockdownSetCallback("53_BOSS_LD_04", DragonStageHold4);
    PathStart(a, "BOSS_Entrance");
    a->pathSpeed = 0.41666666f;
    PathSync(a);
    AiSetState(ai, 1);
    SoundPlay3D(Unk4977F0(3) + 0xDB, -1, 0, 1.0f, 1.0f, a->pos);
    g_drScanner = SpawnChild(a, 0x2016C, a->def);
    inst = &g_drScanner->inst;
    inst->attach = a;
    inst->bone = 14;
    inst->attachOfs.x = 0;
    inst->attachOfs.y = -0.077f;
    inst->attachOfs.z = -0.129f;
    g_drScanner->ang.x = 0;
    g_drScanner->ang.y = 0;
    g_drScanner->ang.z = 0;
    g_drScanner->onUpdate = (void (*)(ACTOR *))DragonScannerUpdate;
    g_drScanner->onTouch = 0;
    g_drScanner->onDraw = 0;
    return 0;
}

/* An escort was shot down (dead = 1) (dburster). */
// FUNCTION: ABH 0x40dd50
void DragonEscortSet(ACTOR *a, int dead)
{
    if (a == g_drEscorts[0])
        g_drEscortDead[0] = dead;
    else if (a == g_drEscorts[1])
        g_drEscortDead[1] = dead;
}

// FUNCTION: ABH 0x40ddc0
int DragonDraw(ACTOR *a)
{
    int r;
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    if ((ai->state & 0xF00) == 0x100)
        return DragonDrawHud(a);
    r = ActorDrawParts(a);
    return r;
}

/* Keeps the scanner on bone 14 of the dragon. */
// FUNCTION: ABH 0x40de60
int DragonScannerUpdate(ACTOR *a)
{
    ACTOR_INST *inst;
    BODY *body;

    inst = &a->inst;
    MatFromAnglesPosScale(inst->matrix, &a->ang, &inst->attachOfs, a->scale);
    body = inst->attach->body;
    MatMul(body->skel->bones[inst->bone], inst->matrix, inst->matrix);
    a->pos.x = inst->matrix[12];
    a->pos.y = inst->matrix[13];
    a->pos.z = inst->matrix[14];
    MatGetRotation(inst->matrix2, inst->matrix);
    a->ang.x = 0;
    return 0;
}

/* Out of health: falls along its death path; escorts still flying burst. */
// FUNCTION: ABH 0x40df60
void DragonDie(ACTOR *a)
{
    BODY *body;

    body = a->body;
    g_drBusy = 1;
    SoundPlay3D(Unk4977F0(2) + 0xD9, -1, 0, 1.0f, 1.0f, a->pos);
    PathStart(a, "BOSS_LD_04_die");
    a->pathSpeed = 0.16666667f;
    PathUpdateSpeed(a);
    AiSetState(&body->ai, 0xF01);
    SoundStop(0xF);
    SoundUnqueue(0xF);
    SoundPlay3D(0x5B, 0xB, 0, 1.0f, 1.0f, g_listenerPos);
    if (!g_drEscortDead[0])
        DbursterBurst(g_drEscorts[0], &g_drEscorts[0]->pos, 0);
    if (!g_drEscortDead[1])
        DbursterBurst(g_drEscorts[1], &g_drEscorts[1]->pos, 0);
}

// FUNCTION: ABH 0x40e100
int DragonFall(ACTOR *a)
{
    AnimPlay(a, 438.0f, 528.0f);
    return 0;
}

/* End of a flinch: back to flying. */
// FUNCTION: ABH 0x40e160
int DragonRecover(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AnimPlay(a, 250.0f, 295.0f);
    AiSetState(&body->ai, 0x206);
    return 0;
}

/* Damage counts only while it flies an attack run: armour first, health
 * once the armour is gone. */
// FUNCTION: ABH 0x40e1e0
int DragonHurt(ACTOR *a, float dmg, float armorDmg)
{
    BODY *body;
    AI_CTRL *ai;
    int open;

    body = a->body;
    ai = &body->ai;
    open = 0;
    if (ai->state == 0x20A || ai->state == 0x300 || ai->state == 0x200)
        open = 1;
    if (g_drDying && !g_drFinal)
        return 0;
    a->health = a->health - dmg;
    if (a->health <= 0.05f && !g_drDying) {
        g_drDying = 1;
        AiSetState(&body->ai, 0xD01);
        AnimPlayThen(a, 812.0f, 862.0f, DragonRecover);
        return 0;
    }
    if (g_drStage < 4 && a->health < 1.0f - g_drStage * 0.25f)
        g_drNextStage = 1;
    if (a->health <= 0 && a->state == 1) {
        a->state = 2;
        AiSetState(&body->ai, 0xE01);
        AnimPlayThen(a, 387.0f, 437.0f, DragonFall);
        DragonDie(a);
        a->health = 0;
    } else if (open) {
        if (g_drArmor > 0) {
            g_drArmor = g_drArmor - armorDmg;
            if (g_drArmor <= 0) {
                g_drArmor = 0;
                AiSetState(&body->ai, 0xD01);
                AnimPlayThen(a, 812.0f, 862.0f, DragonRecover);
            }
        }
    }
    return 0;
}

/* Caught in a blast centred on p. */
// FUNCTION: ABH 0x40e470
int DragonHitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    BODY *body;
    float dmg;
    float armorDmg;

    dmg = 0;
    armorDmg = 0;
    if (!g_drActive)
        return 0;
    if (a->state != 1)
        return 0;
    body = a->body;
    d = VecDist(&a->pos, p);
    if (radius * 2.0f < d)
        return 0;
    PieceSpawn(3, p, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, p, &g_unkA05728, 0x200AF, 1);
    PieceSpawn(3, p, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, p, &g_unkA05728, 0x200AF, 1);
    PieceSpawn(3, p, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, p, &g_unkA05728, 0x200AF, 1);
    dmg = 0.02f;
    armorDmg = 0.12f;
    dmg = dmg / g_drToughness;
    armorDmg = armorDmg / g_drToughness;
    DragonHurt(a, dmg, armorDmg);
    return 0;
}

/* Shot: flashes the group of body parts around the one that was hit. */
// FUNCTION: ABH 0x40e630
int DragonTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    float dmg;
    float armorDmg;

    dmg = 0;
    armorDmg = 0;
    if (!g_drActive)
        return 0;
    SoundPlay3D(Unk4977F0(3) + 0x6F, -1, 0, 1.0f, 1.0f, a->pos);
    HitFxAdd(&hit->pos, &p->aimDir);
    if (a->state & 6)
        return 0;
    body = a->body;
    dmg = 0.004f;
    armorDmg = 0.04f;
    dmg = dmg / g_drToughness;
    armorDmg = armorDmg / g_drToughness;
    switch (hit->part) {
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
        body->parts[1].flash = 5;
        body->parts[2].flash = 5;
        body->parts[3].flash = 5;
        body->parts[4].flash = 5;
        body->parts[5].flash = 5;
        body->parts[6].flash = 5;
        body->parts[7].flash = 5;
        body->parts[8].flash = 5;
        body->parts[9].flash = 5;
        break;
    case 0:
        body->parts[hit->part].flash = 5;
        break;
    case 10: case 11: case 12: case 13:
        body->parts[10].flash = 5;
        body->parts[11].flash = 5;
        body->parts[12].flash = 5;
        body->parts[13].flash = 5;
        break;
    case 14: case 15: case 16: case 17: case 18: case 19:
        body->parts[hit->part].flash = 5;
        break;
    case 20: case 21: case 22: case 23: case 24: case 25: case 26: case 27:
        body->parts[20].flash = 5;
        body->parts[21].flash = 5;
        body->parts[22].flash = 5;
        body->parts[23].flash = 5;
        body->parts[24].flash = 5;
        body->parts[25].flash = 5;
        body->parts[26].flash = 5;
        body->parts[27].flash = 5;
        break;
    case 28: case 29: case 30: case 31: case 32: case 33: case 34: case 35:
        body->parts[28].flash = 5;
        body->parts[29].flash = 5;
        body->parts[30].flash = 5;
        body->parts[31].flash = 5;
        body->parts[32].flash = 5;
        body->parts[33].flash = 5;
        body->parts[34].flash = 5;
        body->parts[35].flash = 5;
        break;
    case 36: case 37: case 38: case 39: case 40: case 41: case 42: case 43:
    case 44:
        body->parts[36].flash = 5;
        body->parts[37].flash = 5;
        body->parts[38].flash = 5;
        body->parts[39].flash = 5;
        body->parts[40].flash = 5;
        body->parts[41].flash = 5;
        body->parts[42].flash = 5;
        body->parts[43].flash = 5;
        body->parts[44].flash = 5;
        break;
    case 45: case 46: case 47: case 48: case 49: case 50: case 51: case 52:
        body->parts[45].flash = 5;
        body->parts[46].flash = 5;
        body->parts[47].flash = 5;
        body->parts[48].flash = 5;
        body->parts[49].flash = 5;
        body->parts[50].flash = 5;
        body->parts[51].flash = 5;
        body->parts[52].flash = 5;
        break;
    }
    PieceSpawn(3, &hit->pos, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, &hit->pos, &g_unkA05728, 0x200AF, 1);
    DragonHurt(a, dmg, armorDmg);
    return 0;
}

/* End of a bite: flies off. */
// FUNCTION: ABH 0x40ecd0
int DragonFlyOff(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AnimPlay(a, 112.0f, 157.0f);
    AiSetState(&body->ai, 0x20B);
    return 0;
}

/* End of the last bite. */
// FUNCTION: ABH 0x40ed50
int DragonDiveEnd(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AnimPlay(a, 112.0f, 157.0f);
    AiSetState(&body->ai, 0x20E);
    return 0;
}

/* Entrance flown: the scanning pass. */
// FUNCTION: ABH 0x40edd0
void DragonScan(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AnimPlay(a, 112.0f, 157.0f);
    PathStart(a, "BOSS_Scan");
    a->pathSpeed = 0.41666666f;
    PathUpdateSpeed(a);
    AiSetState(&body->ai, 0x201);
}

/* Scan over: leaves to circle, with the first stage's runs. */
// FUNCTION: ABH 0x40ee70
void DragonScanExit(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AnimPlay(a, 112.0f, 157.0f);
    PathStart(a, "BOSS_Scan_Exit");
    a->pathSpeed = 0.2f;
    PathUpdateSpeed(a);
    AiSetState(&body->ai, 0x20C);
    switch (g_drStage) {
    case 1:
        g_drPathTab = g_dragonPaths1;
        break;
    case 2:
        g_drPathTab = g_dragonPaths2;
        break;
    case 3:
        g_drPathTab = g_dragonPaths3;
        break;
    case 4:
        g_drPathTab = g_dragonPaths4;
        break;
    }
}

/* Circled long enough: flies the attack approach at the camera. */
// FUNCTION: ABH 0x40ef90
void DragonAttack(ACTOR *a)
{
    BODY *body;

    body = a->body;
    SoundPlay3D(Unk4977F0(3) + 0xDB, -1, 0, 1.0f, 1.0f, a->pos);
    PathStart(a, g_drPathTab[g_drPath].in);
    a->pathSpeed = 0.25f;
    PathUpdateSpeed(a);
    AiSetState(&body->ai, 0x300);
    AnimPlay(a, 112.0f, 157.0f);
}

/* An escort has flown its entrance: on to its attack path (dburster). */
// FUNCTION: ABH 0x40f0a0
int DragonEscortIn(ACTOR *a)
{
    BODY *body;

    body = a->body;
    if (a == g_drEscorts[0])
        strcpy(a->def->path, g_drPathTab[g_drPath].escort1In);
    else
        strcpy(a->def->path, g_drPathTab[g_drPath].escort2In);
    PathStart(a, a->def->path);
    a->pathSpeed = 0.16666667f;
    PathUpdateSpeed(a);
    body = a->body;
    AiSetState(&body->ai, 0x405);
    return 0;
}

// FUNCTION: ABH 0x40f1c0
int DragonStrike(ACTOR *a)
{
    a->prey = PlayerNextAlive(a);
    ActorHitPlayer(a, 9999.0f, a->unk1BC);
    return 0;
}

// FUNCTION: ABH 0x40f230
void DragonDeathEntrance(ACTOR *a)
{
    BODY *body;

    body = a->body;
    PathStart(a, "BOSS_DEATH_ENTRANCE");
    a->pathSpeed = 0.33333334f;
    PathUpdateSpeed(a);
    AiSetState(&body->ai, 0x20D);
    AnimPlay(a, 112.0f, 157.0f);
    SoundPlay3D(Unk4977F0(3) + 0xDB, -1, 0, 1.0f, 1.0f, a->pos);
}

/* Close to the camera: bites. */
// FUNCTION: ABH 0x40f330
void DragonBite(ACTOR *a)
{
    BODY *body;
    QMOVE *m;

    body = a->body;
    SoundPlay3D(Unk4977F0(3) + 0xDB, -1, 0, 1.0f, 1.0f, a->pos);
    AiSetState(&body->ai, 0x200);
    m = MovePick(g_dragonMoves);
    AnimPlayThen(a, m->start, m->end, DragonFlyOff);
    AnimEventOnce(a, m->event, DragonStrike);
    a->unk1BC = m->next;
}

/* The last attack: dives and bites until it dies. */
// FUNCTION: ABH 0x40f450
void DragonDive(ACTOR *a)
{
    BODY *body;
    QMOVE *m;

    body = a->body;
    SoundPlay3D(Unk4977F0(3) + 0xDB, -1, 0, 1.0f, 1.0f, a->pos);
    AiSetState(&body->ai, 0x305);
    m = MovePick(g_dragonMoves);
    AnimPlayThen(a, m->start, m->end, DragonDiveEnd);
    AnimEventOnce(a, m->event, DragonStrike);
    a->unk1BC = m->next;
}

/* Spawns the two escorts, or brings back the ones already made. */
// FUNCTION: ABH 0x40f570
void DragonSpawnEscorts(ACTOR *a)
{
    if (!g_drEscorts[0]) {
        g_drEscorts[0] = SpawnChild(a, 0x1000F, a->def);
        g_drEscortBody[0] = g_drEscorts[0]->body;
        g_drEscortDef[0] = g_drEscorts[0]->def;
    } else {
        g_drEscorts[0] = SpawnActorBody(g_drEscortDef[0], g_drEscortBody[0]);
    }
    strcpy(g_drEscorts[0]->def->path, g_drPathTab[g_drPath].escort1Entrance);
    PathStart(g_drEscorts[0], g_drEscorts[0]->def->path);
    g_drEscorts[0]->pathSpeed = 0.33333334f;
    PathUpdateSpeed(g_drEscorts[0]);
    g_drEscortDead[0] = 0;
    if (!g_drEscorts[1]) {
        g_drEscorts[1] = SpawnChild(a, 0x1000F, a->def);
        g_drEscortBody[1] = g_drEscorts[1]->body;
        g_drEscortDef[1] = g_drEscorts[1]->def;
    } else {
        g_drEscorts[1] = SpawnActorBody(g_drEscortDef[1], g_drEscortBody[1]);
    }
    strcpy(g_drEscorts[1]->def->path, g_drPathTab[g_drPath].escort2Entrance);
    PathStart(g_drEscorts[1], g_drEscorts[1]->def->path);
    g_drEscorts[1]->pathSpeed = 0.33333334f;
    PathUpdateSpeed(g_drEscorts[1]);
    g_drEscortDead[1] = 0;
}

/* Starts a new attack run on a random path other than the last one. */
// FUNCTION: ABH 0x40f7a0
void DragonNextRun(ACTOR *a)
{
    BODY *body;
    int r;

    body = a->body;
    r = rand() % 100;
    if (g_drStage < 4)
        r = r % 3;
    else
        r = r % 2;
    if (r == g_drPath)
        r = g_drPath + 1;
    if (g_drStage < 4)
        r = r % 3;
    else
        r = r % 2;
    g_drPrevPath = g_drPath;
    g_drPath = r;
    PathStart(a, g_drPathTab[g_drPath].entrance);
    DragonSpawnEscorts(a);
    a->pathSpeed = 0.33333334f;
    PathUpdateSpeed(a);
    AiSetState(&body->ai, 0x20A);
    AnimPlay(a, 112.0f, 157.0f);
    SoundPlay3D(Unk4977F0(3) + 0xDB, -1, 0, 1.0f, 1.0f, a->pos);
}

/* Next stage: new runs, and a more damaged skin. */
// FUNCTION: ABH 0x40f970
void DragonNextStage(ACTOR *a)
{
    BODY *body;
    int i;

    i = 0;
    body = a->body;
    g_drBusy = 1;
    g_drStage++;
    switch (g_drStage) {
    case 1:
        g_drPathTab = g_dragonPaths1;
        break;
    case 2:
        g_drPathTab = g_dragonPaths2;
        i = 1;
        SkinAttach(body, 0x39, 0, 9999999.0f);
        break;
    case 3:
        g_drPathTab = g_dragonPaths3;
        i = 1;
        TexReload("dragon_weightedTexD1.tga", 0x2E);
        break;
    case 4:
        g_drPathTab = g_dragonPaths4;
        i = 1;
        SkinAttach(body, 0x3A, 0, 9999999.0f);
        break;
    default:
        g_drPathTab = g_dragonPaths4;
        i = 1;
    }
    PathStart(a, g_drPathTab[i].entrance);
    a->pathSpeed = 0;
    PathUpdateSpeed(a);
    AiSetState(&body->ai, 0x20C);
    AnimPlay(a, 250.0f, 295.0f);
}

// FUNCTION: ABH 0x40fb40
int DragonUpdate(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 cam;
    int closed;

    body = a->body;
    ai = &body->ai;
    if (!g_paused)
        ai->timer++;
    if (g_activePlayers == 1) {
        g_drToughness = 1.0f;
        g_drSpeed = 1.0f;
    } else {
        g_drToughness = 1.5f;
        g_drSpeed = 1.5f;
    }
    g_drToughness *= SettingGetF(SET_BOSS3_HEARTINESS);
    g_drSpeed *= SettingGetF(SET_BOSS3_AGGRESSIVENESS);
    closed = 1;
    if ((ai->state == 0x20A || ai->state == 0x300 || ai->state == 0x200)
        && !g_drDying && !g_drFinal)
        closed = 0;
    if (g_drActive)
        BossBarDraw(2, a->health, g_drArmor, closed, 0);
    switch (ai->state) {
    case 1:
        if (PathSync(a))
            DragonScan(a);
        break;
    case 0x201:
        if (PathUpdateSpeed(a))
            BossCamStart(0x19E);
        break;
    case 0x204:
        if (PathUpdateSpeed(a)) {
            g_drBusy = 1;
            DragonScanExit(a);
        }
        break;
    case 0x200:
        break;
    case 0x20C:
        PathUpdateSpeed(a);
        if (CamGetTime() >= g_drTimes[g_drStage - 1])
            DragonNextRun(a);
        break;
    case 0x20A:
        if (PathUpdateSpeed(a)) {
            if (ai->timer > 180.0f * g_drSpeed)
                DragonAttack(a);
        }
        break;
    case 0x300:
        CamGetPos(&cam);
        PathUpdateSpeed(a);
        if (VecDist(&a->pos, &cam) < 4.0f)
            DragonBite(a);
        break;
    case 0x20B:
        PathUpdateSpeed(a);
        if (ai->timer > 60) {
            if (g_drNextStage)
                DragonNextStage(a);
            else if (g_drDying && g_drStage == 4)
                DragonDeathEntrance(a);
            else
                DragonNextRun(a);
            g_drArmor = 1.0f;
        }
        break;
    case 0x206:
        /* climbs back out of a flinch */
        switch (g_drStage) {
        case 1:
            a->pos.y += 0.2;
            break;
        case 2:
            a->pos.y -= 0.2;
            break;
        case 3:
            a->pos.y += 0.2;
            break;
        case 4:
            a->pos.y += 0.2;
            break;
        }
        if (ai->timer > 120) {
            if (g_drNextStage)
                DragonNextStage(a);
            else if (g_drDying && g_drStage == 4)
                DragonDeathEntrance(a);
            else
                DragonNextRun(a);
            g_drArmor = 1.0f;
        }
        break;
    case 0x20D:
        if (PathUpdateSpeed(a)) {
            g_drFinal = 1;
            a->pathSpeed = 0;
            DragonDive(a);
        }
        break;
    case 0x20E:
        if (ai->timer > 60)
            DragonDive(a);
        break;
    case 0x305:
        break;
    case 0xD01:
        a->pos.y += 0.001;
        break;
    case 0xE01:
        PathUpdateSpeed(a);
        break;
    case 0xF01:
        if (PathUpdateSpeed(a))
            ActorRemove(a);
        break;
    case 0x101:
    case 0x102:
        break;
    case 0x103:
        if (ai->timer > 240)
            a->unk1C4 = 0;
        break;
    case 0x104:
        DragonActivate(a);
        break;
    default:
        DebugPrintf("dragon_ai: bad ai state 0x%08X", ai->state);
    }
    return 0;
}

/* Scan view: the boss camera frame, the scanner's x-ray, and the
 * "weak point" box in state 0x103. */
// FUNCTION: ABH 0x410330
int DragonDrawHud(ACTOR *a)
{
    float r[4];
    AI_CTRL *ai;
    BODY *body;
    unsigned int color;
    float x;
    float y;
    float w;
    float h;
    float lineH;

    body = a->body;
    ai = &body->ai;
    BossCamGetRect(r);
    SetOrtho();
    DrawBorderRect(r[0], r[3], r[2], r[1], 0xFF00, 0xB0000000, 1.0f);
    SetPerspective();
    r[1] = 600.0f - r[1];
    r[3] = 600.0f - r[3];
    color = 0xFF00;
    if (ai->state == 0x102 || ai->state == 0x103) {
        if (g_blinkFlags & 8)
            color = 0xFF0000FF;
        else
            color = 0xFF000088;
    }
    PropDrawXray(g_drScanner, r, color);
    color = 0xFF00;
    ActorDrawHighlight(a, r);
    if (ai->state == 0x103) {
        SetOrtho();
        if (g_unk7163F7C == 1) {
            x = 550.0f;
            y = 300.0f;
            DrawAtlasImage(5, x, y);
        } else {
            x = 500.0f;
            w = 290.0f;
            h = 150.0f;
            y = 300.0f - h * 0.5f;
            lineH = 35.0f;
            DrawBorderRect(x, y, x + w, y + h, 0xFF00, 0xB0000000, 1.0f);
            x = x + 5.0f;
            y = y + 5.0f;
            TextDraw(3, "ALIEN DRAGON", x, y);
            y = y + lineH;
            TextDraw(3, "ANALYSIS COMPLETE", x, y);
            y = y + lineH;
            if (g_blinkFlags & 8)
                TextColor(0xFF0000FF);
            else
                TextColor(0xFF000088);
            TextDraw(3, "WEAK POINT", x, y);
        }
        TextColor(-1);
        SetPerspective();
    }
    return 0;
}

/* A pickup from a shot-down escort (dburster). */
// FUNCTION: ABH 0x410610
int DragonDrop(VEC3 pos)
{
    return PickupTossForward(DropPick(g_dragonDrops)->type, pos, 600);
}
