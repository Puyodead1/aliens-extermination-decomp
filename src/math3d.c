/*
 * math3d.c - vector, matrix and quaternion helpers: lengths, products,
 * point transforms, rotation matrices, matrix inversion, Euler angle and
 * quaternion conversions, polynomial sine/cosine/tangent approximations,
 * and loading matrices into OpenGL.
 *
 * Original object boundaries: functions 0x44AE00..0x45037F (the start is
 * assumed: main and its helpers end just before it), .data 0x9B2C5C..0x9B2C6B
 * (then 4 bytes of padding up to model.c), bss 0x6910CA0 (g_glMatrix).
 */
#include "abh.h"
#include <math.h>
#include <string.h>
#include <GL/gl.h>

/* The last matrix given to OpenGL, with tiny values flushed to zero. */
// GLOBAL: ABH 0x6910ca0
float g_glMatrix[16];

/* Moves *v towards target by at most step; returns 1 once it is there. */
// FUNCTION: ABH 0x44ae00
int Approach(float *v, float target, float step)
{
    float d;
    int done;

    done = 0;
    d = FAbs(target - *v);
    if (*v > target) {
        if (step < d) {
            *v = *v - step;
        } else {
            *v = target;
            done = 1;
        }
    } else {
        if (step < d) {
            *v = step + *v;
        } else {
            *v = target;
            done = 1;
        }
    }
    return done;
}

// FUNCTION: ABH 0x44aef0
void GlLoadMatrix(float *m)
{
    float *src;
    float *dst;
    float f;
    int i;

    src = m;
    dst = g_glMatrix;
    for (i = 0; i < 16; i++) {
        f = *src++;
        if (f < 0.0001f && f > -0.0001f)
            f = 0;
        *dst++ = f;
    }
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glLoadMatrixf(g_glMatrix);
}

/* Projects v (in place) through the current GL matrix to screen space. */
// FUNCTION: ABH 0x44b000
void GlProject(VEC3 *v, int unused)
{
    MatTransformInPlace(v, g_glMatrix);
    v->z = 1.0f / v->z;
    v->x = g_focalX * v->z * v->x;
    v->y = g_focalY * v->z * v->y;
    v->x = g_screenCX + v->x;
    v->y = g_screenCY + v->y;
}

// FUNCTION: ABH 0x44b0d0
void GlProjectTo(VEC3 *v, int unused, VEC3 *out)
{
    MatTransform(v, g_glMatrix, out);
    out->z = 1.0f / out->z;
    out->x = g_focalX * out->z * out->x;
    out->y = g_focalY * out->z * out->y;
    out->x = g_screenCX + out->x;
    out->y = g_screenCY + out->y;
}

// FUNCTION: ABH 0x44b1a0
float FSqrt2(float x)
{
    return (float)sqrt(x);
}

// FUNCTION: ABH 0x44b200
float FSqrt(float x)
{
    return (float)sqrt(x);
}

