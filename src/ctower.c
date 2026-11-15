/*
 * ctower.c - the satellite-com tower (hierarchy actor type 0x40002), the
 * boss of level 1's control tower lockdowns. It sends out waves of gun
 * bases and rovers (up to six at a time, kept in g_ctSlots), loses health
 * and boss bar when shot or caught in a blast, and its four antenna nodes
 * break off. If it outlasts the time limit it sheds its panels and fires its
 * beam at the player. The three lockdowns ("30/31/32 Control Tower 0x") are
 * three passes at the same tower; the bar carries over between them. Its AI
 * state machine is ctower_ai; the state lives in HIER.ai.
 *
 * The file opens with the helpers that keep the gun bases and rovers from
 * all firing at once (GunFire*, GunCanFire); their state is in game.c.
 *
 * Original object boundaries: functions 0x409CE0..0x40CCDF, constants
 * 0x511148..0x51122B, data 0x517D68..0x517F03 (the antenna nodes, drops,
 * rover paths and gun base spots), then 0x54 unreferenced zero bytes up to
 * dburster's table; bss 0x7165740..0x716582B.
 */
#include <string.h>
#include <stdlib.h>
#include "abh.h"

/* An antenna node: breaks off (mesh, hit) when its health is gone. */
typedef struct CT_NODE {
    int node;
    int mesh;
    int hit;
} CT_NODE;

/* A gun base or rover the tower sent out. */
typedef struct CT_SLOT {
    ACTOR *actor;
    int active;                     /* 0x04 */
    int spot;                       /* 0x08: g_ctSpots index, -1 = none */
    int unk0C;
    int dropped;                    /* 0x10: its pickup was dropped */
    HIER *hier;                     /* 0x14: kept to respawn it (SpawnActorBody) */
    ACTOR_DEF *def;                 /* 0x18 */
} CT_SLOT;

// GLOBAL: ABH 0x517d68
CT_NODE g_ctNodes[4] = {
    { 9, 5, 4 },
    { 3, 2, 1 },
    { 7, 4, 3 },
    { 5, 3, 2 },
};

// GLOBAL: ABH 0x517d98
DROP g_ctDrops[4] = {
    { 50, 0x200A9 },
    { 70, 0x200AA },
    { 90, 0x200AC },
    { 100, 0x20141 },
};

/* Rover paths of the second and third lockdowns. */
// GLOBAL: ABH 0x517db8
char g_ctPaths31[3][0x20] = { "LD_31_01", "LD_31_02", "LD_31_03" };

// GLOBAL: ABH 0x517e18
char g_ctPaths32[4][0x20] = { "LD_32_01", "LD_32_02", "LD_32_03", "LD_32_04" };

/* Gun base spots of the first and third lockdowns. */
// GLOBAL: ABH 0x517e98
VEC3 g_ctSpots[6] = {
    { -51.313f, -5.093f, 47.682f },
    { -51.751f, -5.537f, 42.032f },
    { -35.846f, -7.917f, 38.375f },
    { -33.162f, -7.599f, 45.203f },
    { -46.124f, -7.032f, 36.843f },
    { -28.677f, -7.238f, 39.23f },
};

// GLOBAL: ABH 0x517ee0
VEC3 g_ctSpots2[3] = {
    { 3.97f, -6.009f, 27.486f },
    { 1.478f, -6.005f, 38.434f },
    { -0.635f, -7.372f, 36.689f },
};

/* Boss bar, carried over between the three lockdowns. */
// GLOBAL: ABH 0x7165740
float g_ctBar;

/* Which lockdown: 0, 1 or 2 (CtowerLockdown1..3). */
// GLOBAL: ABH 0x7165744
int g_ctTower;

/* Set up by the first tower; the later ones keep the bar. */
// GLOBAL: ABH 0x7165748
int g_ctInit;

/* The tower of this lockdown was destroyed. */
// GLOBAL: ABH 0x716574c
int g_ctDestroyed;

/* Lockdowns passed: picks what the tower sends out. */
// GLOBAL: ABH 0x7165750
int g_ctStage;

// GLOBAL: ABH 0x7165754
CT_SLOT g_ctSlots[6];

