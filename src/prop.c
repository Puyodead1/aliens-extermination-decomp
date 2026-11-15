/*
 * prop.c - callbacks of scenery props, installed by SpawnActor: wobble and
 * score when shot, knocked away along the shot, break or explode when hit,
 * spin about one axis, ride a path, and the plain and x-ray draws.
 *
 * Original object boundaries: functions 0x452810..0x45D3BF. The model helpers
 * just below it (0x450380..0x45280F) look like a separate object.
 */
#include "abh.h"

/* Where a shot hit (the onTouch hit record). */
#define HIT_POS(hit)    ((VEC3 *)((hit) + 0x2C))

#define SPIN_STEP       0.08726646f     /* 5 degrees */

/* Shot once: wobbles, plays a sound and goes dead (stops updating). */
// FUNCTION: ABH 0x452810
int Unk452810(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 10;
    if (a->health <= 0.0f)
        return 0;
    SoundPlay3D(Unk4977F0(4) + 0x28, -1, 0, 1.0f, 1.0f, a->pos);
    a->health = 0;
    a->onUpdate = NULL;
    return 0;
}

/* Counts pathT from 0 to 2 over and over. */
// FUNCTION: ABH 0x452900
int Unk452900(ACTOR *a)
{
    MODEL *model;
    ACTOR_INST *inst;

    inst = &a->inst;
    model = inst->model;
    a->pathT = a->pathT + 1.0f;
    if (a->pathT > 2.0f)
        a->pathT = 0;
    PropMatrix(a);
    return 0;
}

/* Loads the prop's matrix and draws nothing. */
// FUNCTION: ABH 0x4529a0
int Unk4529A0(ACTOR *a)
{
    ACTOR_INST *inst;
    float m[16];
    MODEL *model;

    inst = &a->inst;
    MatMul(g_viewMatrix, inst->matrix, m);
    model = inst->model;
    GlLoadMatrix(m);
    return 0;
}

/* onUpdate of the attract-mode mover: follows its path in step with the
   camera. */
// FUNCTION: ABH 0x452a30
void Unk452A30(ACTOR *a)
{
    a->pathT = CamGetTime();
    PathSyncLerp(a);
    PropMatrix(a);
}

/* onEffect of the attract-mode mover: a glow 3 below it. */
// FUNCTION: ABH 0x452a90
int Unk452A90(ACTOR *a)
{
    LIGHT fx;
    float m[16];

    MatFromEulerPos(m, &a->ang, &a->pos);
    memset(&fx, 0, sizeof(fx));
    fx.pos.x = 0;
    fx.pos.y = -3.0f;
    fx.pos.z = 0;
    MatTransform(&fx.pos, m, &fx.pos);
    fx.color.x = 0.9f;
    fx.color.y = 0.6f;
    fx.color.z = 0.5f;
    fx.flags = LIGHT_POINT;
    fx.range = 20.0f;
    fx.end = 0;
    LightAdd(&fx);
    return 0;
}

/* In attract mode, record 0x1F1 rides its path with a glow under it. */
// FUNCTION: ABH 0x452b90
void Unk452B90(ACTOR *a)
{
    if (g_gameMode != 4)
        return;
    if (a->unk00C != 0x1f1)
        return;
    a->onUpdate = Unk452A30;
    a->onEffect = Unk452A90;
    PathStart(a, a->def->path);
    a->unkA4 = 3.0f;
    a->unkA8 = 3.0f;
    a->unkAC = 100.0f;
}

/* In attract mode, records 0x1D and 0x1F2 ride their paths. */
// FUNCTION: ABH 0x452c60
void Unk452C60(ACTOR *a)
{
    if (g_gameMode != 4)
        return;
    if (!(a->unk00C == 0x1d || a->unk00C == 0x1f2))
        return;
    a->onUpdate = (void (*)(ACTOR *))ApcRide;
    PathStart(a, a->def->path);
    a->unkA4 = 3.0f;
    a->unkA8 = 3.0f;
    a->unkAC = 100.0f;
}

/* onEffect: the glow set up by SpawnActor, placed in the prop's frame;
   bigger in attract mode. */
// FUNCTION: ABH 0x452d20
int Unk452D20(ACTOR *a)
{
    LIGHT fx;
    ACTOR_INST *inst;

    inst = &a->inst;
    memset(&fx, 0, sizeof(fx));
    fx.pos.x = inst->glowPos.x;
    fx.pos.y = inst->glowPos.y;
    fx.pos.z = inst->glowPos.z;
    MatTransform(&fx.pos, inst->matrix, &fx.pos);
    fx.color.x = inst->glowColor.x;
    fx.color.y = inst->glowColor.y;
    fx.color.z = inst->glowColor.z;
    fx.flags = LIGHT_POINT;
    if (g_gameMode == 4)
        fx.range = 10.0f;
    else
        fx.range = 3.0f;
    fx.end = 0;
    LightAdd(&fx);
    return 0;
}

/* Script command: starts the actor spawned from record id along its path,
   with the sound that goes with its type. Type 0x201D2 instead starts its
   two parts (0x201D3, 0x201D4). */
