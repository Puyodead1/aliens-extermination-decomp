/*
 * egg.c - the alien egg (type 0x10002): idles for a random time, then opens
 * and a face hugger jumps out (HuggyHatch). Shots make it flinch and knock
 * pieces off; when its health is gone, or a blast reaches it, it bursts
 * into pieces. Its AI state machine is egg_ai, driven by egg_script.
 *
 * Original object boundaries: functions 0x410690..0x41152F, constants
 * 0x5113D4..0x51146B (the strings, with 0.3 between them), data
 * 0x519178..0x519407 (animation ranges and piece offsets), then 0x88
 * unreferenced zero bytes up to the face hugger's table.
 */
#include <stdlib.h>
#include "abh.h"

/* One piece of shell: its piece type and where it sits on the egg. */
typedef struct EGG_PIECE {
    int type;
    VEC3 ofs;
} EGG_PIECE;

/* Animation ranges, looked up by EggAnimFind. */
// GLOBAL: ABH 0x519178
QANIM g_eggAnims[4] = {
    { "001_OPEN", 0, -1.0f, 39.0f },
    { "002_IDLE", 40.0f, 39.0f, 69.0f },
    { "003_OPENIDLE", 70.0f, 69.0f, 109.0f },
    { "004_SHOT", 110.0f, 109.0f, 149.0f },
};

// GLOBAL: ABH 0x5192a8
EGG_PIECE g_eggPieces[22] = {
    { 0x200D2, { -0.00208f, 0.242175f, 0.167613f } },
    { 0x200D3, { -0.001897f, 0.921764f, 0.3712f } },
    { 0x200D4, { -0.313781f, 0.893735f, 0.065698f } },
    { 0x200D5, { 0.080773f, 0.166396f, -0.066569f } },
    { 0x200D6, { 0.056589f, 0.917479f, -0.357041f } },
    { 0x200D7, { 0.256288f, 0.813049f, 0.029469f } },
    { 0x200D8, { -0.035076f, 0.692114f, 0.232174f } },
    { 0x200D9, { 0.063994f, 0.609305f, -0.264453f } },
    { 0x200DA, { -0.157032f, 0.752678f, 0.17445f } },
    { 0x200DB, { 0.315885f, 0.753457f, -0.062761f } },
    { 0x200DC, { 0.175231f, 0.43206f, -0.019576f } },
    { 0x200DD, { -0.088931f, 0.876166f, -0.327241f } },
    { 0x200DE, { 0.082198f, 0.702942f, -0.178879f } },
    { 0x200DF, { -0.11286f, 0.251805f, -0.076635f } },
    { 0x200E0, { 0.203938f, 0.841874f, 0.146357f } },
    { 0x200E1, { -0.209938f, 0.791374f, -0.087224f } },
    { 0x200E2, { -0.319553f, 0.849261f, -0.037171f } },
    { 0x200E3, { -0.226919f, 0.377394f, -0.008643f } },
    { 0x200E4, { -0.04788f, 0.742914f, 0.17966f } },
    { 0x200E5, { -0.093169f, 0.715084f, -0.291799f } },
    { 0x200E6, { -0.362533f, 0.953626f, -0.008039f } },
    { 0x200E7, { 0.23506f, 0.330619f, 0.160954f } },
};

#define EGG_PIECES (sizeof(g_eggPieces) / sizeof(g_eggPieces[0]))

// FUNCTION: ABH 0x410690
QANIM *EggAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 4; i++) {
        q = &g_eggAnims[i];
        if (*(int *)q->name == id)
            return &g_eggAnims[i];
    }
    DebugPrintf("Unresolved animation for egg");
    return g_eggAnims;
}

/* Idles, and opens after a random number of frames. v and skel are set
 * but not used. */
// FUNCTION: ABH 0x410730
int EggInit(ACTOR *a)
{
    BODY *body;
    SKEL *skel;
    AI_CTRL *ai;
    VEC3 v;

    body = a->body;
    ai = &body->ai;
    ai->unk100 = rand() % 180;
    AnimSet(a, 40.0f, 69.0f);
    v.y = 0.1f;
    skel = body->skel;
    return 0;
}

/* Opens and lets a face hugger out. */
// FUNCTION: ABH 0x4107e0
int EggOpen(ACTOR *a)
{
    ACTOR *child;
    BODY *body;
    int r;

    a->state = 8;
    r = rand() % 2;
    SoundPlay3D(r + 0x73, -1, 0, 1.0f, 1.0f, a->pos);
    body = a->body;
    if (body->ai.anim.saved)
        DebugPrintf("Warning: potential problem in egg_open");
    AnimPlayKeep(a, 70.0f, 109.0f);
    child = SpawnChild(a, 0x10001, a->def);
    child->scale[0] = 1.0f;
    child->scale[1] = 1.0f;
    child->scale[2] = 1.0f;
    HuggyHatch(child);
    child->parent = 0;
    return 0;
}

/* Nothing calls it. */
// FUNCTION: ABH 0x410930
int EggDie(ACTOR *a)
{
    BODY *body;
    int r;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->state = 4;
    AnimStop(a);
    AiSetState(ai, 0xF01);
    r = rand() % 2;
    SoundPlay3D(r + 0x75, -1, 0, 1.0f, 1.0f, a->pos);
    return 0;
}

