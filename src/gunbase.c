/*
 * gunbase.c - the gun base (hierarchy actor type 0x40001): a turret that
 * rises out of the ground, tracks the camera with its barrel (node 6),
 * paints a laser, flashes and fires, then sinks back when destroyed. Its AI
 * state machine is gunbase_ai; the state lives in HIER.ai.
 *
 * The muzzle-flash helpers (GunfxInit, GunfxDrawFlash, GunfxDrawGlow) and
 * the shot (GunbaseFire) are shared with the rover, the gun tripod, the
 * synth and the loader.
 *
 * Original object boundaries: functions 0x411530..0x4128BF, constants
 * 0x511474..0x5114A3 (floats only; the gunbase_ai string is pooled with
 * the APC's copy). It has no data.
 */
#include "abh.h"
#include <stdlib.h>
#include <string.h>

/* A shot from ofs in m: a flash of light, and a hit on the player if the
 * gun faces the camera. */
// FUNCTION: ABH 0x411530
void GunbaseFire(ACTOR *a, VEC3 *ofs, float *m)
{
    LIGHT l;
    VEC3 pos;
    VEC3 cam;
    float dot;

    MatTransform(ofs, m, &pos);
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
    CamGetDir(&cam);
    MatRotate((VEC3 *)g_axisZ, m, &pos);
    if ((dot = VecDot(&cam.x, &pos.x)) < -0.75f)
        ActorHitPlayer(a, 50.0f, 6);
}

/* Turns a node (its angle offsets angOfs) by up to step a frame so that ofs
 * in its matrix m points at the camera; ang is the actor's own rotation.
 * 1 once it does. */
// FUNCTION: ABH 0x411690
int GunbaseTrack(VEC3 *ang, float *m, VEC3 *ofs, float step, VEC3 *angOfs)
{
    VEC3 d;
    VEC3 to;
    VEC3 cam;
    float inv[16];
    VEC3 muz;

    MatrixFromEuler(inv, ang);
    MatInvert(inv);
    CamGetPos(&cam);
    MatTransform(ofs, m, &muz);
    d.x = cam.x - muz.x;
    d.y = cam.y - muz.y;
    d.z = cam.z - muz.z;
    MatTransform(&d, inv, &d);
    VecNormalize(&d.x);
    DirToAngles(&to, &d);
    Approach(&angOfs->z, to.z, step);
    if (Approach(&angOfs->x, to.x, step) && Approach(&angOfs->y, to.y, step))
        return 1;
    return 0;
}

/* The aiming laser, len long from ofs in m, and a flare at its start when it
 * looks into the camera. */
// FUNCTION: ABH 0x4117c0
void GunbaseLaser(VEC3 *ofs, float len, float *m)
{
    VEC3 muz;
    VEC3 end;
    VEC3 cam;
    float dot;

    MatTransform(ofs, m, &muz);
    end.x = 0;
    end.y = 0;
    end.z = len;
    MatRotate(&end, m, &end);
    end.x = end.x + muz.x;
    end.y = end.y + muz.y;
    end.z = end.z + muz.z;
    DrawLine3D(&muz, &end, 0.7f, g_unk520E18);
    CamGetDir(&cam);
    MatRotate((VEC3 *)g_axisZ, m, &end);
    if ((dot = VecDot(&cam.x, &end.x)) < -0.75f) {
        dot = (0.75f + dot) * -4.0f;
        DrawBillboard(&g_sprites[15], 1, &muz, 0, dot * 0.5f,
                      ((int)(dot * 255.0f) & 0xFF) << 24 | 0xFFFFFF);
    }
}

/* Shakes the barrel while it fires. */
// FUNCTION: ABH 0x411920
int GunbaseShake(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;

    h = a->hier;
    node = &h->nodes[6];
    node->posOfs.x = RandRange(-0.05f, 0.05f);
    return 0;
}

// FUNCTION: ABH 0x4119a0
int GunbaseDraw(ACTOR *a)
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
        ofs.x = 0;
        ofs.y = -0.468f;
        ofs.z = -0.04f;
        node = &h->nodes[6];
        if (!gun->unk40)
            GunbaseLaser(&ofs, 20.0f, node->matrix);
    }
    if (gun->active && ai->state == 0x502) {
        ofs.x = 0;
        ofs.y = -0.112f;
        ofs.z = 1.298f;
        node = &h->nodes[6];
        MatTransform(&ofs, node->matrix, &pos);
        GunfxDrawFlash(a, &pos);
    }
    if (gun->unk40 && ai->state == 0x502) {
        ofs.x = 0;
        ofs.y = -0.112f;
        ofs.z = 1.298f;
        node = &h->nodes[6];
        MatTransform(&ofs, node->matrix, &pos);
        GunfxDrawGlow(a, &pos, gun);
        GunbaseShake(a);
    }
    return 0;
}

/* Bursts out of the ground. */
// FUNCTION: ABH 0x411b70
int GunbaseInit(ACTOR *a)
{
    HIER *h;
    HIER_NODE *node;
    GUNFX *gun;
    AI_CTRL *ai;
    VEC3 pos;
    int r;

    h = a->hier;
    ai = &h->ai;
    gun = &h->ai.gun;
    ai->unk134 = 0;
    GunfxInit(gun);
    h->ai.state = 1;
    pos.x = a->pos.x;
    pos.y = a->pos.y + 2.0f;
    pos.z = a->pos.z;
    node = &h->nodes[6];
    node->angOfs.y = 0.5235988f;
    node->angOfs.x = 1.0471976f;
    PfxPlay(9, &pos, &a->ang);
    r = rand() % 2;
    SoundPlay3D(r + 0xD6, -1, 0, 1.0f, 1.0f, a->pos);
    return 0;
}

