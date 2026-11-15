/*
 * guntri.c - the gun tripod (hierarchy actor type 0x40003): a mounted gun
 * that waits for its cue (GuntriCharge), then tracks the camera with its
 * barrel (node 2), paints a laser, flashes and fires, using the gun base's
 * helpers. It falls apart when shot enough or caught in a blast. Its AI
 * state machine is guntri_ai; the state lives in HIER.ai.
 *
 * Original object boundaries: functions 0x4128C0..0x41332F, constants
 * 0x5114A4..0x5114C7. It has no data.
 */
#include "abh.h"

// FUNCTION: ABH 0x4128c0
int GuntriDraw(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    GUNFX *gun;
    AI_CTRL *ai;
    VEC3 ofs;
    VEC3 pos;

    h = a->hier;
    ai = &h->ai;
    gun = &h->ai.gun;
    HierDraw(a);
    if (ai->state == 0x502 || ai->state == 0x300) {
        ofs.x = 0.036f;
        ofs.y = 0.497f;
        ofs.z = 0.428f;
        node = &h->nodes[2];
        if (!gun->unk40)
            GunbaseLaser(&ofs, 20.0f, node->matrix);
    }
    if (gun->active && ai->state == 0x502) {
        ofs.x = 0.036f;
        ofs.y = 0.39f;
        ofs.z = 0.428f;
        node = &h->nodes[2];
        MatTransform(&ofs, node->matrix, &pos);
        GunfxDrawFlash(a, &pos);
    }
    if (gun->unk40 && ai->state == 0x502) {
        ofs.x = 0.036f;
        ofs.y = 0.39f;
        ofs.z = 0.428f;
        node = &h->nodes[2];
        MatTransform(&ofs, node->matrix, &pos);
        GunfxDrawGlow(a, &pos, gun);
        node->posOfs.x = RandRange(-0.05f, 0.05f);
    }
    return 0;
}

// FUNCTION: ABH 0x412aa0
int GuntriInit(ACTOR *a)
{
    HIER *h;
    AI_CTRL *ai;

    h = a->hier;
    ai = &h->ai;
    ai->unk134 = 0;
    GunfxInit(&ai->gun);
    AiSetState(ai, 1);
    return 0;
}

/* Breaks apart: the barrel, the head and the legs come off. */
#define GUNTRI_BREAK(a)         \
    HierBreak(a, 1, 6);         \
    HierBreak(a, 2, 1);         \
    HierBreak(a, 3, 2);         \
    HierBreak(a, 4, 3);         \
    HierBreak(a, 5, 5);         \
    HierBreak(a, 6, 4)

/* Caught in a blast centred on p: breaks if a point 1 above its origin is
 * within radius. */
// FUNCTION: ABH 0x412b30
int GuntriHitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    VEC3 c;
    HIER *h;
    AI_CTRL *ai;

    h = a->hier;
    ai = &h->ai;
    if (a->state != 1)
        return 0;
    c = a->pos;
    c.y = c.y + 1.0f;
    d = VecDist(&c, p);
    if (radius * 1.0f < d)
        return 0;
    a->state = 4;
    BlastAdd(p, 3.0f, 0, 0);
    SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
    GUNTRI_BREAK(a);
    AiSetState(ai, 0xE01);
    return 1;
}

/* Shot: parts 1 to 6 take more and set off a small blast. */
// FUNCTION: ABH 0x412d00
int GuntriTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    HIER *h;
    AI_CTRL *ai;

    h = a->hier;
    ai = &h->ai;
    PfxPlayHit(2, hit);
    SoundPlay3D(Unk4977F0(2) + 0x24, -1, 0, 1.0f, 1.0f, hit->pos);
    if (a->state != 1)
        return 0;
    switch (hit->part) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        BlastAdd(&hit->pos, 0.25f, 0, 0);
        a->health -= 0.26f;
        break;
    default:
        a->health -= 0.15f;
    }
    if (a->health <= 0.0f) {
        a->state = 4;
        BlastAdd(&hit->pos, 3.0f, 0, 0);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        GUNTRI_BREAK(a);
        AiSetState(ai, 0xE01);
    }
    return 0;
}

/* Starts tracking and charging (from a prop trigger). */
// FUNCTION: ABH 0x412f50
void GuntriCharge(ACTOR *a)
{
    HIER *h;
    AI_CTRL *ai;

    h = a->hier;
    ai = &h->ai;
    AiSetState(ai, 0x502);
}

// FUNCTION: ABH 0x412fc0
int GuntriUpdate(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    GUNFX *gun;
    AI_CTRL *ai;
    VEC3 ofs;
    VEC3 cam;

    h = a->hier;
    ai = &h->ai;
    gun = &h->ai.gun;
    ai->timer++;
    CamGetPos(&cam);
    switch (ai->state) {
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x200:
        break;
    case 0x202:
        if (ai->timer > 60)
            AiSetState(ai, 0x502);
        break;
    case 0x502:
        ofs.x = 0.036f;
        ofs.y = 0.497f;
        ofs.z = 0.428f;
        node = &h->nodes[2];
        gun->active = 1;
        if (GunbaseTrack(&a->ang, node->matrix, &ofs, 0.034906585f, &node->angOfs)
            && ai->timer >= gun->life)
            AiSetState(ai, 0x300);
        break;
    case 0x300:
        ofs.x = 0.036f;
        ofs.y = 0.497f;
        ofs.z = 0.428f;
        gun->active = 0;
        node = &h->nodes[2];
        node->posOfs.x = 0;
        GunbaseTrack(&a->ang, node->matrix, &ofs, 0.034906585f, &node->angOfs);
        a->prey = PlayerNextAlive(a);
        ofs.x = 0.036f;
        ofs.y = 0.4f;
        ofs.z = 0.428f;
        GunbaseFire(a, &ofs, node->matrix);
        SoundPlay3D(0xD5, -1, 0, 1.0f, 1.0f, a->pos);
        AiSetState(ai, 0x205);
        break;
    case 0x205:
        if (ai->timer > 30.0f)
            AiSetState(ai, 0x202);
        break;
    case 0xE01:
    case 0xF01:
    case 0xD01:
        break;
    default:
        DebugPrintf("guntri_ai: bad ai state");
    }
    HierPose(a);
    return 0;
}
