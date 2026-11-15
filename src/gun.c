/*
 * gun.c - the player's guns: the rifle (unlimited, or counted ammo after
 * an ammo pickup), the flame unit and the grenade launcher with its
 * grenades (actor type 0x200FD), firing a shot at what the gun points at
 * and the aim ray from the screen cursor.
 *
 * Original object boundaries: functions 0x43CC50..0x43DEDF, .rdata
 * 0x511E58..0x511E87 (150.0, "projectile_find_vi failed", 99.0f).
 */
#include "abh.h"

// FUNCTION: ABH 0x43cc50
int GrenadeTouch(ACTOR *a, PLAYER *p, char *hit)
{
    return 0;
}

/* Whether the grenade has reached something it explodes on. */
// FUNCTION: ABH 0x43cc90
int GrenadeHit(ACTOR *a)
{
    ACTOR *o;
    VEC3 v;

    o = ActorFirst();
    while (o) {
        switch (o->type) {
        case 0x10000:
        case 0x10001:
        case 0x10002:
        case 0x10003:
        case 0x10007:
        case 0x1000D:
        case 0x10010:
        case 0x10011:
            if (Unk42A580(o, &a->pos, &a->vel))
                return 1;
            break;
        case 0x40004:
            v = o->pos;
            v.y += 3.0f;
            if (VecDist(&v, &a->pos) < 3.0f)
                return 1;
            break;
        case 0x40000:
            v = o->pos;
            v.y += 1.0f;
            if (VecDist(&v, &a->pos) < 2.0f)
                return 1;
            break;
        case 0x40001:
            v = o->pos;
            v.y += 1.0f;
            if (VecDist(&v, &a->pos) < 2.0f)
                return 1;
            break;
        case 0x40003:
            v = o->pos;
            v.y += 0.5f;
            if (VecDist(&v, &a->pos) < 1.0f)
                return 1;
            break;
        case 0x1000C:
            if (Unk42A580(o, &a->pos, &a->vel))
                return 1;
            break;
        case 0x1000F:
            if (Unk42A580(o, &a->pos, &a->vel))
                return 1;
            break;
        case 0x20061:
        case 0x20062:
        case 0x20063:
        case 0x20064:
        case 0x20065:
        case 0x20066:
        case 0x20067:
        case 0x20068:
        case 0x20069:
        case 0x2006A:
        case 0x2006B:
        case 0x2006C:
        case 0x2006D:
            /* v is whatever an earlier case left in it */
            if (VecDist(&v, &a->pos) < 0.5f)
                return 1;
            break;
        case 0x20007:
        case 0x2004E:
        case 0x20081:
        case 0x20082:
        case 0x200A6:
        case 0x200A7:
            v = o->pos;
            v.y += 1.5;
            if (VecDist(&v, &a->pos) < 1.5f)
                return 1;
            break;
        case 0x200E8:
            v = o->pos;
            v.y += 0.5;
            if (VecDist(&v, &a->pos) < 0.5f)
                return 1;
            break;
        }
        o = ActorNext(o);
    }
    return 0;
}

/* Explodes after 150 frames or on reaching something. */
// FUNCTION: ABH 0x43d200
int GrenadeUpdate(ACTOR *a)
{
    BLAST *b;

    PropMatrix(a);
    if (a->age > 150.0 || a->unk194 >= 1 || GrenadeHit(a)) {
        b = Unk4335D0(&a->pos, 3.0f, 1.0f, a->owner);
        b->unk2C = 1;
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        ActorRemove(a);
    }
    return 0;
}

// FUNCTION: ABH 0x43d320
int GrenadeInit(ACTOR *a)
{
    return 0;
}

// FUNCTION: ABH 0x43d350
int GrenadeHitTest(ACTOR *a, VEC3 *p, float radius)
{
    return 0;
}

/* Grenade launcher pickup: five grenades. */
// FUNCTION: ABH 0x43d390
int GrenadeGive(PLAYER *p)
{
    GUN *g;

    g = &p->guns[2];
    g->type = 2;
    g->unk0C = 9999999;
    g->unk14 = 0;
    g->unk10 = 1;
    g->ammo = 5.0f;
    g->unk08 = 0;
    return 0;
}

/* Lobs a grenade at the point aimed at, trying ever steeper and then
 * flatter launch angles. */
