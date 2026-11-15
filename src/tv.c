/*
 * tv.c - animated screens: up to 64 textured quads showing frames from
 * tv.tga, placed by the monitor props (spawn.c) and the monitor walls of
 * the special events (special.c), riding on their prop's matrix when they
 * have one. A shot breaks a screen with a spark sound and a small blast.
 *
 * Original object boundaries: functions 0x438760..0x43943F, .rdata "tv.tga"
 * 0x511D88, .data 0x9AE278..0x9AF8A7 (65 frames, 10 animations), bss
 * 0x69B48E0..0x69B8C3F. Driven from the effects code at 0x4312B0..0x4316EB.
 */
#include "abh.h"
#include <string.h>

/* One screen, 0xE0 bytes. */
typedef struct TV {
    ACTOR *actor;                   /* 0x00: owner, for TvRemoveActor */
    ACTOR_INST *inst;               /* 0x04: matrix the screen rides on, or 0 */
    float hw, hh;                   /* 0x08: half width and height */
    int *anim;                      /* 0x10: first frame of the animation */
    int *frame;                     /* 0x14: current frame, -1 ends */
    int active;                     /* 0x18 */
    VEC3 pos;                       /* 0x1C: relative to inst */
    VEC3 ang;                       /* 0x28 */
    VTX0 verts[4];                  /* 0x34: world-space strip */
    VEC3 center;                    /* 0xD4 */
} TV;

