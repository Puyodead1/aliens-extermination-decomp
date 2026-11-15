/*
 * chunk.c - level geometry streamed in chunks. Each level has a table of
 * chunks (model .mxo, texture .tga, collision grid .wcd), grouped by an id
 * that the mission script asks for (ChunkWant), drops (ChunkRelease), hides
 * and shows. Eight slots load wanted chunks a step per frame (ChunkUpdate):
 * the texture through a 6 MB buffer, then the models and their bounds, then
 * the collision grid. Loaded chunks are frustum culled box by box and drawn,
 * and shots and drops are traced against their grids. A debug list keeps
 * the grid cells a trace walked through.
 *
 * After the chunk code come two prop shot handlers and the update of the
 * mode that plays the two attract movies.
 *
 * Original object boundaries: functions 0x42AC60..0x42CF7F (the start is
 * provisional: the collision code below has no data of its own), .data
 * 0x5219F0..0x524017 (the five level tables), bss 0x6A2EB34..0x71622C7.
 */
#include "abh.h"
#include <math.h>
#include <string.h>

#define HIT_POS(hit)    ((VEC3 *)((hit) + 0x2C))

/* CHUNK.state */
#define CHUNK_IDLE      0
#define CHUNK_WANTED    1               /* ChunkWant: load into a free slot */
#define CHUNK_DROPPED   2               /* ChunkRelease: skipped */
#define CHUNK_END       5               /* the EOCHUNK entry */
#define CHUNK_LOADING   6
#define CHUNK_LOADED    7

/* CHUNK_SLOT.state; the loading steps run in this order. */
#define SLOT_LOADED     1
#define SLOT_FREE       2
#define SLOT_MODEL      4               /* open the model file */
#define SLOT_MODEL_READ 0x32
#define SLOT_MODEL_MAKE 0x33            /* parse and compile the models */
#define SLOT_GRID       0x34            /* open the collision grid */
#define SLOT_GRID_READ  0x35
#define SLOT_GRID_MAKE  0x36
#define SLOT_DONE       0x37
#define SLOT_TEX        0x65            /* first: open the texture */
#define SLOT_TEX_READ   0x66
#define SLOT_TEX_MAKE   0x67

/* Level 1. The EOCHUNK entries put their 5 into the first byte of coll
   (brace elision); ChunkReset gives them CHUNK_END itself. */
// GLOBAL: ABH 0x5219f0
CHUNK g_chunks1[13] = {
    { 0, "C01_entrance_lit.mxo", "C01_entrance_litTex1.tga", "C01Entrance_c.wcd" },
    { 0, "ground00_lit.mxo", "ground00_litTex1.tga", "ground00_c.wcd" },
    { 1, "C0101_Hall_GEO.mxo", "C0101_Hall_GEOTex1.tga", "C01Hall1_c.wcd" },
    { 2, "C0102_Hall_GEO.mxo", "C0102_Hall_GEOTex1.tga", "C01Hall2_c.wcd" },
    { 3, "C0103_Hall_GEO.mxo", "C0103_Hall_GEOTex1.tga", "C01Hall3_c.wcd" },
    { 4, "C0104Storeroom_Lit.mxo", "C0104Storeroom_LitTex1.tga", "C0104Storeroom_c.wcd" },
    { 5, "C01Meatlocker_Klit.mxo", "C01Meatlocker_KlitTex1.tga", "C01MeatLocker05_c.wcd" },
    { 6, "C01kitchen_Lit.mxo", "C01kitchen_LitTex1.tga", "C01Kitchen06_c.wcd" },
    { 7, "C0107Vent_Lit.mxo", "C0107Vent_LitTex1.tga", "C01Ventshaft07_c.wcd" },
    { 8, "C01gally08_Lit.mxo", "C01gally08_LitTex1.tga", "C01gally08_c.wcd" },
    { 9, "c01Outside09.mxo", "c01Outside09Tex1.tga", "c01Outside09_c.wcd" },
    { 9, "C0110Garage_LIT.mxo", "C0201Garage_LITTex1.tga", "C0110Garage_c.wcd" },
    { -1, "EOCHUNK", "EOCHUNK", 5 },
};

