/*
 * game.c - the "global" object (StartLog "global_powerup"): load progress,
 * the game mode callbacks and state machine, game and level start and end,
 * body animation from packed quaternions, the attract loop, credits, coins
 * and the cabinet buttons. It owns the game globals at 0x7162000..0x7165000.
 *
 * Original object boundaries: functions 0x423110..0x42746F.
 */
#include "abh.h"
#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Red, for the debug trail's spheres (trail.c); owner unknown. */
// GLOBAL: ABH 0x520e18
float g_unk520E18[4] = { 1.0f, 0, 0, 0 };

/* Green, for the debug shadow mesh and scene paths (debug.c); owner unknown. */
// GLOBAL: ABH 0x520e28
float g_unk520E28[4] = { 0, 1.0f, 0, 0 };

/* Blue, for normals, rays and second radii in the debug draws (debug.c). */
// GLOBAL: ABH 0x520e38
float g_unk520E38[4] = { 0, 0, 1.0f, 0 };

/* White and yellow; unreferenced. */
// GLOBAL: ABH 0x520e48
float g_unk520E48[4] = { 1.0f, 1.0f, 1.0f, 0 };

// GLOBAL: ABH 0x520e58
float g_unk520E58[4] = { 1.0f, 1.0f, 0, 0 };

/* Cyan, for the debug area outlines (scene.c) and triangles (debug.c);
   owner unknown. */
// GLOBAL: ABH 0x520e68
float g_unk520E68[4] = { 0, 1.0f, 1.0f, 0 };

/* Magenta; unreferenced. */
// GLOBAL: ABH 0x520e78
float g_unk520E78[4] = { 1.0f, 0, 1.0f, 0 };

/* Smoke colours and their random ranges for model pieces (piece.c) and
 * others; owner unknown. */
// GLOBAL: ABH 0x520e88
float g_unk520E88[4] = { 0.45f, 0.7f, 0, 0 };

// GLOBAL: ABH 0x520e98
float g_unk520E98[4] = { 0.1f, 0.1f, 0.1f, 0 };

/* Blood colours of the victim's chestburster (victim.c). */
// GLOBAL: ABH 0x520ea8
float g_unk520EA8[4] = { 0.7f, 0, 0.1f, 0 };

// GLOBAL: ABH 0x520eb8
float g_unk520EB8[4] = { 0.1f, 0.1f, 0.1f, 0 };

// GLOBAL: ABH 0x520ec8
float g_unk520EC8[4] = { 0.9f, 0.9f, 0.9f, 0 };

// GLOBAL: ABH 0x520ed8
float g_unk520ED8[4] = { 0.05f, 0.05f, 0.05f, 0 };

/* Unreferenced. */
// GLOBAL: ABH 0x520ee8
float g_unk520EE8[4] = { 0.3f, 0.1f, 0, 0 };

/* Colours passed to the queen's breath effect; owner unknown. */
// GLOBAL: ABH 0x520ef8
float g_unk520EF8[4] = { 0.5f, 0.7f, 0, 0 };

// GLOBAL: ABH 0x520f08
float g_unk520F08[4] = { 0.4f, 0.4f, 0.3f, 0 };

/* Unit axes; owner unknown (used by rocket.c). */
// GLOBAL: ABH 0x520f18
float g_axisX[4] = { 1.0f, 0, 0, 0 };

// GLOBAL: ABH 0x520f28
float g_axisY[4] = { 0, 1.0f, 0, 0 };

// GLOBAL: ABH 0x520f38
float g_axisZ[4] = { 0, 0, 1.0f, 0 };

/* Euler angles: a quarter turn about Y; owner unknown (SpawnActor). */
// GLOBAL: ABH 0x520f48
float g_rotY90[4] = { 0, 1.5707964f, 0, 0 };

/* Half and three-quarter turns; unreferenced. */
// GLOBAL: ABH 0x520f58
float g_rotY180[4] = { 0, 3.1415927f, 0, 0 };

// GLOBAL: ABH 0x520f68
float g_rotYNeg90[4] = { 0, -1.5707964f, 0, 0 };