/* Frames of tv.tga, 64x48 each. */
// GLOBAL: ABH 0x9ae278
IMAGE g_tvImages[65] = {
    { 0, 0, 64.0f, 48.0f, 0, 0, 0, 0, 0.000977f, 0.999023f, 0.124023f, 0.907227f },  /* 0 */
    { 0, 0, 64.0f, 48.0f, 0, 48.0f, 0, 0, 0.000977f, 0.905273f, 0.124023f, 0.813477f },  /* 1 */
    { 0, 0, 64.0f, 48.0f, 0, 96.0f, 0, 0, 0.000977f, 0.811523f, 0.124023f, 0.719727f },  /* 2 */
    { 0, 0, 64.0f, 48.0f, 0, 144.0f, 0, 0, 0.000977f, 0.717773f, 0.124023f, 0.625977f },  /* 3 */
    { 0, 0, 64.0f, 48.0f, 0, 192.0f, 0, 0, 0.000977f, 0.624023f, 0.124023f, 0.532227f },  /* 4 */
    { 0, 0, 64.0f, 48.0f, 0, 240.0f, 0, 0, 0.000977f, 0.530273f, 0.124023f, 0.438477f },  /* 5 */
    { 0, 0, 64.0f, 48.0f, 0, 288.0f, 0, 0, 0.000977f, 0.436523f, 0.124023f, 0.344727f },  /* 6 */
    { 0, 0, 64.0f, 48.0f, 0, 336.0f, 0, 0, 0.000977f, 0.342773f, 0.124023f, 0.250977f },  /* 7 */
    { 0, 0, 64.0f, 48.0f, 0, 384.0f, 0, 0, 0.000977f, 0.249023f, 0.124023f, 0.157227f },  /* 8 */
    { 0, 0, 64.0f, 48.0f, 0, 432.0f, 0, 0, 0.000977f, 0.155273f, 0.124023f, 0.063477f },  /* 9 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 0, 0, 0, 0.125977f, 0.999023f, 0.249023f, 0.907227f },  /* 10 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 48.0f, 0, 0, 0.125977f, 0.905273f, 0.249023f, 0.813477f },  /* 11 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 96.0f, 0, 0, 0.125977f, 0.811523f, 0.249023f, 0.719727f },  /* 12 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 144.0f, 0, 0, 0.125977f, 0.717773f, 0.249023f, 0.625977f },  /* 13 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 192.0f, 0, 0, 0.125977f, 0.624023f, 0.249023f, 0.532227f },  /* 14 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 240.0f, 0, 0, 0.125977f, 0.530273f, 0.249023f, 0.438477f },  /* 15 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 288.0f, 0, 0, 0.125977f, 0.436523f, 0.249023f, 0.344727f },  /* 16 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 336.0f, 0, 0, 0.125977f, 0.342773f, 0.249023f, 0.250977f },  /* 17 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 384.0f, 0, 0, 0.125977f, 0.249023f, 0.249023f, 0.157227f },  /* 18 */
    { 0, 0, 64.0f, 48.0f, 64.0f, 432.0f, 0, 0, 0.125977f, 0.155273f, 0.249023f, 0.063477f },  /* 19 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 0, 0, 0, 0.250977f, 0.999023f, 0.374023f, 0.907227f },  /* 20 */
    { 548.0f, 305.0f, 64.0f, 48.0f, 128.0f, 48.0f, 0, 0, 0.250977f, 0.905273f, 0.374023f, 0.813477f },  /* 21 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 96.0f, 0, 0, 0.250977f, 0.811523f, 0.374023f, 0.719727f },  /* 22 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 144.0f, 0, 0, 0.250977f, 0.717773f, 0.374023f, 0.625977f },  /* 23 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 192.0f, 0, 0, 0.250977f, 0.624023f, 0.374023f, 0.532227f },  /* 24 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 240.0f, 0, 0, 0.250977f, 0.530273f, 0.374023f, 0.438477f },  /* 25 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 288.0f, 0, 0, 0.250977f, 0.436523f, 0.374023f, 0.344727f },  /* 26 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 336.0f, 0, 0, 0.250977f, 0.342773f, 0.374023f, 0.250977f },  /* 27 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 384.0f, 0, 0, 0.250977f, 0.249023f, 0.374023f, 0.157227f },  /* 28 */
    { 0, 0, 64.0f, 48.0f, 128.0f, 432.0f, 0, 0, 0.250977f, 0.155273f, 0.374023f, 0.063477f },  /* 29 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 0, 0, 0, 0.375977f, 0.999023f, 0.499023f, 0.907227f },  /* 30 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 48.0f, 0, 0, 0.375977f, 0.905273f, 0.499023f, 0.813477f },  /* 31 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 96.0f, 0, 0, 0.375977f, 0.811523f, 0.499023f, 0.719727f },  /* 32 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 144.0f, 0, 0, 0.375977f, 0.717773f, 0.499023f, 0.625977f },  /* 33 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 192.0f, 0, 0, 0.375977f, 0.624023f, 0.499023f, 0.532227f },  /* 34 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 240.0f, 0, 0, 0.375977f, 0.530273f, 0.499023f, 0.438477f },  /* 35 */
    { 485.0f, 357.0f, 64.0f, 48.0f, 192.0f, 288.0f, 0, 0, 0.375977f, 0.436523f, 0.499023f, 0.344727f },  /* 36 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 336.0f, 0, 0, 0.375977f, 0.342773f, 0.499023f, 0.250977f },  /* 37 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 384.0f, 0, 0, 0.375977f, 0.249023f, 0.499023f, 0.157227f },  /* 38 */
    { 0, 0, 64.0f, 48.0f, 192.0f, 432.0f, 0, 0, 0.375977f, 0.155273f, 0.499023f, 0.063477f },  /* 39 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 0, 0, 0, 0.500977f, 0.999023f, 0.624023f, 0.907227f },  /* 40 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 48.0f, 0, 0, 0.500977f, 0.905273f, 0.624023f, 0.813477f },  /* 41 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 96.0f, 0, 0, 0.500977f, 0.811523f, 0.624023f, 0.719727f },  /* 42 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 144.0f, 0, 0, 0.500977f, 0.717773f, 0.624023f, 0.625977f },  /* 43 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 192.0f, 0, 0, 0.500977f, 0.624023f, 0.624023f, 0.532227f },  /* 44 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 240.0f, 0, 0, 0.500977f, 0.530273f, 0.624023f, 0.438477f },  /* 45 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 288.0f, 0, 0, 0.500977f, 0.436523f, 0.624023f, 0.344727f },  /* 46 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 336.0f, 0, 0, 0.500977f, 0.342773f, 0.624023f, 0.250977f },  /* 47 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 384.0f, 0, 0, 0.500977f, 0.249023f, 0.624023f, 0.157227f },  /* 48 */
    { 0, 0, 64.0f, 48.0f, 256.0f, 432.0f, 0, 0, 0.500977f, 0.155273f, 0.624023f, 0.063477f },  /* 49 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 0, 0, 0, 0.625977f, 0.999023f, 0.749023f, 0.907227f },  /* 50 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 48.0f, 0, 0, 0.625977f, 0.905273f, 0.749023f, 0.813477f },  /* 51 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 96.0f, 0, 0, 0.625977f, 0.811523f, 0.749023f, 0.719727f },  /* 52 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 144.0f, 0, 0, 0.625977f, 0.717773f, 0.749023f, 0.625977f },  /* 53 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 192.0f, 0, 0, 0.625977f, 0.624023f, 0.749023f, 0.532227f },  /* 54 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 240.0f, 0, 0, 0.625977f, 0.530273f, 0.749023f, 0.438477f },  /* 55 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 288.0f, 0, 0, 0.625977f, 0.436523f, 0.749023f, 0.344727f },  /* 56 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 336.0f, 0, 0, 0.625977f, 0.342773f, 0.749023f, 0.250977f },  /* 57 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 384.0f, 0, 0, 0.625977f, 0.249023f, 0.749023f, 0.157227f },  /* 58 */
    { 0, 0, 64.0f, 48.0f, 320.0f, 432.0f, 0, 0, 0.625977f, 0.155273f, 0.749023f, 0.063477f },  /* 59 */
    { 0, 0, 64.0f, 48.0f, 384.0f, 0, 0, 0, 0.750977f, 0.999023f, 0.874023f, 0.907227f },  /* 60 */
    { 0, 0, 64.0f, 48.0f, 384.0f, 48.0f, 0, 0, 0.750977f, 0.905273f, 0.874023f, 0.813477f },  /* 61 */
    { 0, 0, 64.0f, 48.0f, 384.0f, 96.0f, 0, 0, 0.750977f, 0.811523f, 0.874023f, 0.719727f },  /* 62 */
    { 0, 0, 64.0f, 48.0f, 384.0f, 144.0f, 0, 0, 0.750977f, 0.717773f, 0.874023f, 0.625977f },  /* 63 */
    { 0, 0, 64.0f, 48.0f, 384.0f, 192.0f, 0, 0, 0.750977f, 0.624023f, 0.874023f, 0.532227f },  /* 64 */
};

