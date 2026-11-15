/* Collision: the player's shot traced against the level, the actors and the
 * effects; ray tests against triangles, strips, spheres, boxes and planes;
 * the collision grid walk of a level chunk; and the bone spheres of a
 * creature body. */

#include "abh.h"
#include <math.h>
#include <string.h>

/* Vector macros of the triangle tests (Moller and Trumbore). */
#define CROSS(dest, v1, v2) \
    dest[0] = v1[1] * v2[2] - v1[2] * v2[1]; \
    dest[1] = v1[2] * v2[0] - v1[0] * v2[2]; \
    dest[2] = v1[0] * v2[1] - v1[1] * v2[0];
#define DOT(v1, v2) (v1[0] * v2[0] + v1[1] * v2[1] + v1[2] * v2[2])
#define SUB(dest, v1, v2) \
    dest[0] = v1[0] - v2[0]; \
    dest[1] = v1[1] - v2[1]; \
    dest[2] = v1[2] - v2[2];

#define EPSILON 0.000001

/* Traces the ray origin + dir into hit: the level, then every actor that
 * takes shots, then the effects. Nonzero if something was hit. */
// FUNCTION: ABH 0x427470
int CollTrace(PLAYER *p, HIT *hit, VEC3 *origin, VEC3 *dir)
{
    ProfFrame();
    hit->origin.x = origin->x;
    hit->origin.y = origin->y;
    hit->origin.z = origin->z;
    hit->dir.x = dir->x;
    hit->dir.y = dir->y;
    hit->dir.z = dir->z;
    ChunkTrace(p, hit);
    CollActors(p, hit);
    EffectsHitTest((int)p, hit);
    ProfMark(0xC);
    if (hit->kind)
        return 1;
    return 0;
}

/* Ray against a triangle given as a vertex and two edges; t, u and v are
 * the distance along the ray and the barycentric place of the hit. */
// FUNCTION: ABH 0x427560
int RayTriEdges(float *orig, float *dir, float *vert0, float *edge1, float *edge2, float *t, float *u, float *v)
{
    float tvec[3], pvec[3], qvec[3];
    float det, inv_det;

    CROSS(pvec, dir, edge2);
    det = DOT(edge1, pvec);
    if (det > -EPSILON && det < EPSILON)
        return 0;
    inv_det = 1.0f / det;
    SUB(tvec, orig, vert0);
    *u = DOT(tvec, pvec) * inv_det;
    if (*u < 0.0 || *u > 1.0)
        return 0;
    CROSS(qvec, tvec, edge1);
    *v = DOT(dir, qvec) * inv_det;
    if (*v < 0.0 || *u + *v > 1.0)
        return 0;
    *t = DOT(edge2, qvec) * inv_det;
    return 1;
}

/* onShot of a creature: the shot against its bounding sphere, then its hit
 * mesh posed on the skeleton; the part hit comes from the vertex. */
// FUNCTION: ABH 0x4277f0
int ActorShotBody(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY_COLL *c;
    BODY *b;
    float m[16];
    MESH_VERT *verts;

    b = a->body;
    c = &b->coll;
    if (!SegSphere(&p->gunPos, &p->aimEnd, &b->skel->pos, b->coll.radius))
        return 0;
    if (!b->shadow) {
        hit->actor = a;
        hit->part = 0;
        return 1;
    }
    SkinUpdateRigid(b, b->shadow);
    MatIdentity(m);
    if (MeshShot(b->shadow, m, hit, p)) {
        verts = b->shadow->verts;
        hit->actor = a;
        hit->part = verts[hit->part].tangent.x;
        return 1;
    }
    return 0;
}

/* Moves the vertices of a hit mesh by m into w. */
// FUNCTION: ABH 0x427960
void HitMeshMove(HIER_HIT *hh, float *m, HIT_WORK *w)
{
    int i;
    VEC3 *out;

    for (i = 0; i < hh->vertCount; i++) {
        out = &w->verts[i];
        MatTransform(&hh->verts[i], m, out);
    }
}