/* A copy of the queen's animation ranges (queen.c), for the debug panel. */
// GLOBAL: ABH 0x520fc0
QANIM g_queenAnimsDbg[13] = {
    { "QFINALDEATH", 0.0f, 0.0f, 210.0f },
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

/* Creature animation files (AnimLoadAll), indexed by the actor type's
   anim (BodySetAnim). */
// GLOBAL: ABH 0x5213a0
ANIM_FILE g_animFiles[14] = {
    { "anim_warrior.bin", 270, 0 },
    { "anim_huggy.bin", 198, 0 },
    { "anim_egg.bin", 66, 0 },
    { "anim_loader.bin", 840, 1 },
    { "anim_jarhead.bin", 306, 0 },
    { "anim_bursty.bin", 102, 0 },
    { "anim_queen.bin", 330, 0 },
    { "anim_hose.bin", 102, 0 },
    { "anim_UTIL_LIGHT.bin", 48, 0 },
    { "anim_dragon.bin", 330, 0 },
    { "anim_slug.bin", 150, 0 },
    { "anim_synth_loader.bin", 102, 0 },
    { "anim_dburster.bin", 174, 0 },
    { "anim_Victim_A.bin", 120, 0 },
};

/* Owner unknown; passed to SoundPlay3D as the position. */
// GLOBAL: ABH 0x6910c90
VEC3 g_listenerPos;

/* Owner unknown; only its address is used (queen hit effects). */
// GLOBAL: ABH 0xa05728
VEC3 g_unkA05728;

/* Counters used by SpawnActor to vary actors; owner unknown. */
// GLOBAL: ABH 0xa058b8
int g_unkA058B8;

// GLOBAL: ABH 0xa058bc
int g_unkA058BC;

/* Texture 0x379 atlas (HUD), 26 entries; owner unknown. */
// GLOBAL: ABH 0x9f06c0
IMAGE g_unk9F06C0[26] = {
    { 443.0f, 203.0f, 310.0f, 82.0f, 350.0f, 424.0f, 155.0f, 41.0f, 0.342285f, 0.585449f, 0.644043f, 0.506348f },  /* 0 */
    { 88.0f, 125.0f, 211.0f, 126.0f, 660.0f, 588.0f, 0.0f, 0.0f, 0.64502f, 0.425293f, 0.850098f, 0.303223f },  /* 1 */
    { 48.0f, 318.0f, 350.0f, 212.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.000488f, 0.999512f, 0.341309f, 0.793457f },  /* 2 */
    { 11.0f, 163.0f, 208.0f, 164.0f, 660.0f, 424.0f, 0.0f, 0.0f, 0.64502f, 0.585449f, 0.847168f, 0.42627f },  /* 3 */
    { 5.0f, 218.0f, 350.0f, 212.0f, 0.0f, 212.0f, 0.0f, 0.0f, 0.000488f, 0.79248f, 0.341309f, 0.586426f },  /* 4 */
    { 2.0f, 155.0f, 241.0f, 156.0f, 627.0f, 752.0f, 0.0f, 0.0f, 0.612793f, 0.265137f, 0.847168f, 0.11377f },  /* 5 */
    { 5.0f, 216.0f, 350.0f, 212.0f, 0.0f, 424.0f, 0.0f, 0.0f, 0.000488f, 0.585449f, 0.341309f, 0.379395f },  /* 6 */
    { 6.0f, 199.0f, 227.0f, 200.0f, 400.0f, 752.0f, 0.0f, 0.0f, 0.391113f, 0.265137f, 0.611816f, 0.070801f },  /* 7 */
    { 0.0f, 225.0f, 350.0f, 212.0f, 0.0f, 636.0f, 0.0f, 0.0f, 0.000488f, 0.378418f, 0.341309f, 0.172363f },  /* 8 */
    { 0.0f, 189.0f, 350.0f, 212.0f, 350.0f, 0.0f, 0.0f, 0.0f, 0.342285f, 0.999512f, 0.683105f, 0.793457f },  /* 9 */
    { 0.0f, 166.0f, 400.0f, 126.0f, 0.0f, 848.0f, 0.0f, 0.0f, 0.000488f, 0.171387f, 0.390137f, 0.049316f },  /* 10 */
    { 0.0f, 136.0f, 350.0f, 212.0f, 350.0f, 212.0f, 0.0f, 0.0f, 0.342285f, 0.79248f, 0.683105f, 0.586426f },  /* 11 */
    { 278.0f, 18.0f, 279.0f, 42.0f, 341.0f, 974.0f, 0.0f, 0.0f, 0.333496f, 0.04834f, 0.60498f, 0.008301f },  /* 12 */
    { 434.0f, 302.0f, 310.0f, 82.0f, 350.0f, 506.0f, 155.0f, 41.0f, 0.342285f, 0.505371f, 0.644043f, 0.42627f },  /* 13 */
    { 0.0f, 469.0f, 214.0f, 42.0f, 620.0f, 952.0f, 0.0f, 0.0f, 0.605957f, 0.069824f, 0.813965f, 0.029785f },  /* 14 */
    { 393.0f, 143.0f, 178.0f, 37.0f, 700.0f, 0.0f, 0.0f, 0.0f, 0.684082f, 0.999512f, 0.856934f, 0.964355f },  /* 15 */
    { 579.0f, 152.0f, 178.0f, 37.0f, 700.0f, 37.0f, 0.0f, 0.0f, 0.684082f, 0.963379f, 0.856934f, 0.928223f },  /* 16 */
    { 528.0f, 91.0f, 178.0f, 37.0f, 700.0f, 74.0f, 0.0f, 0.0f, 0.684082f, 0.927246f, 0.856934f, 0.89209f },  /* 17 */
    { 600.0f, 33.0f, 178.0f, 37.0f, 700.0f, 111.0f, 0.0f, 0.0f, 0.684082f, 0.891113f, 0.856934f, 0.855957f },  /* 18 */
    { 333.0f, 89.0f, 178.0f, 37.0f, 700.0f, 148.0f, 0.0f, 0.0f, 0.684082f, 0.85498f, 0.856934f, 0.819824f },  /* 19 */
    { 447.0f, 385.0f, 310.0f, 82.0f, 350.0f, 588.0f, 155.0f, 41.0f, 0.342285f, 0.425293f, 0.644043f, 0.346191f },  /* 20 */
    { 435.0f, 482.0f, 310.0f, 82.0f, 350.0f, 670.0f, 155.0f, 41.0f, 0.342285f, 0.345215f, 0.644043f, 0.266113f },  /* 21 */
    { 0.0f, 0.0f, 178.0f, 37.0f, 700.0f, 185.0f, 0.0f, 0.0f, 0.684082f, 0.818848f, 0.856934f, 0.783691f },  /* 22 */
    { 593.0f, 559.0f, 207.0f, 41.0f, 627.0f, 908.0f, 0.0f, 0.0f, 0.612793f, 0.112793f, 0.813965f, 0.07373f },  /* 23 */
    { 1.0f, 62.0f, 341.0f, 41.0f, 0.0f, 974.0f, 0.0f, 0.0f, 0.000488f, 0.04834f, 0.33252f, 0.009277f },  /* 24 */
    { 110.0f, 59.0f, 200.0f, 32.0f, 660.0f, 714.0f, 0.0f, 0.0f, 0.64502f, 0.302246f, 0.839355f, 0.271973f },  /* 25 */
};

/* Spark frames (ctower), 64 of them; owner unknown. */
// GLOBAL: ABH 0x9f0ba0
IMAGE g_unk9F0BA0[64] = {
    { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.000977f, 0.000977f, 0.124023f, 0.124023f },  /* 0 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 64.0f, 0.0f, 0.0f, 0.000977f, 0.125977f, 0.124023f, 0.249023f },  /* 1 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 128.0f, 0.0f, 0.0f, 0.000977f, 0.250977f, 0.124023f, 0.374023f },  /* 2 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 192.0f, 0.0f, 0.0f, 0.000977f, 0.375977f, 0.124023f, 0.499023f },  /* 3 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 256.0f, 0.0f, 0.0f, 0.000977f, 0.500977f, 0.124023f, 0.624023f },  /* 4 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 320.0f, 0.0f, 0.0f, 0.000977f, 0.625977f, 0.124023f, 0.749023f },  /* 5 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 384.0f, 0.0f, 0.0f, 0.000977f, 0.750977f, 0.124023f, 0.874023f },  /* 6 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 448.0f, 0.0f, 0.0f, 0.000977f, 0.875977f, 0.124023f, 0.999023f },  /* 7 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 0.0f, 0.125977f, 0.000977f, 0.249023f, 0.124023f },  /* 8 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 64.0f, 64.0f, 0.0f, 0.0f, 0.125977f, 0.125977f, 0.249023f, 0.249023f },  /* 9 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 64.0f, 128.0f, 0.0f, 0.0f, 0.125977f, 0.250977f, 0.249023f, 0.374023f },  /* 10 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 64.0f, 192.0f, 0.0f, 0.0f, 0.125977f, 0.375977f, 0.249023f, 0.499023f },  /* 11 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 64.0f, 256.0f, 0.0f, 0.0f, 0.125977f, 0.500977f, 0.249023f, 0.624023f },  /* 12 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 64.0f, 320.0f, 0.0f, 0.0f, 0.125977f, 0.625977f, 0.249023f, 0.749023f },  /* 13 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 64.0f, 384.0f, 0.0f, 0.0f, 0.125977f, 0.750977f, 0.249023f, 0.874023f },  /* 14 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 64.0f, 448.0f, 0.0f, 0.0f, 0.125977f, 0.875977f, 0.249023f, 0.999023f },  /* 15 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 128.0f, 0.0f, 0.0f, 0.0f, 0.250977f, 0.000977f, 0.374023f, 0.124023f },  /* 16 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 128.0f, 64.0f, 0.0f, 0.0f, 0.250977f, 0.125977f, 0.374023f, 0.249023f },  /* 17 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 128.0f, 128.0f, 0.0f, 0.0f, 0.250977f, 0.250977f, 0.374023f, 0.374023f },  /* 18 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 128.0f, 192.0f, 0.0f, 0.0f, 0.250977f, 0.375977f, 0.374023f, 0.499023f },  /* 19 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 128.0f, 256.0f, 0.0f, 0.0f, 0.250977f, 0.500977f, 0.374023f, 0.624023f },  /* 20 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 128.0f, 320.0f, 0.0f, 0.0f, 0.250977f, 0.625977f, 0.374023f, 0.749023f },  /* 21 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 128.0f, 384.0f, 0.0f, 0.0f, 0.250977f, 0.750977f, 0.374023f, 0.874023f },  /* 22 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 128.0f, 448.0f, 0.0f, 0.0f, 0.250977f, 0.875977f, 0.374023f, 0.999023f },  /* 23 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 192.0f, 0.0f, 0.0f, 0.0f, 0.375977f, 0.000977f, 0.499023f, 0.124023f },  /* 24 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 192.0f, 64.0f, 0.0f, 0.0f, 0.375977f, 0.125977f, 0.499023f, 0.249023f },  /* 25 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 192.0f, 128.0f, 0.0f, 0.0f, 0.375977f, 0.250977f, 0.499023f, 0.374023f },  /* 26 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 192.0f, 192.0f, 0.0f, 0.0f, 0.375977f, 0.375977f, 0.499023f, 0.499023f },  /* 27 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 192.0f, 256.0f, 0.0f, 0.0f, 0.375977f, 0.500977f, 0.499023f, 0.624023f },  /* 28 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 192.0f, 320.0f, 0.0f, 0.0f, 0.375977f, 0.625977f, 0.499023f, 0.749023f },  /* 29 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 192.0f, 384.0f, 0.0f, 0.0f, 0.375977f, 0.750977f, 0.499023f, 0.874023f },  /* 30 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 192.0f, 448.0f, 0.0f, 0.0f, 0.375977f, 0.875977f, 0.499023f, 0.999023f },  /* 31 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 256.0f, 0.0f, 0.0f, 0.0f, 0.500977f, 0.000977f, 0.624023f, 0.124023f },  /* 32 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 256.0f, 64.0f, 0.0f, 0.0f, 0.500977f, 0.125977f, 0.624023f, 0.249023f },  /* 33 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 256.0f, 128.0f, 0.0f, 0.0f, 0.500977f, 0.250977f, 0.624023f, 0.374023f },  /* 34 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 256.0f, 192.0f, 0.0f, 0.0f, 0.500977f, 0.375977f, 0.624023f, 0.499023f },  /* 35 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 256.0f, 256.0f, 0.0f, 0.0f, 0.500977f, 0.500977f, 0.624023f, 0.624023f },  /* 36 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 256.0f, 320.0f, 0.0f, 0.0f, 0.500977f, 0.625977f, 0.624023f, 0.749023f },  /* 37 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 256.0f, 384.0f, 0.0f, 0.0f, 0.500977f, 0.750977f, 0.624023f, 0.874023f },  /* 38 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 256.0f, 448.0f, 0.0f, 0.0f, 0.500977f, 0.875977f, 0.624023f, 0.999023f },  /* 39 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 320.0f, 0.0f, 0.0f, 0.0f, 0.625977f, 0.000977f, 0.749023f, 0.124023f },  /* 40 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 320.0f, 64.0f, 0.0f, 0.0f, 0.625977f, 0.125977f, 0.749023f, 0.249023f },  /* 41 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 320.0f, 128.0f, 0.0f, 0.0f, 0.625977f, 0.250977f, 0.749023f, 0.374023f },  /* 42 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 320.0f, 192.0f, 0.0f, 0.0f, 0.625977f, 0.375977f, 0.749023f, 0.499023f },  /* 43 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 320.0f, 256.0f, 0.0f, 0.0f, 0.625977f, 0.500977f, 0.749023f, 0.624023f },  /* 44 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 320.0f, 320.0f, 0.0f, 0.0f, 0.625977f, 0.625977f, 0.749023f, 0.749023f },  /* 45 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 320.0f, 384.0f, 0.0f, 0.0f, 0.625977f, 0.750977f, 0.749023f, 0.874023f },  /* 46 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 320.0f, 448.0f, 0.0f, 0.0f, 0.625977f, 0.875977f, 0.749023f, 0.999023f },  /* 47 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 384.0f, 0.0f, 0.0f, 0.0f, 0.750977f, 0.000977f, 0.874023f, 0.124023f },  /* 48 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 384.0f, 64.0f, 0.0f, 0.0f, 0.750977f, 0.125977f, 0.874023f, 0.249023f },  /* 49 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 384.0f, 128.0f, 0.0f, 0.0f, 0.750977f, 0.250977f, 0.874023f, 0.374023f },  /* 50 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 384.0f, 192.0f, 0.0f, 0.0f, 0.750977f, 0.375977f, 0.874023f, 0.499023f },  /* 51 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 384.0f, 256.0f, 0.0f, 0.0f, 0.750977f, 0.500977f, 0.874023f, 0.624023f },  /* 52 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 384.0f, 320.0f, 0.0f, 0.0f, 0.750977f, 0.625977f, 0.874023f, 0.749023f },  /* 53 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 384.0f, 384.0f, 0.0f, 0.0f, 0.750977f, 0.750977f, 0.874023f, 0.874023f },  /* 54 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 384.0f, 448.0f, 0.0f, 0.0f, 0.750977f, 0.875977f, 0.874023f, 0.999023f },  /* 55 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 448.0f, 0.0f, 0.0f, 0.0f, 0.875977f, 0.000977f, 0.999023f, 0.124023f },  /* 56 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 448.0f, 64.0f, 0.0f, 0.0f, 0.875977f, 0.125977f, 0.999023f, 0.249023f },  /* 57 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 448.0f, 128.0f, 0.0f, 0.0f, 0.875977f, 0.250977f, 0.999023f, 0.374023f },  /* 58 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 448.0f, 192.0f, 0.0f, 0.0f, 0.875977f, 0.375977f, 0.999023f, 0.499023f },  /* 59 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 448.0f, 256.0f, 0.0f, 0.0f, 0.875977f, 0.500977f, 0.999023f, 0.624023f },  /* 60 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 448.0f, 320.0f, 0.0f, 0.0f, 0.875977f, 0.625977f, 0.999023f, 0.749023f },  /* 61 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 448.0f, 384.0f, 0.0f, 0.0f, 0.875977f, 0.750977f, 0.999023f, 0.874023f },  /* 62 */
    { 0.0f, 0.0f, 64.0f, 64.0f, 448.0f, 448.0f, 0.0f, 0.0f, 0.875977f, 0.875977f, 0.999023f, 0.999023f },  /* 63 */
};

// GLOBAL: ABH 0x71637cc
int g_unk71637CC;

/* Frames advanced this tick. */
// GLOBAL: ABH 0x7162420
int g_unk7162420;

// GLOBAL: ABH 0x7163820
int g_unk7163820;

/* Set in game mode 4 while the camera time is between 300 and 2900. */
// GLOBAL: ABH 0x7163824
int g_unk7163824;

/* Set while the missing-dongle screen is up. */
// GLOBAL: ABH 0x7163828
int g_unk7163828;

// GLOBAL: ABH 0x71636bc
float g_unk71636BC[16];

/* Sound volumes shown by the debug overlay. */
/* Frames left to show the volume bar. */
// GLOBAL: ABH 0x7163804
int g_volumeShow;

// GLOBAL: ABH 0x7163808
float g_gameVolume;

// GLOBAL: ABH 0x716380c
float g_attractVolume;

// GLOBAL: ABH 0x7163810
float g_attractPercent;

/* Threat pedal hint: shown while >= 0, frames shown. */
// GLOBAL: ABH 0x71638c4
int g_unk71638C4;

// GLOBAL: ABH 0x71638c8
int g_unk71638C8;

/* Frames the MISSION COMPLETE text has shown. */
// GLOBAL: ABH 0x71638f0
unsigned int g_unk71638F0;

/* Camera heading of the last 10 frames; the radar shows the oldest. */
// GLOBAL: ABH 0x71637dc
float g_radarHeading[10];

/* Blips in front on the radar (never set: they are all behind). */
// GLOBAL: ABH 0xa0a590
int g_radarAhead;

/* Set while the typing sound of the markup text plays. */
// GLOBAL: ABH 0xa0a594
int g_unkA0A594;

/* Frames since the mission started. */
// GLOBAL: ABH 0x71638bc
int g_missionTime;

/* Player colour used by the 'i'/'j' markup codes. */
// GLOBAL: ABH 0x7163818
unsigned int g_unk7163818;

/* Pulse scale, 1.0 and up. */
// GLOBAL: ABH 0x716381c
float g_unk716381C;

// GLOBAL: ABH 0x7162424
unsigned int g_unk7162424;

/* Frame of the zio recording being played or recorded. */
// GLOBAL: ABH 0x716242c
unsigned int g_zioFrame;

// GLOBAL: ABH 0x7162430
unsigned int g_gameFlags;

/* One per player; PLAYER.control points here (set up at 0x423DD0). */
// GLOBAL: ABH 0x716243c
INPUT_STATE g_input[4];

/* Which of the two attract movies is playing (Unk42CD70, Unk42CE20). */
// GLOBAL: ABH 0x71633b4
int g_unk71633B4;

// GLOBAL: ABH 0x71633b8
int g_unk71633B8;

/* Set when a movie frame advanced (AviAdvance). */
// GLOBAL: ABH 0x71633bc
int g_unk71633BC;

/* "VERSION 1.0.2", written at 0x423DD0. */
// GLOBAL: ABH 0x71633c0
char g_version[32];

/* Debug switches; bit 0x4000000 forces a fixed fog. */
// GLOBAL: ABH 0x71633e0
unsigned int g_debugFlags;

/* Nonzero: record input to levelN.zio, else play it back. */
// GLOBAL: ABH 0x71633e4
int g_unk71633E4;
/* Nonzero while the debug (free) camera drives the view (camera.c). */
// GLOBAL: ABH 0x71633e8
int g_freeCam;


// GLOBAL: ABH 0x71633ec
int g_unk71633EC;

/* Cleared by GameReset; the unused Unk495350 (zio.c) adds to it. */
// GLOBAL: ABH 0x71633f0
int g_unk71633F0[12];

/* Cleared by GameReset; the unused Unk495260 (zio.c) adds to it. */
// GLOBAL: ABH 0x7163420
float g_unk7163420[12];

/* Page up/down in the debug keyboard. */
// GLOBAL: ABH 0x7163450
int g_unk7163450;

/* Frame shown by the queen animation panel (QueenAnimDebug). */
// GLOBAL: ABH 0x7163454
float g_animFrame;

/* Actor picked in the debug view. */
// GLOBAL: ABH 0x716345c
ACTOR *g_unk716345C;

/* Light being edited in the light editor (light.c). */
// GLOBAL: ABH 0x7163460
LIGHT *g_lightSel;

// GLOBAL: ABH 0x716346c
int g_unk716346C;

/* Centre-screen message and the frames left to show it. */
// GLOBAL: ABH 0x7163470
char g_unk7163470[256];

// GLOBAL: ABH 0x7163570
int g_unk7163570;

// GLOBAL: ABH 0x7163574
int g_unk7163574;
/* Frame the camera last seeked to (CamSeek). */
// GLOBAL: ABH 0x7163578
float g_seekFrame;

/* Space bar; consumed by Display. */
// GLOBAL: ABH 0x716357c
int g_unk716357C;


/* Nonzero while the game is paused; AI timers stop. */
// GLOBAL: ABH 0x7163580
int g_paused;

/* Frame step while paused: 1 runs one frame, 2 pauses again. */
// GLOBAL: ABH 0x7163584
int g_unk7163584;

/* Active lights (light.c): 128 records each, allocated by LightInit. */
// GLOBAL: ABH 0x7163588
int g_lightCount;

// GLOBAL: ABH 0x716358c
LIGHT *g_lightList;

/* Visible lights that are not LIGHT_STATIC (LightSort). */
// GLOBAL: ABH 0x7163590
int g_dynLightCount;

// GLOBAL: ABH 0x7163594
LIGHT *g_dynLights;

/* Visible lights (LightSelect). */
// GLOBAL: ABH 0x7163598
int g_visLightCount;

// GLOBAL: ABH 0x716359c
LIGHT *g_visLights;

/* Scene lights (three slots); owner unknown. */
// GLOBAL: ABH 0x71635a0
LIGHT *g_lights[3];

// GLOBAL: ABH 0x71635bc
float g_viewMatrix[16];
/* Inverse of g_viewMatrix (camera to world). */
// GLOBAL: ABH 0x71635fc
float g_viewMatrixInv[16];


/* World-to-view matrix used for culling. */
// GLOBAL: ABH 0x716363c
float g_unk716363C[16];
/* Inverse of g_unk716363C; CamScreenToWorld uses it. */
// GLOBAL: ABH 0x716367c
float g_unk716367C[16];


// GLOBAL: ABH 0x71636fc
float g_unk71636FC[16];
/* Projection: focal lengths in pixels and the screen centre. */
// GLOBAL: ABH 0x716373c
float g_focalX;

// GLOBAL: ABH 0x7163740
float g_focalY;

// GLOBAL: ABH 0x7163744
float g_screenCX;

// GLOBAL: ABH 0x7163748
float g_screenCY;

/* Vertical field of view (CamSetFov). */
// GLOBAL: ABH 0x7163754
float g_fov;


// GLOBAL: ABH 0x7163758
float g_frustLeft;

// GLOBAL: ABH 0x716375c
float g_frustRight;

// GLOBAL: ABH 0x7163760
float g_frustBottom;

// GLOBAL: ABH 0x7163764
float g_frustTop;

// GLOBAL: ABH 0x7163768
float g_frustNear;

// GLOBAL: ABH 0x716376c
float g_frustFar;
// GLOBAL: ABH 0x7163770
float g_tanHalfFov;

/* Copy of g_unk716367C taken while the free camera is active. */
// GLOBAL: ABH 0x7163774
float g_unk7163774[16];

// GLOBAL: ABH 0x71637b4
float g_unk71637B4;

// GLOBAL: ABH 0x71637b8
float g_unk71637B8;


/* Debug view switches; bit 0x20 outlines the picked actor. */
// GLOBAL: ABH 0x71637d0
int g_unk71637D0;

/* Bit 3 toggles for blinking text. */
// GLOBAL: ABH 0x71637d4
unsigned int g_blinkFlags;

/* Second texture of the scene in a vision mode (effects.c), 0 normally. */
// GLOBAL: ABH 0x71637bc
int g_visionTex;

// GLOBAL: ABH 0x71637c0
int g_visionPrev;

// GLOBAL: ABH 0x71637c4
int g_vision;

// GLOBAL: ABH 0x71637c8
int g_visionFlicker;

/* Bit per player, cleared when the player joins. */
// GLOBAL: ABH 0x7163814
int g_unk7163814;

// GLOBAL: ABH 0x71638ac
unsigned int g_playerMask;

/* Set when a boss dies. */
// GLOBAL: ABH 0x71638b0
int g_bossDead;

// GLOBAL: ABH 0x71638b4
int g_gameMode;

/* Bit per completed level (1, 2, 4, 8; 0x10 final). */
// GLOBAL: ABH 0x71638b8
unsigned int g_levelsDone;
/* g_missionTime when the boss camera started. */
// GLOBAL: ABH 0x71638c0
int g_bossCamTime;

/* Head of the live actor list and its count (gameobj.c). */
// GLOBAL: ABH 0x71638cc
ACTOR *g_actorList;

// GLOBAL: ABH 0x71638d0
int g_actorCount;

// GLOBAL: ABH 0x71638d8
int g_unk71638D8;

// GLOBAL: ABH 0x71638dc
ACTOR *g_unk71638DC;

// GLOBAL: ABH 0x71638e0
int g_unk71638E0;

// GLOBAL: ABH 0x71638e4
int g_unk71638E4;

/* Counts attract demos; picks the demo level (GameStart). */
// GLOBAL: ABH 0x71638f4
int g_unk71638F4;


// GLOBAL: ABH 0x71638d4
int g_memPool;

// GLOBAL: ABH 0x7163904
int g_unk7163904;

// GLOBAL: ABH 0x7163908
int g_numPlayers;

/* 1 for a one-player game; scales boss toughness. */
// GLOBAL: ABH 0x716390c
int g_activePlayers;

/* Size unknown. */
// GLOBAL: ABH 0x7163910
int g_playerPresent[2];

/* Set when a level starts (SkinLevelStart). */
// GLOBAL: ABH 0x7163920
int g_unk7163920;

// GLOBAL: ABH 0x7163924
MODEL_REC *g_modelTable;

// GLOBAL: ABH 0x7163928
int g_modelCount;

// GLOBAL: ABH 0x716392c
SKIN *g_skinTab;

// GLOBAL: ABH 0x7163930
int g_skinCount;

// GLOBAL: ABH 0x7163934
int g_unk7163934;

/* Set when every startup sound is loaded. */
// GLOBAL: ABH 0x7163938
int g_unk7163938;

// GLOBAL: ABH 0x716393c
int g_unk716393C;

/* Startup sound load progress, 0..1. */
// GLOBAL: ABH 0x7163940
float g_unk7163940;

/* Cheat-code entry (debug.c). */
// GLOBAL: ABH 0x7163944
CHEATS g_cheats;

// GLOBAL: ABH 0x71639f4
int g_gunsFiring;

// GLOBAL: ABH 0x71639f8
ACTOR *g_gunFiring1;

// GLOBAL: ABH 0x71639fc
ACTOR *g_gunFiring2;

// GLOBAL: ABH 0x7163a00
unsigned int g_gunFireTime;

// GLOBAL: ABH 0x7163a04
int g_gunCount;

// GLOBAL: ABH 0x7163a08
ACTOR *g_gunLast;

// GLOBAL: ABH 0x7163a0c
ACTOR *g_gunPrev;

/* Cycles 0..2 to vary the pickup sound. */
// GLOBAL: ABH 0x7163a10
int g_pickupSound;

// GLOBAL: ABH 0x7163a14
int g_selectShown;

// GLOBAL: ABH 0x7163a18
int g_selectChosen;

// GLOBAL: ABH 0x7163a1c
int g_selectIndex;

/* Set when the settings were restored to defaults. */
// GLOBAL: ABH 0x7162434
int g_settingsReset;

/* Set when the high scores were restored to defaults. */
// GLOBAL: ABH 0x7162438
int g_unk7162438;

/* Frames not yet counted as a second (settings.c). */
// GLOBAL: ABH 0x7163a20
unsigned int g_auditFrames;

// GLOBAL: ABH 0x7163a24
unsigned int g_upSeconds;

/* g_upSeconds at the last timed save. */
// GLOBAL: ABH 0x7163a28
unsigned int g_lastSave;

/* Volume serial of drive C:, stored in ABH.ADJ. */
// GLOBAL: ABH 0x7163a30
unsigned int g_diskSerial;

// GLOBAL: ABH 0x7163a34
int g_unk7163A34;

// GLOBAL: ABH 0x7163a38
int g_unk7163A38;

// GLOBAL: ABH 0x7163a3c
int g_unk7163A3C;

// GLOBAL: ABH 0x7163a40
int g_unk7163A40;

/* High score tables, the image of hstd.dat (hiscore.c). */
// GLOBAL: ABH 0x7163a44
HSTD g_hstd;

/* Operator menu message (menu.c) and the frames left to show it. */
// GLOBAL: ABH 0x7163e44
char g_menuMsg[256];

// GLOBAL: ABH 0x7163f44
int g_menuMsgTime;

// GLOBAL: ABH 0x7163f48
int g_optLog;

// GLOBAL: ABH 0x7163f4c
int g_optFullscreen;

// GLOBAL: ABH 0x7163f50
int g_optMessages;

// GLOBAL: ABH 0x7163f54
int g_optNoAvi;

// GLOBAL: ABH 0x7163f58
int g_optNoOverload;

// GLOBAL: ABH 0x7163f5c
unsigned int g_unk7163F5C;

// GLOBAL: ABH 0x7163f60
float g_clearAlpha;

// GLOBAL: ABH 0x7163f64
float g_clearRed;

// GLOBAL: ABH 0x7163f68
float g_clearGreen;

// GLOBAL: ABH 0x7163f6c
float g_clearBlue;

// GLOBAL: ABH 0x7163f70
float g_fogStart;

// GLOBAL: ABH 0x7163f74
float g_fogEnd;

// GLOBAL: ABH 0x7163f78
float g_fogScale;

// GLOBAL: ABH 0x7163f7c
int g_unk7163F7C;

/* Identity; set up by GlobalPowerup, otherwise unused. */
// GLOBAL: ABH 0x7164800
float g_unk7164800[16];

/* GlobalPowerup sets up four; the game uses g_numPlayers (two). */
// GLOBAL: ABH 0x7164840
PLAYER g_players[4];

/* Loading progress, 0..1: the leading skins that are loaded (or not
   needed) make the first half, then the models the second. */
// FUNCTION: ABH 0x423110
float LoadProgress(void)
{
    int i;
    MODEL_REC *m;
    SKIN *s;
    float f;
    float progress;

    i = 0;
    if (g_skinTab) {
        s = g_skinTab;
        while (i < g_skinCount && (s->loaded || !s->needed)) {
            i++;
            s++;
        }
        f = (float)i / g_skinCount;
        return f * 0.5f;
    }
    i = 0;
    if (g_modelTable) {
        m = g_modelTable;
        while (i < g_modelCount && (m->loaded || !m->needed)) {
            i++;
            m++;
        }
        f = (float)i / g_modelCount;
        progress = f * 0.5f + 0.5;
        return progress;
    }
    return 1.0f;
}

/* Loads a step of the first skin, else the first model, still wanted;
   clears the table pointer once all are in, then g_unk7163920. */
// FUNCTION: ABH 0x423250
void LoadStep(void)
{
    int i;
    MODEL_REC *m;
    SKIN *s;

    if (g_debugFlags & 0x20000000)
        TextDraw(0, "LOADING", 220.0f, 580.0f);
    i = 0;
    if (g_skinTab) {
        s = g_skinTab;
        while (i < g_skinCount && (s->loaded || !s->needed)) {
            i++;
            s++;
        }
        if (i == g_skinCount)
            g_skinTab = NULL;
        else {
            SkinLoadStep(s);
            if (g_debugFlags & 0x20000000)
                TextDraw(0, s->file, 300.0f, 580.0f);
        }
    } else {
        i = 0;
        if (g_modelTable) {
            m = g_modelTable;
            while (i < g_modelCount && (m->loaded || !m->needed)) {
                i++;
                m++;
            }
            if (i == g_modelCount)
                g_modelTable = NULL;
            else {
                ModelRecStep(m);
                if (g_debugFlags & 0x20000000)
                    TextDraw(0, m->file, 300.0f, 580.0f);
            }
        } else
            g_unk7163920 = 0;
    }
}

/* Game mode, update: camera, the continue countdowns and vision. */
// FUNCTION: ABH 0x423450
int GameUpdate(int n)
{
    int i;
    PLAYER *p;

    switch (g_gameFlags) {
    case 0x4000:
        SelectReset();
        break;
    }
    CamUpdate();
    for (i = 0; i < g_numPlayers; i++) {
        p = &g_players[i];
        switch (p->state) {
        case PLAYER_CONTINUE:
            if (!g_paused)
                p->timer -= g_unk7162420;
            if (p->timer <= 0) {
                PlayerSetGameOver(p);
                AudPlayerStats(p->id);
            }
            break;
        }
    }
    VisionUpdate();
    return 0;
}

/* Game mode, draw: the demo banner, the select screen and loading. */
// FUNCTION: ABH 0x423550
int GameDraw(int n)
{
    PLAYER *p;

    if (g_gameFlags & 0x48001) {
        p = &g_players[0];
        if (p->demo && (g_blinkFlags & 0x10))
            TextDraw(0x108, "DEMONSTRATION MODE", 400.0f, 300.0f);
    }
    switch (g_gameFlags) {
    case 0x4000:
        SelectDraw();
        break;
    case 0x8000:
        LoadStep();
        if (!g_unk7163920) {
            g_zioFrame = 0;
            GameSetState(1);
        }
        break;
    }
    return 0;
}

/* Game mode, third callback: ends a recorded demo, joins players who
   pressed start, keeps the play-time stats and runs the state timers. */
// FUNCTION: ABH 0x423640
int GameLogic(int ms)
{
    int alive;
    int i;
    unsigned int wait;

    if (g_unk7163904 && g_gameFlags == 1 && g_unk7162424 >= 1800) {
        GameSetState(0x40000);
        if (g_unk71633E4)
            ZioSave();
    }
    if (g_unk7163904 && PlayersMaskCount()) {
        GameStop();
        Unk496840(4);
        return 0;
    }
    if ((g_gameFlags & 1) && g_bossDead) {
        SoundStopAll();
        GameSetState(0x40000);
    } else if (g_gameFlags != 4 && PlayersMaskCount()) {
        for (i = 0; i < g_numPlayers; i++) {
            if (PlayerMaskIsSet(i)) {
                PlayerJoin(&g_players[i]);
                PlayerSetPlaying(&g_players[i]);
            }
        }
    }
    alive = 0;
    for (i = 0; i < g_numPlayers; i++) {
        if (g_gameFlags == 1 && g_players[i].state == PLAYER_PLAYING) {
            g_players[i].stats[0] += g_unk7162420;
            if (g_players[i].guns[0].type == 1)
                g_players[i].stats[2] += g_unk7162420;
            else
                g_players[i].stats[1] += g_unk7162420;
        }
        if (!(g_players[i].state & (PLAYER_IDLE | PLAYER_GAMEOVER)))
            alive++;
    }
    if (!alive) {
        if (g_gameFlags == 1)
            GameSetState(4);
    } else if (g_gameFlags == 1)
        g_missionTime += g_unk7162420;
    switch (g_gameFlags) {
    case 0x4000:
        wait = 900;
        if (g_unk7162424 >= wait)
            SelectDefault();
        break;
    case 1:
        ChunkUpdate(ms);
        break;
    case 4:
        wait = 300;
        if (g_unk7162424 >= wait) {
            if (HsCheck())
                GameSetState(0x10);
            else
                GameSetState(0x100);
        }
        break;
    case 0x80000:
        wait = 900;
        if (g_unk7162424 >= wait)
            SelectStart();
        break;
    case 0x10:
        HsUpdate(g_unk7162420);
        break;
    }
    return 0;
}

/* Enters a game state (g_gameFlags) and restarts its frame counter. */
// FUNCTION: ABH 0x423a00
void GameSetState(unsigned int state)
{
    int i;
    unsigned int old;

    if (g_gameFlags == state)
        return;
    old = g_gameFlags;
    g_gameFlags = state;
    g_unk7162424 = 0;
    switch (state) {
    case 0x200000:
        SetListenerGain(g_attractVolume);
        break;
    case 0x4000:
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].state == PLAYER_JOINED)
                PlayerSetPlaying(&g_players[i]);
            g_players[i].unk0BC = 0;
        }
        break;
    case 4:
        SoundPlay3D(0x9C, -1, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    case 0x80000:
        LevelDone();
        if (g_levelsDone == 0x1F) {
            SelectStart();
            break;
        }
        SoundPlay3D(0x55, 11, 0, 1.0f, 1.0f, g_listenerPos);
        TexReload("rubg.tga", 0x381);
        break;
    case 0x100:
        GameStop();
        Unk496840(2);
        break;
    }
}

