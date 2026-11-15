/*
 * flame.c - the flame unit's stream of fire, one per player: a chain of
 * 30 particles shot from the bottom corner of the player's side of the
 * screen towards what the gun points at, each one link further along and
 * one animation frame older than the one before. The chain is drawn as
 * flame sprites (flame.tga, 42 frames) spaced along a curve through every
 * three particles, it lights the scene at both ends, and the far end sets
 * alight (onTouch) what it reaches and leaves fire rings (firering.c).
 *
 * Original object boundaries: functions 0x433FB0..0x43540F, .data
 * 0x528EF8..0x5296D7 (the sprite frames), bss 0x69FE460..0x69FF05F, data
 * 0xA05744 (sprite roll). Driven from the effects code at
 * 0x4312B0..0x4316EB.
 */
#include "abh.h"
#include <GL/gl.h>
#include <math.h>
#include <string.h>

/* A link of the chain, 0x28 bytes. */
typedef struct FLAMEPART {
    VEC3 pos;                       /* 0x00 */
    float size;                     /* 0x0C */
    VEC3 vel;                       /* 0x10 */
    int active;                     /* 0x1C */
    int frame;                      /* 0x20: sprite frame; past 41 the link is spent */
    int index;                      /* 0x24 */
} FLAMEPART;

/* A player's flame, 0x4CC bytes. */
typedef struct FLAME {
    FLAMEPART parts[30];            /* 0x000: [0] at the nozzle */
    float phase;                    /* 0x4B0: size wobble */
    PLAYER *player;                 /* 0x4B4 */
    int firing;                     /* 0x4B8: set by FlameFire for one frame */
    VEC3 nozzle;                    /* 0x4BC: screen position */
    int id;                         /* 0x4C8 */
} FLAME;

