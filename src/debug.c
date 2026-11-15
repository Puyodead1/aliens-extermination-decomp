/*
 * debug.c - debug displays: the profiler (25 named microsecond timers
 * listed on screen), wireframe helpers drawn in flat colours (hit meshes,
 * triangles, lines, boxes, spheres, the camera path and view frustum, the
 * scene paths), labels over actors with their AI state and animation
 * frame, the debug panel (a title and indented lines going down the
 * screen), the console message, mission and player times, and the
 * cheat-code entry box ("A:BH DEBUG") with its six codes. The codes only
 * set flags that nothing reads in this build.
 *
 * Original object boundaries: functions 0x42CF80..0x4303CF, .data
 * 0x524820..0x524B3F (the timer table), bss 0x6A2EA00..0x6A2EB33. The
 * cheat state at 0x7163944 is with the game globals (game.c).
 */
#include "abh.h"
#include <GL/gl.h>
#include <stdio.h>
#include <string.h>

/* A profiler timer, 0x20 bytes. Each is listed under the one before it
   unless it sets its own column (x > 0) or row (dy > 0). */
typedef struct TIMER {
    int time;                       /* 0x00: microseconds this frame */
    int x;                          /* 0x04: column; <= 0 moves left by -x */
    int dy;                         /* 0x08: > 0 starts at the panel row; <= 0 moves down by -dy */
    char name[20];                  /* 0x0C */
} TIMER;

// GLOBAL: ABH 0x524820
TIMER g_timers[25] = {
    { 0, 20, 80, "CAM" },
    { 0, 0, -15, "LIGHT" },
    { 0, 0, -15, "BG" },
    { 0, 0, -15, "CON" },
    { 0, 0, -15, "CON1" },
    { 0, 0, -15, "CON2" },
    { 0, 0, -15, "OUT" },
    { 0, 0, -15, "AI" },
    { 0, 0, -15, "DRAW" },
    { 0, 0, -15, "FX" },
    { 0, 0, -15, "UI" },
    { 0, 0, -15, "CRAP" },
    { 0, 150, 80, "CD" },
    { 0, 0, -15, "WEIGHTN" },
    { 0, 0, -15, "LIGHT" },
    { 0, 0, -15, "WEIGHTV" },
    { 0, 0, -15, "RTP" },
    { 0, 0, -15, "CPY" },
    { 0, 0, -15, "DRAW" },
    { 0, 0, -15, "SHADOW" },
    { 0, 0, -15, "MODE" },
    { 0, 280, 80, "GIBU" },
    { 0, 0, -15, "GIBD" },
    { 0, 0, -30, "LOAD" },
    { 0, 0, -30, "TV" },
};

/* Corners of one side of the view frustum. */
// GLOBAL: ABH 0x6a2ea00
VTX3 g_frustumVerts[4];

/* Start of the frame and of the second half of the timers (12 on). */
// GLOBAL: ABH 0x6a2eae4
int g_profStart;

// GLOBAL: ABH 0x6a2eb30
int g_profFrame;

/* The timers, under "TIMERS" on the debug panel. */
// FUNCTION: ABH 0x42cf80
void ProfDraw(void)
{
    int i;
    int x;
    int y;
    TIMER *t;

    DebugTitle("TIMERS");
    for (i = 0; i < 25; i++) {
        t = &g_timers[i];
        if (t->x > 0)
            x = t->x;
        else
            x -= t->x;
        if (t->dy > 0)
            y = g_unk716346C;
        else
            y -= t->dy;
        sprintf(g_tmpStr, "%s %d", t->name, t->time);
        TextDraw(0, g_tmpStr, (float)x, (float)y);
    }
}

// FUNCTION: ABH 0x42d0a0
void Unk42D0A0(void)
{
}

/* Render state for drawing mesh m in flat green. No callers. */
// FUNCTION: ABH 0x42d0d0
void DebugShadowMesh(MESH *m)
{
    ShaderSet(0x205, m->fmt, m->verts);
    ShaderSetKC(1.0f, g_unk520E28);
}

