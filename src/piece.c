/*
 * piece.c - model pieces: chunks of a broken prop, a hierarchy mesh or the
 * queen's hide flung out as whole models that tumble, fall, bounce off the
 * scenery (losing half their speed each time) and vanish after ten
 * bounces, on stopping or below y -200. Pieces can trail drops (blood.c)
 * of yellow-green acid or white. Up to 64 pieces in a ring.
 *
 * Original object boundaries: functions 0x435410..0x435EDF, bss
 * 0x69FB320..0x69FE45F. Driven from effects.c.
 */
#include "abh.h"

#define PIECE_ACID      1           /* trails yellow-green acid drops */
#define PIECE_SMOKE     2           /* trails white drops */

/* A piece, 0xA4 bytes. */
struct PIECE {
    int active;                     /* 0x00 */
    int flags;                      /* 0x04: PIECE_* */
    VEC3 pos;                       /* 0x08 */
    VEC3 vel;                       /* 0x14 */
    VEC3 acc;                       /* 0x20 */
    VEC3 ang;                       /* 0x2C */
    VEC3 angVel;                    /* 0x38 */
    VEC3 angDamp;                   /* 0x44 */
    VEC3 scale;                     /* 0x50 */
    int bounces;                    /* 0x5C */
    MODEL *model;                   /* 0x60 */
    float matrix[16];               /* 0x64 */
};

// GLOBAL: ABH 0x69fb320
int g_pieceNext;

// GLOBAL: ABH 0x69fbb60
PIECE g_pieces[64];

// FUNCTION: ABH 0x435410
void PieceInit(void)
{
    int i;
    PIECE *p;

    g_pieceNext = 0;
    for (i = 0; i < 64; i++) {
        p = &g_pieces[i];
        p->active = 0;
    }
}

// FUNCTION: ABH 0x435490
void PieceReset(void)
{
    PieceInit();
}

// FUNCTION: ABH 0x4354d0
void PieceClear(void)
{
    PieceInit();
}

// FUNCTION: ABH 0x435510
void PieceUpdate(void)
{
    int i;
    PIECE *p;
    VEC3 hit;
    VEC3 normal;
    float speed;
    float d;
    VEC3 refl;

    Unk42D1C0();
    for (i = 0; i < 64; i++) {
        p = &g_pieces[i];
        if (p->active) {
            if (Unk42B150(&p->pos, &p->vel, &hit, &normal)) {
                p->bounces++;
                speed = VecNormalize(&p->vel.x);
                d = VecDot(&normal.x, &p->vel.x) * 2.0f;
                refl.x = p->vel.x - d * normal.x;
                refl.y = p->vel.y - d * normal.y;
                refl.z = p->vel.z - d * normal.z;
                VecNormalize(&refl.x);
                if (speed <= 0.01f || p->bounces > 10) {
                    p->vel.x = 0;
                    p->vel.y = 0;
                    p->vel.z = 0;
                    p->active = 0;
                } else {
                    p->vel.x = 0.5f * speed * refl.x;
                    p->vel.y = 0.5f * speed * refl.y;
                    p->vel.z = 0.5f * speed * refl.z;
                }
            } else {
                if (p->flags & PIECE_ACID)
                    BloodAdd(&p->pos, &g_unkA05728, g_unk520E88, g_unk520E98);
                if (p->flags & PIECE_SMOKE)
                    BloodAdd(&p->pos, &g_unkA05728, g_unk520EC8, g_unk520ED8);
                p->pos.x += p->vel.x;
                p->pos.y += p->vel.y;
                p->pos.z += p->vel.z;
                p->ang.x += p->angVel.x;
                p->ang.y += p->angVel.y;
                p->ang.z += p->angVel.z;
                p->vel.x += p->acc.x;
                p->vel.y += p->acc.y;
                p->vel.z += p->acc.z;
                p->angVel.x *= p->angDamp.x;
                p->angVel.y *= p->angDamp.y;
                p->angVel.z *= p->angDamp.z;
            }
            if (p->pos.y < -200.0f)
                p->active = 0;
            MatFromAnglesPosScale(p->matrix, &p->ang, &p->pos, &p->scale.x);
        }
    }
    Unk42D210(0x15);
}

