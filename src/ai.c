/*
 * ai.c - what the creatures share: the actor update and reset loops, facing
 * and turning helpers, the AI script seek, and the animation player
 * (AI_ANIM) that every creature's state machine drives - start an animation
 * with or without a blend from the current pose, run a callback on passing
 * a frame, interrupt an animation and go back to it, and move the actor by
 * the root bone's motion.
 *
 * Original object boundaries: functions 0x404C20..0x40792F, constants
 * 0x51101C..0x51103B (the floats); no data.
 */
#include "abh.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* The AI controller of a creature or hierarchy actor. */
// FUNCTION: ABH 0x404c20
AI_CTRL *ActorAi(ACTOR *a)
{
    BODY *body;
    HIER *h;

    if (a->unk014 == 0x10000) {
        body = a->body;
        return &body->ai;
    }
    if (a->unk014 == 0x40000) {
        h = a->hier;
        return &h->ai;
    }
    return 0;
}

/* Points the AI script at its opcode n (each opcode word holds its argument
 * count in bits 16..19). */
// FUNCTION: ABH 0x404cb0
void AiScriptGoto(ACTOR *a, int n)
{
    BODY *body;
    int i;
    AI_CTRL *ai;
    unsigned int cmd;
    int nargs;

    body = a->body;
    ai = &body->ai;
    ai->defParams = &a->def->ai;
    ai->script = (unsigned int *)ai->defParams;
    i = 0;
    while (i < n && *ai->script) {
        cmd = *ai->script;
        nargs = (cmd & 0xF0000) >> 16;
        nargs++;
        ai->script = ai->script + nargs;
        i++;
    }
}

/* Moves the actor along its leap, in step with the leap animation. */
// FUNCTION: ABH 0x404db0
void AiLeapMove(ACTOR *a)
{
    float t;
    float len;
    VEC3 v;
    BODY *body;
    AI_ANIM *anim;
    AI_CTRL *ai;
    VEC3 *from;
    VEC3 *to;

    body = a->body;
    ai = &body->ai;
    anim = &ai->anim;
    from = &ai->jumpFrom;
    to = &ai->jumpTo;
    t = ai->jumpEnd - anim->frame;
    len = ai->jumpEnd - ai->jumpStart;
    if ((t = t / len) > 1.0f)
        t = 1.0f;
    if (t < 0.0f)
        t = 0.0f;
    v.x = to->x - from->x;
    v.y = to->y - from->y;
    v.z = to->z - from->z;
    v.x *= t;
    v.y *= t;
    v.z *= t;
    a->pos.x = to->x - v.x;
    a->pos.y = to->y - v.y;
    a->pos.z = to->z - v.z;
}

/* Nonzero with probability p (0..1). */
// FUNCTION: ABH 0x404f30
int Chance(float p)
{
    int r;

    r = rand() % 100;
    if (r > p * 100.0f)
        return 0;
    return 1;
}

/* Lets the actor fall. */
// FUNCTION: ABH 0x404fb0
int ActorStartFall(ACTOR *a)
{
    a->gravity = -0.005f;
    a->unk194 = 0;
    a->moving = 1;
    return 0;
}

// FUNCTION: ABH 0x405010
int AiFlag(BODY *body)
{
    return body->ai.unk0C;
}

// FUNCTION: ABH 0x405050
void AiReset(BODY *body)
{
    AI_CTRL *ai;

    ai = &body->ai;
    ai->unk08 = 0;
    ai->timer = 0;
    ai->prevState = 0;
}

// FUNCTION: ABH 0x4050c0
void AiSetState(AI_CTRL *ai, unsigned int state)
{
    ai->timer = 0;
    ai->prevState = ai->state;
    ai->state = state;
}

