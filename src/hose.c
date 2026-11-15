/*
 * hose.c - the hose (type 0x10008): a skinned creature that loops one
 * animation and sprays effects where it is shot; five hits break it, when
 * it swaps to its broken skin. Its AI state machine is hose_ai.
 *
 * Original object boundaries: functions 0x413330..0x41360F, constants
 * 0x5114C8..0x5114E3 (the string only); no data.
 */
#include "abh.h"

// FUNCTION: ABH 0x413330
int HoseInit(ACTOR *a)
{
    BODY *body;

    body = a->body;
    AnimSet(a, 0, 120.0f);
    return 0;
}

/* Nothing calls it. */
// FUNCTION: ABH 0x413390
int HoseDie(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->state = 4;
    AnimStop(a);
    AiSetState(ai, 0xF01);
    return 0;
}

/* Shot: an effect at the bone that was hit, or the broken skin once its
 * health is gone. */
// FUNCTION: ABH 0x413410
int HoseTouch(ACTOR *a, PLAYER *p, char *hit)
{
    BODY *body;
    float *m;

    if (a->state != 1)
        return 0;
    body = a->body;
    a->health -= 0.2f;
    if (a->health > 0.0f) {
        m = body->skel->bones[((HIT *)hit)->part];
        PfxPlayHitOn(0, a, (HIT *)hit, (ACTOR_INST *)m, (VEC3 *)(m + 12));
    } else {
        a->state = 4;
        SkinAttach(body, 0x13, 0, 9999999.0f);
        SkinAttachShadow(body, 0x14);
        AiSetState(&body->ai, 0xF01);
    }
    return 0;
}

// FUNCTION: ABH 0x413530
int HoseUpdate(ACTOR *a)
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
        AnimPlayKeep(a, 0, 120.0f);
        break;
    case 0xF01:
        AnimPlayKeep(a, 0, 120.0f);
        break;
    default:
        DebugPrintf("hose_ai: bad ai state");
    }
    return 0;
}
