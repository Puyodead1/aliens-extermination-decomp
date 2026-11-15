/*
 * abh.h - shared declarations for the abh.exe decompilation.
 *
 * Everything is compiled with /Gr, so unannotated prototypes are __fastcall
 * (first two integer arguments in ECX/EDX). Variadic functions are always
 * __cdecl. main() is forced to __cdecl by the compiler (C4007).
 *
 * Names are our own; the original source names are unknown. Each function
 * definition carries a reccmp annotation with its original address.
 */
#ifndef ABH_H
#define ABH_H

#include <windows.h>
#include <mmsystem.h>   /* JOYINFOEX, for files using WIN32_LEAN_AND_MEAN */
#include <stdio.h>

/* ---- provisional structures ------------------------------------------- */

/* Per-player control state. Only the fields used so far are named. */
typedef struct INPUT_STATE {
    unsigned int buttons;           /* 0x000 */
    char unk004[0x1EC - 0x004];
    int joyRawX;                    /* 0x1EC: (pos - 0x7FFF) / 256 */
    int joyRawY;                    /* 0x1F0 */
    float joyX;                     /* 0x1F4: -1..1 */
    float joyY;                     /* 0x1F8 */
    float joyZ;                     /* 0x1FC */
    float joyR;                     /* 0x200 */
    char unk204[0x310 - 0x204];
    int joyEnabled;                 /* 0x310 */
} INPUT_STATE;

typedef struct VEC3 {
    float x, y, z;
} VEC3;

/* Pickup popup of a player (PLAYER+0x1BC, 4-entry ring, hud.c): flies
   from where the pickup was on screen to the player's HUD corner. */
typedef struct POPUP {
    VEC3 from;                      /* 0x00: screen position of the pickup */
    VEC3 to;                        /* 0x0C */
    VEC3 delta;                     /* 0x18: to - from */
    unsigned int type;              /* 0x24: actor type of the pickup, 1 = life lost */
    unsigned int time;              /* 0x28: frames */
    int active;                     /* 0x2C */
} POPUP;

/* Gun of a player (PLAYER+0x2AC), 0x28 bytes. */
typedef struct GUN {
    int type;                       /* 0x00: rifle 0 normal, 1 counted ammo */
    int unk04;
    char unk08[0x1C - 0x08];
    float ammo;                     /* 0x1C: rifle 99, flame unit 100 */
    int unk20;
    int unk24;
} GUN;

/* What PLAYER.control points to (gun input). Only the fields used so far. */
typedef struct CONTROL {
    char unk000[0xC4];
    unsigned int buttons;           /* 0x0C4 */
    char unk0C8[0x2C4 - 0xC8];
    float aimX;                     /* 0x2C4: -1..1 */
    float aimY;                     /* 0x2C8 */
} CONTROL;

/* Player record, 0x394 bytes, array at 0x7164840 (player.c). */
/* A path or keyframe sample (scene paths, model animation), 0x18 bytes. */
typedef struct PATH_KEY {
    VEC3 pos;
    VEC3 ang;
} PATH_KEY;

/* Special weapon of a player (PLAYER+0x2FC). */
typedef struct WEAPON {
    int type;                       /* 0x00: 6 = rocket launcher */
    int unk04;
    int unk08;
    int ammo;                       /* 0x0C: 9999999 = unlimited */
    int unk10;
    int unk14;
    int unk18;
    float rockets;                  /* 0x1C */
} WEAPON;

typedef struct PLAYER {
    int id;                        /* 0x000: index in g_players */
    int state;                      /* 0x004: PLAYER_* */
    struct CONTROL *control;        /* 0x008 */
    unsigned int color;            /* 0x00C: 0xAA00 player 1, 0xAA0000 player 2 */
    int unk010;
    char name[4];                   /* 0x014: high-score initials */
    float unk018;
    float unk01C;                   /* 0x01C: 1 / -1 (side of the screen) */
    float unk020;
    float unk024;
    float x;                        /* 0x028 */
    float y;                        /* 0x02C */
    float unk030;
    float unk034;
    unsigned int color2;            /* 0x038 */
    unsigned int color3;            /* 0x03C */
    int unk040;
    float unk044;
    float unk048;
    int timer;                      /* 0x04C: frames (60 per second) */
    int unk050;
    int tally[20];                  /* 0x054: [0] warriors, [1] eggs, [2] face huggers, [3] marines hit, [18] powerups */
    int unk0A4;
    int unk0A8;
    int unk0AC;
    int unk0B0;
    int unk0B4;
    int unk0B8;
    int unk0BC;
    int unk0C0;
    int unk0C4;
    int credits;                    /* 0x0C8: incremented per continue */
    int stats[18];                  /* 0x0CC: this game; [13..17] pickups */
    int statsTotal[18];             /* 0x114 */
    int statsSession[18];           /* 0x15C */
    int unk1A4;
    int unk1A8;
    float unk1AC;
    float unk1B0;
    int unk1B4;
    int popupNext;                  /* 0x1B8: next popups[] entry */
    POPUP popups[4];                /* 0x1BC */
    VEC3 cursor;                    /* 0x27C: (400, 300) on the select screen */
    VEC3 gunPos;                    /* 0x288 */
    char unk294[0x2A0 - 0x294];
    VEC3 aimDir;                    /* 0x2A0 */
    GUN guns[2];                    /* 0x2AC: [0] rifle, [1] flame unit */
    WEAPON weapon;                  /* 0x2FC */
    char unk31C[0x344 - 0x31C];
    int lockState;                  /* 0x344: 2 = rocket target locked */
    struct ACTOR *lockTarget;       /* 0x348 */
    int unk34C;
    VEC3 lockPos;                   /* 0x350: world point aimed at */
    VEC3 unk35C;                    /* 0x35C */
    char unk368[0x394 - 0x368];
} PLAYER;

#define PLAYER_IDLE     1
#define PLAYER_JOINED   2
#define PLAYER_PLAYING  4
#define PLAYER_CONTINUE 8
#define PLAYER_GAMEOVER 16

/* Animation state of a model instance. */
typedef struct MODEL_STATE {
    int unk00;
    int unk04;
    int anim;                       /* 0x08 */
    char unk0C[0x28 - 0x0C];
    void (*onAnimEnd)();            /* 0x28 */
    PATH_KEY *keys;                 /* 0x2C: keyframes (PathAnimate) */
    int frames;                     /* 0x30 */
} MODEL_STATE;

/* Per-type part of an actor (0x3E0 bytes at ACTOR+0x1E0). */
typedef struct ACTOR_INST {
    float matrix[16];               /* 0x000 */
    char unk040[0x80 - 0x40];
    MODEL_STATE *model;             /* 0x080 */
    char unk084[0x394 - 0x84];
    struct ACTOR *attach;           /* 0x394: actor this part rides on */
    int bone;                       /* 0x398: bone of attach */
    VEC3 attachOfs;                 /* 0x39C: offset in bone space */
    char unk3A8[0x3B8 - 0x3A8];
    int unk3B8;
    float unk3BC;
    float unk3C0;
    float unk3C4;
    float unk3C8;
    float unk3CC;
    int unk3D0;                     /* 0x3D0: a type code (SpawnActor) */
    int unk3D4;
    int unk3D8;
    unsigned int timer;             /* 0x3DC */
} ACTOR_INST;

/* AI parameter block inside ACTOR_DEF (+0x70); AI_CTRL.params points here. */
typedef struct AI_PARAMS {
    int unk00;
    int unk04;
    int unk08;
    float unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    char unk24[0x1C0 - 0x24];       /* the rest is a stream of opcode words */
} AI_PARAMS;

/* Spawn file record (spawn.c), 0x2E4 bytes; ACTOR.def points at the one
 * an actor was spawned from. */