/* The player's shot against a hit mesh moved into w. */
// FUNCTION: ABH 0x427a00
int HitMeshShot(PLAYER *p, HIT_WORK *w, HIER_HIT *hh, VEC3 *dir, HIT *hit)
{
    int i;
    float t, u, v;
    VEC3 n;
    float d;
    HIT_TRI *tri;

    for (i = 0; i < hh->triCount; i++) {
        tri = &hh->tris[i];
        if (RayTri(&p->gunPos, dir, &w->verts[tri->v[0]], &w->verts[tri->v[1]], &w->verts[tri->v[2]], &t, &u, &v)) {
            TriNormal(&w->verts[tri->v[0]], &w->verts[tri->v[1]], &w->verts[tri->v[2]], &n);
            d = VecDot(&n.x, &dir->x);
            if (d <= 0.0f) {
                hit->pos.x = t * dir->x + p->gunPos.x;
                hit->pos.y = t * dir->y + p->gunPos.y;
                hit->pos.z = t * dir->z + p->gunPos.z;
                hit->actor = (ACTOR *)hh;
                hit->part = i;
                memcpy(&hit->normal, &n, sizeof(VEC3));
                return 1;
            }
        }
    }
    return 0;
}

/* onShot of a prop: the shot against its model's hit mesh. */
// FUNCTION: ABH 0x427bf0
int ActorShotModel(ACTOR *a, PLAYER *p, HIT *hit)
{
    ACTOR_INST *in;
    HIT_WORK *w;
    VEC3 dir;

    in = &a->inst;
    w = &in->work;
    HitMeshMove(&in->model->hit, in->matrix, w);
    dir.x = p->aimEnd.x - p->gunPos.x;
    dir.y = p->aimEnd.y - p->gunPos.y;
    dir.z = p->aimEnd.z - p->gunPos.z;
    if (HitMeshShot(p, w, &in->model->hit, &dir, hit)) {
        hit->actor = a;
        return 1;
    }
    return 0;
}

/* The shot against every actor nearer than the hit so far. */
// FUNCTION: ABH 0x427d00
int CollActors(PLAYER *p, HIT *hit)
{
    ACTOR *a;

    a = ActorFirst();
    while (a) {
        if (a->unk04C && a->onShot && a->viewPos.z < hit->dist && a->onShot(a, p, hit)) {
            if (hit->actor != a && hit->actor)
                DebugPrintf("OOPS");
            hit->dist = a->viewPos.z;
            hit->kind = 2;
        }
        a = ActorNext(a);
    }
    return 0;
}

// FUNCTION: ABH 0x427e10
int Unk427E10(int a, int b)
{
    return 0;
}

// FUNCTION: ABH 0x427e50
float Sq(float x)
{
    return x * x;
}

/* Does the line through p1 and p2 meet the sphere at sc of radius r? */
// FUNCTION: ABH 0x427e90
int RaySphere(VEC3 *p1, VEC3 *p2, VEC3 *sc, float r)
{
    float a, b, c;
    float bb4ac;

    a = Sq(p2->x - p1->x) + Sq(p2->y - p1->y) + Sq(p2->z - p1->z);
    b = 2 * ((p2->x - p1->x) * (p1->x - sc->x) + (p2->y - p1->y) * (p1->y - sc->y) + (p2->z - p1->z) * (p1->z - sc->z));
    c = Sq(sc->x) + Sq(sc->y) + Sq(sc->z) + Sq(p1->x) + Sq(p1->y) + Sq(p1->z) - 2 * (sc->x * p1->x + sc->y * p1->y + sc->z * p1->z) - Sq(r);
    bb4ac = b * b - 4 * a * c;
    if (bb4ac < 0.0)
        return 0;
    return 1;
}

/* Does the segment p1..p2 meet the sphere, its nearest point to the centre
 * lying on the segment? */
