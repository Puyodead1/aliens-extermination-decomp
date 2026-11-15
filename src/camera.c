/*
 * camera.c - the game camera: playback of the level's camera path ("outCam"
 * keys from the cNN.scn scene) driving the script and spawn timelines, the
 * boss introduction camera (turn towards the boss, zoom, letterbox bars),
 * the free debug camera, projection set-up and the view/cull matrices.
 *
 * Original object: functions 0x485EF0..0x489C95, .data 0xA01980 (the up
 * vector), .bss 0x60914A0..0x609188B (four cameras and the boss camera;
 * 0x60916A0..0x609175F is not referenced here). The projection and matrix
 * variables in the game block (g_focalX, g_viewMatrixInv, ...) are in
 * game.c. 0x489D00 (shader parameters) starts the next object.
 *
 * The camera path is sampled at time t (a key index): positions are lerped
 * and rotations slerped between keys floor(t) and ceil(t).
 */
#include <math.h>
#include <string.h>
#include "abh.h"

/* Camera path key, 0x20 bytes. */
typedef struct CAMKEY {
    VEC3 pos;
    VEC3 ang;                       /* 0x0C: degrees */
    float fov;                      /* 0x18 */
    int unk1C;
} CAMKEY;

/* Camera, 0x80 bytes. */
typedef struct CAMERA {
    VEC3 pos;
    VEC3 prevPos;                   /* 0x0C: position last frame */
    VEC3 dir;                       /* 0x18: forward */
    VEC3 up;                        /* 0x24 */
    float fov;                      /* 0x30: degrees */
    VEC3 shake;                     /* 0x34: spring offset (CamShake) */
    VEC3 shakeVel;                  /* 0x40 */
    VEC3 shakeRest;                 /* 0x4C */
    int unk58;
    float time;                     /* 0x5C: position along the path (key) */
    float minTime;                  /* 0x60 */
    float maxTime;                  /* 0x64: number of keys */
    float speed;                    /* 0x68: keys per frame */
    CAMKEY *path;                   /* 0x6C */
    int rampPct;                    /* 0x70: speed percentage to ease to */
    int rampFrames;                 /* 0x74 */
    int rampLeft;                   /* 0x78 */
    float rampFactor;               /* 0x7C */
} CAMERA;

/* Boss introduction camera, 0x12C bytes. The rectangle is the gap between
 * the letterbox bars; it moves between three targets. */
typedef struct BOSSCAM {
    float rect[4];                  /* x0, y0, x1, y1 */
    ACTOR *actor;                   /* 0x10 */
    int state;                      /* 0x14 */
    float t;                        /* 0x18: turn 0..1 */
    float dt;                       /* 0x1C */
    float cosAngle;                 /* 0x20 */
    VEC3 dir;                       /* 0x24: camera direction at the start */
    VEC3 target;                    /* 0x30: direction to the boss */
    float q0[4];                    /* 0x3C */
    float q1[4];                    /* 0x4C */
    float m0[16];                   /* 0x5C */
    float m1[16];                   /* 0x9C */
    float angle;                    /* 0xDC */
    float savedFov;                 /* 0xE0 */
    float zoomFov;                  /* 0xE4 */
    float rect1[4];                 /* 0xE8: bars in */
    float rect2[4];                 /* 0xF8: bars bounce to */
    float rect3[4];                 /* 0x108: bars out */
    int bounces;                    /* 0x118 */
    int maxBounces;                 /* 0x11C */
    float bounceStep;               /* 0x120 */
    float zoom;                     /* 0x124: fov factor per frame */
    float step;                     /* 0x128: bar speed */
} BOSSCAM;

// GLOBAL: ABH 0xa01980
VEC3 g_camUp = { 0, -1.0f, 0 };

/* What is drawn this frame. */
// GLOBAL: ABH 0x60914a0
CAMERA g_camRender;

/* Follows the path. */
// GLOBAL: ABH 0x6091520
CAMERA g_camMain;

/* g_camMain as reset; only its time is kept up to date. */
// GLOBAL: ABH 0x60915a0
CAMERA g_camStart;

/* Debug free camera (g_freeCam). */
// GLOBAL: ABH 0x6091620
CAMERA g_camFree;

// GLOBAL: ABH 0x6091760
BOSSCAM g_bossCam;

/* Rotation basis looking along dir; up is not used (world Y is). */
// FUNCTION: ABH 0x485ef0
void CamLookMatrix(float *m, VEC3 *dir, VEC3 *up)
{
    VEC3 side;
    VEC3 top;
    VEC3 fwd;

    fwd.x = dir->x;
    fwd.y = dir->y;
    fwd.z = dir->z;
    VecNormalize(&fwd.x);
    VecCross(&side, &fwd, (VEC3 *)g_axisY);
    VecNormalize(&side.x);
    VecCross(&top, &fwd, &side);
    VecNormalize(&top.x);
    m[0] = side.x;
    m[4] = top.x;
    m[8] = fwd.x;
    m[12] = 0;
    m[1] = side.y;
    m[5] = top.y;
    m[9] = fwd.y;
    m[13] = 0;
    m[2] = side.z;
    m[6] = top.z;
    m[10] = fwd.z;
    m[14] = 0;
    m[3] = 0;
    m[7] = 0;
    m[11] = 0;
    m[15] = 1.0f;
}

