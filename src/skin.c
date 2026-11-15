/*
 * skin.c - skinned mesh helpers: seam vertex copies, bone transforms of
 * a skin stream and binormal rebuild.
 */
#include "abh.h"
#include <string.h>

// FUNCTION: ABH 0x46ee20
void SkinCopySeams(MESH *mesh)
{
    MESH_VERT *s;
    MESH_VERT *d;
    int *p;
    MESH_VERT *verts;
    int a;
    int b;
    int i;

    verts = mesh->verts;
    p = mesh->seams;
    for (i = 0; i < mesh->seamCount; i++) {
        a = *p;
        p++;
        b = *p;
        p++;
        s = &verts[a];
        d = &verts[b];
        memcpy(d, s, 0x18);
        d->tangent.x = s->tangent.x;
        d->tangent.y = s->tangent.y;
        d->tangent.z = s->tangent.z;
    }
}

// FUNCTION: ABH 0x46ef30
void SkinCopySeams2(MESH *mesh)
{
    MESH_VERT *s;
    MESH_VERT *d;
    int *p;
    MESH_VERT *verts;
    int a;
    int b;
    int i;

    verts = mesh->verts;
    p = mesh->seams;
    for (i = 0; i < mesh->seamCount; i++) {
        a = *p;
        p++;
        b = *p;
        p++;
        s = &verts[a];
        d = &verts[b];
        memcpy(d, s, 0x18);
        d->tangent.x = s->tangent.x;
        d->tangent.y = s->tangent.y;
        d->tangent.z = s->tangent.z;
    }
}

// FUNCTION: ABH 0x46f040
void SkinCopySeamsAll(MESH *mesh)
{
    MESH_VERT *s;
    MESH_VERT *d;
    int *p;
    MESH_VERT *verts;
    int a;
    int b;
    int i;

    verts = mesh->verts;
    p = mesh->seams;
    for (i = 0; i < mesh->seamCount; i++) {
        a = *p;
        p++;
        b = *p;
        p++;
        s = &verts[a];
        d = &verts[b];
        memcpy(d, s, 0x18);
        d->tangent.x = s->tangent.x;
        d->tangent.y = s->tangent.y;
        d->tangent.z = s->tangent.z;
        d->glow = s->glow;
    }
}

/*
 * data holds, per bone: a count and that many SKIN_INF for vertices owned
 * by the bone alone, then two more counted lists that blend into
 * vertices with a weight.
 */
// FUNCTION: ABH 0x46f160
void SkinTransform(int *data, SKEL *skel, MESH_VERT *verts, int bones)
{
    int i;
    float *m;
    int n;
    MESH_VERT *v;
    SKIN_INF *e;
    int *p;

    p = data;
    for (i = 0; i < bones; i++) {
        m = skel->bones[i];
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            MatTransform(&e->pos, m, &v->pos);
            MatRotate(&e->normal, m, &v->normal);
            MatRotate(&e->tangent, m, &v->tangent);
            n--;
            e++;
        }
        p = (int *)e;
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            MatTransformScale(&e->pos, m, &v->pos, e->weight);
            MatRotateScale(&e->normal, m, &v->normal, e->weight);
            MatRotateScale(&e->tangent, m, &v->tangent, e->weight);
            n--;
            e++;
        }
        p = (int *)e;
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            MatTransformAdd(&e->pos, m, &v->pos, e->weight);
            MatRotateAdd(&e->normal, m, &v->normal, e->weight);
            MatRotateAdd(&e->tangent, m, &v->tangent, e->weight);
            n--;
            e++;
        }
        p = (int *)e;
    }
}

// FUNCTION: ABH 0x46f410
void SkinBinormals(MESH_VERT *v, int n)
{
    for (; n > 0; n--) {
        if (v->side > 0.0f) {
            v->binormal.x = v->normal.y * v->tangent.z - v->normal.z * v->tangent.y;
            v->binormal.y = v->normal.z * v->tangent.x - v->normal.x * v->tangent.z;
            v->binormal.z = v->normal.x * v->tangent.y - v->normal.y * v->tangent.x;
        } else {
            v->binormal.x = v->tangent.y * v->normal.z - v->tangent.z * v->normal.y;
            v->binormal.y = v->tangent.z * v->normal.x - v->tangent.x * v->normal.z;
            v->binormal.z = v->tangent.x * v->normal.y - v->tangent.y * v->normal.x;
        }
        v++;
    }
}

// FUNCTION: ABH 0x46f580
void SkinBinormalsFlat(MESH_VERT *v, int n)
{
    for (; n > 0; n--) {
        v->binormal.x = v->side;
        v++;
    }
}