/* A matrix at pos looking at at, kept upright. */
// FUNCTION: ABH 0x405130
void MatLookAt(VEC3 *pos, VEC3 *at, float *m)
{
    VEC3 dir;
    VEC3 up;
    VEC3 side;

    up.x = 0;
    up.y = 1.0f;
    up.z = 0;
    dir.x = at->x - pos->x;
    dir.y = at->y - pos->y;
    dir.z = at->z - pos->z;
    VecNormalize((float *)&dir);
    VecCross(&side, &up, &dir);
    VecCross(&up, &dir, &side);
    m[0] = side.x;
    m[4] = up.x;
    m[8] = dir.x;
    m[3] = 0;
    m[1] = side.y;
    m[5] = up.y;
    m[9] = dir.y;
    m[7] = 0;
    m[2] = side.z;
    m[6] = up.z;
    m[10] = dir.z;
    m[11] = 0;
    m[12] = pos->x;
    m[13] = pos->y;
    m[14] = pos->z;
    m[15] = 1.0f;
}

/* MatLookAt rolled by angle about the view direction. */
// FUNCTION: ABH 0x4052c0
void MatLookAtRoll(VEC3 *pos, VEC3 *at, float angle, float *out)
{
    float look[16];
    float roll[16];

    MatLookAt(pos, at, look);
    MatRotZ(angle, roll);
    MatMul(look, roll, out);
}

/* Faces the actor along d (in the ground plane). */
// FUNCTION: ABH 0x405350
void ActorFaceDir(ACTOR *a, VEC3 *d)
{
    float ang;

    if (d->x == 0.0f && d->z == 0.0f)
        return;
    ang = atan2(d->x, d->z);
    a->ang.y = ang;
}

// FUNCTION: ABH 0x405400
void ActorFaceActor(ACTOR *a, ACTOR *b)
{
    float ang;

    ang = atan2(b->pos.x - a->pos.x, b->pos.z - a->pos.z);
    a->ang.y = ang;
}

// FUNCTION: ABH 0x405490
void ActorFacePoint(ACTOR *a, VEC3 *p)
{
    float ang;

    ang = atan2(p->x - a->pos.x, p->z - a->pos.z);
    a->ang.y = ang;
}

/* Turns the actor towards target by up to step; 1 once it faces it. */
// FUNCTION: ABH 0x405520
int ActorTurnTo(ACTOR *a, VEC3 *target, float step)
{
    float ang;
    float diff;
    float m[16];
    VEC3 v;

    v.x = target->x - a->pos.x;
    v.y = 0;
    v.z = target->z - a->pos.z;
    MatRotZ(a->ang.z, m);
    MatTransform(&v, m, &v);
    ang = atan2(v.x, v.z);
    diff = ang - a->ang.y;
    while (diff > 3.1415927f)
        diff -= 6.2831855f;
    while (diff < -3.1415927f)
        diff += 6.2831855f;
    if (diff < 0.0f) {
        if (diff > -step) {
            a->ang.y = ang;
            return 1;
        }
        a->ang.y -= step;
    } else if (diff < step)
        return 1;
    else
        a->ang.y += step;
    return 0;
}

// FUNCTION: ABH 0x4056c0
int ActorTurnToActor(ACTOR *a, ACTOR *b, float step)
{
    return ActorTurnTo(a, &b->pos, step);
}

/* The rotation that faces the actor towards p. */
// FUNCTION: ABH 0x405720
void ActorFaceMatrix(ACTOR *a, VEC3 *p, float *m)
{
    float ang;

    ang = atan2(p->x - a->pos.x, p->z - a->pos.z);
    MatRotY(ang, m);
}

/* The point dist from a towards b. */
// FUNCTION: ABH 0x4057b0
void ActorPointToward(ACTOR *a, ACTOR *b, float dist, VEC3 *out)
{
    VEC3 v;

    VecSub(&b->pos, &a->pos, &v);
    VecNormalize((float *)&v);
    out->x = v.x * dist + a->pos.x;
    out->y = v.y * dist + a->pos.y;
    out->z = v.z * dist + a->pos.z;
}