/* Starts the boss introduction for the actor spawned from record id. */
// FUNCTION: ABH 0x486060
void BossCamStart(int id)
{
    ACTOR *a;
    AI_CTRL *ai;
    BOSSCAM *bc = &g_bossCam;
    CAMERA *cam;
    VEC3 aim;
    float m[16];
    float w;

    a = Unk4395F0(id);
    if (a == NULL)
        return;
    ai = Unk404C20(a);
    if (ai == NULL)
        return;
    Unk423A00(0x20000);
    AiSetState(ai, 0x101);
    bc->rect[0] = 400.0f;
    bc->rect[1] = 300.0f;
    bc->rect[2] = 400.0f;
    bc->rect[3] = 300.0f;
    bc->state = 0;
    bc->actor = a;
    bc->actor->unk1C4 = 1;
    cam = &g_camMain;
    bc->savedFov = cam->fov;
    bc->zoomFov = 100.0f;
    g_bossCamTime = g_missionTime;
    switch (g_gameMode) {
    case 1:
        aim.x = 0;
        aim.y = 3.35f;
        aim.z = 0;
        w = 180.0f;
        SettingAdd(0x99, 1);
        break;
    case 2:
        aim.x = 0;
        aim.y = 0;
        aim.z = 0;
        w = 300.0f;
        SettingAdd(0x9F, 1);
        break;
    case 4:
        aim.x = 0;
        aim.y = 2.5f;
        aim.z = 1.5f;
        w = 300.0f;
        SettingAdd(0xA5, 1);
        break;
    default:
        aim.x = 0;
        aim.y = 3.0f;
        aim.z = 0;
        w = 300.0f;
        SettingAdd(0xAB, 1);
        break;
    }
    MatFromAnglesPosScale(m, &a->ang, &a->pos, a->scale);
    MatTransform(&aim, m, &aim);
    bc->target.x = aim.x - cam->pos.x;
    bc->target.y = aim.y - cam->pos.y;
    bc->target.z = aim.z - cam->pos.z;
    VecNormalize(&bc->target.x);
    bc->dir.x = cam->dir.x;
    bc->dir.y = cam->dir.y;
    bc->dir.z = cam->dir.z;
    CamLookMatrix(bc->m0, &bc->dir, &cam->up);
    CamLookMatrix(bc->m1, &bc->target, &cam->up);
    QuatFromMat(bc->q0, bc->m0);
    QuatFromMat(bc->q1, bc->m1);
    bc->cosAngle = VecDot(&bc->dir.x, &bc->target.x);
    bc->angle = acos(bc->cosAngle);
    bc->t = 0;
    bc->dt = 0.034906585f / bc->angle;
    bc->zoom = 1.08f;
    bc->rect1[0] = 400.0f - w;
    bc->rect1[1] = 330.0f;
    bc->rect1[2] = 400.0f + w;
    bc->rect1[3] = 270.0f;
    bc->rect2[0] = 400.0f - w;
    bc->rect2[1] = 590.0f;
    bc->rect2[2] = 400.0f + w;
    bc->rect2[3] = 10.0f;
    bc->rect3[0] = 400.0f;
    bc->rect3[1] = 300.0f;
    bc->rect3[2] = 400.0f;
    bc->rect3[3] = 300.0f;
    bc->bounces = 0;
    bc->maxBounces = 4;
    bc->bounceStep = 12.0f;
    bc->step = 12.0f;
    SoundPlay3D(0x18, 9, 1, 1.0f, 1.0f, g_listenerPos);
}

// FUNCTION: ABH 0x4865a0
void BossCamGetRect(float *rect)
{
    memcpy(rect, &g_bossCam, 0x10);
}

/* Far clip distance; the near plane is far / 500. */
// FUNCTION: ABH 0x486600
void CamSetFar(float f)
{
    g_frustNear = f / 500.0f;
    g_frustFar = f;
    g_frustLeft = -(g_frustRight = g_screenCX / g_focalX * g_frustNear);
    g_frustBottom = -(g_frustTop = g_screenCY / g_focalY * g_frustNear);
}

/* Replays the script, spawns and effects from the start up to a frame. */
// FUNCTION: ABH 0x4866a0
void CamSeek(float frame)
{
    g_seekFrame = frame;
    Unk42B360();
    ScriptReset();
    ScriptRun(0, frame);
    ScriptStop();
    SoundStopAll();
    Unk439A20();
    SpawnRewind();
    SpawnUpdate(0, frame);
    Unk4458E0();
    Unk444870(0, frame);
    CamSetTime(frame);
}

// FUNCTION: ABH 0x486750
CAMERA *CamMain(void)
{
    return &g_camMain;
}

// FUNCTION: ABH 0x486780
CAMKEY *CamKey(int i)
{
    return &g_camMain.path[i];
}

// FUNCTION: ABH 0x4867c0
void CamNormalize(VEC3 *v)
{
    float len;

    len = VecLength(&v->x);
    if (len > 0) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    } else {
        DebugPrintf("Camdir Normalize failure");
        v->x = 0;
        v->y = 0;
        v->z = 1.0f;
    }
}

/* Saves the current view as the free camera. */
// FUNCTION: ABH 0x486890
void FreeCamGrab(void)
{
    memcpy(&g_camFree, &g_camRender, sizeof(CAMERA));
}