// GLOBAL: ABH 0x528ef8
IMAGE g_flameImages[42] = {
    { 0, 0, 120.0f, 81.0f, 0, 0, 0, 0, 0.000488f, 0.999512f, 0.116699f, 0.921387f },  /* 0 */
    { 0, 0, 120.0f, 81.0f, 0, 81.0f, 0, 0, 0.000488f, 0.92041f, 0.116699f, 0.842285f },  /* 1 */
    { 0, 0, 120.0f, 81.0f, 0, 162.0f, 0, 0, 0.000488f, 0.841309f, 0.116699f, 0.763184f },  /* 2 */
    { 0, 0, 120.0f, 81.0f, 0, 243.0f, 0, 0, 0.000488f, 0.762207f, 0.116699f, 0.684082f },  /* 3 */
    { 0, 0, 120.0f, 81.0f, 0, 324.0f, 0, 0, 0.000488f, 0.683105f, 0.116699f, 0.60498f },  /* 4 */
    { 0, 0, 120.0f, 81.0f, 0, 405.0f, 0, 0, 0.000488f, 0.604004f, 0.116699f, 0.525879f },  /* 5 */
    { 0, 0, 120.0f, 81.0f, 0, 486.0f, 0, 0, 0.000488f, 0.524902f, 0.116699f, 0.446777f },  /* 6 */
    { 0, 0, 120.0f, 81.0f, 0, 567.0f, 0, 0, 0.000488f, 0.445801f, 0.116699f, 0.367676f },  /* 7 */
    { 0, 0, 120.0f, 81.0f, 0, 648.0f, 0, 0, 0.000488f, 0.366699f, 0.116699f, 0.288574f },  /* 8 */
    { 0, 0, 120.0f, 81.0f, 0, 729.0f, 0, 0, 0.000488f, 0.287598f, 0.116699f, 0.209473f },  /* 9 */
    { 0, 0, 120.0f, 81.0f, 0, 810.0f, 0, 0, 0.000488f, 0.208496f, 0.116699f, 0.130371f },  /* 10 */
    { 0, 0, 120.0f, 81.0f, 0, 891.0f, 0, 0, 0.000488f, 0.129395f, 0.116699f, 0.05127f },  /* 11 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 0, 0, 0, 0.117676f, 0.999512f, 0.233887f, 0.921387f },  /* 12 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 81.0f, 0, 0, 0.117676f, 0.92041f, 0.233887f, 0.842285f },  /* 13 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 162.0f, 0, 0, 0.117676f, 0.841309f, 0.233887f, 0.763184f },  /* 14 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 243.0f, 0, 0, 0.117676f, 0.762207f, 0.233887f, 0.684082f },  /* 15 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 324.0f, 0, 0, 0.117676f, 0.683105f, 0.233887f, 0.60498f },  /* 16 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 405.0f, 0, 0, 0.117676f, 0.604004f, 0.233887f, 0.525879f },  /* 17 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 486.0f, 0, 0, 0.117676f, 0.524902f, 0.233887f, 0.446777f },  /* 18 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 567.0f, 0, 0, 0.117676f, 0.445801f, 0.233887f, 0.367676f },  /* 19 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 648.0f, 0, 0, 0.117676f, 0.366699f, 0.233887f, 0.288574f },  /* 20 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 729.0f, 0, 0, 0.117676f, 0.287598f, 0.233887f, 0.209473f },  /* 21 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 810.0f, 0, 0, 0.117676f, 0.208496f, 0.233887f, 0.130371f },  /* 22 */
    { 0, 0, 120.0f, 81.0f, 120.0f, 891.0f, 0, 0, 0.117676f, 0.129395f, 0.233887f, 0.05127f },  /* 23 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 0, 0, 0, 0.234863f, 0.999512f, 0.351074f, 0.921387f },  /* 24 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 81.0f, 0, 0, 0.234863f, 0.92041f, 0.351074f, 0.842285f },  /* 25 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 162.0f, 0, 0, 0.234863f, 0.841309f, 0.351074f, 0.763184f },  /* 26 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 243.0f, 0, 0, 0.234863f, 0.762207f, 0.351074f, 0.684082f },  /* 27 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 324.0f, 0, 0, 0.234863f, 0.683105f, 0.351074f, 0.60498f },  /* 28 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 405.0f, 0, 0, 0.234863f, 0.604004f, 0.351074f, 0.525879f },  /* 29 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 486.0f, 0, 0, 0.234863f, 0.524902f, 0.351074f, 0.446777f },  /* 30 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 567.0f, 0, 0, 0.234863f, 0.445801f, 0.351074f, 0.367676f },  /* 31 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 648.0f, 0, 0, 0.234863f, 0.366699f, 0.351074f, 0.288574f },  /* 32 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 729.0f, 0, 0, 0.234863f, 0.287598f, 0.351074f, 0.209473f },  /* 33 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 810.0f, 0, 0, 0.234863f, 0.208496f, 0.351074f, 0.130371f },  /* 34 */
    { 0, 0, 120.0f, 81.0f, 240.0f, 891.0f, 0, 0, 0.234863f, 0.129395f, 0.351074f, 0.05127f },  /* 35 */
    { 0, 0, 120.0f, 81.0f, 360.0f, 0, 0, 0, 0.352051f, 0.999512f, 0.468262f, 0.921387f },  /* 36 */
    { 0, 0, 120.0f, 81.0f, 360.0f, 81.0f, 0, 0, 0.352051f, 0.92041f, 0.468262f, 0.842285f },  /* 37 */
    { 0, 0, 120.0f, 81.0f, 360.0f, 162.0f, 0, 0, 0.352051f, 0.841309f, 0.468262f, 0.763184f },  /* 38 */
    { 0, 0, 120.0f, 81.0f, 360.0f, 243.0f, 0, 0, 0.352051f, 0.762207f, 0.468262f, 0.684082f },  /* 39 */
    { 0, 0, 120.0f, 81.0f, 360.0f, 324.0f, 0, 0, 0.352051f, 0.683105f, 0.468262f, 0.60498f },  /* 40 */
    { 0, 0, 120.0f, 81.0f, 360.0f, 405.0f, 0, 0, 0.352051f, 0.604004f, 0.468262f, 0.525879f },  /* 41 */
};