/* End of the flinch animation. */
// FUNCTION: ABH 0x410a10
int EggNop(ACTOR *a)
{
    return 0;
}

/* Caught in a blast centred on p: bursts if its root is within radius. */
// FUNCTION: ABH 0x410a40
int EggHitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    VEC3 dir;
    VEC3 pos;
    BODY *body;
    EGG_PIECE *pc;
    VEC3 at;
    unsigned int i;

    body = a->body;
    if ((d = VecDist(&body->skel->pos, p)) < radius) {
        dir.x = a->pos.x - p->x;
        dir.y = a->pos.y - p->y;
        dir.z = a->pos.z - p->z;
        VecNormalize(&dir.x);
        pos.x = (double)body->skel->pos.x;
        pos.y = (double)body->skel->pos.y;
        pos.z = (double)body->skel->pos.z;
        HitFxAdd(&pos, &dir);
        PlayerScore(a->owner, 1);
        for (i = 0; i < EGG_PIECES; i++) {
            pc = &g_eggPieces[i];
            at.x = a->pos.x + pc->ofs.x;
            at.y = a->pos.y + pc->ofs.y;
            at.z = a->pos.z + pc->ofs.z;
            PieceSpawn(1, &at, &a->ang, pc->type, 1);
        }
        ActorRemove(a);
    }
    return 0;
}

/* Shot: blood both ways, a piece knocked off and a flinch, or ten pieces
 * once its health is gone. */
// FUNCTION: ABH 0x410c00
int EggTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    VEC3 at;
    VEC3 ang;
    VEC3 v;
    int i;
    int r;
    EGG_PIECE *pc;

    if (a->state & 6)
        return 0;
    body = a->body;
    r = rand() % 3;
    SoundPlay3D(r + 0x77, -1, 0, 1.0f, 1.0f, a->pos);
    v.x = p->aimDir.x;
    v.y = p->aimDir.y;
    v.z = p->aimDir.z;
    BloodBurst(&hit->pos, &v, 0.08f, g_unk520E88, g_unk520E98);
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
    BloodBurst(&hit->pos, &v, 0.03f, g_unk520E88, g_unk520E98);
    HitFxAdd(&hit->pos, &p->aimDir);
    a->health -= 0.3f;
    if (a->health > 0.0f) {
        if (!body->ai.anim.saved)
            AnimInterrupt(a, 110.0f, 149.0f, EggNop);
        r = rand() % EGG_PIECES;
        pc = &g_eggPieces[r];
        at.x = a->pos.x + pc->ofs.x;
        at.y = a->pos.y + pc->ofs.y;
        at.z = a->pos.z + pc->ofs.z;
        PieceSpawn(1, &at, &ang, pc->type, 1);
    } else {
        PlayerScore(p, 1);
        HitFxAdd(&hit->pos, &p->aimDir);
        r = rand() % 2;
        SoundPlay3D(r + 0x75, -1, 0, 1.0f, 1.0f, a->pos);
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        for (i = 0; i < 10; i++) {
            r = rand() % EGG_PIECES;
            r += i;
            r %= EGG_PIECES;
            pc = &g_eggPieces[r];
            at.x = a->pos.x + pc->ofs.x;
            at.y = a->pos.y + pc->ofs.y;
            at.z = a->pos.z + pc->ofs.z;
            PieceSpawn(1, &at, &ang, pc->type, 1);
        }
        ActorRemove(a);
    }
    return 0;
}

/* Runs the egg's script; see WarriorScript for the format. */
// FUNCTION: ABH 0x410fe0
int EggScript(ACTOR *a)
{
    unsigned int cmd;
    unsigned int p1;
    unsigned int p2;
    int nargs;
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
            break;
        case 4:
            EggOpen(a);
            break;
        case 1:
            AnimPlayKeep(a, 40.0f, 69.0f);
            AiSetState(ai, 0x200);
            cont = 0;
            break;
        case 0x101:
            ai->waitLoops = 1;
            return 1;
        case 0x10030:
            q = EggAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            break;
        case 0x10031:
            q = EggAnimFind(p1);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = 1;
            return 1;
        case 0x20032:
            q = EggAnimFind(p2);
            AnimPlay(a, q->start, q->end);
            ai->waitLoops = p1;
            return 1;
        case 0x10109:
            if ((int)CamGetTime() < (int)p1)
                cont = 0;
            break;
        default:
            DebugPrintf("unknown command in egg_script");
            ai->unkA4 = 0;
            break;
        }
    }
    if (cont) {
        nargs++;
        ai->script = ai->script + nargs;
        EggScript(a);
    }
    return 1;
}

// FUNCTION: ABH 0x411390
int EggUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;
    int r;

    r = rand() % 2;
    body = a->body;
    ai = &body->ai;
    if (ai->anim.saved)
        return 0;
    EggScript(a);
    switch (ai->state) {
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x200:
        break;
    case 0x202:
        /* counts down, then opens */
        ai->unk100--;
        if (ai->unk100 <= 0) {
            AiSetState(ai, 0x203);
            AnimPlayThen(a, 0, 39.0f, EggOpen);
        }
        break;
    case 0x203:
        break;
    case 0x204:
        break;
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("egg_ai: bad ai state 0x%08X", ai->state);
    }
    return 0;
}
