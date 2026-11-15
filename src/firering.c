/*
 * firering.c - fire rings: flat flame sprites that the far end of a flame
 * unit's stream (flame.c) leaves where it reaches, rising slowly, growing
 * and fading out while their frame plays through the flame animation. Up
 * to 32 rings in a ring buffer.
 *
 * The rings load firering.tga (texture 0x380) and have its 64 frames,
 * but draw from the flame texture (0x37E) with the flame sprite frames.
 *
 * Original object boundaries: functions 0x4337A0..0x433FAF, .data
 * 0x528090..0x528C8F (the unused frames), bss 0x69FF060..0x69FF97F. Driven from the effects code at 0x4312B0..0x4316EB.
 */
#include "abh.h"

/* A ring, 0x38 bytes. */
typedef struct FIRERING {
    VEC3 pos;                       /* 0x00 */
    float frame;                    /* 0x0C: flame sprite frame; negative while waiting */
    VEC3 vel;                       /* 0x10 */
    int alpha;                      /* 0x1C: 0..255; 0 is a free slot */
    int fade;                       /* 0x20: alpha lost per frame */
    unsigned int rgb;               /* 0x24 */
    float size;                     /* 0x28 */
    float grow;                     /* 0x2C: size factor per frame */
    int active;                     /* 0x30: drawn */
    float angle;                    /* 0x34: roll */
} FIRERING;

