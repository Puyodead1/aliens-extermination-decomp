/*
 * warrior.c - the alien warrior (and its armoured variant, type 0x10000 vs
 * the rest): leaps, hit reactions by body zone, gibbing into pieces, and the
 * AI state machine warrior_ai.
 *
 * Original object boundaries: functions 0x41F9F0..0x42310F, constants
 * 0x51181C..0x511917, data 0x51E230..0x5206C3.
 */
#include "abh.h"
#include <stdlib.h>

/* Animation ranges of the warrior model. Looked up by WarriorAnimFind. */
// GLOBAL: ABH 0x51e230
QANIM g_warriorAnims[114] = {
    { "001_WALK", 0, 0, 86.0f },
    { "003_RUN", 87.0f, 87.0f, 136.0f },
    { "004_RUN4", 137.0f, 137.0f, 176.0f },
    { "005_IDLE_STAND", 177.0f, 177.0f, 290.0f },
    { "006_CRAWL_FLOOR", 291.0f, 291.0f, 370.0f },
    { "007_CRAWL_CEILING", 371.0f, 371.0f, 450.0f },
    { "008_STRAFE", 451.0f, 451.0f, 519.0f },
    { "009_CRAWL_POSE", 520.0f, 520.0f, 580.0f },
    { "011_WALK_CREEP", 581.0f, 581.0f, 760.0f },
    { "014_SCRATCH", 761.0f, 820.0f, 873.0f },
    { "015_TAIL_SWIPE", 874.0f, 920.0f, 969.0f },
    { "021_AA_STAB", 970.0f, 1006.0f, 1055.0f },
    { "022_CLAW_LR_HORIZ", 1056.0f, 1091.0f, 1141.0f },
    { "023_CLAW_LR_DOWN", 1142.0f, 1226.0f, 1315.0f },
    { "024_CLAW_LR_UP", 1316.0f, 1361.0f, 1462.0f },
    { "025_STAB_LR", 1463.0f, 1493.0f, 1527.0f },
    { "026_TAIL_WHIP_MIDDLE", 1528.0f, 1554.0f, 1612.0f },
    { "027_TAIL_STAB_LR", 1613.0f, 1648.0f, 1685.0f },
    { "028_TAIL_STAB_MIDDLE", 1686.0f, 1718.0f, 1780.0f },
    { "029_BITE_LR", 1781.0f, 1866.0f, 1945.0f },
    { "030_BITE_LUNGE", 1946.0f, 2004.0f, 2065.0f },
    { "032_FLOOR_CLAW", 2066.0f, 2110.0f, 2171.0f },
    { "033_FLOOR_TAIL_WHIP", 2172.0f, 2213.0f, 2241.0f },
    { "034_FLOOR_BITE", 2242.0f, 2309.0f, 2393.0f },
    { "039_HIT_CHEST", 2394.0f, 2394.0f, 2466.0f },
    { "040_DIE_HEAD", 2467.0f, 2467.0f, 2617.0f },
    { "044_DIE_BURN", 2618.0f, 2618.0f, 2798.0f },
    { "047_HIT_ACID", 2799.0f, 2799.0f, 2961.0f },
    { "048_HIT_HEAD_MIDDLE", 2962.0f, 2962.0f, 3016.0f },
    { "049_HIT_HEAD_LR", 3017.0f, 3017.0f, 3085.0f },
    { "050_HIT_SHOULDER_LR", 3086.0f, 3086.0f, 3141.0f },
    { "051_HIT_TORSO", 3142.0f, 3142.0f, 3222.0f },
    { "052_HIT_BACK", 3223.0f, 3223.0f, 3295.0f },
    { "054_CRAWLHITTORSOR", 3296.0f, 3296.0f, 3350.0f },
    { "055_CRAWLHITR", 3351.0f, 3351.0f, 3425.0f },
    { "057_CRAWLDIE", 3426.0f, 3426.0f, 3516.0f },
    { "059_CRAWLDIE2", 3517.0f, 3517.0f, 3570.0f },
    { "060_CRAWLLURCHUP", 3571.0f, 3571.0f, 3643.0f },
    { "070_DECAPITATE", 3644.0f, 3644.0f, 3874.0f },
    { "071_HOP_1M", 3875.0f, 3875.0f, 3993.0f },
    { "073_LEAPBIG", 3994.0f, 3994.0f, 4104.0f },
    { "077_IDLESCREECH", 4105.0f, 4105.0f, 4288.0f },
    { "012_DROP_FROM_WALL", 4289.0f, 4289.0f, 4395.0f },
    { "013_BITEATTACK", 4396.0f, 4455.0f, 4521.0f },
    { "016_LUNGEATTACKCLAW", 4522.0f, 4522.0f, 4619.0f },
    { "017_CLOSEUPANGRYBITEATTACK", 4620.0f, 4650.0f, 4733.0f },
    { "035_WALLATTACKCLAW", 4734.0f, 4803.0f, 4858.0f },
    { "037_HITRIGHTSHOULDER", 4859.0f, 4859.0f, 4947.0f },
    { "038_HITLEFTLEG", 4948.0f, 4948.0f, 5016.0f },
    { "045_ELECTROCUTION", 5017.0f, 5017.0f, 5492.0f },
    { "046_AA_BLOCK", 5493.0f, 5493.0f, 5633.0f },
    { "053_FLYBACKHITWALL", 5634.0f, 5634.0f, 5747.0f },
    { "062_BLOWNBACK", 5748.0f, 5748.0f, 5815.0f },
    { "065_DEATHSTILLATTACKING", 5816.0f, 5816.0f, 6164.0f },
    { "066_BLOWNTOPIECES", 6165.0f, 6165.0f, 6417.0f },
    { "069_POINTBLANKSHOTINFACE", 6418.0f, 6418.0f, 6575.0f },
    { "072_DROPFROMCEILING", 6576.0f, 6576.0f, 6642.0f },
    { "074_JUMPOUTOFCLOSET", 6643.0f, 6643.0f, 6686.0f },
    { "075_AGITATEDIDOL", 6687.0f, 6687.0f, 6852.0f },
    { "076_JUMPINGDOWNTORUN", 6853.0f, 6853.0f, 6942.0f },
    { "201_CLIMBUP", 6943.0f, 6943.0f, 7023.0f },
    { "020_WALLTAILWHIP", 7024.0f, 7115.0f, 7174.0f },
    { "036_WALLBITE", 7175.0f, 7232.0f, 7333.0f },
    { "063_SPINFALL", 7334.0f, 7334.0f, 7402.0f },
    { "067_SPINANDSPINDEATH", 7403.0f, 7403.0f, 7486.0f },
    { "002_ARMORALIENWALK", 7487.0f, 7487.0f, 7560.0f },
    { "013A_DROPFROMCEILING", 7561.0f, 7620.0f, 7686.0f },
    { "019_ATTACKFROMCEILINGCLAW", 7687.0f, 7718.0f, 7797.0f },
    { "042_FALLFROMCEILING", 7798.0f, 7798.0f, 7976.0f },
    { "043_FALLFROMWALL", 7977.0f, 7977.0f, 8087.0f },
    { "056_PRONESHOTLEFTLEG", 8088.0f, 8088.0f, 8181.0f },
    { "061_FALLINPLACEDEATH", 8182.0f, 8182.0f, 8343.0f },
    { "064_DEATHFLAILING", 8344.0f, 8344.0f, 8416.0f },
    { "068_FALLBACK", 8417.0f, 8417.0f, 8509.0f },
    { "114_WARRIORDRAGGINGBYONELEG", 8510.0f, 8510.0f, 8608.0f },
    { "117_WARRIORDRAGSFROMBEHINDMARINE", 8609.0f, 8609.0f, 8686.0f },
    { "073A_DROPDOWN", 8687.0f, 8687.0f, 8734.0f },
    { "077A_POPUP", 8735.0f, 8735.0f, 8802.0f },
    { "010_RUNSTOP", 8803.0f, 8803.0f, 8864.0f },
    { "111A_WARRIORMARINEFROMABOVE_A", 8865.0f, 8865.0f, 8939.0f },
    { "111B_WARRIORMARINEFROMABOVE_B", 8940.0f, 8940.0f, 9138.0f },
    { "111C_WARRIORMARINEFROMABOVE_C", 9139.0f, 9139.0f, 9267.0f },
    { "118_JUMPBACK", 9268.0f, 9268.0f, 9368.0f },
    { "111_STICKTOWALL", 9369.0f, 9369.0f, 9417.0f },
    { "008M_STRAFE_LEFT", 9418.0f, 9418.0f, 9486.0f },
    { "011A_STICKTOWALL", 9487.0f, 9487.0f, 9535.0f },
    { "014M_SCRATCHATTACK_RIGHT", 9536.0f, 9536.0f, 9693.0f },
    { "015M_TAILSWIPEATTACK_LEFT", 9694.0f, 9694.0f, 9789.0f },
    { "016M_LUNGEATTACKCLAW_LEFT", 9790.0f, 9790.0f, 9937.0f },
    { "021M_ALIENARMORSTAB_LEFT", 9938.0f, 9938.0f, 10051.0f },
    { "022M_CLAWHORIZONTAL_LEFT", 10052.0f, 10052.0f, 10137.0f },
    { "023M_ANGLEDOWNWARD_LEFT", 10138.0f, 10138.0f, 10311.0f },
    { "024M_ANGLEUPWARD_LEFT", 10312.0f, 10312.0f, 10458.0f },
    { "025M_STAB_LEFT", 10459.0f, 10459.0f, 10523.0f },
    { "027M_TAILSTAB_LEFT", 10524.0f, 10524.0f, 10596.0f },
    { "029M_BITE_LEFT", 10597.0f, 10597.0f, 10761.0f },
    { "032M_PRONECLAW_LEFT", 10762.0f, 10762.0f, 10867.0f },
    { "033M_PRONETAILWHIP_LEFT", 10868.0f, 10868.0f, 10937.0f },
    { "035M_WALLATTACKCLAW_LEFT", 10938.0f, 10938.0f, 11062.0f },
    { "036M_WALLBITE_LEFT", 11063.0f, 11063.0f, 11221.0f },
    { "037M_HITSHOULDER_LEFT", 11222.0f, 11222.0f, 11310.0f },
    { "038M_HITLEG_RIGHT", 11311.0f, 11311.0f, 11379.0f },
    { "041_CRAWLINGHITREACTION", 11380.0f, 11380.0f, 11440.0f },
    { "049M_HITHEAD_LEFT", 11441.0f, 11441.0f, 11509.0f },
    { "050M_HITSHOULDER_LEFT", 11510.0f, 11510.0f, 11565.0f },
    { "054M_PRONEHITSHOULDER_LEFT", 11566.0f, 11566.0f, 11620.0f },
    { "055M_PRONEHITTORSO_LEFT", 11621.0f, 11621.0f, 11695.0f },
    { "056M_PRONEHITLEG_LEFT", 11696.0f, 11696.0f, 11789.0f },
    { "119_QUICKLEFTSCRATCH", 11790.0f, 11819.0f, 11840.0f },
    { "120_QUICKRIGHTSCRATCH", 11841.0f, 11866.0f, 11891.0f },
    { "121_QUICKDOUBLESCRATCH", 11892.0f, 11916.0f, 11943.0f },
    { "202_SPIT", 11944.0f, 11944.0f, 12069.0f },
    { "203_QUICKBITE", 12070.0f, 12130.0f, 12195.0f },
    { "073B_DROPDOWN", 12196.0f, 12196.0f, 12263.0f },
};