// FUNCTION: ABH 0x4868f0
float CamFovToFocal(float fov)
{
    return 400.0 / tan(fov * 0.5f);
}

// FUNCTION: ABH 0x486950
float CamFocalToFovX(float focal)
{
    float a;

    a = atan(a = 400.0f / focal);
    return 2.0f * a;
}

// FUNCTION: ABH 0x4869c0
float CamFocalToFovY(float focal)
{
    float a;

    a = atan(a = 300.0f / focal);
    return 2.0f * a;
}

// FUNCTION: ABH 0x486a30
void CamShake(float amount)
{
    CAMERA *c = &g_camMain;

    c->shake.x = RandRange(-amount, amount);
    c->shake.y = RandRange(-amount, amount);
    c->shake.z = RandRange(-amount, amount);
}

/* Path speed in percent of normal. */
// FUNCTION: ABH 0x486ad0
void CamSetSpeed(int pct)
{
    CAMERA *c = &g_camMain;

    c->speed = pct * 0.75f * 0.01f;
}

// FUNCTION: ABH 0x486b20
void CamStop(void)
{
    CamSetSpeed(0);
}

// FUNCTION: ABH 0x486b60
void CamGo(void)
{
    CamSetSpeed(100);
}

// FUNCTION: ABH 0x486bb0
void CamAddTime(float dt)
{
    CAMERA *c = &g_camMain;

    c->time += dt;
    if (c->time < c->minTime)
        c->time = c->minTime;
    if (c->time > c->maxTime)
        c->time = c->maxTime;
}

// FUNCTION: ABH 0x486c50
void CamSetTime(float frame)
{
    CAMERA *c = &g_camMain;

    c->time = frame;
    if (c->time < c->minTime)
        c->time = c->minTime;
    if (c->time > c->maxTime)
        c->time = c->maxTime;
}

// FUNCTION: ABH 0x486ce0
float CamGetTime(void)
{
    CAMERA *c = &g_camRender;

    return c->time;
}

// FUNCTION: ABH 0x486d20
float CamGetEnd(void)
{
    CAMERA *c = &g_camMain;

    return c->maxTime;
}

// FUNCTION: ABH 0x486d60
void CamGetPos(VEC3 *out)
{
    CAMERA *c = &g_camRender;

    out->x = c->pos.x;
    out->y = c->pos.y;
    out->z = c->pos.z;
}

// FUNCTION: ABH 0x486dc0
float CamGetFov(void)
{
    CAMERA *c = &g_camRender;

    return c->fov;
}

// FUNCTION: ABH 0x486e00
void CamGetVel(VEC3 *out)
{
    CAMERA *c;

    if (g_freeCam) {
        out->x = 0;
        out->y = 0;
        out->z = 0;
    } else {
        c = &g_camRender;
        out->x = c->pos.x - c->prevPos.x;
        out->y = c->pos.y - c->prevPos.y;
        out->z = c->pos.z - c->prevPos.z;
    }
}

// FUNCTION: ABH 0x486eb0
void CamGetDir(VEC3 *out)
{
    CAMERA *c = &g_camRender;

    out->x = c->dir.x;
    out->y = c->dir.y;
    out->z = c->dir.z;
}

// FUNCTION: ABH 0x486f20
void CamGetUp(VEC3 *out)
{
    CAMERA *c = &g_camRender;

    out->x = c->up.x;
    out->y = c->up.y;
    out->z = c->up.z;
}

// FUNCTION: ABH 0x486f90
float CamGetSpeed(void)
{
    CAMERA *c = &g_camRender;

    return c->speed;
}

/* out = camera position + in * camera direction (per component). */
// FUNCTION: ABH 0x486fd0
void CamAlongDir(VEC3 *out, VEC3 *in)
{
    CAMERA *c = &g_camRender;

    out->x = in->x * c->dir.x + c->pos.x;
    out->y = in->y * c->dir.y + c->pos.y;
    out->z = in->z * c->dir.z + c->pos.z;
}

/* Eases the path speed to pct over the given number of frames. */
// FUNCTION: ABH 0x487060
void CamSetSpeedRamp(int pct, int frames)
{
    CAMERA *c = &g_camMain;

    c->rampPct = pct;
    c->rampFrames = frames;
    c->rampLeft = c->rampFrames;
}

/* Offsets the view matrix by the shake and lets the shake spring settle. */
// FUNCTION: ABH 0x4870c0
void CamApplyShake(float *m)
{
    float sm[16];
    CAMERA *c = &g_camMain;

    MatFromAngles(sm, &c->shake);
    MatMul(sm, m, m);
    PhysSpring(&c->shake.x, &c->shakeVel.x, &c->shakeRest.x, 0.75f, 0.5f);
    PhysSpring(&c->shake.y, &c->shakeVel.y, &c->shakeRest.y, 0.75f, 0.5f);
    PhysSpring(&c->shake.z, &c->shakeVel.z, &c->shakeRest.z, 0.75f, 0.5f);
}