// FUNCTION: ABH 0x4280a0
int SegSphere(VEC3 *p1, VEC3 *p2, VEC3 *sc, float r)
{
    float u, d, n;

    n = (sc->x - p1->x) * (p2->x - p1->x) + (sc->y - p1->y) * (p2->y - p1->y) + (sc->z - p1->z) * (p2->z - p1->z);
    d = (p2->x - p1->x) * (p2->x - p1->x) + (p2->y - p1->y) * (p2->y - p1->y) + (p2->z - p1->z) * (p2->z - p1->z);
    if (d == 0.0f)
        return 0;
    u = n / d;
    if (u < 0.0f || u > 1.0f)
        return 0;
    return RaySphere(p1, p2, sc, r);
}

/* Do two bodies' bone spheres touch? Each remembers the other's sphere. */
// FUNCTION: ABH 0x428210
int BodyCollOverlap(BODY_COLL *a, BODY_COLL *b)
{
    int i, j;
    BONE_SPHERE *sa, *sb;
    float d;

    for (i = 0; i < a->count; i++) {
        sa = &a->spheres[i];
        for (j = 0; j < b->count; j++) {
            sb = &b->spheres[j];
            d = VecDistSq(&sa->pos, &sb->pos);
            if (sa->radiusSq + sb->radiusSq >= d) {
                a->unk0C = j;
                b->unk0C = i;
                return 1;
            }
        }
    }
    return 0;
}

/* Moves the bone spheres onto the posed skeleton. */
// FUNCTION: ABH 0x428330
void BodyCollUpdate(BODY_COLL *c)
{
    int i;
    BONE_SPHERE *s;

    for (i = 0; i < c->count; i++) {
        s = &c->spheres[i];
        MatTransform(&s->ofs, s->matrix, &s->pos);
    }
    c->ready = 1;
}

/* Marks every creature's bone spheres stale. */
// FUNCTION: ABH 0x4283d0
void BodyCollResetAll(void)
{
    ACTOR *a;
    BODY *b;
    BODY_COLL *c;

    a = ActorFirst();
    while (a) {
        if (a->unk014 == 0x10000) {
            b = a->body;
            c = &b->coll;
            c->ready = 0;
        }
        a = ActorNext(a);
    }
}

/* Sets up a body's bounding sphere and its bone spheres from the mesh. */
// FUNCTION: ABH 0x428460
void BodyCollInit(BODY *body, float radius)
{
    BODY_COLL *c;
    BONE_SPHERE *s;
    MESH *mesh;
    int i;

    mesh = body->meshes[0];
    c = &body->coll;
    c->radius = radius;
    c->radiusSq = c->radius * c->radius;
    c->count = mesh->sphereCount;
    c->spheres = PoolAlloc(2, c->count * sizeof(BONE_SPHERE));
    for (i = 0; i < c->count; i++) {
        s = &c->spheres[i];
        s->ofs.x = mesh->spheres[i].ofs.x;
        s->ofs.y = mesh->spheres[i].ofs.y;
        s->ofs.z = mesh->spheres[i].ofs.z;
        s->radius = mesh->spheres[i].radius;
        s->bone = mesh->spheres[i].bone;
        s->matrix = body->skel->bones[s->bone];
        s->radiusSq = s->radius * s->radius;
    }
}

/* Is p inside the cone? */
// FUNCTION: ABH 0x428610
int ConeHasPoint(VEC3 *p, CONE *c)
{
    VEC3 v;
    float d, d2, cos2, len2;

    v.x = p->x - c->apex.x;
    v.y = p->y - c->apex.y;
    v.z = p->z - c->apex.z;
    len2 = v.x * v.x + v.y * v.y + v.z * v.z;
    d = VecDot(&v.x, &c->axis.x);
    d2 = d * d;
    cos2 = c->cos * c->cos;
    if (len2 * cos2 <= d2 && d > 0.0f)
        return 1;
    return 0;
}

