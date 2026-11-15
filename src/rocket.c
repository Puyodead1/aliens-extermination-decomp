/*
 * rocket.c - the player's homing rockets (actor type 0x2003D).
 *
 * A rocket flies along a cubic Bezier curve from the player's side of the
 * screen to the point aimed at. When the player had a target locked, the
 * end point follows that target. At the end of the curve it explodes.
 */
#include "abh.h"
#include <string.h>

#define ACTOR_ROCKET 0x2003D

/* Unreferenced: 60 keys of a recorded path, each a time (0 to 10) and five
   values. Owner unknown: it lies in .data between queen.c and script.c. */
// GLOBAL: ABH 0x9e9948
float g_unk9E9948[60][6] = {
    { 0.0f, 1.552713f, -0.162845f, -0.00029f, -0.02752f, 0.004292f },
    { 0.169225f, 1.538995f, -0.159522f, -0.000328f, -0.054429f, 0.010896f },
    { 0.338474f, 1.525764f, -0.155783f, -0.000366f, -0.080654f, 0.019724f },
    { 0.507729f, 1.513024f, -0.151626f, -0.000404f, -0.10612f, 0.030692f },
    { 0.676975f, 1.500779f, -0.147051f, -0.000442f, -0.130754f, 0.043714f },
    { 0.846199f, 1.489029f, -0.142057f, -0.000479f, -0.154483f, 0.058702f },
    { 1.015389f, 1.477777f, -0.136643f, -0.000516f, -0.177235f, 0.075569f },
    { 1.184536f, 1.467024f, -0.130806f, -0.000554f, -0.198936f, 0.094225f },
    { 1.353634f, 1.456882f, -0.124436f, -0.000644f, -0.219411f, 0.114488f },
    { 1.5227f, 1.448337f, -0.116455f, -0.000813f, -0.238354f, 0.136052f },
    { 1.691783f, 1.441615f, -0.106593f, -0.000981f, -0.255452f, 0.158606f },
    { 1.860933f, 1.43672f, -0.094855f, -0.001148f, -0.270393f, 0.181836f },
    { 2.030197f, 1.433656f, -0.081252f, -0.001313f, -0.282864f, 0.20543f },
    { 2.19961f, 1.432427f, -0.065799f, -0.001476f, -0.292558f, 0.229074f },
    { 2.369197f, 1.433038f, -0.048522f, -0.001637f, -0.299165f, 0.252455f },
    { 2.538968f, 1.43549f, -0.029457f, -0.001795f, -0.302433f, 0.275284f },
    { 2.708908f, 1.43916f, -0.009705f, -0.001702f, -0.302489f, 0.297491f },
    { 2.878963f, 1.442702f, 0.008326f, -0.001541f, -0.299634f, 0.319107f },
    { 3.049073f, 1.446059f, 0.024568f, -0.001383f, -0.294168f, 0.340165f },
    { 3.219191f, 1.449223f, 0.039049f, -0.001227f, -0.286389f, 0.3607f },
    { 3.389283f, 1.452187f, 0.051798f, -0.001074f, -0.276587f, 0.380747f },
    { 3.559329f, 1.454946f, 0.062845f, -0.000922f, -0.265049f, 0.400341f },
    { 3.729318f, 1.457499f, 0.072217f, -0.000773f, -0.252059f, 0.419519f },
    { 3.899257f, 1.459852f, 0.079942f, -0.000636f, -0.237848f, 0.438224f },
    { 4.069136f, 1.463426f, 0.086777f, -0.000605f, -0.222499f, 0.456132f },
    { 4.23901f, 1.469213f, 0.09326f, -0.000574f, -0.206069f, 0.472863f },
    { 4.408902f, 1.47722f, 0.099393f, -0.000543f, -0.188613f, 0.488037f },
    { 4.578837f, 1.487452f, 0.105176f, -0.000512f, -0.170189f, 0.501271f },
    { 4.748833f, 1.499918f, 0.110611f, -0.000482f, -0.150853f, 0.512181f },
    { 4.918891f, 1.514625f, 0.115698f, -0.000451f, -0.130666f, 0.520381f },
    { 5.089003f, 1.531577f, 0.120437f, -0.00042f, -0.109691f, 0.525491f },
    { 5.259139f, 1.55047f, 0.12476f, -0.000356f, -0.088058f, 0.527417f },
    { 5.429259f, 1.568266f, 0.127989f, -0.000239f, -0.065984f, 0.526455f },
    { 5.599331f, 1.584178f, 0.129952f, -0.000123f, -0.043687f, 0.522929f },
    { 5.769341f, 1.598206f, 0.130653f, -7e-06f, -0.021385f, 0.517161f },
    { 5.93929f, 1.610358f, 0.130094f, 0.000109f, 0.000706f, 0.509474f },
    { 6.10919f, 1.620642f, 0.128277f, 0.000225f, 0.022373f, 0.500187f },
    { 6.279065f, 1.629067f, 0.125201f, 0.00034f, 0.043402f, 0.489618f },
    { 6.448945f, 1.635638f, 0.120864f, 0.000456f, 0.063582f, 0.478061f },
    { 6.618866f, 1.640997f, 0.115276f, 0.000568f, 0.082701f, 0.465526f },
    { 6.788836f, 1.647209f, 0.108444f, 0.000684f, 0.100538f, 0.451839f },
    { 6.958859f, 1.654516f, 0.100262f, 0.000812f, 0.116851f, 0.436801f },
    { 7.128922f, 1.66304f, 0.090576f, 0.000955f, 0.131366f, 0.420194f },
    { 7.299004f, 1.672946f, 0.07918f, 0.001119f, 0.143767f, 0.401764f },
    { 7.469054f, 1.684446f, 0.065796f, 0.00131f, 0.15369f, 0.381219f },
    { 7.63903f, 1.697817f, 0.050054f, 0.001536f, 0.160699f, 0.358213f },
    { 7.808838f, 1.71335f, 0.031516f, 0.001758f, 0.164426f, 0.332559f },
    { 7.978364f, 1.728211f, 0.011918f, 0.001743f, 0.164849f, 0.304602f },
    { 8.147573f, 1.740366f, -0.007413f, 0.001696f, 0.162059f, 0.274852f },
    { 8.316455f, 1.749286f, -0.026072f, 0.001614f, 0.156211f, 0.243899f },
    { 8.485029f, 1.754514f, -0.043634f, 0.001497f, 0.147526f, 0.212395f },
    { 8.653396f, 1.755706f, -0.059686f, 0.001347f, 0.136287f, 0.181046f },
    { 8.821628f, 1.752653f, -0.073853f, 0.001169f, 0.122819f, 0.150563f },
    { 8.989859f, 1.745711f, -0.086115f, 0.001065f, 0.107313f, 0.121382f },
    { 9.158147f, 1.737508f, -0.097982f, 0.001057f, 0.089796f, 0.093654f },
    { 9.326484f, 1.728511f, -0.109714f, 0.001049f, 0.070285f, 0.067515f },
    { 9.494855f, 1.718721f, -0.121306f, 0.001041f, 0.048802f, 0.043102f },
    { 9.663245f, 1.708141f, -0.132757f, 0.001033f, 0.025366f, 0.020552f },
    { 9.831635f, 1.696774f, -0.144063f, 0.001024f, 0.0f, 0.0f },
    { 10.0f, 1.684628f, -0.155221f, 0.001015f, 0.0f, 0.0f },
};