typedef struct ACTOR_DEF {
    unsigned int unk000;            /* 0x000: 0x2000000 when placed in the editor */
    int id;                         /* 0x004: unique id (g_spawnNextId), copied to ACTOR.unk00C */
    int maxPlayers;                 /* 0x008: skipped with more players; 0 = any, >9 = none */
    unsigned int flags;             /* 0x00C */
    struct ACTOR *actor;            /* 0x010: actor spawned from this record */
    char unk014[0x24 - 0x14];
    int skip;                       /* 0x024: single-player spawns still to skip */
    unsigned int type;              /* 0x028: actor type, see SkinPreload */
    char name[0x20];                /* 0x02C */
    float time;                     /* 0x04C: frame it spawns at (sort key) */
    float order;                    /* 0x050: second sort key */
    float endTime;                  /* 0x054: frame it is removed at */
    VEC3 pos;                       /* 0x058 */
    VEC3 ang;                       /* 0x064 */
    AI_PARAMS ai;                   /* 0x070 */
    char path[0x80];                /* 0x230: path name for the mover */
    void *pathData;                 /* 0x2B0: SceneGetDataB(path) */
    char unk2B4[0x2C0 - 0x2B4];
    char lockdown[0x20];            /* 0x2C0 */
    int lockdownId;                 /* 0x2E0: LockdownFind(lockdown) */
} ACTOR_DEF;

/* AI state machine of a creature (BODY.ai). */
typedef struct AI_CTRL {
    unsigned int timer;             /* 0x00: frames in the current state */
    char unk04[0x24 - 0x04];
    float frame;                    /* 0x24: current animation frame */
    char unk28[0xA0 - 0x28];
    int unkA0;
    int unkA4;
    AI_PARAMS *defParams;           /* 0xA8: the spawn record's */
    AI_PARAMS *params;              /* 0xAC */
    unsigned int state;             /* 0xB0 */
} AI_CTRL;

/* Animated skeleton of a creature: one 4x4 matrix per bone. pos is the
 * translation row of the root bone. */
typedef struct SKEL {
    union {
        float bones[20][16];        /* 0x000 */
        struct {
            char unk000[0x30];
            VEC3 pos;               /* 0x030 */
        };
    };
    float matrix[16];               /* 0x500 */
} SKEL;

/* Per-part hit state; flash counts down after a hit. */
typedef struct BODY_PART {
    int unk0;
    int flash;
} BODY_PART;

struct MESH;

/* Creature body (ACTOR.body). */
typedef struct BODY {
    char unk000[0x80];
    struct MESH *meshes[4];         /* 0x080: by ACTOR.lod */
    struct MESH *extra;             /* 0x090: drawn on top (e.g. a held item) */
    struct MESH *shadow;            /* 0x094: shadow volume mesh */
    char unk098[0x9C - 0x98];
    SKEL *skel;                     /* 0x09C */
    BODY_PART *parts;               /* 0x0A0 */
    char unk0A4[0xB0 - 0xA4];
    AI_CTRL ai;                     /* 0x0B0 */
    char unk164[0x25C - 0x164];
    int texId;                      /* 0x25C: replacement texture */
    char unk260[0x274 - 0x260];
    VEC3 radarPos;                  /* 0x274: blip position (hud.c) */
    float radarAlpha;               /* 0x280 */
    int radarInside;                /* 0x284: inside the sweep last frame */
} BODY;

/* Result of a shot hitting a creature. */
typedef struct HIT {
    char unk00[0x28];
    int part;                       /* 0x28: BODY.parts index */
    VEC3 pos;                       /* 0x2C */
} HIT;

/* Game object (enemies, pickups, ...). Only the fields used so far are
 * named; the size is at least 0x5E8. */
typedef struct ACTOR ACTOR;
typedef int (*ACTOR_CB)(ACTOR *a);
struct ACTOR {
    char unk000[0x0C];
    int unk00C;
    ACTOR_DEF *def;                 /* 0x010 */
    int unk014;                     /* 0x014: 0x10000 = has a skeleton */
    int state;                      /* 0x018 */
    float health;                   /* 0x01C: 1.0 = full */
    char unk020[0x24 - 0x20];
    float pathT;                    /* 0x024: position along pathKeys */
    float pathStart;                /* 0x028: PathStep wraps back to it */
    float pathEnd;                  /* 0x02C: last key */
    float pathStep;                 /* 0x030: added to pathT per frame */
    float pathSpeed;                /* 0x034: units per frame (PathUpdateSpeed) */
    float pathFrame;                /* 0x038: camera frame at PathStart */
    PATH_KEY *pathKeys;             /* 0x03C */
    int unk040;
    ACTOR *parent;                  /* 0x044: SpawnChild */
    char unk048[0x4C - 0x48];
    int unk04C;                     /* 0x04C: was on screen (SpawnUpdate pop-out check) */
    char unk050[0x54 - 0x50];
    unsigned int type;              /* 0x054 */
    char unk058[0x5C - 0x58];
    VEC3 pos;                       /* 0x05C */
    VEC3 ang;                       /* 0x068 */
    float scale[3];                 /* 0x074 */
    VEC3 basePos;                   /* 0x080: PathAnimate origin */
    VEC3 baseAng;                   /* 0x08C */
    char unk098[0xA4 - 0x98];
    float unkA4;                    /* 0x0A4: horizontal extent for culling */
    float unkA8;                    /* 0x0A8: vertical extent */
    float unkAC;                    /* 0x0AC: near distance, > 99 never culled */
    VEC3 viewPos;                   /* 0x0B0: position in view space */
    VEC3 bez[4];                    /* 0x0BC: rocket flight curve */
    float bezT;                     /* 0x0EC: 0..1 along bez */
    float bezStep;                  /* 0x0F0 */
    char unk0F4[0x118 - 0xF4];
    ACTOR *target;                  /* 0x118: rocket homing target */
    VEC3 targetOfs;                 /* 0x11C: aim point in target space */
    PLAYER *owner;                  /* 0x128 */
    char unk12C[0x130 - 0x12C];
    int moving;                     /* 0x130 */
    VEC3 vel;                       /* 0x134 */
    float unk140;
    float gravity;                  /* 0x144 */
    float unk148;
    char unk14C[0x180 - 0x14C];
    float unk180;                   /* 0x180: ground height below the spawn point */
    char unk184[0x194 - 0x184];
    int unk194;
    char unk198[0x1B8 - 0x198];
    int lod;                        /* 0x1B8: BODY.meshes index */
    int unk1BC;
    unsigned int age;               /* 0x1C0: frames */
    int unk1C4;
    int unk1C8;
    int unk1CC;
    float spin[2];                  /* 0x1D0 */
    BODY *body;                     /* 0x1D8 */
    char unk1DC[0x1E0 - 0x1DC];
    ACTOR_INST inst;                /* 0x1E0 */
    int  (*onInit)(ACTOR *a);       /* 0x5C0 */
    int unk5C4;
    int  (*unk5C8)(ACTOR *a);       /* 0x5C8 */
    int  (*onTouch)(ACTOR *a, PLAYER *p, char *hit);   /* 0x5CC */
    void (*onUpdate)(ACTOR *a);     /* 0x5D0 */
    int  (*onDraw)(ACTOR *a);       /* 0x5D4 */
    int unk5D8;
    int  (*onEffect)(ACTOR *a);     /* 0x5DC */
    int unk5E0;
    int  (*onHitTest)(ACTOR *a, VEC3 *p, float radius);   /* 0x5E4 */
};

/* Particle effect description, 0xA4 bytes (FxSpawn). */
typedef struct FX_DESC {
    char unk00[0x0C];
    int unk0C;
    char unk10[0x30 - 0x10];
    int kind;                       /* 0x30 */
    VEC3 pos;                       /* 0x34 */
    char unk40[0x50 - 0x40];
    VEC3 color;                     /* 0x50: 0..255 */
    char unk5C[0x74 - 0x5C];
    float size;                     /* 0x74 */
    char unk78[0xA4 - 0x78];
} FX_DESC;

/* Explosion returned by Unk4335D0. */
typedef struct BLAST {
    char unk00[0x2C];
    int unk2C;
} BLAST;

/* Scene file record (scene.c), 0x50 bytes. */
typedef struct SCENE_REC {
    char name[0x40];
    int type;                       /* 0x40: 1 = area */
    int count;                      /* 0x44: items in the data block */
    int id;                         /* 0x48 */
    int unk4C;
} SCENE_REC;

