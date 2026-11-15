/*
 * playerctl.c - helpers shared by the creatures and the per-frame player
 * code. For actors: falling and bouncing, stepping towards a point, turning
 * to face the way they move, and picking a point near the camera to attack
 * from. For players: which one a creature goes after, the hit a creature
 * deals (health, the screen splat, the camera shake), death, the per-frame
 * gun input, and the score for each kind of kill.
 *
 * The original file name is not known; this one sorts where the object
 * sits among the creature objects, which are linked alphabetically.
 *
 * Original object boundaries: functions 0x416C70..0x4192EF, constants
 * 0x5115C8..0x5115DB (-160, 0.01, 0.7, 1.5, 400; the rest are shared).
 * Data: g_nextPrey at 0xA05700.
 */
#include "abh.h"
#include <math.h>

/* g_players index PlayerNextAlive tried last. */
// GLOBAL: ABH 0xa05700
int g_nextPrey;

/* Moves a falling actor along vel. While it is moving it bounces off the
 * level: the velocity is reflected about the hit normal and halved, and
 * it stops once slower than 0.01. Below -160 it is removed. Otherwise it
 * also spins (unk158 by unk164) and vel picks up the acceleration at
 * unk140. */
// FUNCTION: ABH 0x416c70
void ActorFall(ACTOR *a)
{
    VEC3 d;
    VEC3 np;
    int stop;
    VEC3 hitPos;
    VEC3 normal;
    float speed;
    float dot;
    VEC3 r;

    d.x = a->vel.x;
    d.y = a->vel.y;
    d.z = a->vel.z;
    np.x = d.x + a->pos.x;
    np.y = d.y + a->pos.y;
    np.z = d.z + a->pos.z;
    if (a->moving) {
        if (ChunkRay(&a->pos, &d, &hitPos, &normal)) {
            a->unk194++;
            speed = VecNormalize(&a->vel.x);
            r.x = a->vel.x - (dot = 2.0f * VecDot(&normal.x, &a->vel.x)) * normal.x;
            r.y = a->vel.y - dot * normal.y;
            r.z = a->vel.z - dot * normal.z;
            VecNormalize(&r.x);
            if (speed <= 0.01f) {
                a->vel.x = 0.0f;
                a->vel.y = 0.0f;
                a->vel.z = 0.0f;
                a->moving = 0;
            } else {
                a->vel.x = 0.5f * speed * r.x;
                a->vel.y = 0.5f * speed * r.y;
                a->vel.z = 0.5f * speed * r.z;
            }
        } else {
            a->pos.x = np.x;
            a->pos.y = np.y;
            a->pos.z = np.z;
            a->ang.x += a->unk158;
            a->ang.y += a->unk15C;
            a->ang.z += a->unk160;
            a->unk1AC = 0;
            a->unk1A0 = VecLength(&d.x);
            a->unk1A4 = 0;
            a->unk1A8 = 0;
            a->vel.x += a->unk140;
            a->vel.y += a->gravity;
            a->vel.z += a->unk148;
            a->unk158 += a->unk164;
            a->unk15C += a->unk168;
            a->unk160 += a->unk16C;
        }
        if (a->pos.y < -160.0f)
            ActorRemove(a);
    } else {
        stop = 0;
        if (a->unk1AC > 90)
            stop = 0;
        if (!stop) {
            a->pos.x = np.x;
            a->pos.y = np.y;
            a->pos.z = np.z;
            a->unk1AC = 0;
            a->unk1A0 = VecLength(&d.x);
            a->unk1A4 = 0;
            a->unk1A8 = 0;
        } else {
            a->unk1AC += g_unk7162420;
            a->unk1A0 = 0.0f;
            a->unk1A4 = 1;
            a->unk1A8 = stop;
        }
    }
}

/* 1 if a is within dist of p. */
// FUNCTION: ABH 0x417120
int ActorInRange(ACTOR *a, VEC3 *p, float dist)
{
    float d;

    if ((d = VecDist(&a->pos, p)) < dist)
        return 1;
    return 0;
}