// FUNCTION: ABH 0x43d420
int GrenadeFire(PLAYER *p)
{
    ACTOR *a;
    GUN *g;
    VEC3 cam;
    VEC3 camVel;
    VEC3 to;
    VEC3 vel;

    g = &p->guns[2];
    if (g->ammo <= 0.0f)
        return 0;
    g->ammo -= 1.0f;
    a = ActorAlloc(0x200FD);
    if (!a)
        return 0;
    p->stats[5]++;
    a->unk00C = -1;
    a->def = 0;
    CamGetPos(&cam);
    CamGetVel(&camVel);
    a->pos.x = p->gunPos.x;
    a->pos.y = p->gunPos.y;
    a->pos.z = p->gunPos.z;
    a->ang.x = 0;
    a->ang.y = 0;
    a->ang.z = 0;
    a->state = 1;
    if (1) {
        to.x = p->shot.pos.x - cam.x;
        to.y = p->shot.pos.y - cam.y;
        to.z = p->shot.pos.z - cam.z;
        if (!BallisticByRelAngle(&g_unkA05728.x, &to.x, 0.2617994f, 0.005f, &a->vel.x)
            && !BallisticByRelAngle(&g_unkA05728.x, &to.x, 0.5235988f, 0.005f, &a->vel.x)
            && !BallisticByRelAngle(&g_unkA05728.x, &to.x, 0.7853982f, 0.005f, &a->vel.x)
            && !BallisticByRelAngle(&g_unkA05728.x, &to.x, -0.2617994f, 0.005f, &a->vel.x)
            && !BallisticByRelAngle(&g_unkA05728.x, &to.x, -0.5235988f, 0.005f, &a->vel.x)) {
            BallisticByRelAngle(&g_unkA05728.x, &to.x, -0.7853982f, 0.005f, &a->vel.x);
            DebugPrintf("projectile_find_vi failed");
        }
    } else {
        memcpy(&a->vel, &p->aimDir, sizeof(VEC3));
        VecSetLength(&a->vel.x, 0.18f);
        a->vel.y += 0.07f;
        a->vel.x = camVel.x + a->vel.x;
        a->vel.y = camVel.y + a->vel.y;
        a->vel.z = camVel.z + a->vel.z;
    }
    if (g_unk7163824) {
        CamGetVel(&vel);
        a->vel.x = vel.x + a->vel.x;
        a->vel.y = vel.y + a->vel.y;
        a->vel.z = vel.z + a->vel.z;
    }
    a->unk140 = 0;
    a->gravity = -0.005f;
    a->unk148 = 0;
    a->unk158 = 0.01f;
    a->unk160 = 0.01f;
    a->moving = 1;
    a->unk194 = 0;
    a->onTouch = GrenadeTouch;
    a->onUpdate = (void (*)(ACTOR *))GrenadeUpdate;
    a->onInit = GrenadeInit;
    a->onHitTest = GrenadeHitTest;
    if (a->onInit)
        a->onInit(a);
    a->owner = p;
    return 1;
}

/* Rifle ammo pickup: a full counted magazine. */
// FUNCTION: ABH 0x43d8f0
int GunAddAmmo(PLAYER *p)
{
    GUN *g;

    g = &p->guns[0];
    switch (g->type) {
    case 1:
        g->ammo += 100.0f;
        if (g->ammo > 99.0f)
            g->ammo = 99.0f;
        break;
    case 0:
        GunRifleCounted(p);
        g->ammo = 99.0f;
        break;
    }
    return 0;
}

// FUNCTION: ABH 0x43d9b0
int GunRifleCounted(PLAYER *p)
{
    GUN *g;

    g = &p->guns[0];
    g->type = 1;
    g->unk0C = 6;
    g->unk10 = 600;
    g->unk14 = 0;
    g->unk08 = 0;
    g->ammo = 0;
    return 0;
}

/* The counted ammo ran out: back to the unlimited rifle. */
// FUNCTION: ABH 0x43da40
int GunRifleUnlimited(PLAYER *p)
{
    GUN *g;

    g = &p->guns[0];
    g->type = 0;
    g->unk0C = 9999999;
    g->unk10 = 1;
    g->unk14 = 0;
    g->ammo = 6.0f;
    g->unk08 = 0;
    SoundPlay3D(0xB, p->id + 1, 0, 1.0f, 1.0f, g_listenerPos);
    return 0;
}

/* Fires the rifle at what it points at (PLAYER.shot) and draws the
 * tracer. */
// FUNCTION: ABH 0x43db20
int GunShoot(PLAYER *p)
{
    ACTOR *a;
    GUN *g;

    g = &p->guns[0];
    switch (g->type) {
    case 1:
        CamShake(0.006981317f);
        g->ammo -= 1.0f;
        g->unk08 = 0;
        if (g->ammo <= 0.0f)
            GunRifleUnlimited(p);
        break;
    case 0:
        g->unk08 = 0;
        break;
    }
    g->unk04 = 1;
    p->stats[3]++;
    if (p->shot.actor) {
        p->shot.unk1C = 1;
        switch (p->shot.kind) {
        case 2:
            p->stats[4]++;
            a = p->shot.actor;
            if (a->onTouch)
                a->onTouch(a, p, (char *)&p->shot);
            break;
        case 1:
            Unk4377E0(2, (char *)&p->shot);
            break;
        case 3:
            Unk4387C0((char *)&p->shot);
            break;
        }
        Unk436CB0(&p->gunPos, &p->aimDir, p->shot.dist);
    } else {
        Unk436CB0(&p->gunPos, &p->aimDir, 60.0f);
    }
    return 0;
}

/* The shot ray through the cursor, from the near plane to depth 50. */
// FUNCTION: ABH 0x43dd40
void GunAim(PLAYER *p)
{
    p->cursor.z = 0;
    CamScreenToWorld(&p->cursor, &p->gunPos);
    p->cursor.z = 50.0f;
    CamScreenToWorld(&p->cursor, &p->aimEnd);
    p->aimDir.x = p->aimEnd.x - p->gunPos.x;
    p->aimDir.y = p->aimEnd.y - p->gunPos.y;
    p->aimDir.z = p->aimEnd.z - p->gunPos.z;
    VecNormalize(&p->aimDir.x);
}

/* Flame unit reset. */
// FUNCTION: ABH 0x43de50
int GunFlamerReset(PLAYER *p)
{
    GUN *g;

    g = &p->guns[1];
    g->type = 4;
    g->unk0C = 9999999;
    g->unk14 = 0;
    g->unk10 = 1;
    g->ammo = 15.0f;
    g->unk08 = 0;
    return 0;
}
