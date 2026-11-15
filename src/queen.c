/*
 * queen.c - the Alien Queen boss. The first part (Queen*) runs the main
 * fight: it walks a path in ten stages, roars, attacks, spawns two warrior
 * guards and can only be hurt while attacking (armour first, then health).
 * The second part (Queen2*) is a later, simpler appearance that chases the
 * player and bites.
 *
 * Original object boundaries: functions 0x466A70..0x46A65F, constants
 * 0x5130F8..0x513280, data 0x9E9030..0x9E97B8, bss 0x68BFB60..0x68BFBE8.
 * The data has two unreferenced gaps (4 bytes at 0x9E940C, 0x40 bytes at
 * 0x9E9668) whose variables are unknown.
 */
#include "abh.h"
#include <math.h>

/* Animation ranges of the queen model. Looked up by QueenAnimFind. */
// GLOBAL: ABH 0x9e9030
QANIM g_queenAnims[13] = {
    { "QFINALDEATH", 0, 0, 210.0f },
    { "QHITCHEST", 211.0f, 211.0f, 281.0f },
    { "QLAND", 282.0f, 282.0f, 482.0f },
    { "QROAR", 483.0f, 483.0f, 783.0f },
    { "QRUN", 784.0f, 784.0f, 824.0f },
    { "QSTANDIDLE", 825.0f, 825.0f, 1065.0f },
    { "QTAILATTACK", 1066.0f, 1116.0f, 1146.0f },
    { "QSCRACHW", 1147.0f, 1147.0f, 1247.0f },
    { "100_RUN", 1248.0f, 1248.0f, 1288.0f },
    { "101_RUNSTOPATTACK", 1289.0f, 1289.0f, 1349.0f },
    { "102_ROAR", 1350.0f, 1350.0f, 1650.0f },
    { "103_BITE", 1651.0f, 1651.0f, 1771.0f },
    { "QROAR2", 1772.0f, 1772.0f, 1973.0f },
};

/* Fight stages, indexed by g_qStage - 1. */
// GLOBAL: ABH 0x9e9410
QSTAGE g_qStages[10] = {
    { 5099, { -676.285f, -150.276f, 14.839f }, { 0, 0, 0 }, "" },
    { 5121, { 0, 0, 0 }, { 0, 0, 0 }, "BOSS_LD_102" },
    { 5260, { 0, 0, 0 }, { 0, 0, 0 }, "BOSS_LD_102B" },
    { 5360, { -675.431f, -135.752f, 5.951f }, { 29.959f, -6.483f, -1.795f }, "" },
    { 5448, { 0, 0, 0 }, { 0, 0, 0 }, "" },
    { 5449, { -676.285f, -150.276f, 14.839f }, { 0, 0, 0 }, "" },
    { 5521, { 0, 0, 0 }, { 0, 0, 0 }, "BOSS_LD_105A" },
    { 5820, { -671.936f, -141.968f, 7.7311f }, { 19.171f, -50.409f, -6.374f }, "" },
    { 6096, { 0, 0, 0 }, { 0, 0, 0 }, "" },
    { 6098, { -676.285f, -150.276f, 14.839f }, { 0, 0, 0 }, "" },
};

/* Attack moves, indexed by g_qMove. */
// GLOBAL: ABH 0x9e96a8
QMOVE g_qMovesA[4] = {
    { 0, 0, 0, 0, 0 },
    { 40, 1772.0f, 1973.0f, 1822.0f, 2 },
    { 40, 483.0f, 783.0f, 583.0f, 2 },
    { 40, 1772.0f, 1973.0f, 1822.0f, 2 },
};

// GLOBAL: ABH 0x9e96f8
QMOVE g_qMovesB[4] = {
    { 0, 0, 0, 0, 0 },
    { 40, 483.0f, 783.0f, 623.0f, 9 },
    { 40, 1147.0f, 1247.0f, 1207.0f, 2 },
    { 40, 1066.0f, 1146.0f, 1116.0f, 10 },
};

// GLOBAL: ABH 0x9e9748
QMOVE g_qMovesC[4] = {
    { 0, 0, 0, 0, 0 },
    { 40, 483.0f, 783.0f, 583.0f, 2 },
    { 40, 483.0f, 783.0f, 583.0f, 2 },
    { 40, 483.0f, 783.0f, 583.0f, 2 },
};

// GLOBAL: ABH 0x9e9798
DROP g_qDrops[4] = {
    { 60, 0x200A9 },
    { 85, 0x20141 },
    { 90, 0x200AA },
    { 100, 0x200AC },
};

