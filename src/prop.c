/*
 * prop.c - callbacks of scenery props, installed by SpawnActor: wobble and
 * score when shot, knocked away along the shot, break or explode when hit,
 * spin about one axis, ride a path, and the plain and x-ray draws.
 *
 * Original object: functions from 0x455F80 (where it starts is not settled
 * yet; 0x454EF0 probably belongs here too).
 */
#include "abh.h"

/* Where a shot hit (the onTouch hit record). */
#define HIT_POS(hit)    ((VEC3 *)((hit) + 0x2C))

#define SPIN_STEP       0.08726646f     /* 5 degrees */

// FUNCTION: ABH 0x455f80
int Unk455F80(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    Unk437710(2, a, hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    a->owner = p;
    Unk454EF0(a);
    return 0;
}

// FUNCTION: ABH 0x456060
void Unk456060(ACTOR *a)
{
    ACTOR_INST *inst;

    if (a->state != 1) {
        PropMatrix(a);
        return;
    }
    if (a->def->flags & 8) {
        PropMatrix(a);
        return;
    }
    inst = &a->inst;
    inst->timer++;
    if ((float)inst->timer > RandF(120.0f) + 240.0f) {
        a->owner = NULL;
        Unk454EF0(a);
    }
    PropMatrix(a);
}

// FUNCTION: ABH 0x456170
int Unk456170(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 1;
    Unk437710(0, a, hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    Unk419020(p, 4);
    return 0;
}

// FUNCTION: ABH 0x456250
int Unk456250(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 0;
    Unk437710(2, a, hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    Unk419020(p, 4);
    return 0;
}

// FUNCTION: ABH 0x456340
int Unk456340(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 5;
    Unk437710(2, a, hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    Unk419020(p, 4);
    return 0;
}

// FUNCTION: ABH 0x456430
int Unk456430(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 5;
    Unk437710(2, a, hit, inst, &a->pos);
    PropTouchKnock(a, p, hit);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    Unk419020(p, 4);
    return 0;
}

/* Loses a fifth of its health per shot, then blows up and turns into its
   broken model. */
// FUNCTION: ABH 0x456530
int PropTouchDamage(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 5;
    Unk437710(2, a, hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        Unk419020(p, 5);
        a->state = 4;
        a->onEffect = NULL;
        Unk4335D0(HIT_POS(hit), 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        Unk450480(inst, inst->unk3D0);
    }
    return 0;
}

/* Blast test: a knockable prop inside the radius flies away from it. */
// FUNCTION: ABH 0x456700
int PropHitKnock(ACTOR *a, VEC3 *p, float radius)
{
    float dist;
    ACTOR_INST *inst;

    inst = &a->inst;
    dist = Unk44B560(&a->pos, p);
    if (dist < radius && a->onTouch == PropTouchKnock) {
        a->state = 4;
        a->moving = 1;
        a->unk194 = 0;
        a->vel.x = a->pos.x - p->x;
        a->vel.y = a->pos.y - p->y;
        a->vel.z = a->pos.z - p->z;
        VecSetLength(&a->vel.x, 0.5f);
        a->gravity = -0.005f;
    }
    return 0;
}

// FUNCTION: ABH 0x456840
int Unk456840(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 10;
    if (a->state != 1)
        return 0;
    Unk419020(p, 5);
    a->state = 4;
    return 0;
}

/* Shot: flies off along the shooter's aim. */
// FUNCTION: ABH 0x4568d0
int PropTouchKnock(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 dir;
    VEC3 d;

    inst = &a->inst;
    a->state = 4;
    Unk419020(p, 4);
    a->moving = 1;
    a->unk194 = 0;
    dir.x = p->aimDir.x;
    dir.y = p->aimDir.y;
    dir.z = p->aimDir.z;
    a->vel.x = dir.x;
    a->vel.y = dir.y;
    a->vel.z = dir.z;
    VecSetLength(&a->vel.x, 0.2f);
    a->gravity = -0.005f;
    d.x = HIT_POS(hit)->x - a->pos.x;
    d.y = HIT_POS(hit)->y - a->pos.y;
    d.z = HIT_POS(hit)->z - a->pos.z;
    a->unk15C = d.x;
    return 0;
}

/* onUpdate of a part pinned to a bone of another actor. */
// FUNCTION: ABH 0x456a30
int PropFollowBone(ACTOR *a)
{
    ACTOR_INST *inst;
    BODY *body;

    inst = &a->inst;
    Unk44D840(inst->matrix, &a->ang, &inst->attachOfs, a->scale);
    body = inst->attach->body;
    MatMul(body->skel->bones[inst->bone], inst->matrix, inst->matrix);
    a->pos.x = inst->matrix[12];
    a->pos.y = inst->matrix[13];
    a->pos.z = inst->matrix[14];
    Unk44DC30(inst->matrix2, inst->matrix);
    return 0;
}

/* Builds the matrix from pos/ang/scale, rocking it while a wobble lasts. */
// FUNCTION: ABH 0x456b30
int PropMatrix(ACTOR *a)
{
    ACTOR_INST *inst;
    float m[16];
    float ang;

    inst = &a->inst;
    Unk44D840(inst->matrix, &a->ang, &a->pos, a->scale);
    if (a->wobble > 0) {
        ang = a->wobble * 0.5f;
        if (a->wobble & 1)
            ang = ang * 3.1415927f / 180.0f;
        else
            ang = -(ang * 3.1415927f / 180.0f);
        Unk44CD00(ang, m);
        MatMul(inst->matrix, m, inst->matrix);
        a->wobble--;
    }
    Unk44DC30(inst->matrix2, inst->matrix);
    return 0;
}

// FUNCTION: ABH 0x456c70
int PropPathAnimate(ACTOR *a)
{
    PathAnimate(a);
    PropMatrix(a);
    return 0;
}

// FUNCTION: ABH 0x456cc0
int PropPathLoop(ACTOR *a)
{
    if (PathAnimate(a))
        a->pathT = a->pathStart;
    PropMatrix(a);
    return 0;
}

// FUNCTION: ABH 0x456d30
int PropPathSync(ACTOR *a)
{
    PathSync(a);
    PropMatrix(a);
    return 0;
}

// FUNCTION: ABH 0x456d80
int PropSpinX(ACTOR *a)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    Unk44D840(inst->matrix, &a->ang, &a->pos, a->scale);
    a->ang.x = a->ang.x + SPIN_STEP;
    Unk44DC30(inst->matrix2, inst->matrix);
    return 0;
}

// FUNCTION: ABH 0x456e20
int PropSpinY(ACTOR *a)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    Unk44D840(inst->matrix, &a->ang, &a->pos, a->scale);
    a->ang.y = a->ang.y + SPIN_STEP;
    Unk44DC30(inst->matrix2, inst->matrix);
    return 0;
}

// FUNCTION: ABH 0x456ec0
int PropSpinZ(ACTOR *a)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    Unk44D840(inst->matrix, &a->ang, &a->pos, a->scale);
    a->ang.z = a->ang.z + SPIN_STEP;
    Unk44DC30(inst->matrix2, inst->matrix);
    return 0;
}

// FUNCTION: ABH 0x456f60
void PropPathStep(ACTOR *a)
{
    PathStep(a);
    PropMatrix(a);
}

// FUNCTION: ABH 0x456fb0
int PropInitPathStep(ACTOR *a)
{
    a->onUpdate = PropPathStep;
    return 0;
}

// FUNCTION: ABH 0x456ff0
int PropDraw(ACTOR *a)
{
    ACTOR_INST *inst;
    float m[16];
    MODEL *model;

    inst = &a->inst;
    MatMul(g_viewMatrix, inst->matrix, m);
    model = inst->model;
    if (inst->texFlags & 1) {
        switch (a->type) {
        case 0x201E5:
            model->tex1 = Unk42BE50(0);
            break;
        default:
            model->tex1 = Unk42BE50(inst->tex);
        }
    }
    Unk4440D0(&a->pos, 1.0f);
    GlLoadMatrix(m);
    if (a == g_unk716345C)
        ModelDrawBlink(model);
    else
        ModelDraw(model);
    return 0;
}

// FUNCTION: ABH 0x457110
int PropDrawXray(ACTOR *a, float *rect, unsigned int color)
{
    ACTOR_INST *inst;
    float m[16];
    MODEL *model;

    inst = &a->inst;
    MatMul(g_viewMatrix, inst->matrix, m);
    model = inst->model;
    model->color = color;
    Unk4440D0(&a->pos, 1.0f);
    GlLoadMatrix(m);
    ModelDrawXray(model, rect);
    return 0;
}

/* Blast test: explodes and is removed. */
// FUNCTION: ABH 0x4571d0
int PropHitExplode(ACTOR *a, VEC3 *p, float radius)
{
    float dist;
    ACTOR_INST *inst;

    if (a->state != 1)
        return 0;
    dist = Unk44B560(&a->pos, p);
    if (dist < radius) {
        inst = &a->inst;
        a->health = 0.0f;
        a->state = 4;
        a->onEffect = NULL;
        Unk4335D0(&a->pos, 3.0f, 1.0f, a->owner);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        ActorRemove(a);
        return 1;
    }
    return 0;
}

/* Blast test: explodes and turns into its broken model. */
// FUNCTION: ABH 0x457310
int PropHitBreak(ACTOR *a, VEC3 *p, float radius)
{
    float dist;
    ACTOR_INST *inst;

    if (a->state != 1)
        return 0;
    dist = Unk44B560(&a->pos, p);
    if (dist < radius) {
        inst = &a->inst;
        a->health = 0.0f;
        a->state = 4;
        a->onEffect = NULL;
        Unk4335D0(&a->pos, 3.0f, 1.0f, a->owner);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        Unk450480(inst, inst->unk3D0);
        return 1;
    }
    return 0;
}