/* firering.tga's frames; unused. */
// GLOBAL: ABH 0x528090
IMAGE g_fireRingImages[64] = {
    { 0, 0, 64.0f, 64.0f, 0, 0, 0, 0, 0.000977f, 0.999023f, 0.124023f, 0.875977f },  /* 0 */
    { 0, 0, 64.0f, 64.0f, 0, 64.0f, 0, 0, 0.000977f, 0.874023f, 0.124023f, 0.750977f },  /* 1 */
    { 0, 0, 64.0f, 64.0f, 0, 128.0f, 0, 0, 0.000977f, 0.749023f, 0.124023f, 0.625977f },  /* 2 */
    { 0, 0, 64.0f, 64.0f, 0, 192.0f, 0, 0, 0.000977f, 0.624023f, 0.124023f, 0.500977f },  /* 3 */
    { 0, 0, 64.0f, 64.0f, 0, 256.0f, 0, 0, 0.000977f, 0.499023f, 0.124023f, 0.375977f },  /* 4 */
    { 0, 0, 64.0f, 64.0f, 0, 320.0f, 0, 0, 0.000977f, 0.374023f, 0.124023f, 0.250977f },  /* 5 */
    { 0, 0, 64.0f, 64.0f, 0, 384.0f, 0, 0, 0.000977f, 0.249023f, 0.124023f, 0.125977f },  /* 6 */
    { 0, 0, 64.0f, 64.0f, 0, 448.0f, 0, 0, 0.000977f, 0.124023f, 0.124023f, 0.000977f },  /* 7 */
    { 0, 0, 64.0f, 64.0f, 64.0f, 0, 0, 0, 0.125977f, 0.999023f, 0.249023f, 0.875977f },  /* 8 */
    { 0, 0, 64.0f, 64.0f, 64.0f, 64.0f, 0, 0, 0.125977f, 0.874023f, 0.249023f, 0.750977f },  /* 9 */
    { 0, 0, 64.0f, 64.0f, 64.0f, 128.0f, 0, 0, 0.125977f, 0.749023f, 0.249023f, 0.625977f },  /* 10 */
    { 0, 0, 64.0f, 64.0f, 64.0f, 192.0f, 0, 0, 0.125977f, 0.624023f, 0.249023f, 0.500977f },  /* 11 */
    { 0, 0, 64.0f, 64.0f, 64.0f, 256.0f, 0, 0, 0.125977f, 0.499023f, 0.249023f, 0.375977f },  /* 12 */
    { 0, 0, 64.0f, 64.0f, 64.0f, 320.0f, 0, 0, 0.125977f, 0.374023f, 0.249023f, 0.250977f },  /* 13 */
    { 0, 0, 64.0f, 64.0f, 64.0f, 384.0f, 0, 0, 0.125977f, 0.249023f, 0.249023f, 0.125977f },  /* 14 */
    { 0, 0, 64.0f, 64.0f, 64.0f, 448.0f, 0, 0, 0.125977f, 0.124023f, 0.249023f, 0.000977f },  /* 15 */
    { 0, 0, 64.0f, 64.0f, 128.0f, 0, 0, 0, 0.250977f, 0.999023f, 0.374023f, 0.875977f },  /* 16 */
    { 0, 0, 64.0f, 64.0f, 128.0f, 64.0f, 0, 0, 0.250977f, 0.874023f, 0.374023f, 0.750977f },  /* 17 */
    { 0, 0, 64.0f, 64.0f, 128.0f, 128.0f, 0, 0, 0.250977f, 0.749023f, 0.374023f, 0.625977f },  /* 18 */
    { 0, 0, 64.0f, 64.0f, 128.0f, 192.0f, 0, 0, 0.250977f, 0.624023f, 0.374023f, 0.500977f },  /* 19 */
    { 0, 0, 64.0f, 64.0f, 128.0f, 256.0f, 0, 0, 0.250977f, 0.499023f, 0.374023f, 0.375977f },  /* 20 */
    { 0, 0, 64.0f, 64.0f, 128.0f, 320.0f, 0, 0, 0.250977f, 0.374023f, 0.374023f, 0.250977f },  /* 21 */
    { 0, 0, 64.0f, 64.0f, 128.0f, 384.0f, 0, 0, 0.250977f, 0.249023f, 0.374023f, 0.125977f },  /* 22 */
    { 0, 0, 64.0f, 64.0f, 128.0f, 448.0f, 0, 0, 0.250977f, 0.124023f, 0.374023f, 0.000977f },  /* 23 */
    { 0, 0, 64.0f, 64.0f, 192.0f, 0, 0, 0, 0.375977f, 0.999023f, 0.499023f, 0.875977f },  /* 24 */
    { 0, 0, 64.0f, 64.0f, 192.0f, 64.0f, 0, 0, 0.375977f, 0.874023f, 0.499023f, 0.750977f },  /* 25 */
    { 0, 0, 64.0f, 64.0f, 192.0f, 128.0f, 0, 0, 0.375977f, 0.749023f, 0.499023f, 0.625977f },  /* 26 */
    { 0, 0, 64.0f, 64.0f, 192.0f, 192.0f, 0, 0, 0.375977f, 0.624023f, 0.499023f, 0.500977f },  /* 27 */
    { 0, 0, 64.0f, 64.0f, 192.0f, 256.0f, 0, 0, 0.375977f, 0.499023f, 0.499023f, 0.375977f },  /* 28 */
    { 0, 0, 64.0f, 64.0f, 192.0f, 320.0f, 0, 0, 0.375977f, 0.374023f, 0.499023f, 0.250977f },  /* 29 */
    { 0, 0, 64.0f, 64.0f, 192.0f, 384.0f, 0, 0, 0.375977f, 0.249023f, 0.499023f, 0.125977f },  /* 30 */
    { 0, 0, 64.0f, 64.0f, 192.0f, 448.0f, 0, 0, 0.375977f, 0.124023f, 0.499023f, 0.000977f },  /* 31 */
    { 0, 0, 64.0f, 64.0f, 256.0f, 0, 0, 0, 0.500977f, 0.999023f, 0.624023f, 0.875977f },  /* 32 */
    { 0, 0, 64.0f, 64.0f, 256.0f, 64.0f, 0, 0, 0.500977f, 0.874023f, 0.624023f, 0.750977f },  /* 33 */
    { 0, 0, 64.0f, 64.0f, 256.0f, 128.0f, 0, 0, 0.500977f, 0.749023f, 0.624023f, 0.625977f },  /* 34 */
    { 0, 0, 64.0f, 64.0f, 256.0f, 192.0f, 0, 0, 0.500977f, 0.624023f, 0.624023f, 0.500977f },  /* 35 */
    { 0, 0, 64.0f, 64.0f, 256.0f, 256.0f, 0, 0, 0.500977f, 0.499023f, 0.624023f, 0.375977f },  /* 36 */
    { 0, 0, 64.0f, 64.0f, 256.0f, 320.0f, 0, 0, 0.500977f, 0.374023f, 0.624023f, 0.250977f },  /* 37 */
    { 0, 0, 64.0f, 64.0f, 256.0f, 384.0f, 0, 0, 0.500977f, 0.249023f, 0.624023f, 0.125977f },  /* 38 */
    { 0, 0, 64.0f, 64.0f, 256.0f, 448.0f, 0, 0, 0.500977f, 0.124023f, 0.624023f, 0.000977f },  /* 39 */
    { 0, 0, 64.0f, 64.0f, 320.0f, 0, 0, 0, 0.625977f, 0.999023f, 0.749023f, 0.875977f },  /* 40 */
    { 0, 0, 64.0f, 64.0f, 320.0f, 64.0f, 0, 0, 0.625977f, 0.874023f, 0.749023f, 0.750977f },  /* 41 */
    { 0, 0, 64.0f, 64.0f, 320.0f, 128.0f, 0, 0, 0.625977f, 0.749023f, 0.749023f, 0.625977f },  /* 42 */
    { 0, 0, 64.0f, 64.0f, 320.0f, 192.0f, 0, 0, 0.625977f, 0.624023f, 0.749023f, 0.500977f },  /* 43 */
    { 0, 0, 64.0f, 64.0f, 320.0f, 256.0f, 0, 0, 0.625977f, 0.499023f, 0.749023f, 0.375977f },  /* 44 */
    { 0, 0, 64.0f, 64.0f, 320.0f, 320.0f, 0, 0, 0.625977f, 0.374023f, 0.749023f, 0.250977f },  /* 45 */
    { 0, 0, 64.0f, 64.0f, 320.0f, 384.0f, 0, 0, 0.625977f, 0.249023f, 0.749023f, 0.125977f },  /* 46 */
    { 0, 0, 64.0f, 64.0f, 320.0f, 448.0f, 0, 0, 0.625977f, 0.124023f, 0.749023f, 0.000977f },  /* 47 */
    { 0, 0, 64.0f, 64.0f, 384.0f, 0, 0, 0, 0.750977f, 0.999023f, 0.874023f, 0.875977f },  /* 48 */
    { 0, 0, 64.0f, 64.0f, 384.0f, 64.0f, 0, 0, 0.750977f, 0.874023f, 0.874023f, 0.750977f },  /* 49 */
    { 0, 0, 64.0f, 64.0f, 384.0f, 128.0f, 0, 0, 0.750977f, 0.749023f, 0.874023f, 0.625977f },  /* 50 */
    { 0, 0, 64.0f, 64.0f, 384.0f, 192.0f, 0, 0, 0.750977f, 0.624023f, 0.874023f, 0.500977f },  /* 51 */
    { 0, 0, 64.0f, 64.0f, 384.0f, 256.0f, 0, 0, 0.750977f, 0.499023f, 0.874023f, 0.375977f },  /* 52 */
    { 0, 0, 64.0f, 64.0f, 384.0f, 320.0f, 0, 0, 0.750977f, 0.374023f, 0.874023f, 0.250977f },  /* 53 */
    { 0, 0, 64.0f, 64.0f, 384.0f, 384.0f, 0, 0, 0.750977f, 0.249023f, 0.874023f, 0.125977f },  /* 54 */
    { 0, 0, 64.0f, 64.0f, 384.0f, 448.0f, 0, 0, 0.750977f, 0.124023f, 0.874023f, 0.000977f },  /* 55 */
    { 0, 0, 64.0f, 64.0f, 448.0f, 0, 0, 0, 0.875977f, 0.999023f, 0.999023f, 0.875977f },  /* 56 */
    { 0, 0, 64.0f, 64.0f, 448.0f, 64.0f, 0, 0, 0.875977f, 0.874023f, 0.999023f, 0.750977f },  /* 57 */
    { 0, 0, 64.0f, 64.0f, 448.0f, 128.0f, 0, 0, 0.875977f, 0.749023f, 0.999023f, 0.625977f },  /* 58 */
    { 0, 0, 64.0f, 64.0f, 448.0f, 192.0f, 0, 0, 0.875977f, 0.624023f, 0.999023f, 0.500977f },  /* 59 */
    { 0, 0, 64.0f, 64.0f, 448.0f, 256.0f, 0, 0, 0.875977f, 0.499023f, 0.999023f, 0.375977f },  /* 60 */
    { 0, 0, 64.0f, 64.0f, 448.0f, 320.0f, 0, 0, 0.875977f, 0.374023f, 0.999023f, 0.250977f },  /* 61 */
    { 0, 0, 64.0f, 64.0f, 448.0f, 384.0f, 0, 0, 0.875977f, 0.249023f, 0.999023f, 0.125977f },  /* 62 */
    { 0, 0, 64.0f, 64.0f, 448.0f, 448.0f, 0, 0, 0.875977f, 0.124023f, 0.999023f, 0.000977f },  /* 63 */
};