// FUNCTION: ABH 0x44b260
float FAbs(float x)
{
    if (x >= 0.0f)
        return x;
    return -x;
}
// FUNCTION: ABH 0x44b2b0
void VecCross(VEC3 *out, VEC3 *a, VEC3 *b)
{
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

/* Scales v to unit length; returns the old length (0 leaves v alone). */
// FUNCTION: ABH 0x44b360
float VecNormalize(float *v)
{
    float x;
    float y;
    float z;
    float len;
    float s;

    x = v[0];
    y = v[1];
    z = v[2];
    len = x * x + y * y + z * z;
    if ((len = FSqrt2(len)) == 0.0f)
        return 0.0f;
    s = 1.0f / len;
    x = x * s;
    y = y * s;
    z = z * s;
    v[0] = x;
    v[1] = y;
    v[2] = z;
    return len;
}

// FUNCTION: ABH 0x44b460
float VecSetLength(float *v, float length)
{
    float x;
    float y;
    float z;
    float len;
    float s;

    x = v[0];
    y = v[1];
    z = v[2];
    len = x * x + y * y + z * z;
    if ((len = FSqrt2(len)) == 0.0f)
        return 0.0f;
    s = length / len;
    x = x * s;
    y = y * s;
    z = z * s;
    v[0] = x;
    v[1] = y;
    v[2] = z;
    return len;
}

// FUNCTION: ABH 0x44b560
float VecDist(VEC3 *a, VEC3 *b)
{
    float dx;
    float dy;
    float dz;
    float d;

    dx = a->x - b->x;
    dy = a->y - b->y;
    dz = a->z - b->z;
    if ((d = dx * dx + dy * dy + dz * dz) != 0.0f)
        return FSqrt2(d);
    return 0.0f;
}

/* Distance in the x/y plane. */
// FUNCTION: ABH 0x44b620
float VecDistXY(VEC3 *a, VEC3 *b)
{
    float dx;
    float dy;
    float d;

    dx = a->x - b->x;
    dy = a->y - b->y;
    if ((d = dx * dx + dy * dy) != 0.0f)
        return FSqrt2(d);
    return 0.0f;
}

// FUNCTION: ABH 0x44b6c0
float VecDistSq(VEC3 *a, VEC3 *b)
{
    float dx;
    float dy;
    float dz;
    float d;

    dx = a->x - b->x;
    dy = a->y - b->y;
    dz = a->z - b->z;
    d = dx * dx + dy * dy + dz * dz;
    return d;
}

// FUNCTION: ABH 0x44b750
float VecLength(float *v)
{
    float x;
    float y;
    float z;
    float len;

    x = v[0];
    y = v[1];
    z = v[2];
    len = x * x + y * y + z * z;
    return FSqrt2(len);
}

// FUNCTION: ABH 0x44b7e0
float VecLengthSq(VEC3 *v)
{
    float x;
    float y;
    float z;
    float len;

    x = v->x;
    y = v->y;
    z = v->z;
    len = x * x + y * y + z * z;
    return len;
}

/* Distance in the x/z (ground) plane. */
// FUNCTION: ABH 0x44b850
float VecDistXZ(VEC3 *a, VEC3 *b)
{
    float dx;
    float dz;
    float d;

    dx = a->x - b->x;
    dz = a->z - b->z;
    d = dx * dx + dz * dz;
    return FSqrt2(d);
}

// FUNCTION: ABH 0x44b8d0
float VecDot(float *a, float *b)
{
    float x;
    float y;
    float z;
    float d;

    x = a[0] * b[0];
    y = a[1] * b[1];
    z = a[2] * b[2];
    d = x + y + z;
    return d;
}
/* out = a * b (column-major 4x4); out may alias either input. */
// FUNCTION: ABH 0x44b950
void MatMul(float *a, float *b, float *out)
{
    float col[4];
    float tmp[16];
    int j;
    int i;

    for (i = 0; i < 4; i++) {
        col[0] = a[i];
        col[1] = a[i + 4];
        col[2] = a[i + 8];
        col[3] = a[i + 12];
        for (j = 0; j < 4; j++) {
            tmp[j * 4 + i] = col[0] * b[j * 4] + col[1] * b[j * 4 + 1] +
                             col[2] * b[j * 4 + 2] + col[3] * b[j * 4 + 3];
        }
    }
    memcpy(out, tmp, sizeof(tmp));
}

/* Spherical linear interpolation between quaternions q0 and q1. */
// FUNCTION: ABH 0x44bab0
void QuatSlerp(float *q0, float *q1, float *out, float t)
{
    double omega;
    double cosom;
    double sinom;
    double scale0;
    double scale1;
    int i;
    float to1[4];

    cosom = q0[0] * q1[0] + q0[1] * q1[1] + q0[2] * q1[2] + q0[3] * q1[3];
    if (cosom < 0.0) {
        cosom = -cosom;
        for (i = 0; i < 4; i++) {
            to1[i] = -q1[i];
        }
    } else {
        for (i = 0; i < 4; i++) {
            to1[i] = q1[i];
        }
    }

    if (1.0 - cosom > 1e-6) {
        omega = acos(cosom);
        sinom = sin(omega);
        scale0 = sin((1.0 - t) * omega) / sinom;
        scale1 = sin(t * omega) / sinom;
    } else {
        scale0 = 1.0 - t;
        scale1 = t;
    }

    for (i = 0; i < 4; i++) {
        out[i] = (float)scale0 * q0[i] + (float)scale1 * to1[i];
    }
}

/* Move a toward b by fraction t. */
// FUNCTION: ABH 0x44bcd0
float VecLerp(VEC3 *a, VEC3 *b, float t)
{
    a->x = (b->x - a->x) * t + a->x;
    a->y = (b->y - a->y) * t + a->y;
    a->z = (b->z - a->z) * t + a->z;
    return 0.0f;
}

/* Real roots of a*x^2 + b*x + c = 0; returns how many were stored. */
// FUNCTION: ABH 0x44bd70
int SolveQuadratic(float *r1, float *r2, float a, float b, float c)
{
    float d;

    if (a == 0.0f) {
        if (b == 0.0f) {
            *r1 = c;
            return 1;
        }
        *r1 = c / b;
        return 1;
    }
    if ((d = b * b - 4.0f * a * c) < 0.0f) {
        return 0;
    }
    if (d == 0.0f) {
        *r1 = -b / (2.0f * a);
        return 1;
    }
    d = FSqrt(d);
    *r1 = (-b + d) / (2.0f * a);
    *r2 = (-b - d) / (2.0f * a);
    FloatFixNaN(r1);
    FloatFixNaN(r2);
    return 2;
}

// FUNCTION: ABH 0x44bee0
void VecSub(VEC3 *a, VEC3 *b, VEC3 *out)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

// FUNCTION: ABH 0x44bf60
void VecAdd(VEC3 *a, VEC3 *b, VEC3 *out)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

/* out = m * v (point transform); out may alias v. */
// FUNCTION: ABH 0x44bfe0
void MatTransform(VEC3 *v, float *m, VEC3 *out)
{
    float x;
    float y;
    float z;

    x = v->x;
    y = v->y;
    z = v->z;
    out->x = x * m[0] + y * m[4] + z * m[8] + m[12];
    out->y = x * m[1] + y * m[5] + z * m[9] + m[13];
    out->z = x * m[2] + y * m[6] + z * m[10] + m[14];
}

/* out = (m * v) * w */
// FUNCTION: ABH 0x44c0e0
void MatTransformScale(VEC3 *v, float *m, VEC3 *out, float w)
{
    float x;
    float y;
    float z;

    x = v->x;
    y = v->y;
    z = v->z;
    out->x = (x * m[0] + y * m[4] + z * m[8] + m[12]) * w;
    out->y = (x * m[1] + y * m[5] + z * m[9] + m[13]) * w;
    out->z = (x * m[2] + y * m[6] + z * m[10] + m[14]) * w;
}

/* out += (m * v) * w (weighted skinning accumulate) */
// FUNCTION: ABH 0x44c1e0
void MatTransformAdd(VEC3 *v, float *m, VEC3 *out, float w)
{
    float x;
    float y;
    float z;

    x = v->x;
    y = v->y;
    z = v->z;
    out->x = (x * m[0] + y * m[4] + z * m[8] + m[12]) * w + out->x;
    out->y = (x * m[1] + y * m[5] + z * m[9] + m[13]) * w + out->y;
    out->z = (x * m[2] + y * m[6] + z * m[10] + m[14]) * w + out->z;
}
/* v = m * v in place. */
// FUNCTION: ABH 0x44c300
void MatTransformInPlace(VEC3 *v, float *m)
{
    float x;
    float y;
    float z;

    x = v->x;
    y = v->y;
    z = v->z;
    v->x = x * m[0] + y * m[4] + z * m[8] + m[12];
    v->y = x * m[1] + y * m[5] + z * m[9] + m[13];
    v->z = x * m[2] + y * m[6] + z * m[10] + m[14];
}

/* out = transpose(m) * v (inverse rotation). */
// FUNCTION: ABH 0x44c3f0
void MatRotateInv(VEC3 *v, float *m, VEC3 *out)
{
    float x;
    float y;
    float z;

    x = v->x;
    y = v->y;
    z = v->z;
    out->x = x * m[0] + y * m[1] + z * m[2];
    out->y = x * m[4] + y * m[5] + z * m[6];
    out->z = x * m[8] + y * m[9] + z * m[10];
}

/* out = m * v without translation. */
// FUNCTION: ABH 0x44c4d0
void MatRotate(VEC3 *v, float *m, VEC3 *out)
{
    float x;
    float y;
    float z;

    x = v->x;
    y = v->y;
    z = v->z;
    out->x = x * m[0] + y * m[4] + z * m[8];
    out->y = x * m[1] + y * m[5] + z * m[9];
    out->z = x * m[2] + y * m[6] + z * m[10];
}

// FUNCTION: ABH 0x44c5b0
void MatRotateScale(VEC3 *v, float *m, VEC3 *out, float w)
{
    float x;
    float y;
    float z;

    x = v->x;
    y = v->y;
    z = v->z;
    out->x = (x * m[0] + y * m[4] + z * m[8]) * w;
    out->y = (x * m[1] + y * m[5] + z * m[9]) * w;
    out->z = (x * m[2] + y * m[6] + z * m[10]) * w;
}

// FUNCTION: ABH 0x44c6a0
void MatRotateAdd(VEC3 *v, float *m, VEC3 *out, float w)
{
    float x;
    float y;
    float z;

    x = v->x;
    y = v->y;
    z = v->z;
    out->x = (x * m[0] + y * m[4] + z * m[8]) * w + out->x;
    out->y = (x * m[1] + y * m[5] + z * m[9]) * w + out->y;
    out->z = (x * m[2] + y * m[6] + z * m[10]) * w + out->z;
}

// FUNCTION: ABH 0x44c7a0
void MatIdentity(float *m)
{
    memset(m, 0, 16 * sizeof(float));
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
}

// FUNCTION: ABH 0x44c820
void MatTranslate(float *m, float x, float y, float z)
{
    float t[16];

    MatIdentity(t);
    t[12] = x;
    t[13] = y;
    t[14] = z;
    MatMul(m, t, m);
}

// FUNCTION: ABH 0x44c8a0
void MatScale(float *m, float x, float y, float z)
{
    float t[16];

    MatIdentity(t);
    t[0] = x;
    t[5] = y;
    t[10] = z;
    MatMul(m, t, m);
}
/* Rotation of angle radians about a unit axis. */
// FUNCTION: ABH 0x44c920
void MatRotAxis(VEC3 *axis, float angle, float *m)
{
    float x;
    float y;
    float z;
    float s;
    float c;
    float t;

    x = axis->x;
    y = axis->y;
    z = axis->z;
    s = sin(angle);
    c = cos(angle);
    t = 1.0f - c;
    m[0] = t * x * x + c;
    m[1] = t * y * x + s * z;
    m[2] = t * z * x - s * y;
    m[3] = 0.0f;
    m[4] = t * x * y - s * z;
    m[5] = t * y * y + c;
    m[6] = t * z * y + s * x;
    m[7] = 0.0f;
    m[8] = t * x * z + s * y;
    m[9] = t * y * z - s * x;
    m[10] = t * z * z + c;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
}

/* As MatRotAxis, with pos as the translation. */
// FUNCTION: ABH 0x44cb10
void MatRotAxisPos(VEC3 *axis, float angle, VEC3 *pos, float *m)
{
    float x;
    float y;
    float z;
    float s;
    float c;
    float t;

    x = axis->x;
    y = axis->y;
    z = axis->z;
    s = sin(angle);
    c = cos(angle);
    t = 1.0f - c;
    m[0] = t * x * x + c;
    m[1] = t * y * x + s * z;
    m[2] = t * z * x - s * y;
    m[3] = 0.0f;
    m[4] = t * x * y - s * z;
    m[5] = t * y * y + c;
    m[6] = t * z * y + s * x;
    m[7] = 0.0f;
    m[8] = t * x * z + s * y;
    m[9] = t * y * z - s * x;
    m[10] = t * z * z + c;
    m[11] = 0.0f;
    m[12] = pos->x;
    m[13] = pos->y;
    m[14] = pos->z;
    m[15] = 1.0f;
}

// FUNCTION: ABH 0x44cd00
void MatRotX(float ang, float *m)
{
    memset(m, 0, 16 * sizeof(float));
    m[15] = 1.0f;
    m[0] = 1.0f;
    m[5] = cos(ang);
    m[10] = m[5];
    m[6] = sin(ang);
    m[9] = -m[6];
}

// FUNCTION: ABH 0x44cdd0
void MatRotY(float ang, float *m)
{
    memset(m, 0, 16 * sizeof(float));
    m[15] = 1.0f;
    m[0] = cos(ang);
    m[5] = 1.0f;
    m[10] = m[0];
    m[2] = -(float)sin(ang);
    m[8] = -m[2];
}

// FUNCTION: ABH 0x44cea0
void MatRotZ(float ang, float *m)
{
    memset(m, 0, 16 * sizeof(float));
    m[15] = 1.0f;
    m[0] = cos(ang);
    m[5] = m[0];
    m[10] = 1.0f;
    m[1] = sin(ang);
    m[4] = -m[1];
}

/* Rotation from Euler angles in radians, written out. */
// FUNCTION: ABH 0x44cf60
void MatFromAngles(float *m, VEC3 *ang)
{
    float cx;
    float sx;
    float cy;
    float sy;
    float cz;
    float sz;

    cx = cos(ang->x);
    sx = sin(ang->x);
    cy = cos(ang->y);
    sy = sin(ang->y);
    cz = cos(ang->z);
    sz = sin(ang->z);
    m[0] = cy * cz;
    m[4] = cz * sx * sy - cx * sz;
    m[8] = cx * cz * sy + sx * sz;
    m[12] = 0.0f;
    m[1] = cy * sz;
    m[5] = cx * cz + sx * sy * sz;
    m[9] = -cz * sx + cx * sy * sz;
    m[13] = 0.0f;
    m[2] = -sy;
    m[6] = cy * sx;
    m[10] = cx * cy;
    m[14] = 0.0f;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
}

// FUNCTION: ABH 0x44d160
void MatFromAngles2(float *m, VEC3 *ang)
{
    float cx;
    float sx;
    float cy;
    float sy;
    float cz;
    float sz;

    cx = cos(ang->x);
    sx = sin(ang->x);
    cy = cos(ang->y);
    sy = sin(ang->y);
    cz = cos(ang->z);
    sz = sin(ang->z);
    m[0] = cx * cy;
    m[4] = -cz * sx + cx * sy * sz;
    m[8] = cx * cz * sy + sx * sz;
    m[12] = 0.0f;
    m[1] = cy * sx;
    m[5] = cx * cz + sx * sy * sz;
    m[9] = cz * sx * sy - cx * sz;
    m[13] = 0.0f;
    m[2] = -sy;
    m[6] = cy * sz;
    m[10] = cy * cz;
    m[14] = 0.0f;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
}

/* m = Rz * Ry * Rx. */
// FUNCTION: ABH 0x44d360
void MatFromEulerXYZ(float *m, VEC3 *ang)
{
    float rx[16];
    float ry[16];
    float rz[16];

    MatRotX(ang->x, rx);
    MatRotY(ang->y, ry);
    MatRotZ(ang->z, rz);
    memset(m, 0, 16 * sizeof(float));
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
    MatMul(m, rz, m);
    MatMul(m, ry, m);
    MatMul(m, rx, m);
}

/* MatFromEulerXYZ with angles in degrees. */
// FUNCTION: ABH 0x44d470
void MatFromEulerDeg(float *m, VEC3 *ang)
{
    float rx[16];
    float ry[16];
    float rz[16];

    MatRotX(ang->x * 3.1415927f / 180.0f, rx);
    MatRotY(ang->y * 3.1415927f / 180.0f, ry);
    MatRotZ(ang->z * 3.1415927f / 180.0f, rz);
    memset(m, 0, 16 * sizeof(float));
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
    MatMul(m, rz, m);
    MatMul(m, ry, m);
    MatMul(m, rx, m);
}

// FUNCTION: ABH 0x44d5c0
void MatFromTranslation(float *m, VEC3 *pos)
{
    memset(m, 0, 16 * sizeof(float));
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
    m[12] = pos->x;
    m[13] = pos->y;
    m[14] = pos->z;
}

// FUNCTION: ABH 0x44d670
void MatFromScale(float *m, float *scale)
{
    memset(m, 0, 16 * sizeof(float));
    m[0] = scale[0];
    m[5] = scale[1];
    m[10] = scale[2];
    m[15] = 1.0f;
}

/* Translate to pos, then rotate by Euler angles. */
// FUNCTION: ABH 0x44d700
void MatFromEulerPos(float *m, VEC3 *ang, VEC3 *pos)
{
    float rx[16];
    float ry[16];
    float rz[16];

    MatRotX(ang->x, rx);
    MatRotY(ang->y, ry);
    MatRotZ(ang->z, rz);
    memset(m, 0, 16 * sizeof(float));
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
    m[12] = pos->x;
    m[13] = pos->y;
    m[14] = pos->z;
    MatMul(m, rz, m);
    MatMul(m, ry, m);
    MatMul(m, rx, m);
}

/* Object matrix: translate to pos, scale, rotate. */
// FUNCTION: ABH 0x44d840
void MatFromAnglesPosScale(float *m, VEC3 *ang, VEC3 *pos, float *scale)
{
    float rot[16];

    MatFromAngles(rot, ang);
    memset(m, 0, 16 * sizeof(float));
    m[0] = scale[0];
    m[5] = scale[1];
    m[10] = scale[2];
    m[15] = 1.0f;
    m[12] = pos->x;
    m[13] = pos->y;
    m[14] = pos->z;
    MatMul(m, rot, m);
}

// FUNCTION: ABH 0x44d930
void MatFromAnglesScale(float *m, VEC3 *ang, float *scale)
{
    float rot[16];

    MatFromAngles(rot, ang);
    memset(m, 0, 16 * sizeof(float));
    m[0] = scale[0];
    m[5] = scale[1];
    m[10] = scale[2];
    m[15] = 1.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    MatMul(m, rot, m);
}

/* Identical to MatFromEulerXYZ. */
// FUNCTION: ABH 0x44da10
void MatrixFromEuler(float *m, VEC3 *ang)
{
    float rx[16];
    float ry[16];
    float rz[16];

    MatRotX(ang->x, rx);
    MatRotY(ang->y, ry);
    MatRotZ(ang->z, rz);
    memset(m, 0, 16 * sizeof(float));
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
    MatMul(m, rz, m);
    MatMul(m, ry, m);
    MatMul(m, rx, m);
}

/* m = Ry * Rz * Rx. */
// FUNCTION: ABH 0x44db20
void MatFromEulerYZX(float *m, VEC3 *ang)
{
    float rx[16];
    float ry[16];
    float rz[16];

    MatRotX(ang->x, rx);
    MatRotY(ang->y, ry);
    MatRotZ(ang->z, rz);
    memset(m, 0, 16 * sizeof(float));
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
    MatMul(m, ry, m);
    MatMul(m, rz, m);
    MatMul(m, rx, m);
}

/* Copy m with normalised axes and no translation. */
// FUNCTION: ABH 0x44dc30
void MatGetRotation(float *out, float *m)
{
    memcpy(out, m, 16 * sizeof(float));
    VecNormalize(out);
    VecNormalize(out + 4);
    VecNormalize(out + 8);
    out[12] = 0.0f;
    out[13] = 0.0f;
    out[14] = 0.0f;
}
#define SWAP(a, b) { temp = (a); (a) = (b); (b) = temp; }

/* Invert m in place by Gauss-Jordan elimination with full pivoting
 * (Numerical Recipes gaussj); a singular matrix leaves m untouched. */
// FUNCTION: ABH 0x44dce0
void MatInvert(float *m)
{
    float a[4][4];
    float b[4][4];
    int i;
    int j;
    int k;
    int l;
    int ll;
    int icol;
    int irow;
    int indxc[4];
    int indxr[4];
    int ipiv[4];
    float big;
    float dum;
    float pivinv;
    float temp;

    icol = 0;
    irow = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            a[i][j] = m[i * 4 + j];
            b[i][j] = 0.0f;
        }
        b[i][i] = 1.0f;
    }
    for (j = 0; j <= 3; j++) {
        ipiv[j] = 0;
    }
    for (i = 0; i <= 3; i++) {
        big = 0.0f;
        for (j = 0; j <= 3; j++) {
            if (ipiv[j] != 1) {
                for (k = 0; k <= 3; k++) {
                    if (ipiv[k] == 0) {
                        if (fabs(a[j][k]) >= big) {
                            big = fabs(a[j][k]);
                            irow = j;
                            icol = k;
                        }
                    } else if (ipiv[k] > 1) {
                        return;
                    }
                }
            }
        }
        ++ipiv[icol];
        if (irow != icol) {
            for (l = 0; l <= 3; l++) {
                SWAP(a[irow][l], a[icol][l]);
            }
            for (l = 0; l <= 3; l++) {
                SWAP(b[irow][l], b[icol][l]);
            }
        }
        indxr[i] = irow;
        indxc[i] = icol;
        if (a[icol][icol] == 0.0f) {
            return;
        }
        pivinv = 1.0f / a[icol][icol];
        a[icol][icol] = 1.0f;
        for (l = 0; l <= 3; l++) {
            a[icol][l] = pivinv * a[icol][l];
        }
        for (l = 0; l <= 3; l++) {
            b[icol][l] = pivinv * b[icol][l];
        }
        for (ll = 0; ll <= 3; ll++) {
            if (ll != icol) {
                dum = a[ll][icol];
                a[ll][icol] = 0.0f;
                for (l = 0; l <= 3; l++) {
                    a[ll][l] -= dum * a[icol][l];
                }
                for (l = 0; l <= 3; l++) {
                    b[ll][l] -= dum * b[icol][l];
                }
            }
        }
    }
    for (l = 3; l >= 0; l--) {
        if (indxr[l] != indxc[l]) {
            for (k = 0; k <= 3; k++) {
                SWAP(a[k][indxr[l]], a[k][indxc[l]]);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            m[i * 4 + j] = a[i][j];
        }
    }
}