// FUNCTION: ABH 0x423c30
void ParseCommandLine(char *cmdline)
{
    g_optFullscreen = 1;
    g_optLog = 0;
    g_optMessages = 0;
    g_optNoAvi = 0;
    g_optNoOverload = 0;
    if (strstr(cmdline, "-noavi"))
        g_optNoAvi = 1;
    if (strstr(cmdline, "-nooverload"))
        g_optNoOverload = 1;
    if (strstr(cmdline, "-log"))
        g_optLog = 1;
    if (strstr(cmdline, "-win")) {
        g_optFullscreen = 0;
        g_optMessages = 1;
    }
    if (strstr(cmdline, "-message"))
        g_optMessages = 1;
    if (strstr(cmdline, "-full"))
        g_optFullscreen = 1;
    ModResParse(cmdline);   /* mod: -ires <height> */
}

// FUNCTION: ABH 0x423da0
int LogEnabled(void)
{
    return g_optLog;
}

/* "VERSION 1.0.2"; the other two forms are for test builds. */
#define VERSION_TEST  0
#define VERSION_ALPHA 0

// FUNCTION: ABH 0x423dd0
void GlobalPowerup(void)
{
    int i;

    g_debugFlags = 0;
    g_unk71633E4 = 0;
    g_settingsReset = 0;
    g_unk7162438 = 0;
    MatIdentity(g_unk7164800);
    g_memPool = 0;
    g_unk71638F4 = 0;
    g_playerMask = 0;
    g_unk71638C4 = -1;
    g_unk71633B4 = 0;
    if (VERSION_TEST) {
        if (VERSION_ALPHA)
            sprintf(g_version, "VERSION \\ %02d", 2);
        else
            sprintf(g_version, "VERSION ] %02d", 2);
    } else
        sprintf(g_version, "VERSION %d.%d.%d", 1, 0, 2);
    g_seekFrame = 10500.0f;
    g_players[0].id = 0;
    g_players[1].id = 1;
    g_players[2].id = 2;
    g_players[3].id = 3;
    g_players[0].control = &g_input[0];
    g_players[1].control = &g_input[1];
    g_players[2].control = &g_input[2];
    g_players[3].control = &g_input[3];
    g_unk7163920 = 0;
    g_modelTable = NULL;
    g_skinTab = NULL;
    g_volumeShow = 0;
    g_pickupSound = 0;
    g_unk716393C = 0;
    g_unk7163934 = 0;
    g_unk7163938 = 0;
    g_unk7163940 = 0;
    for (i = 0; i < 10; i++)
        g_radarHeading[i] = 0;
}