/* Does the sphere at p of radius r reach into the cone? */
// FUNCTION: ABH 0x428710
int ConeHasSphere(VEC3 *p, CONE *c, float r)
{
    VEC3 v;
    float r2, cos2, len2, d, d2, s, t, f;

    v.x = p->x - c->apex.x;
    v.y = p->y - c->apex.y;
    v.z = p->z - c->apex.z;
    r2 = r * r;
    len2 = v.x * v.x + v.y * v.y + v.z * v.z;
    if (len2 <= r2)
        return 1;
    d = VecDot(&v.x, &c->axis.x);
    d2 = d * d;
    cos2 = c->cos * c->cos;
    if (len2 * cos2 <= d2 && d > 0.0f)
        return 1;
    s = FSqrt(FAbs(len2 - d2));
    t = d * c->cos + s * c->sin;
    f = t * t - len2 + r2;
    if (f >= 0.0f && t >= 0.0f)
        return 1;
    return 0;
}

/* Is p inside the ellipse round c with radii rx and rz (y ignored)? */
// FUNCTION: ABH 0x4288b0
int EllipseHasPoint(VEC3 *p, VEC3 *c, float rx, float rz)
{
    float dx, dz;

    dx = p->x - c->x;
    dz = p->z - c->z;
    if (dx * dx / (rx * rx) + dz * dz / (rz * rz) <= 1.0f)
        return 1;
    return 0;
}

/* Segment orig..orig + dir against the triangle v0, v1, v2. */
// FUNCTION: ABH 0x428950
int RayTri(VEC3 *orig, VEC3 *dir, VEC3 *v0, VEC3 *v1, VEC3 *v2, float *t, float *u, float *v)
{
    VEC3 edge1, edge2, tvec, pvec, qvec;
    float det, inv_det;

    edge1.x = v1->x - v0->x;
    edge1.y = v1->y - v0->y;
    edge1.z = v1->z - v0->z;
    edge2.x = v2->x - v0->x;
    edge2.y = v2->y - v0->y;
    edge2.z = v2->z - v0->z;
    VecCross(&pvec, dir, &edge2);
    det = VecDot(&edge1.x, &pvec.x);
    if (det > -EPSILON && det < EPSILON)
        return 0;
    inv_det = 1.0f / det;
    tvec.x = orig->x - v0->x;
    tvec.y = orig->y - v0->y;
    tvec.z = orig->z - v0->z;
    *u = VecDot(&tvec.x, &pvec.x) * inv_det;
    if (*u < 0.0 || *u > 1.0)
        return 0;
    VecCross(&qvec, &tvec, &edge1);
    *v = VecDot(&dir->x, &qvec.x) * inv_det;
    if (*v < 0.0 || *u + *v > 1.0)
        return 0;
    *t = VecDot(&edge2.x, &qvec.x) * inv_det;
    if (*t < 0.0 || *t > 1.0)
        return 0;
    return 1;
}

/* Is self nearer pos than every other live actor whose sphere holds it? */
// FUNCTION: ABH 0x428ba0
int ActorNearest(ACTOR *self, VEC3 *pos)
{
    ACTOR *a;
    float d;

    a = ActorFirst();
    while (a) {
        if (a != self && !(a->state & 6) && VecDistSq(pos, &a->pos) < a->unk19C) {
            d = VecDistSq(pos, &a->pos);
            if (VecDistSq(&self->pos, &a->pos) > d)
                return 0;
        }
        a = ActorNext(a);
    }
    return 1;
}