// FUNCTION: ABH 0x42d140
void ProfReset(void)
{
    int i;

    for (i = 0; i < 25; i++)
        g_timers[i].time = 0;
    g_profStart = TimerMicroseconds();
}

// FUNCTION: ABH 0x42d1c0
void ProfFrame(void)
{
    g_profFrame = TimerMicroseconds();
}

/* Adds the time since the last mark to timer n; timers 0..11 measure
   from g_profStart, the rest from g_profFrame. */
// FUNCTION: ABH 0x42d210
unsigned int ProfMark(int n)
{
    unsigned int dt;
    int now;
    int *last;

    if (n <= 11)
        last = &g_profStart;
    else
        last = &g_profFrame;
    now = TimerMicroseconds();
    dt = now - *last;
    *last = now;
    g_timers[n].time += dt;
    if (n == 16 && dt > 100)
        n++;
    return dt;
}

/* No callers. */
// FUNCTION: ABH 0x42d2d0
void ProfAdd(int n, int t)
{
    g_timers[n].time += t;
}

/* Hit mesh hh placed by m: its triangles in red and their normals in
   blue. */
// FUNCTION: ABH 0x42d330
void DebugDrawHitMesh(HIER_HIT *hh, float *m)
{
    HIT_TRI *tri;
    float mat[16];
    int i;
    VEC3 *a;
    VEC3 *b;
    VEC3 *c;
    VEC3 n;
    VEC3 ctr;

    MatMul(g_viewMatrix, m, mat);
    GlLoadMatrix(mat);
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, g_unk520E18);
    for (i = 0; i < hh->triCount; i++) {
        tri = &hh->tris[i];
        a = &hh->verts[tri->v[0]];
        b = &hh->verts[tri->v[1]];
        c = &hh->verts[tri->v[2]];
        glBegin(GL_LINE_LOOP);
        glVertex3f(a->x, a->y, a->z);
        glVertex3f(b->x, b->y, b->z);
        glVertex3f(c->x, c->y, c->z);
        glEnd();
    }
    ShaderSetKC(1.0f, g_unk520E38);
    for (i = 0; i < hh->triCount; i++) {
        tri = &hh->tris[i];
        a = &hh->verts[tri->v[0]];
        b = &hh->verts[tri->v[1]];
        c = &hh->verts[tri->v[2]];
        TriNormal(a, b, c, &n);
        TriCentroid(a, b, c, &ctr);
        glBegin(GL_LINES);
        glVertex3f(ctr.x, ctr.y, ctr.z);
        glVertex3f(n.x * 0.1f + ctr.x, n.y * 0.1f + ctr.y, n.z * 0.1f + ctr.z);
        glEnd();
    }
}

/* n / 3 red triangles, each given as a corner and the two edges from it.
   No callers. */
// FUNCTION: ABH 0x42d670
void DebugDrawTris(int n, VEC3 *v)
{
    int i;
    VEC3 *base;

    GlLoadMatrix(g_viewMatrix);
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, g_unk520E18);
    for (i = 0; i < n; i += 3) {
        glBegin(GL_LINE_LOOP);
        glVertex3f(v->x, v->y, v->z);
        base = v;
        v++;
        glVertex3f(base->x + v->x, base->y + v->y, base->z + v->z);
        v++;
        glVertex3f(base->x + v->x, base->y + v->y, base->z + v->z);
        v++;
        glEnd();
    }
}

/* One such triangle in cyan. No callers. */
// FUNCTION: ABH 0x42d830
void DebugDrawTriEdges(VEC3 *v)
{
    VEC3 *base;

    GlLoadMatrix(g_viewMatrix);
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, g_unk520E68);
    glBegin(GL_LINE_LOOP);
    glVertex3f(v->x, v->y, v->z);
    base = v;
    v++;
    glVertex3f(base->x + v->x, base->y + v->y, base->z + v->z);
    v++;
    glVertex3f(base->x + v->x, base->y + v->y, base->z + v->z);
    v++;
    glEnd();
}