/* Level 2 */
// GLOBAL: ABH 0x522658
CHUNK g_chunks2[7] = {
    { 0, "C0201Garage_LIT.mxo", "C0201Garage_LITTex1.tga", "C0201Garage_c.wcd" },
    { 1, "C0202WarehouseTop.mxo", "C0202WarehouseTopTex1.tga", "C0202WarehouseTop_c.wcd" },
    { 1, "C0202WarehouseTop2.mxo", "C0202WarehouseTop2Tex1.tga", "C0202WarehouseTop2_c.wcd" },
    { 1, "C0202WarehouseGRATE.mxo", "C0202WarehouseGRATETex1.tga", "" },
    { 2, "C0203WarehouseBottom.mxo", "C0203WarehouseBottomTex1.tga", "C0203WarehouseBottom_c.wcd" },
    { 2, "C0203WarehouseBottom2.mxo", "C0203WarehouseBottom2Tex1.tga", "" },
    { -1, "EOCHUNK", "EOCHUNK", 5 },
};

/* Level 3 */
// GLOBAL: ABH 0x522d08
CHUNK g_chunks3[6] = {
    { 0, "301Tunnel.mxo", "301TunnelTex1.tga", "301Tunnel_c.wcd" },
    { 1, "302Tunnel.mxo", "302TunnelTex1.tga", "302Tunnel_c.wcd" },
    { 2, "303Tunnel.mxo", "303TunnelTex1.tga", "303Tunnel_c.wcd" },
    { 3, "304TunnelGiger.mxo", "304TunnelGigerTex1.tga", "304TunnelGiger_c.wcd" },
    { 4, "305Bridge.mxo", "305BridgeTex1.tga", "305Bridge_c.wcd" },
    { -1, "EOCHUNK", "EOCHUNK", 5 },
};

/* Level 4 */
// GLOBAL: ABH 0x5232c0
CHUNK g_chunks4[12] = {
    { 0, "401_Vent.mxo", "401_VentTex1.tga", "401_Vent_c.wcd" },
    { 1, "402_Hall.mxo", "402_HallTex1.tga", "402_Hall_c.wcd" },
    { 2, "403_MedLab1.mxo", "403_MedLab1Tex1.tga", "403_MedLab1_c.wcd" },
    { 2, "403_MedLab2.mxo", "403_MedLab2Tex1.tga", "403_MedLab2_c.wcd" },
    { 3, "404_BioDome1.mxo", "404_BioDome1Tex1.tga", "404_BioDome1_c.wcd" },
    { 3, "404_BioDome2.mxo", "404_BioDome2Tex1.tga", "404_BioDome2_c.wcd" },
    { 4, "405_StasisLab1.mxo", "405_StasisLab1Tex1.tga", "405_StasisLab_c.wcd" },
    { 4, "405_StasisLab2.mxo", "405_StasisLab2Tex1.tga", "" },
    { 5, "406_Hall.mxo", "406_HallTex1.tga", "406_Hall_c.wcd" },
    { 6, "407_Nest1.mxo", "407_Nest1Tex1.tga", "407_nest_c.wcd" },
    { 6, "407_Nest2.mxo", "407_Nest2Tex1.tga", "" },
    { -1, "EOCHUNK", "EOCHUNK", 5 },
};

/* Level 5 (the queen) */
// GLOBAL: ABH 0x523e30
CHUNK g_chunks5[2] = {
    { 0, "408_Elevator.mxo", "408_ElevatorTex1.tga", "408_Elevator_c.wcd" },
    { -1, "EOCHUNK", "EOCHUNK", 5 },
};

/* Unreferenced: a full-screen image entry (the same as g_sprites[0]) and
   seven colours. Owner unknown; they sit between the chunk tables and
   debug.c's timers. */
// GLOBAL: ABH 0x5247c0
IMAGE g_unk5247C0 = { 0.0f, 0.0f, 800.0f, 600.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.000488f, 0.999512f, 0.780762f, 0.414551f };

// GLOBAL: ABH 0x524800
unsigned int g_unk524800[7] = { 0xFFFFFFFF, 0xFF00FFFF, 0xFFFF00FF, 0xFFFFFF00, 0xFF0000FF, 0xFFFF0000, 0xFF00FF00 };