#undef SWAP
/* Quaternion product a * b, stored as (x, y, z, w). */
// FUNCTION: ABH 0x44e6b0
void QuatMul(float *a, float *b, float *out)
{
    out[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    out[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
    out[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
    out[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
}

/* Unit quaternion from Euler angles given in degrees. */
// FUNCTION: ABH 0x44e810
void QuatFromEulerDeg(float *q, float x, float y, float z)
{
    double ex;
    double ey;
    double ez;
    double qx;
    double qy;
    double qz;
    double qw;
    double cr;
    double cp;
    double cy;
    double sr;
    double sp;
    double sy;
    double cpcy;
    double spsy;
    double mag;

    ex = x * 3.1415927410125732 / 180.0;
    ey = y * 3.1415927410125732 / 180.0;
    ez = z * 3.1415927410125732 / 180.0;
    cr = cos(ex);
    cp = cos(ey);
    cy = cos(ez);
    sr = sin(ex);
    sp = sin(ey);
    sy = sin(ez);
    cpcy = cp * cy;
    spsy = sp * sy;
    qx = sr * cpcy - cr * spsy;
    qy = cr * sp * cy + sr * cp * sy;
    qz = cr * cp * sy - sr * sp * cy;
    qw = cr * cpcy + sr * spsy;
    mag = sqrt(qx * qx + qy * qy + qz * qz + qw * qw);
    q[0] = qx / mag;
    q[1] = qy / mag;
    q[2] = qz / mag;
    q[3] = qw / mag;
}

/* Unit quaternion from Euler angles in radians. */
// FUNCTION: ABH 0x44ea30
void QuatFromEuler(float *q, VEC3 *ang)
{
    double ex;
    double ey;
    double ez;
    double qx;
    double qy;
    double qz;
    double qw;
    double cr;
    double cp;
    double cy;
    double sr;
    double sp;
    double sy;
    double cpcy;
    double spsy;
    double mag;

    ex = ang->x * 0.5;
    ey = ang->y * 0.5;
    ez = ang->z * 0.5;
    cr = cos(ex);
    cp = cos(ey);
    cy = cos(ez);
    sr = sin(ex);
    sp = sin(ey);
    sy = sin(ez);
    cpcy = cp * cy;
    spsy = sp * sy;
    qw = cr * cp * cy + sr * sp * sy;
    qx = sr * cp * cy - cr * sp * sy;
    qy = cr * sp * cy + sr * cp * sy;
    qz = cr * cp * sy - sr * sp * cy;
    mag = sqrt(qx * qx + qy * qy + qz * qz + qw * qw);
    q[0] = qx / mag;
    q[1] = qy / mag;
    q[2] = qz / mag;
    q[3] = qw / mag;
}

// GLOBAL: ABH 0x9b2c5c
static float s_quatOne = 1.0f;

// GLOBAL: ABH 0x9b2c60
static float s_quatTwo = 2.0f;

/* Rotation matrix from a unit quaternion. */
// FUNCTION: ABH 0x44ec50
void MatFromQuat(float *m, float *q)
{
    float xx;
    float xy;
    float xz;
    float xw;
    float yy;
    float yz;
    float yw;
    float zz;
    float zw;

    xx = q[0] * q[0];
    xy = q[0] * q[1];
    xz = q[0] * q[2];
    xw = q[0] * q[3];
    yy = q[1] * q[1];
    yz = q[1] * q[2];
    yw = q[1] * q[3];
    zz = q[2] * q[2];
    zw = q[2] * q[3];
    m[0] = s_quatOne - (yy + zz) * s_quatTwo;
    m[4] = (xy - zw) * s_quatTwo;
    m[8] = (xz + yw) * s_quatTwo;
    m[1] = (xy + zw) * s_quatTwo;
    m[5] = s_quatOne - (xx + zz) * s_quatTwo;
    m[9] = (yz - xw) * s_quatTwo;
    m[2] = (xz - yw) * s_quatTwo;
    m[6] = (yz + xw) * s_quatTwo;
    m[10] = s_quatOne - (xx + yy) * s_quatTwo;
    m[11] = 0.0f;
    m[7] = 0.0f;
    m[3] = 0.0f;
    m[14] = 0.0f;
    m[13] = 0.0f;
    m[12] = 0.0f;
    m[15] = s_quatOne;
}

// GLOBAL: ABH 0x9b2c64
static float s_quatPosOne = 1.0f;

// GLOBAL: ABH 0x9b2c68
static float s_quatPosTwo = 2.0f;

/* MatFromQuat with pos as the translation. */
// FUNCTION: ABH 0x44ee60
void MatFromQuatPos(float *m, float *q, VEC3 *pos)
{
    float xx;
    float xy;
    float xz;
    float xw;
    float yy;
    float yz;
    float yw;
    float zz;
    float zw;

    xx = q[0] * q[0];
    xy = q[0] * q[1];
    xz = q[0] * q[2];
    xw = q[0] * q[3];
    yy = q[1] * q[1];
    yz = q[1] * q[2];
    yw = q[1] * q[3];
    zz = q[2] * q[2];
    zw = q[2] * q[3];
    m[0] = s_quatPosOne - (yy + zz) * s_quatPosTwo;
    m[4] = (xy - zw) * s_quatPosTwo;
    m[8] = (xz + yw) * s_quatPosTwo;
    m[1] = (xy + zw) * s_quatPosTwo;
    m[5] = s_quatPosOne - (xx + zz) * s_quatPosTwo;
    m[9] = (yz - xw) * s_quatPosTwo;
    m[2] = (xz - yw) * s_quatPosTwo;
    m[6] = (yz + xw) * s_quatPosTwo;
    m[10] = s_quatPosOne - (xx + yy) * s_quatPosTwo;
    m[12] = pos->x;
    m[13] = pos->y;
    m[14] = pos->z;
    m[11] = 0.0f;
    m[7] = 0.0f;
    m[3] = 0.0f;
    m[15] = s_quatPosOne;
}

#define M(r, c) m[(r) * 4 + (c)]

/* Unit quaternion from a rotation matrix (Shoemake). */
// FUNCTION: ABH 0x44f080
void QuatFromMat(float *quat, float *m)
{
    double tr;
    double s;
    int i;
    int j;
    int k;
    int nxt[3];
    float q[4];

    nxt[0] = 1;
    nxt[1] = 2;
    nxt[2] = 0;
    if ((tr = M(0, 0) + M(1, 1) + M(2, 2)) > 0.0) {
        s = sqrt(tr + 1.0);
        quat[3] = (float)s * 0.5f;
        s = 0.5 / s;
        quat[0] = (M(1, 2) - M(2, 1)) * s;
        quat[1] = (M(2, 0) - M(0, 2)) * s;
        quat[2] = (M(0, 1) - M(1, 0)) * s;
    } else {
        i = 0;
        if (M(1, 1) > M(0, 0)) {
            i = 1;
        }
        if (M(2, 2) > M(i, i)) {
            i = 2;
        }
        j = nxt[i];
        k = nxt[j];
        s = sqrt(M(i, i) - (M(j, j) + M(k, k)) + 1.0);
        q[i] = s * 0.5;
        s = 0.5 / s;
        q[3] = (M(j, k) - M(k, j)) * s;
        q[j] = (M(i, j) + M(j, i)) * s;
        q[k] = (M(i, k) + M(k, i)) * s;
        quat[0] = q[0];
        quat[1] = q[1];
        quat[2] = q[2];
        quat[3] = q[3];
    }
}

#undef M

/* Polynomial approximations (after Eberly); the "0" variants are the
 * cheaper, less accurate ones. */
// FUNCTION: ABH 0x44f340
float FastSin(float x)
{
    float x2;
    float r;

    x2 = x * x;
    r = -2.39e-08f;
    r *= x2;
    r += 2.7526e-06f;
    r *= x2;
    r -= 1.98409e-04f;
    r *= x2;
    r += 8.3333315e-03f;
    r *= x2;
    r -= 1.666666664e-01f;
    r *= x2;
    r += 1.0f;
    r *= x;
    return r;
}

// FUNCTION: ABH 0x44f3f0
float FastSin0(float x)
{
    float x2;
    float r;

    x2 = x * x;
    r = 7.61e-03f;
    r *= x2;
    r -= 1.6605e-01f;
    r *= x2;
    r += 1.0f;
    r *= x;
    return r;
}

// FUNCTION: ABH 0x44f460
float FastCos(float x)
{
    float x2;
    float r;

    x2 = x * x;
    r = -2.605e-07f;
    r *= x2;
    r += 2.47609e-05f;
    r *= x2;
    r -= 1.3888397e-03f;
    r *= x2;
    r += 4.16666418e-02f;
    r *= x2;
    r -= 4.999999963e-01f;
    r *= x2;
    r += 1.0f;
    return r;
}

// FUNCTION: ABH 0x44f510
float FastCos0(float x)
{
    float x2;
    float r;

    x2 = x * x;
    r = 3.705e-02f;
    r *= x2;
    r -= 4.967e-01f;
    r *= x2;
    r += 1.0f;
    return r;
}

// FUNCTION: ABH 0x44f580
float FastTan(float x)
{
    float x2;
    float r;

    x2 = x * x;
    r = 9.5168091e-03f;
    r *= x2;
    r += 2.900525e-03f;
    r *= x2;
    r += 2.45650893e-02f;
    r *= x2;
    r += 5.33740603e-02f;
    r *= x2;
    r += 1.333923995e-01f;
    r *= x2;
    r += 3.333314036e-01f;
    r *= x2;
    r += 1.0f;
    r *= x;
    return r;
}

// FUNCTION: ABH 0x44f640
float FastTan0(float x)
{
    float x2;
    float r;

    x2 = x * x;
    r = 2.033e-01f;
    r *= x2;
    r += 3.1755e-01f;
    r *= x2;
    r += 1.0f;
    r *= x;
    return r;
}

// FUNCTION: ABH 0x44f6b0
float FastInvSin(float x)
{
    float root;
    float r;

    root = FSqrt(1.0f - x);
    r = -0.0187293f;
    r *= x;
    r += 0.0742610f;
    r *= x;
    r -= 0.2121144f;
    r *= x;
    r += 1.5707288f;
    r = 1.5707964f - root * r;
    return r;
}

// FUNCTION: ABH 0x44f760
float FastInvCos(float x)
{
    float root;
    float r;

    root = FSqrt(1.0f - x);
    r = -0.0187293f;
    r *= x;
    r += 0.0742610f;
    r *= x;
    r -= 0.2121144f;
    r *= x;
    r += 1.5707288f;
    r *= root;
    return r;
}

// FUNCTION: ABH 0x44f800
float FastInvTan(float x)
{
    float x2;
    float r;

    x2 = x * x;
    r = 0.0028662257f;
    r *= x2;
    r -= 0.0161657367f;
    r *= x2;
    r += 0.0429096138f;
    r *= x2;
    r -= 0.0752896400f;
    r *= x2;
    r += 0.1065626393f;
    r *= x2;
    r -= 0.1420889944f;
    r *= x2;
    r += 0.1999355085f;
    r *= x2;
    r -= 0.3333314528f;
    r *= x2;
    r += 1.0f;
    r *= x;
    return r;
}

// FUNCTION: ABH 0x44f8f0
float FastInvTan0(float x)
{
    float x2;
    float r;

    x2 = x * x;
    r = 0.0208351f;
    r *= x2;
    r -= 0.085133f;
    r *= x2;
    r += 0.180141f;
    r *= x2;
    r -= 0.3302995f;
    r *= x2;
    r += 0.999866f;
    r *= x;
    return r;
}

/* 1/sqrt(x) with one Newton step. */
// FUNCTION: ABH 0x44f990
float InvSqrt(float x)
{
    float y;
    float xhalf;
    int i;

    y = x;
    xhalf = 0.5f * y;
    i = *(int *)&y;
    i = 0x5f3759df - (i >> 1);
    y = *(float *)&i;
    y = y * (1.5f - xhalf * y * y);
    return y;
}

/* Random number in [lo, hi]. */
// FUNCTION: ABH 0x44fa10
float RandRange(float lo, float hi)
{
    float r;
    float range;

    r = rand();
    r /= 32767.0f;
    range = hi - lo;
    r *= range;
    r += lo;
    return r;
}

/* Euler angles from a unit quaternion; near the poles it goes through
 * the matrix form instead. */
// FUNCTION: ABH 0x44fa90
void QuatToEuler(VEC3 *ang, float *q)
{
    float test;
    float a;
    float b;
    float sqx;
    float sqy;
    float sqz;
    float xy;
    float zw;
    float yz;
    float zw2;
    float m[16];

    a = q[1] * q[3];
    b = q[0] * q[2];
    if ((test = a - b) > 0.4f || test < -0.4f) {
        MatFromQuat(m, q);
        MatToEuler(ang, m);
        return;
    }
    sqx = q[0] * q[0];
    sqy = q[1] * q[1];
    sqz = q[2] * q[2];
    xy = q[0] * q[1];
    zw = q[2] * q[3];
    yz = q[1] * q[2];
    zw2 = q[2] * q[3];
    ang->y = asin(2.0f * test);
    ang->z = atan2((xy + zw) * 2.0f, 1.0f - (sqy + sqz) * 2.0f);
    ang->x = atan2((yz + zw2) * 2.0f, 1.0f - (sqx + sqy) * 2.0f);
}

// FUNCTION: ABH 0x44fc70
void QuatToEuler2(VEC3 *ang, float *q)
{
    float test;
    float sqx;
    float sqy;
    float sqz;
    float xy;
    float zw;
    float yz;
    float zw2;

    if ((test = q[1] * q[3] - q[0] * q[2]) > 0.499f) {
        ang->y = atan2(q[0], q[3]) * 2.0;
        ang->z = 1.5707964f;
        ang->x = 0.0f;
        return;
    }
    if (test < -0.499f) {
        ang->y = atan2(q[0], q[3]) * -2.0;
        ang->z = -1.5707964f;
        ang->x = 0.0f;
        return;
    }
    sqx = q[0] * q[0];
    sqy = q[1] * q[1];
    sqz = q[2] * q[2];
    xy = q[0] * q[1];
    zw = q[2] * q[3];
    yz = q[1] * q[2];
    zw2 = q[2] * q[3];
    ang->y = asin(2.0f * test);
    ang->x = atan2((xy + zw) * 2.0f, 1.0f - (sqy + sqz) * 2.0f);
    ang->z = atan2((yz + zw2) * 2.0f, 1.0f - (sqx + sqy) * 2.0f);
}

/* Pitch/yaw angles that point along dir. */
// FUNCTION: ABH 0x44fec0
void DirToAngles(VEC3 *ang, VEC3 *dir)
{
    VEC3 v;
    VEC3 r;
    float m[16];

    if (dir->y >= 0.99f) {
        ang->x = -1.5707964f;
        ang->y = 0.0f;
        ang->z = 0.0f;
        return;
    }
    if (dir->y <= -0.99f) {
        ang->x = 1.5707964f;
        ang->y = 0.0f;
        ang->z = 0.0f;
        return;
    }
    if (dir->z >= 0.99f) {
        ang->x = 0.0f;
        ang->y = 0.0f;
        ang->z = 0.0f;
    }
    if (dir->z <= -0.99f) {
        ang->x = 0.0f;
        ang->y = 3.1415927f;
        ang->z = 0.0f;
        MatRotY(-ang->y, m);
        MatTransform(dir, m, &r);
        r.x = 0.0f;
        VecNormalize(&r.x);
        ang->x = -atan2(r.y, r.z);
        ang->z = 0.0f;
        return;
    }
    v.x = dir->x;
    v.y = 0.0f;
    v.z = dir->z;
    VecNormalize(&v.x);
    ang->y = atan2(v.x, v.z);
    MatRotY(-ang->y, m);
    MatTransform(dir, m, &r);
    r.x = 0.0f;
    VecNormalize(&r.x);
    ang->x = -atan2(r.y, r.z);
    ang->z = 0.0f;
}

/* Unit normal of triangle a, b, c. */
// FUNCTION: ABH 0x450150
void TriNormal(VEC3 *a, VEC3 *b, VEC3 *c, VEC3 *out)
{
    VEC3 e1;
    VEC3 e2;

    e1.x = b->x - a->x;
    e1.y = b->y - a->y;
    e1.z = b->z - a->z;
    e2.x = c->x - a->x;
    e2.y = c->y - a->y;
    e2.z = c->z - a->z;
    VecCross(out, &e1, &e2);
    VecNormalize(&out->x);
}

// FUNCTION: ABH 0x450220
void TriCentroid(VEC3 *a, VEC3 *b, VEC3 *c, VEC3 *out)
{
    out->x = (a->x + b->x + c->x) * 0.3333333f;
    out->y = (a->y + b->y + c->y) * 0.3333333f;
    out->z = (a->z + b->z + c->z) * 0.3333333f;
}

/* Euler angles from a rotation matrix. */
// FUNCTION: ABH 0x4502c0
void MatToEuler(VEC3 *ang, float *m)
{
    ang->y = asin(-m[2]);
    ang->z = atan2(m[1], m[0]);
    ang->x = atan2(m[6], m[10]);
}