/* A cyan triangle given by its three corners. No callers. */
// FUNCTION: ABH 0x42d9c0
void DebugDrawTri(VEC3 *v)
{
    GlLoadMatrix(g_viewMatrix);
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, g_unk520E68);
    glBegin(GL_LINE_LOOP);
    glVertex3f(v->x, v->y, v->z);
    v++;
    glVertex3f(v->x, v->y, v->z);
    v++;
    glVertex3f(v->x, v->y, v->z);
    v++;
    glEnd();
}

/* No callers. */
// FUNCTION: ABH 0x42db00
void DebugDrawLine(VEC3 *a, VEC3 *b, float *color)
{
    GlLoadMatrix(g_viewMatrix);
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, color);
    glBegin(GL_LINES);
    glVertex3f(a->x, a->y, a->z);
    glVertex3f(b->x, b->y, b->z);
    glEnd();
}

/* A blue line from p along 1.1 d. No callers. */
// FUNCTION: ABH 0x42dc00
void DebugDrawRay(VEC3 *p, VEC3 *d)
{
    GlLoadMatrix(g_viewMatrix);
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, g_unk520E38);
    glBegin(GL_LINES);
    glVertex3f(p->x, p->y, p->z);
    glVertex3f(d->x * 1.1f + p->x, d->y * 1.1f + p->y, d->z * 1.1f + p->z);
    glEnd();
}

/* The box b = { x0, y0, z0, x1, y1, z1 }. No callers. */
// FUNCTION: ABH 0x42dd30
void DebugDrawBox(float *b, float *color)
{
    GlLoadMatrix(g_viewMatrix);
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, color);
    glBegin(GL_LINE_LOOP);
    glVertex3f(b[0], b[1], b[2]);
    glVertex3f(b[3], b[1], b[2]);
    glVertex3f(b[3], b[4], b[2]);
    glVertex3f(b[0], b[4], b[2]);
    glVertex3f(b[0], b[1], b[2]);
    glEnd();
    glBegin(GL_LINE_LOOP);
    glVertex3f(b[0], b[1], b[5]);
    glVertex3f(b[3], b[1], b[5]);
    glVertex3f(b[3], b[4], b[5]);
    glVertex3f(b[0], b[4], b[5]);
    glVertex3f(b[0], b[1], b[5]);
    glEnd();
    glBegin(GL_LINES);
    glVertex3f(b[0], b[1], b[2]);
    glVertex3f(b[0], b[1], b[5]);
    glVertex3f(b[3], b[1], b[2]);
    glVertex3f(b[3], b[1], b[5]);
    glVertex3f(b[3], b[4], b[2]);
    glVertex3f(b[3], b[4], b[5]);
    glVertex3f(b[0], b[4], b[2]);
    glVertex3f(b[0], b[4], b[5]);
    glEnd();
}

/* Replaces a NaN or infinity at f by 0, reporting it. */
// FUNCTION: ABH 0x42e140
void FloatFixNaN(float *f)
{
    if (*(unsigned int *)f == 0x7FBFFFFF || *(unsigned int *)f == 0xFF800000
        || *(unsigned int *)f == 0x7F800000) {
        DebugPrintf("QNAN");
        *f = 0;
    }
}

/* The camera path in red, a unit below the keys, from 100 keys behind
   the camera to 1000 ahead. color is not used. */
// FUNCTION: ABH 0x42e1c0
void DebugDrawCamPath(CAMERA *cam, unsigned int color)
{
    int i;
    int lo;
    int hi;
    VEC3 v;
    CAMKEY *p;

    GlLoadMatrix(g_viewMatrix);
    lo = (int)(cam->time - 100.0f);
    hi = (int)(cam->time + 1000.0f);
    if (lo < 0)
        lo = 0;
    if (hi >= cam->maxTime)
        hi = (int)(cam->maxTime - 2.0f);
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, g_unk520E18);
    glBegin(GL_LINE_STRIP);
    for (i = lo; i < hi; i++) {
        p = &cam->path[i];
        v.x = p->pos.x;
        v.y = p->pos.y - 1.0f;
        v.z = p->pos.z;
        glVertex3f(v.x, v.y, v.z);
    }
    glEnd();
}

