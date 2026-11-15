/*
 * hitfx.c - hit flashes: up to 16 small camera-facing sprites (sprite 2 of
 * the HUD atlas) left where a shot hits a creature, each at a random roll,
 * fading out over 13 frames. Not added during the scripted stretch of game
 * mode 4 (g_unk7163824).
 *
 * Original object boundaries: functions 0x438230..0x43875F, bss
 * 0x69B8C40..0x69B8EBF. Driven from the effects code at 0x4312B0..0x4316EB.
 */
#include "abh.h"

/* One flash, 0x20 bytes. */
typedef struct HITFX {
    VEC3 pos;                       /* 0x00 */
    float angle;                    /* 0x0C: roll */
    int unk10;
    int unk14;
    int alpha;                      /* 0x18: 0 when free */
    unsigned int color;             /* 0x1C: RGB */
} HITFX;

// GLOBAL: ABH 0x69b8c40
int g_hitFxNext;

// GLOBAL: ABH 0x69b8cb4
VTX2 *g_hitFxVerts;

// GLOBAL: ABH 0x69b8cc0
HITFX g_hitFx[16];

// FUNCTION: ABH 0x438230
void HitFxInit(void)
{
    IMAGE *img;
    VTX2 *v;

    g_hitFxVerts = PoolAlloc(0, 4 * sizeof(VTX2));
    img = &g_sprites[2];
    v = g_hitFxVerts;
    v->u = img->u0;
    v->v = img->v0;
    v++;
    v->u = img->u0;
    v->v = img->v1;
    v++;
    v->u = img->u1;
    v->v = img->v0;
    v++;
    v->u = img->u1;
    v->v = img->v1;
    v++;
    HitFxReset();
}

// FUNCTION: ABH 0x438340
void HitFxReset(void)
{
    int i;
    HITFX *f;

    for (i = 0; i < 16; i++) {
        f = &g_hitFx[i];
        f->alpha = 0;
    }
    g_hitFxNext = 0;
}

// FUNCTION: ABH 0x4383c0
void HitFxDraw(void)
{
    int i;
    unsigned int color;
    VTX2 *v;
    float m[16];
    float world[16];
    VEC3 eye;
    HITFX *f;

    CamGetPos(&eye);
    TexBindId(1);
    for (i = 0; i < 16; i++) {
        f = &g_hitFx[i];
        if (f->alpha) {
            Unk4052C0(&f->pos, &eye, f->angle, m);
            MatMul(g_viewMatrix, m, world);
            GlLoadMatrix(world);
            color = (f->alpha << 24) | f->color;
            v = g_hitFxVerts;
            v->pos.x = -0.25f;
            v->pos.y = -0.25f;
            v->pos.z = 0.0f;
            v->color = color;
            v++;
            v->pos.x = -0.25f;
            v->pos.y = 0.25f;
            v->pos.z = 0.0f;
            v->color = color;
            v++;
            v->pos.x = 0.25f;
            v->pos.y = -0.25f;
            v->pos.z = 0.0f;
            v->color = color;
            v++;
            v->pos.x = 0.25f;
            v->pos.y = 0.25f;
            v->pos.z = 0.0f;
            v->color = color;
            v++;
            ShaderSet(0x403, 2, g_hitFxVerts);
            if (!g_clearBlack)
                ShaderDrawStrip(4);
            if (f->alpha > 20)
                f->alpha -= 20;
            else
                f->alpha = 0;
        }
    }
}

/* A flash at pos, pulled back a little along the shot direction dir. */
// FUNCTION: ABH 0x438640
void HitFxAdd(VEC3 *pos, VEC3 *dir)
{
    HITFX *f;

    if (g_unk7163824)
        return;
    f = &g_hitFx[g_hitFxNext];
    g_hitFxNext++;
    g_hitFxNext %= 16;
    f->pos.x = pos->x - 0.05f * dir->x;
    f->pos.y = pos->y - 0.05f * dir->y;
    f->pos.z = pos->z - 0.05f * dir->z;
    f->alpha = 255;
    f->color = 0xFFFFFF;
    f->angle = RandRange(-3.1415927f, 3.1415927f);
}