// GLOBAL: ABH 0x6a2eb34
int g_chunkCount;

/* Grid cells walked by the last traces (debug, ChunkCellsDraw). */
// GLOBAL: ABH 0x6b61f28
int g_cellCount;

// GLOBAL: ABH 0x6b61f40
GRID_CELL *g_cells[30];

/* Where chunk textures are read before TexFromTga. */
// GLOBAL: ABH 0x6b61fc0
char g_chunkBuf[0x600000];

// GLOBAL: ABH 0x7161fc0
CHUNK_SLOT g_slots[8];

/* The level's table, and the next entry to load. */
// GLOBAL: ABH 0x71622c0
CHUNK *g_chunks;

// GLOBAL: ABH 0x71622c4
CHUNK *g_chunkCur;

// FUNCTION: ABH 0x42ac60
void ChunkInit(void)
{
}

/* Points the grid, its cells and their triangles into the loaded file and
   works out the grid's size in cells and each cell's place in it. */
// FUNCTION: ABH 0x42ac90
void ChunkGridSetup(CHUNK_SLOT *s)
{
    int i;
    GRID_CELL *c;
    GRID *g;
    VEC3 *t;

    s->grid = (GRID *)s->gridData;
    s->cells = (GRID_CELL *)(s->gridData + sizeof(GRID));
    s->tris = (VEC3 *)(s->cells + s->grid->count);
    g = s->grid;
    g->dim[0] = (int)(ceil(g->max.x / g->cellSize) - floor(g->min.x / g->cellSize));
    g->dim[1] = (int)(ceil(g->max.y / g->cellSize) - floor(g->min.y / g->cellSize));
    g->dim[2] = (int)(ceil(g->max.z / g->cellSize) - floor(g->min.z / g->cellSize));
    c = s->cells;
    t = s->tris;
    for (i = 0; i < s->grid->count; i++) {
        c->tris = t;
        t += c->count * 3;
        c->size = g->cellSize;
        c->x = i / (g->dim[1] * g->dim[2]);
        c->y = i / g->dim[2];
        c->y = c->y % g->dim[1];
        c->z = i % g->dim[2];
        c++;
    }
}

/* Loads a collision grid whole. Unreferenced. */
// FUNCTION: ABH 0x42af00
void ChunkGridLoad(CHUNK_SLOT *s, char *name)
{
    if (*name == '\0')
        return;
    fload_alloc(name, (void **)&s->gridData);
    ChunkGridSetup(s);
}

/* Traces a shot against the loaded chunks. On a hit the slot goes in
   hit->actor; on a miss the ray ends 50 units out, facing back. */
// FUNCTION: ABH 0x42af70
int ChunkTrace(PLAYER *p, HIT *hit)
{
    int i;
    CHUNK_SLOT *s;

    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        if (s->grid) {
            if (GridTrace(s, &hit->origin, &hit->dir, &hit->pos, &hit->normal)) {
                hit->kind = 1;
                hit->actor = (ACTOR *)s;
                hit->dist = VecDist(&hit->pos, &hit->origin);
                return 1;
            }
        }
    }
    hit->kind = 0;
    hit->dist = 50.0f;
    hit->actor = NULL;
    hit->pos.x = hit->dir.x;
    hit->pos.y = hit->dir.y;
    hit->pos.z = hit->dir.z;
    VecSetLength(&hit->pos.x, hit->dist);
    hit->pos.x += hit->origin.x;
    hit->pos.y += hit->origin.y;
    hit->pos.z += hit->origin.z;
    hit->normal.x = -hit->dir.x;
    hit->normal.y = -hit->dir.y;
    hit->normal.z = -hit->dir.z;
    VecNormalize(&hit->normal.x);
    return 0;
}

/* Traces from along dir against the loaded chunks. */
// FUNCTION: ABH 0x42b150
int ChunkRay(VEC3 *from, VEC3 *dir, VEC3 *hit, VEC3 *normal)
{
    int i;
    CHUNK_SLOT *s;

    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        if (s->grid) {
            if (GridTrace(s, from, dir, hit, normal))
                return 1;
        }
    }
    return 0;
}