/* Second appearance. */
// GLOBAL: ABH 0x68bfb60
ACTOR *g_q2;

// GLOBAL: ABH 0x68bfb64
int g_q2Waiting;

// GLOBAL: ABH 0x68bfb68
int g_q2LastStraw;

// GLOBAL: ABH 0x68bfb6c
int g_q2Leave;

// GLOBAL: ABH 0x68bfb70
int g_q2Unk70;

// GLOBAL: ABH 0x68bfb74
float g_q2Health;

/* Main fight. */
// GLOBAL: ABH 0x68bfba0
float g_qArmor;

// GLOBAL: ABH 0x68bfba4
int g_qStage;

// GLOBAL: ABH 0x68bfba8
int g_qBusy;

// GLOBAL: ABH 0x68bfbac
int g_qHurt;

// GLOBAL: ABH 0x68bfbb0
int g_qUnkB0;

// GLOBAL: ABH 0x68bfbb4
int g_qUnkB4;

// GLOBAL: ABH 0x68bfbb8
int g_qMove;

// GLOBAL: ABH 0x68bfbbc
int g_qUnkBC;

// GLOBAL: ABH 0x68bfbc0
int g_qActive;

// GLOBAL: ABH 0x68bfbc4
int g_qInited;

// GLOBAL: ABH 0x68bfbc8
ACTOR *g_qGuards[2];

// GLOBAL: ABH 0x68bfbd0
BODY *g_qGuardBody[2];

// GLOBAL: ABH 0x68bfbd8
ACTOR_DEF *g_qGuardDef[2];

// GLOBAL: ABH 0x68bfbe0
float g_qSpeed;

// GLOBAL: ABH 0x68bfbe4
float g_qToughness;

/* Compares the first four characters of the name with 'id'. */
// FUNCTION: ABH 0x466a70
QANIM *QueenAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 13; i++) {
        q = &g_queenAnims[i];
        if (*(int *)q->name == id)
            return &g_queenAnims[i];
    }
    DebugPrintf("Unresolved animation for queen");
    return g_queenAnims;
}

// FUNCTION: ABH 0x466b10
int QueenRoarSound(ACTOR *a)
{
    SoundPlay3D(Unk4977F0(4) + 0xE0, -1, 0, 1.0f, 1.0f, g_listenerPos);
    return 0;
}

/* Breath effect while roaring (frames 553..803 of QROAR). */
// FUNCTION: ABH 0x466bb0
int QueenBreath(ACTOR *a)
{
    VEC3 v;
    VEC3 v2;
    BODY *body;
    float i;
    float size;
    float t;
    int frame;
    int lo;
    int hi;
    float f;

    body = a->body;
    AnimPlayKeep(a, 483.0f, 783.0f);
    lo = 553;
    hi = 803;
    frame = body->ai.anim.frame;
    if (frame <= lo || frame >= hi)
        return 0;
    frame = hi - frame;
    f = (float)frame / (hi - lo);
    if (f > 0.9f) {
        t = f - 0.9f;
        t = t * 10.0f;
        t = 1.0f - t;
        t = t * t;
    } else if (f < 0.5f) {
        f = f / 0.5f;
        t = f * f;
    } else {
        t = 1.0f;
    }
    v.x = 0;
    v.y = -sin(0.34906587f);
    v.z = cos(0.34906587f);
    MatRotate(&v, body->skel->bones[20], &v);
    v2.x = 0;
    v2.y = -0.4f;
    v2.z = 0.6f;
    MatTransform(&v2, body->skel->bones[20], &v2);
    size = 0.05f;
    for (i = 0.2f; 0.7f * t > i; i += 0.005f) {
        SprayStream(&v2, &v, i * t, g_unk520EF8, g_unk520F08, size);
        size = size - 0.001f;
    }
    return 0;
}

/* Path events: each clears a pending wait and reports whether there was
 * none. */