// FUNCTION: ABH 0x4358b0
void PieceDraw(void)
{
    int i;
    PIECE *p;
    float m[16];
    MODEL *model;
    VEC3 light;
    VEC3 eye;

    CamGetPos(&eye);
    light.x = 0;
    light.y = 0;
    light.z = 5.0f;
    MatTransform(&light, g_unk71636FC, &light);
    light.x += eye.x;
    light.y += eye.y;
    light.z += eye.z;
    LightSelect(&light, 1.0f);
    Unk42D1C0();
    for (i = 0; i < 64; i++) {
        p = &g_pieces[i];
        if (p->active) {
            MatMul(g_viewMatrix, p->matrix, m);
            model = p->model;
            GlLoadMatrix(m);
            ModelDraw(model);
        }
    }
    Unk42D210(0x16);
}

/* Takes the next slot of the ring, cutting short the piece in it. */
// FUNCTION: ABH 0x4359f0
PIECE *PieceAlloc(void)
{
    PIECE *p;

    p = &g_pieces[g_pieceNext];
    g_pieceNext++;
    g_pieceNext %= 64;
    return p;
}

/* A piece of model at pos, turned by ang, thrown up at random. */
// FUNCTION: ABH 0x435a70
PIECE *PieceAdd(int n, VEC3 *pos, VEC3 *ang, MODEL *model, int flags)
{
    PIECE *p;
    VEC3 camVel;

    p = PieceAlloc();
    if (!p)
        return 0;
    p->flags = flags;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->ang.x = ang->x;
    p->ang.y = ang->y;
    p->ang.z = ang->z;
    p->scale.x = 1.0f;
    p->scale.y = 1.0f;
    p->scale.z = 1.0f;
    p->vel.x = RandRange(-0.08f, 0.08f);
    p->vel.y = RandRange(0.0f, 0.13f);
    p->vel.z = RandRange(-0.08f, 0.08f);
    if (g_unk7163824) {
        CamGetVel(&camVel);
        p->vel.x += camVel.x * 0.5f;
        p->vel.y += camVel.y * 0.5f;
        p->vel.z += camVel.z * 0.5f;
    }
    p->angVel.x = RandRange(-0.34906587f, 0.34906587f);
    p->angVel.y = RandRange(-0.34906587f, 0.34906587f);
    p->angVel.z = 0;
    p->acc.x = 0;
    p->acc.y = -0.005f;
    p->acc.z = 0;
    p->angDamp.x = 0.99f;
    p->angDamp.y = 0.99f;
    p->angDamp.z = 0.99f;
    p->bounces = 0;
    MatIdentity(p->matrix);
    p->active = 1;
    p->model = model;
    return p;
}

/* A piece of model type (ModelGet). */
// FUNCTION: ABH 0x435cd0
PIECE *PieceSpawn(int n, VEC3 *pos, VEC3 *ang, int type, int flags)
{
    MODEL *model;

    model = ModelGet(type);
    if (model)
        return PieceAdd(n, pos, ang, model, flags);
    return 0;
}

/* A piece of model placed by the matrix m. */
// FUNCTION: ABH 0x435d50
PIECE *PieceFromMatrix(float *m, MODEL *model, int flags)
{
    VEC3 ang;
    VEC3 pos;

    pos.x = m[12];
    pos.y = m[13];
    pos.z = m[14];
    MatToEuler(&ang, m);
    return PieceAdd(1, &pos, &ang, model, flags);
}

/* Throws p out along m's z axis, give or take 5 degrees up and 30 to the
   side, and a little upwards. */
// FUNCTION: ABH 0x435de0
void PieceFling(PIECE *p, MATRIX m)
{
    VEC3 v;
    VEC3 ang;
    float rot[16];

    ang.x = RandRange(-0.08726646f, 0.08726646f);
    ang.y = RandRange(-0.5235988f, 0.5235988f);
    ang.z = 0;
    MatrixFromEuler(rot, &ang);
    MatRotate((VEC3 *)g_axisZ, rot, &v);
    MatRotate(&v, m.m, &v);
    VecSetLength(&v.x, 0.05f);
    p->vel = v;
    p->vel.y += RandRange(0.0f, 0.08f);
}