/* The player's shot against the triangle strips of a mesh moved by m. */
// FUNCTION: ABH 0x428c90
int MeshShot(MESH *mesh, float *m, HIT *hit, PLAYER *p)
{
    int n;
    int base;
    int count;
    int *sp;
    VEC3 dir;
    float t, u, v;
    VEC3 normal;
    VEC3 a, b, c;
    int stride;
    int k;
    int j;
    int idx;
    float d;
    char *verts;

    switch (mesh->fmt) {
    case 1:
        stride = 0x40;
        break;
    default:
        stride = 0x28;
        break;
    }
    dir.x = p->aimEnd.x - p->gunPos.x;
    dir.y = p->aimEnd.y - p->gunPos.y;
    dir.z = p->aimEnd.z - p->gunPos.z;
    base = 0;
    count = mesh->idxCount;
    sp = mesh->idx;
    verts = (char *)mesh->verts;
    while (count) {
        n = *sp;
        sp++;
        count--;
        j = n;
        idx = base;
        k = 0;
        while (j > 2) {
            MatTransform((VEC3 *)(verts + stride * idx), m, &a);
            MatTransform((VEC3 *)(verts + stride * (idx + 1)), m, &b);
            MatTransform((VEC3 *)(verts + stride * (idx + 2)), m, &c);
            if (RayTri(&p->gunPos, &dir, &a, &b, &c, &t, &u, &v)) {
                if (k & 1)
                    TriNormal(&a, &c, &b, &normal);
                else
                    TriNormal(&a, &b, &c, &normal);
                d = VecDot(&normal.x, &dir.x);
                if (d <= 0.0f) {
                    hit->pos.x = dir.x * t + p->gunPos.x;
                    hit->pos.y = dir.y * t + p->gunPos.y;
                    hit->pos.z = dir.z * t + p->gunPos.z;
                    hit->actor = (ACTOR *)mesh;
                    hit->part = idx;
                    memcpy(&hit->normal, &normal, sizeof(VEC3));
                    return 1;
                }
            }
            k++;
            j--;
            idx++;
        }
        base += n;
    }
    return 0;
}

/* Segment orig..orig + dir against a plane; the crossing into out. */
// FUNCTION: ABH 0x428fa0
int RayPlane(float *plane, VEC3 *orig, VEC3 *dir, VEC3 *out)
{
    float t, den, num;

    den = -dir->x * plane[0] + -dir->y * plane[1] + -dir->z * plane[2];
    if (FAbs(den) < 0.00001f)
        return 0;
    num = plane[0] * orig->x + plane[1] * orig->y + plane[2] * orig->z + plane[3];
    t = num / den;
    if (t < 0.0f || t > 1.0f)
        return 0;
    out->x = t * dir->x + orig->x;
    out->y = t * dir->y + orig->y;
    out->z = t * dir->z + orig->z;
    return 1;
}

/* One face of RayBox: keeps the crossing nearest orig. */
#define RAYBOX_FACE(a, b) \
    if (RayPlane(plane, orig, dir, &p) && p.a >= box[0].a && p.a < box[1].a && p.b >= box[0].b && p.b < box[1].b) { \
        if (!found) { \
            found = 1; \
            out->x = p.x; \
            out->y = p.y; \
            out->z = p.z; \
            best = VecDist(orig, out); \
        } else if (VecDist(orig, &p) < best) { \
            out->x = p.x; \
            out->y = p.y; \
            out->z = p.z; \
            best = VecDist(orig, out); \
        } \
    }

/* Segment orig..orig + dir against the box box[0]..box[1]: 1 if orig is
 * inside, 2 with the nearest face crossing in out, else 0. The x faces
 * test y twice, not y and z. */
// FUNCTION: ABH 0x429100
int RayBox(VEC3 *box, VEC3 *orig, VEC3 *dir, VEC3 *out)
{
    float plane[4];
    VEC3 p;
    int found;
    float best;

    found = 0;
    best = 0.0f;
    if (orig->x >= box[0].x && orig->x < box[1].x && orig->y >= box[0].y && orig->y < box[1].y && orig->z >= box[0].z && orig->z < box[1].z) {
        out->x = orig->x;
        out->y = orig->y;
        out->z = orig->z;
        return 1;
    }
    plane[0] = 0.0f;
    plane[1] = 0.0f;
    plane[2] = 1.0f;
    plane[3] = -box[0].z;
    RAYBOX_FACE(x, y)
    plane[3] = -box[1].z;
    RAYBOX_FACE(x, y)
    plane[0] = 0.0f;
    plane[1] = 1.0f;
    plane[2] = 0.0f;
    plane[3] = -box[0].y;
    RAYBOX_FACE(x, z)
    plane[3] = -box[1].y;
    RAYBOX_FACE(x, z)
    plane[0] = 1.0f;
    plane[1] = 0.0f;
    plane[2] = 0.0f;
    plane[3] = -box[0].x;
    RAYBOX_FACE(y, y)
    plane[3] = -box[1].x;
    RAYBOX_FACE(y, y)
    if (found)
        return 2;
    return 0;
}