/* The view frustum from 1 to 10 units out: the left and right sides in
   translucent red, top and bottom in blue. cam and color are not used. */
// FUNCTION: ABH 0x42e350
void DebugDrawFrustum(CAMERA *cam, unsigned int color)
{
    float sx;
    float sy;
    float nearD;
    float farD;
    VTX3 *vp;
    float r;
    float g;
    float b;
    float a;
    int i;

    GlLoadMatrix(g_viewMatrix);
    ShaderSet(0x604, 3, g_frustumVerts);
    r = 1.0f;
    g = 0;
    b = 0;
    a = 0.5f;
    for (i = 0; i < 4; i++) {
        g_frustumVerts[i].color[0] = r;
        g_frustumVerts[i].color[1] = g;
        g_frustumVerts[i].color[2] = b;
        g_frustumVerts[i].color[3] = a;
    }
    sx = FastSin(CamFocalToFovX(g_focalX) * 0.5f);
    sy = FastSin(CamFocalToFovY(g_focalY) * 0.5f);
    nearD = 1.0f;
    farD = 10.0f;

    vp = &g_frustumVerts[0];
    vp->pos.x = nearD * sx;
    vp->pos.y = nearD * sy;
    vp->pos.z = nearD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[1];
    vp->pos.x = nearD * sx;
    vp->pos.y = -nearD * sy;
    vp->pos.z = nearD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[2];
    vp->pos.x = farD * sx;
    vp->pos.y = farD * sy;
    vp->pos.z = farD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[3];
    vp->pos.x = farD * sx;
    vp->pos.y = -farD * sy;
    vp->pos.z = farD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    ShaderDrawStrip(4);

    vp = &g_frustumVerts[0];
    vp->pos.x = -nearD * sx;
    vp->pos.y = nearD * sy;
    vp->pos.z = nearD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[1];
    vp->pos.x = -nearD * sx;
    vp->pos.y = -nearD * sy;
    vp->pos.z = nearD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[2];
    vp->pos.x = -farD * sx;
    vp->pos.y = farD * sy;
    vp->pos.z = farD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[3];
    vp->pos.x = -farD * sx;
    vp->pos.y = -farD * sy;
    vp->pos.z = farD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    ShaderDrawStrip(4);

    r = 0;
    g = 0;
    b = 1.0f;
    a = 0.5f;
    for (i = 0; i < 4; i++) {
        g_frustumVerts[i].color[0] = r;
        g_frustumVerts[i].color[1] = g;
        g_frustumVerts[i].color[2] = b;
        g_frustumVerts[i].color[3] = a;
    }

    vp = &g_frustumVerts[0];
    vp->pos.x = nearD * sx;
    vp->pos.y = nearD * sy;
    vp->pos.z = nearD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[1];
    vp->pos.x = -nearD * sx;
    vp->pos.y = nearD * sy;
    vp->pos.z = nearD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[2];
    vp->pos.x = farD * sx;
    vp->pos.y = farD * sy;
    vp->pos.z = farD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[3];
    vp->pos.x = -farD * sx;
    vp->pos.y = farD * sy;
    vp->pos.z = farD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    ShaderDrawStrip(4);

    vp = &g_frustumVerts[0];
    vp->pos.x = nearD * sx;
    vp->pos.y = -nearD * sy;
    vp->pos.z = nearD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[1];
    vp->pos.x = -nearD * sx;
    vp->pos.y = -nearD * sy;
    vp->pos.z = nearD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[2];
    vp->pos.x = farD * sx;
    vp->pos.y = -farD * sy;
    vp->pos.z = farD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    vp = &g_frustumVerts[3];
    vp->pos.x = -farD * sx;
    vp->pos.y = -farD * sy;
    vp->pos.z = farD;
    MatTransform(&vp->pos, g_unk7163774, &vp->pos);
    ShaderDrawStrip(4);
}