// FUNCTION: ABH 0x452e60
void Unk452E60(int id)
{
    ACTOR *a;
    ACTOR_INST *inst;
    ACTOR *child;

    a = ActorById2(id);
    if (a == NULL)
        return;
    if (a->type == 0x40003) {
        GuntriCharge(a);
        return;
    }
    if (a->unk014 != 0x20000)
        return;
    inst = &a->inst;
    switch (a->type) {
    case 0x20124:
        SoundPlay3D(0x30, -1, 0, 1.0f, 1.0f, a->pos);
        break;
    case 0x200e8:
        SoundPlay3D(0x31, -1, 0, 1.0f, 1.0f, a->pos);
        break;
    case 0x201d2:
        child = ActorChild(a, 0x201d4);
        if (child != NULL) {
            child->basePos = child->pos;
            child->baseAng = child->ang;
            child->pathStep = 1.0f;
            child->onUpdate = (void (*)(ACTOR *))PropPathAnimate;
        }
        child = ActorChild(a, 0x201d3);
        if (child != NULL) {
            child->basePos = child->pos;
            child->baseAng = child->ang;
            child->pathStep = 1.0f;
            child->onUpdate = (void (*)(ACTOR *))PropPathAnimate;
        }
        return;
    case 0x200a6:
    case 0x200a7:
    case 0x20168:
    case 0x20169:
    case 0x2016a:
    case 0x2016b:
        SoundPlay3D(Unk4977F0(4) + 0x39, -1, 0, 1.0f, 1.0f, a->pos);
        break;
    case 0x20034:
    case 0x20035:
    case 0x2007d:
    case 0x2007e:
    case 0x20081:
    case 0x20082:
    case 0x20134:
    case 0x20135:
        SoundPlay3D(0x3d, -1, 0, 1.0f, 1.0f, a->pos);
        break;
    case 0x20173:
    case 0x20174:
        SoundPlay3D(0x3e, -1, 0, 1.0f, 1.0f, a->pos);
        break;
    }
    a->pathStep = 1.0f;
    a->onUpdate = (void (*)(ACTOR *))PropPathAnimate;
}

/* Script command: the actor spawned from record id starts looping along
   its path. */
// FUNCTION: ABH 0x4533f0
void Unk4533F0(int id)
{
    ACTOR *a;
    ACTOR_INST *inst;

    a = ActorById2(id);
    if (a == NULL)
        return;
    if (a->unk014 != 0x20000)
        return;
    inst = &a->inst;
    a->pathStep = 1.0f;
    a->onUpdate = (void (*)(ACTOR *))PropPathLoop;
}
/* Loses a fifth of its health per shot, then smokes, turns into its broken
   model and drops eleven pieces below it. */
// FUNCTION: ABH 0x453480
int Unk453480(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;

    inst = &a->inst;
    a->wobble = 10;
    PfxPlayHitOn(7, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(0x32, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 6);
        a->state = 4;
        a->onEffect = NULL;
        PfxPlay(8, &a->pos, &a->ang);
        InstSetModel(inst, inst->unk3D0);
        pos.x = a->pos.x + 0.180022f;
        pos.y = a->pos.y + -0.894896f;
        pos.z = a->pos.z + 0.004187f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200b2, 0);
        pos.x = a->pos.x + 0.295393f;
        pos.y = a->pos.y + -1.278768f;
        pos.z = a->pos.z + -0.00288f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200b3, 0);
        pos.x = a->pos.x + 0.037144f;
        pos.y = a->pos.y + -1.69975f;
        pos.z = a->pos.z + -0.016469f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200b4, 0);
        pos.x = a->pos.x + 0.13587f;
        pos.y = a->pos.y + -1.277756f;
        pos.z = a->pos.z + -0.078916f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200b5, 0);
        pos.x = a->pos.x + 0.125352f;
        pos.y = a->pos.y + -1.676697f;
        pos.z = a->pos.z + -0.115314f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200b6, 0);
        pos.x = a->pos.x + 0.208439f;
        pos.y = a->pos.y + -2.031677f;
        pos.z = a->pos.z + -0.068712f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200b7, 0);
        pos.x = a->pos.x + 0.059062f;
        pos.y = a->pos.y + -2.007509f;
        pos.z = a->pos.z + 0.073067f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200b8, 0);
        pos.x = a->pos.x + 0.325008f;
        pos.y = a->pos.y + -2.507859f;
        pos.z = a->pos.z + -0.006562f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200b9, 0);
        pos.x = a->pos.x + -0.131664f;
        pos.y = a->pos.y + -2.592936f;
        pos.z = a->pos.z + -0.038352f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200ba, 0);
        pos.x = a->pos.x + 0.108407f;
        pos.y = a->pos.y + -2.799317f;
        pos.z = a->pos.z + 0.0f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200bb, 0);
        pos.x = a->pos.x + 0.287593f;
        pos.y = a->pos.y + -2.821807f;
        pos.z = a->pos.z + 0.0f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x200bc, 0);
    }
    return 0;
}
/* Loses a fifth of its health per shot, then breaks into eight pieces and
   turns into its broken model. */
// FUNCTION: ABH 0x453c10
int Unk453C10(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;

    inst = &a->inst;
    a->wobble = 10;
    SoundPlay3D(0x32, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 6);
        a->state = 4;
        a->onEffect = NULL;
        InstSetModel(inst, inst->unk3D0);
        pos.x = a->pos.x + 0.081368f;
        pos.y = a->pos.y + 1.061737f;
        pos.z = a->pos.z + 0.062297f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20126, 0);
        pos.x = a->pos.x + -0.087736f;
        pos.y = a->pos.y + 0.956509f;
        pos.z = a->pos.z + 0.184551f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20127, 0);
        pos.x = a->pos.x + -0.051647f;
        pos.y = a->pos.y + 0.368537f;
        pos.z = a->pos.z + -0.136332f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20128, 0);
        pos.x = a->pos.x + -0.213216f;
        pos.y = a->pos.y + 0.260815f;
        pos.z = a->pos.z + 0.268469f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20129, 0);
        pos.x = a->pos.x + 0.114944f;
        pos.y = a->pos.y + 0.539348f;
        pos.z = a->pos.z + 0.214822f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2012a, 0);
        pos.x = a->pos.x + 0.178554f;
        pos.y = a->pos.y + 0.393221f;
        pos.z = a->pos.z + -0.062961f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2012b, 0);
        pos.x = a->pos.x + -0.04142f;
        pos.y = a->pos.y + 0.424032f;
        pos.z = a->pos.z + 0.25058f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2012c, 0);
        pos.x = a->pos.x + -0.01613f;
        pos.y = a->pos.y + 0.983972f;
        pos.z = a->pos.z + 0.085863f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20133, 0);
    }
    return 0;
}
/* Shot: wobbles and sheds five pieces each time; dies when its health
   (a fifth per shot) is gone. */
