/*
 * rover.c - the rover (hierarchy actor type 0x40000): a wheeled gun that
 * drives along its path, stops when in range, swings its turret onto the
 * camera, paints a laser and fires. It breaks apart when shot enough or
 * caught in a blast. Its AI state machine is rover_ai; the state lives in
 * HIER.ai.
 *
 * Original object boundaries: functions 0x4192F0..0x41A69F, constants
 * 0x5115DC..0x511607. It has no data.
 */
#include "abh.h"
#include <string.h>

/* Muzzle of the turret (node 8), in node space. */
#define MUZZLE_X 0.036f
#define MUZZLE_Y 0.496f
#define MUZZLE_Z 0.423f

/* Nothing calls it. */
// FUNCTION: ABH 0x4192f0
int RoverCharge(ACTOR *a)
{
    HIER *h;

    h = a->hier;
    AiSetState(&h->ai, 0x502);
    return 0;
}

/* Back to driving. */
// FUNCTION: ABH 0x419350
int RoverDrive(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;

    h = a->hier;
    node = &h->nodes[8];
    AiSetState(&h->ai, 0x200);
    return 0;
}

/* Turns the turret (node 8) a degree a frame towards the camera; 1 once it
 * points at it. */
// FUNCTION: ABH 0x4193c0
int RoverTrack(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    VEC3 d;
    VEC3 ang;
    VEC3 cam;
    VEC3 muz;
    float m[16];

    MatrixFromEuler(m, &a->ang);
    MatInvert(m);
    h = a->hier;
    CamGetPos(&cam);
    h = a->hier;
    node = &h->nodes[8];
    muz.x = MUZZLE_X;
    muz.y = MUZZLE_Y;
    muz.z = MUZZLE_Z;
    MatTransform(&muz, node->matrix, &muz);
    d.x = cam.x - muz.x;
    d.y = cam.y - muz.y;
    d.z = cam.z - muz.z;
    MatTransform(&d, m, &d);
    VecNormalize(&d.x);
    DirToAngles(&ang, &d);
    Approach(&node->angOfs.z, ang.z, 0.017453292f);
    if (Approach(&node->angOfs.x, ang.x, 0.017453292f)
        && Approach(&node->angOfs.y, ang.y, 0.017453292f))
        return 1;
    return 0;
}

/* A shot from ofs in m: muzzle effect and flash, and a hit on the player
 * if the turret faces the camera. Nothing calls it. */
// FUNCTION: ABH 0x419540
void RoverShoot(ACTOR *a, VEC3 *ofs, float *m)
{
    VEC3 ang;
    LIGHT l;
    VEC3 pos;
    VEC3 cam;
    HIER *h;
    HIER_NODE *node;
    float dot;

    h = a->hier;
    MatTransform(ofs, m, &pos);
    ang.x = 0;
    ang.y = 0;
    ang.z = 0;
    PfxPlayOn(10, a, m, ofs, &ang);
    memset(&l, 0, sizeof(l));
    l.pos.x = pos.x;
    l.pos.y = pos.y;
    l.pos.z = pos.z;
    l.color.x = 1.0f;
    l.color.y = 1.0f;
    l.color.z = 1.0f;
    l.flags = LIGHT_TIMED | LIGHT_POINT;
    l.range = 3.0f;
    l.end = 9999.0f;
    l.life = 35;
    LightAdd(&l);
    node = &h->nodes[8];
    CamGetDir(&cam);
    MatRotate((VEC3 *)g_axisZ, node->matrix, &pos);
    if ((dot = VecDot(&cam.x, &pos.x)) < -0.75f) {
        a->prey = PlayerNextAlive(a);
        ActorHitPlayer(a, 50.0f, 6);
    }
}

/* The aiming laser, and a flare at the muzzle when it looks into the
 * camera. */
