/*
 * blast.c - explosions: a 30-frame explosion2.tga sprite facing the
 * camera, a particle effect (pfx 3), a light that swells and dies with the
 * frames, and one damage test of everything in reach (ActorHitTestAll), on
 * the first frame for an instant blast or else at frame 20. A blast whose
 * frame is set negative waits that many frames before it starts. Up to 16
 * blasts in a ring.
 *
 * Original object boundaries: functions 0x432E00..0x43379F, .data
 * 0x527790..0x527F0F (sprite frames and the light curve), bss
 * 0x69FF980..0x69FFDFF. Lights are added from light.c, the rest is driven
 * from the effects code at 0x4312B0..0x4316EB.
 */
#include "abh.h"
#include <string.h>

/* Light strength and colour for a frame of the explosion. */
typedef struct BLASTLIGHT {
    float range;                    /* times 5 times the blast's size */
    VEC3 color;
} BLASTLIGHT;

// GLOBAL: ABH 0x527790
IMAGE g_blastImages[30] = {
    { 0, 0, 102.0f, 83.0f, 0, 0, 0, 0, 0.000977f, 0.999023f, 0.198242f, 0.838867f },  /* 0 */
    { 0, 0, 102.0f, 83.0f, 0, 83.0f, 0, 0, 0.000977f, 0.836914f, 0.198242f, 0.676758f },  /* 1 */
    { 0, 0, 102.0f, 83.0f, 0, 166.0f, 0, 0, 0.000977f, 0.674805f, 0.198242f, 0.514648f },  /* 2 */
    { 0, 0, 102.0f, 83.0f, 0, 249.0f, 0, 0, 0.000977f, 0.512695f, 0.198242f, 0.352539f },  /* 3 */
    { 0, 0, 102.0f, 83.0f, 0, 332.0f, 0, 0, 0.000977f, 0.350586f, 0.198242f, 0.19043f },  /* 4 */
    { 0, 0, 102.0f, 83.0f, 0, 415.0f, 0, 0, 0.000977f, 0.188477f, 0.198242f, 0.02832f },  /* 5 */
    { 0, 0, 102.0f, 83.0f, 102.0f, 0, 0, 0, 0.200195f, 0.999023f, 0.397461f, 0.838867f },  /* 6 */
    { 0, 0, 102.0f, 83.0f, 102.0f, 83.0f, 0, 0, 0.200195f, 0.836914f, 0.397461f, 0.676758f },  /* 7 */
    { 0, 0, 102.0f, 83.0f, 102.0f, 166.0f, 0, 0, 0.200195f, 0.674805f, 0.397461f, 0.514648f },  /* 8 */
    { 0, 0, 102.0f, 83.0f, 102.0f, 249.0f, 0, 0, 0.200195f, 0.512695f, 0.397461f, 0.352539f },  /* 9 */
    { 0, 0, 102.0f, 83.0f, 102.0f, 332.0f, 0, 0, 0.200195f, 0.350586f, 0.397461f, 0.19043f },  /* 10 */
    { 0, 0, 102.0f, 83.0f, 102.0f, 415.0f, 0, 0, 0.200195f, 0.188477f, 0.397461f, 0.02832f },  /* 11 */
    { 0, 0, 102.0f, 83.0f, 204.0f, 0, 0, 0, 0.399414f, 0.999023f, 0.59668f, 0.838867f },  /* 12 */
    { 0, 0, 102.0f, 83.0f, 204.0f, 83.0f, 0, 0, 0.399414f, 0.836914f, 0.59668f, 0.676758f },  /* 13 */
    { 0, 0, 102.0f, 83.0f, 204.0f, 166.0f, 0, 0, 0.399414f, 0.674805f, 0.59668f, 0.514648f },  /* 14 */
    { 0, 0, 102.0f, 83.0f, 204.0f, 249.0f, 0, 0, 0.399414f, 0.512695f, 0.59668f, 0.352539f },  /* 15 */
    { 0, 0, 102.0f, 83.0f, 204.0f, 332.0f, 0, 0, 0.399414f, 0.350586f, 0.59668f, 0.19043f },  /* 16 */
    { 0, 0, 102.0f, 83.0f, 204.0f, 415.0f, 0, 0, 0.399414f, 0.188477f, 0.59668f, 0.02832f },  /* 17 */
    { 0, 0, 102.0f, 83.0f, 306.0f, 0, 0, 0, 0.598633f, 0.999023f, 0.795898f, 0.838867f },  /* 18 */
    { 0, 0, 102.0f, 83.0f, 306.0f, 83.0f, 0, 0, 0.598633f, 0.836914f, 0.795898f, 0.676758f },  /* 19 */
    { 0, 0, 102.0f, 83.0f, 306.0f, 166.0f, 0, 0, 0.598633f, 0.674805f, 0.795898f, 0.514648f },  /* 20 */
    { 0, 0, 102.0f, 83.0f, 306.0f, 249.0f, 0, 0, 0.598633f, 0.512695f, 0.795898f, 0.352539f },  /* 21 */
    { 0, 0, 102.0f, 83.0f, 306.0f, 332.0f, 0, 0, 0.598633f, 0.350586f, 0.795898f, 0.19043f },  /* 22 */
    { 0, 0, 102.0f, 83.0f, 306.0f, 415.0f, 0, 0, 0.598633f, 0.188477f, 0.795898f, 0.02832f },  /* 23 */
    { 0, 0, 102.0f, 83.0f, 408.0f, 0, 0, 0, 0.797852f, 0.999023f, 0.995117f, 0.838867f },  /* 24 */
    { 0, 0, 102.0f, 83.0f, 408.0f, 83.0f, 0, 0, 0.797852f, 0.836914f, 0.995117f, 0.676758f },  /* 25 */
    { 0, 0, 102.0f, 83.0f, 408.0f, 166.0f, 0, 0, 0.797852f, 0.674805f, 0.995117f, 0.514648f },  /* 26 */
    { 0, 0, 102.0f, 83.0f, 408.0f, 249.0f, 0, 0, 0.797852f, 0.512695f, 0.995117f, 0.352539f },  /* 27 */
    { 0, 0, 102.0f, 83.0f, 408.0f, 332.0f, 0, 0, 0.797852f, 0.350586f, 0.995117f, 0.19043f },  /* 28 */
    { 0, 0, 102.0f, 83.0f, 408.0f, 415.0f, 0, 0, 0.797852f, 0.188477f, 0.995117f, 0.02832f },  /* 29 */
};