// FUNCTION: ABH 0x4541b0
int Unk4541B0(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;

    inst = &a->inst;
    a->wobble = 5;
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.435225f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x2012e, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.330535f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x2012f, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.255776f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x20130, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.387909f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x20131, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.178269f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x20132, 0);
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 4);
        a->state = 4;
        a->onEffect = NULL;
    }
    return 0;
}

/* Loses a fifth of its health per shot, then explodes into its broken
   model and drops the part 0x2000E riding on it, which tumbles away. */
// FUNCTION: ABH 0x4545a0
int Unk4545A0(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 10;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 5);
        a->state = 4;
        a->onEffect = NULL;
        BlastAdd(HIT_POS(hit), 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        InstSetModel(inst, inst->unk3D0);
        a = ActorChild(a, 0x2000e);
        if (a != NULL) {
            a->moving = 1;
            a->unk194 = 0;
            a->gravity = -0.005f;
            a->vel.y = -0.1f;
            a->unk15C = 0.034906585f;
            a->unk158 = 0.017453292f;
            a->onUpdate = (void (*)(ACTOR *))PropMatrix;
        }
    }
    return 0;
}
/* Loses a fifth of its health per shot, then explodes and is taken away
   by EffectsRemoveActor. */
// FUNCTION: ABH 0x454800
int Unk454800(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 10;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 5);
        a->state = 4;
        a->onEffect = NULL;
        BlastAdd(HIT_POS(hit), 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(4) + 0x28, -1, 0, 1.0f, 1.0f, a->pos);
        EffectsRemoveActor(a);
    }
    return 0;
}

/* As Unk454800, but switches to the broken model first. */
// FUNCTION: ABH 0x454970
int Unk454970(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 10;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 5);
        a->state = 4;
        a->onEffect = NULL;
        BlastAdd(HIT_POS(hit), 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(4) + 0x28, -1, 0, 1.0f, 1.0f, a->pos);
        InstSetModel(inst, inst->unk3D0);
        EffectsRemoveActor(a);
    }
    return 0;
}

/* Loses a fifth of its health per shot, then turns into its broken model
   (no explosion). */
// FUNCTION: ABH 0x454b00
int Unk454B00(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 10;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 5);
        a->state = 4;
        a->onEffect = NULL;
        SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
        InstSetModel(inst, inst->unk3D0);
    }
    return 0;
}

/* Two-stage break: at half health it blows a hole and changes to its
   damaged model, at zero it explodes into its wreck model. */