/* World-to-view matrix (looking down -Z). */
// FUNCTION: ABH 0x4871c0
void CamViewMatrix(CAMERA *c, float *m)
{
    VEC3 side;
    VEC3 pos;
    VEC3 top;
    VEC3 fwd;

    fwd.x = -c->dir.x;
    fwd.y = -c->dir.y;
    fwd.z = -c->dir.z;
    CamNormalize(&fwd);
    VecCross(&side, &fwd, &c->up);
    CamNormalize(&side);
    VecCross(&top, &fwd, &side);
    CamNormalize(&top);
    m[0] = side.x;
    m[1] = top.x;
    m[2] = fwd.x;
    m[3] = 0;
    m[4] = side.y;
    m[5] = top.y;
    m[6] = fwd.y;
    m[7] = 0;
    m[8] = side.z;
    m[9] = top.z;
    m[10] = fwd.z;
    m[11] = 0;
    m[12] = 0;
    m[13] = 0;
    m[14] = 0;
    m[15] = 1.0f;
    pos.x = -c->pos.x;
    pos.y = -c->pos.y;
    pos.z = -c->pos.z;
    MatTransform(&pos, m, &top);
    m[12] = top.x;
    m[13] = top.y;
    m[14] = top.z;
}

/* World-to-view matrix looking down +Z, for culling. */
// FUNCTION: ABH 0x487390
void CamCullMatrix(CAMERA *c, float *m)
{
    VEC3 side;
    VEC3 pos;
    VEC3 top;
    VEC3 fwd;

    fwd.x = c->dir.x;
    fwd.y = c->dir.y;
    fwd.z = c->dir.z;
    CamNormalize(&fwd);
    VecCross(&side, &fwd, &c->up);
    CamNormalize(&side);
    VecCross(&top, &side, &fwd);
    CamNormalize(&top);
    m[0] = side.x;
    m[1] = top.x;
    m[2] = fwd.x;
    m[3] = 0;
    m[4] = side.y;
    m[5] = top.y;
    m[6] = fwd.y;
    m[7] = 0;
    m[8] = side.z;
    m[9] = top.z;
    m[10] = fwd.z;
    m[11] = 0;
    m[12] = 0;
    m[13] = 0;
    m[14] = 0;
    m[15] = 1.0f;
    pos.x = -c->pos.x;
    pos.y = -c->pos.y;
    pos.z = -c->pos.z;
    MatTransform(&pos, m, &top);
    m[12] = top.x;
    m[13] = top.y;
    m[14] = top.z;
}

/* View matrix of the camera flattened onto the ground plane (looking down). */
// FUNCTION: ABH 0x487550
void CamGroundMatrix(CAMERA *c, float *m)
{
    VEC3 side;
    VEC3 pos;
    VEC3 down;
    VEC3 fwd;

    fwd.x = -c->dir.x;
    fwd.y = 0;
    fwd.z = -c->dir.z;
    CamNormalize(&fwd);
    down.x = 0;
    down.y = -1.0f;
    down.z = 0;
    VecCross(&side, &fwd, &down);
    CamNormalize(&side);
    m[0] = side.x;
    m[1] = fwd.x;
    m[2] = down.x;
    m[3] = 0;
    m[4] = side.y;
    m[5] = fwd.y;
    m[6] = down.y;
    m[7] = 0;
    m[8] = side.z;
    m[9] = fwd.z;
    m[10] = down.z;
    m[11] = 0;
    m[12] = 0;
    m[13] = 0;
    m[14] = 0;
    m[15] = 1.0f;
    pos.x = -c->pos.x;
    pos.y = 0;
    pos.z = -c->pos.z;
    MatTransform(&pos, m, &down);
    m[12] = down.x;
    m[13] = down.y;
    m[14] = down.z;
}

/* Camera rotation (view to world, no translation). */
// FUNCTION: ABH 0x487710
void CamRotMatrix(CAMERA *c, float *m)
{
    VEC3 side;
    VEC3 top;
    VEC3 fwd;

    fwd.x = c->dir.x;
    fwd.y = c->dir.y;
    fwd.z = c->dir.z;
    CamNormalize(&fwd);
    VecCross(&side, &fwd, &c->up);
    CamNormalize(&side);
    VecCross(&top, &fwd, &side);
    CamNormalize(&top);
    m[0] = -side.x;
    m[1] = -top.x;
    m[2] = fwd.x;
    m[3] = 0;
    m[4] = -side.y;
    m[5] = -top.y;
    m[6] = fwd.y;
    m[7] = 0;
    m[8] = -side.z;
    m[9] = -top.z;
    m[10] = fwd.z;
    m[11] = 0;
    m[12] = 0;
    m[13] = 0;
    m[14] = 0;
    m[15] = 1.0f;
}

/* out = camera between a and b at t (direction rotated, position lerped). */
// FUNCTION: ABH 0x487880
void CamLerp(CAMERA *out, CAMERA *a, CAMERA *b, float t)
{
    float angle;
    float s;
    VEC3 axis;
    float m[16];

    angle = VecDot(&a->dir.x, &b->dir.x);
    if (angle > 1.0f)
        angle = 1.0f;
    if (angle < -1.0f)
        angle = -1.0f;
    angle = acos(angle);
    VecCross(&axis, &a->dir, &b->dir);
    if (VecLengthSq(&axis) < 0.001f) {
        axis.x = g_camUp.x;
        axis.y = g_camUp.y;
        axis.z = g_camUp.z;
    }
    angle *= t;
    MatRotAxis(&axis, angle, m);
    MatTransform(&a->dir, m, &out->dir);
    if (t < 0.5f)
        memcpy(&out->up, &a->up, sizeof(VEC3));
    else
        memcpy(&out->up, &b->up, sizeof(VEC3));
    s = 1.0 - t;
    out->pos.x = s * a->pos.x + t * b->pos.x;
    out->pos.y = s * a->pos.y + t * b->pos.y;
    out->pos.z = s * a->pos.z + t * b->pos.z;
}

