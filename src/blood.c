/*
 * blood.c - blood particles: a ring of 2048 point sprites
 * (bloodsprite.tga, texture 0x47) that fall slowly, live 64 frames and
 * fade out, thrown by hits and by broken pieces. One in twenty drops is
 * larger and faster and sticks: it stops dead where it would hit the
 * screen, as if splashed on the camera. Live drops are the contiguous run
 * from g_bloodFirst, g_bloodCount long, wrapping at the end of the ring.
 *
 * Original object boundaries: functions 0x431D00..0x43284F, bss
 * 0x6A005C0..0x6A2DF8B. Driven from effects.c.
 */
#include "abh.h"
#include <GL/gl.h>

#define GL_TEXTURE_MAX_LOD                  0x813B
#define GL_VERTEX_PROGRAM_POINT_SIZE_ARB    0x8642
#define GL_POINT_SPRITE_ARB                 0x8861
#define GL_COORD_REPLACE_ARB                0x8862

/* Motion of one drop, 0x20 bytes; its vertex is g_bloodVerts[i]
   (position, uv[2] the point size, colour). */
typedef struct BLOOD {
    VEC3 vel;                       /* 0x00 */
    VEC3 acc;                       /* 0x0C */
    int life;                       /* 0x18: frames left */
    int stick;                      /* 0x1C: stops on reaching the screen */
} BLOOD;

// GLOBAL: ABH 0x6a005c0
VTX4 g_bloodVerts[2048];

// GLOBAL: ABH 0x6a1df80
BLOOD g_blood[2048];

// GLOBAL: ABH 0x6a2df80
int g_bloodCount;

// GLOBAL: ABH 0x6a2df84
int g_bloodFirst;

// GLOBAL: ABH 0x6a2df88
int g_bloodNext;

// FUNCTION: ABH 0x431d00
void BloodInit(void)
{
    TexLoad("bloodsprite.tga", 0x47, 0);
    glTexEnvi(GL_POINT_SPRITE_ARB, GL_COORD_REPLACE_ARB, GL_TRUE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_LOD, 0.0f);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    BloodReset();
}

// FUNCTION: ABH 0x431dc0
void BloodReset(void)
{
    int i;

    g_bloodCount = 0;
    g_bloodFirst = 0;
    g_bloodNext = 0;
    for (i = 0; i < 2048; i++)
        g_blood[i].life = 0;
}

// FUNCTION: ABH 0x431e50
void BloodUpdate(void)
{
    BLOOD *b;
    VTX4 *v;
    int i;
    VEC3 s;

    if (g_paused)
        return;
    for (i = 0; i < 2048; i++) {
        b = &g_blood[i];
        if (b->life > 0) {
            v = &g_bloodVerts[i];
            if (b->stick == 1 && NearPlaneCross(&v->pos, &b->vel)) {
                CamWorldToScreen(&v->pos, &s);
                if (s.x > 0.0f && s.x < 800.0f && s.y > 0.0f && s.y < 600.0f) {
                    b->vel.x = 0.0f;
                    b->vel.y = 0.0f;
                    b->vel.z = 0.0f;
                    b->acc.x = 0.0f;
                    b->acc.y = 0.0f;
                    b->acc.z = 0.0f;
                }
            }
            v->pos.x += b->vel.x;
            v->pos.y += b->vel.y;
            v->pos.z += b->vel.z;
            v->color[3] = b->life * 0.015625f;
            b->vel.x += b->acc.x;
            b->vel.y += b->acc.y;
            b->vel.z += b->acc.z;
            b->life--;
            if (b->life <= 0) {
                g_bloodCount--;
                g_bloodFirst++;
                g_bloodFirst %= 2048;
            }
        }
    }
}

// FUNCTION: ABH 0x4320d0
void BloodDraw(void)
{
    int n;

    ShaderSet(0x615, 4, g_bloodVerts);
    GlLoadMatrix(g_viewMatrix);
    glEnable(GL_POINT_SPRITE_ARB);
    glEnable(GL_VERTEX_PROGRAM_POINT_SIZE_ARB);
    TexBindId(0x47);
    if (g_bloodFirst + g_bloodCount > 2048) {
        n = 2048 - g_bloodFirst;
        glDrawArrays(GL_POINTS, g_bloodFirst, n);
        glDrawArrays(GL_POINTS, 0, g_bloodCount - n);
    } else {
        glDrawArrays(GL_POINTS, g_bloodFirst, g_bloodCount);
    }
    glDisable(GL_POINT_SPRITE_ARB);
    glDisable(GL_VERTEX_PROGRAM_POINT_SIZE_ARB);
}

