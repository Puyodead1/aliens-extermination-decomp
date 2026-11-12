/*
 * ballistic.c - projectile math: a damped spring step, launch velocities
 * for a ballistic arc (by flight time, by launch angle, by angle relative
 * to the line of sight, by speed) and the intercept time against a moving
 * target.
 *
 * Original object boundaries: functions 0x4636E0..0x4641A5, no data of its
 * own, .rdata string 0x5130B8.
 */
#include "abh.h"
#include <math.h>

// FUNCTION: ABH 0x4636e0
void PhysSpring(float *pos, float *vel, float *acc, float k, float dt)
{
    float damp;
    float spring;
    float total;

    spring = -*pos * k;
    damp = -*vel * 0.5f;
    total = spring + damp;
    *acc = total;
    *vel = *vel + *acc;
    *pos = *pos + *vel;
}

/* Launch velocity reaching 'to' after a flight with horizontal speed
 * 'speed' under 'gravity'. */
// FUNCTION: ABH 0x463780
int BallisticBySpeed(float *from, float *to, float speed, float gravity, float *out)
{
    float d[3];
    float dist;
    float t;
    float vy;

    d[0] = to[0] - from[0];
    d[1] = to[1] - from[1];
    d[2] = to[2] - from[2];
    dist = sqrt(d[0] * d[0] + d[2] * d[2]);
    t = dist / speed;
    vy = (to[1] - from[1]) - gravity * 0.5 * t * t;
    vy = vy / t;
    out[0] = d[0] / t;
    out[1] = vy;
    out[2] = d[2] / t;
    return 1;
}

/* Launch velocity reaching 'to' when fired at elevation 'angle'. */
// FUNCTION: ABH 0x463890
int BallisticByAngle(float *from, float *to, float angle, float gravity, float *out)
{
    float d[3];
    float x;
    float c;
    float s;
    float dist;
    float dy;
    float v;

    c = FastCos(angle);
    s = FastSin(angle);
    d[0] = to[0] - from[0];
    d[1] = to[1] - from[1];
    d[2] = to[2] - from[2];
    dist = sqrt(d[0] * d[0] + d[2] * d[2]);
    dy = d[1];
    x = (dy - dist * s / c) * 2;
    x = x / gravity;
    x = sqrt(x);
    v = dist / (c * x);
    d[1] = 0;
    VecNormalize(d);
    out[0] = d[0] * v * c;
    out[1] = v * s;
    out[2] = d[2] * v * c;
    return 1;
}

/* As BallisticByAngle, with 'angle' added to the elevation of the target. */
// FUNCTION: ABH 0x4639f0
int BallisticByRelAngle(float *from, float *to, float angle, float gravity, float *out)
{
    float tn;
    float dist;
    float dy;
    float d[3];
    float x;
    float a;

    d[0] = to[0] - from[0];
    d[1] = to[1] - from[1];
    d[2] = to[2] - from[2];
    dist = sqrt(d[0] * d[0] + d[2] * d[2]);
    dy = d[1];
    a = atan2(dy, dist);
    angle = angle + a;
    tn = tan(angle);
    x = (dist * tn - dy) * 2;
    if (x == 0.0f)
        return 0;
    x = (tn * tn + 1.0f) * gravity / x;
    if (x < 0.0f)
        return 0;
    x = dist * sqrt(x);
    d[1] = 0;
    VecNormalize(d);
    out[0] = d[0] * x * cos(angle);
    out[1] = x * sin(angle);
    out[2] = d[2] * x * cos(angle);
    return 1;
}

/* Launch velocity at elevation 'angle' from 'to' towards 'from'; returns
 * the flight time. */
// FUNCTION: ABH 0x463c00
float BallisticTime(float *from, float *to, float *dir, float angle, float *out)
{
    float v;
    float x;
    float c;
    float s;
    float len;

    dir[0] = from[0] - to[0];
    dir[1] = from[1] - to[1];
    dir[2] = from[2] - to[2];
    len = sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    dir[0] = dir[0] / len;
    dir[1] = dir[1] / len;
    dir[2] = dir[2] / len;
    c = FastCos(angle);
    s = FastSin(angle);
    x = 0.005f * len / (2.0f * s * c);
    v = sqrt(x);
    out[0] = v * dir[0] * c;
    out[1] = v * s;
    out[2] = v * dir[2] * c;
    return len / v * c;
}

/* As BallisticTime, with a height correction along 'up'. */
// FUNCTION: ABH 0x463da0
float BallisticTimeUp(float *from, float *to, float *up, float scale, float angle,
                      float *out, float *dir)
{
    float v;
    float x;
    float c;
    float s;
    float len;
    float h;
    float p[3];
    float q[3];

    dir[0] = to[0] - from[0];
    dir[1] = to[1] - from[1];
    dir[2] = to[2] - from[2];
    len = sqrt(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    dir[0] = dir[0] / len;
    dir[1] = dir[1] / len;
    dir[2] = dir[2] / len;
    p[0] = up[0];
    p[1] = up[1];
    p[2] = up[2];
    VecNormalize(p);
    q[0] = p[0] + dir[0];
    q[1] = p[1] + dir[1];
    q[2] = p[2] + dir[2];
    h = VecLength(q);
    h = h * scale;
    s = FastSin(angle);
    c = FastCos(angle);
    x = len * 0.005f / ((s * c - h * s) * 2);
    v = FSqrt(x);
    out[0] = v * dir[0] * c;
    out[1] = v * s;
    out[2] = v * dir[2] * c;
    return len / v * c;
}

/* Times at which a shot of 'speed' from 'from' meets a target at 'to'
 * moving with 'vel'. Returns the number of solutions in t1/t2 (t1 <= t2). */
// FUNCTION: ABH 0x463fa0
int InterceptTime(float *from, float *to, float *vel, float *t1, float *t2, float speed)
{
    float d[3];
    float w[3];
    float wlen;
    float disc;
    float tmp;
    float dw;
    float ww;
    float dd;
    float ss;
    float a;
    float b;
    float c;

    d[0] = to[0] - from[0];
    d[1] = to[1] - from[1];
    d[2] = to[2] - from[2];
    w[0] = vel[0];
    w[1] = vel[1];
    w[2] = vel[2];
    wlen = VecLength(w);
    dd = VecDot(d, d);
    ww = VecDot(w, w);
    dw = VecDot(d, w);
    ss = speed * speed;
    a = ww - ss;
    b = 2.0f * dw;
    c = dd;
    if (a == 0.0f) {
        if (b == 0.0f) {
            *t1 = c;
            return 1;
        }
        *t1 = c / b;
        return 1;
    }
    disc = b * b - 4.0f * a * c;
    if (disc < 0.0f)
        return 0;
    if (disc == 0.0f) {
        *t1 = -dw / ((ww - ss) * 2);
        return 1;
    }
    disc = FSqrt(disc);
    *t1 = (-b + disc) / (2.0f * a);
    *t2 = (-b - disc) / (2.0f * a);
    if (*t1 > *t2) {
        tmp = *t1;
        *t1 = *t2;
        *t2 = tmp;
    }
    if (*t1 == 0.0f)
        DebugPrintf("Intercept vector t1 == 0.0f");
    return 2;
}
