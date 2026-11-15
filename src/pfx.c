/*
 * pfx.c - baked particle animations: 11 effects (steam jet, crate break,
 * sparks, explosion, three missile trails, two gore bursts, gun base
 * birth, muzzle flash), each a list of frames of point sprites exported
 * from a particle tool, played back one frame per game frame by up to 512
 * instances placed in the world or riding on a prop.
 *
 * Original object boundaries: functions 0x436E10..0x4378EF, bss
 * 0x69E68A0..0x69FAF17. The definitions are .data 0x8EC990..0x8ED5AB; their
 * frame lists and vertices fill .data 0x529870..0x8EC98F (89,388 vertices,
 * each effect's vertices followed by its frame list). Driven from
 * effects.c.
 */
#include "abh.h"
#include <GL/gl.h>
#include <stdlib.h>

#define GL_TEXTURE_MAX_LOD                  0x813B
#define GL_VERTEX_PROGRAM_POINT_SIZE_ARB    0x8642
#define GL_POINT_SPRITE_ARB                 0x8861
#define GL_COORD_REPLACE_ARB                0x8862

/* One frame: point sprites with uv[2] the point size. */
typedef struct PFX_FRAME {
    VTX4 *verts;
    int count;
} PFX_FRAME;

/* An effect, 0x124 bytes. */
typedef struct PFX_DEF {
    PFX_FRAME *frames;              /* 0x000 */
    int nframes;                    /* 0x004 */
    char file[0x100];               /* 0x008: sprite texture */
    float size;                     /* 0x108: point size scale, applied once by PfxInit */
    VEC3 scale;                     /* 0x10C */
    int randomStart;                /* 0x118: start on a random frame */
    int tex;                        /* 0x11C: texture id, 50 + index */
    int type;                       /* 0x120: index; effect 0 loops */
} PFX_DEF;

/* A playing effect, 0x88 bytes. */
typedef struct PFX {
    PFX_FRAME *frames;              /* 0x00 */
    int active;                     /* 0x04 */
    int frame;                      /* 0x08 */
    int first;                      /* 0x0C */
    int last;                       /* 0x10 */
    int tex;                        /* 0x14 */
    float *parent;                  /* 0x18: matrix it rides on, or 0 */
    VEC3 pos;                       /* 0x1C */
    VEC3 ang;                       /* 0x28 */
    VEC3 scale;                     /* 0x34 */
    float matrix[16];               /* 0x40 */
    ACTOR *owner;                   /* 0x80: for PfxRemoveActor */
    int loop;                       /* 0x84 */
} PFX;

/* The frames and point sprites, generated from the original by
   tools/gen_pfx.py; they fill .data 0x529870..0x8EC98F. */
#include "pfxdata.h"

// GLOBAL: ABH 0x8ec990
PFX_DEF g_pfxDefs[11] = {
    PFX_DEFS_INIT
};

// GLOBAL: ABH 0x69e68a0
PFX g_pfx[512];

// GLOBAL: ABH 0x69faf10
int g_pfxFirst;

// GLOBAL: ABH 0x69faf14
int g_pfxNext;

// FUNCTION: ABH 0x436e10
void PfxDrawOne(PFX *p)
{
    float m[16];
    PFX_FRAME *fr;

    fr = &p->frames[p->frame];
    if (!g_paused)
        p->frame++;
    if (p->frame > p->last) {
        p->frame = p->first;
        if (!p->loop)
            p->active = 0;
    }
    if (!p->active)
        return;
    if (fr->count <= 0)
        return;
    ShaderSet(0x608, 4, fr->verts);
    MatFromAnglesPosScale(p->matrix, &p->ang, &p->pos, &p->scale.x);
    if (p->parent)
        MatMul(p->parent, p->matrix, p->matrix);
    MatMul(g_viewMatrix, p->matrix, m);
    GlLoadMatrix(m);
    TexBindId(p->tex);
    glDrawArrays(GL_POINTS, 0, fr->count);
}

// FUNCTION: ABH 0x436fb0
void PfxInit(void)
{
    PFX_FRAME *fr;
    VTX4 *v;
    int i;
    int k;
    int j;
    PFX_DEF *def;

    for (i = 0; i < sizeof(g_pfxDefs) / sizeof(g_pfxDefs[0]); i++) {
        def = &g_pfxDefs[i];
        def->tex = i + 50;
        def->type = i;
        TexLoad(def->file, def->tex, 0);
        glTexEnvi(GL_POINT_SPRITE_ARB, GL_COORD_REPLACE_ARB, GL_TRUE);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_LOD, 0.0f);
        glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
        for (j = 0; j < def->nframes; j++) {
            fr = &def->frames[j];
            v = fr->verts;
            for (k = 0; k < fr->count; k++) {
                v->uv[2] *= def->size;
                v++;
            }
        }
    }
    for (i = 0; i < 512; i++)
        g_pfx[i].active = 0;
}