// FUNCTION: ABH 0x454cb0
int Unk454CB0(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    float old;

    inst = &a->inst;
    a->wobble = 10;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    old = a->health;
    a->health = a->health - 0.2f;
    if (old > 0.5f && a->health <= 0.5f) {
        BlastAdd(HIT_POS(hit), 3.0f, 1.0f, p);
        InstSetModel(inst, inst->unk3D0);
    }
    if (a->health <= 0.0f) {
        PlayerScore(p, 5);
        a->state = 4;
        a->onEffect = NULL;
        BlastAdd(HIT_POS(hit), 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        InstSetModel(inst, inst->unk3D4);
    }
    return 0;
}

/* Blows the prop apart: the cap (0x10001) is tossed towards the camera,
   one part is swapped for its debris, another bursts into 21 pieces, then
   an explosion and the broken model. */
// FUNCTION: ABH 0x454ef0
int Unk454EF0(ACTOR *a)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;
    void *piece;
    ACTOR *part;
    VEC3 at;

    if (a->state != 1)
        return 0;
    inst = &a->inst;
    SoundPlay3D(Unk4977F0(2) + 0x20, -1, 0, 1.0f, 1.0f, a->pos);
    a->state = 8;
    part = ActorChild(a, 0x10001);
    if (part) {
        HuggyJumpOut(part);
        part->parent = NULL;
    }
    part = ActorChild(a, 0x20189);
    if (part) {
        PieceSpawn(1, &part->pos, &part->ang, 0x20189, 0);
        ActorRemove(part);
    }
    part = ActorChild(a, 0x2018a);
    if (part) {
    pos.x = part->pos.x + 0.075f;
    pos.y = part->pos.y + 2.197701f;
    pos.z = part->pos.z + -0.15f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2018d, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.15f;
    pos.y = part->pos.y + 2.172305f;
    pos.z = part->pos.z + 0.15f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2018e, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + -0.15f;
    pos.y = part->pos.y + 2.225065f;
    pos.z = part->pos.z + 0.075f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2018f, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + -0.15f;
    pos.y = part->pos.y + 2.094562f;
    pos.z = part->pos.z + -0.15f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20190, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + -0.15f;
    pos.y = part->pos.y + 1.449587f;
    pos.z = part->pos.z + 0.15f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20191, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + -0.15f;
    pos.y = part->pos.y + 1.587368f;
    pos.z = part->pos.z + -0.15f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20192, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.054904f;
    pos.y = part->pos.y + 1.506559f;
    pos.z = part->pos.z + -0.225f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20193, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.129904f;
    pos.y = part->pos.y + 1.498284f;
    pos.z = part->pos.z + 0.225f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20194, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.225f;
    pos.y = part->pos.y + 1.613117f;
    pos.z = part->pos.z + -0.054904f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20195, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.204904f;
    pos.y = part->pos.y + 1.654543f;
    pos.z = part->pos.z + 0.204904f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20196, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.0f;
    pos.y = part->pos.y + 1.637148f;
    pos.z = part->pos.z + 0.279904f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20197, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + -0.225f;
    pos.y = part->pos.y + 1.632231f;
    pos.z = part->pos.z + 0.054904f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20198, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.054904f;
    pos.y = part->pos.y + 1.734122f;
    pos.z = part->pos.z + -0.225f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20199, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.15f;
    pos.y = part->pos.y + 1.953527f;
    pos.z = part->pos.z + 0.15f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2019a, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.279904f;
    pos.y = part->pos.y + 1.781083f;
    pos.z = part->pos.z + 0.0f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2019b, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.225f;
    pos.y = part->pos.y + 2.137975f;
    pos.z = part->pos.z + -0.054904f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2019c, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.129904f;
    pos.y = part->pos.y + 1.987908f;
    pos.z = part->pos.z + -0.225f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2019d, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + -0.15f;
    pos.y = part->pos.y + 1.912193f;
    pos.z = part->pos.z + -0.15f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2019e, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + -0.279904f;
    pos.y = part->pos.y + 2.053885f;
    pos.z = part->pos.z + 0.075f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2019f, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + -0.129904f;
    pos.y = part->pos.y + 1.876269f;
    pos.z = part->pos.z + 0.225f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201a0, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = part->pos.x + 0.0f;
    pos.y = part->pos.y + 1.980602f;
    pos.z = part->pos.z + 0.279904f;
    ang.x = part->ang.x + 0.0f;
    ang.y = part->ang.y + 0.0f;
    ang.z = part->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201a1, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
        ActorRemove(part);
    }
    at = a->pos;
    at.y = at.y + 0.5;
    a->state = 4;
    a->onEffect = NULL;
    BlastAdd(&at, 3.0f, 1.0f, a->owner);
    SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
    InstSetModel(inst, inst->unk3D0);
    return 0;
}
// FUNCTION: ABH 0x455f80
int Unk455F80(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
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
    PfxPlayHitOn(0, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    PlayerScore(p, 4);
    return 0;
}

// FUNCTION: ABH 0x456250
int Unk456250(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 0;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    PlayerScore(p, 4);
    return 0;
}

// FUNCTION: ABH 0x456340
int Unk456340(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 5;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    PlayerScore(p, 4);
    return 0;
}

// FUNCTION: ABH 0x456430
int Unk456430(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 5;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    PropTouchKnock(a, p, hit);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    PlayerScore(p, 4);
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
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 5);
        a->state = 4;
        a->onEffect = NULL;
        BlastAdd(HIT_POS(hit), 3.0f, 1.0f, p);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        InstSetModel(inst, inst->unk3D0);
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
    dist = VecDist(&a->pos, p);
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
    PlayerScore(p, 5);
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
    PlayerScore(p, 4);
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
    MatFromAnglesPosScale(inst->matrix, &a->ang, &inst->attachOfs, a->scale);
    body = inst->attach->body;
    MatMul(body->skel->bones[inst->bone], inst->matrix, inst->matrix);
    a->pos.x = inst->matrix[12];
    a->pos.y = inst->matrix[13];
    a->pos.z = inst->matrix[14];
    MatGetRotation(inst->matrix2, inst->matrix);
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
    MatFromAnglesPosScale(inst->matrix, &a->ang, &a->pos, a->scale);
    if (a->wobble > 0) {
        ang = a->wobble * 0.5f;
        if (a->wobble & 1)
            ang = ang * 3.1415927f / 180.0f;
        else
            ang = -(ang * 3.1415927f / 180.0f);
        MatRotX(ang, m);
        MatMul(inst->matrix, m, inst->matrix);
        a->wobble--;
    }
    MatGetRotation(inst->matrix2, inst->matrix);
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
    MatFromAnglesPosScale(inst->matrix, &a->ang, &a->pos, a->scale);
    a->ang.x = a->ang.x + SPIN_STEP;
    MatGetRotation(inst->matrix2, inst->matrix);
    return 0;
}

// FUNCTION: ABH 0x456e20
int PropSpinY(ACTOR *a)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    MatFromAnglesPosScale(inst->matrix, &a->ang, &a->pos, a->scale);
    a->ang.y = a->ang.y + SPIN_STEP;
    MatGetRotation(inst->matrix2, inst->matrix);
    return 0;
}

// FUNCTION: ABH 0x456ec0
int PropSpinZ(ACTOR *a)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    MatFromAnglesPosScale(inst->matrix, &a->ang, &a->pos, a->scale);
    a->ang.z = a->ang.z + SPIN_STEP;
    MatGetRotation(inst->matrix2, inst->matrix);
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
            model->tex1 = ChunkTex(0);
            break;
        default:
            model->tex1 = ChunkTex(inst->tex);
        }
    }
    LightSelect(&a->pos, 1.0f);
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
    LightSelect(&a->pos, 1.0f);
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
    dist = VecDist(&a->pos, p);
    if (dist < radius) {
        inst = &a->inst;
        a->health = 0.0f;
        a->state = 4;
        a->onEffect = NULL;
        BlastAdd(&a->pos, 3.0f, 1.0f, a->owner);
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
    dist = VecDist(&a->pos, p);
    if (dist < radius) {
        inst = &a->inst;
        a->health = 0.0f;
        a->state = 4;
        a->onEffect = NULL;
        BlastAdd(&a->pos, 3.0f, 1.0f, a->owner);
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        InstSetModel(inst, inst->unk3D0);
        return 1;
    }
    return 0;
}

/* Shot: breaks into its pieces, each placed at its offset in the prop's
   frame, and is removed. Types without a piece list just burst. */