/* Moves a step towards p. */
// FUNCTION: ABH 0x417190
float ActorMoveTo(ACTOR *a, VEC3 *p, float step)
{
    VEC3 d;

    d.x = p->x - a->pos.x;
    d.y = p->y - a->pos.y;
    d.z = p->z - a->pos.z;
    VecSetLength(&d.x, step);
    a->pos.x += d.x;
    a->pos.y += d.y;
    a->pos.z += d.z;
    return 0.0f;
}

/* Moves a step towards target unless another actor is in the way: 1.0 if
 * it moved, else 0.0 and unk12C counts the blocked frames. */
// FUNCTION: ABH 0x417260
float ActorWalkTo(ACTOR *a, VEC3 *target, float step)
{
    VEC3 d;
    VEC3 np;

    d.x = target->x - a->pos.x;
    d.y = target->y - a->pos.y;
    d.z = target->z - a->pos.z;
    VecSetLength(&d.x, step);
    np.x = d.x + a->pos.x;
    np.y = d.y + a->pos.y;
    np.z = d.z + a->pos.z;
    if (ActorNearest(a, &np)) {
        a->unk12C = 0;
        a->pos.x = np.x;
        a->pos.y = np.y;
        a->pos.z = np.z;
        return 1.0f;
    }
    a->unk12C++;
    return 0.0f;
}

/* Turns a to face the way it moves (in x/z). Nothing calls it. */
// FUNCTION: ABH 0x417390
void ActorFaceVel(ACTOR *a)
{
    float ang;
    VEC3 *v;

    v = &a->vel;
    if (v->x == 0.0f && v->z == 0.0f)
        return;
    ang = atan2(v->x, v->z);
    a->ang.y = ang;
}

/* Turns a by up to step towards the way it moves. Nothing calls it. */
// FUNCTION: ABH 0x417440
void ActorTurnToVel(ACTOR *a, float step)
{
    float ang;
    float diff;
    VEC3 *v;

    v = &a->vel;
    if (v->x == 0.0f && v->z == 0.0f)
        return;
    ang = atan2(v->x, v->z);
    diff = ang - a->ang.y;
    while (diff > 3.1415927f)
        diff -= 6.2831855f;
    while (diff < -3.1415927f)
        diff += 6.2831855f;
    if (diff < 0.0f) {
        if (-step < diff)
            a->ang.y = ang;
        else
            a->ang.y -= step;
    } else {
        if (diff < step)
            a->ang.y = ang;
        else
            a->ang.y += step;
    }
}

/* The point dist from the camera towards a, at a's height; if a is off
 * screen or not in front of the camera, dist straight ahead of it. */
// FUNCTION: ABH 0x4175c0
void AttackPointLevel(ACTOR *a, VEC3 *out, float dist)
{
    VEC3 cam;
    VEC3 d;
    VEC3 fwd;
    float dot;

    CamGetPos(&cam);
    d.x = -cam.x + a->pos.x;
    d.y = -cam.y + a->pos.y;
    d.z = -cam.z + a->pos.z;
    VecNormalize(&d.x);
    CamGetDir(&fwd);
    dot = VecDot(&d.x, &fwd.x);
    out->x = -cam.x + a->pos.x;
    out->y = -cam.y + a->pos.y;
    out->z = -cam.z + a->pos.z;
    if (!a->unk04C || dot < 0.7f) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = dist;
        MatTransform(out, g_unk716367C, out);
        out->y = a->pos.y;
    } else {
        VecSetLength(&out->x, dist);
        out->x += cam.x;
        out->y = a->pos.y;
        out->z += cam.z;
    }
}

/* The point dist from the camera towards a; dist straight ahead of the
 * camera if a is off screen. */