/* With debug flag 4: a creature's bounding spheres (white, and blue for
   the second radius), or a prop's collision mesh. */
// FUNCTION: ABH 0x42e9f0
void DebugDrawActor(ACTOR *a)
{
    int i;
    BODY *body;
    ACTOR_INST *inst;
    BONE_SPHERE *s;
    VEC3 color;

    color.x = 1.0f;
    color.y = 1.0f;
    color.z = 1.0f;
    if (g_debugFlags & 0x10) {
        switch (a->unk014) {
        case 0x10000:
            body = a->body;
            DebugSphere(&body->skel->pos, body->coll.radius, &color);
            DebugSphere(&body->skel->pos, body->coll.unk08, (VEC3 *)g_unk520E38);
            if (!body->coll.ready)
                BodyCollUpdate(&body->coll);
            for (i = 0; i < body->coll.count; i++)
                s = &body->coll.spheres[i];
            break;
        case 0x20000:
            inst = &a->inst;
            DebugDrawHitMesh(&inst->model->hit, inst->matrix);
            break;
        }
    }
}

/* A small sphere on every bone: red, with bones 20, 21 and 22 white,
   green and blue. */
// FUNCTION: ABH 0x42eb70
void DebugDrawBones(BODY *body)
{
    int i;
    VEC3 color;

    for (i = 0; i < body->meshes[0]->bones; i++) {
        if (i == 20) {
            color.x = 1.0f;
            color.y = 1.0f;
            color.z = 1.0f;
        } else if (i == 22) {
            color.x = 0;
            color.y = 0;
            color.z = 1.0f;
        } else if (i == 21) {
            color.x = 0;
            color.y = 1.0f;
            color.z = 0;
        } else {
            color.x = 1.0f;
            color.y = 0;
            color.z = 0;
        }
        DebugSphere((VEC3 *)&body->skel->bones[i][12], 0.025f, &color);
    }
}

/* Toggles debug flag bit (0..31). */
// FUNCTION: ABH 0x42ec90
void DebugFlagToggle(int bit)
{
    unsigned int mask;

    if (bit > 31)
        return;
    mask = 1 << bit;
    if (g_debugFlags & mask)
        g_debugFlags &= ~mask;
    else
        g_debugFlags |= mask;
}

/* Labels a creature that has no parent with its animation state, and a
   prop with its spawn id. */
// FUNCTION: ABH 0x42ed20
void DebugLabelActor(ACTOR *a)
{
    BODY *body;

    if (a->unk014 == 0x10000) {
        body = a->body;
        if (!a->parent)
            DebugLabelBody(body);
    }
    if (a->unk014 == 0x20000)
        DebugLabel(a, "");
}

/* text centred on a's position on screen and, below it, its spawn id and
   record name, or LOCAL for an actor that was not spawned from a record.
   Nothing for an actor without an id. */
// FUNCTION: ABH 0x42edb0
void DebugLabel(ACTOR *a, char *text)
{
    VEC3 s;

    if (!a->unk00C)
        return;
    CamWorldToScreen(&a->pos, &s);
    if (s.z > 0.0f) {
        TextDraw(TEXT_CENTER, text, s.x, s.y);
        if (a->def)
            sprintf(g_tmpStr, "%d %s", a->unk00C, a->def->name);
        else
            sprintf(g_tmpStr, "LOCAL");
        TextDraw(TEXT_CENTER, g_tmpStr, s.x, s.y - 12.0f);
    }
}

/* Labels a creature with its animation frame (and blend). The AI state's
   name is written first, then overwritten. */