/* Steps from cell to the next cell along dir, moving from to the crossing
 * and shortening dir by the step; NULL at the edge of the grid. */
// FUNCTION: ABH 0x429930
GRID_CELL *GridStep(CHUNK_SLOT *s, GRID *g, GRID_CELL *cell, VEC3 *from, VEC3 *dir)
{
    float tx, ty, tz;
    int nx, ny, nz;
    int idx;
    int r;
    GRID_CELL *c;
    VEC3 p;

    if (dir->x > 0.0f) {
        tx = cell->max.x - from->x;
        tx /= dir->x;
        nx = cell->x + 1;
    } else if (dir->x < 0.0f) {
        tx = cell->min.x - from->x;
        tx /= dir->x;
        nx = cell->x - 1;
    } else {
        tx = 9999999.0f;
        nx = cell->x;
    }
    if (dir->y > 0.0f) {
        ty = cell->max.y - from->y;
        ty /= dir->y;
        ny = cell->y + 1;
    } else if (dir->y < 0.0f) {
        ty = cell->min.y - from->y;
        ty /= dir->y;
        ny = cell->y - 1;
    } else {
        ty = 9999999.0f;
        ny = cell->y;
    }
    if (dir->z > 0.0f) {
        tz = cell->max.z - from->z;
        tz /= dir->z;
        nz = cell->z + 1;
    } else if (dir->z < 0.0f) {
        tz = cell->min.z - from->z;
        tz /= dir->z;
        nz = cell->z - 1;
    } else {
        tz = 9999999.0f;
        nz = cell->z;
    }
    if (tz < tx && tz < ty) {
        if (nz < 0 || nz >= g->dim[2])
            return NULL;
        idx = cell->x * g->dim[1] * g->dim[2] + cell->y * g->dim[2] + nz;
    } else if (ty < tx) {
        if (ny < 0 || ny >= g->dim[1])
            return NULL;
        idx = cell->x * g->dim[1] * g->dim[2] + ny * g->dim[2] + cell->z;
    } else {
        if (nx < 0 || nx >= g->dim[0])
            return NULL;
        idx = nx * g->dim[1] * g->dim[2] + cell->y * g->dim[2] + cell->z;
    }
    c = &s->cells[idx];
    r = RayBox(&c->min, from, dir, &p);
    if (r == 0)
        return NULL;
    if (r == 1)
        return NULL;
    dir->x -= p.x - from->x;
    dir->y -= p.y - from->y;
    dir->z -= p.z - from->z;
    from->x = p.x;
    from->y = p.y;
    from->z = p.z;
    return c;
}

/* Traces from..from + dir through a chunk's collision grid, a cell at a
 * time; the first triangle hit into hit and normal. */
// FUNCTION: ABH 0x429d50
int GridTrace(CHUNK_SLOT *s, VEC3 *from, VEC3 *dir, VEC3 *hit, VEC3 *normal)
{
    GRID_CELL *cell;
    GRID *g;
    VEC3 p;
    VEC3 d;
    int x, y, z;
    int idx;
    int r;
    int ret;

    ret = 0;
    g = s->grid;
    r = RayBox(&g->min, from, dir, &p);
    if (r == 0)
        return 0;
    if (r == 1) {
        d.x = dir->x;
        d.y = dir->y;
        d.z = dir->z;
    } else {
        d.x = dir->x - (p.x - from->x);
        d.y = dir->y - (p.y - from->y);
        d.z = dir->z - (p.z - from->z);
    }
    x = floor(p.x / g->cellSize) - floor(g->min.x / g->cellSize);
    y = floor(p.y / g->cellSize) - floor(g->min.y / g->cellSize);
    z = floor(p.z / g->cellSize) - floor(g->min.z / g->cellSize);
    idx = x * g->dim[1] * g->dim[2] + y * g->dim[2] + z;
    if (idx < 0 || idx >= g->count)
        return 0;
    cell = &s->cells[idx];
    while (cell) {
        ChunkCellAdd(cell);
        if (CellTrace(cell, &p.x, &d.x, &hit->x, &normal->x))
            return 1;
        cell = GridStep(s, g, cell, &p, &d);
    }
    return ret;
}