/* Gun bases and rovers lost. */
// GLOBAL: ABH 0x71657fc
int g_ctKills;

/* Spark animation frame. */
// GLOBAL: ABH 0x7165800
int g_ctSpark;

/* Boss bar shown (CtowerActivate). */
// GLOBAL: ABH 0x7165804
int g_ctActive;

/* This wave has all been sent out. */
// GLOBAL: ABH 0x7165808
int g_ctWaveDone;

// GLOBAL: ABH 0x716580c
int g_ctSpawned;

/* Frames until the tower gives up and fires its beam. */
// GLOBAL: ABH 0x7165810
unsigned int g_ctTimer;

// GLOBAL: ABH 0x7165814
unsigned int g_ctBeamTime;

// GLOBAL: ABH 0x7165818
int g_ctBeamOn;

/* The third lockdown's gun base is out. */
// GLOBAL: ABH 0x716581c
int g_ctBigSlot;

/* Speed of the waves (difficulty, players); the rover times its shots by
 * it too. */
// GLOBAL: ABH 0x7165820
float g_ctRate;

/* Damage is divided by it. */
// GLOBAL: ABH 0x7165824
float g_ctToughness;

// GLOBAL: ABH 0x7165828
int g_ctWaves;

/* Breaks off the panels. */
#define CTOWER_BREAK(a)         \
    HierBreak(a, 3, 2);         \
    HierBreak(a, 5, 4);         \
    HierBreak(a, 4, 3);         \
    HierBreak(a, 2, 1)

/* Starts the beam over, at the next live player. */
// FUNCTION: ABH 0x409ce0
void CtowerBeamReset(ACTOR *a)
{
    HIER *h;

    h = a->hier;
    g_ctBeamTime = 0;
    a->prey = PlayerNextAlive(a);
}

/* Shows the boss bar (from the boss camera). */
// FUNCTION: ABH 0x409d50
int CtowerActivate(ACTOR *a)
{
    g_ctActive = 1;
    return 0;
}

// FUNCTION: ABH 0x409d90
float CtowerRate(void)
{
    return g_ctRate;
}

/* A gun starts firing. */
// FUNCTION: ABH 0x409dc0
void GunFireStart(ACTOR *a)
{
    g_gunsFiring++;
    g_gunFiring2 = g_gunFiring1;
    g_gunFiring1 = a;
}

/* A gun stops firing, or is gone. */
// FUNCTION: ABH 0x409e20
void GunFireEnd(ACTOR *a)
{
    g_gunsFiring--;
    if (g_gunsFiring < 0)
        g_gunsFiring = 0;
    if (g_gunFiring1 == a)
        g_gunFiring1 = 0;
    if (g_gunFiring2 == a) {
        g_gunFiring2 = g_gunFiring1;
        g_gunFiring1 = 0;
    }
}

// FUNCTION: ABH 0x409ec0
void GunFireReset(void)
{
    g_gunsFiring = 0;
    g_gunCount = 0;
    g_gunFiring1 = g_gunFiring2 = 0;
    g_ctWaveDone = 0;
    g_ctSpawned = 0;
}

/* A gun fired within the last second (half a second with two players). */
// FUNCTION: ABH 0x409f40
int GunFireRecent(void)
{
    unsigned int d;

    d = g_blinkFlags - g_gunFireTime;
    if (g_activePlayers == 1 && d < 60)
        return 1;
    if (g_activePlayers == 2 && d < 30.0f)
        return 1;
    return 0;
}

/* Whether gun a may fire now: not right after another shot, not twice in a
 * row while others wait, and no more at once than there are players. */
// FUNCTION: ABH 0x409fe0
int GunCanFire(ACTOR *a)
{
    if (GunFireRecent())
        return 0;
    if (g_activePlayers == 1 && g_gunLast == a && g_gunCount > 1)
        return 0;
    if (g_activePlayers == 2 && g_gunLast == a && g_gunPrev == a && g_gunCount > 2)
        return 0;
    if (g_gunsFiring == g_activePlayers)
        return 0;
    return 1;
}

// FUNCTION: ABH 0x40a0b0
void GunFired(ACTOR *a)
{
    g_gunFireTime = g_blinkFlags;
    g_gunPrev = g_gunLast;
    g_gunLast = a;
}

