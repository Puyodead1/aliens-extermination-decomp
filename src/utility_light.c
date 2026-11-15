/*
 * utility_light.c - the utility light (type 0x1000B): a lamp that throws a
 * point light from its bulb until it is shot out, and the AI state machine
 * untility_light_ai (sic).
 *
 * Original object boundaries: functions 0x41EC00..0x41EF2F, constants
 * 0x511770..0x511797. It has no data.
 */
#include "abh.h"
#include <string.h>

// FUNCTION: ABH 0x41ec00
int UtilLightInit(ACTOR *a)
{
    BODY *body;

    body = a->body;
    Unk4062B0(a, 1.0f, 120.0f);
    return 0;
}

// FUNCTION: ABH 0x41ec70
int UtilLightOff(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->state = 4;
    Unk406990(a);
    AiSetState(ai, 0xF01);
    return 0;
}

/* A white point light 0.24 out from the bulb bone, for one frame. */
// FUNCTION: ABH 0x41ecf0
int UtilLightEffect(ACTOR *a)
{
    LIGHT l;
    BODY *body;

    if (a->state != 1)
        return 0;
    body = a->body;
    memset(&l, 0, sizeof(l));
    l.pos.x = 0.24f;
    l.pos.y = 0;
    l.pos.z = 0;
    MatTransform(&l.pos, body->skel->bones[5], &l.pos);
    l.color.x = 1.0f;
    l.color.y = 1.0f;
    l.color.z = 1.0f;
    l.flags = LIGHT_POINT;
    l.range = 10.0f;
    l.end = 0;
    LightAdd(&l);
    return 0;
}

/* Shot out. */
// FUNCTION: ABH 0x41ee00
int UtilLightTouch(ACTOR *a, PLAYER *p, char *hit)
{
    BODY *body;

    if (a->state != 1)
        return 0;
    body = a->body;
    a->state = 4;
    return 0;
}

// FUNCTION: ABH 0x41ee70
int UtilLightUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;

    body = a->body;
    ai = &body->ai;
    switch (ai->state) {
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x200:
        Unk406410(a, 1.0f, 120.0f);
        break;
    default:
        DebugPrintf("untility_light_ai: bad ai state");
    }
    return 0;
}