/* Segment orig..orig + dir against the triangles of a cell; the nearest
 * hit into hit, with the face normal turned towards the ray. */
// FUNCTION: ABH 0x42a000
int CellTrace(GRID_CELL *c, float *orig, float *dir, float *hit, float *normal)
{
    float t, u, v;
    float dist;
    float best;
    int i;
    float n[3];
    float *vert0, *edge1, *edge2;
    float *tri;
    float p[3];
    int found;
    float tvec[3], pvec[3], qvec[3];
    float det, inv_det;
    float d;

    found = 0;
    best = 99999.0f;
    tri = &c->tris->x;
    for (i = 0; i < c->count; i++) {
        vert0 = tri;
        tri += 3;
        edge1 = tri;
        tri += 3;
        edge2 = tri;
        tri += 3;
        CROSS(pvec, dir, edge2);
        det = DOT(edge1, pvec);
        if (det > -EPSILON && det < EPSILON)
            continue;
        inv_det = 1.0f / det;
        SUB(tvec, orig, vert0);
        u = DOT(tvec, pvec) * inv_det;
        if (u < 0.0f || u > 1.0f)
            continue;
        CROSS(qvec, tvec, edge1);
        v = DOT(dir, qvec) * inv_det;
        if (v < 0.0f || u + v > 1.0f)
            continue;
        t = DOT(edge2, qvec) * inv_det;
        if (t > 0.0f && t < 1.0f) {
            p[0] = t * dir[0] + orig[0];
            p[1] = t * dir[1] + orig[1];
            p[2] = t * dir[2] + orig[2];
            dist = VecDist((VEC3 *)p, (VEC3 *)orig);
            if (dist < best) {
                best = dist;
                hit[0] = p[0];
                hit[1] = p[1];
                hit[2] = p[2];
                CROSS(n, edge1, edge2);
                VecNormalize(n);
                d = VecDot(n, dir);
                if (d > 0.0f) {
                    normal[0] = -n[0];
                    normal[1] = -n[1];
                    normal[2] = -n[2];
                } else {
                    normal[0] = n[0];
                    normal[1] = n[1];
                    normal[2] = n[2];
                }
                found = 1;
            }
        }
    }
    return found;
}

/* Does pos move from beyond the near plane to before it this step? */
// FUNCTION: ABH 0x42a4b0
int NearPlaneCross(VEC3 *pos, VEC3 *vel)
{
    VEC3 q;
    VEC3 a;

    q.x = pos->x + vel->x;
    q.y = pos->y + vel->y;
    q.z = pos->z + vel->z;
    MatTransform(pos, g_unk716363C, &a);
    MatTransform(&q, g_unk716363C, &q);
    if (a.z > 1.0f && q.z <= 1.0f)
        return 1;
    return 0;
}

/* Does the move pos..pos + move pass through a creature's sphere? */
// FUNCTION: ABH 0x42a580
int ActorSegHit(ACTOR *a, VEC3 *pos, VEC3 *move)
{
    BODY_COLL *c;
    BODY *b;
    VEC3 end;

    b = a->body;
    c = &b->coll;
    end.x = pos->x + move->x;
    end.y = pos->y + move->y;
    end.z = pos->z + move->z;
    if (!SegSphere(pos, &end, &b->skel->pos, b->coll.unk08))
        return 0;
    return 1;
}

