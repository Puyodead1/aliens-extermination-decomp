/*
 * hier.c - hierarchies (.mxh): models built from meshes hung on a tree of
 * nodes, with hit meshes for shots. Used for the rover, the gun base, the
 * APC, the tripod gun and the control tower. Each actor gets its own copy
 * of a master loaded at startup (HierCopy) and poses it from its position.
 *
 * Original object boundaries: functions 0x43DEE0..0x43EFCF, .data
 * 0x9B00A8..0x9B236F.
 */
#include "abh.h"

// GLOBAL: ABH 0x9b00a8
HIER_REC g_hiers[6] = {
    { "rover.mxh", "roverTex1.tga", 0x12, "roverTex2.tga", 0x13, 0xB },
    { "gunbase.mxh", "gunbaseTex1.tga", 0x2C, "gunbaseTex2.tga", 0x2D, 0xB },
    { "apc.mxh", "APCTex1.tga", 0xE, "APCTex2.tga", 0xF, 0xB },
    { "GunWtripod.mxh", "GunWtripodTex1.tga", 0x7A, "NMap_64_none.tga", 0x7B, 3 },
    { "ContrlTower.mxh", "ContrlTowerTex1.tga", 0x7C, "NMap_64_none.tga", 0x7D, 0xB },
};

/* Loads the textures and the master copy of each hierarchy. */
// FUNCTION: ABH 0x43dee0
void HierLoadAll(void)
{
    unsigned int i;
    HIER_REC *r;

    for (i = 0; i < 5; i++) {
        r = &g_hiers[i];
        TexLoad(r->tex1, r->tex1Id, 0);
        if (r->tex2[0] != 0)
            TexLoad(r->tex2, r->tex2Id, 0);
        HierLoad(&r->hier, r->file, r->tex1Id, r->tex2Id, r->flags);
    }
}

// FUNCTION: ABH 0x43dfe0
void HierBindAll(int unused)
{
    unsigned int i;
    HIER_REC *r;

    for (i = 0; i < 5; i++) {
        r = &g_hiers[i];
        TexBindId(r->tex1Id);
        TexBindId(r->tex2Id);
    }
}

/* Makes h a private copy of hierarchy id: own nodes, meshes and hit
 * meshes, pointing at its own node matrices. */
// FUNCTION: ABH 0x43e080
void HierCopy(HIER *h, int id)
{
    HIER *src;
    int i;
    int n;
    int k;

    src = &g_hiers[id & 0xFF].hier;
    memcpy(h, src, sizeof(HIER));
    h->id = id;
    h->nodes = PoolAlloc(2, h->nodeCount * sizeof(HIER_NODE));
    memcpy(h->nodes, src->nodes, h->nodeCount * sizeof(HIER_NODE));
    h->meshes = PoolAlloc(2, h->meshCount * sizeof(MODEL));
    memcpy(h->meshes, src->meshes, h->meshCount * sizeof(MODEL));
    h->hits = PoolAlloc(2, h->hitCount * sizeof(HIER_HIT));
    memcpy(h->hits, src->hits, h->hitCount * sizeof(HIER_HIT));
    for (i = 0; i < h->meshCount; i++) {
        n = (int)h->meshes[i].matrix;
        h->meshes[i].matrix = h->nodes[n].matrix;
    }
    for (i = 0; i < h->hitCount; i++) {
        k = (int)h->hits[i].matrix;
        h->hits[i].matrix = h->nodes[k].matrix;
    }
}

/* Reads an .mxh file: a 0x20-byte header (node, mesh and hit mesh counts),
 * the nodes, then each mesh after its node index, then each hit mesh. */