/* Script command (script.c), 0x80 bytes; .scr files are arrays of these. */
typedef struct SCRIPT_CMD {
    float frame;                    /* 0x00: camera frame the command fires at */
    unsigned int type;              /* 0x04 */
    int unk08;
    int lockIdx;                    /* 0x0C: lockdown index, set at load */
    float f10;                      /* 0x10 */
    char unk14[0x20 - 0x14];
    int a20;                        /* 0x20 */
    int a24;                        /* 0x24 */
    int flags;                      /* 0x28 */
    int unk2C;
    int minLoop;                    /* 0x30: lockdown timer needed to fire */
    char unk34[0x40 - 0x34];
    char name[0x40];                /* 0x40: lockdown name */
} SCRIPT_CMD;

/* Lockdown (camera hold) point, 0x28 bytes. */
typedef struct LOCKDOWN {
    char name[0x20];
    int index;                      /* 0x20 */
    ACTOR_CB fn;                    /* 0x24: returns nonzero to keep holding */
} LOCKDOWN;

/* On-screen mission message, 0x38 bytes. */
typedef struct MESSAGE {
    char *text;
    float x;                        /* 0x04: offset from the screen centre */
    float y;
    int duration;                   /* 0x0C: frames */
    int img;                        /* 0x10: g_images index */
    int unk14;                      /* hold the camera while shown */
    int unk18;
    int unk1C;                      /* draw as image instead of text box */
    int unk20;                      /* time by the clock instead of frames */
    int unk24;
    int unk28;
    unsigned int start;             /* 0x2C: TimerMicroseconds at start */
    int done;                       /* 0x30 */
    int unk34;                      /* 0x34: may be skipped */
} MESSAGE;

/* Texture slot (tex.c), 0x68 bytes. */
typedef struct TEXTURE {
    int unk00;
    unsigned int flags;             /* 0x04: bit 0 loaded */
    void *pool;                     /* 0x08: g_memPool when loaded */
    int w, h;                       /* 0x0C */
    char name[64];                  /* 0x14 */
    unsigned int glId;              /* 0x54 */
    unsigned char *data;            /* 0x58: pixels, until uploaded */
    int components;                 /* 0x5C: GL_RGB / GL_RGBA */
    int format;                     /* 0x60: GL_BGR_EXT / GL_BGRA_EXT */
    int bpp;                        /* 0x64: bytes per pixel */
} TEXTURE;

/* Texture atlas entry, 0x30 bytes. */
typedef struct IMAGE {
    float x, y;
    float w, h;                     /* 0x08 */
    float unk10, unk14;
    float ox, oy;                   /* 0x18: origin */
    float u0, v0, u1, v1;           /* 0x20 */
} IMAGE;

/* Boss health bar (bossbar.c), 0x94 bytes. The geometry fields are
   scratch, recomputed on every draw. */
typedef struct BOSSBAR {
    char name[0x40];
    int armored;                    /* 0x40: has the second (armour) bar */
    int icon;                       /* 0x44: sprite over the health bar */
    float x0, x1, y0, y1;           /* 0x48 */
    float border;                   /* 0x58 */
    float drop;                     /* 0x5C: armour bar below the health bar */
    float fillX0, fillX1;           /* 0x60 */
    float fillY0, fillY1;           /* 0x68 */
    float fillW;                    /* 0x70 */
    float unk74[4];
    float trailW;                   /* 0x84 */
    float unk88;
    float hold;                     /* 0x8C: frames before the trail shrinks */
    float trail;                    /* 0x90: lagging armour value */
} BOSSBAR;

/* Mesh vertex (skin.c), 0x40 bytes. */
typedef struct MESH_VERT {
    VEC3 pos;                       /* 0x00 */
    VEC3 normal;                    /* 0x0C */
    float u, v;                     /* 0x18 */
    float side;                     /* 0x20: binormal sign */
    float glow;                     /* 0x24: hit flash (SkinTransformFlash) */
    VEC3 tangent;                   /* 0x28 */
    VEC3 binormal;                  /* 0x34 */
} MESH_VERT;

/* Skinned mesh (skins.c), 0x4C bytes; the arrays point into the loaded
 * .mxs file. */
typedef struct MESH {
    void *tex1;                     /* 0x00 */
    void *tex2;                     /* 0x04 */
    int mode;                       /* 0x08: 0xB00 */
    int prims;                      /* 0x0C */
    int vertCount;                  /* 0x10 */
    MESH_VERT *verts;               /* 0x14 */
    int idxCount;                   /* 0x18 */
    int *idx;                       /* 0x1C */
    int unk20;
    int unk24;
    int unk28;
    int bones;                      /* 0x2C */
    char *boneData;                 /* 0x30: 0x60 bytes per bone */
    int seamCount;                  /* 0x34 */
    int *seams;                     /* 0x38: (source, copy) vertex index pairs */
    int *skin;                      /* 0x3C: skin stream (SkinTransform) */
    int unk40;
    char *unk44;
    int unk48;                      /* 0x48: set by SkinAttach */
} MESH;

/* Skin table entry (skins.c), 0x128 bytes. */
typedef struct SKIN {
    char file[0x40];                /* 0x00: .mxs */
    char tex1[0x40];                /* 0x40 */
    int tex1Id;                     /* 0x80 */
    char tex2[0x40];                /* 0x84 */
    int tex2Id;                     /* 0xC4 */
    int unkC8;
    int needed;                     /* 0xCC: wanted by the current level */
    int loaded;                     /* 0xD0 */
    int keep;                       /* 0xD4: survives a level change */
    int stage;                      /* 0xD8: SkinLoadStep progress */
    MESH mesh;                      /* 0xDC */
} SKIN;

/* Bone influence in a skin stream, 0x2C bytes. */
typedef struct SKIN_INF {
    int index;                      /* 0x00: vertex */
    float weight;                   /* 0x04 */
    VEC3 pos;                       /* 0x08 */
    VEC3 normal;                    /* 0x14 */
    VEC3 tangent;                   /* 0x20 */
} SKIN_INF;

/* Level button on the select screen (select.c), 0x38 bytes. */
typedef struct SELECT {
    unsigned int level;             /* 0x00: level bit */
    float x, y;                     /* 0x04: centre */
    int img;                        /* 0x0C: image, level not played */
    int imgSel;                     /* 0x10: image, highlighted */
    int imgDone;                    /* 0x14: image, level completed */
    int enabled;                    /* 0x18 */
    int hover;                      /* 0x1C: a gun points at it */
    unsigned int alpha;             /* 0x20 */
    unsigned int step;              /* 0x24 */
    unsigned int pulse;             /* 0x28: highlight alpha */
    unsigned int pulseStep;         /* 0x2C */
    int pulseDir;                   /* 0x30: also the blink count once chosen */
    int state;                      /* 0x34: fade-in stage */
} SELECT;

/* Weighted table entry for DropPick: entries are tried until the random
 * percentage is <= chance. */
typedef struct DROP {
    int chance;
    int type;
} DROP;

/* Streamed file load (gs.c fload_*). */
typedef struct FLOAD {
    int state;                      /* 0x00: FLOAD_* */
    FILE *fp;                       /* 0x04 */
    int pos;                        /* 0x08 */
    int size;                       /* 0x0C */
    char *buf;                      /* 0x10 */
} FLOAD;

#define FLOAD_READING 2
#define FLOAD_READ    3
#define FLOAD_DONE    4

