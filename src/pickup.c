/*
 * pickup.c - power-up actors (actor types 0x200A9..0x200AC, 0x20141):
 * spawning, the bob/spin animation, collection by a player.
 *
 * Original object boundaries: functions 0x464E50..0x465E06, float
 * constants 0x5130F0..0x5130F4. Its one variable (g_pickupSound) is in the
 * game block and defined in game.c for now.
 */
#include "abh.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// FUNCTION: ABH 0x464e50
int PickupInit(ACTOR *a)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    inst->model->mode = 0xB0E;
    inst->model->bind = MeshBindPowerup;
    a->state = 1;
    inst->timer = 0;
    return 0;
}

// FUNCTION: ABH 0x464ee0
int PickupSparkle(ACTOR *a)
{
    LIGHT fx;

    memset(&fx, 0, sizeof(fx));
    fx.pos.x = a->pos.x;
    fx.pos.y = a->pos.y;
    fx.pos.z = a->pos.z;
    fx.color.x = 0;
    fx.color.y = 255.0f;
    fx.color.z = 0;
    fx.flags = LIGHT_POINT;
    fx.range = 10.0f;
    fx.end = 0;
    LightAdd(&fx);
    return 0;
}

/* State 1: spin and pulse. State 2 (collected): shrink, then go away. */
// FUNCTION: ABH 0x464fb0
void PickupAnimate(ACTOR *a)
{
    float s;

    switch (a->state) {
    case 1:
        s = a->age * 0.10471976f;
        s = FAbs(cos(s)) * 0.1f;
        a->ang.y = a->ang.y + 0.034906585f;
        a->scale[0] = 1.0f + s;
        a->scale[1] = 1.0f + s;
        a->scale[2] = 1.0f + s;
        break;
    case 2:
        a->scale[0] = a->scale[0] * 0.95f;
        a->scale[1] = a->scale[1] * 0.95f;
        a->scale[2] = a->scale[2] * 0.95f;
        if (a->age > 120)
            ActorRemove(a);
        break;
    }
    PropMatrix(a);
}

// FUNCTION: ABH 0x465120
void PickupUpdate(ACTOR *a)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    inst->timer++;
    switch (a->state) {
    case 1:
        if (g_gameMode == 4 && inst->timer > 45 && inst->timer < 65) {
            a->moving = 0;
            a->unk140 = 0;
            a->gravity = 0;
            a->unk148 = 0;
            a->vel.x = 0;
            a->vel.y = 0;
            a->vel.z = 0;
        }
        if (inst->timer > 480) {
            a->state = 2;
            a->age = 0;
        }
        break;
    }
    PickupAnimate(a);
    PropMatrix(a);
}