/* Opens the letterbox bars and hands the boss back to its AI. */
// FUNCTION: ABH 0x487a80
void BossCamEnd(void)
{
    BOSSCAM *bc = &g_bossCam;
    AI_CTRL *ai = Unk404C20(bc->actor);

    memcpy(bc->rect, bc->rect3, 0x10);
    bc->state = 7;
    switch (g_gameMode) {
    case 1:
    case 2:
        AiSetState(ai, 0x200);
        break;
    case 4:
        AiSetState(ai, 0x204);
        break;
    case 8:
        AiSetState(ai, 0x20C);
        break;
    }
}

/* Trigger pressed during the introduction: jump ahead. */
// FUNCTION: ABH 0x487b90
void BossCamSkip(int unused)
{
    BOSSCAM *bc = &g_bossCam;
    AI_CTRL *ai = Unk404C20(bc->actor);

    if (bc->state < 5) {
        memcpy(bc->rect, bc->rect2, 0x10);
        bc->state = 5;
        AiSetState(ai, 0x103);
        SoundPlay3D(0x1A, 9, 1, 1.0f, 1.0f, g_listenerPos);
    } else if (bc->state < 6) {
        switch (g_gameMode) {
        case 1:
            Unk409D50(bc->actor);
            break;
        case 2:
            LoaderShowBar(bc->actor);
            break;
        case 4:
            Unk40D780(bc->actor);
            break;
        case 8:
            QueenActivate(bc->actor);
            break;
        }
        BossCamEnd();
        SoundStop(9);
    }
}

void CamSetFov(float fov);
void CamPathSample(CAMERA *c);
void CamPathEnd(CAMERA *c);