/* Hit reactions. MovePick picks an entry by a percentile roll: unk00 is
 * the cumulative chance. */
// GLOBAL: ABH 0x520408
QMOVE g_warHitBody[7] = {
    { 15, 4859.0f, 4917.0f, 0, 0 },
    { 30, 2394.0f, 2436.0f, 0, 0 },
    { 45, 2799.0f, 2931.0f, 0, 0 },
    { 60, 3086.0f, 3111.0f, 0, 0 },
    { 75, 11222.0f, 11280.0f, 0, 0 },
    { 90, 11311.0f, 11349.0f, 0, 0 },
    { 100, 11510.0f, 11535.0f, 0, 0 },
};

// GLOBAL: ABH 0x520498
QMOVE g_warHitHead[3] = {
    { 33, 2962.0f, 2986.0f, 0, 0 },
    { 66, 3017.0f, 3055.0f, 0, 0 },
    { 100, 11441.0f, 11479.0f, 0, 0 },
};

/* Deaths. */
// GLOBAL: ABH 0x5204d8
QMOVE g_warDie[3] = {
    { 33, 8417.0f, 8509.0f, 0, 0 },
    { 66, 5748.0f, 5815.0f, 0, 0 },
    { 100, 7403.0f, 7486.0f, 0, 0 },
};