// GLOBAL: ABH 0x69ff060
int g_fireRingCount;

// GLOBAL: ABH 0x69ff200
VTX2 g_fireRingVerts[4];

// GLOBAL: ABH 0x69ff260
int g_fireRingNext;

// GLOBAL: ABH 0x69ff280
FIRERING g_fireRings[32];

// FUNCTION: ABH 0x4337a0
void FireRingInit(void)
{
    int i;
    FIRERING *r;

    for (i = 0; i < 32; i++) {
        r = &g_fireRings[i];
        r->alpha = 0;
        r->active = 0;
    }
    g_fireRingNext = 0;
    g_fireRingCount = 0;
    TexLoad("firering.tga", 0x380, 0);
}

// FUNCTION: ABH 0x433850
void FireRingReset(void)
{
}

// FUNCTION: ABH 0x433880
void FireRingUpdate(int frames)
{
    int i;
    FIRERING *r;

    for (i = 0; i < 32; i++) {
        r = &g_fireRings[i];
        if (r->alpha) {
            r->size *= r->grow;
            r->pos.x += r->vel.x;
            r->pos.y += r->vel.y;
            r->pos.z += r->vel.z;
            if (r->alpha > r->fade) {
                r->alpha -= r->fade;
            } else {
                r->alpha = 0;
                r->active = 0;
                g_fireRingCount--;
            }
        }
    }
}