// FUNCTION: ABH 0x42eec0
void DebugLabelBody(BODY *body)
{
    char buf[64];
    AI_CTRL *ai;
    VEC3 color;
    AI_ANIM *anim;

    color.x = 1.0f;
    color.y = 0;
    color.z = 1.0f;
    ai = &body->ai;
    switch (ai->state) {
    case 0x300:
        sprintf(buf, "ATTACK");
        break;
    case 0x502:
        sprintf(buf, "HUNT");
        break;
    case 0x200:
        sprintf(buf, "WAIT");
        break;
    case 0x207:
        sprintf(buf, "NOTICE");
        break;
    case 0x20A:
        sprintf(buf, "PREATTACK");
        break;
    case 0x20B:
        sprintf(buf, "POSTATTACK");
        break;
    case 0x20C:
        sprintf(buf, "WAIT LOCKDOWN");
        break;
    case 0x204:
        sprintf(buf, "WAIT TO OPEN");
        break;
    case 0x206:
        sprintf(buf, "FLINCH");
        break;
    case 0x40A:
        sprintf(buf, "SPLINE ENTRANCE");
        break;
    case 0x408:
        sprintf(buf, "SPLINE RUN ATTACK");
        break;
    default:
        sprintf(buf, "0x%04X", body->ai.state);
        break;
    }
    anim = &ai->anim;
    if (anim->blending)
        sprintf(buf, "I %.2f %.2f", anim->blend, anim->frame);
    else
        sprintf(buf, "%.2f", anim->frame);
    DebugLabel(body->actor, buf);
}

/* A wireframe sphere (debug model 0) of radius size at pos. */
// FUNCTION: ABH 0x42f1e0
void DebugSphere(VEC3 *pos, float size, VEC3 *color)
{
    MODEL *model;
    float m[16];
    float mv[16];

    model = ModelGetDebug(0);
    MatIdentity(m);
    MatScale(m, size, size, size);
    m[12] = pos->x;
    m[13] = pos->y;
    m[14] = pos->z;
    MatMul(g_viewMatrix, m, mv);
    GlLoadMatrix(mv);
    ShaderSet(0x205, 0, model->verts);
    ShaderSetKC(1.0f, &color->x);
    MeshDrawWire((MESH *)model);
}

/* A heading on the debug panel, whose next row is g_unk716346C. */
// FUNCTION: ABH 0x42f2e0
void DebugTitle(char *title)
{
    g_unk716346C += 5;
    TextDraw(0, title, 10.0f, (float)g_unk716346C);
    g_unk716346C += 15;
}

/* An indented line on the debug panel. */
// FUNCTION: ABH 0x42f360
void DebugLine(char *line)
{
    TextDraw(0, line, 20.0f, (float)g_unk716346C);
    g_unk716346C += 15;
}

/* Shows text as the console message for 300 frames. */
// FUNCTION: ABH 0x42f3d0
void ConsolePrint(char *text)
{
    strcpy(g_unk7163470, text);
    g_unk7163570 = 300;
}

/* Scene path rec as a line through its keys, with a cross-bar every
   20 keys. */
// FUNCTION: ABH 0x42f430
void DebugDrawPath(SCENE_REC *rec, float *color)
{
    int i;
    int start;
    int end;
    PATH_KEY *k;
    PATH_KEY *prev;
    VEC3 d;
    VEC3 n;

    start = rec->unk4C;
    end = rec->unk4C + rec->count;
    k = SceneGetDataB(rec->name);
    if (!k)
        return;
    GlSetState(0x205);
    ShaderUse(5);
    ShaderSetKC(1.0f, color);
    glBegin(GL_LINE_STRIP);
    for (i = start; i < end; i++) {
        if (i % 20 == 1) {
            prev = k - 1;
            d.x = k->pos.x - prev->pos.x;
            d.y = k->pos.y - prev->pos.y;
            d.z = k->pos.z - prev->pos.z;
            VecCross(&n, &d, (VEC3 *)g_axisY);
            glVertex3f(n.x + k->pos.x - d.x, n.y + k->pos.y - d.y, n.z + k->pos.z - d.z);
            glVertex3f(k->pos.x - n.x - d.x, k->pos.y - n.y - d.y, k->pos.z - n.z - d.z);
            glVertex3f(k->pos.x, k->pos.y, k->pos.z);
            glVertex3f(n.x + k->pos.x - d.x, n.y + k->pos.y - d.y, n.z + k->pos.z - d.z);
            glVertex3f(k->pos.x, k->pos.y, k->pos.z);
        } else {
            glVertex3f(k->pos.x, k->pos.y, k->pos.z);
        }
        k++;
    }
    glEnd();
}