// FUNCTION: ABH 0x417760
void AttackPoint(ACTOR *a, VEC3 *out, float dist)
{
    VEC3 cam;

    CamGetPos(&cam);
    out->x = -cam.x + a->pos.x;
    out->y = -cam.y + a->pos.y;
    out->z = -cam.z + a->pos.z;
    if (!a->unk04C) {
        out->x = 0.0f;
        out->y = 0.0f;
        out->z = dist;
        MatTransform(out, g_unk716367C, out);
    } else {
        VecSetLength(&out->x, dist);
        out->x += cam.x;
        out->y += cam.y;
        out->z += cam.z;
    }
}

// FUNCTION: ABH 0x417880
void PlayerSkipMessage(PLAYER *p)
{
    MessageSkip((int)p);
}

/* Moves a on to the next player who is playing and not held by a
 * creature: 1 if there is one. Nothing calls it. */
// FUNCTION: ABH 0x4178d0
int ActorNextPrey(ACTOR *a)
{
    PLAYER *cur;
    PLAYER *p;
    int n;
    int i;

    cur = a->prey;
    i = 0;
    n = cur->id;
    while (i < g_numPlayers) {
        p = &g_players[n];
        if (p->state == PLAYER_PLAYING && !PlayerHeld(p)) {
            a->prey = p;
            return 1;
        }
        n++;
        n %= g_numPlayers;
        i++;
    }
    return 0;
}

/* Picks a new player for a once its one has stopped playing: 1 if it
 * changed. */
// FUNCTION: ABH 0x4179b0
int ActorCheckPrey(ACTOR *a)
{
    PLAYER *p;

    p = a->prey;
    if (!p || p->state != PLAYER_PLAYING) {
        a->prey = PlayerNextAlive(a);
        return 1;
    }
    return 0;
}

/* Adds to p's health, up to full. */
// FUNCTION: ABH 0x417a30
int PlayerHeal(PLAYER *p, float amount)
{
    p->health += amount;
    if (p->health > 1.0f)
        p->health = 1.0f;
    return 0;
}

/* a strikes its player if the camera is within range (in x/z) and a is
 * on screen; except at range 1000, not again until setting 22 seconds
 * after the last hit. kind (1..10) picks the splat drawn over the screen
 * and the camera shake; the damage is the shake, scaled by the boss
 * settings while that boss lives and by setting 28, and the health cannot
 * drop below what the grace period (setting 20, or the boss's 21) still
 * allows. 1 if the player was hit. */