// FUNCTION: ABH 0x457460
int Unk457460(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    ACTOR *child;
    ACTOR_DEF *def;
    VEC3 ofs;
    float *m;

    inst = &a->inst;
    SoundPlay3D(Unk4977F0(2) + 0x20, -1, 0, 1.0f, 1.0f, a->pos);
    switch (a->type) {
    case 0x20031:
        PlayerScore(p, 5);
        child = SpawnChild(a, 0x20152, a->def);
        child->pos.x = a->pos.x;
        child->pos.y = a->pos.y;
        child->pos.z = a->pos.z;
        child->onShot = NULL;
        child = SpawnChild(a, 0x20151, a->def);
        child->pos.x = a->pos.x;
        child->pos.y = a->pos.y;
        child->pos.z = a->pos.z;
        ActorRemove(a);
        return 0;
    case 0x20138:
        return 0;
    case 0x20137:
        PlayerScore(p, 6);
        def = a->def;
        m = inst->matrix;
        child = SpawnChild(a, 0x20138, def);
        ofs.x = 0.0f;
        ofs.y = 0.0f;
        ofs.z = 0.0f;
        MatTransform(&ofs, m, &child->pos);
        child->parent = NULL;
        child = SpawnChild(a, 0x20139, def);
        ofs.x = -0.000895f;
        ofs.y = 0.239006f;
        ofs.z = 0.475754f;
        MatTransform(&ofs, m, &child->pos);
        child->parent = NULL;
        child = SpawnChild(a, 0x2013a, def);
        ofs.x = 0.001232f;
        ofs.y = 0.306483f;
        ofs.z = -0.381602f;
        MatTransform(&ofs, m, &child->pos);
        child->parent = NULL;
        child = SpawnChild(a, 0x2013b, def);
        ofs.x = 0.004101f;
        ofs.y = 0.034606f;
        ofs.z = -0.739457f;
        MatTransform(&ofs, m, &child->pos);
        child->parent = NULL;
        child = SpawnChild(a, 0x2013c, def);
        ofs.x = 0.001062f;
        ofs.y = -0.293041f;
        ofs.z = -0.302473f;
        MatTransform(&ofs, m, &child->pos);
        child->parent = NULL;
        child = SpawnChild(a, 0x2013d, def);
        ofs.x = 0.002951f;
        ofs.y = -0.375901f;
        ofs.z = 0.563179f;
        MatTransform(&ofs, m, &child->pos);
        child->parent = NULL;
        child = SpawnChild(a, 0x2013e, def);
        ofs.x = 0.002368f;
        ofs.y = -0.029264f;
        ofs.z = 0.731719f;
        MatTransform(&ofs, m, &child->pos);
        child->parent = NULL;
        ActorRemove(a);
        return 0;
    case 0x201bd:
        def = a->def;
        m = inst->matrix;
        child = SpawnChild(a, 0x201be, def);
        ofs.x = 0.0f;
        ofs.y = 0.184824f;
        ofs.z = 1.607044f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201bf, def);
        ofs.x = 0.0f;
        ofs.y = -0.175583f;
        ofs.z = 1.647089f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c0, def);
        ofs.x = 0.0f;
        ofs.y = -0.553772f;
        ofs.z = 1.764144f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c1, def);
        ofs.x = 0.0f;
        ofs.y = 0.652344f;
        ofs.z = 0.844029f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c2, def);
        ofs.x = 0.0f;
        ofs.y = 0.083171f;
        ofs.z = 1.071979f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c3, def);
        ofs.x = 0.0f;
        ofs.y = -0.578415f;
        ofs.z = 1.407742f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c4, def);
        ofs.x = 0.0f;
        ofs.y = -0.664666f;
        ofs.z = 0.890235f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c5, def);
        ofs.x = 0.0f;
        ofs.y = 0.479842f;
        ofs.z = -0.095492f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c6, def);
        ofs.x = 0.0f;
        ofs.y = 0.129377f;
        ofs.z = 0.634562f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c7, def);
        ofs.x = 0.0f;
        ofs.y = 0.209467f;
        ofs.z = -0.203306f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c8, def);
        ofs.x = 0.0f;
        ofs.y = -0.101653f;
        ofs.z = 0.375809f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201c9, def);
        ofs.x = 0.0f;
        ofs.y = -0.664666f;
        ofs.z = 0.070849f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201ca, def);
        ofs.x = 0.0f;
        ofs.y = -0.372028f;
        ofs.z = -0.203306f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201cb, def);
        ofs.x = 0.0f;
        ofs.y = 0.575334f;
        ofs.z = -1.025773f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201cc, def);
        ofs.x = 0.0f;
        ofs.y = -0.006161f;
        ofs.z = -0.791663f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201cd, def);
        ofs.x = 0.0f;
        ofs.y = -0.473681f;
        ofs.z = -1.050416f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201ce, def);
        ofs.x = 0.0f;
        ofs.y = 0.245732f;
        ofs.z = -1.333813f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201cf, def);
        ofs.x = 0.0f;
        ofs.y = 0.335063f;
        ofs.z = -1.841154f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201d0, def);
        ofs.x = 0.0f;
        ofs.y = -0.245732f;
        ofs.z = -1.785707f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        child = SpawnChild(a, 0x201d1, def);
        ofs.x = 0.0f;
        ofs.y = -0.473681f;
        ofs.z = -1.560838f;
        MatTransform(&ofs, m, &child->pos);
        child->ang.x += 0.0f;
        child->ang.y += 0.0f;
        child->ang.z += 0.0f;
        child->parent = NULL;
        ActorRemove(a);
        return 0;
        ActorRemove(a);
        return 0;
    default:
        ShardBurst(a);
        ActorRemove(a);
    }
    return 0;
}

/* Script command: the actor spawned from record id shatters into its 21
   pieces, which fly off in its frame, and is removed. */