/* Puts a at ofs (turned by a's heading) from b. */
// FUNCTION: ABH 0x405860
void ActorPlaceAt(ACTOR *a, ACTOR *b, VEC3 *ofs)
{
    float m[16];
    VEC3 v;

    MatRotY(a->ang.y, m);
    MatTransform(ofs, m, &v);
    a->pos.x = v.x + b->pos.x;
    a->pos.y = v.y + b->pos.y;
    a->pos.z = v.z + b->pos.z;
}

// FUNCTION: ABH 0x405910
void AiNop(void)
{
}

// FUNCTION: ABH 0x405940
void AiTick(BODY *body)
{
    body->ai.timer += g_unk7162420;
    body->ai.unk0C = 0;
    body->ai.unk08++;
    if (body->ai.unk08 > body->ai.unk04 && Chance(body->ai.unk04))
        body->ai.unk0C = 1;
}

/* Steps every actor: the top-level ones first, then the children. */
// FUNCTION: ABH 0x405a10
void ActorsUpdate(void)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (!a->parent) {
            a->age += g_unk7162420;
            switch (a->unk014) {
            case 0x10000:
                if (a->unk058 && a->state != 4)
                    AnimStep(a);
                break;
            }
            if (!(g_debugFlags & 8) || a->unk014 != 0x10000) {
                ActorFall(a);
                if (a->onUpdate)
                    a->onUpdate(a);
            }
        }
        a = ActorNext(a);
    }
    a = ActorFirst();
    while (a) {
        if (a->parent) {
            a->age += g_unk7162420;
            switch (a->unk014) {
            case 0x10000:
                if (a->unk058 && a->state != 4)
                    AnimStep(a);
                break;
            }
            if (!(g_debugFlags & 8) || a->unk014 != 0x10000) {
                if (a->onUpdate)
                    a->onUpdate(a);
                ActorFall(a);
            }
        }
        a = ActorNext(a);
    }
}

/* ActorsUpdate without moving anything on: poses the creatures again. */
// FUNCTION: ABH 0x405c10
void ActorsPose(void)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (!a->parent) {
            switch (a->unk014) {
            case 0x10000:
                if (a->unk058 && a->state != 4) {
                    BODY *body;

                    body = a->body;
                    BodyPose(body);
                }
                break;
            }
            if (!(g_debugFlags & 8) || a->unk014 != 0x10000) {
                if (a->onUpdate)
                    a->onUpdate(a);
            }
        }
        a = ActorNext(a);
    }
    a = ActorFirst();
    while (a) {
        if (a->parent) {
            switch (a->unk014) {
            case 0x10000:
                if (a->unk058 && a->state != 4) {
                    BODY *body;

                    body = a->body;
                    BodyPose(body);
                }
                break;
            }
            if (!(g_debugFlags & 8) || a->unk014 != 0x10000) {
                if (a->onUpdate)
                    a->onUpdate(a);
            }
        }
        a = ActorNext(a);
    }
}

/* Puts every creature and hierarchy back where it was spawned. */
// FUNCTION: ABH 0x405de0
void ActorsReset(void)
{
    ACTOR *a;
    BODY *body;

    a = ActorFirst();
    while (a) {
        switch (a->unk014) {
        case 0x10000:
            body = a->body;
            body->ai.state = 1;
            body->ai.defParams = &a->def->ai;
            body->ai.script = (unsigned int *)body->ai.defParams;
            body->ai.unkA4 = 1;
            if (a->onDraw == ActorDrawAnim)
                a->onDraw = ActorDrawCreature;
            a->state = 1;
            a->health = 1.0f;
            a->pos.x = a->def->pos.x;
            a->pos.y = a->def->pos.y;
            a->pos.z = a->def->pos.z;
            a->ang.x = a->def->ang.x;
            a->ang.y = a->def->ang.y;
            a->ang.z = a->def->ang.z;
            a->moving = 0;
            a->vel.x = 0;
            a->vel.y = 0;
            a->vel.z = 0;
            a->unk140 = 0;
            a->gravity = 0;
            a->unk148 = 0;
            a->unk194 = 0;
            break;
        case 0x40000:
            a->state = 1;
            a->health = 1.0f;
            a->pos.x = a->def->pos.x;
            a->pos.y = a->def->pos.y;
            a->pos.z = a->def->pos.z;
            a->ang.x = a->def->ang.x;
            a->ang.y = a->def->ang.y;
            a->ang.z = a->def->ang.z;
            a->onUpdate(a);
            a->onInit(a);
            break;
        }
        a = ActorNext(a);
    }
}

