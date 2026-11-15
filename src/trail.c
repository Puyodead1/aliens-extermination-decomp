/*
 * trail.c - a debug trail: five links that follow a point fixed to a
 * matrix (an actor's, by an offset), each link lagging the one before
 * with 90 % of its motion and sinking a little, drawn as red debug
 * spheres whose sizes ease towards 0.5. Nothing starts it in the build
 * (TrailStart has no callers), and removing an actor does nothing.
 *
 * Original object boundaries: functions 0x432850..0x432DFF, bss
 * 0x69FFE00..0x69FFEA3. Driven from the effects code at
 * 0x4312B0..0x4316EB.
 */
#include "abh.h"

/* A link, 0x1C bytes. */
typedef struct TRAILLINK {
    VEC3 vel;                       /* 0x00: motion this frame */
    VEC3 pos;                       /* 0x0C */
    float size;                     /* 0x18 */
} TRAILLINK;

/* The trail, 0xA4 bytes. */
typedef struct TRAIL {
    int active;                     /* 0x00 */
    TRAILLINK links[5];             /* 0x04: [0] at the anchor */
    ACTOR *actor;                   /* 0x90 */
    float *matrix;                  /* 0x94 */
    VEC3 offset;                    /* 0x98: anchor in matrix space */
} TRAIL;

// GLOBAL: ABH 0x69ffe00
TRAIL g_trail;

// FUNCTION: ABH 0x432850
void TrailInit(void)
{
}

// FUNCTION: ABH 0x432880
void TrailReset(void)
{
}

// FUNCTION: ABH 0x4328b0
void TrailClear(void)
{
}

// FUNCTION: ABH 0x4328e0
void TrailUpdate(void)
{
    TRAIL *t;
    TRAILLINK *l;
    TRAILLINK *prev;
    int i;
    float budget;
    float d;
    float target;

    budget = 0.0001f;
    target = 0.5f;
    t = &g_trail;
    if (t->active) {
        l = &t->links[0];
        l->vel.x = l->pos.x;
        l->vel.y = l->pos.y;
        l->vel.z = l->pos.z;
        l->pos.x = t->offset.x;
        l->pos.y = t->offset.y;
        l->pos.z = t->offset.z;
        MatTransform(&l->pos, t->matrix, &l->pos);
        l->vel.x -= l->pos.x;
        l->vel.y -= l->pos.y;
        l->vel.z -= l->pos.z;
        d = (target - l->size / 0.01f) * budget;
        l->size = d + l->size;
        budget -= d;
        for (i = 0; i < 5; i++) {
            l = &t->links[i];
            if (i > 0) {
                d = (target - l->size / 0.01f) * budget;
                l->size = d + l->size;
                budget -= d;
                prev = &t->links[i - 1];
                l->vel.x = prev->vel.x * 0.9f;
                l->vel.y = prev->vel.y * 0.9f;
                l->vel.z = prev->vel.z * 0.9f;
                l->pos.y = prev->pos.y - 0.1f;
                l->pos.x += l->vel.x;
                l->pos.y += l->vel.y;
                l->pos.z += l->vel.z;
            }
            if (i == 4 && l->size > 0.01f)
                l->size = 0;
        }
    }
}

// FUNCTION: ABH 0x432bb0
void TrailDraw(void)
{
    TRAIL *t;
    TRAILLINK *l;
    int i;

    t = &g_trail;
    if (t->active) {
        for (i = 0; i < 5; i++) {
            l = &t->links[i];
            Unk42F1E0(&l->pos, l->size, (VEC3 *)g_unk520E18);
        }
    }
}

// FUNCTION: ABH 0x432c50
void TrailRemoveActor(ACTOR *a)
{
}

/* Starts the trail at offset in the space of m, for actor a. */
// FUNCTION: ABH 0x432c80
void TrailStart(ACTOR *a, float *m, VEC3 *offset)
{
    TRAIL *t;
    TRAILLINK *l;
    int i;

    t = &g_trail;
    t->matrix = m;
    t->actor = a;
    t->offset.x = offset->x;
    t->offset.y = offset->y;
    t->offset.z = offset->z;
    t->active = 1;
    for (i = 0; i < 5; i++) {
        t->links[i].size = 0;
        t->links[i].pos.x = 0;
        t->links[i].pos.y = 0;
        t->links[i].pos.z = 0;
    }
    l = &t->links[0];
    l->pos.x = offset->x;
    l->pos.y = offset->y;
    l->pos.z = offset->z;
    MatTransform(&l->pos, m, &l->pos);
    l->size = 0.1f;
}