/* Asks for the chunks of group id. */
// FUNCTION: ABH 0x42b200
void ChunkWant(int id)
{
    CHUNK *c;
    int i;

    for (i = 0; i < g_chunkCount; i++) {
        c = &g_chunks[i];
        if (c->id == id && c->state == CHUNK_IDLE)
            c->state = CHUNK_WANTED;
    }
}

/* After a seek: wanted chunks that were loaded before ChunkReset are
   marked loaded again. */
// FUNCTION: ABH 0x42b2a0
void ChunkRestore(void)
{
    CHUNK *c;
    int i;

    for (i = 0; i < g_chunkCount; i++) {
        c = &g_chunks[i];
        if (c->state == CHUNK_WANTED && c->prevState == CHUNK_LOADED) {
            c->state = CHUNK_LOADED;
            c->slot->state = SLOT_LOADED;
            g_chunkCur = c + 1;
        }
    }
}

/* Forgets every chunk, remembering the old states, and frees the slots. */
// FUNCTION: ABH 0x42b360
void ChunkReset(void)
{
    int i;

    g_chunkCur = g_chunks;
    for (i = 0; i < g_chunkCount; i++) {
        g_chunks[i].prevState = g_chunks[i].state;
        g_chunks[i].state = CHUNK_IDLE;
    }
    g_chunks[g_chunkCount - 1].state = CHUNK_END;
    for (i = 0; i < 8; i++) {
        g_slots[i].prevState = g_slots[i].state;
        if (g_slots[i].state == SLOT_LOADED)
            ChunkRelease(g_slots[i].id);
        g_slots[i].state = SLOT_FREE;
        g_slots[i].state = SLOT_FREE;
        g_slots[i].grid = NULL;
        g_slots[i].data = NULL;
        g_slots[i].id = -1;
    }
}

/* Picks the table of level (1, 2, 4, 8 or 16), asks for its first groups
   and loads until the first and the slot the second goes into are in. */
// FUNCTION: ABH 0x42b520
int ChunkGameStart(int level)
{
    int n;

    switch (level) {
    case 1:
        g_chunks = g_chunks1;
        g_chunkCount = 13;
        n = 2;
        break;
    case 2:
        g_chunks = g_chunks2;
        g_chunkCount = 7;
        n = 2;
        break;
    case 4:
        g_chunks = g_chunks3;
        g_chunkCount = 6;
        n = 1;
        break;
    case 8:
        g_chunks = g_chunks4;
        g_chunkCount = 12;
        n = 1;
        break;
    case 16:
        g_chunks = g_chunks5;
        g_chunkCount = 2;
        n = 0;
        break;
    default:
        DebugPrintf("Unknown level in chunk_gamestart");
    }
    ChunkReset();
    ChunkWant(0);
    if (level != 16)
        ChunkWant(1);
    while (g_slots[0].state != SLOT_LOADED)
        ChunkUpdate(1000);
    while (g_slots[n].state == SLOT_FREE)
        ChunkUpdate(1000);
    return 0;
}

// FUNCTION: ABH 0x42b6f0
int ChunkReleaseAll(void)
{
    int i;
    CHUNK_SLOT *s;

    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        if (s->state == SLOT_LOADED)
            ChunkRelease(s->id);
        g_slots[i].state = SLOT_FREE;
    }
    return 0;
}

/* Culls box against the view frustum through m: 0 if any of it may show
   (or the eye is inside it), else 1..6 for the near, far, left, right,
   bottom or top plane all eight corners are beyond. */