// GLOBAL: ABH 0x520518
QMOVE g_warDieHead[6] = {
    { 15, 2467.0f, 2617.0f, 0, 0 },
    { 30, 8417.0f, 8509.0f, 0, 0 },
    { 50, 5748.0f, 5815.0f, 0, 0 },
    { 65, 8182.0f, 8343.0f, 0, 0 },
    { 80, 6418.0f, 6575.0f, 0, 0 },
    { 100, 3644.0f, 3874.0f, 0, 0 },
};

// GLOBAL: ABH 0x520590
QMOVE g_warDieBody[5] = {
    { 20, 2618.0f, 2798.0f, 0, 0 },
    { 40, 8417.0f, 8509.0f, 0, 0 },
    { 60, 5748.0f, 5815.0f, 0, 0 },
    { 80, 8182.0f, 8343.0f, 0, 0 },
    { 100, 7334.0f, 7402.0f, 0, 0 },
};

/* Attacks: unk00 chance, start/end frames, event = frame of the hit. */
// GLOBAL: ABH 0x5205f8
QMOVE g_warAttacks[9] = {
    { 20, 4396.0f, 4521.0f, 4455.0f, 3 },
    { 35, 12070.0f, 12195.0f, 12130.0f, 3 },
    { 50, 11790.0f, 11840.0f, 11819.0f, 2 },
    { 65, 11841.0f, 11891.0f, 11866.0f, 1 },
    { 80, 11892.0f, 11943.0f, 11916.0f, 2 },
    { 85, 874.0f, 969.0f, 920.0f, 10 },
    { 90, 1528.0f, 1612.0f, 1554.0f, 10 },
    { 95, 1613.0f, 1685.0f, 1648.0f, 10 },
    { 100, 1686.0f, 1780.0f, 1718.0f, 10 },
};

// GLOBAL: ABH 0x5206b0
QMOVE g_warRun[1] = {
    { 100, 137.0f, 176.0f, 0.23333333f, 0 },
};

/* Compares the first four characters of the name with 'id'. */
// FUNCTION: ABH 0x41f9f0
QANIM *WarriorAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 114; i++) {
        q = &g_warriorAnims[i];
        if (*(int *)q->name == id)
            return &g_warriorAnims[i];
    }
    DebugPrintf("Unresolved animation for warrior");
    return g_warriorAnims;
}

/* Rolls 0..99 and returns the first move whose chance covers it. */
// FUNCTION: ABH 0x41fa90
QMOVE *MovePick(QMOVE *m)
{
    int r;

    r = rand() % 100;
    while (r > m->unk00)
        m++;
    return m;
}

// FUNCTION: ABH 0x41fb00
int WarriorInit(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    VEC3 v;

    body = a->body;
    ai = &body->ai;
    v.x = 0;
    v.y = 0;
    v.z = 1.0f;
    CamAlongDir(&ai->target, &v);
    ai->target.y = 0;
    ai->unkB8 = -1;
    a->prey = PlayerNextAlive(a);
    a->unk198 = 0.75f;
    a->unk19C = a->unk198 * a->unk198;
    ai->anim.rate = 1.0f;
    AnimSet(a, 177.0f, 290.0f);
    BodyPose(body);
    AiSetState(ai, 0x200);
    WarriorScript(a);
    BodyPose(body);
    return 0;
}

/* Invisible through the motion tracker view. */
// FUNCTION: ABH 0x41fc40
int WarriorDraw(ACTOR *a)
{
    if (g_visionTex == 0x4E)
        return 0;
    return ActorDrawSimple(a);
}

/* End of a death animation. */
// FUNCTION: ABH 0x41fca0
int WarriorDeathDone(ACTOR *a)
{
    BODY *body;
    struct MESH *mesh;

    body = a->body;
    mesh = body->meshes[a->lod];
    AnimStop(a);
    a->unk020 = 1;
    return 0;
}