/* Picks a row of tbl (rows of four ints: cumulative percentage, then two
 * values) at random. */
// FUNCTION: ABH 0x4060c0
void PickWeighted(int *tbl, int *a, int *b)
{
    int r;

    r = rand() % 100;
    while (r > *tbl)
        tbl += 4;
    *a = tbl[1];
    *b = tbl[2];
}

/* ---- the animation player -------------------------------------------- */

/* Loops frames start..end, blending in from the current pose. */
// FUNCTION: ABH 0x406150
void AnimPlay(ACTOR *a, float start, float end)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    AnimReset(body);
    anim->start = start;
    anim->end = end;
    anim->done = AnimLoop;
    anim->speed = 1.0f;
    AnimBlendTo(body, anim, start, 0.15f);
}

/* AnimPlay that blends each time round the loop as well. */
// FUNCTION: ABH 0x406200
void AnimPlayBlended(ACTOR *a, float start, float end)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    AnimReset(body);
    anim->start = start;
    anim->end = end;
    anim->done = AnimLoopBlend;
    anim->speed = 1.0f;
    AnimBlendTo(body, anim, start, 0.15f);
}

/* Loops frames start..end, cutting straight to start. */
// FUNCTION: ABH 0x4062b0
void AnimSet(ACTOR *a, float start, float end)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    AnimReset(body);
    anim->start = start;
    anim->end = end;
    anim->done = AnimLoop;
    anim->speed = 1.0f;
    anim->frame = start;
    anim->blending = 0;
}

/* Plays frames start..end once and holds the last. */
// FUNCTION: ABH 0x406360
void AnimSetHold(ACTOR *a, float start, float end)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    AnimReset(body);
    anim->start = start;
    anim->end = end;
    anim->done = AnimHold;
    anim->speed = 1.0f;
    anim->frame = start;
    anim->blending = 0;
}

/* AnimPlay unless the animation is already inside start..end. */
// FUNCTION: ABH 0x406410
void AnimPlayKeep(ACTOR *a, float start, float end)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    if (anim->frame < start || anim->frame > end) {
        anim->start = start;
        anim->end = end;
        anim->done = AnimLoop;
        anim->speed = 1.0f;
        AnimBlendTo(body, anim, start, 0.15f);
    }
}

/* Blends into frames start..end and calls done on reaching the end. */
// FUNCTION: ABH 0x4064e0
void AnimPlayThen(ACTOR *a, float start, float end, ACTOR_CB done)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    AnimReset(body);
    anim->start = start;
    anim->end = end;
    anim->done = done;
    anim->speed = 1.0f;
    AnimBlendTo(body, anim, start, 0.15f);
}

// FUNCTION: ABH 0x406590
void AnimSetSpeed(ACTOR *a, float speed)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    anim->speed = speed;
}

/* Cuts to frames start..end, calling done at the end, and moves the actor
 * with the root bone. */
// FUNCTION: ABH 0x4065f0
void AnimSetThen(ACTOR *a, float start, float end, ACTOR_CB done)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    AnimReset(body);
    anim->start = start;
    anim->end = end;
    anim->done = done;
    anim->speed = 1.0f;
    anim->frame = start;
    anim->blending = 0;
    AnimRootMove(body);
}

/* Plays frames start..end (a flinch), then goes back to the animation it
 * interrupted. */