// FUNCTION: ABH 0x42b790
int ChunkCull(CHUNK_HDR *box, float *m)
{
    VEC3 c;
    VEC3 v[8];
    int i;
    VEC3 *b;
    VEC3 eye;
    int n;

    n = 0;
    if (!(g_debugFlags & 0x8000)) {
        CamGetPos(&eye);
        if (box->min.x <= eye.x && eye.x <= box->max.x && box->min.y <= eye.y
            && eye.y <= box->max.y && box->min.z <= eye.z && eye.z <= box->max.z)
            return 0;
    }
    b = (VEC3 *)box;
    for (i = 0; i < 8; i++) {
        c.x = b[i & 1].x;
        c.y = b[(i & 2) >> 1].y;
        c.z = b[(i & 4) >> 2].z;
        MatTransform(&c, m, &v[i]);
    }
    n = 0;
    for (i = 0; i < 8; i++) {
        if (v[i].z < g_frustNear)
            n++;
    }
    if (n == 8)
        return 1;
    n = 0;
    for (i = 0; i < 8; i++) {
        if (v[i].z > g_frustFar)
            n++;
    }
    if (n == 8)
        return 2;
    n = 0;
    for (i = 0; i < 8; i++) {
        v[i].z = g_frustNear / v[i].z;
        if (v[i].z < 0.0f)
            v[i].z = -v[i].z;
        v[i].x = v[i].x * v[i].z;
        if (v[i].x < g_frustLeft)
            n++;
    }
    if (n == 8)
        return 3;
    n = 0;
    for (i = 0; i < 8; i++) {
        if (v[i].x > g_frustRight)
            n++;
    }
    if (n == 8)
        return 4;
    n = 0;
    for (i = 0; i < 8; i++) {
        v[i].y = v[i].y * v[i].z;
        if (v[i].y < g_frustBottom)
            n++;
    }
    if (n == 8)
        return 5;
    n = 0;
    for (i = 0; i < 8; i++) {
        if (v[i].y > g_frustTop)
            n++;
    }
    if (n == 8)
        return 6;
    return 0;
}

/* Draws the shown, loaded chunks model by model, each lit from its box
   centre. */
// FUNCTION: ABH 0x42bc90
int ChunkDraw(void)
{
    CHUNK_SLOT *s;
    int i;
    int j;
    MODEL *m;
    VEC3 c;
    CHUNK_HDR *b;
    int r;
    int n;

    n = 0;
    c.x = 0;
    c.y = 0;
    c.z = 0;
    GlLoadMatrix(g_viewMatrix);
    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        if (s->visible && s->state == SLOT_LOADED && !ChunkCull(&s->hdr, g_unk716363C)) {
            for (j = 0; j < s->hdr.count; j++) {
                m = &s->models[j];
                b = &s->bounds[j];
                r = ChunkCull(b, g_unk716363C);
                if (!r) {
                    c.x = (b->max.x + b->min.x) * 0.5f;
                    c.y = (b->max.y + b->min.y) * 0.5f;
                    c.z = (b->max.z + b->min.z) * 0.5f;
                    LightSort(&c);
                    ModelDraw(m);
                }
            }
        }
    }
    return 0;
}

/* The texture of the chunk loaded for group id (props of that group draw
   with it), or texture 0. */
// FUNCTION: ABH 0x42be50
void *ChunkTex(int id)
{
    int i;
    CHUNK_SLOT *s;
    int n = (unsigned char)id;

    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        if (s->id == n)
            return s->models->tex1;
    }
    return TexGet(0);
}

/* Frees the slots holding group id and drops its chunks. */
// FUNCTION: ABH 0x42bef0
void ChunkRelease(int id)
{
    int i;
    CHUNK_SLOT *s;
    CHUNK *c;
    int j;
    MODEL *m;

    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        if (s->id == id) {
            for (j = 0; j < s->hdr.count; j++) {
                m = &s->models[j];
                ModelRelease(m);
            }
            s->state = SLOT_FREE;
            s->gridData = NULL;
            s->models = NULL;
            s->id = -1;
        }
    }
    for (i = 0; i < g_chunkCount; i++) {
        c = &g_chunks[i];
        if (c->id == id)
            c->state = CHUNK_DROPPED;
    }
}

// FUNCTION: ABH 0x42c040
void ChunkHide(int id)
{
    int i;
    CHUNK_SLOT *s;

    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        if (s->id == id)
            s->visible = 0;
    }
}

// FUNCTION: ABH 0x42c0c0
void ChunkShow(int id)
{
    int i;
    CHUNK_SLOT *s;

    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        if (s->id == id)
            s->visible = 1;
    }
}

/* Moves each slot a step along loading g_chunkCur: a free slot takes the
   next wanted chunk (skipping dropped ones), reads its texture into
   g_chunkBuf as texture slot + 2, then reads and builds its models, then
   its collision grid. File reads take up to 4 ms a step. */