/* Lockdown callbacks: the lockdown ends once its tower is destroyed. */
// FUNCTION: ABH 0x40a110
int CtowerLockdown1(ACTOR *a)
{
    g_ctTower = 0;
    if (g_ctDestroyed) {
        g_ctStage++;
        g_ctDestroyed = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x40a180
int CtowerLockdown2(ACTOR *a)
{
    g_ctTower = 1;
    if (g_ctDestroyed) {
        g_ctStage++;
        g_ctDestroyed = 0;
        return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x40a1f0
int CtowerLockdown3(ACTOR *a)
{
    g_ctTower = 2;
    if (g_ctDestroyed) {
        g_ctDestroyed = 0;
        return 0;
    }
    return 1;
}

/* The boss camera's scan: the tower in x-ray with its weak point (mesh 7)
 * blinking, then the analysis box. */
// FUNCTION: ABH 0x40a250
int CtowerDrawScan(ACTOR *a)
{
    float r[4];
    int i;
    HIER *h;
    AI_CTRL *ai;
    float x;
    float y;
    float w;
    float ht;
    float lineH;

    h = a->hier;
    ai = &h->ai;
    for (i = 0; i < h->meshCount; i++)
        h->meshes[i].color = 0;
    if (ai->state == 0x102 || ai->state == 0x103) {
        if (g_blinkFlags & 8)
            h->meshes[7].color = 0xFF0000FF;
        else
            h->meshes[7].color = 0xFF000088;
    }
    BossCamGetRect(r);
    SetOrtho();
    DrawBorderRect(r[0], r[3], r[2], r[1], 0xFF00, 0xB0000000, 1.0f);
    SetPerspective();
    r[1] = 600.0f - r[1];
    r[3] = 600.0f - r[3];
    HierDrawXray(a, r, 7);
    if (ai->state == 0x103) {
        SetOrtho();
        if (g_unk7163F7C == 1) {
            x = 560.0f;
            y = 300.0f;
            DrawAtlasImage(1, x, y);
        } else {
            x = 500.0f;
            w = 290.0f;
            ht = 115.0f;
            y = 300.0f - ht * 0.5f;
            lineH = 35.0f;
            DrawBorderRect(x, y, x + w, y + ht, 0xFF00, 0xB0000000, 1.0f);
            x = x + 5.0f;
            y = y + 5.0f;
            TextDraw(3, "SAT-COM TOWER", x, y);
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

/* The beam: a flash at the dish (node 13) that shrinks over two seconds,
 * and six rays fanning out towards the player's side of the screen. */
// FUNCTION: ABH 0x40a560
int CtowerDrawBeam(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    VEC3 org;
    VEC3 p1;
    VEC3 p2;
    VEC3 ofs;
    VEC3 scr;
    VEC3 rot;
    float m[16];
    int i;
    float t;

    if (g_ctBeamTime >= 120)
        return 0;
    h = a->hier;
    node = &h->nodes[13];
    ofs.x = 0;
    ofs.y = 0.15f;
    ofs.z = 0.31f;
    MatTransform(&ofs, node->matrix, &org);
    if ((t = 6.0f - g_ctBeamTime * 0.1f) > 1.0f)
        DrawBillboard(&g_sprites[16], 1, &org, g_ctBeamTime * 0.034906585f, t, -1);
    else if (g_blinkFlags & 4)
        DrawBillboard(&g_sprites[16], 1, &org, g_ctBeamTime * 0.034906585f, 1.0f, -1);
    if (a->prey->id == 0)
        scr.x = 200.0f;
    else
        scr.x = 600.0f;
    scr.y = 330.0f;
    scr.z = 0.1f;
    CamScreenToWorld(&scr, &scr);
    for (i = 0; i < 6; i++) {
        rot.x = 0;
        rot.y = 0;
        rot.z = i * 1.0471976f + 0.2617994f + (g_unk7162424 % 360) * 0.17453294f;
        p1.x = 0;
        p1.y = 1.0f;
        p1.z = 0;
        MatLookAtRoll(&org, &scr, -rot.z, m);
        MatTransform(&p1, m, &p1);
        t = 0;
        p2.x = 0;
        p2.y = 0.12f - g_ctBeamTime * 0.001f;
        p2.z = 0;
        t = g_ctBeamTime * 0.1f;
        MatLookAtRoll(&scr, &org, rot.z, m);
        MatTransform(&p2, m, &p2);
        DrawLine3DWidth(&org, &p1, 0.7f, g_unk520E18, 10.0f);
        if (t > 2.0f)
            DrawLine3DWidth(&p1, &p2, 0.7f, g_unk520E18, t);
        else
            DrawLine3DWidth(&p1, &p2, 0.7f, g_unk520E18, 2.0f);
    }
    return 0;
}

// FUNCTION: ABH 0x40a970
int CtowerDraw(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    AI_CTRL *ai;
    VEC3 ofs;
    VEC3 pos;

    h = a->hier;
    ai = &h->ai;
    if ((ai->state & 0xF00) == 0x100)
        return CtowerDrawScan(a);
    HierDrawTinted(a);
    if (ai->state != 0xE01 && ai->state != 0xF01) {
        ofs.x = 0;
        ofs.y = 0.35f;
        ofs.z = 0.31f;
        node = &h->nodes[13];
        MatTransform(&ofs, node->matrix, &pos);
        CtowerDrawSpark(g_ctSpark, &pos);
        CtowerDrawSpark(g_ctSpark, &pos);
        g_ctSpark += 2;
        if (g_ctSpark > 63)
            g_ctSpark = 0;
    }
    if (g_ctBeamOn)
        CtowerDrawBeam(a);
    return 0;
}

// FUNCTION: ABH 0x40aad0
int CtowerInit(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    AI_CTRL *ai;
    int i;
    CT_SLOT *slot;

    h = a->hier;
    for (i = 0; i < h->meshCount; i++)
        h->meshes[i].color = 0;
    for (i = 0; i < h->nodeCount; i++) {
        node = &h->nodes[i];
        node->unk0C = 1;
        node->unk08 = 1.0f;
    }
    a->health = 1.0f;
    h->meshes[1].visible = 0;
    ai = &h->ai;
    g_ctRate = 1.0f;
    g_ctToughness = 1.0f;
    g_ctWaves = 0;
    if (strcmp(a->def->name, "tower 01") == 0)
        g_ctInit = 0;
    else
        g_ctInit = 1;
    if (!g_ctInit) {
        g_ctInit = 1;
        g_ctBar = 1.0f;
        g_ctTower = 0;
        g_ctDestroyed = 0;
        g_ctStage = 0;
        g_ctKills = 0;
        g_ctSpark = 0;
        g_ctActive = 0;
    }
    BossBarResetTrail(0, g_ctBar, 0.34f);
    for (i = 0; i < 6; i++) {
        slot = &g_ctSlots[i];
        slot->actor = 0;
        slot->active = 0;
        slot->spot = -1;
        slot->dropped = 0;
        slot->hier = 0;
        slot->def = 0;
    }
    g_ctBeamOn = 0;
    g_ctTimer = 0;
    CtowerBeamReset(a);
    g_ctBigSlot = 0;
    GunFireReset();
    LockdownSetCallback("30 Control Tower 01", CtowerLockdown1);
    LockdownSetCallback("31 Control Tower 02", CtowerLockdown2);
    LockdownSetCallback("32 Control Tower 03", CtowerLockdown3);
    AiSetState(ai, 1);
    return 0;
}

/* The boss bar is empty: the camera stops and the alarm ends. */
// FUNCTION: ABH 0x40add0
int CtowerFinish(ACTOR *a)
{
    CamStop();
    g_ctBar = 0;
    a->health = 0;
    SoundStop(15);
    SoundUnqueue(15);
    SoundPlay3D(0x51, 0xB, 0, 1.0f, 1.0f, g_listenerPos);
    return 0;
}

/* Caught in a blast centred on p: damage, the antennas fall, and once its
 * health is gone everything it sent out breaks with it. */
// FUNCTION: ABH 0x40ae90
int CtowerHitTest(ACTOR *a, VEC3 *p, float radius)
{
    HIER *h;
    HIER_NODE *node;
    CT_NODE *n;
    float d;
    int i;
    float dmg = 0;
    float barDmg = 0;
    VEC3 pos;
    VEC3 at;
    float partDmg = 0;
    AI_CTRL *ai;
    CT_SLOT *slot;

    if (a->state != 1)
        return 0;
    h = a->hier;
    ai = &h->ai;
    d = VecDist(&a->pos, p);
    if (radius * 4.0f < d)
        return 0;
    dmg = 0.085f;
    barDmg = 0.028333334f;
    dmg = dmg / g_ctToughness;
    barDmg = barDmg / g_ctToughness;
    a->health = a->health - dmg;
    g_ctBar = g_ctBar - barDmg;
    BossBarHold();
    for (i = 0; i < 4; i++) {
        n = &g_ctNodes[i];
        node = &h->nodes[n->node];
        if (node->unk0C == 1) {
            node->unk08 = 0;
            if (node->unk08 <= 0.0f) {
                node->unk0C = 4;
                HierBreak(a, n->mesh, n->hit);
                pos.x = node->matrix[12];
                pos.y = node->matrix[13];
                pos.z = node->matrix[14];
            }
        }
    }
    if (g_ctBar <= 0.0f)
        CtowerFinish(a);
    if (a->health <= 0.0f) {
        a->health = 0;
        a->state = 4;
        BlastAdd(p, 5.0f, 0, 0);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        AiSetState(ai, 0xE01);
        CTOWER_BREAK(a);
        HierBreak(a, 7, 6);
        HierBreak(a, 6, 5);
        GunFireReset();
        for (i = 0; i < 6; i++) {
            slot = &g_ctSlots[i];
            if (slot->active) {
                slot->actor->health = 0;
                h = slot->actor->hier;
                switch (slot->actor->def->type) {
                case 0x40000:
                    node = &h->nodes[2];
                    at.x = node->matrix[12];
                    at.y = node->matrix[13];
                    at.z = node->matrix[14];
                    RoverBreak(slot->actor, &at);
                    break;
                case 0x40001:
                    node = &h->nodes[6];
                    at.x = node->matrix[12];
                    at.y = node->matrix[13];
                    at.z = node->matrix[14];
                    GunbaseBreak(slot->actor, &at);
                    break;
                }
            }
        }
    }
    return 1;
}

/* Shot: the part hit flashes and loses health, panels and antennas fall
 * off, and once the tower's health is gone everything it sent out goes
 * too. */
// FUNCTION: ABH 0x40b320
int CtowerTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    HIER *h;
    HIER_NODE *node;
    CT_NODE *n;
    AI_CTRL *ai;
    CT_SLOT *slot;
    VEC3 pos;
    float dmg = 0;
    float barDmg = 0;
    float partDmg = 0;
    int i;

    h = a->hier;
    ai = &h->ai;
    PfxPlayHit(2, hit);
    SoundPlay3D(Unk4977F0(2) + 0x24, -1, 0, 1.0f, 1.0f, hit->pos);
    if (a->state != 1)
        return 0;
    dmg = 0.016666668f;
    barDmg = 0.0055555557f;
    partDmg = 0.1f;
    BossBarHold();
    h->nodes[11].angOfs.y = h->nodes[11].angOfs.y - RandRange(-1.5f, 1.5f);
    switch (hit->part) {
    case 2:
        node = &h->nodes[5];
        h->meshes[3].color = 0xF0FFFFFF;
        h->meshes[3].colorTime = 5;
        if (node->unk0C != 1)
            break;
        node->unk08 = node->unk08 - partDmg;
        if (node->unk08 <= 0.0f) {
            BlastAdd(&hit->pos, 3.0f, 0, 0);
            SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, hit->pos);
            HierBreak(a, 3, 2);
            pos.x = node->matrix[12];
            pos.y = node->matrix[13];
            pos.z = node->matrix[14];
        }
        break;
    case 4:
        node = &h->nodes[9];
        h->meshes[5].color = 0xF0FFFFFF;
        h->meshes[5].colorTime = 5;
        if (node->unk0C != 1)
            break;
        node->unk08 = node->unk08 - partDmg;
        if (node->unk08 <= 0.0f) {
            BlastAdd(&hit->pos, 3.0f, 0, 0);
            SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, hit->pos);
            HierBreak(a, 5, 4);
            pos.x = node->matrix[12];
            pos.y = node->matrix[13];
            pos.z = node->matrix[14];
        }
        break;
    case 3:
        node = &h->nodes[7];
        h->meshes[4].color = 0xF0FFFFFF;
        h->meshes[4].colorTime = 5;
        if (node->unk0C != 1)
            break;
        node->unk08 = node->unk08 - partDmg;
        if (node->unk08 <= 0.0f) {
            BlastAdd(&hit->pos, 3.0f, 0, 0);
            SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, hit->pos);
            HierBreak(a, 4, 3);
            pos.x = node->matrix[12];
            pos.y = node->matrix[13];
            pos.z = node->matrix[14];
        }
        break;
    case 1:
        node = &h->nodes[3];
        h->meshes[2].color = 0xF0FFFFFF;
        h->meshes[2].colorTime = 5;
        if (node->unk0C != 1)
            break;
        node->unk08 = node->unk08 - partDmg;
        if (node->unk08 <= 0.0f) {
            BlastAdd(&hit->pos, 3.0f, 0, 0);
            SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, hit->pos);
            HierBreak(a, 2, 1);
            pos.x = node->matrix[12];
            pos.y = node->matrix[13];
            pos.z = node->matrix[14];
        }
        break;
    case 0:
    case 6:
        h->meshes[7].color = 0xF0FFFFFF;
        h->meshes[7].colorTime = 5;
        break;
    case 5:
        /* the antennas */
        h->meshes[6].color = 0xF0FFFFFF;
        h->meshes[6].colorTime = 5;
        for (i = 0; i < 4; i++) {
            n = &g_ctNodes[i];
            node = &h->nodes[n->node];
            if (node->unk0C == 1) {
                node->unk08 = node->unk08 - partDmg;
                if (node->unk08 <= 0.0f) {
                    node->unk0C = 4;
                    BlastAdd(&hit->pos, 3.0f, 0, 0);
                    SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, hit->pos);
                    HierBreak(a, n->mesh, n->hit);
                    pos.x = node->matrix[12];
                    pos.y = node->matrix[13];
                    pos.z = node->matrix[14];
                }
            }
        }
        break;
    }
    dmg = dmg / g_ctToughness;
    barDmg = barDmg / g_ctToughness;
    if ((g_ctBar = g_ctBar - barDmg) <= 0.0f)
        CtowerFinish(a);
    a->health = a->health - dmg;
    if (a->health <= 0.0f) {
        a->health = 0;
        a->state = 4;
        BlastAdd(&hit->pos, 5.0f, 0, 0);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, hit->pos);
        AiSetState(ai, 0xE01);
        CTOWER_BREAK(a);
        HierBreak(a, 7, 6);
        HierBreak(a, 6, 5);
        h->meshes[0].visible = 0;
        h->meshes[1].visible = 1;
        GunFireReset();
        for (i = 0; i < 6; i++) {
            slot = &g_ctSlots[i];
            if (slot->active) {
                slot->actor->health = 0;
                switch (slot->actor->def->type) {
                case 0x40000:
                    RoverTouch(slot->actor, p, hit);
                    break;
                case 0x40001:
                    GunbaseTouch(slot->actor, p, hit);
                    break;
                }
            }
        }
    }
    return 0;
}