// FUNCTION: ABH 0x4066b0
void AnimInterrupt(ACTOR *a, float start, float end, ACTOR_CB done)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    if (!anim->saved) {
        anim->savedDone = anim->done;
        anim->savedEnd = anim->end;
        anim->savedFrame = anim->frame;
        anim->savedSpeed = anim->speed;
        anim->savedStart = anim->start;
        anim->savedEventFn = anim->eventFn;
    }
    AnimReset(body);
    anim->saved = 1;
    anim->start = start;
    anim->end = end;
    anim->done = done;
    anim->speed = 1.0f;
    anim->frame = start;
    anim->blending = 0;
}

/* Calls fn once, on passing frame. */
// FUNCTION: ABH 0x4067e0
void AnimEventOnce(ACTOR *a, float frame, ACTOR_CB fn)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    anim->eventFrame = frame;
    anim->eventFn = fn;
    anim->eventOnce = 1;
}

/* Calls fn every time round, on passing frame. */
// FUNCTION: ABH 0x406860
void AnimEvent(ACTOR *a, float frame, ACTOR_CB fn)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    anim->eventFrame = frame;
    anim->eventFn = fn;
    anim->eventOnce = 0;
}

/* Blends to frame and stays there. */
// FUNCTION: ABH 0x4068e0
void AnimFreeze(ACTOR *a, float frame)
{
    AI_ANIM *anim;
    BODY *body;

    body = a->body;
    anim = &body->ai.anim;
    AnimReset(body);
    anim->start = frame;
    anim->end = frame;
    anim->done = AnimNop;
    anim->speed = 0;
    AnimBlendTo(body, anim, frame, 0.15f);
}

/* Stops the animation on the current frame. */
// FUNCTION: ABH 0x406990
int AnimStop(ACTOR *a)
{
    AI_ANIM *anim;
    BODY *body;
    float frame;

    body = a->body;
    anim = &body->ai.anim;
    anim->frame = anim->frame - anim->speed;
    frame = anim->frame;
    AnimReset(body);
    anim->done = AnimNop;
    anim->speed = 0;
    anim->frame = frame;
    return 0;
}

/* AnimStop keeping the callbacks. */
// FUNCTION: ABH 0x406a40
int AnimPause(ACTOR *a)
{
    AI_ANIM *anim;
    BODY *body;
    float frame;

    body = a->body;
    anim = &body->ai.anim;
    anim->frame = anim->frame - anim->speed;
    frame = anim->frame;
    anim->done = AnimNop;
    anim->speed = 0;
    anim->frame = frame;
    return 0;
}

// FUNCTION: ABH 0x406ae0
void AnimReset(BODY *body)
{
    AI_ANIM *anim;

    anim = &body->ai.anim;
    body->ai.anim.unk28 = 0;
    body->ai.anim.frame = 0;
    body->ai.anim.eventFn = 0;
    body->ai.anim.blending = 0;
    body->ai.anim.saved = 0;
    body->ai.anim.slow = 0;
    anim->loops = 0;
}

// FUNCTION: ABH 0x406b90
void AnimSlowBoth(BODY *a, BODY *b)
{
    a->ai.anim.slow = 1;
    b->ai.anim.slow = 1;
}

/* Ticks until the event frame, 0 with no event. */
// FUNCTION: ABH 0x406bf0
float AnimTimeToEvent(BODY *body)
{
    AI_ANIM *anim;
    float t;

    anim = &body->ai.anim;
    if (!anim->eventFn)
        return 0.0f;
    t = anim->eventFrame - anim->frame;
    t = t / anim->rate;
    return t = t / g_unk7162420;
}

/* Advances the animation by a frame tick and poses the body; runs the
 * event and end callbacks and goes back to an interrupted animation. */