/* ---- game.c (provisional, 0x423C30..) ---------------------------------- */
extern int g_optLog, g_optFullscreen, g_optMessages, g_optNoAvi, g_optNoOverload;
extern unsigned int g_debugFlags;
extern int g_unk7163574;                /* set by pug packet 5 */
extern unsigned int g_gameFlags;        /* 0x7162430 */
extern unsigned int g_playerMask;       /* 0x71638AC: bit per player */
extern int g_gameMode;                  /* 0x71638B4 */
extern int g_numPlayers;                /* 0x7163908 */
extern int g_playerPresent[];           /* 0x7163910 */
extern PLAYER g_players[];              /* 0x7164840 */
extern float g_viewMatrix[16];          /* 0x71635BC */
extern int g_pickupSound;               /* 0x7163A10 */
extern VEC3 g_listenerPos;              /* 0x6910C90, owner unknown */
extern ACTOR_DEF g_spawnNone;           /* spawn.c */
extern int g_paused;                    /* 0x7163580 */
extern int g_bossDead;                  /* 0x71638B0 */
extern int g_activePlayers;             /* 0x716390C */
extern unsigned int g_blinkFlags;       /* 0x71637D4: bit 3 toggles */
extern int g_unk7163F7C;
extern float g_unk520EF8[4];            /* colours, owner unknown */
extern float g_unk520F08[4];
extern float g_axisX[4], g_axisY[4], g_axisZ[4];   /* 0x520F18.., owner unknown */
extern float g_unk520E68[4];            /* colour, owner unknown */
extern float g_unk520E28[4];            /* colour, owner unknown */
extern ACTOR *g_unk716345C;             /* actor picked in the debug view */
extern float g_unk71636FC[16];          /* camera rotation (editor placement) */
extern int g_unk71635A0;
extern int g_unk71637D0;                /* frame counter (blinking, text cycling) */
extern float g_unk716363C[16];
extern float g_unk71636BC[16];
extern float g_radarHeading[10];
extern int g_radarAhead;
extern int g_missionTime;
extern int g_volumeShow;
extern int g_unkA0A594;
extern unsigned int g_unk7163818;
extern float g_unk7163808;
extern float g_unk716380C;
extern float g_unk7163810;
extern int g_unk71638C4;
extern int g_unk71638C8;
extern unsigned int g_unk71638F0;          /* culling view matrix */
extern int g_unk7163920;
extern SKIN *g_skinTab;                 /* 0x716392C */
extern int g_skinCount;                 /* 0x7163930 */
extern VEC3 g_unkA05728;               /* owner unknown, a zero vector */
extern float g_rotY90[4];               /* 0x520F48: Euler angles, quarter turn about Y */
extern int g_unkA058B8, g_unkA058BC;    /* SpawnActor counters, owner unknown */
extern void *g_memPool;
extern void (__stdcall *g_glActiveTextureARB)(unsigned int unit);
extern TEXTURE g_textures[];
extern int g_clearBlack;
extern float g_clearAlpha, g_clearRed, g_clearGreen, g_clearBlue;
extern float g_fogStart, g_fogEnd, g_fogScale;
extern float g_frustLeft, g_frustRight, g_frustBottom, g_frustTop,
             g_frustNear, g_frustFar;
extern char g_tmpStr[];
extern int g_unk7162420;                /* frame step */
extern int g_unk7163820;                /* cursors shown */
extern unsigned int g_unk7162424;       /* frame counter */
extern int g_selectShown;               /* 0x7163A14: select screen faded in */
extern int g_selectChosen;              /* 0x7163A18 */
extern int g_selectIndex;               /* 0x7163A1C: chosen button, -1 = none */
extern unsigned int g_levelsDone;       /* 0x71638B8: level bits */
extern int g_unk71633EC;
extern int g_unk7163814;
extern int g_unk7163904;
extern IMAGE g_sprites[];                /* HUD atlas, texture 1 */
extern IMAGE g_sprites46[];
extern IMAGE g_unk9F06C0[];             /* image table, owner unknown */
void ParseCommandLine(char *cmdline);
int  LogEnabled(void);

/* ---- dongle.c (0x45F490..0x45F7D0), compiled without /Gr --------------- */
void  __cdecl DongleRead(void);
void  __cdecl DonglePoll(void);
DWORD WINAPI DongleThread(LPVOID param);
int   __cdecl DongleIsValid(void);
int   __cdecl DongleStart(void);
char *__cdecl DongleRegionName(void);

/* ---- dongle library (not decompiled, src/lib/dongle.c) ------------------ */
unsigned char __cdecl DongleOpen(void);
unsigned char __cdecl DongleCheck(void);
char *__cdecl DongleGetRegion(void);
char *__cdecl DongleGetGame(void);
char *__cdecl DongleGetVersion(void);
int   __cdecl DongleGetNumber(void);
char *__cdecl DongleGetField1(void);
char *__cdecl DongleGetField2(void);
char *__cdecl DongleGetField3(void);

/* ---- gs.c (0x45F800..0x46087D) ---------------------------------------- */
void __cdecl DebugPrintf(const char *fmt, ...);
char *MakeTempFileName(char *prefix);
FILE *DataOpen(char *name, char *mode);
int   fload_alloc(char *name, void **buf);
int   fload_open(char *name, FLOAD *fl);
int   fload_partial(FLOAD *fl, unsigned int timeLimit);
void  SetGamma(int level);
void  ApplyGammaSetting(void);
void  GlFinish(void);
void  SetPerspective(void);
void  SetOrtho(void);
void  __cdecl Reshape(int width, int height);
int   gs_init(int argc, char **argv);
int   GsShutdown(void);
void  GlSetup(void);
void  GsSwapBuffers(void);
void  SetFog(float *color);

/* ---- not decompiled yet (src/stubs.c) ---------------------------------- */
void  Unk4271E0(int i, int count);
void  ConsolePrint(char *text);                 /* 0x42F3D0 */
int   __cdecl main(int argc, char **argv);      /* 0x44AA60 */
float FSqrt(float x);                           /* 0x44B200 */
float VecNormalize(float *v);                   /* 0x44B360, returns length */
float VecLength(float *v);                      /* 0x44B750 */
float VecDot(float *a, float *b);               /* 0x44B8D0 */
float FastSin(float x);                         /* 0x44F340, polynomial */
float FastCos(float x);                         /* 0x44F460, polynomial */
void  Unk45D4C0(void);
void  Unk480690(int id, int value);
int   SettingGet(int id);                       /* 0x480700 */
void  Unk48D6F0(int arg);
void  Unk493880(void);
int   Unk493C30(void);                          /* button bits */
void  __cdecl MouseButton(int button, int state, int x, int y);   /* 0x493F40 */
void  __cdecl MouseMotion(int x, int y);                          /* 0x494050 */
void  __cdecl KeyDown(unsigned char key, int x, int y);           /* 0x4940B0 */
void  __cdecl SpecialKeyDown(int key, int x, int y);              /* 0x494590 */
void  Unk4957E0(void);
void *PoolAlloc(void *pool, int size);          /* 0x496000 */
int   PoolRelease(void *pool, void *top);       /* 0x496100: free back to top */
void  ZsysPowerup(void);                        /* 0x496AC0 */
void  __cdecl Display(void);                    /* 0x496E10 */

void  Unk417A30(PLAYER *p, float x);
void  Unk419020(PLAYER *p, int n);
void  Unk435390(PLAYER *p);
void  ActorRemove(ACTOR *a);                    /* 0x439910 */
ACTOR *ActorAlloc(int type);                    /* 0x43A080 */
ACTOR *ActorFirst(void);                        /* 0x43A260 */
ACTOR *ActorNext(ACTOR *a);                     /* 0x43A290 */
void  Unk43D390(PLAYER *p);
void  Unk43D8F0(PLAYER *p);
void  Unk43D9B0(PLAYER *p);
void  Unk43DE50(PLAYER *p);
void  FxSpawn(FX_DESC *fx);                     /* 0x444A30 */
void  GlLoadMatrix(float *m);                   /* 0x44AEF0 */
float Unk44B260(float x);
float VecSetLength(float *v, float len);        /* 0x44B460 */
void  MatMul(float *a, float *b, float *out);   /* 0x44B950 */
void  MatrixFromEuler(float *m, VEC3 *ang);     /* 0x44DA10 */
int   ModelGet(int id);                         /* 0x4503D0 */
void  Unk456B30(ACTOR *a);
void  Unk456FF0(ACTOR *a);
void  SoundPlay3D(int id, int channel, int flags, float volume, float pitch,
                  VEC3 pos);                    /* 0x45DC30 */