/* Does the move pos..pos + move hit a creature's hit mesh? */
// FUNCTION: ABH 0x42a650
int ActorSegHitMesh(ACTOR *a, VEC3 *pos, VEC3 *move)
{
    BODY_COLL *c;
    BODY *b;
    float m[16];
    HIT hit;
    VEC3 end;
    MESH_VERT *verts;

    b = a->body;
    c = &b->coll;
    end.x = pos->x + move->x;
    end.y = pos->y + move->y;
    end.z = pos->z + move->z;
    if (!SegSphere(pos, &end, &b->skel->pos, b->coll.radius))
        return 0;
    if (!b->shadow)
        return 1;
    SkinUpdateRigid(b, b->shadow);
    MatIdentity(m);
    if (MeshSegHit(b->shadow, m, &hit, pos, move)) {
        verts = b->shadow->verts;
        hit.actor = a;
        hit.part = verts[hit.part].tangent.x;
        return 1;
    }
    return 0;
}

/* Segment orig..orig + dir against the triangle strips of a mesh moved
 * by m. */
// FUNCTION: ABH 0x42a7f0
int MeshSegHit(MESH *mesh, float *m, HIT *hit, VEC3 *orig, VEC3 *dir)
{
    int n;
    int base;
    int count;
    int *sp;
    float t, u, v;
    VEC3 normal;
    VEC3 a, b, c;
    int stride;
    int k;
    int j;
    int idx;
    float d;
    char *verts;

    switch (mesh->fmt) {
    case 1:
        stride = 0x40;
        break;
    default:
        stride = 0x28;
        break;
    }
    base = 0;
    count = mesh->idxCount;
    sp = mesh->idx;
    verts = (char *)mesh->verts;
    while (count) {
        n = *sp;
        sp++;
        count--;
        j = n;
        idx = base;
        k = 0;
        while (j > 2) {
            MatTransform((VEC3 *)(verts + stride * idx), m, &a);
            MatTransform((VEC3 *)(verts + stride * (idx + 1)), m, &b);
            MatTransform((VEC3 *)(verts + stride * (idx + 2)), m, &c);
            if (RayTri(orig, dir, &a, &b, &c, &t, &u, &v)) {
                if (k & 1)
                    TriNormal(&a, &c, &b, &normal);
                else
                    TriNormal(&a, &b, &c, &normal);
                d = VecDot(&normal.x, &dir->x);
                if (d <= 0.0f) {
                    hit->pos.x = t * dir->x + orig->x;
                    hit->pos.y = t * dir->y + orig->y;
                    hit->pos.z = t * dir->z + orig->z;
                    hit->actor = (ACTOR *)mesh;
                    hit->part = idx;
                    memcpy(&hit->normal, &normal, sizeof(VEC3));
                    return 1;
                }
            }
            k++;
            j--;
            idx++;
        }
        base += n;
    }
    return 0;
}

/* Segment origin..origin + dir against a triangle strip of n vertices. */
// FUNCTION: ABH 0x42aaa0
int StripShot(VTX0 *verts, int n, HIT *hit, VEC3 *origin, VEC3 *dir)
{
    float t, u, v;
    VEC3 normal;
    VEC3 *a, *b, *c;
    int k;
    float d;

    k = 0;
    while (n > 2) {
        a = &verts[0].pos;
        b = &verts[1].pos;
        c = &verts[2].pos;
        if (RayTri(origin, dir, a, b, c, &t, &u, &v)) {
            if (k & 1)
                TriNormal(a, c, b, &normal);
            else
                TriNormal(a, b, c, &normal);
            d = VecDot(&normal.x, &dir->x);
            if (d <= 0.0f) {
                hit->pos.x = t * dir->x + origin->x;
                hit->pos.y = t * dir->y + origin->y;
                hit->pos.z = t * dir->z + origin->z;
                hit->actor = (ACTOR *)verts;
                hit->part = 0;
                memcpy(&hit->normal, &normal, sizeof(VEC3));
                return 1;
            }
        }
        k++;
        verts++;
        n--;
    }
    return 0;
}