// FUNCTION: ABH 0x406c70
int AnimStep(ACTOR *a)
{
    AI_ANIM *anim;
    float prev;
    float step;
    int ended;
    BODY *body;
    ACTOR_CB fn;

    ended = 0;
    body = a->body;
    anim = &body->ai.anim;
    if (g_debugFlags & 8) {
        anim->frame = g_animFrame;
        BodyPose(body);
        return 0;
    }
    if (anim->blending) {
        BodyPose(body);
        return 0;
    }
    prev = anim->frame;
    step = anim->speed * anim->rate * g_unk7162420;
    if (anim->slow)
        step = g_unk7162420 * anim->speed * 0.5f;
    anim->frame += step;
    if (anim->frame >= anim->end) {
        anim->done(a);
        ended = 1;
    }
    if (step + anim->frame >= anim->end)
        anim->loops++;
    BodyPose(body);
    if (anim->eventFn && prev < anim->eventFrame && anim->frame >= anim->eventFrame) {
        fn = anim->eventFn;
        if (anim->eventOnce)
            anim->eventFn = 0;
        fn(a);
    }
    if (ended && anim->saved) {
        anim->saved = 0;
        AnimReset(body);
        anim->start = anim->savedStart;
        anim->end = anim->savedEnd;
        anim->done = anim->savedDone;
        anim->speed = anim->savedSpeed;
        anim->eventFn = anim->savedEventFn;
        AnimBlendTo(body, anim, anim->start, 0.15f);
    }
    return 0;
}

// FUNCTION: ABH 0x406ef0
int AnimNop(ACTOR *a)
{
    return 0;
}

/* Starts a blend from the current pose to frame. */
// FUNCTION: ABH 0x406f20
void AnimBlendTo(BODY *body, AI_ANIM *anim, float frame, float blendSpeed)
{
    int i;

    memcpy(anim->fromQuats, anim->quats, body->meshes[0]->bones * 16);
    anim->blendSpeed = blendSpeed;
    anim->blend = anim->blendSpeed;
    anim->blending = 1;
    anim->frame = frame;
    if (body->animFlags == 1) {
        for (i = 0; i < body->meshes[0]->bones; i++) {
            anim->fromPos[i].x = anim->bonePos[i].x;
            anim->fromPos[i].y = anim->bonePos[i].y;
            anim->fromPos[i].z = anim->bonePos[i].z;
        }
        BodyAnimPoseRaw(body, anim->toQuats, anim->toPos, anim->frame);
    } else {
        anim->fromPos->x = anim->pos.x;
        anim->fromPos->y = anim->pos.y;
        anim->fromPos->z = anim->pos.z;
        BodyAnimPose(body, anim->toQuats, (float *)anim->toPos, anim->frame);
    }
    if (anim->rootHeight)
        anim->toPos->y *= ((BONE *)body->boneData)->pos.y;
    ActorRootDelta(body->actor, (float *)anim->fromQuats, (float *)anim->toQuats,
                   anim->fromPos, anim->toPos);
}

/* Poses the body and moves the actor by how far the root bone went. */
// FUNCTION: ABH 0x407160
void AnimRootMove(BODY *body)
{
    VEC3 old;
    VEC3 cur;

    old.x = (double)body->skel->pos.x;
    old.z = (double)body->skel->pos.z;
    body->ai.anim.blending = 0;
    BodyAnimate(body);
    BodyPose(body);
    cur.x = (double)body->skel->pos.x;
    cur.z = (double)body->skel->pos.z;
    body->actor->pos.x -= cur.x - old.x;
    body->actor->pos.z -= cur.z - old.z;
}

/* End callback: hold the last frame. */
// FUNCTION: ABH 0x407260
int AnimHold(ACTOR *a)
{
    AI_ANIM *anim;
    BODY *body;
    float frame;

    body = a->body;
    anim = &body->ai.anim;
    frame = anim->end;
    anim->frame = frame;
    return 0;
}

/* End callback: go round again. */
// FUNCTION: ABH 0x4072d0
int AnimLoop(ACTOR *a)
{
    AI_ANIM *anim;
    BODY *body;
    float frame;

    body = a->body;
    anim = &body->ai.anim;
    frame = anim->frame - (anim->end - anim->start);
    anim->frame = frame;
    return 0;
}