/* Destroyed: a blast, and the barrel breaks off. */
// FUNCTION: ABH 0x411cd0
void GunbaseBreak(ACTOR *a, VEC3 *pos)
{
    HIER *h;
    AI_CTRL *ai;

    h = a->hier;
    ai = &h->ai;
    a->state = 4;
    BlastAdd(pos, 3.0f, 0, 0);
    SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
    HierBreak(a, 3, 3);
    AiSetState(ai, 0xE01);
    GunFireEnd(a);
    g_gunCount--;
}

/* Caught in a blast centred on p: breaks if a point 1 above its origin is
 * within three times radius. */
// FUNCTION: ABH 0x411de0
int GunbaseHitTest(ACTOR *a, VEC3 *p, float radius)
{
    float d;
    VEC3 c;

    if (a->state != 1)
        return 0;
    c = a->pos;
    c.y = c.y + 1.0f;
    d = VecDist(&c, p);
    if (radius * 3.0f < d)
        return 0;
    GunbaseBreak(a, p);
    return 1;
}

/* Shot: part 3 is the weak spot. */
// FUNCTION: ABH 0x411ea0
int GunbaseTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    HIER *h;
    HIER_NODE *node;
    AI_CTRL *ai;

    h = a->hier;
    ai = &h->ai;
    PfxPlayHit(2, hit);
    SoundPlay3D(Unk4977F0(2) + 0x24, -1, 0, 1.0f, 1.0f, hit->pos);
    if (a->state != 1)
        return 0;
    switch (hit->part) {
    case 3:
        BlastAdd(&hit->pos, 0.25f, 0, 0);
        a->health -= 0.17f;
        node = &h->nodes[6];
        break;
    default:
        a->health -= 0.07f;
    }
    if (a->health <= 0.0f)
        GunbaseBreak(a, &hit->pos);
    return 0;
}

// FUNCTION: ABH 0x412010
void GunfxInit(GUNFX *g)
{
    g->active = 0;
    g->life = 150;
    g->unk24 = 200.0f;
    g->unk28 = 200.0f;
    g->flicker = 0;
    g->flicker2 = 0;
    g->unk40 = 0;
    g->unk48 = 0.6f;
    g->wobble = 0;
    g->angle = 0;
    g->size = 1.0f;
}

/* The muzzle flash at pos while the gun charges: a growing, spinning flare
 * that flickers in the last second, with the glow (GUNFX.unk40) in the last
 * half second. */
// FUNCTION: ABH 0x4120d0
void GunfxDrawFlash(ACTOR *a, VEC3 *pos)
{
    HIER *h;
    AI_CTRL *ai;
    GUNFX *gun;

    h = a->hier;
    ai = &h->ai;
    gun = &h->ai.gun;
    gun->unk40 = 0;
    if (ai->timer == gun->life - 30)
        SoundPlay3D(0xD5, -1, 0, 1.0f, 1.0f, a->pos);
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

// FUNCTION: ABH 0x412360
void GunfxDrawGlow(ACTOR *a, VEC3 *pos, GUNFX *g)
{
    DrawBillboard(&g_sprites[12], 1, pos, g->wobble, g->unk48, 0x99FFFFFF);
}

// FUNCTION: ABH 0x4123d0
int GunbaseUpdate(ACTOR *a)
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
        /* rising out of the ground */
        ai->unk134++;
        if (ai->unk134 <= 35) {
            a->ang.y += 0.182f;
            a->pos.y += 0.073;
        } else if (ai->unk134 <= 65) {
            a->ang.y -= 0.0029f;
            a->pos.y -= 0.0014;
        } else if (ai->unk134 <= 80) {
            a->pos.y += 0.004;
        } else {
            g_gunCount++;
            ai->unk134 = 0;
            AiSetState(ai, 0x202);
        }
        break;
    case 0x200:
        if (ai->timer >= 1) {
            gun->active = 1;
            AiSetState(ai, 0x502);
        }
        break;
    case 0x202:
        if (GunCanFire(a)) {
            GunFireStart(a);
            GunFired(a);
            AiSetState(ai, 0x200);
        }
        break;
    case 0x502:
        ofs.x = 0;
        ofs.y = -0.468f;
        ofs.z = -0.04f;
        node = &h->nodes[6];
        gun->active = 1;
        if (GunbaseTrack(&a->ang, node->matrix, &ofs, 0.034906585f, &node->angOfs)
            && ai->timer >= gun->life)
            AiSetState(ai, 0x300);
        break;
    case 0x300:
        ofs.x = 0;
        ofs.y = -0.468f;
        ofs.z = -0.04f;
        node = &h->nodes[6];
        node->posOfs.x = 0;
        node->posOfs.y = 0;
        node->posOfs.z = 0;
        gun->active = 0;
        GunbaseTrack(&a->ang, node->matrix, &ofs, 0.034906585f, &node->angOfs);
        a->prey = PlayerNextAlive(a);
        ofs.x = 0;
        ofs.y = -0.113f;
        ofs.z = 1.25f;
        GunbaseFire(a, &ofs, node->matrix);
        GunFireEnd(a);
        AiSetState(ai, 0x205);
        break;
    case 0x205:
        if (ai->timer > 30)
            AiSetState(ai, 0x202);
        break;
    case 0xE01:
        /* sinking back */
        gun->active = 0;
        gun->unk40 = 0;
        if (ai->timer > 15) {
            a->ang.y -= 0.182f;
            a->pos.y -= 0.073;
            if (ai->timer > 60)
                AiSetState(ai, 0xF01);
        }
        break;
    case 0xF01:
        CtowerChildGone(a);
        ActorRemove(a);
        break;
    case 0xD01:
        break;
    default:
        DebugPrintf("gunbase_ai: bad ai state");
    }
    HierPose(a);
    return 0;
}