/* Clears the per-game debug, pause, vision and radar state. */
// FUNCTION: ABH 0x424000
void GameReset(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        g_unk71633F0[i] = 0;
        g_unk7163420[i] = 0;
    }
    g_freeCam = 0;
    g_unk71633EC = 0;
    g_unk7163450 = 0;
    g_animFrame = 0;
    g_unk716345C = NULL;
    g_lightSel = NULL;
    g_unk7163574 = 0;
    g_unk7163828 = 0;
    g_paused = 0;
    g_unk7163584 = 0;
    g_unk716357C = 0;
    g_visionTex = 0;
    g_visionPrev = 0;
    g_vision = 0;
    g_visionFlicker = 0;
    g_blinkFlags = 0;
    g_unk71638C4 = -1;
    g_unk71638E4 = 0;
    g_unk71638D8 = 0;
    g_unk71638DC = NULL;
    g_unk71638E0 = 0;
    g_gunsFiring = 0;
    g_gunFireTime = g_blinkFlags;
    g_gunCount = 0;
    g_gunLast = 0;
    g_gunPrev = 0;
    for (i = 0; i < 10; i++)
        g_radarHeading[i] = 0;
}

/* Starts a game: for the attract demo both players play a level picked
   from g_unk71638F4, else the level select comes up. */