// FUNCTION: ABH 0x487d30
void CamUpdate(void)
{
    CAMERA *render;
    CAMERA *cam;
    float step;
    BOSSCAM *bc;
    float q[4];
    float m[16];
    int v;
    AI_CTRL *ai;
    float prev;
    float cur;
    float f;

    bc = &g_bossCam;
    cam = &g_camMain;
    render = &g_camRender;
    if (!g_freeCam)
        g_focalX = g_focalY = 800.0f;
    render->up.x = g_camUp.x;
    render->up.y = g_camUp.y;
    render->up.z = g_camUp.z;
    if (g_spawnUnk4C != -1) {
        SpawnPlace(g_spawnUnk4C);
        if (g_unk716345C) {
            v = 0x80;
            PugHandle(0xA0, (char *)&v, 4);
            v = g_unk716345C->unk00C;
            PugHandle(0x12, (char *)&v, 4);
            g_spawnUnk4C = -1;
        }
    }
    if (g_spawnUnk44) {
        g_unk716345C = SpawnActor((ACTOR_DEF *)g_spawnUnk44);
        g_spawnUnk44 = 0;
    }
    cam->prevPos.x = cam->pos.x;
    cam->prevPos.y = cam->pos.y;
    cam->prevPos.z = cam->pos.z;
    switch (g_gameFlags) {
    case 0x20000:
        ai = Unk404C20(bc->actor);
        switch (bc->state) {
        case 0:
            bc->t += bc->dt;
            if (bc->t >= 1.0f)
                bc->t = 1.0f;
            QuatSlerp(bc->q0, bc->q1, q, bc->t);
            MatFromQuat(m, q);
            cam->dir.x = m[8];
            cam->dir.y = m[9];
            cam->dir.z = m[10];
            cam->up.x = m[4];
            cam->up.y = m[5];
            cam->up.z = m[6];
            if (bc->t >= 1.0f)
                bc->state = 1;
            break;
        case 1:
            cam->fov *= bc->zoom;
            CamSetFov(cam->fov);
            CamSetFar(g_frustFar);
            if (cam->fov > bc->zoomFov) {
                bc->state = 2;
                SoundPlay3D(0x19, 9, 1, 1.0f, 1.0f, g_listenerPos);
            }
            break;
        case 2:
            if (bc->rect[1] < bc->rect1[1]) {
                bc->rect[1] += bc->step;
                bc->rect[3] -= bc->step;
                if (bc->rect[1] > bc->rect1[1])
                    bc->rect[1] = bc->rect1[1];
                if (bc->rect[3] < bc->rect1[3])
                    bc->rect[3] = bc->rect1[3];
            }
            if (bc->rect[0] > bc->rect1[0]) {
                bc->rect[0] -= bc->step;
                bc->rect[2] += bc->step;
                if (bc->rect[2] > bc->rect1[2])
                    bc->rect[2] = bc->rect1[2];
                if (bc->rect[0] < bc->rect1[0])
                    bc->rect[0] = bc->rect1[0];
            }
            if (bc->rect[1] >= bc->rect1[1] && bc->rect[0] <= bc->rect1[0])
                bc->state = 3;
            break;
        case 3:
            bc->rect[1] += bc->bounceStep;
            bc->rect[3] += bc->bounceStep;
            if (bc->rect[1] >= bc->rect2[1]) {
                bc->bounceStep = -bc->bounceStep;
                bc->bounces++;
            }
            if (bc->rect[3] <= bc->rect2[3]) {
                bc->bounceStep = -bc->bounceStep;
                bc->bounces++;
            }
            if (bc->bounces >= bc->maxBounces
                && FAbs(bc->rect[1] - bc->rect1[1]) < 4.0f) {
                bc->state = 4;
                memcpy(bc->rect, bc->rect1, 0x10);
                AiSetState(ai, 0x102);
            }
            break;
        case 4:
            if (bc->rect[1] <= bc->rect2[1]) {
                bc->rect[1] += bc->step;
                bc->rect[3] -= bc->step;
                if (bc->rect[1] > bc->rect2[1])
                    bc->rect[1] = bc->rect2[1];
                if (bc->rect[3] < bc->rect2[3])
                    bc->rect[3] = bc->rect2[3];
            }
            if (bc->rect[0] >= bc->rect2[0]) {
                bc->rect[0] -= bc->step;
                bc->rect[2] += bc->step;
                if (bc->rect[2] > bc->rect2[2])
                    bc->rect[2] = bc->rect2[2];
                if (bc->rect[0] < bc->rect2[0])
                    bc->rect[0] = bc->rect2[0];
            }
            if (bc->rect[1] >= bc->rect2[1] && bc->rect[0] <= bc->rect2[0]) {
                memcpy(bc->rect, bc->rect2, 0x10);
                bc->state = 5;
                AiSetState(ai, 0x103);
                SoundPlay3D(0x1A, 9, 1, 1.0f, 1.0f, g_listenerPos);
            }
            break;
        case 5:
            if (bc->actor->unk1C4 == 0) {
                bc->state = 6;
                AiSetState(ai, 0x104);
                SoundStop(9);
            }
            break;
        case 6:
            if (bc->rect[1] >= bc->rect3[1]) {
                bc->rect[1] -= bc->step;
                bc->rect[3] += bc->step;
                if (bc->rect[1] < bc->rect3[1])
                    bc->rect[1] = bc->rect3[1];
                if (bc->rect[3] > bc->rect3[3])
                    bc->rect[3] = bc->rect3[3];
            }
            if (bc->rect[0] <= bc->rect3[0]) {
                bc->rect[0] += bc->step;
                bc->rect[2] -= bc->step;
                if (bc->rect[2] < bc->rect3[2])
                    bc->rect[2] = bc->rect3[2];
                if (bc->rect[0] > bc->rect3[0])
                    bc->rect[0] = bc->rect3[0];
            }
            if (bc->rect[1] <= bc->rect3[1] && bc->rect[0] >= bc->rect3[0])
                BossCamEnd();
            break;
        case 7:
            cam->fov /= bc->zoom;
            CamSetFov(cam->fov);
            CamSetFar(g_frustFar);
            if (cam->fov <= bc->savedFov) {
                cam->fov = bc->savedFov;
                bc->state = 8;
                bc->t = 1.0f;
            }
            break;
        case 8:
            bc->t -= bc->dt;
            if (bc->t <= 0)
                bc->t = 0;
            QuatSlerp(bc->q0, bc->q1, q, bc->t);
            MatFromQuat(m, q);
            cam->dir.x = m[8];
            cam->dir.y = m[9];
            cam->dir.z = m[10];
            cam->up.x = m[4];
            cam->up.y = m[5];
            cam->up.z = m[6];
            if (bc->t <= 0)
                Unk423A00(1);
            break;
        }
        memcpy(render, &g_camMain, sizeof(CAMERA));
        Unk444870(cam->time, cam->time);
        break;
    case 1:
    case 4:
    case 0x8000:
    case 0x40000:
        if (!g_paused && g_activePlayers && !g_freeCam) {
            prev = cam->time;
            if (g_unk71633EC)
                step = cam->speed * 5.0f;
            else
                step = g_unk7162420 * cam->speed;
            if (cam->rampLeft > 0) {
                f = (float)cam->rampLeft / cam->rampFrames;
                cam->rampFactor = cam->rampPct * 0.01f;
                if (f < 0.1f) {
                    f = f * 10.0f;
                    cam->rampFactor = (1.0f - f) * 1.0f + f * cam->rampFactor;
                } else if (f > 0.9f) {
                    f = (1.0f - f) * 10.0f;
                    cam->rampFactor = (1.0f - f) * 1.0f + f * cam->rampFactor;
                }
                step *= cam->rampFactor;
                cam->rampLeft--;
            }
            if (g_gameFlags != 0x8000)
                cam->time += step;
            cur = cam->time;
            ScriptRun(prev, cur);
            while (ScriptUnk46D480()) {
                prev = cam->time;
                cam->time += g_unk7162420 * cam->speed;
                cur = cam->time;
                ScriptRun(prev, cur);
            }
            if (cam->time > cam->maxTime)
                CamPathEnd(cam);
            if (cam->time < cam->minTime)
                cam->time = cam->minTime;
            cur = cam->time;
            SpawnUpdate(prev, cur);
            Unk444870(prev, cur);
            g_camStart.time = g_camMain.time;
        } else {
            Unk444870(cam->time, cam->time);
        }
        CamPathSample(&g_camMain);
        CamSetFov(cam->fov);
        CamSetFar(g_frustFar);
        memcpy(render, &g_camMain, sizeof(CAMERA));
        break;
    }
    CamViewMatrix(render, g_viewMatrix);
    memcpy(g_viewMatrixInv, g_viewMatrix, sizeof(g_viewMatrix));
    MatInvert(g_viewMatrixInv);
    CamApplyShake(g_viewMatrix);
    CamCullMatrix(render, g_unk716363C);
    memcpy(g_unk716367C, g_unk716363C, sizeof(g_unk716363C));
    MatInvert(g_unk716367C);
    CamRotMatrix(render, g_unk71636FC);
    CamGroundMatrix(render, g_unk71636BC);
    if (g_freeCam) {
        cam = &g_camFree;
        CamSetFov(cam->fov);
        CamSetFar(g_frustFar);
        memcpy(render, cam, sizeof(CAMERA));
    }
    if (g_freeCam) {
        memcpy(g_unk7163774, g_unk716367C, sizeof(g_unk716367C));
        render = &g_camFree;
        CamViewMatrix(render, g_viewMatrix);
        CamRotMatrix(render, g_unk71636FC);
        if (!(g_debugFlags & 0x8000)) {
            CamCullMatrix(render, g_unk716363C);
            memcpy(g_unk716367C, g_unk716363C, sizeof(g_unk716363C));
            MatInvert(g_unk716367C);
            CamGroundMatrix(render, g_unk71636BC);
        }
    }
}

