/*
 * sprite.c - 2D images from the HUD atlases (IMAGE tables): drawn at a
 * point (origin ox/oy), scaled, mirrored or rotated.
 */
#include "abh.h"

/* Main HUD atlas (texture 1). Contents not reproduced yet. */
// GLOBAL: ABH 0x9efc70
IMAGE g_sprites[1];

/* Atlas on texture 0x46 (SpriteDrawRot46). */
// GLOBAL: ABH 0x9f17a0
IMAGE g_sprites46[1];

// FUNCTION: ABH 0x4798a0
void SpriteDraw(int id, float x, float y)
{
    IMAGE *e;

    e = &g_sprites[id];
    DrawImage(1, x - e->ox, y - e->oy, e->u0, e->v0,
              x - e->ox + e->w, y - e->oy + e->h, e->u1, e->v1);
}

// FUNCTION: ABH 0x479970
void SpriteDrawScaled(int id, float x, float y, float scale, unsigned int color)
{
    float w;
    float h;
    float ox;
    float oy;
    IMAGE *e;

    e = &g_sprites[id];
    ox = scale * e->ox;
    oy = scale * e->oy;
    w = scale * e->w;
    h = scale * e->h;
    DrawImageColor(1, x - ox, y - oy, e->u0, e->v0,
              x - ox + w, y - oy + h, e->u1, e->v1, color);
}

// FUNCTION: ABH 0x479a70
void SpriteDrawColor(int id, float x, float y, unsigned int color)
{
    IMAGE *e;

    e = &g_sprites[id];
    DrawImageColor(1, x - e->ox, y - e->oy, e->u0, e->v0,
              x - e->ox + e->w, y - e->oy + e->h, e->u1, e->v1, color);
}

/* SpriteDrawColor for the texture 0x379 atlas. */
// FUNCTION: ABH 0x479b50
void SpriteDrawColor379(int id, float x, float y, unsigned int color)
{
    IMAGE *e;

    e = &g_unk9F06C0[id];
    DrawImageColor(0x379, x - e->ox, y - e->oy, e->u0, e->v0,
              x - e->ox + e->w, y - e->oy + e->h, e->u1, e->v1, color);
}

/* Mirrored about the origin unless dir > 0. */
// FUNCTION: ABH 0x479c30
void SpriteDrawDir(int id, float x, float y, unsigned int color, float dir)
{
    IMAGE *e;

    e = &g_sprites[id];
    if (dir > 0.0f)
        DrawImageColor(1, x - e->ox, y - e->oy, e->u0, e->v0,
                  x - e->ox + e->w, y - e->oy + e->h, e->u1, e->v1, color);
    else
        DrawImageColor(1, x + e->ox - e->w, y - e->oy, e->u1, e->v0,
                  x + e->ox, y - e->oy + e->h, e->u0, e->v1, color);
}

// FUNCTION: ABH 0x479da0
void SpriteDrawRot(int id, float x, float y, unsigned int color, float angle, float scale)
{
    float mat[16];
    IMAGE *e;

    e = &g_sprites[id];
    Unk44CEA0(angle, mat);
    Unk44C8A0(mat, scale, scale, 1.0f);
    mat[12] = x;
    mat[13] = y;
    DrawImageXform(1, -e->ox, -e->oy, e->u0, e->v0,
              -e->ox + e->w, -e->oy + e->h, e->u1, e->v1, color, mat);
}

// FUNCTION: ABH 0x479ec0
void SpriteDrawRot46(int id, float x, float y, unsigned int color, float angle, float scale)
{
    float mat[16];
    IMAGE *e;

    e = &g_sprites46[id];
    Unk44CEA0(angle, mat);
    Unk44C8A0(mat, scale, scale, 1.0f);
    mat[12] = x;
    mat[13] = y;
    DrawImageXform(0x46, -e->ox, -e->oy, e->u0, e->v0,
              -e->ox + e->w, -e->oy + e->h, e->u1, e->v1, color, mat);
}