// GLOBAL: ABH 0x69fe460
FLAME g_flames[2];

// GLOBAL: ABH 0x69ff000
VTX2 g_flameVerts[4];

// GLOBAL: ABH 0xa05744
float g_flameRoll;

// FUNCTION: ABH 0x433fb0
void FlameInit(void)
{
    int j;
    int i;
    FLAME *f;
    FLAMEPART *p;

    TexLoad("flame.tga", 0x37E, 0);
    for (i = 0; i < 2; i++) {
        f = &g_flames[i];
        f->phase = 0;
        f->player = &g_players[i];
        f->id = i;
        f->firing = 0;
        if (i == 0) {
            f->nozzle.x = 120.00001f;
            f->nozzle.y = 630.0f;
            f->nozzle.z = 1.5f;
        } else {
            f->nozzle.x = 680.0f;
            f->nozzle.y = 630.0f;
            f->nozzle.z = 1.5f;
        }
        for (j = 0; j < 30; j++) {
            p = &f->parts[j];
            p->pos.x = 0;
            p->pos.y = 0;
            p->pos.z = 0;
            p->size = j * 0.1f + 1.0f;
            p->active = 0;
            p->frame = 42;
            p->index = j;
        }
    }
}

// FUNCTION: ABH 0x434190
void FlameReset(void)
{
}

/* One sprite at t along the curve through p0, p1 and p2, sized and
   framed from p0 and p1. */
// FUNCTION: ABH 0x4341c0
void FlameSprite(FLAMEPART *p0, FLAMEPART *p1, FLAMEPART *p2, float t)
{
    float m[16];
    IMAGE *img;
    VTX2 *v;
    unsigned int color;
    unsigned int rgb;
    float r;
    float g;
    float b;
    float alpha;
    int ia;
    VEC3 eye;
    float bill[16];
    float w;
    float h;
    VEC3 pos;
    float size;
    float k0;
    float k1;
    float k2;

    if (p0->frame > 41)
        return;
    k0 = (1.0f - t) * (1.0f - t);
    k1 = 2.0f * t * (1.0f - t);
    k2 = t * t;
    pos.x = k0 * p0->pos.x + k1 * p1->pos.x + k2 * p2->pos.x;
    pos.y = k0 * p0->pos.y + k1 * p1->pos.y + k2 * p2->pos.y;
    pos.z = k0 * p0->pos.z + k1 * p1->pos.z + k2 * p2->pos.z;
    g_flameRoll += 0.01f - RandF(0.02f);
    if (PointOffScreen(&pos))
        return;
    CamGetPos(&eye);
    Unk4052C0(&pos, &eye, t + g_flameRoll, bill);
    MatMul(g_viewMatrix, bill, m);
    GlLoadMatrix(m);
    size = t * p1->size + (1.0f - t) * p0->size;
    img = &g_flameImages[p0->frame];
    alpha = size - 0.3f;
    if (alpha < 0.0f)
        alpha = 0;
    if (alpha > 1.0f)
        alpha = 1.0f;
    alpha = 1.0f - alpha;
    alpha *= alpha;
    ia = alpha * 48.0f;
    r = size * 8.0f;
    if (r > 1.0f)
        r = 1.0f;
    g = size * 8.0f;
    if (g > 1.0f)
        g = 1.0f;
    b = 1.0f;
    rgb = ((int)(r * 255.0f) & 0xFF) | (((int)(g * 255.0f) & 0xFF) << 8)
        | (((int)(b * 255.0f) & 0xFF) << 16);
    v = g_flameVerts;
    w = 0.6f * size;
    h = w * 0.675;
    if (w > 0.0f) {
        color = ((ia + Unk4977F0(0x40)) << 24) | rgb;
        v->pos.x = -w;
        v->pos.y = -h;
        v->pos.z = 0;
        v->color = color;
        v->u = img->u0;
        v->v = img->v1;
        v++;
        color = ((ia + Unk4977F0(0x40)) << 24) | rgb;
        v->pos.x = -w;
        v->pos.y = h;
        v->pos.z = 0;
        v->color = color;
        v->u = img->u0;
        v->v = img->v0;
        v++;
        color = ((ia + Unk4977F0(0x40)) << 24) | rgb;
        v->pos.x = w;
        v->pos.y = -h;
        v->pos.z = 0;
        v->color = color;
        v->u = img->u1;
        v->v = img->v1;
        v++;
        color = ((ia + Unk4977F0(0x40)) << 24) | rgb;
        v->pos.x = w;
        v->pos.y = h;
        v->pos.z = 0;
        v->color = color;
        v->u = img->u1;
        v->v = img->v0;
        v++;
        ShaderDrawStrip(4);
    }
}