// FUNCTION: ABH 0x437190
void PfxReset(void)
{
    int i;
    PFX_DEF *def;

    for (i = 0; i < sizeof(g_pfxDefs) / sizeof(g_pfxDefs[0]); i++) {
        def = &g_pfxDefs[i];
        TexBindId(def->tex);
    }
    g_pfxFirst = 0;
    g_pfxNext = 0;
    for (i = 0; i < 512; i++)
        g_pfx[i].active = 0;
}

// FUNCTION: ABH 0x437270
void PfxDraw(void)
{
    int i;
    PFX *p;

    glEnable(GL_POINT_SPRITE_ARB);
    glEnable(GL_VERTEX_PROGRAM_POINT_SIZE_ARB);
    p = g_pfx;
    for (i = 0; i < 512; i++) {
        PfxDrawOne(p);
        p++;
    }
    glDisable(GL_POINT_SPRITE_ARB);
    glDisable(GL_VERTEX_PROGRAM_POINT_SIZE_ARB);
}

/* Takes the next slot of the ring, cutting short the effect playing in
   it. */
// FUNCTION: ABH 0x437350
PFX *PfxAlloc(void)
{
    PFX *p;

    p = &g_pfx[g_pfxNext];
    if (!p->active)
        ;
    else {
        g_pfxFirst++;
        g_pfxFirst %= 512;
    }
    g_pfxNext++;
    g_pfxNext %= 512;
    return p;
}

// FUNCTION: ABH 0x437410
void PfxStart(PFX *p, PFX_DEF *def)
{
    p->scale.x = def->scale.x;
    p->scale.y = def->scale.y;
    p->scale.z = def->scale.z;
    p->owner = 0;
    p->parent = 0;
    p->frames = def->frames;
    if (def->randomStart)
        p->frame = rand() % def->nframes;
    else
        p->frame = 0;
    p->first = 0;
    p->last = def->nframes - 1;
    p->active = 1;
    p->tex = def->tex;
    p->loop = 0;
    switch (def->type) {
    case 0:
        p->loop = 1;
    }
}

/* Plays effect id at pos facing ang. */
// FUNCTION: ABH 0x437560
void PfxPlay(int id, VEC3 *pos, VEC3 *ang)
{
    PFX *p;
    PFX_DEF *def;

    def = &g_pfxDefs[id];
    p = PfxAlloc();
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->ang.x = ang->x;
    p->ang.y = ang->y;
    p->ang.z = ang->z;
    PfxStart(p, def);
}

/* Plays effect id riding on the matrix parent, pos and ang relative to
   it. */
// FUNCTION: ABH 0x437630
void PfxPlayOn(int id, ACTOR *owner, float *parent, VEC3 *pos, VEC3 *ang)
{
    PFX *p;
    PFX_DEF *def;

    def = &g_pfxDefs[id];
    p = PfxAlloc();
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->ang.x = ang->x;
    p->ang.y = ang->y;
    p->ang.z = ang->z;
    PfxStart(p, def);
    p->owner = owner;
    p->parent = parent;
}

/* Plays effect id where a shot hit a prop at origin, facing out along the
   hit normal, and keeps it on the prop. */
// FUNCTION: ABH 0x437710
void PfxPlayHitOn(int id, ACTOR *owner, HIT *hit, ACTOR_INST *inst, VEC3 *origin)
{
    VEC3 ang;
    VEC3 v;

    MatRotateInv(&hit->normal, inst->matrix, &v);
    DirToAngles(&ang, &v);
    v.x = hit->pos.x - origin->x;
    v.y = hit->pos.y - origin->y;
    v.z = hit->pos.z - origin->z;
    MatRotateInv(&v, inst->matrix, &v);
    PfxPlayOn(id, owner, inst->matrix, &v, &ang);
}

/* Plays effect id where a shot hit, facing out along the hit normal. */
// FUNCTION: ABH 0x4377e0
void PfxPlayHit(int id, HIT *hit)
{
    VEC3 ang;

    DirToAngles(&ang, &hit->normal);
    PfxPlay(id, &hit->pos, &ang);
}

// FUNCTION: ABH 0x437850
void PfxRemoveActor(ACTOR *a)
{
    PFX *p;
    int i;

    for (i = 0; i < 512; i++) {
        p = &g_pfx[i];
        if (p->owner == a && p->active)
            p->active = 0;
    }
}