/* Frame lists, -1 terminated. TvInit rebases lists 1..9 onto their own
   frames in g_tvImages. Two sets of five: TvAdd picks the second in game
   mode 8. */
// GLOBAL: ABH 0x9aeea8
int g_tvAnims[10][64] = {
    { 0, 0, 0, 1, 1, 1, 2, 3, 3, 3, 4, 4, 4, 5, 6, 6, 6, -1 },
    { 0, 1, 0, 1, 2, 3, 2, 3, 4, 5, 4, 5, 6, 7, 6, 7, 8, 9, 8, 9, -1 },
    { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, -1 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 7, 7, -1 },
    { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, -1 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, -1 },
    { 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, -1 },
    { 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, -1 },
    { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 5, 5, 5, 5, 6, 6, 6, 6, 5, 5, 5, 5, 6, 6, 6, 6, -1 },
    { 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, -1 },
};

// GLOBAL: ABH 0x69b48e0
int g_tvNext;

// GLOBAL: ABH 0x69b5420
int g_tvCount;

// GLOBAL: ABH 0x69b5440
TV g_tvs[64];

// FUNCTION: ABH 0x438760
void TvRemove(TV *tv)
{
    if (tv->active) {
        tv->active = 0;
        g_tvCount--;
    }
}

/* HIT.kind 3: the shot hit a screen (GunShoot). */
// FUNCTION: ABH 0x4387c0
void TvShot(HIT *hit)
{
    TV *tv;

    tv = (TV *)hit->actor;
    TvRemove(tv);
    SoundPlay3D(Unk4977F0(4) + 0x28, -1, 0, 1.0f, 1.0f, tv->center);
    Unk4335D0(&tv->center, 1.0f, 0.0f, 0);
}

/* Shortens the shot to the nearest screen it passes through. */
// FUNCTION: ABH 0x438880
void TvHitTest(int unused, HIT *hit)
{
    int i;
    TV *tv;
    HIT save;
    float d;

    memcpy(&save, hit, sizeof(HIT));
    for (i = 0; i < 64; i++) {
        tv = &g_tvs[i];
        if (tv->active) {
            d = VecDist(&hit->origin, &tv->center);
            if (d < hit->dist) {
                if (Unk42AAA0(tv->verts, 4, hit, &hit->origin, &hit->dir)) {
                    hit->kind = 3;
                    hit->dist = d;
                    hit->actor = (ACTOR *)tv;
                }
            }
        }
    }
}

// FUNCTION: ABH 0x4389b0
void TvInit(void)
{
    int i;
    int *p;
    TV *tv;

    TexLoad("tv.tga", 0x37F, 0);
    for (i = 0; i < 64; i++) {
        tv = &g_tvs[i];
        tv->active = 0;
    }
    g_tvNext = 0;
    g_tvCount = 0;
    p = g_tvAnims[1];
    while (*p >= 0) {
        *p += 7;
        p++;
    }
    p = g_tvAnims[2];
    while (*p >= 0) {
        *p += 25;
        p++;
    }
    p = g_tvAnims[3];
    while (*p >= 0) {
        *p += 17;
        p++;
    }
    p = g_tvAnims[4];
    while (*p >= 0) {
        *p += 29;
        p++;
    }
    p = g_tvAnims[5];
    while (*p >= 0) {
        *p += 36;
        p++;
    }
    p = g_tvAnims[6];
    while (*p >= 0) {
        *p += 41;
        p++;
    }
    p = g_tvAnims[7];
    while (*p >= 0) {
        *p += 46;
        p++;
    }
    p = g_tvAnims[8];
    while (*p >= 0) {
        *p += 51;
        p++;
    }
    p = g_tvAnims[9];
    while (*p >= 0) {
        *p += 58;
        p++;
    }
}