/* Sprites along the chain, spaced by their size on screen. */
// FUNCTION: ABH 0x434770
void FlameDrawChain(FLAME *f)
{
    FLAMEPART *p0;
    FLAMEPART *p1;
    FLAMEPART *p2;
    VEC3 s0;
    VEC3 s1;
    VEC3 s2;
    float len;
    int i;
    float size;
    float t;
    float step;
    float dx;
    float dy;

    for (i = 0; i < 27; i++) {
        p0 = &f->parts[i];
        p1 = &f->parts[i + 1];
        p2 = &f->parts[i + 2];
        CamWorldToScreen(&p0->pos, &s0);
        CamWorldToScreen(&p1->pos, &s1);
        CamWorldToScreen(&p2->pos, &s2);
        if (s0.z < 0.0f && s1.z < 0.0f && s2.z < 0.0f)
            continue;
        dx = s2.x - s0.x;
        dy = s2.y - s0.y;
        len = sqrt(dx * dx + dy * dy);
        size = 480.00003f * p0->size * s1.z;
        if (size < 5.0f)
            size = 5.0f;
        if (len < 1.0f)
            len = 1.0f;
        step = size / (len * 3.0f);
        step = 1.0f / step;
        step = 1.0 / floor(step);
        if (i == 0)
            step *= 0.5f;
        if (step < 0.04f)
            step = 0.04f;
        for (t = 0; t < 0.999f; t += step)
            FlameSprite(p0, p1, p2, t);
    }
}