void  PopupAdd(PLAYER *p, unsigned int type, VEC3 *pos);
void  HintShow(PLAYER *p, int hint);
void  HintUpdate(PLAYER *p);
void  PopupDraw(PLAYER *p);
void  HudMarineLabel(PLAYER *p);
void  HudCreditPrompt(void);
void  TextDrawOffset(int font, char *text, float x, float y, float dx, float scale);
void  FormatThousands(char *dst, int value, char sep);
void  HudHealth(PLAYER *p);
void  HudCursor(PLAYER *p);
void  HudAmmo(PLAYER *p);
void  HudRadar(void);
int   HudDraw(void);
float Unk4306D0(int font, char c, float x, float y); /* draws a glyph, returns its advance */
float Unk430D80(int font, char c);              /* glyph advance */
void  Unk45E8B0(int a, int b);
void  HudGameOver(void);
void  HudFadeOut(void);
void  HudStatsSkip(PLAYER *p);
void  HudStats(void);
void  Unk4319A0(unsigned int color);              /* full screen overlay */
void  Unk424920(void);
void  Unk426380(void);
ACTOR *Unk439470(void);                         /* boss actor of the current stage */
float Unk45EB60(void);                          /* listener gain */
void  Unk45F2D0(int n);                          /* sound source debug */
void  Unk491490(IMAGE *img, float x, float y, float angle, float *out, unsigned int color, float scale);  /* rotated image */
void  Unk48F5D0(float x0, float y0, float x1, float y1, unsigned int color);  /* filled rect */
void  Unk490B40(float fill, float x, float y, float phase, unsigned int color, float dir);  /* health bar */
char *Unk426DD0(int player);                     /* credit prompt text */
char *Unk426ED0(int player);                     /* credits text */
void  Unk48FD20(float x0, float y0, float x1, float y1, unsigned int color);  /* 2D line */
int   Unk44AE00(float *v, float target, float step);   /* move v toward target, 1 when there */
VEC3 *Unk489A10(VEC3 *world, VEC3 *screen);       /* world -> screen */
void  Unk486D60(VEC3 *out);
void  Unk48A480(void);                          /* MODEL_STATE.onAnimEnd */
void  ModelDraw(int model);                     /* 0x48EC80 */

/* Called from queen.c; names and return types provisional. */
void  AiSetState(AI_CTRL *ai, unsigned int state);              /* 0x4050C0 */
void  Unk406150(ACTOR *a, float start, float end);
void  Unk4062B0(ACTOR *a, float start, float end);
void  Unk406410(ACTOR *a, float start, float end);
void  Unk4064E0(ACTOR *a, float start, float end, ACTOR_CB done);
void  Unk406590(ACTOR *a, float speed);
void  Unk4067E0(ACTOR *a, float frame, ACTOR_CB fn);
void  Unk406860(ACTOR *a, float frame, ACTOR_CB fn);
void  Unk406990(ACTOR *a);
void  Unk417AA0(ACTOR *a, float x, int n);
int   Unk4181C0(ACTOR *a);
void  Unk430580(unsigned int color);
void  Unk430E80(int font, char *text, float x, float y);
void  Unk435CD0(int n, VEC3 *pos, void *p, int type, int m);
void  Unk4380F0(VEC3 *pos, VEC3 *dir, float speed, float *c1, float *c2, float size);
void  Unk438640(VEC3 *pos, char *p);
void  Unk44A9D0(ACTOR *a);
float Unk44B560(VEC3 *a, VEC3 *b);                              /* distance */
void  Unk44BFE0(VEC3 *v, float *m, VEC3 *out);
void  Unk44C4D0(VEC3 *v, float *m, VEC3 *out);
void  Unk45D530(int n);
void  Unk45DA10(int n);
void  BossBarDraw(int bar, float health, float armor, int flags, int unused);
void  BossBarResetTrail(int bar, float health, float armor);
void  BossBarHold(void);
void  VolumeBarDraw(void);
void  Unk47FA80(void);
float SettingGetF(int id);                                      /* 0x480740 */
void  Unk4865A0(float *rect);
void  Unk490380(float x0, float y0, float x1, float y1,
                unsigned int c1, unsigned int c2, float alpha);
void  Unk493010(int n, int x, int y);
int   Unk4977F0(int n);

/* Called from rocket.c; names and return types provisional. */
int   Unk42A580(ACTOR *a, VEC3 *pos, VEC3 *move);       /* hit test */
BLAST *Unk4335D0(VEC3 *pos, float radius, float damage, PLAYER *owner);
void  Unk437560(int kind, VEC3 *pos, VEC3 *ang);        /* smoke puff */
void  Unk44B2B0(VEC3 *out, VEC3 *a, VEC3 *b);           /* cross product */
void  Unk44C3F0(VEC3 *v, float *m, VEC3 *out);
void  Unk44D840(float *m, VEC3 *ang, VEC3 *pos, float *scale);
void  Unk44FEC0(VEC3 *ang, VEC3 *dir);
void  Unk489930(VEC3 *out, VEC3 *in);

/* Called from scene.c; names and return types provisional. */
void  Unk42F430(SCENE_REC *rec, float *color);

/* Called from script.c; names and return types provisional. */
void  Unk423A00(int flags);
void  Unk42B200(int n);
void  Unk42BEF0(int n);
void  Unk42C040(int n);
void  Unk42C0C0(int n);
void  Unk42F2E0(char *title);                   /* debug panel title */
void  Unk42F360(char *line);                    /* debug panel line */
int   Unk439E30(int lock);
void  Unk440F40(void);
void  Unk4410C0(void);
void  Unk441110(void);
void  Unk442150(void);
void  Unk4421E0(void);
void  Unk442270(void);
void  Unk442300(void);
void  Unk442390(void);
void  Unk442420(void);
void  Unk4424B0(void);
void  Unk442500(void);
void  Unk442550(void);
void  Unk442650(void);
void  Unk4426F0(void);
void  Unk4427A0(void);
void  Unk442850(void);
void  Unk442900(void);
void  Unk4429B0(void);
void  Unk442A60(void);
void  Unk442B10(void);
void  Unk452E60(int n);
void  Unk4533F0(int n);
void  Unk458500(int n);
void  Unk459450(int n);
void  Unk45D860(int n);
void  Unk45D8D0(int n, int m);
void  Unk45D950(int id, int n);
void  Unk45DAC0(int n);
void  Unk45E950(int n, int flags);
int   TextDrawMarkup(char *text, int n, float x, float y);
void  TextMeasureMarkup(char *text, float *w, float *h);   /* text size */
void  Unk486060(int n);
void  Unk486600(float f);
void  Unk486C50(float frame);
void  Unk487060(int a, int b);
void  Unk4905C0(int tex, float x0, float y0, float u0, float v0,
                float x1, float y1, float u1, float v1);

/* Called from skins.c; names and return types provisional. */
void  Unk450980(int type);                                      /* preload actor type */
void  Unk452020(int type, int tex1, int tex2);

/* Called from draw.c; names and return types provisional. */
void  Unk42D1C0(void);                                          /* profiler frame start */
void  Unk42D210(int n);                                         /* profiler mark */
void  Unk42EB70(BODY *body);
int   Unk444780(VEC3 *pos, int light, float *m, float ground);
void  Unk4440D0(VEC3 *pos, float s);
void  Unk48A3F0(MESH *mesh);
void  Unk48A6C0(MESH *mesh);
void  Unk48A790(MESH *mesh);
void  Unk48C400(float a, float *color);
void  Unk48C4A0(VEC3 *v, float *rect, float a);
void  Unk48D890(int mode, int prims, MESH_VERT *verts);
void  Unk48F300(MESH *mesh);
void  Unk48F3B0(MESH *mesh);

/* Called from skin.c; weighted variants of Unk44BFE0/Unk44C4D0. */
void  Unk44C0E0(VEC3 *v, float *m, VEC3 *out, float w);
void  Unk44C1E0(VEC3 *v, float *m, VEC3 *out, float w);
void  Unk44C5B0(VEC3 *v, float *m, VEC3 *out, float w);
void  Unk44C6A0(VEC3 *v, float *m, VEC3 *out, float w);