// FUNCTION: ABH 0x417aa0
int ActorHitPlayer(ACTOR *a, float range, int kind)
{
    PLAYER *p;
    float shake;
    float dist;
    VEC3 cam;
    int secs;
    int bossSecs;
    int frames;
    float min;

    p = a->prey;
    if (p->state & (PLAYER_IDLE | PLAYER_GAMEOVER)) {
        a->prey = PlayerNextAlive(a);
        return 0;
    }
    CamGetPos(&cam);
    if ((dist = VecDistXZ(&cam, &a->pos)) > range)
        return 0;
    if (!a->unk04C)
        return 0;
    if (range != 1000.0f && p->stats[0] - p->unk1B4 < SettingGet(22) * 60)
        return 0;
    p->unk1B4 = p->stats[0];
    SoundPlay3D(a->prey->id + 9, a->prey->id + 9, 0, 1.0f, 1.0f, g_listenerPos);
    if (p->state == PLAYER_PLAYING) {
        switch (kind) {
        case 1:
            shake = 0.26f;
            p->unk1A4 = 9;
            p->unk1AC = 2.3f;
            p->unk1B0 = 2.0f;
            p->unk1A8 = 0xFF;
            break;
        case 2:
            shake = 0.26f;
            p->unk1A4 = 9;
            p->unk1AC = -2.3f;
            p->unk1B0 = 2.0f;
            p->unk1A8 = 0xFF;
            break;
        case 3:
            shake = 0.34f;
            p->unk1A4 = 8;
            p->unk1AC = 0.02f;
            p->unk1B0 = 1.5f;
            p->unk1A8 = 0xFF;
            break;
        case 4:
            shake = 0.17f;
            p->unk1A4 = 11;
            p->unk1AC = 0.0f;
            p->unk1B0 = 2.0f;
            p->unk1A8 = 0xFF;
            break;
        case 5:
            shake = 0.34f;
            break;
        case 6:
            shake = 0.24f;
            p->unk1A4 = 11;
            p->unk1AC = 0.0f;
            p->unk1B0 = 2.0f;
            p->unk1A8 = 0xFF;
            break;
        case 7:
            shake = 0.29f;
            p->unk1A4 = 0x35;
            p->unk1AC = -0.69813174f;
            p->unk1B0 = 1.0f;
            p->unk1A8 = 0xFF;
            break;
        case 8:
            shake = 0.29f;
            p->unk1A4 = 0x33;
            p->unk1AC = 0.0f;
            p->unk1B0 = 2.0f;
            p->unk1A8 = 0xFF;
            break;
        case 9:
            shake = 0.29f;
            p->unk1A4 = 0x34;
            p->unk1AC = 0.0f;
            p->unk1B0 = 2.0f;
            p->unk1A8 = 0xFF;
            break;
        case 10:
            shake = 0.29f;
            p->unk1A4 = 0x35;
            p->unk1AC = 0.0f;
            p->unk1B0 = 1.0f;
            p->unk1A8 = 0xFF;
            break;
        }
        p->unk1B0 *= 1.5f;
        CamShake(shake * 2.0f);
        bossSecs = 0;
        switch (g_gameMode) {
        case 1:
            if (ActorTypeAlive(0x40004)) {
                shake *= SettingGetF(31);
                bossSecs = SettingGet(21);
            }
            break;
        case 2:
            if (ActorTypeAlive(0x10003)) {
                shake *= SettingGetF(41);
                bossSecs = SettingGet(21);
            }
            break;
        case 4:
            if (ActorTypeAlive(0x1000C)) {
                shake *= SettingGetF(44);
                bossSecs = SettingGet(21);
            }
            break;
        case 8:
            if (ActorTypeAlive(0x10007)) {
                shake *= SettingGetF(47);
                bossSecs = SettingGet(21);
            }
            break;
        }
        shake *= SettingGetF(28);
        if (!(g_debugFlags & 0x20) && !p->demo)
            p->health -= shake;
        secs = SettingGet(20);
        if (bossSecs)
            secs = bossSecs;
        if (secs) {
            frames = secs * 60;
            if (p->stats[0] < frames) {
                min = (float)p->stats[0] / frames;
                min = 1.0f - min;
                if (p->health < min)
                    p->health = min;
            }
        }
        if (p->health <= 0.0f)
            PlayerDie(p);
        return 1;
    }
    return 0;
}

/* The next player (round from the last one picked) who is playing; the
 * last one tried if nobody is. */
// FUNCTION: ABH 0x4181c0
PLAYER *PlayerNextAlive(ACTOR *a)
{
    int i;

    i = 0;
    g_nextPrey++;
    g_nextPrey %= g_numPlayers;
    while (i < g_numPlayers) {
        if (g_players[g_nextPrey].state == PLAYER_PLAYING)
            return &g_players[g_nextPrey];
        g_nextPrey++;
        g_nextPrey %= g_numPlayers;
        i++;
    }
    return &g_players[g_nextPrey];
}

/* 1 if a creature going after p is in one of its 0x300 states (holding
 * the player). */
// FUNCTION: ABH 0x4182b0
int PlayerHeld(PLAYER *p)
{
    ACTOR *a;
    BODY *body;

    a = ActorFirst();
    while (a) {
        if ((a->type & 0xFF0000) == 0x10000) {
            body = a->body;
            if (a->prey == p && (body->ai.state & 0xF00) == 0x300)
                return 1;
        }
        a = ActorNext(a);
    }
    return 0;
}

/* Out of health: the player goes to the continue countdown, its gun
 * sounds stop and the death sound plays. */
// FUNCTION: ABH 0x418370
void PlayerDie(PLAYER *p)
{
    p->health = 0.0f;
    p->state = PLAYER_CONTINUE;
    p->timer = 599;
    p->guns[0].unk04 = 0;
    SoundStop(p->id + 1);
    SoundStop(p->id + 5);
    SoundStop(p->id + 3);
    AudPlayerFinish(p->id);
    SoundPlay3D(Unk4977F0(3) + 196, -1, 0, 1.0f, 1.0f, g_listenerPos);
}