// FUNCTION: ABH 0x438c10
void TvReset(void)
{
}

/* Steps each screen's animation and rebuilds its quad in world space. */
// FUNCTION: ABH 0x438c40
void TvUpdate(int frames)
{
    int i;
    float world[16];
    float m[16];
    VTX0 *v;
    TV *tv;
    IMAGE *img;

    if (!g_tvCount)
        return;
    for (i = 0; i < 64; i++) {
        tv = &g_tvs[i];
        if (tv->active) {
            tv->frame++;
            if (*tv->frame < 0)
                tv->frame = tv->anim;
            MatFromEulerPos(m, &tv->ang, &tv->pos);
            if (tv->inst)
                MatMul(tv->inst->matrix, m, world);
            else
                memcpy(world, m, sizeof(world));
            img = &g_tvImages[*tv->frame];
            v = tv->verts;
            v->pos.x = -tv->hw;
            v->pos.y = tv->hh;
            v->pos.z = 0.01f;
            v->u = img->u0;
            v->v = img->v0;
            MatTransform(&v->pos, world, &v->pos);
            v++;
            v->pos.x = -tv->hw;
            v->pos.y = -tv->hh;
            v->pos.z = 0.01f;
            v->u = img->u0;
            v->v = img->v1;
            MatTransform(&v->pos, world, &v->pos);
            v++;
            v->pos.x = tv->hw;
            v->pos.y = tv->hh;
            v->pos.z = 0.01f;
            v->u = img->u1;
            v->v = img->v0;
            MatTransform(&v->pos, world, &v->pos);
            v++;
            v->pos.x = tv->hw;
            v->pos.y = -tv->hh;
            v->pos.z = 0.01f;
            v->u = img->u1;
            v->v = img->v1;
            MatTransform(&v->pos, world, &v->pos);
            v++;
            tv->center.x = (tv->verts[0].pos.x + tv->verts[3].pos.x) * 0.5f;
            tv->center.y = (tv->verts[0].pos.y + tv->verts[3].pos.y) * 0.5f;
            tv->center.z = (tv->verts[0].pos.z + tv->verts[3].pos.z) * 0.5f;
        }
    }
}

// FUNCTION: ABH 0x4390d0
void TvDraw(void)
{
    TV *tv;
    int i;

    if (!g_tvCount)
        return;
    Unk42D1C0();
    TexBindId(0x37F);
    GlLoadMatrix(g_viewMatrix);
    for (i = 0; i < 64; i++) {
        tv = &g_tvs[i];
        if (tv->active) {
            ShaderSet(0xB01, 0, tv->verts);
            ShaderDrawStrip(4);
        }
    }
    Unk42D210(0x18);
}

/* Adds a screen of w x h at pos/ang (on inst's matrix if given) playing
   animation anim (0..4). The oldest screen is reused when all are taken. */
// FUNCTION: ABH 0x4391b0
void TvAdd(ACTOR *a, ACTOR_INST *inst, VEC3 *pos, VEC3 *ang, float w, float h, int anim)
{
    TV *tv;

    if (g_gameMode == 8)
        anim += 5;
    tv = &g_tvs[g_tvNext];
    g_tvNext++;
    g_tvNext %= 64;
    g_tvCount++;
    tv->actor = a;
    tv->inst = inst;
    tv->hw = w * 0.5f;
    tv->hh = h * 0.5f;
    tv->anim = g_tvAnims[anim];
    tv->frame = tv->anim;
    tv->pos.x = pos->x;
    tv->pos.y = pos->y;
    tv->pos.z = pos->z;
    tv->ang.x = ang->x;
    tv->ang.y = ang->y;
    tv->ang.z = ang->z;
    tv->active = 1;
}

// FUNCTION: ABH 0x439320
void TvRemoveActor(ACTOR *a)
{
    TV *tv;
    int i;

    if (!g_tvCount)
        return;
    for (i = 0; i < 64; i++) {
        tv = &g_tvs[i];
        if (tv->actor == a)
            TvRemove(tv);
    }
}

// FUNCTION: ABH 0x4393c0
void TvRemoveAll(void)
{
    TV *tv;
    int i;

    for (i = 0; i < 64; i++) {
        tv = &g_tvs[i];
        TvRemove(tv);
    }
}