// FUNCTION: ABH 0x419720
int RoverLaser(ACTOR *a)
{
    VEC3 muz;
    VEC3 end;
    HIER *h;
    HIER_NODE *node;
    VEC3 cam;
    float dot;

    h = a->hier;
    node = &h->nodes[8];
    muz.x = MUZZLE_X;
    muz.y = MUZZLE_Y;
    muz.z = MUZZLE_Z;
    MatTransform(&muz, node->matrix, &muz);
    end.x = 0;
    end.y = 0;
    end.z = 20.0f;
    MatRotate(&end, node->matrix, &end);
    end.x = end.x + muz.x;
    end.y = end.y + muz.y;
    end.z = end.z + muz.z;
    DrawLine3D(&muz, &end, 0.7f, g_unk520E18);
    CamGetDir(&cam);
    end.x = 0;
    end.y = 0;
    end.z = 1.0f;
    MatRotate(&end, node->matrix, &end);
    if ((dot = VecDot(&cam.x, &end.x)) < -0.75f) {
        dot = (0.75f + dot) * -4.0f;
        DrawBillboard(&g_sprites[15], 1, &muz, 0, dot * 0.5f,
                      ((int)(dot * 255.0f) & 0xFF) << 24 | 0xFFFFFF);
    }
    return 0;
}

// FUNCTION: ABH 0x4198e0
int RoverDraw(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    AI_CTRL *ai;
    GUNFX *gun;
    VEC3 ofs;
    VEC3 pos;
    VEC3 pos2;

    h = a->hier;
    ai = &h->ai;
    gun = &h->ai.gun;
    HierDraw(a);
    if (ai->state == 0x502 || ai->state == 0x300)
        RoverLaser(a);
    if (gun->active) {
        ofs.x = 0;
        ofs.y = 0.317f;
        ofs.z = 1.256f;
        node = &h->nodes[8];
        MatTransform(&ofs, node->matrix, &pos);
        GunfxDrawFlash(a, &pos);
    }
    if (gun->unk40) {
        ofs.x = 0;
        ofs.y = 0.317f;
        ofs.z = 1.256f;
        node = &h->nodes[8];
        MatTransform(&ofs, node->matrix, &pos2);
        GunfxDrawGlow(a, &pos2, gun);
    }
    return 0;
}

/* Shows every node and hides six meshes. */
// FUNCTION: ABH 0x419a40
int RoverInit(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    AI_CTRL *ai;
    GUNFX *gun;
    int i;

    h = a->hier;
    for (i = 0; i < h->nodeCount; i++) {
        node = &h->nodes[i];
        node->unk0C = 1;
        node->unk08 = 1.0f;
    }
    h->meshes[21].visible = 0;
    h->meshes[17].visible = 0;
    h->meshes[24].visible = 0;
    h->meshes[28].visible = 0;
    h->meshes[19].visible = 0;
    h->meshes[26].visible = 0;
    ai = &h->ai;
    gun = &h->ai.gun;
    GunfxInit(gun);
    AiSetState(ai, 1);
    return 0;
}

/* Falls apart. */
// FUNCTION: ABH 0x419b90
void RoverBreak(ACTOR *a, VEC3 *pos)
{
    HIER *h;
    AI_CTRL *ai;

    h = a->hier;
    ai = &h->ai;
    a->state = 4;
    AiSetState(ai, 0xE01);
    HierBreak(a, 4, 5);
    HierBreak(a, 3, 4);
    HierBreak(a, 1, 2);
    HierBreak(a, 8, 9);
    HierBreak(a, 9, 10);
    HierBreak(a, 14, 15);
    HierBreak(a, 2, 3);
    HierBreak(a, 10, 11);
    HierBreak(a, 11, 12);
    HierBreak(a, 7, 8);
    HierBreak(a, 6, 7);
    HierBreak(a, 5, 6);
    HierBreak(a, 0, 0);
    HierBreak(a, 12, 3);
    HierBreak(a, 13, 3);
    HierBreak(a, 15, 16);
    HierBreak(a, 16, 17);
    HierBreak(a, 18, 18);
    HierBreak(a, 20, 19);
    HierBreak(a, 22, 20);
    HierBreak(a, 23, 21);
    HierBreak(a, 25, 22);
    HierBreak(a, 27, 23);
    GunFireEnd(a);
    g_gunCount--;
}

/* Caught in a blast centred on p: breaks if a point 1 above its origin is
 * within radius. */
// FUNCTION: ABH 0x419dd0
int RoverHitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    VEC3 c;

    if (a->state != 1)
        return 0;
    c = a->pos;
    c.y = c.y + 1.0f;
    d = VecDist(&c, p);
    if (radius * 1.0f < d)
        return 0;
    RoverBreak(a, p);
    return 1;
}