/* End callback: go round again, blending. */
// FUNCTION: ABH 0x407350
int AnimLoopBlend(ACTOR *a)
{
    AI_ANIM *anim;
    BODY *body;
    float frame;

    body = a->body;
    anim = &body->ai.anim;
    frame = anim->frame - (anim->end - anim->start);
    AnimBlendTo(body, anim, frame, 0.15f);
    return 0;
}

/* Takes the root bone's turn about y out of the animation and puts it on
 * the actor instead, along with the root's position (the power loader). */
// FUNCTION: ABH 0x4073e0
int BodyRootYaw(BODY *body)
{
    SKEL *skel;
    float *root;
    VEC3 v1;
    VEC3 v2;
    float c;
    float angle;
    float q[4];
    float r[4];
    AI_ANIM *anim;
    float m3[16];
    float m1[16];
    float m2[16];

    anim = &body->ai.anim;
    skel = body->skel;
    MatFromEulerDeg(m1, &((BONE *)body->boneData)->ang);
    MatFromEulerDeg(m2, &((BONE *)body->boneData)->ang2);
    MatMul(m2, m1, m3);
    MatMul(body->rootMatrix, m3, m3);
    root = body->rootMatrix;
    v1.x = skel->bones[0][8];
    v1.y = 0;
    v1.z = skel->bones[0][10];
    VecNormalize((float *)&v1);
    v2.x = m3[8];
    v2.y = m3[9];
    v2.z = m3[10];
    VecNormalize((float *)&v2);
    if ((c = VecDot((float *)&v1, (float *)&v2)) >= 1.0f)
        angle = 0;
    else if (c <= -1.0f)
        angle = 3.1415927f;
    else
        angle = acos(c);
    FloatFixNaN(&angle);
    q[3] = cos(angle * 0.5f);
    q[0] = 0;
    q[1] = sin(angle * 0.5f);
    q[2] = 0;
    body->actor->pos.x = (double)body->skel->pos.x;
    body->actor->pos.z = (double)body->skel->pos.z;
    anim->pos.x = 0;
    anim->pos.z = 0;
    QuatMul(q, anim->quats[0], r);
    memcpy(anim->quats, r, 16);
    body->actor->ang.y -= angle;
    while (body->actor->ang.y < -3.1415927f)
        body->actor->ang.y += 6.2831855f;
    return 0;
}

/* Moves the actor back by the root motion between two poses, so that a
 * blend does not make it jump. */
// FUNCTION: ABH 0x4076d0
void ActorRootDelta(ACTOR *a, float *q1, float *q2, VEC3 *from, VEC3 *to)
{
    VEC3 d1;
    VEC3 d2;
    VEC3 d;
    float m1[16];
    float m2[16];
    float angle;
    float q[4];
    float c;
    VEC3 e;

    MatFromQuat(m1, q1);
    MatFromQuat(m2, q2);
    d1.x = m1[8];
    d1.y = m1[9];
    d1.z = m1[10];
    d2.x = m2[8];
    d2.y = m2[9];
    d2.z = m2[10];
    if ((c = VecDot((float *)&d2, (float *)&d1)) >= 1.0f)
        angle = 0;
    else if (c <= -1.0f)
        angle = 3.1415927f;
    else
        angle = acos(c);
    q[3] = cos(angle * 0.5f);
    q[0] = 0;
    q[1] = sin(angle * 0.5f);
    q[2] = 0;
    d.x = to->x - from->x;
    d.y = to->y - from->y;
    d.z = to->z - from->z;
    from->x += d.x;
    from->z += d.z;
    e.x = 0;
    e.y = a->ang.y;
    e.z = 0;
    MatrixFromEuler(m2, &e);
    MatTransform(&d, m2, &d);
    a->pos.x -= d.x;
    a->pos.z -= d.z;
}