// FUNCTION: ABH 0x4349d0
void FlameDraw(void)
{
    int i;
    FLAME *f;

    TexBindId(0x37E);
    ShaderSet(0x603, 2, g_flameVerts);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    for (i = 0; i < 2; i++) {
        f = &g_flames[i];
        FlameDrawChain(f);
    }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

/* Moves every link one place down the chain, feeding a new one in at the
   nozzle while firing, burns what the far end reaches and wobbles the
   sizes. */
// FUNCTION: ABH 0x434ab0
void FlameStep(FLAME *f)
{
    VEC3 eye;
    VEC3 dir;
    VEC3 camVel;
    VEC3 k;
    float a;
    float b;
    float c;
    FLAMEPART *p;
    FLAMEPART *prev;
    int i;
    HIT hit;
    float speed;
    ACTOR *actor;

    if (g_paused)
        return;
    CamGetPos(&eye);
    CamGetDir(&dir);
    k.x = 0.5f;
    k.y = 0.5f;
    k.z = 1.25f;
    for (i = 29; i >= 0; i--) {
        p = &f->parts[i];
        if (i < 1) {
            if (f->firing) {
                speed = f->player->shot.dist;
                if (speed > 15.0f)
                    speed = 15.0f;
                speed /= 30.0f;
                CamScreenToWorld(&f->nozzle, &p->pos);
                p->vel.x = f->player->shot.pos.x - p->pos.x;
                p->vel.y = f->player->shot.pos.y - p->pos.y;
                p->vel.z = f->player->shot.pos.z - p->pos.z;
                VecSetLength(&p->vel.x, speed);
                CamGetVel(&camVel);
                p->vel.x = camVel.x + p->vel.x;
                p->vel.y = camVel.y + p->vel.y;
                p->vel.z = camVel.z + p->vel.z;
                p->pos.x += p->vel.x * 1.0f * i;
                p->pos.y += p->vel.y * 1.0f * i;
                p->pos.z += p->vel.z * 1.0f * i;
                p->active = 1;
                p->frame = 4;
            } else {
                p->active = 0;
                p->frame = 42;
            }
        } else {
            prev = &f->parts[i - 1];
            p->active = prev->active;
            p->frame = prev->frame;
            p->frame++;
            p->pos.x = prev->pos.x;
            p->pos.y = prev->pos.y;
            p->pos.z = prev->pos.z;
            p->vel.x = prev->vel.x;
            p->vel.y = prev->vel.y;
            p->vel.z = prev->vel.z;
            if (g_unk7162424 % 5 == 0 && p->active && i == 29) {
                hit.unk1C = 2;
                if (Unk427470(f->player, &hit, &p->pos, &p->vel) && hit.actor) {
                    switch (hit.kind) {
                    case 2:
                        actor = hit.actor;
                        if (actor->onTouch)
                            actor->onTouch(actor, f->player, (char *)&hit);
                    }
                }
            }
            if (g_unk7162424 % 3 == 0 && p->active && i == 29)
                FireRingAdd(&p->pos, 1.0f);
            if (p->active) {
                p->pos.x += p->vel.x;
                p->pos.y += p->vel.y;
                p->pos.z += p->vel.z;
            }
        }
    }
    for (i = 0; i < 30; i++) {
        p = &f->parts[i];
        a = i * 0.025f + 0.025f;
        b = pow(i * 0.04f, 6.0);
        c = sin(f->phase - i * 77.0f * 0.017453292f) * 0.01f;
        p->size = a + b + c;
    }
    f->phase += 12.35 * 0.017453292f;
    f->firing = 0;
}

// FUNCTION: ABH 0x435060
void FlameUpdate(void)
{
    int i;
    FLAME *f;

    for (i = 0; i < 2; i++) {
        f = &g_flames[i];
        FlameStep(f);
    }
}

/* Lights at the nozzle and at the far end of the chain. */
// FUNCTION: ABH 0x4350e0
void FlameLight(FLAME *f)
{
    FLAMEPART *p;
    int i;
    int last;
    LIGHT light;

    p = f->parts;
    if (p->active) {
        memset(&light, 0, sizeof(light));
        light.pos.x = p->pos.x;
        light.pos.y = p->pos.y;
        light.pos.z = p->pos.z;
        light.color.x = 5.0f;
        light.color.y = 3.9f;
        light.color.z = 1.8f;
        light.flags = LIGHT_POINT;
        light.range = 4.0f;
        light.end = 0;
        LightAdd(&light);
    }
    last = 0;
    for (i = 0; i < 30; i++) {
        p = &f->parts[i];
        if (p->active)
            last = i;
    }
    if (last) {
        p = &f->parts[last];
        memset(&light, 0, sizeof(light));
        light.pos.x = p->pos.x;
        light.pos.y = p->pos.y;
        light.pos.z = p->pos.z;
        light.color.x = 5.0f;
        light.color.y = 3.9f;
        light.color.z = 1.8f;
        light.flags = LIGHT_POINT;
        light.range = 4.0f;
        light.end = 0;
        LightAdd(&light);
    }
}

// FUNCTION: ABH 0x4352b0
void FlameLights(void)
{
    int i;
    FLAME *f;

    for (i = 0; i < 2; i++) {
        f = &g_flames[i];
        FlameLight(f);
    }
}

/* The player fires the flame unit this frame. */
// FUNCTION: ABH 0x435330
void FlameFire(PLAYER *p)
{
    FLAME *f;

    f = &g_flames[p->id];
    f->firing = 1;
}

/* Fuel pickup: 25 more, up to 100. */
// FUNCTION: ABH 0x435390
void FlameAddFuel(PLAYER *p)
{
    GUN *g;

    g = &p->guns[1];
    g->ammo += 25.0f;
    if (g->ammo > 100.0f)
        g->ammo = 100.0f;
}