/* Called from select.c; names and return types provisional. */
void  Unk4243F0(unsigned int level);            /* start a level */
void  Unk4814D0(int player);
void  Unk481610(int player);
void *TexUnkData(void);
void  TexFree(TEXTURE *t);
void  TexFreePool(void *pool);
void  TexMakeChecker(void);
int   TexInit(void);
TEXTURE *TexLoad(char *file, unsigned int id, int flags);
void  TexClamp(void);
TEXTURE *TexReload(char *name, int id);
void  TexBind(TEXTURE *t);
void  TexBind2(TEXTURE *t0, TEXTURE *t1);
void  TexBindUnit2(TEXTURE *t);
void  TexBindId(int id);
TEXTURE *TexGet(int id);
int   TexLoaded(int id);
void  TgaReadPixels(FILE *fp, int n, int bpp, unsigned char *dst);
int   TgaLoad(char *name, TEXTURE *t);
int   TexMemUsed(void);
int   TgaParse(unsigned char *src, TEXTURE *t);
TEXTURE *TexFromTga(unsigned char *src, int id, int flags);
void  GlObjReset(void);
unsigned int GlGenList(void);
unsigned int GlGenTexture(void);
void  GlFreeAll(int unused);
void  SpriteDraw(int id, float x, float y);
void  SpriteDrawScaled(int id, float x, float y, float scale, unsigned int color);
void  SpriteDrawColor(int id, float x, float y, unsigned int color);
void  SpriteDrawColor379(int id, float x, float y, unsigned int color);
void  SpriteDrawDir(int id, float x, float y, unsigned int color, float dir);
void  SpriteDrawRot(int id, float x, float y, unsigned int color, float angle, float scale);
void  SpriteDrawRot46(int id, float x, float y, unsigned int color, float angle, float scale);
void  Unk44CEA0(float angle, float *m);            /* rotation about z */
void  Unk44C8A0(float *m, float x, float y, float z);   /* scale */
void  Unk490940(int tex, float x0, float y0, float u0, float v0,
                float x1, float y1, float u1, float v1, unsigned int color, float *m);
void  Unk490780(int tex, float x0, float y0, float u0, float v0,
                float x1, float y1, float u1, float v1, unsigned int color);
void  Unk493900(int n);
void  Unk4939F0(void);
void  Unk493B30(int n);
void  Unk496840(int flags);

/* Called from pug.c PugHandle; names and return types provisional. */
void  Unk43C0C0(int arg);
void  Unk43C420(void);
void  Unk43C4E0(void);
void  Unk43C5A0(void);
void  Unk43CB10(char **data, int *count, int arg);
void  Unk4866A0(float x);
void  Unk486AD0(int x);
void  Unk486B20(void);
void  Unk486B60(void);
void  Unk486BB0(float x);
float Unk486CE0(void);
void  Unk492EC0(int arg);
void  Unk492F90(float x);
void  Unk492FD0(float x);

/* ---- player.c (0x464230..0x464E3D) ----------------------------------- */
int  PlayersStartContinue(void);
void PlayerRoundTimer(PLAYER *p);
void PlayerResetStats(PLAYER *p);
void PlayerResetSession(PLAYER *p);
void StatsAdd(int *src, int *dst);
void PlayerAddStats(PLAYER *p);
void PlayerJoin(PLAYER *p);
void PlayerSetGameOver(PLAYER *p);
void PlayerSetIdle(PLAYER *p);
void PlayerResetName(PLAYER *p);
void PlayersStart(void);
void PlayersInit(void);
void PlayerRejoin(PLAYER *p);
int  PlayerCanAct(int id);
int  PlayerMaskIsSet(int id);
int  PlayersMaskCount(void);
void PlayerSetPlaying(PLAYER *p);

/* ---- pickup.c (0x464E50..0x465E06) ----------------------------------- */
int  PickupInit(ACTOR *a);
int  PickupSparkle(ACTOR *a);
void PickupAnimate(ACTOR *a);
void PickupUpdate(ACTOR *a);
int  PickupTouch(ACTOR *a, PLAYER *p, char *hit);
int  PickupSpawn(int type, float *pos, int unused);
int  PickupToss(int type, int unused, VEC3 pos);
int  PickupTossForward(int type, int unused, VEC3 pos);
DROP *DropPick(DROP *table);
int  PickupDraw(ACTOR *a);
int  PickupsRemove(void);

/* ---- pug.c (0x465E30..0x466A4B) --------------------------------------- */
int  PugReset(void);
void PugQueue(char *src, int len);
void PugSend(char type, unsigned short len, char *data);
void PugHandle(unsigned char type, char *data, unsigned short len);
int  PugParse(void);
int  PugReceive(char *buf, int len);
int  PugBuildReply(char *buf);

/* ---- queen.c (0x466A70..0x46A65F) ------------------------------------- */
typedef struct QANIM {
    char name[0x40];
    float start;
    float hit;
    float end;
} QANIM;

typedef struct QSTAGE {
    int dist;                       /* path distance that starts the stage */
    VEC3 pos;
    VEC3 ang;
    char path[0x20];
} QSTAGE;

typedef struct QMOVE {
    int unk00;
    float start;
    float end;
    float event;                    /* frame of the attack event */
    int next;                       /* ACTOR.unk1BC */
} QMOVE;

QANIM *QueenAnimFind(int id);
int  QueenRoarSound(ACTOR *a);
int  QueenBreath(ACTOR *a);
int  QueenEvt101(ACTOR *a);
int  QueenEvt102(ACTOR *a);
int  QueenEvt103(ACTOR *a);
int  QueenEvt104(ACTOR *a);
int  QueenEvt105(ACTOR *a);
int  QueenEvt106(ACTOR *a);
int  QueenEvt107Slash(ACTOR *a);
int  QueenEvt107Spit(ACTOR *a);
int  QueenEvt109(ACTOR *a);
int  QueenEvtWarriors1(ACTOR *a);
int  QueenEvtWarriors2(ACTOR *a);
int  QueenActivate(ACTOR *a);
int  QueenInit(ACTOR *a);
int  QueenDraw(ACTOR *a);
int  QueenDie(ACTOR *a);
int  QueenHurt(ACTOR *a, float dmg, float armorDmg);
int  QueenShot(ACTOR *a, VEC3 *pos, int unused);
int  QueenHit(ACTOR *a, char *src, HIT *hit);
int  QueenRoar(ACTOR *a);
int  QueenAttack(ACTOR *a);
int  QueenStrike(ACTOR *a);
int  QueenFollowPath(ACTOR *a, char *path, float speed);
int  QueenMove(ACTOR *a);
int  QueenSpawnGuards(ACTOR *a);
int  QueenGuardGone(ACTOR *g);
int  QueenGuardsDead(ACTOR *a);
int  QueenChooseMove(ACTOR *a);
int  QueenNextStage(ACTOR *a);
int  QueenAdvance(ACTOR *a);
int  QueenAdvanceCb(ACTOR *a);
int  QueenUpdate(ACTOR *a);
int  QueenDrawHud(ACTOR *a);
int  QueenDrop(VEC3 pos);
int  Queen2Nop(ACTOR *a);
int  Queen2Breath(ACTOR *a);
int  Queen2Entered(ACTOR *a);
int  Queen2LastStraw(ACTOR *a);
int  Queen2Init(ACTOR *a);
int  Queen2Draw(ACTOR *a);
int  Queen2Die(ACTOR *a);
int  Queen2Hurt(ACTOR *a);
int  Queen2HitTest(ACTOR *a, VEC3 *p, float radius);
int  Queen2Hit(ACTOR *a, char *src, HIT *hit);
int  Queen2Strike(ACTOR *a);
int  Queen2Run(ACTOR *a);
int  Queen2Stop(ACTOR *a);
int  Queen2RunCb(ACTOR *a);
int  Queen2Roar(ACTOR *a);
int  Queen2RoarCb(ACTOR *a);
int  Queen2Bite(ACTOR *a);
int  Queen2Update(ACTOR *a);

/* ---- rocket.c (0x46A660..0x46B54C) ------------------------------------ */
int  Bezier2(VEC3 *p0, VEC3 *p1, VEC3 *p2, float t, VEC3 *out);
int  Bezier3(VEC3 *p0, VEC3 *p1, VEC3 *p2, VEC3 *p3, float t, VEC3 *out);
void RocketsForget(ACTOR *gone);
int  RocketEffect(ACTOR *a);
int  RocketTouch(ACTOR *a, PLAYER *p, char *hit);
int  RocketHitAliens(ACTOR *a);
int  RocketUpdate(ACTOR *a);
int  RocketInit(ACTOR *a);
int  RocketHitTest(ACTOR *a, VEC3 *p, float radius);
int  RocketGive(PLAYER *p);
int  RocketFire(PLAYER *p);