// FUNCTION: ABH 0x4241f0
void GameStart(int demo)
{
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        if (PlayerMaskIsSet(i))
            g_playerPresent[i] = 1;
        else
            g_playerPresent[i] = 0;
    }
    if (demo) {
        g_playerPresent[0] = 1;
        g_playerPresent[1] = 1;
    }
    g_levelsDone = 0;
    GameSetState(2);
    CheatEntry();
    GameReset();
    PlayersStart();
    if (demo) {
        g_players[0].demo = 1;
        g_players[1].demo = 1;
    }
    Unk48F5A0();
    ActorReset();
    if (demo) {
        PlayerSetPlaying(&g_players[0]);
        PlayerSetPlaying(&g_players[1]);
        switch (g_unk71638F4 % 4) {
        case 1:
            LevelStart(1);
            break;
        case 2:
            LevelStart(2);
            break;
        case 3:
            LevelStart(4);
            break;
        case 4:
            LevelStart(8);
            break;
        case 5:
            LevelStart(0x10);
            break;
        default:
            LevelStart(8);
            break;
        }
    } else {
        SetListenerGain(g_gameVolume);
        SelectStart();
    }
}

/* Starts a level (1, 2, 4, 8 or 0x10): counts the start, or loads the
   recorded demo input, and resets every subsystem for it. */
// FUNCTION: ABH 0x4243f0
void LevelStart(unsigned int level)
{
    int i;

    PoolResetHeap();
    PoolResetWave();
    SoundStopAll();
    g_gameMode = level;
    g_bossDead = 0;
    g_missionTime = 0;
    g_unk71638F0 = 0;
    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].state == PLAYER_PLAYING)
            PlayerResetStats(&g_players[i]);
    }
    if (!g_unk7163904) {
        switch (level) {
        case 1:
            SettingAdd(SET_LEVEL_1_START, 1);
            break;
        case 2:
            SettingAdd(SET_LEVEL_2_START, 1);
            break;
        case 4:
            SettingAdd(SET_LEVEL_3_START, 1);
            break;
        case 8:
            SettingAdd(SET_LEVEL_4_START, 1);
            break;
        }
    } else
        ZioLoad(level);
    EffectsReset();
    CamGameStart(level);
    ScriptGameStart(level);
    SpawnGameStart(level);
    ModelsReload(level);
    SkinLevelStart(level);
    HierBindAll(level);
    LightLevelStart(level);
    ChunkGameStart(level);
    SoundFlushAll();
    GameSetState(1);
    Flash(0, 4);
}