// FUNCTION: ABH 0x41fd20
int WarriorWake(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x503);
    AnimSet(a, 177.0f, 290.0f);
    return 0;
}

/* Leaps at the camera. */
// FUNCTION: ABH 0x41fda0
int WarriorLeap(ACTOR *a)
{
    BODY *body;
    VEC3 cam;
    VEC3 d;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    CamGetPos(&cam);
    d.x = cam.x - a->pos.x;
    d.y = 0;
    d.z = cam.z - a->pos.z;
    VecSetLength(&d.x, 0.02f);
    AttackPointLevel(a, &ai->target, 2.8f);
    a->vel.x = d.x;
    a->vel.y = 0;
    a->vel.z = d.z * 1.5;
    a->gravity = -0.005f;
    a->unk194 = 0;
    a->moving = 1;
    a->pos.y = a->pos.y + 0.5f;
    AnimPlay(a, 9371.0f, 9408.0f);
    AiSetState(ai, 0x504);
    return 0;
}

// FUNCTION: ABH 0x41ff00
int WarriorSetJump(ACTOR *a, VEC3 *p)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    ai->jumpFrom.x = a->pos.x;
    ai->jumpFrom.y = a->pos.y;
    ai->jumpFrom.z = a->pos.z;
    ai->jumpTo.x = p->x;
    ai->jumpTo.y = p->y;
    ai->jumpTo.z = p->z;
    ai->jumpStart = 9371.0f;
    ai->jumpEnd = 9408.0f;
    return 0;
}

/* End of a stagger: back to what it was doing. */
// FUNCTION: ABH 0x41fff0
int WarriorStaggerDone(ACTOR *a)
{
    BODY *body;

    body = a->body;
    body->ai.state = body->ai.prevState;
    return 0;
}

#define BONE(n) ((VEC3 *)&body->skel->bones[n][12])

/* Blows the warrior apart. */
// FUNCTION: ABH 0x420050
int WarriorGib(ACTOR *a)
{
    BODY *body;

    body = a->body;
    if (a->type == 0x10000) {
        PieceSpawn(1, BONE(0), &g_unkA05728, 0x200EC, 1);
        PieceSpawn(1, BONE(1), &g_unkA05728, 0x200F5, 1);
        PieceSpawn(1, BONE(1), &g_unkA05728, 0x200F6, 1);
        PieceSpawn(1, BONE(2), &g_unkA05728, 0x200F7, 1);
        PieceSpawn(1, BONE(2), &g_unkA05728, 0x200F8, 1);
        PieceSpawn(1, BONE(3), &g_unkA05728, 0x200F9, 1);
        PieceSpawn(1, BONE(35), &g_unkA05728, 0x200EF, 1);
        PieceSpawn(1, BONE(36), &g_unkA05728, 0x200F0, 1);
        PieceSpawn(1, BONE(37), &g_unkA05728, 0x200F1, 1);
        PieceSpawn(1, BONE(38), &g_unkA05728, 0x200F2, 1);
        PieceSpawn(1, BONE(39), &g_unkA05728, 0x200F3, 1);
        PieceSpawn(1, BONE(40), &g_unkA05728, 0x200F4, 1);
        PieceSpawn(1, BONE(20), &g_unkA05728, 0x200EB, 1);
        PieceSpawn(1, BONE(13), &g_unkA05728, 0x200E9, 1);
        PieceSpawn(1, BONE(6), &g_unkA05728, 0x200EA, 1);
        PieceSpawn(1, BONE(27), &g_unkA05728, 0x200ED, 1);
        PieceSpawn(1, BONE(31), &g_unkA05728, 0x200EE, 1);
    } else {
        PieceSpawn(1, BONE(0), &g_unkA05728, 0x20157, 1);
        PieceSpawn(1, BONE(1), &g_unkA05728, 0x20160, 1);
        PieceSpawn(1, BONE(1), &g_unkA05728, 0x20161, 1);
        PieceSpawn(1, BONE(2), &g_unkA05728, 0x20162, 1);
        PieceSpawn(1, BONE(2), &g_unkA05728, 0x20163, 1);
        PieceSpawn(1, BONE(3), &g_unkA05728, 0x20164, 1);
        PieceSpawn(1, BONE(35), &g_unkA05728, 0x2015A, 1);
        PieceSpawn(1, BONE(36), &g_unkA05728, 0x2015B, 1);
        PieceSpawn(1, BONE(37), &g_unkA05728, 0x2015C, 1);
        PieceSpawn(1, BONE(38), &g_unkA05728, 0x2015D, 1);
        PieceSpawn(1, BONE(39), &g_unkA05728, 0x2015E, 1);
        PieceSpawn(1, BONE(40), &g_unkA05728, 0x2015F, 1);
        PieceSpawn(1, BONE(20), &g_unkA05728, 0x20156, 1);
        PieceSpawn(1, BONE(13), &g_unkA05728, 0x20153, 1);
        PieceSpawn(1, BONE(6), &g_unkA05728, 0x20154, 1);
        PieceSpawn(1, BONE(27), &g_unkA05728, 0x20158, 1);
        PieceSpawn(1, BONE(31), &g_unkA05728, 0x20159, 1);
    }
    if (ActorTypeAlive(0x10007))
        QueenGuardGone(a);
    ActorRemove(a);
    return 0;
}

/* Explosion damage: gibs it when within 'radius' of p. */
// FUNCTION: ABH 0x4206f0
int WarriorHitTest(ACTOR *a, VEC3 *p, float radius)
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
        PlayerScore(a->owner, 0);
        WarriorGib(a);
    }
    return 0;
}