/* Unreferenced. */
// FUNCTION: ABH 0x46a660
int Bezier2(VEC3 *p0, VEC3 *p1, VEC3 *p2, float t, VEC3 *out)
{
    float a;
    float b;
    float c;

    a = (1.0f - t) * (1.0f - t);
    b = 2.0f * t * (1.0f - t);
    c = t * t;
    out->x = a * p0->x + b * p1->x + c * p2->x;
    out->y = a * p0->y + b * p1->y + c * p2->y;
    out->z = a * p0->z + b * p1->z + c * p2->z;
    return 0;
}

// FUNCTION: ABH 0x46a760
int Bezier3(VEC3 *p0, VEC3 *p1, VEC3 *p2, VEC3 *p3, float t, VEC3 *out)
{
    float a;
    float b;
    float c;
    float d;
    float u;

    a = (u = 1.0f - t) * u * u;
    b = 3.0f * t * u * u;
    c = 3.0f * t * t * u;
    d = t * t * t;
    out->x = a * p0->x + b * p1->x + c * p2->x + d * p3->x;
    out->y = a * p0->y + b * p1->y + c * p2->y + d * p3->y;
    out->z = a * p0->z + b * p1->z + c * p2->z + d * p3->z;
    return 0;
}

/* Called by ActorRemove: rockets homing on the removed actor fly on. */
// FUNCTION: ABH 0x46a8a0
void RocketsForget(ACTOR *gone)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->type == ACTOR_ROCKET && a->target == gone)
            a->target = 0;
        a = ActorNext(a);
    }
}

