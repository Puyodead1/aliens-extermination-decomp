/*
 * draw.c - draw callbacks for skinned actors: skin the body mesh for the
 * current level of detail, rebuild seams and binormals, then render it
 * (plus the debug outline, an extra mesh and the shadow volume).
 */
#include "abh.h"

// FUNCTION: ABH 0x46f5f0
int ActorDrawSimple(ACTOR *a)
{
    BODY *body;
    MESH *mesh;

    body = a->body;
    mesh = body->meshes[a->lod];
    GlLoadMatrix(g_viewMatrix);
    LightSelect(&body->skel->pos, 1.0f);
    MeshBindSimple(mesh);
    SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
    SkinCopySeams2(mesh);
    SkinBinormalsFlat(mesh->verts, mesh->vertCount);
    if (a == g_unk716345C && (g_unk71637D0 & 0x20)) {
        ShaderSet(0xB01, mesh->fmt, mesh->verts);
    }
    MeshDrawStrips(mesh);
    return 0;
}

// FUNCTION: ABH 0x46f720
int ActorDrawCreature(ACTOR *a)
{
    BODY *body;
    MESH *mesh;

    body = a->body;
    mesh = body->meshes[a->lod];
    Unk42D1C0();
    GlLoadMatrix(g_viewMatrix);
    Unk42D210(0x10);
    LightSelect(&body->skel->pos, 1.0f);
    if (a->state != 4) {
        MeshBindCreature(mesh);
        Unk42D210(0xE);
        if (g_debugFlags & 0x80000000) {
            SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
            Unk42D210(0xF);
            SkinCopySeams2(mesh);
            Unk42D210(0x11);
            SkinBinormalsFlat(mesh->verts, mesh->vertCount);
        } else {
            SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
            Unk42D210(0xF);
            SkinCopySeams(mesh);
            Unk42D210(0x11);
            SkinBinormals(mesh->verts, mesh->vertCount);
        }
    } else {
        MeshBind(mesh);
        ShaderSet(0xB02, mesh->fmt, mesh->verts);
        Unk42D210(0xE);
        SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
        Unk42D210(0xF);
        SkinCopySeams(mesh);
        Unk42D210(0x11);
    }
    if (a == g_unk716345C && (g_unk71637D0 & 0x20)) {
        ShaderSet(0xB01, mesh->fmt, mesh->verts);
    }
    Unk42D210(0x14);
    MeshDrawStrips(mesh);
    Unk42D210(0x12);
    if (g_debugFlags & 0x10000000) {
        Unk42EB70(body);
    }
    if (body->extra) {
        mesh = body->extra;
        SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
        SkinCopySeams(mesh);
        SkinBinormals(mesh->verts, mesh->vertCount);
        MeshBindCreature(mesh);
        MeshDrawStrips(mesh);
    }
    if ((g_debugFlags & 0x10) && body->shadow) {
        mesh = body->shadow;
        SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
        SkinCopySeams(mesh);
        ShaderSet(0x205, mesh->fmt, mesh->verts);
        ShaderSetKC(1.0f, g_unk520E28);
        MeshDrawWire(mesh);
    }
    return 0;
}

// FUNCTION: ABH 0x46fae0
int ActorDrawHighlight(ACTOR *a, float *rect)
{
    BODY *body;
    MESH *mesh;
    VEC3 v;

    body = a->body;
    mesh = body->meshes[a->lod];
    GlLoadMatrix(g_viewMatrix);
    LightSelect(&body->skel->pos, 1.0f);
    MeshBindCreature(mesh);
    SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
    SkinCopySeams(mesh);
    SkinBinormals(mesh->verts, mesh->vertCount);
    ShaderSet(0xF10, mesh->fmt, mesh->verts);
    v.x = 0;
    v.y = 1.0f;
    v.z = 0;
    ShaderSetXray(&v, rect, 1.0f);
    MeshDrawStrips(mesh);
    return 0;
}

// FUNCTION: ABH 0x46fc20
int ActorDrawParts(ACTOR *a)
{
    BODY *body;
    MESH *mesh;

    body = a->body;
    mesh = body->meshes[a->lod];
    GlLoadMatrix(g_viewMatrix);
    LightSelect(&body->skel->pos, 1.0f);
    MeshBindCreature(mesh);
    SkinTransformFlash(mesh->skin, body->skel, mesh->verts, mesh->bones, body->parts);
    SkinCopySeamsAll(mesh);
    SkinBinormals(mesh->verts, mesh->vertCount);
    ShaderSet(0xB12, 6, mesh->verts);
    MeshDrawStrips(mesh);
    if ((g_debugFlags & 0x10) && body->shadow) {
        mesh = body->shadow;
        SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
        SkinCopySeams(mesh);
        ShaderSet(0x205, mesh->fmt, mesh->verts);
        ShaderSetKC(1.0f, g_unk520E28);
        MeshDrawWire(mesh);
    }
    return 0;
}

// FUNCTION: ABH 0x46fdd0
int ActorDrawAnimParts(ACTOR *a)
{
    BODY *body;
    MESH *mesh;

    body = a->body;
    mesh = body->meshes[a->lod];
    GlLoadMatrix(g_viewMatrix);
    LightSelect(&body->skel->pos, 1.0f);
    MeshBindCreature(mesh);
    TexBind2(TexGet(body->texId), mesh->tex2);
    SkinTransformFlash(mesh->skin, body->skel, mesh->verts, mesh->bones, body->parts);
    SkinCopySeams(mesh);
    SkinBinormals(mesh->verts, mesh->vertCount);
    ShaderSet(0xB12, 6, mesh->verts);
    MeshDrawStrips(mesh);
    return 0;
}

// FUNCTION: ABH 0x46ff10
int ActorDrawAnim(ACTOR *a)
{
    BODY *body;
    MESH *mesh;

    body = a->body;
    mesh = body->meshes[a->lod];
    GlLoadMatrix(g_viewMatrix);
    LightSelect(&body->skel->pos, 1.0f);
    MeshBindCreature(mesh);
    TexBind2(TexGet(body->texId), mesh->tex2);
    SkinTransformFast(mesh->skin, body->skel, mesh->verts, mesh->bones);
    SkinCopySeams(mesh);
    SkinBinormals(mesh->verts, mesh->vertCount);
    MeshDrawStrips(mesh);
    return 0;
}

// FUNCTION: ABH 0x470020
int ActorDrawShadow(ACTOR *a)
{
    BODY *body;
    MESH *mesh;
    float m[16];
    float view[16];

    Unk42D1C0();
    body = a->body;
    LightSelect(&body->skel->pos, 1.0f);
    Unk42D210(0xE);
    if (body->shadow && LightShadowMatrix(&a->pos, g_lights[0], m, a->unk180)) {
        mesh = body->shadow;
        MatMul(g_viewMatrix, m, view);
        GlLoadMatrix(view);
        SkinTransform(mesh->skin, body->skel, mesh->verts, mesh->bones);
        SkinCopySeams(mesh);
        ShaderSet(0x609, mesh->fmt, mesh->verts);
        MeshDrawStrips(mesh);
    }
    Unk42D210(0x13);
    return 0;
}