/* Spawns the skin decal 'skin' and gore pieces for a death or wound. */
#define SKIN(n) SkinAttach(body, n, 0, 9999999.0f)

/* The player's shot: blood, damage by body part (hit->part), then a death
 * or a stagger animation. */
// FUNCTION: ABH 0x420830
int WarriorHit(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    AI_CTRL *ai;
    unsigned int savedBlink;
    float start;
    float end;
    float damage;
    QMOVE *m;
    VEC3 dir;
    int snd;
    int heavy;
    int medium;

    heavy = 0;
    medium = 0;
    body = a->body;
    ai = &body->ai;
    snd = rand() % 3;
    SoundPlay3D(snd + 0x6F, -1, 0, 1.0f, 1.0f, a->pos);
    dir.x = p->aimDir.x;
    dir.y = p->aimDir.y;
    dir.z = p->aimDir.z;
    BloodBurst(&hit->pos, &dir, 0.08f, g_unk520E88, g_unk520E98);
    dir.x = -dir.x;
    dir.y = -dir.y;
    dir.z = -dir.z;
    BloodBurst(&hit->pos, &dir, 0.03f, g_unk520E88, g_unk520E98);
    if (a->type == 0x10000) {
        PieceSpawn(3, BONE(19), &g_unkA05728, 0x200AE, 1);
        PieceSpawn(3, BONE(19), &g_unkA05728, 0x200AF, 1);
    } else {
        PieceSpawn(3, BONE(19), &g_unkA05728, 0x20165, 1);
        PieceSpawn(3, BONE(19), &g_unkA05728, 0x20166, 1);
    }
    HitFxAdd(&hit->pos, &p->aimDir);
    if (a->state != 1)
        return 0;
    savedBlink = g_blinkFlags;
    start = 0;
    switch (hit->part) {
    case 0: case 1: case 2: case 3:
        m = MovePick(g_warHitBody);
        start = m->start;
        end = m->end;
        damage = 0.21f;
        medium = 1;
        break;
    case 4: case 5: case 12:
        m = MovePick(g_warHitBody);
        start = m->start;
        end = m->end;
        damage = 0.21f;
        medium = 1;
        break;
    case 6: case 7: case 8: case 9: case 10: case 11:
        damage = 0.08f;
        break;
    case 13: case 14: case 15: case 16: case 17: case 18:
        damage = 0.08f;
        break;
    case 19: case 20: case 21: case 22: case 23: case 24: case 25: case 26:
        m = MovePick(g_warHitHead);
        start = m->start;
        end = m->end;
        damage = 0.34f;
        heavy = 1;
        break;
    case 27: case 28: case 29: case 30:
        start = 4948.0f;
        end = 5016.0f;
        damage = 0.08f;
        break;
    case 31: case 32: case 33: case 34:
        start = 11311.0f;
        end = 11379.0f;
        damage = 0.08f;
        break;
    case 35: case 36: case 37: case 38: case 39: case 40: case 41: case 42:
        start = 2394.0f;
        end = 2466.0f;
        damage = 0.08f;
        break;
    }
    a->health = a->health - damage;
    if (a->health <= 0.0f) {
        PlayerScore(p, 0);
        if (a->def->flags & 4)
            return WarriorGib(a);
        if (Unk4977F0(100) < 50)
            return WarriorGib(a);
        if (heavy) {
            m = MovePick(g_warDieHead);
            if (Unk4977F0(100) < 50) {
                if (a->type == 0x10000) {
                    SKIN(0x1E);
                    PieceSpawn(1, BONE(19), &g_unkA05728, 0x200B0, 1);
                } else {
                    SKIN(0x2C);
                    PieceSpawn(1, BONE(19), &g_unkA05728, 0x20167, 1);
                }
            } else {
                if (a->type == 0x10000) {
                    SKIN(0x18);
                    PieceSpawn(1, BONE(20), &g_unkA05728, 0x200EB, 1);
                } else {
                    SKIN(0x2B);
                    PieceSpawn(1, BONE(20), &g_unkA05728, 0x20156, 1);
                }
            }
            SoundPlay3D(0x72, -1, 0, 1.0f, 1.0f, a->pos);
        } else if (medium) {
            m = MovePick(g_warDieBody);
            if (Unk4977F0(100) < 50) {
                if (a->type == 0x10000) {
                    SKIN(0x1F);
                    PieceSpawn(1, BONE(1), &g_unkA05728, 0x200F6, 1);
                    PieceSpawn(1, BONE(2), &g_unkA05728, 0x200F7, 1);
                    PieceSpawn(1, BONE(2), &g_unkA05728, 0x200F8, 1);
                    PieceSpawn(1, BONE(3), &g_unkA05728, 0x200F9, 1);
                    PieceSpawn(1, BONE(20), &g_unkA05728, 0x200EB, 1);
                    PieceSpawn(1, BONE(13), &g_unkA05728, 0x200E9, 1);
                } else {
                    SKIN(0x2D);
                    PieceSpawn(1, BONE(1), &g_unkA05728, 0x20161, 1);
                    PieceSpawn(1, BONE(2), &g_unkA05728, 0x20162, 1);
                    PieceSpawn(1, BONE(2), &g_unkA05728, 0x20163, 1);
                    PieceSpawn(1, BONE(3), &g_unkA05728, 0x20164, 1);
                    PieceSpawn(1, BONE(20), &g_unkA05728, 0x20156, 1);
                    PieceSpawn(1, BONE(13), &g_unkA05728, 0x20153, 1);
                }
            } else {
                if (a->type == 0x10000) {
                    SKIN(0x19);
                    PieceSpawn(1, BONE(0), &g_unkA05728, 0x200EC, 1);
                    PieceSpawn(1, BONE(1), &g_unkA05728, 0x200F5, 1);
                    PieceSpawn(1, BONE(1), &g_unkA05728, 0x200F6, 1);
                    PieceSpawn(1, BONE(2), &g_unkA05728, 0x200F7, 1);
                    PieceSpawn(1, BONE(2), &g_unkA05728, 0x200F8, 1);
                    PieceSpawn(1, BONE(3), &g_unkA05728, 0x200F9, 1);
                    PieceSpawn(1, BONE(20), &g_unkA05728, 0x200EB, 1);
                    PieceSpawn(1, BONE(13), &g_unkA05728, 0x200E9, 1);
                    PieceSpawn(1, BONE(6), &g_unkA05728, 0x200EA, 1);
                } else {
                    SKIN(0x2E);
                    PieceSpawn(1, BONE(0), &g_unkA05728, 0x20157, 1);
                    PieceSpawn(1, BONE(1), &g_unkA05728, 0x20160, 1);
                    PieceSpawn(1, BONE(1), &g_unkA05728, 0x20161, 1);
                    PieceSpawn(1, BONE(2), &g_unkA05728, 0x20162, 1);
                    PieceSpawn(1, BONE(2), &g_unkA05728, 0x20163, 1);
                    PieceSpawn(1, BONE(3), &g_unkA05728, 0x20164, 1);
                    PieceSpawn(1, BONE(20), &g_unkA05728, 0x20156, 1);
                    PieceSpawn(1, BONE(13), &g_unkA05728, 0x20153, 1);
                    PieceSpawn(1, BONE(6), &g_unkA05728, 0x20154, 1);
                }
            }
        } else {
            m = MovePick(g_warDie);
        }
        AnimPlayThen(a, m->start, m->end, WarriorDeathDone);
        a->state = 2;
        AiSetState(ai, 0xE01);
        ActorStartFall(a);
    } else {
        if (heavy) {
            if (a->health < 0.5f && damage + a->health >= 0.5f) {
                if (a->type == 0x10000)
                    SKIN(0x23);
                else
                    SKIN(0x2F);
            }
        } else if (medium) {
            if (a->health < 0.5f && damage + a->health >= 0.5f) {
                if (a->type == 0x10000)
                    SKIN(0x24);
                else
                    SKIN(0x30);
            }
        }
        if (ai->unk130 && !(ai->state & 0x1000) && start != 0.0f
            && a->health < 0.5f && damage + a->health >= 0.5f) {
            AiSetState(ai, 0xD01);
            AnimInterrupt(a, start, end, WarriorStaggerDone);
            body->unk270 = savedBlink;
        }
    }
    return 0;
}
/* Attack event: hurts the player with the move's attack kind. */
// FUNCTION: ABH 0x4216c0
int WarriorAttackHit(ACTOR *a)
{
    ActorHitPlayer(a, 5.5f, a->unk1BC);
    return 0;
}