// GLOBAL: ABH 0x527d30
BLASTLIGHT g_blastLights[30] = {
    { 0.1f, 0.6f, 0, 0 },  /* 0 */
    { 0.1f, 0.6f, 0, 0 },  /* 1 */
    { 0.2f, 0.78f, 0.58f, 0.7f },  /* 2 */
    { 0.2f, 0.78f, 0.58f, 0.7f },  /* 3 */
    { 0.4f, 1.0f, 0.78f, 0.7f },  /* 4 */
    { 0.4f, 1.0f, 0.78f, 0.7f },  /* 5 */
    { 0.6f, 1.0f, 0.78f, 0.7f },  /* 6 */
    { 0.6f, 1.0f, 0.78f, 0.7f },  /* 7 */
    { 0.8f, 1.0f, 0.92f, 0.78f },  /* 8 */
    { 0.8f, 1.0f, 0.92f, 0.78f },  /* 9 */
    { 1.0f, 1.0f, 0.92f, 0.78f },  /* 10 */
    { 1.0f, 1.0f, 0.92f, 0.78f },  /* 11 */
    { 0.8f, 1.0f, 0.92f, 0.78f },  /* 12 */
    { 0.8f, 1.0f, 0.92f, 0.78f },  /* 13 */
    { 0.6f, 1.0f, 0.92f, 0.78f },  /* 14 */
    { 0.6f, 1.0f, 0.92f, 0.78f },  /* 15 */
    { 0.5f, 1.0f, 0.92f, 0.78f },  /* 16 */
    { 0.5f, 1.0f, 0.92f, 0.78f },  /* 17 */
    { 0.4f, 1.0f, 0.92f, 0.78f },  /* 18 */
    { 0.4f, 1.0f, 0.92f, 0.78f },  /* 19 */
    { 0.2f, 1.0f, 0.92f, 0.78f },  /* 20 */
    { 0.2f, 1.0f, 0.92f, 0.78f },  /* 21 */
    { 0.1f, 0.9f, 0.9f, 0.7f },  /* 22 */
    { 0.1f, 0.8f, 0.8f, 0.6f },  /* 23 */
    { 0.1f, 0.7f, 0.7f, 0.5f },  /* 24 */
    { 0.1f, 0.8f, 0.6f, 0.4f },  /* 25 */
    { 0.1f, 0.5f, 0.5f, 0.3f },  /* 26 */
    { 0.1f, 0.4f, 0.4f, 0.2f },  /* 27 */
    { 0.1f, 0.3f, 0.3f, 0.1f },  /* 28 */
    { 0.1f, 0.3f, 0.3f, 0 },  /* 29 */
};

// GLOBAL: ABH 0x69ff980
int g_blastNext;

// GLOBAL: ABH 0x69ffa60
BLAST g_blasts[16];

// GLOBAL: ABH 0x69ffda0
VTX2 g_blastVerts[4];

