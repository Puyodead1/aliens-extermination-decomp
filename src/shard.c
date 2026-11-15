/*
 * shard.c - shards: a prop that bursts breaks its model up into its
 * triangles, each flung out spinning and falling while it fades, lit by
 * how squarely it faces the camera. Up to 100 shards in a ring; live
 * shards are the contiguous run from g_shardFirst, g_shardCount long.
 *
 * Original object boundaries: functions 0x435EE0..0x4368DF, bss
 * 0x69FB300..0x69FB31F. Driven from the effects code at
 * 0x4312B0..0x4316EB; bursts come from prop.c.
 */
#include "abh.h"
#include <string.h>

/* A flying triangle, 0xC0 bytes. */
typedef struct SHARD {
    VEC3 v[3];                      /* 0x00: corners around the centre */
    VEC3 vel;                       /* 0x24 */
    VEC3 normal;                    /* 0x30 */
    float alpha;                    /* 0x3C */
    float matrix[16];               /* 0x40: placement; translation is the centre */
    float spin[16];                 /* 0x80: rotation applied every frame */
} SHARD;

// GLOBAL: ABH 0x69fb300
int g_shardCount;

// GLOBAL: ABH 0x69fb310
int g_shardFirst;

// GLOBAL: ABH 0x69fb314
int g_shardNext;

// GLOBAL: ABH 0x69fb318
SHARD *g_shards;

// GLOBAL: ABH 0x69fb31c
VTX3 *g_shardVerts;

// FUNCTION: ABH 0x435ee0
void ShardInit(void)
{
    g_shardVerts = PoolAlloc(0, sizeof(VTX3) * 3);
    g_shards = PoolAlloc(0, sizeof(SHARD) * 100);
    ShardReset();
}

// FUNCTION: ABH 0x435f50
void ShardReset(void)
{
    g_shardFirst = 0;
    g_shardNext = 0;
    g_shardCount = 0;
}

/* Draws and moves n shards from s on. */
// FUNCTION: ABH 0x435fa0
void ShardDrawRun(SHARD *s, int n)
{
    VTX3 *v0;
    VTX3 *v1;
    VTX3 *v2;
    float alpha;
    float m[16];
    VEC3 eye;
    VEC3 toEye;
    VEC3 nrm;
    float a;

    v0 = g_shardVerts;
    v1 = v0 + 1;
    v2 = v1 + 1;
    v0->color[0] = 1.0f;
    v0->color[1] = 1.0f;
    v0->color[2] = 1.0f;
    v1->color[0] = 1.0f;
    v1->color[1] = 1.0f;
    v1->color[2] = 1.0f;
    v2->color[0] = 1.0f;
    v2->color[1] = 1.0f;
    v2->color[2] = 1.0f;
    CamGetPos(&eye);
    ShaderSet(0x604, 3, v0);
    while (n > 0) {
        MatMul(g_viewMatrix, s->matrix, m);
        GlLoadMatrix(m);
        memcpy(v0, &s->v[0], sizeof(VEC3));
        memcpy(v1, &s->v[1], sizeof(VEC3));
        memcpy(v2, &s->v[2], sizeof(VEC3));
        toEye.x = eye.x - s->matrix[12];
        toEye.y = eye.y - s->matrix[13];
        toEye.z = eye.z - s->matrix[14];
        VecNormalize(&toEye.x);
        MatRotate(&s->normal, s->matrix, &nrm);
        a = FAbs(VecDot(&toEye.x, &nrm.x));
        a -= 0.5f;
        a = FAbs(a);
        a = 0.5f - a;
        a *= 2.0f;
        alpha = a * s->alpha;
        v0->color[3] = alpha;
        v1->color[3] = alpha;
        v2->color[3] = alpha;
        ShaderDrawStrip(3);
        MatMul(s->matrix, s->spin, s->matrix);
        s->matrix[12] += s->vel.x;
        s->matrix[13] += s->vel.y;
        s->matrix[14] += s->vel.z;
        s->vel.y -= 0.005f;
        s->alpha -= 0.01f;
        if (s->alpha <= 0.0f) {
            g_shardFirst++;
            g_shardFirst %= 100;
            g_shardCount--;
        }
        n--;
        s++;
    }
}

