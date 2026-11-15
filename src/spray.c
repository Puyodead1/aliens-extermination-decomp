/*
 * spray.c - spray particles: a ring of 2048 point sprites (texture 0x45)
 * with gravity, living 32 frames and fading out, for splatter bursts and
 * the queen's spit stream. Live particles are the contiguous run from
 * g_sprayFirst, g_sprayCount long, wrapping at the end of the ring.
 *
 * Original object boundaries: functions 0x4378F0..0x43822F, bss
 * 0x69B8EC0..0x69E689F. Driven from the effects code at 0x4312B0..0x4316EB.
 */
#include "abh.h"
#include <GL/gl.h>

#define GL_TEXTURE_MAX_LOD                  0x813B
#define GL_VERTEX_PROGRAM_POINT_SIZE_ARB    0x8642
#define GL_POINT_SPRITE_ARB                 0x8861
#define GL_COORD_REPLACE_ARB                0x8862

/* Motion of one particle, 0x20 bytes; its vertex is g_sprayVerts[i]
   (position, uv[2] the point size, colour). */
typedef struct SPRAY {
    VEC3 vel;                       /* 0x00 */
    VEC3 acc;                       /* 0x0C */
    int life;                       /* 0x18: frames left */
    int unk1C;
} SPRAY;

// GLOBAL: ABH 0x69b8ec0
int g_sprayCount;

// GLOBAL: ABH 0x69c0880
VTX4 g_sprayVerts[2048];

// GLOBAL: ABH 0x69d6880
int g_sprayNext;

// GLOBAL: ABH 0x69d6884
int g_sprayFirst;

// GLOBAL: ABH 0x69d68a0
SPRAY g_sprays[2048];

// FUNCTION: ABH 0x4378f0
void SprayInit(void)
{
    SprayReset();
}

// FUNCTION: ABH 0x437930
void SprayReset(void)
{
    int i;

    g_sprayCount = 0;
    g_sprayFirst = 0;
    g_sprayNext = 0;
    for (i = 0; i < 2048; i++)
        g_sprays[i].life = 0;
}

// FUNCTION: ABH 0x4379c0
void SprayUpdate(void)
{
    SPRAY *s;
    VTX4 *v;
    int i;

    if (!g_sprayCount)
        return;
    if (g_paused)
        return;
    for (i = 0; i < 2048; i++) {
        s = &g_sprays[i];
        if (s->life > 0) {
            v = &g_sprayVerts[i];
            v->pos.x += s->vel.x;
            v->pos.y += s->vel.y;
            v->pos.z += s->vel.z;
            v->color[3] = s->life * 0.015625f;
            s->vel.x += s->acc.x;
            s->vel.y += s->acc.y;
            s->vel.z += s->acc.z;
            s->life--;
            if (s->life <= 0) {
                g_sprayCount--;
                g_sprayFirst++;
                g_sprayFirst %= 2048;
            }
        }
    }
}

// FUNCTION: ABH 0x437b70
void SprayDraw(void)
{
    int n;

    ShaderSet(0x615, 4, g_sprayVerts);
    GlLoadMatrix(g_viewMatrix);
    glEnable(GL_POINT_SPRITE_ARB);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_VERTEX_PROGRAM_POINT_SIZE_ARB);
    TexBindId(0x45);
    glTexEnvi(GL_POINT_SPRITE_ARB, GL_COORD_REPLACE_ARB, GL_TRUE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_LOD, 0.0f);
    if (g_sprayFirst + g_sprayCount > 2048) {
        n = 2048 - g_sprayFirst;
        glDrawArrays(GL_POINTS, g_sprayFirst, n);
        glDrawArrays(GL_POINTS, 0, g_sprayCount - n);
    } else {
        glDrawArrays(GL_POINTS, g_sprayFirst, g_sprayCount);
    }
    glDisable(GL_POINT_SPRITE_ARB);
}

/* Takes the next slot of the ring, retiring the oldest particle if it is
   still alive. */
// FUNCTION: ABH 0x437d20
SPRAY *SprayAlloc(int *index)
{
    SPRAY *s;

    *index = g_sprayNext;
    s = &g_sprays[g_sprayNext];
    g_sprayNext++;
    g_sprayNext %= 2048;
    if (s->life <= 0) {
        g_sprayCount++;
    } else {
        g_sprayFirst++;
        g_sprayFirst %= 2048;
    }
    return s;
}

/* One particle at pos moving at vel, coloured rgb + RandF(range). */
// FUNCTION: ABH 0x437e00
void SprayAdd(VEC3 *pos, VEC3 *vel, float *rgb, float *range)
{
    SPRAY *s;
    VTX4 *v;
    int index;

    s = SprayAlloc(&index);
    v = &g_sprayVerts[index];
    v->pos.x = pos->x;
    v->pos.y = pos->y;
    v->pos.z = pos->z;
    v->uv[2] = RandF(10.0f) + 15.0f;
    v->uv[3] = 0.0f;
    v->color[3] = 0.8f;
    v->color[0] = RandF(range[0]) + rgb[0];
    v->color[1] = RandF(range[1]) + rgb[1];
    v->color[2] = RandF(range[2]) + rgb[2];
    s->vel.x = vel->x;
    s->vel.y = vel->y;
    s->vel.z = vel->z;
    s->acc.x = 0.0f;
    s->acc.y = -0.0008f;
    s->acc.z = 0.0f;
    s->unk1C = 0;
    v->uv[2] *= RandF(9.0f) + 1.75f;
    s->life = 32;
    s->acc.y = -0.0042f;
}

/* 64 particles flying out from pos at vel plus a random spread of up to
   0.7, all scaled by speed. */
// FUNCTION: ABH 0x437fb0
void SprayBurst(VEC3 *pos, VEC3 *vel, float speed, float *rgb, float *range)
{
    VEC3 v;
    VEC3 dir;
    int i;
    float len;

    len = 0.17f;
    for (i = 0; i < 64; i++) {
        dir.x = RandF(2.0f) - 1.0f;
        dir.y = RandF(2.0f) - 1.0f;
        dir.z = RandF(2.0f) - 1.0f;
        len = RandF(0.7f);
        VecSetLength(&dir.x, len);
        v.x = dir.x + vel->x;
        v.y = dir.y + vel->y;
        v.z = dir.z + vel->z;
        v.x = v.x * speed;
        v.y = v.y * speed;
        v.z = v.z * speed;
        SprayAdd(pos, &v, rgb, range);
    }
}

/* SprayBurst for a single particle with a spread of up to spread. */
// FUNCTION: ABH 0x4380f0
void SprayStream(VEC3 *pos, VEC3 *vel, float speed, float *rgb, float *range, float spread)
{
    VEC3 v;
    VEC3 dir;
    int i;
    float len;

    len = 0.17f;
    for (i = 0; i < 1; i++) {
        dir.x = RandF(2.0f) - 1.0f;
        dir.y = RandF(2.0f) - 1.0f;
        dir.z = RandF(2.0f) - 1.0f;
        len = RandF(spread);
        VecSetLength(&dir.x, len);
        v.x = dir.x + vel->x;
        v.y = dir.y + vel->y;
        v.z = dir.z + vel->z;
        v.x = v.x * speed;
        v.y = v.y * speed;
        v.z = v.z * speed;
        SprayAdd(pos, &v, rgb, range);
    }
}