/* Frees everything the level loaded. */
// FUNCTION: ABH 0x424600
void LevelFree(void)
{
    ActorRemoveAll();
    ActorPurge();
    ChunkReleaseAll();
    SkinUnk471740();
    ModelsFree();
    EffectsClear();
    PoolResetHeap();
    PoolResetWave();
    _heapmin();
}

/* A level was won: frees it, adds the players' stats and counts the
   finish and the times (seconds) in the audits. */
// FUNCTION: ABH 0x424670
void LevelDone(void)
{
    int secs;
    int bossSecs;
    int i;
    PLAYER *p;

    g_levelsDone |= g_gameMode;
    LevelFree();
    bossSecs = g_missionTime - g_bossCamTime;
    bossSecs = bossSecs / 60;
    secs = g_missionTime / 60;
    for (i = 0; i < g_numPlayers; i++) {
        p = &g_players[i];
        if (p->state == PLAYER_PLAYING) {
            StatsAdd(p->stats, p->statsTotal);
            p->levels |= g_gameMode;
            p->missionTime += g_missionTime;
        }
    }
    switch (g_gameMode) {
    case 1:
        SettingAdd(SET_LEVEL_1_FINISH, 1);
        SettingAdd(SET_LEVEL_1_BOSS_FINISH, 1);
        SettingAdd(SET_LEVEL_1_TIME, secs);
        SettingAdd(SET_LEVEL_1_BOSS_TIME, bossSecs);
        break;
    case 2:
        SettingAdd(SET_LEVEL_2_FINISH, 1);
        SettingAdd(SET_LEVEL_2_BOSS_FINISH, 1);
        SettingAdd(SET_LEVEL_2_TIME, secs);
        SettingAdd(SET_LEVEL_2_BOSS_TIME, bossSecs);
        break;
    case 4:
        SettingAdd(SET_LEVEL_3_FINISH, 1);
        SettingAdd(SET_LEVEL_3_BOSS_FINISH, 1);
        SettingAdd(SET_LEVEL_3_TIME, secs);
        SettingAdd(SET_LEVEL_3_BOSS_TIME, bossSecs);
        break;
    case 8:
        SettingAdd(SET_LEVEL_4_FINISH, 1);
        SettingAdd(SET_LEVEL_4_BOSS_FINISH, 1);
        SettingAdd(SET_LEVEL_4_TIME, secs);
        SettingAdd(SET_LEVEL_4_BOSS_TIME, bossSecs);
        break;
    }
}

/* Ends the game (or the demo): every player goes idle. */
// FUNCTION: ABH 0x424920
void GameStop(void)
{
    int i;
    PLAYER *p;

    Unk481840();
    g_unk7163904 = 0;
    for (i = 0; i < g_numPlayers; i++) {
        p = &g_players[i];
        PlayerSetIdle(p);
        p->demo = 0;
    }
    SoundStopAll();
    LevelFree();
}

/* Debug panel: steps through the queen's animation ranges (page keys
   pick one). */
// FUNCTION: ABH 0x4249d0
void QueenAnimDebug(void)
{
    QANIM *a;

    if (g_unk7163450 < 0)
        g_unk7163450 = 12;
    if (g_unk7163450 >= sizeof(g_queenAnimsDbg) / sizeof(g_queenAnimsDbg[0]))
        g_unk7163450 = 0;
    a = &g_queenAnimsDbg[g_unk7163450];
    DebugTitle("ANIMATION");
    sprintf(g_tmpStr, "%d %s", g_unk7163450, a->name);
    DebugLine(g_tmpStr);
    sprintf(g_tmpStr, "%.0f %.0f %.0f", a->start, a->hit, a->end);
    DebugLine(g_tmpStr);
    sprintf(g_tmpStr, "%.0f", g_animFrame);
    DebugLine(g_tmpStr);
    if (g_paused)
        return;
    g_animFrame += g_unk7162420 * 1.0f;
    if (g_animFrame < a->start)
        g_animFrame = a->start;
    if (g_animFrame > a->end)
        g_animFrame = a->start;
}

/* Loads every creature animation file; the frame strides are rounded up
   to a multiple of four. */
// FUNCTION: ABH 0x424b90
void AnimLoadAll(void)
{
    char *buf;
    ANIM_FILE *f;
    int pad;
    unsigned int i;

    for (i = 0; i < sizeof(g_animFiles) / sizeof(g_animFiles[0]); i++) {
        f = &g_animFiles[i];
        if (fload_alloc(f->name, (void **)&buf) > 0) {
            f->data = buf;
            pad = f->stride % 4;
            if (pad) {
                pad = 4 - pad;
                f->stride += pad;
            }
        }
    }
}

// FUNCTION: ABH 0x424c60
void BodySetAnim(BODY *body, int anim)
{
    ANIM_FILE *f;

    f = &g_animFiles[anim];
    body->animData = f->data;
    body->animStride = f->stride;
    body->animFlags = f->flags;
}

/* Unpacks a rotation stored as three shorts (x, y, z of a unit
   quaternion, scaled by 32767); w is rebuilt. */
// FUNCTION: ABH 0x424ce0
void QuatUnpack(short *s, float *q)
{
    q[0] = s[0];
    q[1] = s[1];
    q[2] = s[2];
    q[0] = q[0] * 3.0518509e-05f;
    q[1] = q[1] * 3.0518509e-05f;
    q[2] = q[2] * 3.0518509e-05f;
    q[3] = 1.0f - (q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
    if (q[3] > 0.0f)
        q[3] = FSqrt(q[3]);
    else
        q[3] = 0;
}

/* The bone rotations and root position of one frame of the animation. */
// FUNCTION: ABH 0x424e20
void BodyAnimPose(BODY *body, float quats[][4], float *pos, float frame)
{
    short (*rot)[3];
    float *rec;
    short *s;
    float *q;
    int n;
    int i;

    n = (int)floor(frame);
    rec = (float *)(body->animData + n * body->animStride);
    rot = (short (*)[3])(rec + 3);
    pos[0] = rec[0];
    pos[1] = rec[1];
    pos[2] = rec[2];
    for (i = 0; i < body->meshes[0]->bones; i++) {
        s = rot[i];
        q = quats[i];
        QuatUnpack(s, q);
    }
}

/* Spherical interpolation between two packed rotations. */
// FUNCTION: ABH 0x424f40
void QuatSlerpPacked(short *a, short *b, float *out, float t)
{
    float omega;
    float cosom;
    float sinom;
    float scale0;
    float scale1;
    float qa[4];
    float qb[4];

    QuatUnpack(a, qa);
    QuatUnpack(b, qb);
    cosom = qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3];
    if (cosom < 0.0f) {
        cosom = -cosom;
        scale1 = -1.0f;
    } else
        scale1 = 1.0f;
    if (1.0 - cosom > 0.000001) {
        omega = FastInvCos(cosom);
        sinom = FastSin0(omega);
        scale0 = FastSin0((1.0 - t) * omega) / sinom;
        scale1 = FastSin0(t * omega) / sinom * scale1;
    } else {
        scale0 = 1.0 - t;
        scale1 = scale1 * t;
    }
    out[0] = scale0 * qa[0] + scale1 * qb[0];
    out[1] = scale0 * qa[1] + scale1 * qb[1];
    out[2] = scale0 * qa[2] + scale1 * qb[2];
    out[3] = scale0 * qa[3] + scale1 * qb[3];
}

/* Nonzero when q is not of unit length. */
// FUNCTION: ABH 0x425100
int QuatBad(float *q)
{
    float d;

    d = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
    if (d > 1.01f || d < 0.99f)
        return 1;
    return 0;
}

/* Steps the animation player: blends into the next animation, or
   interpolates the bone rotations and root motion between the two frames
   around anim.frame. The bone translations are the bind pose's. */
// FUNCTION: ABH 0x4251b0
void BodyAnimate(BODY *body)
{
    int i;
    short (*rot0)[3];
    short (*rot1)[3];
    float *p0;
    float *p1;
    int f0;
    int f1;
    float t;
    AI_ANIM *anim;
    MESH *mesh;

    if (body->animFlags == 1) {
        BodyAnimateRaw(body);
        return;
    }
    anim = &body->ai.anim;
    mesh = body->meshes[0];
    if (anim->blending) {
        for (i = 0; i < mesh->bones; i++) {
            QuatSlerp(anim->fromQuats[i], anim->toQuats[i], anim->quats[i], anim->blend);
            if (QuatBad(anim->quats[i]))
                DebugPrintf("QUAT");
            anim->bonePos[i].x = ((BONE *)body->boneData)[i].pos.x;
            anim->bonePos[i].y = ((BONE *)body->boneData)[i].pos.y;
            anim->bonePos[i].z = ((BONE *)body->boneData)[i].pos.z;
        }
        if (!g_paused)
            anim->blend += g_unk7162420 * anim->blendSpeed;
        if (anim->blend >= 1.0f) {
            anim->blending = 0;
            anim->blend = 1.0f;
        }
        p0 = (float *)anim->fromPos;
        p1 = (float *)anim->toPos;
        t = anim->blend;
        anim->pos.x = (1.0f - t) * p0[0] + t * p1[0];
        anim->pos.y = (1.0f - t) * p0[1] + t * p1[1];
        anim->pos.z = (1.0f - t) * p0[2] + t * p1[2];
    } else {
        f0 = (int)floor(anim->frame);
        f1 = (int)ceil(anim->frame);
        t = fmod(anim->frame, 1.0);
        p0 = (float *)(body->animData + f0 * body->animStride);
        rot0 = (short (*)[3])(p0 + 3);
        p1 = (float *)(body->animData + f1 * body->animStride);
        rot1 = (short (*)[3])(p1 + 3);
        for (i = 0; i < mesh->bones; i++) {
            QuatSlerpPacked(rot0[i], rot1[i], anim->quats[i], t);
            if (QuatBad(anim->quats[i]))
                DebugPrintf("QUAT");
            anim->bonePos[i].x = ((BONE *)body->boneData)[i].pos.x;
            anim->bonePos[i].y = ((BONE *)body->boneData)[i].pos.y;
            anim->bonePos[i].z = ((BONE *)body->boneData)[i].pos.z;
        }
        anim->pos.x = (1.0f - t) * p0[0] + t * p1[0];
        anim->pos.y = (1.0f - t) * p0[1] + t * p1[1];
        anim->pos.z = (1.0f - t) * p0[2] + t * p1[2];
        if (anim->rootHeight)
            anim->pos.y *= ((BONE *)body->boneData)->pos.y;
    }
}