// FUNCTION: ABH 0x42c140
void ChunkUpdate(int ms)
{
    int i;
    CHUNK_SLOT *s;
    int j;
    CHUNK_HDR *b;
    MODEL *m;

    for (i = 0; i < 8; i++) {
        s = &g_slots[i];
        switch (s->state) {
        case SLOT_FREE:
            if (g_chunkCur->state == CHUNK_WANTED) {
                g_chunkCur->texId = i + 2;
                g_chunkCur->state = CHUNK_LOADING;
                s->state = SLOT_TEX;
            }
            if (g_chunkCur->state == CHUNK_DROPPED)
                g_chunkCur++;
            break;
        case SLOT_TEX:
            fload_open(g_chunkCur->tex, &g_chunkCur->load);
            g_chunkCur->load.buf = g_chunkBuf;
            s->state = SLOT_TEX_READ;
            break;
        case SLOT_TEX_READ:
            fload_partial(&g_chunkCur->load, 4000);
            if (g_chunkCur->load.state == FLOAD_DONE)
                s->state = SLOT_TEX_MAKE;
            break;
        case SLOT_TEX_MAKE:
            TexFromTga((unsigned char *)g_chunkCur->load.buf, g_chunkCur->texId, 0);
            g_chunkCur->load.buf = NULL;
            s->state = SLOT_MODEL;
            break;
        case SLOT_MODEL:
            fload_open(g_chunkCur->model, &g_chunkCur->load);
            g_chunkCur->load.buf = PoolAlloc(g_memPool, g_chunkCur->load.size);
            s->state = SLOT_MODEL_READ;
            s->data = g_chunkCur->load.buf;
            break;
        case SLOT_MODEL_READ:
            fload_partial(&g_chunkCur->load, 4000);
            if (g_chunkCur->load.state == FLOAD_DONE)
                s->state = SLOT_MODEL_MAKE;
            break;
        case SLOT_MODEL_MAKE:
            s->read = s->data;
            memcpy(&s->hdr, s->read, sizeof(CHUNK_HDR));
            s->read += sizeof(CHUNK_HDR);
            s->models = PoolAlloc(1, s->hdr.count * sizeof(MODEL));
            s->bounds = PoolAlloc(1, s->hdr.count * sizeof(CHUNK_HDR));
            for (j = 0; j < s->hdr.count; j++) {
                m = &s->models[j];
                b = &s->bounds[j];
                memcpy(b, s->read, sizeof(CHUNK_HDR));
                s->read += sizeof(CHUNK_HDR);
                s->read = ModelParse(s->read, m, g_chunkCur->texId, 0, 0x10);
                m->mode = 0xB0B;
                if (g_debugFlags & 0x8000000)
                    ModelScaleColors(m, 13.0f);
                switch (g_gameMode) {
                case 1:
                    ModelScaleColors(m, SettingGetF(0x31));
                    break;
                case 2:
                    ModelScaleColors(m, SettingGetF(0x34));
                    break;
                case 4:
                    ModelScaleColors(m, SettingGetF(0x37));
                    break;
                case 8:
                    ModelScaleColors(m, SettingGetF(0x3A));
                    break;
                case 16:
                    ModelScaleColors(m, 0.15f);
                    break;
                }
                ModelCompile(m);
            }
            s->state = SLOT_GRID;
            break;
        case SLOT_GRID:
            if (g_chunkCur->coll[0] == '\0') {
                s->state = SLOT_DONE;
                break;
            }
            fload_open(g_chunkCur->coll, &g_chunkCur->load);
            g_chunkCur->load.buf = PoolAlloc(g_memPool, g_chunkCur->load.size);
            s->gridData = g_chunkCur->load.buf;
            s->state = SLOT_GRID_READ;
            break;
        case SLOT_GRID_READ:
            fload_partial(&g_chunkCur->load, 4000);
            if (g_chunkCur->load.state == FLOAD_DONE)
                s->state = SLOT_GRID_MAKE;
            break;
        case SLOT_GRID_MAKE:
            ChunkGridSetup(s);
            s->state = SLOT_DONE;
            break;
        case SLOT_DONE:
            s->state = SLOT_LOADED;
            s->id = g_chunkCur->id;
            s->visible = 1;
            g_chunkCur->slot = s;
            g_chunkCur->state = CHUNK_LOADED;
            g_chunkCur++;
            break;
        }
    }
}