// FUNCTION: ABH 0x458500
int Unk458500(int id)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;
    void *piece;
    ACTOR *a;

    a = ActorById(id);
    if (a == NULL)
        return 0;
    inst = &a->inst;
    SoundPlay3D(Unk4977F0(2) + 0x20, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    a->state = 4;
    a->onEffect = NULL;
    pos.x = a->pos.x + -0.501405f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 1.048731f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201a8, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -1.048731f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.976727f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201a9, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.394261f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.894623f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201aa, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 1.00997f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.568563f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201ab, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.285079f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.423583f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201ac, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.157611f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.487875f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201ad, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.934242f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.450803f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201ae, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.938006f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.034281f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201af, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.634143f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.128053f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b0, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + 0.0f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b1, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.187091f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.032192f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b2, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.42043f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.419313f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b3, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -1.029144f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.275384f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b4, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 1.063438f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.831228f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b5, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.81387f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.442172f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b6, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.10953f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.490148f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b7, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.398478f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.822751f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b8, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.83115f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -1.063438f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201b9, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.094225f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -1.108183f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201ba, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.631962f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.914097f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201bb, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -1.031325f;
    pos.y = a->pos.y + 0.0f;
    pos.z = a->pos.z + -0.905374f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x201bc, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    ActorRemove(a);
    return 0;
}

/* Script command: the actor spawned from record id breaks open. The
   creature riding it (0x10010) leaps out, and its intact part (0x20176)
   becomes 17 pieces flung off in the actor's frame. */
// FUNCTION: ABH 0x459450
int Unk459450(int id)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;
    void *piece;
    ACTOR *part;
    ACTOR *a;

    a = ActorById(id);
    if (a == NULL)
        return 0;
    inst = &a->inst;
    SoundPlay3D(Unk4977F0(2) + 0x20, -1, 0, 1.0f, 1.0f, a->pos);
    a->state = 8;
    part = ActorChild(a, 0x10010);
    if (part != NULL) {
        WarriorLeap(part);
        part->parent = NULL;
    }
    part = ActorChild(a, 0x20176);
    if (part != NULL) {
        pos.x = part->pos.x + 0.0f;
        pos.y = part->pos.y + 0.0f;
        pos.z = part->pos.z + 0.0f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20177, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + 0.0f;
        pos.y = part->pos.y + 0.0f;
        pos.z = part->pos.z + 0.0f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20178, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.545831f;
        pos.y = part->pos.y + 2.209909f;
        pos.z = part->pos.z + 0.506236f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20179, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.553376f;
        pos.y = part->pos.y + 1.793562f;
        pos.z = part->pos.z + 0.483627f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x2017a, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.179515f;
        pos.y = part->pos.y + 2.259675f;
        pos.z = part->pos.z + 0.667255f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x2017b, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.547988f;
        pos.y = part->pos.y + 1.353543f;
        pos.z = part->pos.z + 0.465988f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x2017c, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.237714f;
        pos.y = part->pos.y + 1.718758f;
        pos.z = part->pos.z + 0.668449f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x2017d, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.126697f;
        pos.y = part->pos.y + 1.32225f;
        pos.z = part->pos.z + 0.681927f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x2017e, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.60643f;
        pos.y = part->pos.y + 0.881432f;
        pos.z = part->pos.z + 0.450256f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x2017f, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + 0.368833f;
        pos.y = part->pos.y + 2.303255f;
        pos.z = part->pos.z + 0.523903f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20180, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + 0.357167f;
        pos.y = part->pos.y + 1.926735f;
        pos.z = part->pos.z + 0.543408f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20181, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + 0.304492f;
        pos.y = part->pos.y + 1.618563f;
        pos.z = part->pos.z + 0.564518f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20182, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + 0.330328f;
        pos.y = part->pos.y + 1.351391f;
        pos.z = part->pos.z + 0.548326f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20183, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.55766f;
        pos.y = part->pos.y + 0.623345f;
        pos.z = part->pos.z + 0.457236f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20184, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.258138f;
        pos.y = part->pos.y + 0.641714f;
        pos.z = part->pos.z + 0.649487f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20185, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + -0.011439f;
        pos.y = part->pos.y + 0.569713f;
        pos.z = part->pos.z + 0.71103f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20186, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        pos.x = part->pos.x + 0.29614f;
        pos.y = part->pos.y + 0.955387f;
        pos.z = part->pos.z + 0.554004f;
        ang.x = part->ang.x + 0.0f;
        ang.y = part->ang.y + 0.0f;
        ang.z = part->ang.z + 0.0f;
        piece = PieceSpawn(1, &pos, &ang, 0x20187, 0);
        PieceFling(piece, *(MATRIX *)inst->matrix);
        ActorRemove(part);
    }
    return 0;
}

/* Shot part of a bigger prop: reported to the prop it belongs to. */
// FUNCTION: ABH 0x45a110
int Unk45A110(ACTOR *a, PLAYER *p, char *hit)
{
    a->parent->prey = p;
    Unk454EF0(a->parent);
    return 0;
}

/* Shot: shakes; loses a fifth of its health per shot, then breaks into 15
   pieces and turns into its broken model. */
// FUNCTION: ABH 0x45a170
int Unk45A170(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;

    inst = &a->inst;
    SoundPlay3D(Unk4977F0(2) + 0x20, -1, 0, 1.0f, 1.0f, a->pos);
    a->wobble = 10;
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 5);
        a->state = 4;
        a->onEffect = NULL;
        InstSetModel(inst, inst->unk3D0);
        pos.x = a->pos.x + -0.305714f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + -0.302561f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20119, 0);
        pos.x = a->pos.x + -0.305714f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + -0.302561f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2010c, 0);
        pos.x = a->pos.x + -0.305714f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + -0.101231f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2010d, 0);
        pos.x = a->pos.x + -0.098621f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + -0.101231f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2010e, 0);
        pos.x = a->pos.x + 0.101376f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + -0.101231f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2010f, 0);
        pos.x = a->pos.x + 0.101376f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + 0.098405f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20110, 0);
        pos.x = a->pos.x + 0.105972f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + -0.302561f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20111, 0);
        pos.x = a->pos.x + 0.105972f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + 0.295116f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20112, 0);
        pos.x = a->pos.x + -0.101485f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + 0.098405f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20113, 0);
        pos.x = a->pos.x + 0.30159f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + 0.098405f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20114, 0);
        pos.x = a->pos.x + 0.30159f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + -0.098003f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20115, 0);
        pos.x = a->pos.x + 0.299164f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + 0.295116f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20116, 0);
        pos.x = a->pos.x + -0.098396f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + 0.295116f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20117, 0);
        pos.x = a->pos.x + -0.305714f;
        pos.y = a->pos.y + 0.234124f;
        pos.z = a->pos.z + 0.300389f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20118, 0);
    }
    return 0;
}