// FUNCTION: ABH 0x465280
int PickupTouch(ACTOR *a, PLAYER *p, char *hit)
{
    int sounds[3] = { 0x9B, 0xA8, 0xAF };

    if (a->state != 1)
        return 0;
    g_pickupSound++;
    if (g_pickupSound >= 3)
        g_pickupSound = 0;
    a->state = 2;
    a->age = 0;
    switch (a->type) {
    case 0x200A9:
        p->stats[13]++;
        GunAddAmmo(p);
        SoundPlay3D(0xA2, -1, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    case 0x200AA:
        p->stats[14]++;
        GrenadeGive(p);
        SoundPlay3D(0xA4, -1, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    case 0x200AC:
        p->stats[15]++;
        RocketGive(p);
        SoundPlay3D(0xAD, -1, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    case 0x200AB:
        p->stats[17]++;
        PlayerHeal(p, 0.25f);
        SoundPlay3D(sounds[g_pickupSound], -1, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    case 0x20141:
        p->stats[16]++;
        FlameAddFuel(p);
        SoundPlay3D(0xAB, -1, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    }
    PlayerScore(p, 18);
    PopupAdd(p, a->type, (VEC3 *)(hit + 0x2C));
    return 0;
}

// FUNCTION: ABH 0x4656b0
int PickupSpawn(int type, float *pos, int unused)
{
    ACTOR *a;

    a = ActorAlloc(type);
    if (!a)
        return 0;
    a->unk00C = -1;
    a->def = &g_spawnNone;
    a->pos.x = pos[0];
    a->pos.y = pos[1];
    a->pos.z = pos[2];
    a->onDraw = PickupDraw;
    a->onUpdate = PickupUpdate;
    a->onTouch = PickupTouch;
    a->onInit = PickupInit;
    if (a->onInit)
        a->onInit(a);
    return 1;
}

/* Spawns a pickup at 'pos' and throws it towards the player. */
// FUNCTION: ABH 0x4657d0
int PickupToss(int type, int unused, VEC3 pos)
{
    VEC3 target;
    VEC3 dir;
    ACTOR *a;

    a = ActorAlloc(type);
    if (!a)
        return 0;
    a->unk00C = -1;
    a->def = &g_spawnNone;
    a->pos = pos;
    a->onDraw = PickupDraw;
    a->onUpdate = PickupUpdate;
    a->onTouch = PickupTouch;
    a->onInit = PickupInit;
    CamGetPos(&target);
    dir.x = target.x - a->pos.x;
    dir.y = 0;
    dir.z = target.z - a->pos.z;
    VecSetLength(&dir.x, 0.02f);
    a->vel.x = dir.x;
    a->vel.y = 0.13f;
    a->vel.z = dir.z;
    a->gravity = -0.005f;
    a->unk194 = 0;
    a->moving = 1;
    a->pos.y = a->pos.y + 0.5f;
    if (a->onInit)
        a->onInit(a);
    return 1;
}

// FUNCTION: ABH 0x465990
int PickupTossForward(int type, int unused, VEC3 pos)
{
    VEC3 target;
    VEC3 dir;
    ACTOR *a;

    a = ActorAlloc(type);
    if (!a)
        return 0;
    a->unk00C = -1;
    a->def = &g_spawnNone;
    a->pos = pos;
    a->onDraw = PickupDraw;
    a->onUpdate = PickupUpdate;
    a->onTouch = PickupTouch;
    a->onInit = PickupInit;
    CamGetPos(&target);
    dir.x = target.x - a->pos.x * 0.5;
    dir.y = 0;
    dir.z = -1.0f;
    VecSetLength(&dir.x, 0.02f);
    a->vel.x = dir.x;
    a->vel.y = 0.13f;
    a->vel.z = dir.z;
    a->gravity = -0.005f;
    a->unk194 = 0;
    a->moving = 1;
    a->pos.y = a->pos.y + 0.5f;
    if (a->onInit)
        a->onInit(a);
    return 1;
}

// FUNCTION: ABH 0x465b50
DROP *DropPick(DROP *table)
{
    int r;

    r = rand() % 100;
    while (r > table->chance)
        table++;
    return table;
}

/* Draws the pickup model twice, crossed, each spinning. */
// FUNCTION: ABH 0x465bc0
int PickupDraw(ACTOR *a)
{
    VEC3 ang;
    float view[16];
    float m[16];
    float *base;
    MODEL *model;

    PropDraw(a);
    base = a->inst.matrix;
    a->spin[0] = a->spin[0] - 0.17453294f;
    a->spin[1] = a->spin[1] - 0.17453294f;
    ang.x = a->spin[0];
    ang.y = 0;
    ang.z = 0;
    MatrixFromEuler(m, &ang);
    MatMul(base, m, m);
    MatMul(g_viewMatrix, m, view);
    model = ModelGet(0x20136);
    GlLoadMatrix(view);
    ModelDraw(model);
    ang.x = a->spin[1];
    ang.y = 1.5707964f;
    ang.z = 0;
    MatrixFromEuler(m, &ang);
    MatMul(base, m, m);
    MatMul(g_viewMatrix, m, view);
    GlLoadMatrix(view);
    ModelDraw(model);
    return 0;
}

// FUNCTION: ABH 0x465d80
int PickupsRemove(void)
{
    int count;
    ACTOR *a;

    count = 0;
    a = ActorFirst();
    while (a) {
        switch (a->type) {
        case 0x200A9:
        case 0x200AA:
        case 0x200AB:
        case 0x200AC:
        case 0x20141:
            ActorRemove(a);
            count++;
            break;
        }
        a = ActorNext(a);
    }
    return count;
}