/* Debug: buttons 1/2 step the queen animation picker, 4/8 by ten.
 * Nothing calls it. */
// FUNCTION: ABH 0x418480
void QueenAnimKeys(INPUT_STATE *in)
{
    if (in->pressed[0] & 1)
        g_unk7163450++;
    if (in->pressed[0] & 2)
        g_unk7163450--;
    if (in->pressed[0] & 4)
        g_unk7163450 -= 10;
    if (in->pressed[0] & 8)
        g_unk7163450 += 10;
}

/* The player's gun input for the frame: on the select screen the trigger
 * picks; in play the cursor follows the gun, the shot ray is traced, and
 * the trigger (bit 0x10) fires the rifle (single shots, or bursts when
 * counted), bit 0x40 the flame unit and bit 0x20 the special weapon; in
 * the continue countdown the buttons continue. */
// FUNCTION: ABH 0x418550
int PlayerInput(PLAYER *p)
{
    INPUT_STATE *in;
    int ret;
    GUN *g;
    VEC3 d;

    ret = 1;
    in = p->control;
    switch (g_gameFlags) {
    case 0x40:
        /* A plain break here is folded into the default; the original
         * left this case its own jump, and the unreachable assignment
         * after it accounts for the registers the compiler skipped. */
        goto done;
        ret = p->state;
    case 0x4000:
        if (p->state == PLAYER_PLAYING)
            SelectCheck(p);
        break;
    case 1:
    case 0x8000:
    case 0x20000:
        if (p->state == PLAYER_PLAYING) {
            if (g_gameFlags != 0x8000 && (in->pressed[0] & 0x10))
                PlayerSkipMessage(p);
            p->cursor.x = 400.0f * in->aimX + 400.0f;
            p->cursor.y = 300.0f * in->aimY + 300.0f;
            GunAim(p);
            p->shot.actor = NULL;
            p->shot.dist = 9999.0f;
            p->guns[0].unk04 = 0;
            p->shot.kind = 0;
            if (!g_unk7163820) {
                g = &p->guns[0];
                if (g->unk14) {
                    g->unk14 = 0;
                    SoundPlay3D(6, p->id + 1, 0, 1.0f, 1.0f, g_listenerPos);
                }
                g = &p->guns[1];
                if (g->unk14) {
                    g->unk14 = 0;
                    SoundPlay3D(18, p->id + 3, 0, 1.0f, 1.0f, g_listenerPos);
                }
                return ret;
            }
            d.x = p->aimEnd.x - p->gunPos.x;
            d.y = p->aimEnd.y - p->gunPos.y;
            d.z = p->aimEnd.z - p->gunPos.z;
            CollTrace(p, &p->shot, &p->gunPos, &d);

            g = &p->guns[0];
            switch (g->type) {
            case 1:
                if (in->pressed[0] & 0x10) {
                    SoundPlay3D(5, p->id + 1, 1, 1.0f, 1.0f, g_listenerPos);
                    if (!p->demo && SettingGet(34))
                        LampOn(g->unk24);
                    GunShoot(p);
                    g->unk14 = 1;
                } else if (in->held[0] & 0x10) {
                    if (g->unk08 >= g->unk0C) {
                        if (g->unk14) {
                            if (g->unk14 < g->unk10) {
                                if (!p->demo && SettingGet(34))
                                    LampOn(g->unk24);
                                g->unk14++;
                                GunShoot(p);
                            } else {
                                g->unk14 = 0;
                                SoundPlay3D(6, p->id + 1, 0, 1.0f, 1.0f, g_listenerPos);
                            }
                        }
                    } else {
                        g->unk08 += g_unk7162420;
                    }
                } else if (in->released[0] & 0x10) {
                    if (g->unk14) {
                        g->unk14 = 0;
                        SoundPlay3D(6, p->id + 1, 0, 1.0f, 1.0f, g_listenerPos);
                    }
                }
                break;
            case 0:
                if (in->pressed[0] & 0x10) {
                    SoundPlay3D(19, p->id + 1, 0, 1.0f, 1.0f, g_listenerPos);
                    GunShoot(p);
                    if (!p->demo && SettingGet(34))
                        LampOn(g->unk24);
                }
                break;
            }

            g = &p->guns[1];
            switch (g->type) {
            case 4:
                if (g->ammo > 0.0f) {
                    if (in->pressed[0] & 0x40) {
                        SoundPlay3D(17, p->id + 3, 1, 1.0f, 1.0f, g_listenerPos);
                        LampOn(g->unk24);
                        g->unk14++;
                    }
                    if (in->held[0] & 0x40) {
                        LampOn(g->unk24);
                        FlameFire(p);
                        g->ammo -= 0.3f;
                        g->unk14++;
                        p->stats[7]++;
                        if (g->ammo <= 0.0f)
                            SoundPlay3D(18, p->id + 3, 0, 1.0f, 1.0f, g_listenerPos);
                    }
                    if (in->released[0] & 0x40) {
                        g->unk14 = 0;
                        SoundPlay3D(18, p->id + 3, 0, 1.0f, 1.0f, g_listenerPos);
                    }
                } else if (in->pressed[0] & 0x40) {
                    SoundPlay3D(11, p->id + 3, 0, 1.0f, 1.0f, g_listenerPos);
                    g->unk14++;
                }
                break;
            }

            g = &p->guns[2];
            switch (g->type) {
            case 2:
                if (in->pressed[0] & 0x20) {
                    if (GrenadeFire(p))
                        SoundPlay3D(15, p->id + 5, 0, 1.0f, 1.0f, g_listenerPos);
                    else
                        SoundPlay3D(11, p->id + 5, 0, 1.0f, 1.0f, g_listenerPos);
                }
                break;
            case 6:
                if (in->pressed[0] & 0x20) {
                    if (RocketFire(p))
                        SoundPlay3D(16, p->id + 5, 0, 1.0f, 1.0f, g_listenerPos);
                    else
                        SoundPlay3D(11, p->id + 5, 0, 1.0f, 1.0f, g_listenerPos);
                }
                break;
            }
        } else if (p->state == PLAYER_CONTINUE && (in->pressed[0] & 0x60)) {
            PlayerRoundTimer(p);
        }
        break;
    }
done:
    return ret;
}