/* Shot: breaks at once into 20 pieces and is removed. Nothing installs it. */
// FUNCTION: ABH 0x45aa80
int Unk45AA80(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;

    inst = &a->inst;
    if (a->state != 1)
        return 0;
    PlayerScore(p, 4);
    a->state = 4;
    a->onEffect = NULL;
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.184824f;
    pos.z = a->pos.z + 1.607044f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201be, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.175583f;
    pos.z = a->pos.z + 1.647089f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201bf, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.553772f;
    pos.z = a->pos.z + 1.764144f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c0, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.652344f;
    pos.z = a->pos.z + 0.844029f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c1, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.083171f;
    pos.z = a->pos.z + 1.071979f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c2, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.578415f;
    pos.z = a->pos.z + 1.407742f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c3, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.664666f;
    pos.z = a->pos.z + 0.890235f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c4, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.479842f;
    pos.z = a->pos.z + -0.095492f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c5, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.129377f;
    pos.z = a->pos.z + 0.634562f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c6, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.209467f;
    pos.z = a->pos.z + -0.203306f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c7, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.101653f;
    pos.z = a->pos.z + 0.375809f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c8, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.664666f;
    pos.z = a->pos.z + 0.070849f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201c9, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.372028f;
    pos.z = a->pos.z + -0.203306f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201ca, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.575334f;
    pos.z = a->pos.z + -1.025773f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201cb, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.006161f;
    pos.z = a->pos.z + -0.791663f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201cc, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.473681f;
    pos.z = a->pos.z + -1.050416f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201cd, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.245732f;
    pos.z = a->pos.z + -1.333813f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201ce, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + 0.335063f;
    pos.z = a->pos.z + -1.841154f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201cf, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.245732f;
    pos.z = a->pos.z + -1.785707f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201d0, 0);
    pos.x = a->pos.x + 0.0f;
    pos.y = a->pos.y + -0.473681f;
    pos.z = a->pos.z + -1.560838f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    PieceSpawn(1, &pos, &ang, 0x201d1, 0);
    ActorRemove(a);
    return 0;
}

/* Shot: wobbles and sheds 14 pieces that fly off in its frame; once its
   health is gone (something else takes it) it counts as destroyed. */
// FUNCTION: ABH 0x45b640
int Unk45B640(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;
    void *piece;

    inst = &a->inst;
    a->wobble = 5;
    if (a->state != 1)
        return 0;
    pos.x = a->pos.x + 0.199052f;
    pos.y = a->pos.y + 1.79478f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20142, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.098701f;
    pos.y = a->pos.y + 1.590187f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20144, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.378355f;
    pos.y = a->pos.y + 1.809523f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20143, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.376218f;
    pos.y = a->pos.y + 1.224258f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20145, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.057875f;
    pos.y = a->pos.y + 1.217761f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20146, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.384769f;
    pos.y = a->pos.y + 1.609412f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20147, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.049648f;
    pos.y = a->pos.y + 1.799728f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20148, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.231689f;
    pos.y = a->pos.y + 1.803865f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20149, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.057922f;
    pos.y = a->pos.y + 1.419096f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2014a, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.186179f;
    pos.y = a->pos.y + 1.613549f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2014b, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.227552f;
    pos.y = a->pos.y + 1.22878f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2014c, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.326847f;
    pos.y = a->pos.y + 0.84401f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2014d, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + 0.119982f;
    pos.y = a->pos.y + 0.835736f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2014e, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.372357f;
    pos.y = a->pos.y + 1.419096f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x2014f, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    pos.x = a->pos.x + -0.128256f;
    pos.y = a->pos.y + 0.852285f;
    pos.z = a->pos.z + 0.148045f;
    ang.x = a->ang.x + 0.0f;
    ang.y = a->ang.y + 0.0f;
    ang.z = a->ang.z + 0.0f;
    piece = PieceSpawn(1, &pos, &ang, 0x20150, 0);
    PieceFling(piece, *(MATRIX *)inst->matrix);
    if (a->health <= 0.0f) {
        PlayerScore(p, 4);
        a->state = 4;
        a->onEffect = NULL;
    }
    return 0;
}

/* Shot: shakes; loses a fifth of its health per shot, then turns into its
   broken model and bursts into pieces (8 for type 0x201D5, 11 otherwise). */