/* Smoke trail. */
// FUNCTION: ABH 0x46a930
int RocketEffect(ACTOR *a)
{
    LIGHT fx;

    memset(&fx, 0, sizeof(fx));
    fx.pos.x = a->pos.x;
    fx.pos.y = a->pos.y;
    fx.pos.z = a->pos.z;
    fx.color.x = 0.9f;
    fx.color.y = 0.9f;
    fx.color.z = 0.5f;
    fx.flags = LIGHT_POINT;
    fx.range = 3.0f;
    fx.end = 0;
    LightAdd(&fx);
    return 0;
}

// FUNCTION: ABH 0x46aa00
int RocketTouch(ACTOR *a, PLAYER *p, char *hit)
{
    return 0;
}

/* Unreferenced. */
// FUNCTION: ABH 0x46aa40
int RocketHitAliens(ACTOR *a)
{
    ACTOR *b;

    b = ActorFirst();
    while (b) {
        switch (b->type) {
        case 0x10000:
        case 0x10001:
        case 0x10002:
            if (ActorSegHit(b, &a->pos, &a->vel))
                return 1;
            break;
        }
        b = ActorNext(b);
    }
    return 0;
}

// FUNCTION: ABH 0x46aaf0
int RocketUpdate(ACTOR *a)
{
    int r;
    VEC3 old;
    BLAST *blast;
    ACTOR *t;
    float m[16];

    old.x = a->pos.x;
    old.y = a->pos.y;
    old.z = a->pos.z;
    if (a->target) {
        t = a->target;
        MatFromAnglesPosScale(m, &t->ang, &t->pos, t->scale);
        MatTransform(&a->targetOfs, m, &a->bez[3]);
    }
    Bezier3(&a->bez[0], &a->bez[1], &a->bez[2], &a->bez[3], a->bezT, &a->pos);
    a->bezT += a->bezStep;
    if (a->bezT > 1.0f) {
        blast = BlastAdd(&a->pos, 3.0f, 1.0f, a->owner);
        blast->instant = 1;
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        ActorRemove(a);
        return 0;
    }
    a->vel.x = a->pos.x - old.x;
    a->vel.y = a->pos.y - old.y;
    a->vel.z = a->pos.z - old.z;
    PropMatrix(a);
    r = Unk4977F0(100);
    if (r < 45)
        PfxPlay(4, &a->pos, &a->ang);
    else if (r < 90)
        PfxPlay(5, &a->pos, &a->ang);
    else
        PfxPlay(6, &a->pos, &a->ang);
    return 0;
}

// FUNCTION: ABH 0x46adb0
int RocketInit(ACTOR *a)
{
    return 0;
}

// FUNCTION: ABH 0x46ade0
int RocketHitTest(ACTOR *a, VEC3 *p, float radius)
{
    return 0;
}

/* Rocket launcher pickup: five rockets. */
// FUNCTION: ABH 0x46ae20
int RocketGive(PLAYER *p)
{
    GUN *w;

    w = &p->guns[2];
    w->type = 6;
    w->unk0C = 9999999;
    w->unk14 = 0;
    w->unk10 = 1;
    w->ammo = 5.0f;
    w->unk08 = 0;
    return 0;
}