/* One more kill for the high scores and the HUD counter, which flashes. */
// FUNCTION: ABH 0x418fb0
void PlayerAddKill(PLAYER *p)
{
    p->kills++;
    p->unk050++;
    p->unk0A4 = 63;
}

/* Scores what p just did (PLAYER.tally index): kills of the creatures,
 * damage done to the bosses and props, pickups. */
// FUNCTION: ABH 0x419020
void PlayerScore(PLAYER *p, int what)
{
    if (!p)
        return;
    p->tally[what]++;
    switch (what) {
    case 0:
        PlayerAddKill(p);
        p->score += 1350;
        break;
    case 1:
        PlayerAddKill(p);
        p->score += 350;
        break;
    case 2:
        PlayerAddKill(p);
        p->score += 930;
        break;
    case 3:
        break;
    case 4:
        p->score += 10;
        p->damage += 1350;
        break;
    case 5:
        p->score += 40;
        p->damage += 3790;
        break;
    case 6:
        p->score += 90;
        p->damage += 28760;
        break;
    case 7:
        PlayerAddKill(p);
        p->score += 930;
        break;
    case 8:
        PlayerAddKill(p);
        p->score += 930;
        break;
    case 9:
        PlayerAddKill(p);
        p->score += 930;
        break;
    case 17:
        PlayerAddKill(p);
        p->score += 930;
        break;
    case 18:
        p->score += 110;
        break;
    case 19:
        break;
    default:
        p->score += 10;
        break;
    }
}