// FUNCTION: ABH 0x466e10
int QueenEvt101(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x466e70
int QueenEvt102(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x466ed0
int QueenEvt103(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x466f30
int QueenEvt104(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x466f90
int QueenEvt105(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

/* Not registered by QueenInit. */
// FUNCTION: ABH 0x466ff0
int QueenEvt106(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x467050
int QueenEvt107Slash(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x4670b0
int QueenEvt107Spit(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x467110
int QueenEvt109(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        ScriptSeek(5101.0f);
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x467190
int QueenEvtWarriors1(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x4671f0
int QueenEvtWarriors2(ACTOR *a)
{
    if (g_qBusy) {
        g_qBusy = 0;
        g_qHurt = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x467250
int QueenActivate(ACTOR *a)
{
    g_qActive = 1;
    return 0;
}

// FUNCTION: ABH 0x467290
int QueenInit(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AnimSet(a, 825.0f, 1065.0f);
    a->health = 1.0f;
    g_qUnkB0 = 0;
    g_qArmor = 1.0f;
    g_qStage = 1;
    g_qUnkB4 = 0;
    g_qBusy = 0;
    g_qHurt = 0;
    g_qUnkBC = 0;
    g_qActive = 0;
    g_qSpeed = 1.0f;
    g_qToughness = 1.0f;
    g_qGuards[0] = 0;
    g_qGuards[1] = 0;
    g_qGuardBody[0] = 0;
    g_qGuardBody[1] = 0;
    g_qGuardDef[0] = 0;
    g_qGuardDef[1] = 0;
    LockdownSetCallback("101_Boss_Spit", QueenEvt101);
    LockdownSetCallback("102_Boss_Slash", QueenEvt102);
    LockdownSetCallback("103_run", QueenEvt103);
    LockdownSetCallback("104_Boss_Spit_Up_Top", QueenEvt104);
    LockdownSetCallback("105_Boss_Drop_And_Spit", QueenEvt105);
    LockdownSetCallback("107_Boss_Slash", QueenEvt107Slash);
    LockdownSetCallback("107_Boss_Spit_Top", QueenEvt107Spit);
    LockdownSetCallback("109_Boss_Drop_Spit", QueenEvt109);
    LockdownSetCallback("Boss_Warriors_01", QueenEvtWarriors1);
    LockdownSetCallback("Boss_Warriors_02", QueenEvtWarriors2);
    a->pos = g_qStages[0].pos;
    a->ang = g_qStages[0].ang;
    g_qInited = 1;
    return 0;
}

// FUNCTION: ABH 0x4674e0
int QueenDraw(ACTOR *a)
{
    int r;
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    if ((ai->state & 0xF00) == 0x100)
        return QueenDrawHud(a);
    r = ActorDrawParts(a);
    return r;
}

// FUNCTION: ABH 0x467580
int QueenDie(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->state = 4;
    AnimStop(a);
    AiSetState(ai, 0xF01);
    CamStop();
    g_bossDead = 1;
    return 0;
}

/* Damage only counts while the queen attacks: armour first, health once
 * the armour is gone. */
// FUNCTION: ABH 0x467620
int QueenHurt(ACTOR *a, float dmg, float armorDmg)
{
    BODY *body;
    AI_CTRL *ai;
    int open;

    body = a->body;
    ai = &body->ai;
    open = 0;
    if (g_qMove == 1 || g_qMove == 2 || g_qMove == 3) {
        if (ai->state == 0x20A || ai->state == 0x300)
            open = 1;
    }
    a->health = a->health - dmg;
    if (a->health <= 0 && a->state == 1) {
        a->state = 2;
        AiSetState(&body->ai, 0xE01);
        AnimPlayThen(a, 0, 210.0f, QueenDie);
        SoundStop(0xF);
        SoundUnqueue(0xF);
        SoundPlay3D(0x5F, 0xB, 0, 1.0f, 1.0f, g_listenerPos);
        g_qHurt = 1;
        a->health = 0;
    } else if (open) {
        if (g_qArmor > 0) {
            g_qArmor = g_qArmor - armorDmg;
            if (g_qArmor <= 0) {
                g_qArmor = 0;
                AiSetState(&body->ai, 0xD01);
                AnimPlayThen(a, 211.0f, 281.0f, QueenAdvanceCb);
                SoundPlay3D(Unk4977F0(2) + 0xDE, -1, 0, 1.0f, 1.0f, g_listenerPos);
            }
        }
    }
    return 0;
}

// FUNCTION: ABH 0x4678c0
int QueenShot(ACTOR *a, VEC3 *pos, int unused)
{
    float dmg;
    float armorDmg;

    if (!g_qActive)
        return 0;
    if (a->state & 6)
        return 0;
    dmg = 0.005f;
    armorDmg = 0.06f;
    dmg = dmg / g_qToughness;
    armorDmg = armorDmg / g_qToughness;
    PieceSpawn(3, pos, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, pos, &g_unkA05728, 0x200AF, 1);
    PieceSpawn(3, pos, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, pos, &g_unkA05728, 0x200AF, 1);
    PieceSpawn(3, pos, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, pos, &g_unkA05728, 0x200AF, 1);
    QueenHurt(a, dmg, armorDmg);
    return 0;
}

/* A hit flashes the whole group of body parts around the one that was hit. */
// FUNCTION: ABH 0x467a30
int QueenHit(ACTOR *a, char *src, HIT *hit)
{
    BODY *body;
    float dmg;
    float armorDmg;

    if (!g_qActive)
        return 0;
    SoundPlay3D(Unk4977F0(3) + 0x6F, -1, 0, 1.0f, 1.0f, a->pos);
    HitFxAdd(&hit->pos, (VEC3 *)(src + 0x2A0));
    if (a->state & 6)
        return 0;
    body = a->body;
    dmg = 0.001f;
    armorDmg = 0.02f;
    dmg = dmg / g_qToughness;
    armorDmg = armorDmg / g_qToughness;
    PieceSpawn(3, &hit->pos, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, &hit->pos, &g_unkA05728, 0x200AF, 1);
    switch (hit->part) {
    case 0: case 1: case 2: case 3: case 4:
        body->parts[0].flash = 5;
        body->parts[1].flash = 5;
        body->parts[2].flash = 5;
        body->parts[3].flash = 5;
        body->parts[4].flash = 5;
        break;
    case 5: case 6: case 7: case 8: case 9: case 10: case 11:
        body->parts[5].flash = 5;
        body->parts[6].flash = 5;
        body->parts[7].flash = 5;
        body->parts[8].flash = 5;
        body->parts[9].flash = 5;
        body->parts[10].flash = 5;
        break;
    case 12: case 13: case 14: case 15: case 16: case 17: case 18:
        body->parts[12].flash = 5;
        body->parts[13].flash = 5;
        body->parts[14].flash = 5;
        body->parts[16].flash = 5;
        body->parts[17].flash = 5;
        body->parts[18].flash = 5;
        break;
    case 19: case 20: case 21: case 22:
        body->parts[19].flash = 5;
        body->parts[20].flash = 5;
        body->parts[21].flash = 5;
        body->parts[22].flash = 5;
        break;
    case 23: case 24: case 25: case 26: case 27: case 28:
        body->parts[23].flash = 5;
        body->parts[24].flash = 5;
        body->parts[25].flash = 5;
        body->parts[26].flash = 5;
        body->parts[27].flash = 5;
        body->parts[28].flash = 5;
        break;
    case 29: case 30: case 31: case 32: case 33: case 34:
        body->parts[29].flash = 5;
        body->parts[30].flash = 5;
        body->parts[31].flash = 5;
        body->parts[32].flash = 5;
        body->parts[33].flash = 5;
        body->parts[34].flash = 5;
        break;
    case 35: case 36: case 37: case 38: case 39:
        body->parts[35].flash = 5;
        body->parts[36].flash = 5;
        body->parts[37].flash = 5;
        body->parts[38].flash = 5;
        body->parts[39].flash = 5;
        break;
    case 40: case 41: case 42: case 43: case 44:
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
    QueenHurt(a, dmg, armorDmg);
    return 0;
}

// FUNCTION: ABH 0x468100
int QueenRoar(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AiSetState(&body->ai, 0x20C);
    AnimPlay(a, 483.0f, 783.0f);
    AnimEvent(a, 583.0f, QueenRoarSound);
    return 0;
}

// FUNCTION: ABH 0x468190
int QueenAttack(ACTOR *a)
{
    BODY *body;
    QMOVE *m;

    body = a->body;
    AiSetState(&body->ai, 0x20B);
    m = &g_qMovesC[g_qMove];
    AnimPlayThen(a, m->start, m->end, QueenAdvanceCb);
    AnimEventOnce(a, m->event, QueenRoarSound);
    AnimSetSpeed(a, 2.0f);
    return 0;
}

// FUNCTION: ABH 0x468260
int QueenStrike(ACTOR *a)
{
    a->prey = PlayerNextAlive(a);
    ActorHitPlayer(a, 20.0f, a->unk1BC);
    return 0;
}

// FUNCTION: ABH 0x4682d0
int QueenFollowPath(ACTOR *a, char *path, float speed)
{
    PathStart(a, path);
    a->pathSpeed = speed / 60.0f;
    PathUpdateSpeed(a);
    return 0;
}

// FUNCTION: ABH 0x468340
int QueenMove(ACTOR *a)
{
    BODY *body;
    QMOVE *m;

    body = a->body;
    AiSetState(&body->ai, 0x300);
    m = &g_qMovesB[g_qMove];
    switch (g_qMove) {
    case 1:
        SoundPlay3D(0xE5, -1, 0, 1.0f, 1.0f, g_listenerPos);
        AnimPlayThen(a, m->start, m->end, QueenAttack);
        AnimEventOnce(a, m->event, QueenStrike);
        AnimSetSpeed(a, g_qSpeed);
        break;
    case 2:
    case 3:
        AnimPlayThen(a, m->start, m->end, QueenAttack);
        AnimEventOnce(a, m->event, QueenStrike);
        AnimSetSpeed(a, g_qSpeed);
        SoundPlay3D(Unk4977F0(2) + 0xDE, -1, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    }
    a->unk1BC = m->next;
    return 0;
}

/* Spawns the two warrior guards, or brings back the ones already made. */
// FUNCTION: ABH 0x468540
int QueenSpawnGuards(ACTOR *a)
{
    ACTOR *g;
    BODY *gb;
    AI_CTRL *gai;
    int i;

    for (i = 0; i < 2; i++) {
        if (!g_qGuards[i]) {
            g_qGuards[i] = SpawnChild(a, 0x10010, a->def);
            g_qGuardBody[i] = g_qGuards[0]->body;
            g_qGuardDef[i] = g_qGuards[0]->def;
        } else {
            g_qGuards[i] = SpawnActorBody(g_qGuardDef[i], g_qGuardBody[i]);
        }
        g = g_qGuards[i];
        gb = g->body;
        gai = &gb->ai;
        switch (g_qStage) {
        case 5:
        case 9:
            if (i)
                g->pos.x = -675.603f;
            else
                g->pos.x = -676.963f;
            g->pos.y = -150.096f;
            g->pos.z = 21.447f;
            g->ang.x = 0;
            g->ang.y = 0;
            g->ang.z = 0;
            break;
        }
        g->def->ai.unk00 = 0x10043;
        g->def->ai.unk04 = 0;
        g->def->ai.unk08 = 0x10033;
        g->def->ai.unk0C = 11.2009735f;
        g->def->ai.unk10 = 0x101;
        g->def->ai.unk14 = 0x10043;
        g->def->ai.unk18 = 1;
        g->def->ai.unk1C = 2;
        g->def->ai.unk20 = 0;
        g->def->flags |= 4;
        gai->unkA4 = 1;
        gai->script = (unsigned int *)&g->def->ai;
    }
    return 0;
}

// FUNCTION: ABH 0x4687d0
int QueenGuardGone(ACTOR *g)
{
    ACTOR *p;
    int i;

    if (!g_qInited)
        return 0;
    for (i = 0; i < 2; i++) {
        p = g_qGuards[i];
        if (p == g) {
            g_qGuards[i] = 0;
            return 0;
        }
    }
    return 0;
}

// FUNCTION: ABH 0x468870
int QueenGuardsDead(ACTOR *a)
{
    int i;
    int count;
    ACTOR *g;

    count = 0;
    for (i = 0; i < 2; i++) {
        g = g_qGuards[i];
        if (!g)
            count++;
    }
    if (count >= 2)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x468900
int QueenChooseMove(ACTOR *a)
{
    BODY *body;
    QMOVE *m;

    body = a->body;
    AiSetState(&body->ai, 0x20A);
    switch (g_qStage) {
    case 1:
        g_qMove = 1;
        break;
    case 2:
        g_qMove = 2;
        break;
    case 3:
        g_qMove = 0;
        break;
    case 4:
        g_qMove = 1;
        break;
    case 5:
    case 9:
        g_qMove = 0;
        break;
    case 6:
        g_qMove = 1;
        break;
    case 7:
        g_qMove = 2;
        break;
    case 8:
        g_qMove = 1;
        break;
    case 10:
        g_qMove = 1;
        break;
    }
    m = &g_qMovesA[g_qMove];
    AnimPlayThen(a, m->start, m->end, QueenMove);
    g_qArmor = 1.0f;
    a->state = 1;
    AnimEventOnce(a, m->event, QueenRoarSound);
    AnimSetSpeed(a, g_qSpeed);
    return 0;
}

// FUNCTION: ABH 0x468ac0
int QueenNextStage(ACTOR *a)
{
    BODY *body;

    body = a->body;
    switch (g_qStage) {
    case 1:
        a->pos = g_qStages[g_qStage - 1].pos;
        AiSetState(&body->ai, 0x202);
        break;
    case 2:
        QueenFollowPath(a, g_qStages[g_qStage - 1].path, 12.0f);
        AnimPlay(a, 784.0f, 824.0f);
        AiSetState(&body->ai, 0x406);
        break;
    case 3:
        QueenFollowPath(a, g_qStages[g_qStage - 1].path, 13.0f);
        AnimPlay(a, 784.0f, 824.0f);
        AiSetState(&body->ai, 0x403);
        break;
    case 4:
        a->pos = g_qStages[g_qStage - 1].pos;
        a->ang = g_qStages[g_qStage - 1].ang;
        ActorFaceCamera(a);
        AnimPlay(a, 483.0f, 783.0f);
        AnimEventOnce(a, 583.0f, QueenRoarSound);
        AiSetState(&body->ai, 0x202);
        break;
    case 5:
        QueenSpawnGuards(a);
        AiSetState(&body->ai, 0x200);
        break;
    case 9:
        QueenSpawnGuards(a);
        AiSetState(&body->ai, 0x200);
        a->pos.x = -675.431f;
        a->pos.y = -135.752f;
        a->pos.z = 5.95f;
        break;
    case 6:
        a->pos = g_qStages[g_qStage - 1].pos;
        a->ang = g_qStages[g_qStage - 1].ang;
        AnimSet(a, 282.0f, 482.0f);
        AiSetState(&body->ai, 0x202);
        break;
    case 7:
        QueenFollowPath(a, g_qStages[g_qStage - 1].path, 12.0f);
        AnimPlay(a, 784.0f, 824.0f);
        AiSetState(&body->ai, 0x406);
        break;
    case 8:
        a->pos = g_qStages[g_qStage - 1].pos;
        a->ang = g_qStages[g_qStage - 1].ang;
        ActorFaceCamera(a);
        AnimPlay(a, 483.0f, 783.0f);
        AnimEventOnce(a, 583.0f, QueenRoarSound);
        AiSetState(&body->ai, 0x202);
        break;
    case 10:
        a->pos = g_qStages[g_qStage - 1].pos;
        a->ang = g_qStages[g_qStage - 1].ang;
        AnimSet(a, 282.0f, 482.0f);
        AiSetState(&body->ai, 0x202);
        break;
    }
    return 0;
}

// FUNCTION: ABH 0x468fe0
int QueenAdvance(ACTOR *a)
{
    g_qBusy = 1;
    g_qStage++;
    if (g_qStage >= 11)
        g_qStage = 2;
    QueenRoar(a);
    return 0;
}

// FUNCTION: ABH 0x469060
int QueenAdvanceCb(ACTOR *a)
{
    QueenAdvance(a);
    return 0;
}

// FUNCTION: ABH 0x4690b0
int QueenUpdate(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    int closed;

    body = a->body;
    ai = &body->ai;
    if (!g_paused)
        ai->timer++;
    if (g_activePlayers == 1) {
        g_qToughness = 1.0f;
        g_qSpeed = 1.75f;
    } else {
        g_qToughness = 2.0f;
        g_qSpeed = 2.0f;
    }
    g_qToughness *= SettingGetF(SET_BOSS4_HEARTINESS);
    g_qSpeed *= SettingGetF(SET_BOSS4_AGGRESSIVENESS);
    closed = 1;
    if (ai->state == 0x20A || ai->state == 0x300)
        closed = 0;
    if (g_qActive)
        BossBarDraw(3, a->health, g_qArmor, closed, 0);
    switch (ai->state) {
    case 1:
        QueenRoar(a);
        break;
    case 0x200:
        if (QueenGuardsDead(a))
            QueenAdvanceCb(a);
        break;
    case 0x202:
        ActorFaceCamera(a);
        if (ai->timer > 60)
            QueenChooseMove(a);
        break;
    case 0x20C:
        if (g_qStage == 9 && CamGetTime() >= 5900.0f) {
            a->pos.x = -675.431f;
            a->pos.y = -135.752f;
            a->pos.z = 5.95f;
        }
        if (CamGetTime() >= g_qStages[g_qStage - 1].dist)
            QueenNextStage(a);
        break;
    case 0x20A:
        ActorFaceCamera(a);
        break;
    case 0x300:
        if (g_qMove == 1)
            QueenBreath(a);
        break;
    case 0x20B:
        break;
    case 0x406:
        if (PathUpdateSpeed(a))
            QueenChooseMove(a);
        break;
    case 0x403:
        PathUpdateSpeed(a);
        if (g_qStage == 3 && LockdownTimer() >= 5)
            QueenAdvanceCb(a);
        break;
    case 0x101:
    case 0x102:
        break;
    case 0x103:
        if (ai->timer > 240)
            a->unk1C4 = 0;
        break;
    case 0x104:
        QueenActivate(a);
        break;
    case 0x207:
        break;
    case 0xD01:
        break;
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("queen_ai: bad ai state");
    }
    return 0;
}

/* Health bar, and the "no weak point" analysis box in state 0x103. */
// FUNCTION: ABH 0x469510
int QueenDrawHud(ACTOR *a)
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
    ActorDrawHighlight(a, r);
    if (ai->state == 0x103) {
        SetOrtho();
        if (g_unk7163F7C == 1) {
            x = 560.0f;
            y = 300.0f;
            DrawAtlasImage(7, x, y);
        } else {
            x = 500.0f;
            w = 290.0f;
            h = 150.0f;
            y = 300.0f - h * 0.5f;
            lineH = 35.0f;
            DrawBorderRect(x, y, x + w, y + h, 0xFF00, 0xB0000000, 1.0f);
            x = x + 5.0f;
            y = y + 5.0f;
            TextDraw(3, "ALIEN QUEEN", x, y);
            y = y + lineH;
            TextDraw(3, "ANALYSIS COMPLETE", x, y);
            y = y + lineH;
            if (g_blinkFlags & 8)
                TextColor(0xFF0000FF);
            else
                TextColor(0xFF000088);
            TextDraw(3, "NO WEAK POINT", x, y);
            y = y + lineH;
            TextDraw(3, "DETECTED", x, y);
        }
        TextColor(-1);
        SetPerspective();
    }
    return 0;
}

// FUNCTION: ABH 0x4697b0
int QueenDrop(VEC3 pos)
{
    return PickupSpawn(DropPick(g_qDrops)->type, &pos.x, 500);
}

// FUNCTION: ABH 0x469810
int Queen2Nop(ACTOR *a)
{
    return 0;
}

// FUNCTION: ABH 0x469840
int Queen2Breath(ACTOR *a)
{
    VEC3 v;
    VEC3 v2;
    BODY *body;
    float i;
    float size;
    float t;

    body = a->body;
    if (a->state != 1)
        return 0;
    t = 0.1f;
    v.x = 0;
    v.y = -sin(0.34906587f);
    v.z = cos(0.34906587f);
    MatRotate(&v, body->skel->bones[20], &v);
    v2.x = 0;
    v2.y = -0.4f;
    v2.z = 0.6f;
    MatTransform(&v2, body->skel->bones[20], &v2);
    size = 0.05f;
    i = 0.2f;
    SprayStream(&v2, &v, i * t, g_unk520EF8, g_unk520F08, size);
    return 0;
}

// FUNCTION: ABH 0x469990
int Queen2Entered(ACTOR *a)
{
    if (g_q2Waiting)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x4699e0
int Queen2LastStraw(ACTOR *a)
{
    g_q2LastStraw = 1;
    if (!g_q2)
        return 0;
    if (g_q2->state == 4)
        return 0;
    return 1;
}

// FUNCTION: ABH 0x469a50
int Queen2Init(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->health = 1.0f;
    PathStart(a, a->def->path);
    TexReload("queen_weightedTexD1.tga", 0x22);
    LockdownSetCallback("queen enter", Queen2Entered);
    LockdownSetCallback("last straw", Queen2LastStraw);
    Queen2Run(a);
    AiSetState(ai, 1);
    a->onHitTest = Queen2HitTest;
    g_q2 = a;
    g_q2Waiting = 1;
    g_q2LastStraw = 0;
    g_q2Leave = 0;
    g_q2Unk70 = 0;
    return 0;
}

// FUNCTION: ABH 0x469b70
int Queen2Draw(ACTOR *a)
{
    int r;
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    r = ActorDrawParts(a);
    return r;
}

// FUNCTION: ABH 0x469be0
int Queen2Die(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 6);
    AnimPlay(a, 1350.0f, 1650.0f);
    CamStop();
    g_bossDead = 1;
    return 0;
}

/* Only hurt while running, and only when close to the camera. */
// FUNCTION: ABH 0x469c80
int Queen2Hurt(ACTOR *a)
{
    BODY *body;
    int unused;
    float dmg;
    float d;
    VEC3 cam;

    body = a->body;
    unused = 0;
    if (body->ai.state == 3) {
        dmg = 0.1f;
        if (g_activePlayers > 1)
            dmg = dmg * 0.5f;
        CamGetPos(&cam);
        d = VecDist(&a->pos, &cam);
        if (d > 20.0f)
            dmg = 0;
        g_q2Health = g_q2Health - dmg;
        if (g_q2Health <= 0)
            Queen2Stop(a);
    }
    return 0;
}

// FUNCTION: ABH 0x469d70
int Queen2HitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    BODY *body;

    body = a->body;
    if (a->state != 1)
        return 0;
    d = VecDist(&body->skel->pos, p);
    if (d < radius)
        Queen2Hurt(a);
    return 0;
}

// FUNCTION: ABH 0x469e10
int Queen2Hit(ACTOR *a, char *src, HIT *hit)
{
    BODY *body;

    body = a->body;
    if (a->state != 1)
        return 0;
    body->parts[hit->part].flash = 3;
    PieceSpawn(3, &hit->pos, &g_unkA05728, 0x200AE, 1);
    PieceSpawn(3, &hit->pos, &g_unkA05728, 0x200AF, 1);
    Queen2Hurt(a);
    return 0;
}

// FUNCTION: ABH 0x469ee0
int Queen2Strike(ACTOR *a)
{
    a->prey = PlayerNextAlive(a);
    ActorHitPlayer(a, 20.0f, a->unk1BC);
    return 0;
}

// FUNCTION: ABH 0x469f50
int Queen2Run(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 3);
    if (g_q2LastStraw)
        AnimSet(a, 784.0f, 824.0f);
    else
        AnimSet(a, 1248.0f, 1288.0f);
    a->pathSpeed = 0.4f;
    g_q2Health = 1.0f;
    return 0;
}

// FUNCTION: ABH 0x46a010
int Queen2Stop(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    SoundPlay3D(Unk4977F0(2) + 0xDE, -1, 0, 1.0f, 1.0f, a->pos);
    AiSetState(ai, 5);
    AnimPlayThen(a, 1289.0f, 1349.0f, Queen2Roar);
    return 0;
}

// FUNCTION: ABH 0x46a0f0
int Queen2RunCb(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    Queen2Run(a);
    return 0;
}

// FUNCTION: ABH 0x46a160
int Queen2Roar(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    SoundPlay3D(Unk4977F0(4) + 0xE0, -1, 0, 1.0f, 1.0f, g_listenerPos);
    AiSetState(ai, 2);
    if (g_q2LastStraw)
        AnimPlayThen(a, 483.0f, 783.0f, Queen2RunCb);
    else
        AnimPlayThen(a, 1350.0f, 1650.0f, Queen2RunCb);
    AnimSetSpeed(a, 2.0f);
    return 0;
}

// FUNCTION: ABH 0x46a280
int Queen2RoarCb(ACTOR *a)
{
    Queen2Roar(a);
    return 0;
}

// FUNCTION: ABH 0x46a2d0
int Queen2Bite(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 4);
    a->unk1BC = 3;
    AnimPlayThen(a, 1651.0f, 1771.0f, Queen2RoarCb);
    AnimEventOnce(a, 1681.0f, Queen2Strike);
    return 0;
}

// FUNCTION: ABH 0x46a380
int Queen2Update(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 cam;
    float d;

    Queen2Breath(a);
    Queen2Nop(a);
    CamGetPos(&cam);
    d = VecDist(&g_q2->pos, &cam);
    body = a->body;
    ai = &body->ai;
    if (!g_paused)
        ai->timer++;
    if (g_q2Leave && ai->state != 6) {
        AiSetState(ai, 6);
        AnimPlayThen(a, 1350.0f, 1650.0f, Queen2Die);
    }
    switch (ai->state) {
    case 1:
        PathStep(a);
        if (d < 8.0f) {
            AiSetState(ai, 2);
            AnimPlayThen(a, 1350.0f, 1650.0f, Queen2RunCb);
            g_q2Waiting = 0;
        }
        break;
    case 2:
        break;
    case 3:
        if (g_q2LastStraw) {
            if (a->pathT < 1900.0f)
                a->pathT = a->pathT + 1.0f;
            if (a->pathT > 1900.0f) {
                a->pathT = a->pathT - 1.0f;
                g_q2Leave = 1;
            }
            a->pathStep = 0.0f;
            PathStep(a);
        } else {
            PathUpdateSpeed(a);
        }
        if (d < 8.0f) {
            if (g_q2LastStraw)
                g_q2Leave = 1;
            Queen2Bite(a);
            g_q2Waiting = 0;
        }
        break;
    case 4:
        break;
    case 5:
        break;
    case 6:
        break;
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("queen_ai: bad ai state");
    }
    return 0;
}