/* Shot: weak spots (parts 5, 9 and 10) take more and set off a small
 * blast. */
// FUNCTION: ABH 0x419e90
int RoverTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    HIER *h;
    AI_CTRL *ai;
    float damage;

    damage = 0;
    h = a->hier;
    ai = &h->ai;
    PfxPlayHit(2, hit);
    SoundPlay3D(Unk4977F0(2) + 0x24, -1, 0, 1.0f, 1.0f, hit->pos);
    if (a->state != 1)
        return 0;
    damage = 0.15f;
    switch (hit->part) {
    case 5:
    case 9:
    case 10:
        BlastAdd(&hit->pos, 0.25f, 0, p);
        damage = 0.21f;
    }
    a->health = a->health - damage;
    if (a->health <= 0.0f) {
        BlastAdd(&hit->pos, 3.0f, 0, p);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        RoverBreak(a, &hit->pos);
    }
    return 0;
}

/* Past the first 25 and short of the last 40 keys of its path. */
// FUNCTION: ABH 0x41a060
int RoverInRange(ACTOR *a)
{
    if (a->pathT > 25.0f && a->pathEnd - 40.0f > a->pathT)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x41a0d0
int RoverUpdate(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    GUNFX *gun;
    AI_CTRL *ai;
    float step;
    VEC3 cam;
    VEC3 ofs;
    float t60;
    float t120;
    float fps;

    fps = CtowerRate();
    t60 = (unsigned int)(60.0f / fps);
    t120 = (unsigned int)(120.0f / fps);
    h = a->hier;
    ai = &h->ai;
    gun = &h->ai.gun;
    ai->timer++;
    CamGetPos(&cam);
    if (a->state == 1 && a->pathKeys) {
        if (PathUpdateSpeed(a)) {
            a->pathT = a->pathStart;
            ai->timer = 0;
        }
        if (a->pathSpeed > 0.0f) {
            /* the wheels */
            h->nodes[38].angOfs.x += 0.15f;
            h->nodes[32].angOfs.x += 0.15f;
            h->nodes[35].angOfs.x += 0.15f;
            h->nodes[43].angOfs.x += 0.15f;
            h->nodes[49].angOfs.x += 0.15f;
            h->nodes[46].angOfs.x += 0.15f;
        }
    }
    switch (ai->state) {
    case 1:
        g_gunCount++;
        RoverDrive(a);
        break;
    case 0x202:
        step = ai->timer * 0.0016666667f;
        a->pathSpeed -= step;
        if (a->pathSpeed < 0.0f) {
            a->pathSpeed = 0;
            AiSetState(ai, 0x502);
        }
        break;
    case 0x200:
        step = ai->timer * 0.0016666667f;
        a->pathSpeed = step + a->pathSpeed;
        if (a->pathSpeed > 0.16666667f)
            a->pathSpeed = 0.16666667f;
        RoverTrack(a);
        if (ai->timer >= t120 && RoverInRange(a) && GunCanFire(a)) {
            GunFireStart(a);
            GunFired(a);
            AiSetState(ai, 0x202);
        }
        break;
    case 0x502:
        gun->active = 1;
        RoverTrack(a);
        if (ai->timer >= gun->life)
            AiSetState(ai, 0x300);
        break;
    case 0x401:
        break;
    case 0x300:
        gun->active = 0;
        RoverTrack(a);
        a->prey = PlayerNextAlive(a);
        ofs.x = 0;
        ofs.y = -0.113f;
        ofs.z = 1.25f;
        node = &h->nodes[8];
        GunbaseFire(a, &ofs, node->matrix);
        SoundPlay3D(0xD5, -1, 0, 1.0f, 1.0f, a->pos);
        GunFireEnd(a);
        RoverDrive(a);
        break;
    case 0xE01:
        gun->active = 0;
        gun->unk40 = 0;
        if (ai->timer > 120)
            AiSetState(ai, 0xF01);
        break;
    case 0xF01:
        CtowerChildGone(a);
        ActorRemove(a);
    case 0xD01:
        break;
    default:
        DebugPrintf("rover_ai: bad ai state");
    }
    HierPose(a);
    return 0;
}