/* Sends out the next of the wave into a free slot: gun bases on random
 * spots (first lockdown), rovers on paths (second), or one big gun base and
 * then rovers (third). */
// FUNCTION: ABH 0x40bd50
int CtowerSpawn(ACTOR *a, int tower)
{
    char (*paths)[0x20];
    VEC3 *pos;
    int n;
    int i;
    int r;
    int unique = 0;
    CT_SLOT *slot;
    int found;

    if (g_ctWaveDone)
        return 0;
    found = 0;
    for (i = 0; i < 6; i++) {
        switch (g_ctStage) {
        case 0:
            if (i <= 2) {
                slot = &g_ctSlots[i];
                if (!slot->active) {
                    found = 1;
                    break;
                }
            }
            break;
        case 1:
            if (i > 2 && i <= 5) {
                slot = &g_ctSlots[i];
                if (!slot->active) {
                    found = 1;
                    break;
                }
            }
            break;
        case 2:
            if (!g_ctBigSlot) {
                slot = g_ctSlots;
                found = 1;
                break;
            }
            if (i > 2 && i <= 4) {
                slot = &g_ctSlots[i];
                if (!slot->active)
                    found = 1;
            }
            break;
        }
        if (found)
            break;
    }
    if (!found)
        return 0;
    switch (g_ctStage) {
    case 0:
        if (!slot->actor) {
            slot->actor = SpawnChild(a, 0x40001, a->def);
            slot->hier = slot->actor->hier;
            slot->def = slot->actor->def;
        } else {
            slot->actor = SpawnActorBody(slot->def, (BODY *)slot->hier);
        }
        n = 6;
        r = rand() % n;
        while (!unique) {
            unique = 1;
            for (i = 0; i < 6; i++) {
                if (g_ctSlots[i].spot == r) {
                    unique = 0;
                    break;
                }
            }
            if (!unique)
                r = rand() % n;
        }
        pos = &g_ctSpots[r];
        slot->actor->pos = *pos;
        slot->actor->ang.y = 1.57f;
        slot->spot = r;
        GunbaseInit(slot->actor);
        break;
    case 1:
        if (!slot->actor) {
            slot->actor = SpawnChild(a, 0x40000, a->def);
            slot->hier = slot->actor->hier;
            slot->def = slot->actor->def;
        } else {
            slot->actor = SpawnActorBody(slot->def, (BODY *)slot->hier);
        }
        paths = g_ctPaths31;
        n = i - 3;
        if (i < 0)
            i = 0;
        strcpy(slot->actor->def->path, paths[n]);
        PathStart(slot->actor, slot->actor->def->path);
        a->pathSpeed = 0.16666667f;
        PathUpdateSpeed(slot->actor);
        break;
    case 2:
        if (!g_ctBigSlot) {
            if (!slot->actor) {
                slot->actor = SpawnChild(a, 0x40001, a->def);
                slot->hier = slot->actor->hier;
                slot->def = slot->actor->def;
            } else {
                slot->actor = SpawnActorBody(slot->def, (BODY *)slot->hier);
            }
            g_ctBigSlot = 1;
            n = 3;
            r = rand() % n;
            pos = &g_ctSpots2[r];
            slot->actor->pos = *pos;
            slot->actor->ang.y = 1.57f;
            GunbaseInit(slot->actor);
        } else {
            if (!slot->actor) {
                slot->actor = SpawnChild(a, 0x40000, a->def);
                slot->hier = slot->actor->hier;
                slot->def = slot->actor->def;
            } else {
                slot->actor = SpawnActorBody(slot->def, (BODY *)slot->hier);
            }
            paths = g_ctPaths32;
            n = 4;
            strcpy(slot->actor->def->path, paths[rand() % n]);
            PathStart(slot->actor, slot->actor->def->path);
            a->pathSpeed = 0.16666667f;
            PathUpdateSpeed(slot->actor);
        }
        break;
    }
    g_ctSpawned++;
    if (g_ctSpawned >= 3)
        g_ctWaveDone = 1;
    slot->active = 1;
    slot->actor->parent = 0;
    slot->dropped = 0;
    return 0;
}