// FUNCTION: ABH 0x45c140
int Unk45C140(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;

    inst = &a->inst;
    a->wobble = 10;
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 4);
        a->state = 4;
        a->onEffect = NULL;
        InstSetModel(inst, inst->unk3D0);
        switch (a->type) {
        case 0x201d5:
            SoundPlay3D(Unk4977F0(2) + 0x22, -1, 0, 1.0f, 1.0f, a->pos);
            pos.x = a->pos.x + -0.29628f;
            pos.y = a->pos.y + 0.2875f;
            pos.z = a->pos.z + -0.332026f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x201d7, 0);
            pos.x = a->pos.x + -0.301439f;
            pos.y = a->pos.y + 0.215168f;
            pos.z = a->pos.z + 0.30823f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x201d8, 0);
            pos.x = a->pos.x + 0.166544f;
            pos.y = a->pos.y + 0.300916f;
            pos.z = a->pos.z + 0.331854f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x201d9, 0);
            pos.x = a->pos.x + -0.100542f;
            pos.y = a->pos.y + 0.224286f;
            pos.z = a->pos.z + -0.120484f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x201da, 0);
            pos.x = a->pos.x + -0.33591f;
            pos.y = a->pos.y + 0.189885f;
            pos.z = a->pos.z + 0.006448f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x201db, 0);
            pos.x = a->pos.x + 0.144233f;
            pos.y = a->pos.y + 0.225643f;
            pos.z = a->pos.z + -0.348391f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x201dc, 0);
            pos.x = a->pos.x + 0.141008f;
            pos.y = a->pos.y + 0.215247f;
            pos.z = a->pos.z + -0.243074f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x201dd, 0);
            pos.x = a->pos.x + 0.132809f;
            pos.y = a->pos.y + 0.202174f;
            pos.z = a->pos.z + -0.13382f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x201de, 0);
            break;
        default:
            SoundPlay3D(Unk4977F0(2) + 0x33, -1, 0, 1.0f, 1.0f, a->pos);
            pos.x = a->pos.x + 0.189545f;
            pos.y = a->pos.y + 0.100538f;
            pos.z = a->pos.z + -0.357828f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x200ff, 0);
            pos.x = a->pos.x + 0.200025f;
            pos.y = a->pos.y + 0.16851f;
            pos.z = a->pos.z + -0.142098f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20100, 0);
            pos.x = a->pos.x + -0.008465f;
            pos.y = a->pos.y + 0.201818f;
            pos.z = a->pos.z + -0.326826f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20101, 0);
            pos.x = a->pos.x + 0.280805f;
            pos.y = a->pos.y + 0.152897f;
            pos.z = a->pos.z + 0.308027f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20102, 0);
            pos.x = a->pos.x + 0.194949f;
            pos.y = a->pos.y + 0.149983f;
            pos.z = a->pos.z + 0.163666f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20103, 0);
            pos.x = a->pos.x + -0.207006f;
            pos.y = a->pos.y + 0.186013f;
            pos.z = a->pos.z + -0.353966f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20104, 0);
            pos.x = a->pos.x + 0.053298f;
            pos.y = a->pos.y + 0.212978f;
            pos.z = a->pos.z + 0.316241f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20105, 0);
            pos.x = a->pos.x + -0.040941f;
            pos.y = a->pos.y + 0.214131f;
            pos.z = a->pos.z + 0.066434f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20106, 0);
            pos.x = a->pos.x + 0.207133f;
            pos.y = a->pos.y + 0.170092f;
            pos.z = a->pos.z + 0.0f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20107, 0);
            pos.x = a->pos.x + 0.276168f;
            pos.y = a->pos.y + 0.151343f;
            pos.z = a->pos.z + 0.446239f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x20108, 0);
            pos.x = a->pos.x + -0.182591f;
            pos.y = a->pos.y + 0.252438f;
            pos.z = a->pos.z + -0.148007f;
            ang.x = a->ang.x + 0.0f;
            ang.y = a->ang.y + 0.0f;
            ang.z = a->ang.z + 0.0f;
            PieceSpawn(1, &pos, &ang, 0x2010a, 0);
        }
    }
    return 0;
}

/* Loses a fifth of its health per shot, then breaks into nine pieces and
   turns into its broken model. */
// FUNCTION: ABH 0x45cd80
int Unk45CD80(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;
    VEC3 pos;
    VEC3 ang;

    inst = &a->inst;
    a->wobble = 10;
    SoundPlay3D(Unk4977F0(2) + 0x33, -1, 0, 1.0f, 1.0f, a->pos);
    if (a->state != 1)
        return 0;
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        PlayerScore(p, 4);
        a->state = 4;
        a->onEffect = NULL;
        InstSetModel(inst, inst->unk3D0);
        pos.x = a->pos.x + -0.161982998f;
        pos.y = a->pos.y + 0.180630997f;
        pos.z = a->pos.z + 0.280647993f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2011a, 0);
        pos.x = a->pos.x + -0.228147f;
        pos.y = a->pos.y + 0.165638f;
        pos.z = a->pos.z + 0.0797360018f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2011b, 0);
        pos.x = a->pos.x + 0.205290005f;
        pos.y = a->pos.y + 0.243285f;
        pos.z = a->pos.z + 0.227309003f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + -0.416898936f;
        PieceSpawn(1, &pos, &ang, 0x2011c, 0);
        pos.x = a->pos.x + 0.269133002f;
        pos.y = a->pos.y + 0.230606005f;
        pos.z = a->pos.z + -0.0779400021f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2011d, 0);
        pos.x = a->pos.x + 0.263527989f;
        pos.y = a->pos.y + 0.236329004f;
        pos.z = a->pos.z + -0.256476998f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2011e, 0);
        pos.x = a->pos.x + 0.0375079997f;
        pos.y = a->pos.y + 0.230724007f;
        pos.z = a->pos.z + -0.28263399f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x2011f, 0);
        pos.x = a->pos.x + -0.276163012f;
        pos.y = a->pos.y + 0.222286001f;
        pos.z = a->pos.z + -0.232902005f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20120, 0);
        pos.x = a->pos.x + -0.0992150009f;
        pos.y = a->pos.y + 0.222730994f;
        pos.z = a->pos.z + -0.131364003f;
        ang.x = a->ang.x + 0.0f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20121, 0);
        pos.x = a->pos.x + 0.006819f;
        pos.y = a->pos.y + 0.123412997f;
        pos.z = a->pos.z + 0.131705999f;
        ang.x = a->ang.x + -1.39126444f;
        ang.y = a->ang.y + 0.0f;
        ang.z = a->ang.z + 0.0f;
        PieceSpawn(1, &pos, &ang, 0x20122, 0);
    }
    return 0;
}