/* ---- scene.c (0x46B700..0x46BF48) ------------------------------------- */
extern void *g_sceneData[];
extern SCENE_REC g_sceneRecs[];
extern int g_sceneCount;
int   SceneReadA(FILE *fp, int n);
int   SceneReadB(FILE *fp, int n);
SCENE_REC *SceneFindId(int id);
int   SceneLoad(char *name);
void *SceneGetDataA(char *name);
int   SceneGetCountA(char *name);
void *SceneGetDataB(char *name);
int   SceneGetCountB(char *name);
int   SceneGetUnk4C(char *name);
int   SceneFindArea(char *name);
int   SceneListAreas(SCENE_REC **first);
void  SceneDrawAreas(void);

/* ---- skins.c (0x470190..0x471FDB, more to come) ----------------------- */
extern SKIN g_skins[59];
void  SkinPreload(int level);
int   SkinInit(void);
int   SkinLevelStart(int level);
void  SkinUnk471740(void);
void  SkinAttach(BODY *body, int idx, int lod, int flags);
void  SkinAttachExtra(BODY *body, int idx);
void  SkinAttachShadow(BODY *body, int idx);
int   SkinLoadStep(SKIN *s);
int   SkinLoadFile(MESH *mesh, char *file);
int   ActorCulled(ACTOR *a);
void  SkinUpdateRigid(BODY *body, MESH *mesh);
void  SkinTransformFast(int *data, SKEL *skel, MESH_VERT *verts, int bones);
void  SkinTransformFlash(int *data, SKEL *skel, MESH_VERT *verts, int bones, BODY_PART *parts);
void  SkinTransformRigid(int *data, SKEL *skel, MESH_VERT *verts, int bones);

/* ---- draw.c (0x46F5F0..0x47013B) -------------------------------------- */
int   ActorDrawSimple(ACTOR *a);
int   ActorDrawCreature(ACTOR *a);
int   ActorDrawHighlight(ACTOR *a, float *rect);
int   ActorDrawParts(ACTOR *a);
int   ActorDrawAnimParts(ACTOR *a);
int   ActorDrawAnim(ACTOR *a);
int   ActorDrawShadow(ACTOR *a);

/* ---- skin.c (0x46EE20..0x46F5CF) -------------------------------------- */
void  SkinCopySeams(MESH *mesh);
void  SkinCopySeams2(MESH *mesh);
void  SkinCopySeamsAll(MESH *mesh);
void  SkinTransform(int *data, SKEL *skel, MESH_VERT *verts, int bones);
void  SkinBinormals(MESH_VERT *v, int n);
void  SkinBinormalsFlat(MESH_VERT *v, int n);

/* ---- select.c (0x46DC10..0x46ED7A)------------------------------------ */
extern IMAGE g_selectImages[];
extern SELECT g_select[];
void  SelectStart(void);
void  SelectDefault(void);
void  SelectReset(void);
void  SelectDrawImage(int img, float x, float y, unsigned int color);
void  SelectDraw(void);
void  SelectCheck(PLAYER *p);

/* ---- script.c (0x46BF70..0x46DBF4)------------------------------------ */
extern MESSAGE g_msgs[];
int   LockdownActive(void);
void  ScriptSpecial(int n);
void  MessageEnd(void);
void  MessageSkip(int unused);
void  MessageStart(int n);
int   MessageWaits(void);
void  MessageDraw(void);
void  ScriptSeek(float frame);
void  LockdownSetCallback(char *name, ACTOR_CB fn);
int   LockDefault(int lock);
int   ScriptExec(SCRIPT_CMD *cmd);
int   ScriptRun(float from, float to);
int   LockdownTimer(void);
int   ScriptUnk46D480(void);
int   __cdecl ScriptCompare(const void *a, const void *b);
void  ScriptSort(void);
int   ScriptPrepare(void);
int   ScriptReset(void);
int   ScriptGameStart(int level);
int   ScriptLoad(char *name);
int   LockdownFind(char *name);
void  ScriptDebugDraw(void);
void  ScriptStop(void);

/* ---- win32.c (0x4625B0..0x4636B0) ------------------------------------- */
int   PugIsConnected(void);
char *PugGetStatus(void);
int   PugStart(void);
void  PugStop(void);
DWORD WINAPI PugThread(LPVOID param);
char *GetOemRev1(void);
char *GetOemRev2(void);
char *GetOemRev3(void);
char *GetOemRev4(void);
DWORD GetVolumeSerial(void);
int   FpuSetup(unsigned short *saved);
void  FpuRestore(unsigned short cw);
JOYINFOEX *JoyRead(UINT id);
int   JoyUpdate(UINT id, INPUT_STATE *in);
int   TimerMicroseconds(void);
void  StartLog(char *text);
void  FatalError(char *text);

/* ---- ballistic.c (0x4636E0..0x4641A5) --------------------------------- */
void  PhysSpring(float *pos, float *vel, float *acc, float k, float dt);
int   BallisticBySpeed(float *from, float *to, float speed, float gravity, float *out);
int   BallisticByAngle(float *from, float *to, float angle, float gravity, float *out);
int   BallisticByRelAngle(float *from, float *to, float angle, float gravity, float *out);
float BallisticTime(float *from, float *to, float *dir, float angle, float *out);
float BallisticTimeUp(float *from, float *to, float *up, float scale, float angle,
                      float *out, float *dir);
int   InterceptTime(float *from, float *to, float *vel, float *t1, float *t2, float speed);