/* Camera at the start of a level: eye (0, 1.6, 11) looking down -Z. */
// FUNCTION: ABH 0x488dd0
void CamReset(void)
{
    CAMERA *c = &g_camMain;
    CAMERA *s = &g_camStart;

    CamSetFar(50.0f);
    g_fogScale = g_frustFar;
    c->pos.x = 0;
    c->pos.y = 1.6f;
    c->pos.z = 11.0f;
    c->dir.x = 0;
    c->dir.y = 0;
    c->dir.z = -1.0f;
    c->shake.z = 0;
    c->shake.y = 0;
    c->shake.x = 0;
    c->shakeVel.z = 0;
    c->shakeVel.y = 0;
    c->shakeVel.x = 0;
    c->shakeRest.z = 0;
    c->shakeRest.y = 0;
    c->shakeRest.x = 0;
    memcpy(s, c, sizeof(CAMERA));
    g_unk71637B4 = 0;
    g_unk71637B8 = 0.08f;
}

void CamPathReset(CAMERA *c);

/* Loads the level's camera scene (level is a bit: 1, 2, 4, 8, 16). */
// FUNCTION: ABH 0x488f20
void CamGameStart(int level)
{
    CAMERA *c = &g_camMain;
    CAMERA *s = &g_camStart;

    switch (level) {
    case 1:
        SceneLoad("c01.scn");
        break;
    case 2:
        SceneLoad("c02.scn");
        break;
    case 4:
        SceneLoad("c03.scn");
        break;
    case 8:
        SceneLoad("c04.scn");
        break;
    case 16:
        SceneLoad("c05.scn");
        break;
    default:
        DebugPrintf("Unknown level in zcam_gamestart");
        SceneLoad("c01.scn");
        break;
    }
    c->path = SceneGetDataA("outCam");
    c->minTime = 0;
    c->rampLeft = 0;
    c->maxTime = SceneGetCountA("outCam");
    CamPathReset(c);
    CamReset();
    switch (level) {
    case 1:
        CamSetFar(50.0f);
        break;
    case 2:
        CamSetFar(50.0f);
        break;
    case 4:
        CamSetFar(100.0f);
        break;
    case 8:
        CamSetFar(50.0f);
        break;
    case 16:
        CamSetFar(50.0f);
        break;
    default:
        CamSetFar(50.0f);
        break;
    }
    g_fogScale = g_frustFar;
}

// FUNCTION: ABH 0x489160
void CamRestart(void)
{
    CamReset();
}

// FUNCTION: ABH 0x4891a0
void CamMove(CAMERA *c, float dx, float dy, float dz)
{
    c->pos.x += dx;
    c->pos.y += dy;
    c->pos.z += dz;
}

/* Moves by a vector given in view space. */
// FUNCTION: ABH 0x489210
void CamMoveView(CAMERA *c, float dx, float dy, float dz)
{
    VEC3 d;
    VEC3 o;

    d.x = dx;
    d.y = dy;
    d.z = dz;
    MatTransform(&d, g_unk71636FC, &o);
    c->pos.x += o.x;
    c->pos.y += o.y;
    c->pos.z += o.z;
}

// FUNCTION: ABH 0x4892b0
void CamRotate(CAMERA *c, float rx, float ry, float rz)
{
    VEC3 ang;
    float m[16];

    ang.x = rx;
    ang.y = ry;
    ang.z = rz;
    MatrixFromEuler(m, &ang);
    MatTransform(&c->dir, m, &c->dir);
}

// FUNCTION: ABH 0x489340
void FreeCamMove(float dx, float dy, float dz)
{
    CamMoveView(&g_camFree, dx, dy, dz);
}

// FUNCTION: ABH 0x4893a0
void FreeCamRotate(float rx, float ry, float rz)
{
    CamRotate(&g_camFree, rx, ry, rz);
}

// FUNCTION: ABH 0x489400
void FreeCamZoom(float f)
{
    g_camFree.fov *= f;
}