// FUNCTION: ABH 0x432e00
void BlastLights(void)
{
    LIGHT light;
    BLAST *b;
    int i;
    BLASTLIGHT *k;

    for (i = 0; i < 16; i++) {
        b = &g_blasts[i];
        if (b->active && b->lit && b->frame >= 0 && b->frame < 30) {
            k = &g_blastLights[b->frame];
            memset(&light, 0, sizeof(light));
            light.pos.x = b->pos.x;
            light.pos.y = b->pos.y;
            light.pos.z = b->pos.z;
            light.color.x = k->color.x;
            light.color.y = k->color.y;
            light.color.z = k->color.z;
            light.flags = LIGHT_POINT;
            light.flags |= 2;
            light.range = 5.0f * k->range * b->size;
            light.end = 0;
            LightAdd(&light);
        }
    }
}

// FUNCTION: ABH 0x432fd0
void BlastInit(void)
{
    TexLoad("explosion2.tga", 0x51, 0);
}

// FUNCTION: ABH 0x433020
void BlastReset(void)
{
    int i;
    BLAST *b;

    TexBindId(0x51);
    for (i = 0; i < 16; i++) {
        b = &g_blasts[i];
        b->lit = 0;
        b->active = 0;
    }
    g_blastNext = 0;
}

/* Draws and steps every blast, testing for damage on its frame. */
// FUNCTION: ABH 0x4330c0
void BlastDraw(void)
{
    int i;
    VEC3 eye;
    float bill[16];
    float m[16];
    IMAGE *img;
    int hit;
    BLAST *b;
    unsigned int color;
    VTX2 *v;

    CamGetPos(&eye);
    TexBindId(0x51);
    ShaderSet(0x603, 2, g_blastVerts);
    for (i = 0; i < 16; i++) {
        b = &g_blasts[i];
        if (b->frame < 0) {
            if (!g_paused)
                b->frame++;
        } else if (b->active) {
            Unk4052C0(&b->pos, &eye, 0, bill);
            MatMul(g_viewMatrix, bill, m);
            if (m[14] < -3.0f) {
                GlLoadMatrix(m);
                img = &g_blastImages[b->frame];
                color = (b->alpha << 24) | b->rgb;
                v = g_blastVerts;
                v->pos.x = -b->size;
                v->pos.y = -b->size;
                v->pos.z = 0.25f;
                v->color = color;
                v->u = img->u0;
                v->v = img->v0;
                v++;
                v->pos.x = -b->size;
                v->pos.y = b->size;
                v->pos.z = 0.25f;
                v->color = color;
                v->u = img->u0;
                v->v = img->v1;
                v++;
                v->pos.x = b->size;
                v->pos.y = -b->size;
                v->pos.z = 0.25f;
                v->color = color;
                v->u = img->u1;
                v->v = img->v0;
                v++;
                v->pos.x = b->size;
                v->pos.y = b->size;
                v->pos.z = 0.25f;
                v->color = color;
                v->u = img->u1;
                v->v = img->v1;
                v++;
                ShaderDrawStrip(4);
            }
            if (!g_paused)
                b->frame++;
            hit = 0;
            if (b->instant) {
                if (b->pending) {
                    hit = 1;
                    b->pending = 0;
                }
            } else if (b->frame == 20 && b->pending) {
                hit = 1;
                b->pending = 0;
            }
            if (b->frame >= 29) {
                b->frame = 0;
                b->active = 0;
                b->lit = 0;
            }
            if (hit)
                ActorHitTestAll(&b->pos, b->size, b->owner);
        }
    }
}

/* An explosion of the given radius at pos; it does damage (to everything
   in reach but owner's own) only if damage is above 0, and lights the
   scene only from radius 0.8 up. Smaller with two players. */
// FUNCTION: ABH 0x4335d0
BLAST *BlastAdd(VEC3 *pos, float radius, float damage, PLAYER *owner)
{
    BLAST *b;
    VEC3 ang;

    b = &g_blasts[g_blastNext];
    b->active = 1;
    g_blastNext++;
    g_blastNext %= 16;
    b->pos.x = pos->x;
    b->pos.y = pos->y;
    b->pos.z = pos->z;
    b->alpha = 255;
    b->rgb = 0xFFFFFF;
    b->frame = 0;
    b->size = radius * 0.7f;
    if (g_activePlayers > 1)
        b->size *= 0.75f;
    b->lit = 0;
    b->damage = 0;
    b->pending = 0;
    b->instant = 0;
    b->owner = owner;
    ang.x = ang.y = ang.z = 0;
    PfxPlay(3, &b->pos, &ang);
    if (radius >= 0.8f)
        b->lit = 1;
    b->damage = damage;
    if (damage > 0.0f)
        b->pending = 1;
    return b;
}