// FUNCTION: ABH 0x436300
void ShardDraw(void)
{
    int n;
    int rest;

    if (g_shardCount) {
        if (g_shardFirst + g_shardCount > 100) {
            n = 100 - g_shardFirst;
            rest = g_shardCount - n;
            ShardDrawRun(&g_shards[g_shardFirst], n);
            ShardDrawRun(g_shards, rest);
        } else {
            ShardDrawRun(&g_shards[g_shardFirst], g_shardCount);
        }
    }
}

/* Breaks the actor's model into shards, one per strip triangle. */
// FUNCTION: ABH 0x4363d0
void ShardBurst(ACTOR *a)
{
    ACTOR_INST *inst;
    MODEL *model;
    SHARD *s;
    VEC3 ang;
    VEC3 e1;
    VEC3 e2;
    VEC3 center;
    float *m;
    int len;
    int base;
    int n;
    int *lens;
    VEC3 p0;
    VEC3 p1;
    VEC3 p2;
    int stride;
    int k;
    int left;
    int idx;
    char *verts;

    inst = &a->inst;
    model = inst->model;
    m = inst->matrix;
    switch (model->fmt) {
    case 1:
        stride = 0x40;
        break;
    default:
        stride = 0x28;
    }
    base = 0;
    n = model->stripCount;
    lens = model->strips;
    verts = model->verts;
    while (n) {
        len = *lens++;
        n--;
        left = len;
        idx = base;
        k = 0;
        while (left > 2) {
            MatTransform((VEC3 *)(verts + stride * idx), m, &p0);
            MatTransform((VEC3 *)(verts + stride * (idx + 1)), m, &p1);
            MatTransform((VEC3 *)(verts + stride * (idx + 2)), m, &p2);
            k++;
            left--;
            idx++;
            s = &g_shards[g_shardNext];
            if (g_shardCount < 100) {
                g_shardCount++;
            } else {
                g_shardFirst++;
                g_shardFirst %= 100;
            }
            g_shardNext++;
            g_shardNext %= 100;
            s->alpha = 1.0f;
            s->v[0].x = p0.x;
            s->v[0].y = p0.y;
            s->v[0].z = p0.z;
            s->v[1].x = p1.x;
            s->v[1].y = p1.y;
            s->v[1].z = p1.z;
            s->v[2].x = p2.x;
            s->v[2].y = p2.y;
            s->v[2].z = p2.z;
            center.x = (p0.x + p1.x + p2.x) * 0.33333f;
            center.y = (p0.y + p1.y + p2.y) * 0.33333f;
            center.z = (p0.z + p1.z + p2.z) * 0.33333f;
            s->v[0].x -= center.x;
            s->v[0].y -= center.y;
            s->v[0].z -= center.z;
            s->v[1].x -= center.x;
            s->v[1].y -= center.y;
            s->v[1].z -= center.z;
            s->v[2].x -= center.x;
            s->v[2].y -= center.y;
            s->v[2].z -= center.z;
            e1.x = s->v[0].x - s->v[1].x;
            e1.y = s->v[0].y - s->v[1].y;
            e1.z = s->v[0].z - s->v[1].z;
            e2.x = s->v[0].x - s->v[2].x;
            e2.y = s->v[0].y - s->v[2].y;
            e2.z = s->v[0].z - s->v[2].z;
            VecCross(&s->normal, &e1, &e2);
            VecNormalize(&s->normal.x);
            MatFromTranslation(s->matrix, &center);
            s->vel.x = RandRange(-0.01f, 0.01f);
            s->vel.y = RandRange(0.0f, 0.02f);
            s->vel.z = RandRange(-0.01f, 0.01f);
            ang.x = RandRange(-0.17453294f, 0.17453294f);
            ang.y = RandRange(-0.17453294f, 0.17453294f);
            ang.z = 0;
            MatrixFromEuler(s->spin, &ang);
        }
        base += len;
    }
}