/* Turns to the target and starts a random attack (one fixed attack for the
 * unkA0 model). WarriorChase decides what to do next. */
// FUNCTION: ABH 0x421720
int WarriorAttack(ACTOR *a)
{
    BODY *body;
    QMOVE *m;
    int snd;

    body = a->body;
    AttackPointLevel(a, &body->ai.target, 2.8f);
    AiSetState(&body->ai, 0x300);
    snd = rand() % 4;
    SoundPlay3D(snd + 0x68, -1, 0, 1.0f, 1.0f, a->pos);
    if (body->ai.unkA0 == 1) {
        AnimPlayThen(a, 2066.0f, 2171.0f, WarriorChase);
        AnimEventOnce(a, 2110.0f, WarriorAttackHit);
        a->unk1BC = 2;
        return 0;
    }
    m = MovePick(g_warAttacks);
    AnimPlayThen(a, m->start, m->end, WarriorChase);
    AnimEventOnce(a, m->event, WarriorAttackHit);
    a->unk1BC = m->next;
    return 0;
}

/* As WarriorAttack, but keeps attacking. */
// FUNCTION: ABH 0x4218b0
int WarriorAttackLoop(ACTOR *a)
{
    int snd;
    BODY *body;
    QMOVE *m;

    body = a->body;
    AiSetState(&body->ai, 0x300);
    snd = rand() % 4;
    SoundPlay3D(snd + 0x68, -1, 0, 1.0f, 1.0f, a->pos);
    if (body->ai.unkA0 == 1) {
        AnimPlayThen(a, 2066.0f, 2171.0f, WarriorAttackLoop);
        AnimEventOnce(a, 2110.0f, WarriorAttackHit);
        a->unk1BC = 2;
        return 0;
    }
    m = MovePick(g_warAttacks);
    AnimPlayThen(a, m->start, m->end, WarriorAttackLoop);
    AnimEventOnce(a, m->event, WarriorAttackHit);
    a->unk1BC = m->next;
    return 0;
}

/* Repeats the attack animation the script chose (ai.attackAnim). */
// FUNCTION: ABH 0x421a30
int WarriorAttackAnim(ACTOR *a)
{
    int snd;
    BODY *body;
    QANIM *q;

    body = a->body;
    q = body->ai.attackAnim;
    AiSetState(&body->ai, 0x300);
    snd = rand() % 4;
    SoundPlay3D(snd + 0x68, -1, 0, 1.0f, 1.0f, a->pos);
    AnimPlayThen(a, q->start, q->end, WarriorAttackAnim);
    AnimEventOnce(a, q->hit, WarriorAttackHit);
    a->unk1BC = 3;
    return 0;
}