// FUNCTION: ABH 0x43e2b0
int HierLoad(HIER *h, char *file, int tex1, int tex2, unsigned int flags)
{
    void *buf;
    int *hdr;
    char *p;
    int i;
    int *mp;
    HIER_HIT *hh;
    int *q;

    if (fload_alloc(file, &buf) >= 0) {
        hdr = buf;
        p = buf;
        p += 0x20;
        h->hitCount = hdr[2];
        h->meshCount = hdr[1];
        h->nodeCount = hdr[0];
        h->nodes = (HIER_NODE *)p;
        p += hdr[0] * sizeof(HIER_NODE);
    } else {
        DebugPrintf("hierarchy_load could not load file %s", file);
    }
    h->meshes = PoolAlloc(g_memPool, h->meshCount * sizeof(MODEL));
    for (i = 0; i < h->meshCount; i++) {
        mp = (int *)p;
        p += 4;
        p = ModelParse(p, &h->meshes[i], tex1, tex2, flags);
        ModelCompile(&h->meshes[i]);
        h->meshes[i].matrix = (float *)*mp;
        h->meshes[i].visible = 1;
    }
    h->hits = PoolAlloc(g_memPool, h->hitCount * sizeof(HIER_HIT));
    for (i = 0; i < h->hitCount; i++) {
        hh = &h->hits[i];
        q = (int *)p;
        p += 4;
        hh->matrix = (float *)*q;
        q = (int *)p;
        p += 4;
        hh->vertCount = *q;
        q = (int *)p;
        p += 4;
        hh->triCount = *q;
        hh->verts = (VEC3 *)p;
        p += hh->vertCount * sizeof(VEC3);
        hh->tris = (HIT_TRI *)p;
        p += hh->triCount * 12;
        hh->enabled = 1;
    }
    return 0;
}

/* Sets the root from the actor and works out every node's matrix. */
// FUNCTION: ABH 0x43e570
int HierPose(ACTOR *a)
{
    HIER *h;
    float m[16];
    int i;
    HIER_NODE *n;
    float *parent;
    VEC3 ang;
    VEC3 pos;

    h = a->hier;
    MatFromEulerPos(h->matrix, &a->ang, &a->pos);
    for (i = 0; i < h->nodeCount; i++) {
        n = &h->nodes[i];
        if (i == 0)
            parent = h->matrix;
        else
            parent = h->nodes[n->parent].matrix;
        ang.x = n->ang.x + n->angOfs.x;
        ang.y = n->ang.y + n->angOfs.y;
        ang.z = n->ang.z + n->angOfs.z;
        pos.x = n->pos.x + n->posOfs.x;
        pos.y = n->pos.y + n->posOfs.y;
        pos.z = n->pos.z + n->posOfs.z;
        MatFromEulerPos(m, &ang, &pos);
        MatMul(parent, m, n->matrix);
    }
    return 0;
}

// FUNCTION: ABH 0x43e700
int HierDraw(ACTOR *a)
{
    HIER *h;
    float m[16];
    int i;
    MODEL *mesh;

    LightSelect(&a->pos, 1.0f);
    h = a->hier;
    for (i = 0; i < h->meshCount; i++) {
        mesh = &h->meshes[i];
        if (mesh->visible) {
            MatMul(g_viewMatrix, mesh->matrix, m);
            GlLoadMatrix(m);
            ModelDraw(mesh);
        }
    }
    if (g_debugFlags & 0x10)
        HierDrawHits(h);
    return 0;
}

// FUNCTION: ABH 0x43e800
int HierDrawTinted(ACTOR *a)
{
    HIER *h;
    float m[16];
    int i;
    MODEL *mesh;

    LightSelect(&a->pos, 1.0f);
    h = a->hier;
    for (i = 0; i < h->meshCount; i++) {
        mesh = &h->meshes[i];
        if (mesh->visible) {
            MatMul(g_viewMatrix, mesh->matrix, m);
            GlLoadMatrix(m);
            ModelDrawTinted(mesh);
        }
    }
    if (g_debugFlags & 0x10)
        HierDrawHits(h);
    return 0;
}