/* Animates the body and builds its bone matrices in the skeleton. */
// FUNCTION: ABH 0x4256d0
void BodyPose(BODY *body)
{
    int i;
    BONE *bone;
    float *m;
    float rot[16];
    VEC3 pos;
    float local[16];
    float *parent;

    BodyAnimate(body);
    MatFromEulerPos(body->matrix, &body->actor->ang, &body->actor->pos);
    MatrixFromEuler(rot, &body->actor->ang);
    pos.x = body->ai.anim.pos.x * body->actor->scale[0];
    pos.y = body->ai.anim.pos.y * body->actor->scale[1];
    pos.z = body->ai.anim.pos.z * body->actor->scale[2];
    MatTransform(&pos, rot, &pos);
    pos.x += body->actor->pos.x;
    pos.y += body->actor->pos.y;
    pos.z += body->actor->pos.z;
    for (i = 0; i < body->meshes[0]->bones; i++) {
        bone = (BONE *)(body->boneData + i * 0x60);
        m = body->skel->bones[i];
        if (bone->parent < 0) {
            MatFromAnglesPosScale(body->rootMatrix, &body->actor->ang, &pos, body->actor->scale);
            parent = body->rootMatrix;
        } else
            parent = body->skel->bones[bone->parent];
        MatFromQuatPos(local, body->ai.anim.quats[i], &body->ai.anim.bonePos[i]);
        MatMul(parent, local, m);
    }
}

/* BodyAnimPose for uncompressed animations (the power loader): a float
   rotation and translation per bone. */
// FUNCTION: ABH 0x425940
void BodyAnimPoseRaw(BODY *body, float quats[][4], VEC3 *pos, float frame)
{
    float *q;
    float *p;
    int n;
    int i;

    n = (int)floor(frame);
    q = (float *)(body->animData + n * body->animStride);
    p = q + 4;
    for (i = 0; i < body->meshes[0]->bones; i++) {
        quats[i][0] = q[0];
        quats[i][1] = q[1];
        quats[i][2] = q[2];
        quats[i][3] = q[3];
        pos[i].x = p[0];
        pos[i].y = p[1];
        pos[i].z = p[2];
        q = p + 3;
        p = q + 4;
    }
}

/* BodyAnimate for uncompressed animations: no root motion. */
// FUNCTION: ABH 0x425ac0
void BodyAnimateRaw(BODY *body)
{
    int i;
    float *q;
    float *p;
    int n;
    AI_ANIM *anim;
    MESH *mesh;

    anim = &body->ai.anim;
    mesh = body->meshes[0];
    n = (int)floor(anim->frame);
    q = (float *)(body->animData + n * body->animStride);
    p = q + 4;
    if (anim->blending) {
        anim->pos.x = 0;
        anim->pos.y = 0;
        anim->pos.z = 0;
        for (i = 0; i < mesh->bones; i++) {
            QuatSlerp(anim->fromQuats[i], anim->toQuats[i], anim->quats[i], anim->blend);
            anim->bonePos[i].x = anim->fromPos[i].x * (1.0f - anim->blend) + anim->toPos[i].x * anim->blend;
            anim->bonePos[i].y = anim->fromPos[i].y * (1.0f - anim->blend) + anim->toPos[i].y * anim->blend;
            anim->bonePos[i].z = anim->fromPos[i].z * (1.0f - anim->blend) + anim->toPos[i].z * anim->blend;
        }
        anim->blend += g_unk7162420 * anim->blendSpeed;
        if (anim->blend >= 1.0f) {
            anim->blending = 0;
            anim->blend = 1.0f;
        }
    } else {
        anim->pos.x = 0;
        anim->pos.y = 0;
        anim->pos.z = 0;
        BodyAnimPoseRaw(body, anim->quats, anim->bonePos, anim->frame);
    }
}

/* ---- attract mode ---------------------------------------------------- */

/* One step of the attract loop: what to draw each frame, what to do on
 * entering it and when it is over. */
typedef struct ATTRACT {
    int type;                       /* -1 ends the table */
    void (*draw)(void);
    void (*start)(void);
    int (*done)(void);
} ATTRACT;

// GLOBAL: ABH 0xa0573c
int g_logoNext;

// GLOBAL: ABH 0x71638f8
unsigned int g_attractTime;

// GLOBAL: ABH 0x71638fc
int g_attractStep;

// GLOBAL: ABH 0x7163900
void (*g_attractDraw)(void);

// GLOBAL: ABH 0x71622e0
char g_creditPrompt[64];

// GLOBAL: ABH 0x71623a0
char g_creditText[64];

/* Loads the next of the three publisher logos, in turn. */
// FUNCTION: ABH 0x425db0
void AttractLogoStart(void)
{
    switch (g_logoNext % 3) {
    case 1:
        TexReload("playmechanix.tga", 0x381);
        break;
    case 2:
        TexReload("fox.tga", 0x381);
        break;
    default:
        TexReload("globalvr.tga", 0x381);
        break;
    }
    g_logoNext++;
}

/* Draws the logo loaded by AttractLogoStart full screen. */
// FUNCTION: ABH 0x425e60
void AttractLogoDraw(void)
{
    IMAGE *img;

    img = &g_statsBack;
    DrawImage(0x381, -img->ox, -img->oy, img->u0, img->v0,
              -img->ox + img->w, -img->oy + img->h, img->u1, img->v1);
}

// FUNCTION: ABH 0x425f20
void AttractNoStart(void)
{
}

// FUNCTION: ABH 0x425f50
void AttractBlankDraw(void)
{
    SpriteDraw(0, 0, 0);
}

// FUNCTION: ABH 0x425fa0
void AttractMovie0Start(void)
{
    SoundStopAll();
    AviSelect(0);
    SoundPlay3D(0x4F, 11, 0, 1.0f, 1.0f, g_listenerPos);
}

// FUNCTION: ABH 0x426030
void AttractMovie1Start(void)
{
    SoundStopAll();
    AviSelect(1);
    SoundPlay3D(0x56, 11, 0, 1.0f, 1.0f, g_listenerPos);
}

/* The movie, letterboxed. */
// FUNCTION: ABH 0x4260d0
void AttractMovieDraw(void)
{
    AviAdvance();
    DrawRect(0, 0, 800.0f, 75.0f, 0xFF000000);
    AviDraw(0);
    DrawRect(0, 525.0f, 800.0f, 600.0f, 0xFF000000);
}

// FUNCTION: ABH 0x426160
int AttractTimeout(void)
{
    if (g_attractTime > 300)
        return 1;
    return 0;
}

/* Not used. */
// FUNCTION: ABH 0x4261b0
int AttractShortTimeout(void)
{
    if (g_attractTime > 20)
        return 1;
    return 0;
}

/* One of the 25 high score backdrops, at random. */
// FUNCTION: ABH 0x4261f0
void AttractScoresStart(void)
{
    sprintf(g_tmpStr, "HSTD%02d.TGA", Unk4977F0(25));
    TexReload(g_tmpStr, 0x381);
}

// FUNCTION: ABH 0x426260
int AttractScoresDone(void)
{
    if (g_attractTime > 600) {
        HsNextPage();
        return 1;
    }
    return 0;
}

// FUNCTION: ABH 0x4262c0
int AttractMovieDone(void)
{
    if (AviLoops()) {
        SoundStopAll();
        return 1;
    }
    return 0;
}

/* End of the loop: play the demo. */
// FUNCTION: ABH 0x426320
void AttractDemo(void)
{
    Unk496840(0x40);
    g_unk7163904 = 1;
    GameStart(1);
}

/* End of the demo: every player back to idle. */
// FUNCTION: ABH 0x426380
void DemoStop(void)
{
    int i;

    SoundStopAll();
    for (i = 0; i < g_numPlayers; i++)
        PlayerSetIdle(&g_players[i]);
}

// GLOBAL: ABH 0x521968
ATTRACT g_attract[] = {
    { 0, AttractBlankDraw, AttractNoStart, AttractTimeout },
    { 3, HsDrawPage, AttractScoresStart, AttractScoresDone },
    { 4, AttractLogoDraw, AttractLogoStart, AttractTimeout },
    { 1, AttractMovieDraw, AttractMovie1Start, AttractMovieDone },
    { 2, AttractBlankDraw, AttractNoStart, AttractTimeout },
    { 1, AttractMovieDraw, AttractMovie0Start, AttractMovieDone },
    { -1 },
};

/* Entering attract mode (MODE_02). Attract sounds are on, off or on every
 * other loop. */