// FUNCTION: ABH 0x421b50
int WarriorRun(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;
    QMOVE *m;
    int snd;

    body = a->body;
    ai = &body->ai;
    AiSetState(ai, 0x502);
    snd = rand() % 3;
    SoundPlay3D(0x6C, -1, 0, 1.0f, 1.0f, a->pos);
    if (body->ai.unkA0 == 1) {
        ai->unk10 = 0.13333334f;
        AnimPlayKeep(a, 291.0f, 370.0f);
        return 0;
    }
    m = MovePick(g_warRun);
    AnimPlayKeep(a, m->start, m->end);
    ai->unk10 = m->event;
    return 0;
}

/* Attacks when 2..3.5 units from the target, else runs to it. */
// FUNCTION: ABH 0x421c90
int WarriorChase(ACTOR *a)
{
    float d;
    AI_CTRL *ai;
    BODY *body;

    body = a->body;
    ai = &body->ai;
    a->prey = PlayerNextAlive(a);
    AttackPointLevel(a, &ai->target, 2.8f);
    if ((d = VecDist(&a->pos, &ai->target)) > 3.5f || d < 2.0f)
        WarriorRun(a);
    else
        WarriorAttack(a);
    return 0;
}

/* Runs the spawn record's opcode stream (AI_CTRL.script) until a command
 * waits. The opcode word holds the argument count in bits 16..19. Returns
 * 0 when the script is off or still waiting. */
// FUNCTION: ABH 0x421d70
int WarriorScript(ACTOR *a)
{
    unsigned int cmd;
    unsigned int p1;
    unsigned int p2;
    int nargs;
    float t;
    BODY *body;
    AI_CTRL *ai;
    QANIM *q;
    float len;
    float speed;
    float remain;
    float frames;
    float start;
    float end;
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
            WarriorChase(a);
            break;
        case 9:
            a->unk048 = 1;
            break;
        case 10:
            a->unk048 = 0;
            break;
        case 1:
            AnimPlayKeep(a, 177.0f, 290.0f);
            AiSetState(ai, 0x200);
            cont = 0;
            break;
        case 3:
            if (g_debugFlags & 0x20000) {
                AiSetState(ai, 0x200);
                ai->unkA4 = 0;
                return 0;
            }
            ActorRemove(a);
            cont = 0;
            break;
        case 5:
            ai->unkA4 = 0;
            cont = 0;
            WarriorAttackLoop(a);
            break;
        case 0x10006:
            ai->unkA4 = 0;
            cont = 0;
            q = WarriorAnimFind(p1);
            body->ai.attackAnim = q;
            WarriorAttackAnim(a);
            break;
        case 7:
            AttackPointLevel(a, &ai->target, 2.8f);
            WarriorSetJump(a, &ai->target);
            AnimPlay(a, 9369.0f, 9417.0f);
            AiSetState(ai, 0x1700);
            ai->waitLoops = 1;
            return 1;
        case 0x10020:
            PathStart(a, a->def->paths[p1]);
            BodyPose(body);
            break;
        case 0x21:
            if (ai->unkA0 == 1) {
                a->pathSpeed = 0.13333334f;
                AnimPlay(a, 291.0f, 370.0f);
            } else {
                a->pathSpeed = 0.23333333f;
                AnimPlay(a, 137.0f, 176.0f);
            }
            AiSetState(ai, 0x408);
            break;
        case 0x10025:
            a->pathSpeed = p1 / 60.0f;
            break;
        case 0x24:
            AiSetState(ai, 0x600);
            break;
        case 0x26:
            ai->unk11C = 1;
            break;
        case 0x10022:
            t = p1 * 0.01f;
            WarriorSetJump(a, &a->pathKeys[(int)(t = (a->pathEnd - a->pathStart) * t)].pos);
            a->pathT = t;
            AnimPlay(a, 9369.0f, 9417.0f);
            AiSetState(ai, 0x1700);
            ai->waitLoops = 1;
            return 1;
        case 0x1002A:
            t = p1 * 0.01f;
            t = (a->pathEnd - a->pathStart) * t;
            a->pathT = t;
            break;
        case 0x27:
            ai->onPath = 1;
            AiSetState(ai, 0x409);
            break;
        case 0x28:
            ai->unkA4 = 0;
            cont = 0;
            WarriorAttackLoop(a);
            break;
        case 0x1002B:
            switch (p1) {
            case 1:
                PathStart(a, "HLV_BACK_1");
                break;
            case 2:
                PathStart(a, "HLV_BACK_2");
                break;
            case 3:
                PathStart(a, "HLV_BACK_3");
                break;
            case 4:
                PathStart(a, "HLV_FRONT_3");
                break;
            case 5:
                PathStart(a, "HLV_FRONT_2");
                break;
            case 6:
                PathStart(a, "HLV_FRONT_1");
                break;
            }
            break;
        case 0x40:
            body->ai.unkA0 = 1;
            break;
        case 0x10043:
            ai->unk130 = p1;
            break;
        case 0x10100:
            if ((int)((t = a->pathT / a->pathEnd) * 100.0f) < (int)p1)
                cont = 0;
            break;
        case 0x10103:
            if (ai->timer < p1)
                cont = 0;
            break;
        case 0x101:
            ai->waitLoops = 1;
            return 1;
        case 0x104:
            if (!a->unk04C)
                cont = 0;
            break;
        case 0x10030:
            q = WarriorAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            break;
        case 0x10033:
            q = WarriorAnimFind(p1);
            AnimSetHold(a, q->start, q->end);
            BodyPose(body);
            AiSetState(ai, 0x600);
            break;
        case 0x10031:
            q = WarriorAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = 1;
            AiSetState(ai, 0x600);
            return 1;
        case 0x10036:
            /* plays the animation stretched over the rest of the path */
            q = WarriorAnimFind(p1);
            start = q->start;
            end = q->end;
            if (*(int *)&start == 0x46126400) {
                start = 9371.0f;
                end = 9408.0f;
            }
            AnimSetHold(a, start, end);
            len = end - start;
            remain = a->pathEnd - a->pathT;
            if (ai->onPath)
                speed = CamGetSpeed();
            else
                speed = a->pathStep;
            frames = remain / speed;
            AnimSetSpeed(a, len / frames);
            ai->waitLoops = 1;
            AiSetState(ai, 0x600);
            return 1;
        case 0x20032:
            q = WarriorAnimFind(p2);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = p1;
            AiSetState(ai, 0x600);
            return 1;
        case 0x10110:
            AiScriptGoto(a, p1);
            return 1;
        default:
            DebugPrintf("unknown command in warrior_script");
            ai->unkA4 = 0;
            break;
        }
    }
    if (cont) {
        nargs++;
        ai->script = ai->script + nargs;
        WarriorScript(a);
    }
    return 1;
}

