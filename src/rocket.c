/*
 * rocket.c - the player's homing rockets (actor type 0x2003D).
 *
 * A rocket flies along a cubic Bezier curve from the player's side of the
 * screen to the point aimed at. When the player had a target locked, the
 * end point follows that target. At the end of the curve it explodes.
 */
#include "abh.h"
#include <string.h>

#define ACTOR_ROCKET 0x2003D

/* Unreferenced. */
// FUNCTION: ABH 0x46a660
int Bezier2(VEC3 *p0, VEC3 *p1, VEC3 *p2, float t, VEC3 *out)
{
    float a;
    float b;
    float c;

    a = (1.0f - t) * (1.0f - t);
    b = 2.0f * t * (1.0f - t);
    c = t * t;
    out->x = a * p0->x + b * p1->x + c * p2->x;
    out->y = a * p0->y + b * p1->y + c * p2->y;
    out->z = a * p0->z + b * p1->z + c * p2->z;
    return 0;
}

// FUNCTION: ABH 0x46a760
int Bezier3(VEC3 *p0, VEC3 *p1, VEC3 *p2, VEC3 *p3, float t, VEC3 *out)
{
    float a;
    float b;
    float c;
    float d;
    float u;

    a = (u = 1.0f - t) * u * u;
    b = 3.0f * t * u * u;
    c = 3.0f * t * t * u;
    d = t * t * t;
    out->x = a * p0->x + b * p1->x + c * p2->x + d * p3->x;
    out->y = a * p0->y + b * p1->y + c * p2->y + d * p3->y;
    out->z = a * p0->z + b * p1->z + c * p2->z + d * p3->z;
    return 0;
}

/* Called by ActorRemove: rockets homing on the removed actor fly on. */
// FUNCTION: ABH 0x46a8a0
void RocketsForget(ACTOR *gone)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->type == ACTOR_ROCKET && a->target == gone)
            a->target = 0;
        a = ActorNext(a);
    }
}

/* Smoke trail. */
// FUNCTION: ABH 0x46a930
int RocketEffect(ACTOR *a)
{
    LIGHT fx;

    memset(&fx, 0, sizeof(fx));
    fx.pos.x = a->pos.x;
    fx.pos.y = a->pos.y;
    fx.pos.z = a->pos.z;
    fx.color.x = 0.9f;
    fx.color.y = 0.9f;
    fx.color.z = 0.5f;
    fx.flags = LIGHT_POINT;
    fx.range = 3.0f;
    fx.end = 0;
    LightAdd(&fx);
    return 0;
}

// FUNCTION: ABH 0x46aa00
int RocketTouch(ACTOR *a, PLAYER *p, char *hit)
{
    return 0;
}

/* Unreferenced. */
// FUNCTION: ABH 0x46aa40
int RocketHitAliens(ACTOR *a)
{
    ACTOR *b;

    b = ActorFirst();
    while (b) {
        switch (b->type) {
        case 0x10000:
        case 0x10001:
        case 0x10002:
            if (Unk42A580(b, &a->pos, &a->vel))
                return 1;
            break;
        }
        b = ActorNext(b);
    }
    return 0;
}

// FUNCTION: ABH 0x46aaf0
int RocketUpdate(ACTOR *a)
{
    int r;
    VEC3 old;
    BLAST *blast;
    ACTOR *t;
    float m[16];

    old.x = a->pos.x;
    old.y = a->pos.y;
    old.z = a->pos.z;
    if (a->target) {
        t = a->target;
        MatFromAnglesPosScale(m, &t->ang, &t->pos, t->scale);
        MatTransform(&a->targetOfs, m, &a->bez[3]);
    }
    Bezier3(&a->bez[0], &a->bez[1], &a->bez[2], &a->bez[3], a->bezT, &a->pos);
    a->bezT += a->bezStep;
    if (a->bezT > 1.0f) {
        blast = Unk4335D0(&a->pos, 3.0f, 1.0f, a->owner);
        blast->unk2C = 1;
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        ActorRemove(a);
        return 0;
    }
    a->vel.x = a->pos.x - old.x;
    a->vel.y = a->pos.y - old.y;
    a->vel.z = a->pos.z - old.z;
    PropMatrix(a);
    r = Unk4977F0(100);
    if (r < 45)
        Unk437560(4, &a->pos, &a->ang);
    else if (r < 90)
        Unk437560(5, &a->pos, &a->ang);
    else
        Unk437560(6, &a->pos, &a->ang);
    return 0;
}

// FUNCTION: ABH 0x46adb0
int RocketInit(ACTOR *a)
{
    return 0;
}

// FUNCTION: ABH 0x46ade0
int RocketHitTest(ACTOR *a, VEC3 *p, float radius)
{
    return 0;
}

/* Rocket launcher pickup: five rockets. */
// FUNCTION: ABH 0x46ae20
int RocketGive(PLAYER *p)
{
    WEAPON *w;

    w = &p->weapon;
    w->type = 6;
    w->ammo = 9999999;
    w->unk14 = 0;
    w->unk10 = 1;
    w->rockets = 5.0f;
    w->unk08 = 0;
    return 0;
}