// FUNCTION: ABH 0x426400
void AttractStart(void)
{
    int mode;
    ATTRACT *a;

    ActorReset();
    g_unk71638F4++;
    g_attractStep = 0;
    g_attractTime = 0;
    g_attractDraw = g_attract[g_attractStep].draw;
    a = &g_attract[g_attractStep];
    if (a->start)
        a->start();
    SetMasterGain(g_attractPercent);
    mode = SettingGet(SET_PLAY_ATTRACT_SOUNDS);
    if (mode == 0) {
        g_unk7163814 = 0;
    } else if (mode == 1) {
        g_unk7163814 = 1;
    } else if (mode == 2) {
        if (g_unk71638F4 % 2)
            g_unk7163814 = 1;
        else
            g_unk7163814 = 0;
    }
}

/* A player has joined: leave attract mode. */
// FUNCTION: ABH 0x426540
void AttractCheckStart(void)
{
    if (g_playerMask)
        Unk496840(4);
}

// FUNCTION: ABH 0x426590
int AttractDraw(int dt)
{
    g_attractDraw();
    return 0;
}

// FUNCTION: ABH 0x4265e0
int AttractUpdate(int dt)
{
    ATTRACT *a;

    a = &g_attract[g_attractStep];
    g_attractTime++;
    if (a->done()) {
        g_attractTime = 0;
        g_attractStep++;
        a = &g_attract[g_attractStep];
        if (a->type < 0)
            AttractDemo();
        else
            g_attractDraw = a->draw;
        if (a->start)
            a->start();
    }
    AttractCheckStart();
    return 0;
}

/* ---- props ----------------------------------------------------------- */

/* Shot: three hits blow it up. */
// FUNCTION: ABH 0x4266e0
int PropTouchExplode(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 3;
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->health <= 0.0f)
        return 0;
    a->health = a->health - 0.34f;
    if (a->health > 0.0f)
        return 0;
    a->state = 4;
    switch (a->type) {
    case 0x20001:
        BlastAdd(&((HIT *)hit)->pos, 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        break;
    case 0x20002:
        BlastAdd(&((HIT *)hit)->pos, 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        break;
    case 0x20006:
        BlastAdd(&((HIT *)hit)->pos, 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        break;
    }
    ActorRemove(a);
    return 0;
}

/* Blast test: dead if inside the radius. Not used. */
// FUNCTION: ABH 0x426990
int PropHitKill(ACTOR *a, VEC3 *p, float radius)
{
    ACTOR_INST *inst;
    float dist;

    if (a->health <= 0.0f)
        return 0;
    inst = &a->inst;
    if ((dist = VecDist(&a->pos, p)) < radius)
        a->health = 0;
    return 0;
}

/* ---- credits --------------------------------------------------------- */

/* Power-up: credits left in the per-slot counters move to the unspent
 * total. */
// FUNCTION: ABH 0x426a30
void CabPowerup(void)
{
    int i;
    int n;

    for (i = 0; i < 4; i++) {
        n = SettingGet(i + SET_EEPROM_CREDITS_1);
        if (n) {
            SettingSet(i + SET_EEPROM_CREDITS_1, 0);
            SettingAdd(SET_UNSPENT_CREDITS, n);
        }
    }
}

// FUNCTION: ABH 0x426ad0
int CreditsTotal(void)
{
    int n;

    n = SettingGet(SET_EEPROM_CREDITS_1);
    n += SettingGet(SET_EEPROM_CREDITS_2);
    n += SettingGet(SET_EEPROM_CREDITS_3);
    n += SettingGet(SET_EEPROM_CREDITS_4);
    return n;
}

/* Enough credits to start, or continue, player i. */
// FUNCTION: ABH 0x426b60
int PlayerCanStart(int i)
{
    int n;
    PLAYER *p;

    p = &g_players[i];
    if (g_gameFlags & 0x10C00)
        return 0;
    if (SettingGet(SET_FREE_PLAY))
        return 1;
    n = CreditsTotal();
    if (p->state == PLAYER_CONTINUE && n >= SettingGet(SET_CREDITS_TO_CONTINUE))
        return 1;
    if (n >= SettingGet(SET_CREDITS_TO_START))
        return 1;
    return 0;
}

/* Takes the price of count starts from player i's slot first, then from the
 * others. */
// FUNCTION: ABH 0x426c30
void CreditsSpend(int i, int count)
{
    int need;
    int have;
    int n;
    int j;
    PLAYER *p;

    p = &g_players[i];
    if (SettingGet(SET_FREE_PLAY))
        return;
    if (p->state == PLAYER_CONTINUE)
        need = SettingGet(SET_CREDITS_TO_CONTINUE);
    else
        need = SettingGet(SET_CREDITS_TO_START);
    need = need * count;
    have = SettingGet(i + SET_EEPROM_CREDITS_1);
    if (have >= need) {
        SettingAdd(i + SET_EEPROM_CREDITS_1, -need);
        return;
    }
    SettingAdd(i + SET_EEPROM_CREDITS_1, -have);
    need = need - have;
    j = 0;
    while (need > 0 && j < 4) {
        n = SettingGet(j + SET_EEPROM_CREDITS_1);
        if (n > 0) {
            if (n >= need) {
                SettingAdd(j + SET_EEPROM_CREDITS_1, -need);
                need = 0;
            } else {
                SettingAdd(j + SET_EEPROM_CREDITS_1, -n);
                need = need - n;
            }
        }
        j++;
    }
}

// FUNCTION: ABH 0x426dd0
char *CreditPrompt(int player)
{
    if (PlayerCanStart(player)) {
        sprintf(g_creditPrompt, "PRESS START");
    } else {
        switch (SettingGet(SET_INSERT_COIN_MESSAGE)) {
        case 3:
            sprintf(g_creditPrompt, "INSERT CARD");
            break;
        case 2:
            sprintf(g_creditPrompt, "INSERT KEY");
            break;
        case 1:
            sprintf(g_creditPrompt, "SWIPE CARD");
            break;
        default:
            sprintf(g_creditPrompt, "INSERT COINS");
            break;
        }
    }
    return g_creditPrompt;
}

// FUNCTION: ABH 0x426ed0
char *CreditText(int player)
{
    int credits;
    int cost;
    PLAYER *p;

    p = &g_players[player];
    if (p->state == PLAYER_CONTINUE)
        cost = SettingGet(SET_CREDITS_TO_CONTINUE);
    else
        cost = SettingGet(SET_CREDITS_TO_START);
    if (SettingGet(SET_FREE_PLAY)) {
        sprintf(g_creditText, "FREE PLAY");
    } else {
        credits = CreditsTotal();
        if (cost > 1)
            sprintf(g_creditText, "CREDITS: %d / %d", credits, cost);
        else
            sprintf(g_creditText, "CREDITS: %d", credits);
    }
    return g_creditText;
}

/* Start button of player i: skips the boss introduction or the stats page,
 * then joins if paid for. */
// FUNCTION: ABH 0x426fd0
int PlayerStartButton(int i)
{
    PLAYER *p;

    p = &g_players[i];
    if (!p->demo && p->state == PLAYER_PLAYING) {
        if (g_gameFlags == 0x20000)
            BossCamSkip(p);
        if (g_gameFlags == 0x80000)
            HudStatsSkip(p);
    }
    if (!PlayerCanStart(p->id)) {
        if (PlayersStartContinue()) {
            SoundPlay3D(0xB, 0, 0, 1.0f, 1.0f, g_listenerPos);
        } else if (g_unk71633B4 < 5) {
            g_unk71633B4++;
            SoundPlay3D(0x15, 0, 0, 1.0f, 1.0f, g_listenerPos);
        }
        return 0;
    }
    if (PlayerCanAct(i) && g_gameFlags != 4) {
        g_unk71633B4 = 0;
        SoundPlay3D(0xC, 0, 0, 1.0f, 1.0f, g_listenerPos);
        g_playerMask |= 1 << i;
        AudPlayerStart(i);
        CreditsSpend(i, 1);
    }
    return 0;
}

/* count coins in slot i. */
// FUNCTION: ABH 0x4271e0
void CoinInsert(int i, int count)
{
    int n;

    if (g_gameFlags & 0x10800) {
        g_input[0].buttons |= 0x1000000 << i;
        return;
    }
    SettingAdd(SET_EEPROM_COINMETER_1, count);
    SoundPlay3D((int)RandRange(104.0f, 107.0f), 0, 0, 1.0f, 1.0f, g_listenerPos);
    n = SettingGet(i + SET_COIN_SLOT_1_UNITS);
    n = n * count;
    SettingAdd(i + SET_EEPROM_CREDITS_1, n);
    SettingAdd(i + SET_COIN_1, count);
    SettingAdd(SET_LIFETIME_COIN_COUNT, count);
    SettingAdd(SET_PAID_CREDITS, n);
    PlayersStartContinue();
}

/* Cabinet buttons: volume up/down, the two start buttons and the service
 * menu. */
// FUNCTION: ABH 0x427330
void CabButtons(void)
{
    INPUT_STATE *in;

    in = g_input;
    if (g_gameFlags != 0x800) {
        if ((in->pressed[0] & 0x400000) || (in->held[0] & 0x400000))
            VolumeAdjust(0.005f);
        if ((in->pressed[0] & 0x800000) || (in->held[0] & 0x800000))
            VolumeAdjust(-0.005f);
        if (in->pressed[0] & 0x10000)
            PlayerStartButton(0);
        if (in->pressed[0] & 0x20000)
            PlayerStartButton(1);
    }
    if ((in->pressed[0] & 0x100000) && !(g_gameFlags & 0x10800))
        Unk496840(0x20);
}