// FUNCTION: ABH 0x42c880
void ChunkCellsReset(void)
{
    g_cellCount = 0;
}

// FUNCTION: ABH 0x42c8c0
void ChunkCellAdd(GRID_CELL *c)
{
    if (g_cellCount < 30) {
        g_cells[g_cellCount] = c;
        g_cellCount++;
    }
}

/* Outlines the listed cells (the first red, the second yellow, the rest
   white) and their triangles. */
// FUNCTION: ABH 0x42c920
void ChunkCellsDraw(void)
{
    int i;
    int j;
    GRID_CELL *c;
    VEC3 *t;
    float col[3];

    for (i = 0; i < g_cellCount; i++) {
        c = g_cells[i];
        t = c->tris;
        switch (i) {
        case 0:
            col[0] = 1.0f;
            col[1] = 0;
            col[2] = 0;
            break;
        case 1:
            col[0] = 1.0f;
            col[1] = 1.0f;
            col[2] = 0;
            break;
        default:
            col[0] = 1.0f;
            col[1] = 1.0f;
            col[2] = 1.0f;
        }
        DebugDrawBox(&c->min.x, col);
        for (j = 0; j < c->count; j++) {
            DebugDrawTriEdges(t);
            t += 3;
        }
    }
}

/* A prop that takes a fifth of its health per shot and then turns into
   its broken model. */
// FUNCTION: ABH 0x42ca60
int Unk42CA60(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    a->wobble = 10;
    if (a->state != 1)
        return 0;
    PfxPlayHitOn(1, a, (HIT *)hit, inst, &a->pos);
    a->health = a->health - 0.2f;
    if (a->health <= 0.0f) {
        a->state = 4;
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
        InstSetModel(inst, inst->unk3D0);
    }
    return 1;
}

/* A prop that blows up after three shots; type 0x20004 is left as model
   0x2003E. */
// FUNCTION: ABH 0x42cba0
int Unk42CBA0(ACTOR *a, PLAYER *p, char *hit)
{
    ACTOR_INST *inst;

    inst = &a->inst;
    SoundPlay3D(Unk4977F0(4) + 0x2C, -1, 0, 1.0f, 1.0f, a->pos);
    a->wobble = 2;
    if (a->health <= 0.0f)
        return 0;
    PfxPlayHitOn(2, a, (HIT *)hit, inst, &a->pos);
    a->health = a->health - 0.34f;
    if (a->health > 0.0f)
        return 0;
    a->state = 4;
    BlastAdd(HIT_POS(hit), 3.0f, 1.0f, p);
    SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, a->pos);
    switch (a->type) {
    case 0x20004:
        InstSetModel(inst, 0x2003E);
        break;
    }
    return 0;
}

/* Enters the attract movie mode (MODE_SELECT): movie 3 with sound 0x57. */
// FUNCTION: ABH 0x42cd70
void Unk42CD70(void)
{
    GameSetState(0x400);
    SoundStopAll();
    AviSelect(3);
    SoundPlay3D(0x57, 0xB, 0, 1.0f, 1.0f, g_listenerPos);
    g_unk71633B8 = 0;
}

/* Plays movie 3, then movie 4 with sound 0x67, then goes to the high
   scores if there are any to show, else back to mode 0x100. */
// FUNCTION: ABH 0x42ce20
int Unk42CE20(int n)
{
    AviAdvance();
    if (g_unk71633B8 == 0)
        AviDraw(0);
    else
        AviDraw(1);
    if (AviLoops()) {
        if (g_unk71633B8 == 0) {
            SoundStopAll();
            AviSelect(4);
            SoundPlay3D(0x67, 0xB, 0, 1.0f, 1.0f, g_listenerPos);
            g_unk71633B8 = 1;
        } else {
            SoundStopAll();
            Unk496840(0x100);
            if (HsCheck())
                GameSetState(0x10);
            else
                GameSetState(0x100);
            return 1;
        }
    }
    return 0;
}

// FUNCTION: ABH 0x42cf50
int Unk42CF50(int n)
{
    return 0;
}