// FUNCTION: ABH 0x489440
void FreeCamResetDir(void)
{
    g_camFree.dir.x = 0;
    g_camFree.dir.y = 0;
    g_camFree.dir.z = 1.0f;
    g_camFree.up.x = 0;
    g_camFree.up.y = -1.0f;
    g_camFree.up.z = 0;
}

// FUNCTION: ABH 0x4894c0
void CamSetFov(float fov)
{
    float focal;

    focal = 400.0f / (35.0f / (fov * 2.0f));
    g_focalX = focal;
    g_focalY = focal;
    g_fov = fov;
    g_tanHalfFov = tan(fov * 0.5f);
}

// FUNCTION: ABH 0x489560
void CamPathReset(CAMERA *c)
{
    c->time = 0;
    c->minTime = 0;
    c->speed = 0.75f;
}

/* Places the camera on its path at c->time. */
// FUNCTION: ABH 0x4895c0
void CamPathSample(CAMERA *c)
{
    VEC3 ang;
    CAMKEY *k0;
    CAMKEY *k1;
    float m0[16];
    float m1[16];
    float m[16];
    int i;
    float q0[4];
    float q1[4];
    float q[4];
    float t;

    i = (int)floor(c->time);
    k0 = &c->path[i];
    ang.x = k0->ang.x * 3.1415927f / 180.0f;
    ang.y = k0->ang.y * 3.1415927f / 180.0f;
    ang.z = k0->ang.z * 3.1415927f / 180.0f;
    MatFromEulerXYZ(m0, &ang);
    QuatFromMat(q0, m0);
    i = (int)ceil(c->time);
    k1 = &c->path[i];
    ang.x = k1->ang.x * 3.1415927f / 180.0f;
    ang.y = k1->ang.y * 3.1415927f / 180.0f;
    ang.z = k1->ang.z * 3.1415927f / 180.0f;
    MatFromEulerXYZ(m1, &ang);
    QuatFromMat(q1, m1);
    t = fmod(c->time, 1.0);
    QuatSlerp(q0, q1, q, t);
    MatFromQuat(m, q);
    c->pos.x = (1.0f - t) * k0->pos.x + t * k1->pos.x;
    c->pos.y = (1.0f - t) * k0->pos.y + t * k1->pos.y;
    c->pos.z = (1.0f - t) * k0->pos.z + t * k1->pos.z;
    c->dir.x = -m[8];
    c->dir.y = -m[9];
    c->dir.z = -m[10];
    c->up.x = -m[4];
    c->up.y = -m[5];
    c->up.z = -m[6];
    c->fov = k0->fov;
}

/* End of the path: back to the start and restart the attract script. */
// FUNCTION: ABH 0x4898d0
void CamPathEnd(CAMERA *c)
{
    c->time = c->minTime;
    ScriptGameStart(0);
}

// FUNCTION: ABH 0x489930
void CamScreenToWorld(VEC3 *in, VEC3 *out)
{
    float x;
    float y;

    x = in->x - g_screenCX;
    y = in->y - g_screenCY;
    x = x / g_focalX;
    y = y / g_focalY;
    x = x * in->z;
    y = y * in->z;
    out->x = -x;
    out->y = y;
    out->z = in->z;
    MatTransform(out, g_unk716367C, out);
}

/* Projects a point; screen->z becomes 1/depth (x, y are 0 at depth 0). */
// FUNCTION: ABH 0x489a10
void CamWorldToScreen(VEC3 *world, VEC3 *screen)
{
    MatTransform(world, g_unk716363C, screen);
    if (screen->z != 0) {
        screen->z = 1.0f / screen->z;
        screen->x = -screen->z * g_focalX * screen->x;
        screen->y = g_focalY * screen->z * screen->y;
        screen->x = g_screenCX + screen->x;
        screen->y = g_screenCY + screen->y;
    } else {
        screen->x = 0;
        screen->y = 0;
    }
}

/* Fixed camera at the origin looking down -Z (menus, select screen). */
// FUNCTION: ABH 0x489b20
void CamSetupFixed(void)
{
    CAMERA *c = &g_camRender;
    CAMERA *free;

    if (!g_freeCam)
        g_focalX = g_focalY = 800.0f;
    c->up.x = g_camUp.x;
    c->up.y = g_camUp.y;
    c->up.z = g_camUp.z;
    c->pos.x = 0;
    c->pos.y = 0;
    c->pos.z = 0;
    c->dir.x = 0;
    c->dir.y = 0;
    c->dir.z = -1.0f;
    CamSetFar(50.0f);
    if (g_freeCam) {
        free = &g_camFree;
        memcpy(c, free, sizeof(CAMERA));
    }
    CamViewMatrix(c, g_viewMatrix);
    CamApplyShake(g_viewMatrix);
    CamCullMatrix(c, g_unk716363C);
    memcpy(g_unk716367C, g_unk716363C, sizeof(g_unk716363C));
    MatInvert(g_unk716367C);
    CamRotMatrix(c, g_unk71636FC);
    CamGroundMatrix(c, g_unk71636BC);
    if (g_freeCam) {
        memcpy(g_unk7163774, g_unk716367C, sizeof(g_unk716367C));
        c = &g_camFree;
        CamViewMatrix(c, g_viewMatrix);
        CamRotMatrix(c, g_unk71636FC);
    }
}