#define REST(n) ((float (*)[16])body->boneData)[n]

/* Moves the rest position of bone 35 during frames 4644..4668. */
// FUNCTION: ABH 0x422900
void WarriorBoneAdjust(ACTOR *a)
{
    AI_ANIM *anim;
    BODY *body;
    float t;

    body = a->body;
    anim = &body->ai.anim;
    if (anim->frame >= 4644.0f && anim->frame <= 4650.0f) {
        t = anim->frame - 4644.0f;
        REST(35)[12] = 0.0868543f * t * 0.6f;
        REST(35)[13] = -0.0227048f * t * 0.6f;
        REST(35)[14] = 0;
    } else if (anim->frame >= 4650.0f && anim->frame <= 4668.0f) {
        t = 4668.0f - anim->frame;
        REST(35)[12] = 0.0868543f * t * 0.2f;
        REST(35)[13] = -0.0227048f * t * 0.2f;
        REST(35)[14] = 0;
    } else {
        REST(35)[12] = 0.0868543f;
        REST(35)[13] = -0.0227048f;
        REST(35)[14] = 0;
    }
}

/* warrior_ai: per-frame update. */
// FUNCTION: ABH 0x422af0
int WarriorUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;
    VEC3 cam;
    float speed;

    body = a->body;
    if (a->state != 1)
        return 0;
    if (g_paused)
        return 0;
    WarriorBoneAdjust(a);
    ai = &body->ai;
    ai->timer = ai->timer + 1;
    CamGetPos(&cam);
    if (ai->anim.saved)
        return 0;
    ai->camDist = VecDist(&cam, &a->pos);
    WarriorScript(a);
    switch (ai->state) {
    case 0x600:
        break;
    case 0x200:
        break;
    case 0x502:
        LoaderTurnToward(a, &ai->target, 0.06981317f);
        if (ActorInRange(a, &ai->target, 0.3f)) {
            WarriorAttack(a);
        } else if (ActorWalkTo(a, &ai->target, ai->unk10) == 0.0f) {
            AiSetState(ai, 0x200);
            if (ai->unkA0 == 1)
                AnimPlayThen(a, 520.0f, 580.0f, WarriorChase);
            else
                AnimPlayThen(a, 6687.0f, 6852.0f, WarriorChase);
        }
        break;
    case 1:
        AiSetState(ai, 0x600);
        break;
    case 0x408:
        PathUpdateSpeed(a);
        break;
    case 0x300:
        if (!ai->onPath)
            LoaderTurnToward(a, &cam, 0.06981317f);
        break;
    case 0x1700:
        AiLeapMove(a);
        break;
    case 0x409:
        break;
    case 0x503:
        break;
    case 0x504:
        if (a->unk194 >= 1 || !a->moving) {
            a->moving = 0;
            a->vel.x = 0;
            a->vel.y = 0;
            a->vel.z = 0;
            AiSetState(ai, 0x502);
            AnimPlay(a, 137.0f, 176.0f);
        }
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
        DebugPrintf("warrior_ai: bad ai state");
        break;
    }
    if (ai->onPath) {
        PathSync(a);
        speed = ai->anim.speed;
        ai->anim.speed = 0;
        AnimStep(a);
        ai->anim.speed = speed;
    }
    return 0;
}

/* Picks the LOD of the nearby creatures. The distance based choice (only
 * the nearest at full detail) is disabled: all use LOD 0. */
// FUNCTION: ABH 0x422f60
void CreatureLodPick(ACTOR **list, int n)
{
    int i;
    ACTOR *a;
    BODY *body;
    struct MESH *mesh;
    ACTOR *nearest;

    nearest = NULL;
    for (i = 0; i < n; i++) {
        a = list[i];
        if (1) {
            a->lod = 0;
        } else if (a->state == 4) {
            a->lod = 3;
        } else {
            body = a->body;
            mesh = body->meshes[0];
            a->lod = 0;
            while (a->viewPos.z > mesh->lodDist) {
                a->lod++;
                mesh = body->meshes[a->lod];
            }
            if (a->lod == 0) {
                if (nearest) {
                    if (a->viewPos.z < nearest->viewPos.z) {
                        nearest->lod = 2;
                        nearest = a;
                    } else {
                        a->lod = 2;
                    }
                } else {
                    nearest = a;
                }
            }
        }
    }
}