// FUNCTION: ABH 0x46aeb0
int RocketFire(PLAYER *p)
{
    ACTOR *a;
    WEAPON *w;
    VEC3 unk;
    VEC3 dir;
    float dist;
    VEC3 side;
    VEC3 up;
    ACTOR *t;
    float m[16];
    VEC3 ang;
    VEC3 v;

    w = &p->weapon;
    if (w->rockets <= 0.0f)
        return 0;
    w->rockets -= 1.0f;
    a = ActorAlloc(ACTOR_ROCKET);
    if (!a)
        return 0;
    p->stats[6]++;
    a->unk00C = -1;
    a->def = 0;
    CamGetPos(&unk);
    a->pos.x = p->gunPos.x + p->aimDir.x;
    a->pos.y = p->gunPos.y + p->aimDir.y;
    a->pos.z = p->gunPos.z + p->aimDir.z;
    a->ang.x = 0;
    a->ang.y = 0;
    a->ang.z = 0;
    a->state = 1;
    dir.x = p->aimDir.x;
    dir.y = p->aimDir.y;
    dir.z = p->aimDir.z;
    DirToAngles(&a->ang, &dir);
    a->onTouch = RocketTouch;
    a->onUpdate = (void (*)(ACTOR *))RocketUpdate;
    a->onInit = RocketInit;
    a->onHitTest = RocketHitTest;
    a->onEffect = RocketEffect;
    if (a->onInit)
        a->onInit(a);
    a->owner = p;

    /* Launch from the player's side of the screen. */
    if (p->id == 0) {
        a->bez[0].x = 120.00001f;
        a->bez[0].y = 630.0f;
        a->bez[0].z = 1.5f;
        VecCross(&side, (VEC3 *)g_axisY, &p->aimDir);
    } else {
        a->bez[0].x = 680.0f;
        a->bez[0].y = 630.0f;
        a->bez[0].z = 1.5f;
        VecCross(&side, &p->aimDir, (VEC3 *)g_axisY);
    }
    if (FAbs(p->aimDir.x) > FAbs(p->aimDir.z))
        VecCross(&up, (VEC3 *)g_axisZ, &p->aimDir);
    else
        VecCross(&up, (VEC3 *)g_axisX, &p->aimDir);
    if (up.y < 0.0f) {
        up.x = -up.x;
        up.y = -up.y;
        up.z = -up.z;
    }
    CamScreenToWorld(&a->bez[0], &a->bez[0]);
    a->bez[3].x = p->lockPos.x;
    a->bez[3].y = p->lockPos.y;
    a->bez[3].z = p->lockPos.z;
    a->bez[1].x = 0.6666f * a->bez[0].x + 0.3333f * a->bez[3].x;
    a->bez[1].y = 0.6666f * a->bez[0].y + 0.3333f * a->bez[3].y;
    a->bez[1].z = 0.6666f * a->bez[0].z + 0.3333f * a->bez[3].z;
    a->bez[2].x = 0.3333f * a->bez[0].x + 0.6666f * a->bez[3].x;
    a->bez[2].y = 0.3333f * a->bez[0].y + 0.6666f * a->bez[3].y;
    a->bez[2].z = 0.3333f * a->bez[0].z + 0.6666f * a->bez[3].z;
    dist = VecDist(&a->bez[0], &a->bez[3]);
    if (dist > 0.0f) {
        VecSetLength(&up.x, dist * 0.1f);
        VecSetLength(&side.x, dist * 0.05f);
    }
    if (p->id == 0)
        a->bez[1].x = 120.00001f;
    else
        a->bez[1].x = 680.0f;
    a->bez[1].y = 300.0f - dist / 100.0f;
    a->bez[1].z = dist * 0.333f + 1.5f;
    CamScreenToWorld(&a->bez[1], &a->bez[1]);
    a->bez[2].x += 0.5f * side.x + 0.5f * up.x;
    a->bez[2].y += 0.5f * side.y + 0.5f * up.y;
    a->bez[2].z += 0.5f * side.z + 0.5f * up.z;
    a->bezT = 0;
    if (dist > 0.0f)
        a->bezStep = 0.2f / dist;
    if (a->bezStep > 0.05f)
        a->bezStep = 0.05f;

    if (p->lockState == 2) {
        t = p->lockTarget;
        a->target = t;
        MatFromAnglesPosScale(m, &t->ang, &t->pos, t->scale);
        MatRotateInv(&p->unk35C, m, &v);
        DirToAngles(&ang, &v);
        v.x = p->lockPos.x - t->pos.x;
        v.y = p->lockPos.y - t->pos.y;
        v.z = p->lockPos.z - t->pos.z;
        MatRotateInv(&v, m, &v);
        a->targetOfs = v;
    } else {
        a->target = 0;
    }
    return 1;
}