/* Takes the next slot of the ring, retiring the oldest drop if it is
   still alive. */
// FUNCTION: ABH 0x432240
BLOOD *BloodAlloc(int *index)
{
    BLOOD *b;

    *index = g_bloodNext;
    b = &g_blood[g_bloodNext];
    g_bloodNext++;
    g_bloodNext %= 2048;
    if (b->life <= 0) {
        g_bloodCount++;
    } else {
        g_bloodFirst++;
        g_bloodFirst %= 2048;
    }
    return b;
}

/* One drop at pos moving at vel, coloured rgb + RandF(range), carried
   along with the camera's motion while g_unk7163824 is set. */
// FUNCTION: ABH 0x432320
void BloodAdd(VEC3 *pos, VEC3 *vel, float *rgb, float *range)
{
    BLOOD *b;
    VTX4 *v;
    int index;
    VEC3 camVel;

    b = BloodAlloc(&index);
    v = &g_bloodVerts[index];
    v->pos.x = pos->x;
    v->pos.y = pos->y;
    v->pos.z = pos->z;
    v->uv[2] = RandF(6.0f) + 3.0f;
    v->uv[3] = 0.0f;
    v->color[3] = 0.8f;
    v->color[0] = RandF(range[0]) + rgb[0];
    v->color[1] = RandF(range[1]) + rgb[1];
    v->color[2] = RandF(range[2]) + rgb[2];
    b->life = 64;
    b->vel.x = RandF(0.0001f) + vel->x;
    b->vel.y = RandF(0.0001f) + vel->y;
    b->vel.z = RandF(0.0001f) + vel->z;
    b->acc.x = 0.0f;
    b->acc.y = RandF(0.0002f) + -0.0007f;
    b->acc.z = 0.0f;
    b->stick = 0;
    if (g_unk7163824) {
        CamGetVel(&camVel);
        b->vel.x = camVel.x * 0.85f + b->vel.x;
        b->vel.y = camVel.y * 0.85f + b->vel.y;
        b->vel.z = camVel.z * 0.85f + b->vel.z;
    }
    if (Unk4977F0(100) < 5) {
        b->stick = 1;
        v->uv[2] *= 2.0f;
        b->vel.x *= 2.0f;
        b->vel.y *= 2.0f;
        b->vel.z *= 2.0f;
        b->acc.x *= 2.0f;
        b->acc.y *= 2.0f;
        b->acc.z *= 2.0f;
    }
}

/* 64 drops flying out from pos at vel plus a random spread of up to 0.7,
   all scaled by speed. */
// FUNCTION: ABH 0x4325d0
void BloodBurst(VEC3 *pos, VEC3 *vel, float speed, float *rgb, float *range)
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
        BloodAdd(pos, &v, rgb, range);
    }
}

/* A test: two bursts, forwards and backwards, at a fixed point. The point
   five units in front of the camera is worked out and then overwritten.
   No callers. */
// FUNCTION: ABH 0x432710
void BloodTest(void)
{
    VEC3 eye;
    VEC3 p;
    VEC3 d;

    CamGetPos(&eye);
    p.x = 0.0f;
    p.y = 0.0f;
    p.z = 5.0f;
    MatTransform(&p, g_unk71636FC, &p);
    p.x += eye.x;
    p.y += eye.y;
    p.z += eye.z;
    p.x = -42.0f;
    p.y = -3.0f;
    p.z = 26.0f;
    d.x = 0.0f;
    d.y = 0.0f;
    d.z = 1.0f;
    VecNormalize(&d.x);
    BloodBurst(&p, &d, 0.012f, g_unk520E88, g_unk520E98);
    d.x = -d.x;
    d.y = -d.y;
    d.z = -d.z;
    BloodBurst(&p, &d, 0.03f, g_unk520E88, g_unk520E98);
}