/* Called from spawn.c (SpawnActor): actor callbacks and setup helpers. */
int   Unk407930(ACTOR *a);
void  Unk407A40(ACTOR *a);
int   Unk4089D0(ACTOR *a);
int   Unk408B00(ACTOR *a, VEC3 *p, float radius);
int   Unk408E10(ACTOR *a, PLAYER *p, char *hit);
void  Unk409680(ACTOR *a);
int   Unk40A970(ACTOR *a);
int   Unk40AAD0(ACTOR *a);
int   Unk40AE90(ACTOR *a, VEC3 *p, float radius);
int   Unk40B320(ACTOR *a, PLAYER *p, char *hit);
void  Unk40C510(ACTOR *a);
int   Unk40CD80(ACTOR *a);
int   Unk40CE40(ACTOR *a);
int   Unk40D320(ACTOR *a, PLAYER *p, char *hit);
void  Unk40D430(ACTOR *a);
int   Unk40D9C0(ACTOR *a);
int   Unk40DDC0(ACTOR *a);
int   Unk40E470(ACTOR *a, VEC3 *p, float radius);
int   Unk40E630(ACTOR *a, PLAYER *p, char *hit);
void  Unk40FB40(ACTOR *a);
int   Unk410730(ACTOR *a);
int   Unk410A40(ACTOR *a, VEC3 *p, float radius);
int   Unk410C00(ACTOR *a, PLAYER *p, char *hit);
void  Unk411390(ACTOR *a);
int   Unk4119A0(ACTOR *a);
int   Unk411B70(ACTOR *a);
int   Unk411DE0(ACTOR *a, VEC3 *p, float radius);
int   Unk411EA0(ACTOR *a, PLAYER *p, char *hit);
void  Unk4123D0(ACTOR *a);
int   Unk4128C0(ACTOR *a);
int   Unk412AA0(ACTOR *a);
int   Unk412B30(ACTOR *a, VEC3 *p, float radius);
int   Unk412D00(ACTOR *a, PLAYER *p, char *hit);
void  Unk412FC0(ACTOR *a);
int   Unk413330(ACTOR *a);
int   Unk413410(ACTOR *a, PLAYER *p, char *hit);
void  Unk413530(ACTOR *a);
int   Unk4136B0(ACTOR *a);
int   Unk413B40(ACTOR *a);
int   Unk413C20(ACTOR *a, VEC3 *p, float radius);
int   Unk413FA0(ACTOR *a, PLAYER *p, char *hit);
void  Unk414CA0(ACTOR *a);
void  Unk415230(ACTOR *a);
int   Unk415F70(ACTOR *a);
int   Unk416120(ACTOR *a, PLAYER *p, char *hit);
void  Unk416B40(ACTOR *a);
int   Unk4198E0(ACTOR *a);
int   Unk419A40(ACTOR *a);
int   Unk419DD0(ACTOR *a, VEC3 *p, float radius);
int   Unk419E90(ACTOR *a, PLAYER *p, char *hit);
void  Unk41A0D0(ACTOR *a);
int   Unk41A740(ACTOR *a);
int   Unk41AA30(ACTOR *a);
int   Unk41AB10(ACTOR *a, VEC3 *p, float radius);
int   Unk41AC70(ACTOR *a, PLAYER *p, char *hit);
void  Unk41BB70(ACTOR *a);
int   Unk41C700(ACTOR *a);
int   Unk41C810(ACTOR *a);
int   Unk41CF40(ACTOR *a, VEC3 *p, float radius);
int   Unk41D0E0(ACTOR *a, PLAYER *p, char *hit);
void  Unk41E2D0(ACTOR *a);
int   Unk41EC00(ACTOR *a);
int   Unk41ECF0(ACTOR *a);
int   Unk41EE00(ACTOR *a, PLAYER *p, char *hit);
void  Unk41EE70(ACTOR *a);
int   Unk41F210(ACTOR *a);
int   Unk41F3A0(ACTOR *a, PLAYER *p, char *hit);
void  Unk41F890(ACTOR *a);
int   Unk41FB00(ACTOR *a);
int   Unk41FC40(ACTOR *a);
void  Unk41FD20(ACTOR *a);
int   Unk4206F0(ACTOR *a, VEC3 *p, float radius);
int   Unk420830(ACTOR *a, PLAYER *p, char *hit);
void  Unk422AF0(ACTOR *a);
int   Unk4266E0(ACTOR *a, PLAYER *p, char *hit);
int   Unk42B150(VEC3 *from, VEC3 *dir, VEC3 *hit, VEC3 *normal);
int   Unk42CA60(ACTOR *a, PLAYER *p, char *hit);
int   Unk42CBA0(ACTOR *a, PLAYER *p, char *hit);
void  Unk4391B0(ACTOR *a, ACTOR_INST *inst, VEC3 *p1, VEC3 *p2, float w, float h, int n);
void  Unk43A540(ACTOR *a);
void  Unk447F70(ACTOR *a);
int   Unk448910(ACTOR *a, VEC3 *p, float radius);
int   Unk4489C0(ACTOR *a, PLAYER *p, char *hit);
int   Unk449850(ACTOR *a);
int   Unk449DA0(ACTOR *a);
void  Unk44D700(float *m, VEC3 *ang, VEC3 *pos);
void  Unk452B90(ACTOR *a);
void  Unk452C60(ACTOR *a);
int   Unk452D20(ACTOR *a);
int   Unk453480(ACTOR *a, PLAYER *p, char *hit);
int   Unk453C10(ACTOR *a, PLAYER *p, char *hit);
int   Unk4541B0(ACTOR *a, PLAYER *p, char *hit);
int   Unk4545A0(ACTOR *a, PLAYER *p, char *hit);
int   Unk454800(ACTOR *a, PLAYER *p, char *hit);
int   Unk454970(ACTOR *a, PLAYER *p, char *hit);
int   Unk454B00(ACTOR *a, PLAYER *p, char *hit);
int   Unk454CB0(ACTOR *a, PLAYER *p, char *hit);
int   Unk455F80(ACTOR *a, PLAYER *p, char *hit);
void  Unk456060(ACTOR *a);
int   Unk456170(ACTOR *a, PLAYER *p, char *hit);
int   Unk456250(ACTOR *a, PLAYER *p, char *hit);
int   Unk456340(ACTOR *a, PLAYER *p, char *hit);
int   Unk456430(ACTOR *a, PLAYER *p, char *hit);
int   Unk456530(ACTOR *a, PLAYER *p, char *hit);
int   Unk4568D0(ACTOR *a, PLAYER *p, char *hit);
void  Unk456D30(ACTOR *a);
void  Unk456D80(ACTOR *a);
void  Unk456E20(ACTOR *a);
void  Unk456EC0(ACTOR *a);
int   Unk4571D0(ACTOR *a, VEC3 *p, float radius);
int   Unk457460(ACTOR *a, PLAYER *p, char *hit);
int   Unk45A110(ACTOR *a, PLAYER *p, char *hit);
int   Unk45A170(ACTOR *a, PLAYER *p, char *hit);
int   Unk45B640(ACTOR *a, PLAYER *p, char *hit);
int   Unk45C140(ACTOR *a, PLAYER *p, char *hit);
int   Unk45CD80(ACTOR *a, PLAYER *p, char *hit);

/* spawn.c */
int   SpawnCount(void);
ACTOR_DEF *SpawnGet(int i);
int   __cdecl SpawnCompare(const void *pa, const void *pb);
void  SpawnSort(void);
void  SpawnResolve(void);
void  SpawnLoad(char *name);
void  SpawnSave(char *name);
void  SpawnRewind(void);
void  SpawnReset(void);
void  SpawnGameStart(int level);
ACTOR_DEF *SpawnNew(void);
ACTOR *SpawnChild(ACTOR *parent, int type, ACTOR_DEF *def);
ACTOR *SpawnActor(ACTOR_DEF *def);
void  SpawnSkipTo(float time);
int   SpawnSkip(ACTOR_DEF *def, int players);
void  SpawnSkipFlagged(void);
int   SpawnHlvSlot(ACTOR_DEF *def);
int   SpawnHlvTaken(ACTOR_DEF *def);
void  SpawnUpdate(float prev, float frame);
int   SpawnLockdownDue(float frame, int lock);
int   SpawnPending(int id);
ACTOR_DEF *SpawnFind(int id);
void  SpawnEdit(ACTOR_DEF *src);
int   SpawnCopy(int id, void *out);
void  SpawnSetUnk4C(int v);
void  SpawnPlace(int type);
void  SpawnDuplicate(void);
int   SpawnNewId(void);
ACTOR *SpawnAtCamera(int type);
void  SpawnDelete(int id);
void  SpawnAttach20070(ACTOR *a);
void  SpawnAttach20071(ACTOR *a);
void  SpawnAttach20043_477ED0(ACTOR *a);
void  SpawnAttach20043_477FD0(ACTOR *a);
void  SpawnAttach20044(ACTOR *a);
void  SpawnAttach20045(ACTOR *a);
void  SpawnAttach20046(ACTOR *a);
void  SpawnAttach20041(ACTOR *a);
void  SpawnAttach20072(ACTOR *a);
void  SpawnAttach20092(ACTOR *a);
void  SpawnAttach20040(ACTOR *a);
void  SpawnAttach2001D(ACTOR *a);
void  SpawnAttach2013F(ACTOR *a);
ACTOR *SpawnActorBody(ACTOR_DEF *def, BODY *body);
void  PathSlerp(ACTOR *a);
void  PathLerp(ACTOR *a);
void  PathStart(ACTOR *a, char *name);
int   PathStep(ACTOR *a);
int   PathSync(ACTOR *a);
int   PathSyncLerp(ACTOR *a);
int   PathUpdateSpeed(ACTOR *a);
int   PathAnimate(ACTOR *a);
int   PathAnimateFixed(ACTOR *a);
ACTOR *Unk43A110(int type, BODY *body);  /* ActorAlloc onto an existing body */
void  Unk44EA30(float *q, VEC3 *ang);    /* quaternion from Euler angles */
void  Unk44BAB0(float *q0, float *q1, float *out, float t);   /* slerp */
void  Unk44FA90(VEC3 *ang, float *q);    /* Euler angles from quaternion */
ACTOR *Unk4395F0(int id);              /* finds the actor spawned from record id */
void  Unk456A30(ACTOR *a);              /* onUpdate: follow ACTOR_INST.attach */
int   Unk439A90(void);                  /* counts live creatures */
void  Unk43BF50(ACTOR *a);              /* editor: pick */
void  Unk43CBD0(int type);              /* editor: retype the picked actor */

#endif /* ABH_H */