// FUNCTION: ABH 0x46aeb0
int RocketFire(PLAYER *p)
{
    ACTOR *a;
    GUN *w;
    VEC3 unk;
    VEC3 dir;
    float dist;
    VEC3 side;
    VEC3 up;
    ACTOR *t;
    float m[16];
    VEC3 ang;
    VEC3 v;

    w = &p->guns[2];
    if (w->ammo <= 0.0f)
        return 0;
    w->ammo -= 1.0f;
    a = ActorAlloc(ACTOR_ROCKET);
    if (!a)
        return 0;
    p->stats[6]++;
    a->unk00C = -1;
    a->def = 0;
    CamGetPos(&unk);
    a->pos.x = p->gunPos.x + p->aimDir.x;
    a->pos.y = p->gunPos.y + p->aimDir.y;
    a->pos.z = p->gunPos.z + p->aimDir.z;
    a->ang.x = 0;
    a->ang.y = 0;
    a->ang.z = 0;
    a->state = 1;
    dir.x = p->aimDir.x;
    dir.y = p->aimDir.y;
    dir.z = p->aimDir.z;
    DirToAngles(&a->ang, &dir);
    a->onTouch = RocketTouch;
    a->onUpdate = (void (*)(ACTOR *))RocketUpdate;
    a->onInit = RocketInit;
    a->onHitTest = RocketHitTest;
    a->onEffect = RocketEffect;
    if (a->onInit)
        a->onInit(a);
    a->owner = p;

    /* Launch from the player's side of the screen. */
    if (p->id == 0) {
        a->bez[0].x = 120.00001f;
        a->bez[0].y = 630.0f;
        a->bez[0].z = 1.5f;
        VecCross(&side, (VEC3 *)g_axisY, &p->aimDir);
    } else {
        a->bez[0].x = 680.0f;
        a->bez[0].y = 630.0f;
        a->bez[0].z = 1.5f;
        VecCross(&side, &p->aimDir, (VEC3 *)g_axisY);
    }
    if (FAbs(p->aimDir.x) > FAbs(p->aimDir.z))
        VecCross(&up, (VEC3 *)g_axisZ, &p->aimDir);
    else
        VecCross(&up, (VEC3 *)g_axisX, &p->aimDir);
    if (up.y < 0.0f) {
        up.x = -up.x;
        up.y = -up.y;
        up.z = -up.z;
    }
    CamScreenToWorld(&a->bez[0], &a->bez[0]);
    a->bez[3].x = p->shot.pos.x;
    a->bez[3].y = p->shot.pos.y;
    a->bez[3].z = p->shot.pos.z;
    a->bez[1].x = 0.6666f * a->bez[0].x + 0.3333f * a->bez[3].x;
    a->bez[1].y = 0.6666f * a->bez[0].y + 0.3333f * a->bez[3].y;
    a->bez[1].z = 0.6666f * a->bez[0].z + 0.3333f * a->bez[3].z;
    a->bez[2].x = 0.3333f * a->bez[0].x + 0.6666f * a->bez[3].x;
    a->bez[2].y = 0.3333f * a->bez[0].y + 0.6666f * a->bez[3].y;
    a->bez[2].z = 0.3333f * a->bez[0].z + 0.6666f * a->bez[3].z;
    dist = VecDist(&a->bez[0], &a->bez[3]);
    if (dist > 0.0f) {
        VecSetLength(&up.x, dist * 0.1f);
        VecSetLength(&side.x, dist * 0.05f);
    }
    if (p->id == 0)
        a->bez[1].x = 120.00001f;
    else
        a->bez[1].x = 680.0f;
    a->bez[1].y = 300.0f - dist / 100.0f;
    a->bez[1].z = dist * 0.333f + 1.5f;
    CamScreenToWorld(&a->bez[1], &a->bez[1]);
    a->bez[2].x += 0.5f * side.x + 0.5f * up.x;
    a->bez[2].y += 0.5f * side.y + 0.5f * up.y;
    a->bez[2].z += 0.5f * side.z + 0.5f * up.z;
    a->bezT = 0;
    if (dist > 0.0f)
        a->bezStep = 0.2f / dist;
    if (a->bezStep > 0.05f)
        a->bezStep = 0.05f;

    if (p->shot.kind == 2) {
        t = p->shot.actor;
        a->target = t;
        MatFromAnglesPosScale(m, &t->ang, &t->pos, t->scale);
        MatRotateInv(&p->shot.normal, m, &v);
        DirToAngles(&ang, &v);
        v.x = p->shot.pos.x - t->pos.x;
        v.y = p->shot.pos.y - t->pos.y;
        v.z = p->shot.pos.z - t->pos.z;
        MatRotateInv(&v, m, &v);
        a->targetOfs = v;
    } else {
        a->target = 0;
    }
    return 1;
}