/* X-ray view; mesh sel (if above 0) is drawn first. */
// FUNCTION: ABH 0x43e900
int HierDrawXray(ACTOR *a, float *rect, int sel)
{
    HIER *h;
    float m[16];
    MODEL *mesh;
    int i;

    LightSelect(&a->pos, 1.0f);
    h = a->hier;
    if (sel > 0) {
        i = sel;
        mesh = &h->meshes[i];
        if (mesh->visible) {
            MatMul(g_viewMatrix, mesh->matrix, m);
            GlLoadMatrix(m);
            ModelDrawXray(mesh, rect);
        }
    }
    for (i = 0; i < h->meshCount; i++) {
        if (i != sel) {
            mesh = &h->meshes[i];
            if (mesh->visible) {
                MatMul(g_viewMatrix, mesh->matrix, m);
                GlLoadMatrix(m);
                ModelDrawXray(mesh, rect);
            }
        }
    }
    if (g_debugFlags & 0x10)
        HierDrawHits(h);
    return 0;
}

/* Shows mesh on in place of mesh off. */
// FUNCTION: ABH 0x43ea70
void HierSwap(ACTOR *a, int off, int on)
{
    HIER *h;

    h = a->hier;
    h->meshes[on].visible = 1;
    h->meshes[off].visible = 0;
}

/* Knocks off a mesh (as debris, if it was showing) and disables a hit
 * mesh; either may be -1. */
// FUNCTION: ABH 0x43eaf0
int HierBreak(ACTOR *a, int mesh, int hit)
{
    HIER *h;
    HIER *src;

    h = a->hier;
    if (mesh >= 0) {
        if (h->meshes[mesh].visible) {
            src = &g_hiers[h->id & 0xFF].hier;
            PieceFromMatrix(h->meshes[mesh].matrix, &src->meshes[mesh], 0);
        }
        h->meshes[mesh].visible = 0;
    }
    if (hit >= 0)
        h->hits[hit].enabled = 0;
    return 0;
}

// FUNCTION: ABH 0x43ebf0
int HierTouch(ACTOR *a, PLAYER *p, char *hit)
{
    if (p)
        PfxPlayHit(2, (HIT *)hit);
    return 0;
}

/* The player's shot against every enabled hit mesh; keeps the hit nearest
 * the camera. */
// FUNCTION: ABH 0x43ec50
int HierHitTest(ACTOR *a, PLAYER *p, HIT *hit)
{
    HIT_WORK *work;
    HIER *h;
    VEC3 dir;
    HIT best;
    float bestDist;
    int i;
    VEC3 cam;
    HIER_HIT *hh;
    float d;

    h = a->hier;
    work = &h->hitWork;
    dir.x = p->aimEnd.x - p->gunPos.x;
    dir.y = p->aimEnd.y - p->gunPos.y;
    dir.z = p->aimEnd.z - p->gunPos.z;
    bestDist = 9999.0f;
    CamGetPos(&cam);
    for (i = 0; i < h->hitCount; i++) {
        hh = &h->hits[i];
        if (hh->enabled) {
            HitMeshMove(hh, hh->matrix, work);
            if (HitMeshShot(p, work, hh, &dir, hit) && (d = VecDist(&hit->pos, &cam)) < bestDist) {
                hit->part = i;
                hit->actor = a;
                memcpy(&best, hit, sizeof(HIT));
                bestDist = d;
            }
        }
    }
    if (bestDist < 9999.0f) {
        memcpy(hit, &best, sizeof(HIT));
        return 1;
    }
    return 0;
}

/* Debug: a sphere at every node. */
// FUNCTION: ABH 0x43ee90
void HierDrawNodes(HIER *h)
{
    int i;
    HIER_NODE *n;

    for (i = 0; i < h->nodeCount; i++) {
        n = &h->nodes[i];
        DebugSphere((VEC3 *)&n->matrix[12], 0.1f, (VEC3 *)g_unk520E28);
    }
}

/* Debug: the enabled hit meshes. */
// FUNCTION: ABH 0x43ef30
void HierDrawHits(HIER *h)
{
    int i;
    HIER_HIT *hh;

    for (i = 0; i < h->hitCount; i++) {
        hh = &h->hits[i];
        if (hh->enabled)
            DebugDrawHitMesh(hh, hh->matrix);
    }
}