/* The mission time and, for each player, the session and game times and
   the continues, as minutes:seconds.frames. */
// FUNCTION: ABH 0x42f710
void DebugDrawTimes(void)
{
    PLAYER *p;
    float x;
    float y;
    int i;
    int min;
    int sec;
    int t;
    float dy;

    dy = 20.0f;
    t = g_missionTime;
    sec = t / 60;
    min = sec / 60;
    t %= 60;
    sec %= 60;
    sprintf(g_tmpStr, "%02d:%02d.%02d", min, sec, t);
    TextDraw(0, g_tmpStr, 350.0f, 100.0f);
    for (i = 0; i < 2; i++) {
        p = &g_players[i];
        if (i == 0)
            x = 20.0f;
        else
            x = 650.0f;
        y = 150.0f;
        t = p->statsSession[0];
        sec = t / 60;
        min = sec / 60;
        t %= 60;
        sec %= 60;
        sprintf(g_tmpStr, "%02d:%02d.%02d", min, sec, t);
        TextDraw(0, g_tmpStr, x, y);
        y += dy;
        t = p->stats[0];
        sec = t / 60;
        min = sec / 60;
        t %= 60;
        sec %= 60;
        sprintf(g_tmpStr, "%02d:%02d.%02d", min, sec, t);
        TextDraw(0, g_tmpStr, x, y);
        y += dy;
        sprintf(g_tmpStr, "CONT %d", p->credits);
        TextDraw(0, g_tmpStr, x, y);
        y += dy;
    }
}

/* Opens cheat-code entry for every player holding buttons 0x60, unless
   g_unk7163904 is set, and runs it for up to 600 passes. */
// FUNCTION: ABH 0x42f9d0
void CheatEntry(void)
{
    int i;

    memset(&g_cheats, 0, sizeof(g_cheats));
    if (g_unk7163904)
        return;
    for (i = 0; i < g_numPlayers; i++) {
        if (g_input[i].held[0] == 0x60)
            g_cheats.entering[i] = 1;
    }
    g_cheats.timer = 600;
    while (CheatActive() && g_cheats.timer > 0) {
        CheatDraw();
        g_cheats.timer--;
    }
}

/* The three digits of player i's code, coloured by button, the one being
   entered blinking. */
// FUNCTION: ABH 0x42fac0
void CheatDrawCode(unsigned int code, float x, float y, int i)
{
    int *blink;
    int digits;
    int k;
    unsigned char b;
    unsigned char hi;
    char lo;
    unsigned int color;

    blink = &g_cheats.blink[i];
    digits = g_cheats.digits[i];
    for (k = 0; k < 3; k++) {
        b = (code >> (k * 8)) & 0xFF;
        hi = b >> 4;
        lo = b & 0xF;
        switch (hi) {
        case 0:
            color = 0xFF888888;
            break;
        case 1:
            color = 0xFFFF0000;
            break;
        case 2:
            color = 0xFF0000FF;
            break;
        case 3:
            color = 0xFFFFFF00;
            break;
        default:
            color = 0xFF00FF00;
            break;
        }
        if (k == digits && (*blink & 0x20))
            color = 0;
        TextGlyphCentered(0, lo + '0', x + 10.0f, y + 10.0f, 1.0f, color);
        x += 20.0f;
    }
    (*blink)++;
}