// FUNCTION: ABH 0x4339b0
void FireRingDraw(void)
{
    unsigned int color;
    int i;
    VEC3 eye;
    float bill[16];
    float m[16];
    IMAGE *img;
    VTX2 *v;
    VEC3 view;
    float w;
    float h;
    FIRERING *r;

    CamGetPos(&eye);
    TexBindId(0x37E);
    ShaderSet(0x603, 2, g_fireRingVerts);
    GlLoadMatrix(g_viewMatrix);
    for (i = 0; i < 32; i++) {
        r = &g_fireRings[i];
        if (r->frame < 0.0f) {
            r->frame += 0.5f;
        } else if (r->active) {
            MatTransform(&r->pos, g_unk716363C, &view);
            if (view.z > 4.0f) {
                Unk4052C0(&r->pos, &eye, r->angle, bill);
                MatMul(g_viewMatrix, bill, m);
                GlLoadMatrix(m);
                img = &g_flameImages[(int)r->frame];
                color = (r->alpha << 24) | r->rgb;
                v = g_fireRingVerts;
                w = r->size;
                h = w * 0.675;
                v->pos.x = -w;
                v->pos.y = -h;
                v->pos.z = 0;
                v->color = color;
                v->u = img->u0;
                v->v = img->v1;
                v++;
                v->pos.x = -w;
                v->pos.y = h;
                v->pos.z = 0;
                v->color = color;
                v->u = img->u0;
                v->v = img->v0;
                v++;
                v->pos.x = w;
                v->pos.y = -h;
                v->pos.z = 0;
                v->color = color;
                v->u = img->u1;
                v->v = img->v1;
                v++;
                v->pos.x = w;
                v->pos.y = h;
                v->pos.z = 0;
                v->color = color;
                v->u = img->u1;
                v->v = img->v0;
                v++;
                ShaderDrawStrip(4);
            }
            r->frame += 0.5f;
            if (r->frame >= 42.0f) {
                r->frame = 0;
                r->active = 0;
            }
        }
    }
}

/* A ring at pos; smaller with two players. */
// FUNCTION: ABH 0x433e40
void FireRingAdd(VEC3 *pos, float scale)
{
    FIRERING *r;

    r = &g_fireRings[g_fireRingNext];
    g_fireRingNext++;
    g_fireRingNext %= 32;
    r->pos.x = pos->x;
    r->pos.y = pos->y;
    r->pos.z = pos->z;
    r->size = scale;
    if (g_activePlayers > 1)
        r->size *= 0.75f;
    r->alpha = 255;
    r->fade = 3;
    r->rgb = 0xFFFFFF;
    r->vel.x = 0;
    r->vel.y = 0.01f;
    r->vel.z = 0;
    r->grow = 1.001f;
    g_fireRingCount++;
    r->frame = 8.0f;
    r->angle = RandF(6.2831855f);
    r->active = 1;
}
