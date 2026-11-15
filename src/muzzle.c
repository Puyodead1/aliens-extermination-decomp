/*
 * muzzle.c - muzzle flashes: each shot puts a flash (texture 0x49) on
 * screen at the projection of one unit along the shot from the gun, a
 * spinning quad that starts 90 pixels across and shrinks by a third every
 * frame. Up to 16 flashes in a ring.
 *
 * Original object boundaries: functions 0x4368E0..0x436E0F, bss
 * 0x69FAF18..0x69FB2FF, data 0xA05748 (the spin angle, shared by all
 * flashes). Driven from the effects code at 0x4312B0..0x4316EB; the shots
 * come from GunShoot.
 */
#include "abh.h"

/* A flash, 0x2C bytes. */
typedef struct MUZZLE {
    VEC3 pos;                       /* 0x00: gun position */
    VEC3 dir;                       /* 0x0C: shot direction */
    float dist;                     /* 0x18: shot length */
    unsigned int color;             /* 0x1C: RGB */
    VEC3 screen;                    /* 0x20: screen x, y; z is the size */
} MUZZLE;

// GLOBAL: ABH 0x69faf18
int g_muzzleNext;

// GLOBAL: ABH 0x69fafe0
MUZZLE g_muzzles[16];

// GLOBAL: ABH 0x69fb2a0
VTX2 g_muzzleVerts[4];

// GLOBAL: ABH 0xa05748
float g_muzzleAngle;

// FUNCTION: ABH 0x4368e0
void MuzzleInit(void)
{
}

// FUNCTION: ABH 0x436910
void MuzzleUpdate(void)
{
}

// FUNCTION: ABH 0x436940
void MuzzleReset(void)
{
    int i;
    MUZZLE *f;

    for (i = 0; i < 16; i++) {
        f = &g_muzzles[i];
        f->dist = 0;
    }
    g_muzzleNext = 0;
}

// FUNCTION: ABH 0x4369c0
void MuzzleDraw(void)
{
    int i;
    unsigned int color;
    VTX2 *v;
    float m[16];
    VEC3 eye;
    MUZZLE *f;

    CamGetPos(&eye);
    TexBindId(0x49);
    ShaderSet(0x403, 2, g_muzzleVerts);
    for (i = 0; i < 16; i++) {
        f = &g_muzzles[i];
        if (f->screen.z > 0.01f) {
            g_muzzleAngle += 0.017453292f;
            if (g_muzzleAngle > 3.1415927f)
                g_muzzleAngle = -3.1415927f;
            MatRotZ(g_muzzleAngle, m);
            m[12] = f->screen.x;
            m[13] = f->screen.y;
            m[14] = 0;
            GlLoadMatrix(m);
            color = f->color | 0xFF000000;
            v = g_muzzleVerts;
            v->pos.x = -f->screen.z;
            v->pos.y = -f->screen.z;
            v->pos.z = 0;
            v->color = color;
            v->u = 0;
            v->v = 0;
            v++;
            v->pos.x = -f->screen.z;
            v->pos.y = f->screen.z;
            v->pos.z = 0;
            v->color = color;
            v->u = 0;
            v->v = 1.0f;
            v++;
            v->pos.x = f->screen.z;
            v->pos.y = -f->screen.z;
            v->pos.z = 0;
            v->color = color;
            v->u = 1.0f;
            v->v = 0;
            v++;
            v->pos.x = f->screen.z;
            v->pos.y = f->screen.z;
            v->pos.z = 0;
            v->color = color;
            v->u = 1.0f;
            v->v = 1.0f;
            v++;
            ShaderDrawStrip(4);
            f->screen.z *= 0.65f;
        }
    }
}

/* A flash for a shot from pos along dir, dist long. */
// FUNCTION: ABH 0x436cb0
void MuzzleAdd(VEC3 *pos, VEC3 *dir, float dist)
{
    MUZZLE *f;

    f = &g_muzzles[g_muzzleNext];
    g_muzzleNext++;
    g_muzzleNext %= 16;
    f->pos.x = pos->x;
    f->pos.y = pos->y;
    f->pos.z = pos->z;
    f->color = 0xFFFFFF;
    f->dist = dist;
    f->dir.x = dir->x;
    f->dir.y = dir->y;
    f->dir.z = dir->z;
    f->screen.x = pos->x + dir->x;
    f->screen.y = pos->y + dir->y;
    f->screen.z = pos->z + dir->z;
    CamWorldToScreen(&f->screen, &f->screen);
    f->screen.z = 90.0f;
}