/* Player i's code entry: the held direction picks a digit, a press of
   one of three buttons enters it; after three digits the code is
   checked. */
// FUNCTION: ABH 0x42fc80
void CheatInput(CHEATS *c, INPUT_STATE *in, PLAYER *p, int i)
{
    unsigned char hi;
    unsigned char lo;
    unsigned int mask;
    int n;
    unsigned int code;
    int invalid;

    hi = 0;
    lo = 0;
    n = c->digits[i];
    if (n > 2)
        return;
    if (in->held[0] & 1)
        lo = 1;
    if (in->held[0] & 2)
        lo = 3;
    if (in->held[0] & 4)
        lo = 4;
    if (in->held[0] & 8)
        lo = 2;
    if ((in->pressed[0] & 0xF) || (in->released[0] & 0xF))
        c->blink[i] = 0;
    if (in->pressed[0] & 0x10) {
        hi = 1;
        c->digits[i]++;
    }
    if (in->pressed[0] & 0x20) {
        hi = 2;
        c->digits[i]++;
    }
    if (in->pressed[0] & 0x40) {
        hi = 3;
        c->digits[i]++;
    }
    mask = 0xFF;
    mask <<= n * 8;
    c->code[i] &= ~mask;
    mask = hi << 4 | lo;
    mask <<= n * 8;
    c->code[i] |= mask;
    if (c->digits[i] > 2) {
        invalid = 0;
        code = c->code[i];
        c->msgTimer[i] = 60;
        c->entering[i]--;
        switch (code) {
        case 0x323232:
            c->superfly = 1;
            sprintf(c->msg[i], "SUPERFLY");
            break;
        case 0x131211:
            c->anime = 1;
            sprintf(c->msg[i], "ANIME");
            break;
        case 0x232221:
            c->cabesa = 1;
            sprintf(c->msg[i], "CABESA");
            break;
        case 0x333231:
            c->cabesaGrande = 1;
            sprintf(c->msg[i], "CABESA GRANDE");
            break;
        case 0x131411:
            c->smallCode = 1;
            sprintf(c->msg[i], "SMALL");
            break;
        case 0x232421:
            c->teensy = 2;
            sprintf(c->msg[i], "TEENSY");
            break;
        default:
            invalid = 1;
            c->entering[i] = 0;
            sprintf(c->msg[i], "INVALID CODE");
            break;
        }
    }
}

/* One pass of code entry: a box per player who is entering a code or
   whose result is still shown. */
// FUNCTION: ABH 0x430100
int CheatDraw(void)
{
    CHEATS *c;
    int i;
    float x;
    float y;
    PLAYER *p;
    char buf[256];

    c = &g_cheats;
    for (i = 0; i < 4; i++) {
        p = &g_players[i];
        x = p->x - 70.0f;
        y = 200.0f;
        if (c->entering[i] > 0 || c->msgTimer[i] > 0) {
            CheatInput(c, &g_input[i], p, i);
            DrawBorderRect(x, y, x + 140.0f, y + 80.0f, 0x4400, 0x88000000, 3.0f);
            sprintf(buf, "A:BH DEBUG");
            TextColor(0xFF008800);
            TextDraw(0, buf, x + 10.0f, y + 10.0f);
            CheatDrawCode(c->code[i], x + 10.0f, y + 30.0f, i);
            if (c->msgTimer[i] > 0) {
                c->msgTimer[i]--;
                TextDraw(0, c->msg[i], x + 10.0f, y + 56.0f);
            }
        }
    }
    TextColor(0xFFFFFFFF);
    return 0;
}

/* Whether any player is entering a code or has a result showing. */
// FUNCTION: ABH 0x430340
int CheatActive(void)
{
    int active;
    int i;

    active = 0;
    for (i = 0; i < 4; i++) {
        if (g_cheats.entering[i] > 0)
            active = 1;
        if (g_cheats.msgTimer[i] > 0)
            active = 1;
    }
    return active;
}