/* A gun base or rover is gone: frees its slot. */
// FUNCTION: ABH 0x40c3a0
int CtowerChildGone(ACTOR *a)
{
    ACTOR *act;
    int i;

    if (!g_ctInit)
        return 0;
    for (i = 0; i < 6; i++) {
        act = g_ctSlots[i].actor;
        if (act == a) {
            g_ctSlots[i].actor = 0;
            g_ctSlots[i].active = 0;
            g_ctSlots[i].spot = -1;
            g_ctKills++;
            if (i < 3)
                g_ctBigSlot = 0;
            return 0;
        }
    }
    return 0;
}

// FUNCTION: ABH 0x40c490
void CtowerDrawSpark(int frame, VEC3 *pos)
{
    DrawBillboardRect(&g_unk9F0BA0[frame], 0x48, pos, 0, 0.6f, 1.2f, 0x99FFFFFF);
}

// FUNCTION: ABH 0x40c510
int CtowerUpdate(ACTOR *a)
{
    HIER *h;
    AI_CTRL *ai;
    VEC3 cam;
    VEC3 pos;
    CT_SLOT *slot;
    DROP *drop;
    int i;
    int alive;
    int flags;
    int t60;
    int t180;

    if (g_activePlayers == 1) {
        g_ctToughness = 2.0f;
        g_ctRate = 1.5f;
    } else {
        g_ctToughness = 3.0f;
        g_ctRate = 2.15f;
    }
    g_ctToughness = SettingGetF(30) * g_ctToughness;
    g_ctRate = SettingGetF(29) * g_ctRate;
    t60 = 60.0f / g_ctRate;
    t180 = 180.0f / g_ctRate;
    switch (g_ctStage) {
    case 0:
        flags = 0x10;
        break;
    case 1:
        flags = 0x100;
        break;
    case 2:
        flags = 0x1000;
        break;
    }
    h = a->hier;
    ai = &h->ai;
    if (!g_paused)
        ai->timer++;
    if (g_ctActive && ai->state != 0xE01 && ai->state != 0xF01)
        BossBarDraw(0, g_ctBar, a->health, flags, 0.33f);
    CamGetPos(&cam);
    if (a->state == 1)
        h->nodes[11].angOfs.y = h->nodes[11].angOfs.y + 0.05f;
    for (i = 0; i <= 7; i++) {
        if (h->meshes[i].colorTime > 0)
            h->meshes[i].colorTime--;
        if (h->meshes[i].colorTime == 0)
            h->meshes[i].color = 0;
    }
    switch (ai->state) {
    case 1:
        if (ai->timer >= 120)
            AiSetState(ai, 0x200);
        break;
    case 0x200:
        if (ai->timer >= t60)
            AiSetState(ai, 0x300);
        break;
    case 0x202:
        /* between waves */
        g_ctWaveDone = 0;
        g_ctSpawned = 0;
        if (ai->timer >= t180)
            AiSetState(ai, 0x300);
        break;
    case 0x300:
        CtowerSpawn(a, g_ctTower);
        AiSetState(ai, 0x200);
        break;
    case 0xE01:
        if (ai->timer >= 60) {
            g_ctDestroyed = 1;
            AiSetState(ai, 0xF01);
        }
        break;
    case 0xF01:
        if (ai->timer >= 60 && g_ctTower == 2)
            g_bossDead = 1;
        break;
    case 0xD01:
        break;
    case 0x101:
    case 0x102:
        break;
    case 0x103:
        if (ai->timer > 240)
            a->unk1C4 = 0;
        break;
    case 0x104:
        CtowerActivate(a);
        break;
    case 0x304:
        /* out of time: the beam */
        g_ctBeamOn = 1;
        if (g_ctBeamOn)
            g_ctBeamTime++;
        if (g_ctBeamTime == 120)
            ActorHitPlayer(a, 1000.0f, 6);
        if (g_ctBeamTime >= 300)
            CtowerBeamReset(a);
        break;
    default:
        DebugPrintf("ctower_ai: bad ai state");
    }
    HierPose(a);
    alive = 0;
    for (i = 0; i < 6; i++) {
        slot = &g_ctSlots[i];
        if (slot->active) {
            alive++;
            h = slot->actor->hier;
            ai = &h->ai;
            if (ai->state == 0xE01 && !slot->dropped) {
                drop = DropPick(g_ctDrops);
                pos = slot->actor->pos;
                pos.y = pos.y + 2.0f;
                CtowerDrop(pos);
                slot->dropped = 1;
            }
        }
    }
    ai = &a->hier->ai;
    if (ai->state != 0x304) {
        g_ctTimer++;
        if (g_ctTimer > 5400) {
            if (a->state == 1) {
                CTOWER_BREAK(a);
                AiSetState(ai, 0x304);
            } else {
                g_ctBeamOn = 0;
            }
        } else if (!alive && g_ctWaveDone) {
            AiSetState(ai, 0x202);
            g_ctWaves++;
        }
    }
    return 0;
}

/* A pickup from a destroyed gun base or rover. */
// FUNCTION: ABH 0x40cc60
int CtowerDrop(VEC3 pos)
{
    return PickupTossForward(DropPick(g_ctDrops)->type, pos, 600);
}
