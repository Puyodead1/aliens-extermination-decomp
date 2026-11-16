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

/* Calibration of one gun axis (INPUT_STATE.cal), normalised by 0x495810. */
typedef struct GUNAXIS {
    float lo, hi;                   /* raw readings at the screen edges */
    float range;                    /* 0x08: hi - lo */
    float dir;                      /* 0x0C: -1 when lo and hi were swapped */
} GUNAXIS;

/* Per-player control state, 0x318 bytes, array g_input at 0x716243C
   (PLAYER.control points here), updated once a frame by InputUpdate
   (zio.c). The histories are newest first. */
typedef struct INPUT_STATE {
    unsigned int buttons;           /* 0x000: raw bits read this frame */
    unsigned int held[24];          /* 0x004: [0] is the "switch register" */
    unsigned int released[24];      /* 0x064: went up */
    unsigned int pressed[24];       /* 0x0C4: went down */
    int holdFrames[24];             /* 0x124: per bit, frames held */
    int idleFrames[24];             /* 0x184: per bit, frames released */
    int unk1E4;
    int unk1E8;
    int joyRawX;                    /* 0x1EC: (pos - 0x7FFF) / 256 */
    int joyRawY;                    /* 0x1F0 */
    float joyX;                     /* 0x1F4: -1..1 */
    float joyY;                     /* 0x1F8 */
    float joyZ;                     /* 0x1FC */
    float joyR;                     /* 0x200 */
    float aimHistX[24];             /* 0x204: -1..1 */
    float aimHistY[24];             /* 0x264 */
    float aimX;                     /* 0x2C4: weighted mean of the last four */
    float aimY;                     /* 0x2C8 */
    GUNAXIS cal[2];                 /* 0x2CC: gun calibration, x and y */
    GUNAXIS joyCal[2];              /* 0x2EC: used when a joystick answered */
    int unk30C;
    int joyEnabled;                 /* 0x310 */
    int useJoy;                     /* 0x314: setting 27 */
} INPUT_STATE;

/* Mouse state at 0x6089040 (zio.c), written by the GLUT callbacks and
   latched once a frame; the debug mouse handlers read it. */
typedef struct MOUSE {
    int unk00;
    int x, y;                       /* 0x04: this frame */
    int prevX, prevY;               /* 0x0C */
    int rawX, rawY;                 /* 0x14: last callback */
    int alt;                        /* 0x1C */
    int left;                       /* 0x20 */
    int right;                      /* 0x24 */
    int middle;                     /* 0x28 */
    int moved;                      /* 0x2C */
} MOUSE;

typedef struct VEC3 {
    float x, y, z;
} VEC3;

/* A 4x4 matrix passed by value. */
typedef struct MATRIX {
    float m[16];
} MATRIX;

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

/* Gun of a player, 0x28 bytes: PLAYER.guns[0] the rifle, [1] the flame
 * unit, [2] the special weapon. */
typedef struct GUN {
    int type;                       /* 0x00: rifle 0 unlimited, 1 counted ammo; 2 grenades, 4 flame unit, 6 rockets */
    int unk04;                      /* 0x04: set when fired */
    int unk08;
    int unk0C;                      /* 0x0C: 9999999 (unlimited), counted rifle 6 */
    int unk10;                      /* 0x10: 1, counted rifle 600 */
    int unk14;
    int unk18;
    float ammo;                     /* 0x1C: rifle 99, flame unit 100, grenades and rockets 5 */
    int unk20;
    int unk24;
} GUN;

/* What a shot hit, 0x6C bytes (PLAYER.shot, the onTouch hit record). */
typedef struct HIT {
    VEC3 origin;                    /* 0x00: shot ray */
    VEC3 dir;                       /* 0x0C */
    int unk18;
    int unk1C;                      /* 0x1C: set when fired at */
    int kind;                       /* 0x20: 1 scenery, 2 an actor (onTouch), 3 a screen (TvShot) */
    struct ACTOR *actor;            /* 0x24 */
    int part;                       /* 0x28: BODY.parts index, hier.c hit mesh */
    VEC3 pos;                       /* 0x2C */
    VEC3 normal;                    /* 0x38 */
    float dist;                     /* 0x44: along the shot ray */
    char unk48[0x6C - 0x48];
} HIT;

/* Player record, 0x394 bytes, array at 0x7164840 (player.c). */
/* A path or keyframe sample (scene paths, model animation), 0x18 bytes. */
typedef struct PATH_KEY {
    VEC3 pos;
    VEC3 ang;
} PATH_KEY;

typedef struct PLAYER {
    int id;                        /* 0x000: index in g_players */
    int state;                      /* 0x004: PLAYER_* */
    struct INPUT_STATE *control;    /* 0x008 */
    unsigned int color;            /* 0x00C: 0xAA00 player 1, 0xAA0000 player 2 */
    int nameDone;                   /* 0x010: high-score initials entered */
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
    int score;                      /* 0x040 */
    float health;                   /* 0x044: 1.0 full, 0 dead (PlayerDie) */
    float unk048;
    int timer;                      /* 0x04C: frames (60 per second) */
    int unk050;
    int tally[20];                  /* 0x054: [0] warriors, [1] eggs, [2] face huggers, [3] marines hit, [18] powerups */
    int unk0A4;
    int kills;                      /* 0x0A8: high score body count */
    int damage;                     /* 0x0AC: high score damage */
    int missionTime;                /* 0x0B0: frames, for the high scores */
    int levels;                     /* 0x0B4: level bits completed */
    int demo;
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
    VEC3 aimEnd;                    /* 0x294: far end of the shot ray */
    VEC3 aimDir;                    /* 0x2A0 */
    GUN guns[3];                    /* 0x2AC: [0] rifle, [1] flame unit, [2] special weapon */
    HIT shot;                       /* 0x324: what the gun points at (GunShoot) */
    char unk390[0x394 - 0x390];
} PLAYER;

#define PLAYER_IDLE     1
#define PLAYER_JOINED   2
#define PLAYER_PLAYING  4
#define PLAYER_CONTINUE 8
#define PLAYER_GAMEOVER 16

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

/* A triangle of a hit mesh: three vertex indices. */
typedef struct HIT_TRI {
    int v[3];
} HIT_TRI;

/* A hit mesh: triangles over their own vertices (0x18 bytes); a model's
 * collision mesh or one riding on a hierarchy node. */
typedef struct HIER_HIT {
    int vertCount;                  /* 0x00 */
    VEC3 *verts;                    /* 0x04 */
    int triCount;                   /* 0x08 */
    HIT_TRI *tris;                  /* 0x0C */
    float *matrix;                  /* 0x10: node matrix (node index in the file) */
    int enabled;                    /* 0x14 */
} HIER_HIT;

/* A hit mesh's vertices moved into place for a shot test (HitMeshMove),
 * 0x30C bytes. */
typedef struct HIT_WORK {
    char unk00[0xC];
    VEC3 verts[64];                 /* 0x0C */
} HIT_WORK;

/* A zg model: triangle strips over one vertex buffer, optionally compiled
 * to a display list. Skinned meshes (MESH) share the first 0x2C bytes. */
typedef struct MODEL {
    void *tex1;                     /* 0x00 */
    void *tex2;                     /* 0x04 */
    int mode;                       /* 0x08: render mode (ShaderSet) */
    int fmt;                        /* 0x0C: vertex format */
    int vertCount;                  /* 0x10 */
    void *verts;                    /* 0x14 */
    int stripCount;                 /* 0x18 */
    int *strips;                    /* 0x1C: vertices per strip */
    unsigned int list;              /* 0x20: display list */
    int hasList;                    /* 0x24 */
    void (*bind)();                 /* 0x28: binds program and textures */
    PATH_KEY *keys;                 /* 0x2C: keyframes (PathAnimate) */
    int frames;                     /* 0x30 */
    HIER_HIT hit;                   /* 0x34: collision mesh */
    float *matrix;                 /* 0x4C: node matrix of a hierarchy mesh (node index in the file) */
    int visible;                    /* 0x50: hierarchy mesh shown */
    unsigned int color;             /* 0x54: RGBA, kC/xraycolor */
    unsigned int colorTime;         /* 0x58: frames until color is cleared (ctower) */
} MODEL;

/* Model table entry (model.c), 0x14C bytes; the same layout as SKIN with
 * a MODEL in place of the MESH. */
typedef struct MODEL_REC {
    char file[0x40];                /* 0x00: .mxm */
    char tex1[0x40];                /* 0x40 */
    int tex1Id;                     /* 0x80 */
    char tex2[0x40];                /* 0x84 */
    int tex2Id;                     /* 0xC4 */
    unsigned int flags;             /* 0xC8: vertex format and bind (ModelParse) */
    int needed;                     /* 0xCC: wanted by the current level */
    int loaded;                     /* 0xD0 */
    int keep;                       /* 0xD4: survives a level change */
    int stage;                      /* 0xD8 */
    MODEL model;                    /* 0xDC */
    FLOAD load;                     /* 0x138: stepwise loading (ModelRecStep) */
} MODEL_REC;

/* Per-type part of an actor (0x3E0 bytes at ACTOR+0x1E0). */
typedef struct ACTOR_INST {
    float matrix[16];               /* 0x000 */
    float matrix2[16];              /* 0x040 */
    MODEL *model;                   /* 0x080 */
    HIT_WORK work;                  /* 0x084: model hit mesh moved into place */
    char unk390[0x394 - 0x390];
    struct ACTOR *attach;           /* 0x394: actor this part rides on */
    int bone;                       /* 0x398: bone of attach */
    VEC3 attachOfs;                 /* 0x39C: offset in bone space */
    int unk3A8;
    unsigned int texFlags;          /* 0x3AC */
    int tex;                        /* 0x3B0 */
    int unk3B4;
    VEC3 glowPos;                   /* 0x3B8: glow (onEffect) in prop space */
    VEC3 glowColor;                 /* 0x3C4 */
    int unk3D0;                     /* 0x3D0: a type code (SpawnActor) */
    int unk3D4;
    struct ACTOR *actor;            /* 0x3D8: owner */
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
    union {
        char path[0x20];            /* 0x230: path name for the mover */
        char paths[4][0x20];        /* 0x230: warrior script paths */
    };
    void *pathData;                 /* 0x2B0: SceneGetDataB(path) */
    char unk2B4[0x2C0 - 0x2B4];
    char lockdown[0x20];            /* 0x2C0 */
    int lockdownId;                 /* 0x2E0: LockdownFind(lockdown) */
} ACTOR_DEF;

/* Animation player of a creature (AI_CTRL.anim, 0x84 bytes, ai.c). */
typedef struct AI_ANIM {
    int unk00;
    float rate;                     /* 0x04: frames per tick, 1.0 */
    float frame;                    /* 0x08: current animation frame */
    float speed;                    /* 0x0C: frames per tick multiplier */
    float start;                    /* 0x10: first frame of the animation */
    float end;                      /* 0x14: last frame; done runs on reaching it */
    float eventFrame;               /* 0x18: eventFn runs on passing it */
    int eventOnce;                  /* 0x1C: clear eventFn once it has run */
    int (*eventFn)(struct ACTOR *a);    /* 0x20 */
    int (*done)(struct ACTOR *a);       /* 0x24: AnimLoop, AnimHold, ... */
    int unk28;
    int loops;                      /* 0x2C: times the animation reached its end */
    int rootHeight;                 /* 0x30: scale pos.y by the root bone's height */
    VEC3 pos;                       /* 0x34: root motion of the frame */
    float (*quats)[4];              /* 0x40: rotation per bone */
    VEC3 *bonePos;                  /* 0x44: translation per bone */
    int blending;                   /* 0x48: blending into the next animation */
    VEC3 *fromPos;                  /* 0x4C: per bone, blend start */
    VEC3 *toPos;                    /* 0x50 */
    float (*fromQuats)[4];          /* 0x54 */
    float (*toQuats)[4];            /* 0x58 */
    float blend;                    /* 0x5C: blend amount, 0..1 */
    float blendSpeed;               /* 0x60: per frame */
    int slow;                       /* 0x64: plays at half speed */
    int saved;                      /* 0x68: an interrupting animation (AnimInterrupt) is playing */
    float savedFrame;               /* 0x6C: the interrupted animation */
    float savedSpeed;               /* 0x70 */
    float savedStart;               /* 0x74 */
    float savedEnd;                 /* 0x78 */
    int (*savedEventFn)(struct ACTOR *a);   /* 0x7C */
    int (*savedDone)(struct ACTOR *a);      /* 0x80 */
} AI_ANIM;

/* Muzzle flash of a creature's gun, 0x54 bytes (GunfxInit sets it up). */
typedef struct GUNFX {
    char unk00[0x24];
    float unk24;                    /* 0x24: 200 */
    float unk28;                    /* 0x28: 200 */
    int flicker;                    /* 0x2C: flash shown, toggles every 4 frames */
    int flicker2;                   /* 0x30: toggles every 3 frames */
    int unk34;
    int life;                       /* 0x38: frames, 150 */
    int active;                     /* 0x3C */
    int unk40;
    float wobble;                   /* 0x44 */
    float unk48;                    /* 0x48: 0.6 */
    float angle;                    /* 0x4C: billboard rotation */
    float size;                     /* 0x50: billboard size */
} GUNFX;

/* AI state machine of a creature (BODY.ai). */
typedef struct AI_CTRL {
    unsigned int timer;             /* 0x00: frames in the current state */
    float unk04;                    /* 0x04: 200 */
    int unk08;                      /* 0x08: AiTick count */
    int unk0C;                      /* 0x0C: AiTick: Chance(unk04) came up */
    float unk10;                    /* 0x10: 1/60 */
    char unk14[0x18 - 0x14];
    float unk18;                    /* 0x18: 1.0 */
    AI_ANIM anim;                   /* 0x1C */
    int unkA0;
    int unkA4;
    AI_PARAMS *defParams;           /* 0xA8: the spawn record's */
    unsigned int *script;           /* 0xAC: next opcode word in defParams */
    unsigned int state;             /* 0xB0 */
    unsigned int prevState;         /* 0xB4 */
    int unkB8;                      /* 0xB8 */
    char unkBC[0xC8 - 0xBC];
    VEC3 target;                    /* 0xC8: point to walk to */
    VEC3 camPos;                    /* 0xD4: slug: target in camera space while it clings to the screen */
    VEC3 jumpFrom;                  /* 0xE0: leap start (warrior) */
    VEC3 jumpTo;                    /* 0xEC */
    float jumpStart;                /* 0xF8: animation frames of the leap */
    float jumpEnd;                  /* 0xFC */
    int unk100;                     /* 0x100: egg: frames until it opens */
    int unk104;                     /* 0x104: jarhead: 0xFF once shot */
    float camDist;                  /* 0x108 */
    char unk10C[0x118 - 0x10C];
    int waitLoops;                  /* 0x118: script waits until anim.loops reaches it */
    int unk11C;
    int onPath;                     /* 0x120: follows the camera path */
    struct QANIM *attackAnim;       /* 0x124 */
    int unk128;
    int unk12C;
    int unk130;                     /* 0x130: 1; lets a hit interrupt the animation */
    int unk134;                     /* 0x134: synth: muzzle flash on alternate frames */
    GUNFX gun;                      /* 0x138: synth */
} AI_CTRL;

/* Animated skeleton of a creature: one 4x4 matrix per bone (MESH.bones of
 * them). pos is the translation row of the root bone. */
typedef struct SKEL {
    union {
        float bones[64][16];        /* 0x000 */
        struct {
            char unk000[0x30];
            VEC3 pos;               /* 0x030 */
        };
    };
} SKEL;

/* Per-part hit state; flash counts down after a hit. */
typedef struct BODY_PART {
    int unk0;
    int flash;
} BODY_PART;

struct MESH;

/* A collision sphere riding on a bone (0x28 bytes). */
typedef struct BONE_SPHERE {
    VEC3 ofs;                       /* 0x00: in bone space */
    float radius;                   /* 0x0C */
    VEC3 pos;                       /* 0x10: in the world */
    float radiusSq;                 /* 0x1C */
    int bone;                       /* 0x20 */
    float *matrix;                  /* 0x24: the bone's, in BODY.skel */
} BONE_SPHERE;

/* Collision volume of a creature (BODY.coll, 0x1C bytes): a bounding
   sphere round the skeleton's root and spheres on the bones. */
typedef struct BODY_COLL {
    float radius;                   /* 0x00: BodyCollInit */
    float radiusSq;                 /* 0x04 */
    float unk08;                    /* 0x08: ACTOR_TYPE.unk1C */
    int unk0C;
    int count;                      /* 0x10 */
    int ready;                      /* 0x14: set by BodyCollUpdate */
    BONE_SPHERE *spheres;           /* 0x18 */
} BODY_COLL;

/* Creature body (ACTOR.body). */
typedef struct BODY {
    float matrix[16];               /* 0x000: actor placement */
    float rootMatrix[16];           /* 0x040: parent of the root bones */
    struct MESH *meshes[4];         /* 0x080: by ACTOR.lod */
    struct MESH *extra;             /* 0x090: drawn on top (e.g. a held item) */
    struct MESH *shadow;            /* 0x094: shadow volume mesh */
    char *boneData;                 /* 0x098: copy of meshes[0]->boneData */
    SKEL *skel;                     /* 0x09C */
    BODY_PART *parts;               /* 0x0A0 */
    char *animData;                 /* 0x0A4: animation file (BodySetAnim) */
    int animStride;                 /* 0x0A8: bytes per frame */
    int animFlags;                  /* 0x0AC */
    AI_CTRL ai;                     /* 0x0B0 */
    BODY_COLL coll;                 /* 0x23C */
    int unk258;
    int texId;                      /* 0x25C: replacement texture */
    char unk260[0x268 - 0x260];
    int unk268;
    char unk26C[0x270 - 0x26C];
    int unk270;
    VEC3 radarPos;                  /* 0x274: blip position (hud.c) */
    float radarAlpha;               /* 0x280 */
    int radarInside;                /* 0x284: inside the sweep last frame */
    int unk288;
    struct ACTOR *actor;            /* 0x28C: owner */
} BODY;

/* Game object (enemies, pickups, ...). Only the fields used so far are
 * named; the size is at least 0x5E8. */
typedef struct ACTOR ACTOR;
typedef int (*ACTOR_CB)(ACTOR *a);
struct ACTOR {
    int list;                       /* 0x000: 1 free, 2 allocated, 4 linked, 8 removed */
    int next;                       /* 0x004: g_actors index, -1 = end */
    int index;                      /* 0x008: own g_actors index */
    int unk00C;
    ACTOR_DEF *def;                 /* 0x010 */
    int unk014;                     /* 0x014: type & 0xFF0000: 0x10000 creature, 0x20000 prop, 0x40000 hierarchy */
    int state;                      /* 0x018 */
    float health;                   /* 0x01C: 1.0 = full */
    int unk020;
    float pathT;                    /* 0x024: position along pathKeys */
    float pathStart;                /* 0x028: PathStep wraps back to it */
    float pathEnd;                  /* 0x02C: last key */
    float pathStep;                 /* 0x030: added to pathT per frame */
    float pathSpeed;                /* 0x034: units per frame (PathUpdateSpeed) */
    float pathFrame;                /* 0x038: camera frame at PathStart */
    PATH_KEY *pathKeys;             /* 0x03C */
    PLAYER *prey;                   /* 0x040: the player it goes after (PlayerNextAlive) */
    ACTOR *parent;                  /* 0x044: SpawnChild */
    int unk048;
    int unk04C;                     /* 0x04C: was on screen (SpawnUpdate pop-out check) */
    int unk050;                     /* 0x050: 1 */
    unsigned int type;              /* 0x054 */
    int unk058;                     /* 0x058: 1 */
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
    int unk12C;
    int moving;                     /* 0x130 */
    VEC3 vel;                       /* 0x134 */
    float unk140;
    float gravity;                  /* 0x144 */
    float unk148;
    char unk14C[0x158 - 0x14C];
    float unk158;
    float unk15C;
    float unk160;
    float unk164;
    float unk168;
    float unk16C;
    char unk170[0x17C - 0x170];
    int unk17C;
    float unk180;                   /* 0x180: ground height below the spawn point */
    int unk184;
    float unk188;                   /* 0x188: 0.75 */
    char unk18C[0x190 - 0x18C];
    int wobble;                     /* 0x190 */
    int unk194;
    float unk198;                   /* 0x198: 0.3 */
    float unk19C;                   /* 0x19C: unk198 squared */
    float unk1A0;                   /* 0x1A0: distance moved this frame (ActorFall) */
    int unk1A4;
    int unk1A8;
    int unk1AC;
    char unk1B0[0x1B4 - 0x1B0];
    int channel;                    /* 0x1B4: sound channel (SoundNextChannel) */
    int lod;                        /* 0x1B8: BODY.meshes index */
    int unk1BC;
    unsigned int age;               /* 0x1C0: frames */
    int unk1C4;
    int unk1C8;
    int unk1CC;
    float spin[2];                  /* 0x1D0 */
    BODY *body;                     /* 0x1D8 */
    struct HIER *hier;              /* 0x1DC: hier.c objects */
    ACTOR_INST inst;                /* 0x1E0 */
    int  (*onInit)(ACTOR *a);       /* 0x5C0 */
    int  (*unk5C4)(ACTOR *a);       /* 0x5C4: ActorCallType */
    int  (*onShot)(ACTOR *a, PLAYER *p, HIT *hit);    /* 0x5C8: the player's shot against it */
    int  (*onTouch)(ACTOR *a, PLAYER *p, char *hit);   /* 0x5CC */
    void (*onUpdate)(ACTOR *a);     /* 0x5D0 */
    int  (*onDraw)(ACTOR *a);       /* 0x5D4 */
    int  (*onDrawShadow)(ACTOR *a); /* 0x5D8 */
    int  (*onEffect)(ACTOR *a);     /* 0x5DC */
    int unk5E0;
    int  (*onHitTest)(ACTOR *a, VEC3 *p, float radius);   /* 0x5E4 */
};

/* A light, 0xA4 bytes (light.c). Level lights come from .lgt files and
 * switch on and off at camera frames; LightAdd copies one into the active
 * list, where it stays until the camera passes its end frame (an end of 0
 * makes a light for one frame). */
typedef struct LIGHT {
    int id;                         /* 0x00 */
    float start;                    /* 0x04: camera frame it comes on */
    float lockTime;                 /* 0x08: and not before this LockdownTimer */
    float end;                      /* 0x0C: camera frame it goes off */
    char name[0x20];                /* 0x10 */
    unsigned int flags;             /* 0x30: LIGHT_* */
    VEC3 pos;                       /* 0x34: direction for LIGHT_SUN */
    VEC3 dir;                       /* 0x40: from the viewer, view space */
    float unk4C;
    VEC3 color;                     /* 0x50 */
    VEC3 lit;                       /* 0x5C: color scaled by weight */
    VEC3 half;                      /* 0x68: half vector */
    float range;                    /* 0x74 */
    int unk78;
    int blink;                      /* 0x7C: LIGHT_BLINK half period */
    unsigned int life;              /* 0x80: LIGHT_TIMED */
    int unk84;
    int key;                        /* 0x88: LIGHT_PATH: camera key */
    int keyStart;                   /* 0x8C */
    int keyEnd;                     /* 0x90 */
    int keyStep;                    /* 0x94 */
    float weight;                   /* 0x98: strength at the viewer (sorting) */
    int age;                        /* 0x9C */
    struct LIGHT *src;              /* 0xA0: light it was copied from */
} LIGHT;

#define LIGHT_STATIC 0x0002         /* level light: not in the dynamic list */
#define LIGHT_SUN    0x0010         /* directional */
#define LIGHT_POINT  0x0020
#define LIGHT_CAMERA 0x0100         /* the light on the camera */
#define LIGHT_BLINK  0x0400
#define LIGHT_TIMED  0x0800         /* goes off after life */
#define LIGHT_PATH   0x1000         /* runs along the camera path */

/* Explosion (blast.c), 0x34 bytes. */
typedef struct BLAST {
    VEC3 pos;                       /* 0x00 */
    int frame;                      /* 0x0C: sprite frame; set negative to delay the start */
    float size;                     /* 0x10 */
    float damage;                   /* 0x14 */
    unsigned int rgb;               /* 0x18 */
    int alpha;                      /* 0x1C */
    int active;                     /* 0x20 */
    int pending;                    /* 0x24: damage test still to come */
    int lit;                        /* 0x28: lights the scene */
    int instant;                    /* 0x2C: damage test on the first frame, not frame 20 */
    PLAYER *owner;                  /* 0x30 */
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
    int pool;                       /* 0x08: memory pool (g_memPool) when loaded */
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

/* Operator adjustment or audit counter (settings.c), 0x78 bytes. */
typedef struct SETTING {
    int value;
    int def;                        /* 0x04 */
    int min;                        /* 0x08 */
    int max;                        /* 0x0C */
    char *(*format)(struct SETTING *s); /* 0x10: value as text */
    char name[0x20];                /* 0x14 */
    char help[0x40];                /* 0x34 */
    float avg;                      /* 0x74: value per game, filled on demand */
} SETTING;

/* Header of ABH.ADJ (settings.c). */
typedef struct ADJHEADER {
    int magic;                      /* 'PMAD' */
    int unk04;
    unsigned int serial;            /* 0x08: volume serial of the disk */
    unsigned int checksum;          /* 0x0C: CRC-32 of the values */
    int size;                       /* 0x10: bytes of values */
    int dirty;                      /* 0x14: values changed since the last save */
    int unk18;
    int unk1C;
} ADJHEADER;

enum {
    SET_ADJ_FIRST,                       /* 0 0x00 */
    SET_MASTER_VOLUME,                   /* 1 0x01 */
    SET_ATTRACT_VOLUME,                  /* 2 0x02 */
    SET_PLAY_ATTRACT_SOUNDS,             /* 3 0x03 */
    SET_WATCHDOG,                        /* 4 0x04 */
    SET_GAMMA,                           /* 5 0x05 */
    SET_COIN_SLOT_1_UNITS,               /* 6 0x06 */
    SET_COIN_SLOT_2_UNITS,               /* 7 0x07 */
    SET_COIN_SLOT_3_UNITS,               /* 8 0x08 */
    SET_COIN_SLOT_4_UNITS,               /* 9 0x09 */
    SET_CREDITS_TO_START,                /* 10 0x0A */
    SET_CREDITS_TO_CONTINUE,             /* 11 0x0B */
    SET_MAXIMUM_CREDITS,                 /* 12 0x0C */
    SET_FREE_PLAY,                       /* 13 0x0D */
    SET_INSERT_COIN_MESSAGE,             /* 14 0x0E */
    SET_TICKET_DISPENSER,                /* 15 0x0F */
    SET_IDEAL_PAYOUT,                    /* 16 0x10 */
    SET_TICKET_MINIMUM,                  /* 17 0x11 */
    SET_DISPENSE_WHILE_PLAYING,          /* 18 0x12 */
    SET_TICKET_MAXIMUM,                  /* 19 0x13 */
    SET_MINIMUM_GAME_TIME,               /* 20 0x14 */
    SET_MINIMUM_BOSS_FIGHT_TIME,         /* 21 0x15 */
    SET_MINIMUM_RECOVERY_TIME,           /* 22 0x16 */
    SET_CHESTBURSTER_BLOOD,              /* 23 0x17 */
    SET_CHESTBURSTER_GORE,               /* 24 0x18 */
    SET_SELECT_SCREEN,                   /* 25 0x19 */
    SET_GAME_VERSION,                    /* 26 0x1A */
    SET_CONTROLLER_TYPE,                 /* 27 0x1B */
    SET_LETHALNESS,                      /* 28 0x1C */
    SET_BOSS1_AGGRESSIVENESS,            /* 29 0x1D */
    SET_BOSS1_HEARTINESS,                /* 30 0x1E */
    SET_BOSS1_LETHALNESS,                /* 31 0x1F */
    SET_GUN_OUTPUT_CONTROL,              /* 32 0x20 */
    SET_GUN_INPUT_CONTROL,               /* 33 0x21 */
    SET_GUN_KICKER,                      /* 34 0x22 */
    SET_GUN_LED,                         /* 35 0x23 */
    SET_P1_GUN_POWER,                    /* 36 0x24 */
    SET_P2_GUN_POWER,                    /* 37 0x25 */
    SET_GUN_BOARD_REVISION,              /* 38 0x26 */
    SET_BOSS2_AGGRESSIVENESS,            /* 39 0x27 */
    SET_BOSS2_HEARTINESS,                /* 40 0x28 */
    SET_BOSS2_LETHALNESS,                /* 41 0x29 */
    SET_BOSS3_AGGRESSIVENESS,            /* 42 0x2A */
    SET_BOSS3_HEARTINESS,                /* 43 0x2B */
    SET_BOSS3_LETHALNESS,                /* 44 0x2C */
    SET_BOSS4_AGGRESSIVENESS,            /* 45 0x2D */
    SET_BOSS4_HEARTINESS,                /* 46 0x2E */
    SET_BOSS4_LETHALNESS,                /* 47 0x2F */
    SET_1P_LAGTIME,                      /* 48 0x30 */
    SET_L1_VERTEX_LIGHT,                 /* 49 0x31 */
    SET_L1_DYNAMIC_LIGHT,                /* 50 0x32 */
    SET_L1_CAMERA_LIGHT,                 /* 51 0x33 */
    SET_L2_VERTEX_LIGHT,                 /* 52 0x34 */
    SET_L2_DYNAMIC_LIGHT,                /* 53 0x35 */
    SET_L2_CAMERA_LIGHT,                 /* 54 0x36 */
    SET_L3_VERTEX_LIGHT,                 /* 55 0x37 */
    SET_L3_DYNAMIC_LIGHT,                /* 56 0x38 */
    SET_L3_CAMERA_LIGHT,                 /* 57 0x39 */
    SET_L4_VERTEX_LIGHT,                 /* 58 0x3A */
    SET_L4_DYNAMIC_LIGHT,                /* 59 0x3B */
    SET_L4_CAMERA_LIGHT,                 /* 60 0x3C */
    SET_ADJ_LAST,                        /* 61 0x3D */
    SET_AUD_FIRST,                       /* 62 0x3E */
    SET_COIN_1,                          /* 63 0x3F */
    SET_COIN_2,                          /* 64 0x40 */
    SET_COIN_3,                          /* 65 0x41 */
    SET_COIN_4,                          /* 66 0x42 */
    SET_PAID_CREDITS,                    /* 67 0x43 */
    SET_UNSPENT_CREDITS,                 /* 68 0x44 */
    SET_TOTAL_GAMES,                     /* 69 0x45 */
    SET_PLAYER_1_STARTS,                 /* 70 0x46 */
    SET_PLAYER_2_STARTS,                 /* 71 0x47 */
    SET_PLAYER_3_STARTS,                 /* 72 0x48 */
    SET_PLAYER_4_STARTS,                 /* 73 0x49 */
    SET_PLAYER_1_FINISHES,               /* 74 0x4A */
    SET_PLAYER_2_FINISHES,               /* 75 0x4B */
    SET_PLAYER_3_FINISHES,               /* 76 0x4C */
    SET_PLAYER_4_FINISHES,               /* 77 0x4D */
    SET_PLAY_TIME,                       /* 78 0x4E */
    SET_UP_TIME,                         /* 79 0x4F */
    SET_1P_TIME,                         /* 80 0x50 */
    SET_2P_TIME,                         /* 81 0x51 */
    SET_3P_TIME,                         /* 82 0x52 */
    SET_4P_TIME,                         /* 83 0x53 */
    SET_AVERAGE_SCORE,                   /* 84 0x54 */
    SET_TICKETS_WON,                     /* 85 0x55 */
    SET_AVERAGE_TIX,                     /* 86 0x56 */
    SET_TIX_DISPENSED_1,                 /* 87 0x57 */
    SET_TIX_DISPENSED_2,                 /* 88 0x58 */
    SET_TIX_DISPENSED_3,                 /* 89 0x59 */
    SET_TIX_DISPENSED_4,                 /* 90 0x5A */
    SET_HIGH_SCORE,                      /* 91 0x5B */
    SET_HIGH_TICKET,                     /* 92 0x5C */
    SET_INITIAL_STARTS,                  /* 93 0x5D */
    SET_CONTINUE_01,                     /* 94 0x5E */
    SET_CONTINUE_02,                     /* 95 0x5F */
    SET_CONTINUE_03,                     /* 96 0x60 */
    SET_CONTINUE_04,                     /* 97 0x61 */
    SET_CONTINUE_05,                     /* 98 0x62 */
    SET_CONTINUE_06,                     /* 99 0x63 */
    SET_CONTINUE_07,                     /* 100 0x64 */
    SET_CONTINUE_08,                     /* 101 0x65 */
    SET_CONTINUE_09,                     /* 102 0x66 */
    SET_CONTINUE_10,                     /* 103 0x67 */
    SET_CONTINUE_11,                     /* 104 0x68 */
    SET_CONTINUE_12,                     /* 105 0x69 */
    SET_CONTINUE_13,                     /* 106 0x6A */
    SET_CONTINUE_14,                     /* 107 0x6B */
    SET_CONTINUE_15,                     /* 108 0x6C */
    SET_CONTINUE_16,                     /* 109 0x6D */
    SET_CONTINUE_17,                     /* 110 0x6E */
    SET_CONTINUE_18,                     /* 111 0x6F */
    SET_CONTINUE_19,                     /* 112 0x70 */
    SET_CONTINUE_OVER_19,                /* 113 0x71 */
    SET_AUD_CONTINUE_TOTAL,              /* 114 0x72 */
    SET_AUD_CONTINUE_AVG,                /* 115 0x73 */
    SET_TIME_0_20,                       /* 116 0x74 */
    SET_TIME_0_40,                       /* 117 0x75 */
    SET_TIME_1_00,                       /* 118 0x76 */
    SET_TIME_1_20,                       /* 119 0x77 */
    SET_TIME_1_40,                       /* 120 0x78 */
    SET_TIME_2_00,                       /* 121 0x79 */
    SET_TIME_2_20,                       /* 122 0x7A */
    SET_TIME_2_40,                       /* 123 0x7B */
    SET_TIME_3_00,                       /* 124 0x7C */
    SET_TIME_3_20,                       /* 125 0x7D */
    SET_TIME_3_40,                       /* 126 0x7E */
    SET_TIME_4_00,                       /* 127 0x7F */
    SET_TIME_4_20,                       /* 128 0x80 */
    SET_TIME_4_40,                       /* 129 0x81 */
    SET_TIME_5_00,                       /* 130 0x82 */
    SET_TIME_5_20,                       /* 131 0x83 */
    SET_TIME_5_40,                       /* 132 0x84 */
    SET_TIME_6_00,                       /* 133 0x85 */
    SET_TIME_6_20,                       /* 134 0x86 */
    SET_TIME_6_40,                       /* 135 0x87 */
    SET_TIME_7_00,                       /* 136 0x88 */
    SET_TIME_7_20,                       /* 137 0x89 */
    SET_TIME_7_40,                       /* 138 0x8A */
    SET_TIME_8_00,                       /* 139 0x8B */
    SET_TIME_8_20,                       /* 140 0x8C */
    SET_TIME_8_40,                       /* 141 0x8D */
    SET_TIME_9_00,                       /* 142 0x8E */
    SET_TIME_9_20,                       /* 143 0x8F */
    SET_TIME_9_40,                       /* 144 0x90 */
    SET_TIME_10_00,                      /* 145 0x91 */
    SET_TIME_OVER_10_00,                 /* 146 0x92 */
    SET_INITIAL_START_AVG_TIME,          /* 147 0x93 */
    SET_CONTINUE_START_AVG_TIME,         /* 148 0x94 */
    SET_CONTINUE_PERCENTAGE,             /* 149 0x95 */
    SET_LEVEL_1_START,                   /* 150 0x96 */
    SET_LEVEL_1_FINISH,                  /* 151 0x97 */
    SET_LEVEL_1_TIME,                    /* 152 0x98 */
    SET_LEVEL_1_BOSS_START,              /* 153 0x99 */
    SET_LEVEL_1_BOSS_FINISH,             /* 154 0x9A */
    SET_LEVEL_1_BOSS_TIME,               /* 155 0x9B */
    SET_LEVEL_2_START,                   /* 156 0x9C */
    SET_LEVEL_2_FINISH,                  /* 157 0x9D */
    SET_LEVEL_2_TIME,                    /* 158 0x9E */
    SET_LEVEL_2_BOSS_START,              /* 159 0x9F */
    SET_LEVEL_2_BOSS_FINISH,             /* 160 0xA0 */
    SET_LEVEL_2_BOSS_TIME,               /* 161 0xA1 */
    SET_LEVEL_3_START,                   /* 162 0xA2 */
    SET_LEVEL_3_FINISH,                  /* 163 0xA3 */
    SET_LEVEL_3_TIME,                    /* 164 0xA4 */
    SET_LEVEL_3_BOSS_START,              /* 165 0xA5 */
    SET_LEVEL_3_BOSS_FINISH,             /* 166 0xA6 */
    SET_LEVEL_3_BOSS_TIME,               /* 167 0xA7 */
    SET_LEVEL_4_START,                   /* 168 0xA8 */
    SET_LEVEL_4_FINISH,                  /* 169 0xA9 */
    SET_LEVEL_4_TIME,                    /* 170 0xAA */
    SET_LEVEL_4_BOSS_START,              /* 171 0xAB */
    SET_LEVEL_4_BOSS_FINISH,             /* 172 0xAC */
    SET_LEVEL_4_BOSS_TIME,               /* 173 0xAD */
    SET_GAME_COMPLETED,                  /* 174 0xAE */
    SET_SHOTS,                           /* 175 0xAF */
    SET_HITS,                            /* 176 0xB0 */
    SET_ROCKETS_SHOT,                    /* 177 0xB1 */
    SET_GRENADES_SHOT,                   /* 178 0xB2 */
    SET_FLAME_SHOT,                      /* 179 0xB3 */
    SET_TIME_W_M41A,                     /* 180 0xB4 */
    SET_TIME_W_9MM,                      /* 181 0xB5 */
    SET_GUN_KICKS_LEFT,                  /* 182 0xB6 */
    SET_GUN_KICKS_RIGHT,                 /* 183 0xB7 */
    SET_AMMO_COLLECTED,                  /* 184 0xB8 */
    SET_GRENADES_COLLECTED,              /* 185 0xB9 */
    SET_ROCKETS_COLLECTED,               /* 186 0xBA */
    SET_FLAME_COLLECTED,                 /* 187 0xBB */
    SET_HEALTH_COLLECTED,                /* 188 0xBC */
    SET_POWERUPS_MISSED,                 /* 189 0xBD */
    SET_MARINES_SHOT,                    /* 190 0xBE */
    SET_MARINE_WARNING,                  /* 191 0xBF */
    SET_AMMO_WARNING,                    /* 192 0xC0 */
    SET_GRENADE_WARNING,                 /* 193 0xC1 */
    SET_FLAME_WARNING,                   /* 194 0xC2 */
    SET_AUD_LAST,                        /* 195 0xC3 */
    SET_SYS_FIRST,                       /* 196 0xC4 */
    SET_LIFETIME_COIN_COUNT,             /* 197 0xC5 */
    SET_TICKET_ERROR_1,                  /* 198 0xC6 */
    SET_TICKET_ERROR_2,                  /* 199 0xC7 */
    SET_TICKET_ERROR_3,                  /* 200 0xC8 */
    SET_TICKET_ERROR_4,                  /* 201 0xC9 */
    SET_TICKET_PAYOUT_GAMES,             /* 202 0xCA */
    SET_TICKET_PAYOUT_TOTAL,             /* 203 0xCB */
    SET_TICKET_PAYOUT_FACTOR,            /* 204 0xCC */
    SET_SYS_LAST,                        /* 205 0xCD */
    SET_EEPROM_FIRST,                    /* 206 0xCE */
    SET_EEPROM_CHECKSUM,                 /* 207 0xCF */
    SET_EEPROM_CHECKSUM_START,           /* 208 0xD0 */
    SET_EEPROM_CREDITS_1,                /* 209 0xD1 */
    SET_EEPROM_CREDITS_2,                /* 210 0xD2 */
    SET_EEPROM_CREDITS_3,                /* 211 0xD3 */
    SET_EEPROM_CREDITS_4,                /* 212 0xD4 */
    SET_EEPROM_VOLUMEGAME,               /* 213 0xD5 */
    SET_EEPROM_VOLUMEATT,                /* 214 0xD6 */
    SET_EEPROM_TIXNOW1,                  /* 215 0xD7 */
    SET_EEPROM_TIXNOW2,                  /* 216 0xD8 */
    SET_EEPROM_TIXNOW3,                  /* 217 0xD9 */
    SET_EEPROM_TIXNOW4,                  /* 218 0xDA */
    SET_EEPROM_TIXLATER1,                /* 219 0xDB */
    SET_EEPROM_TIXLATER2,                /* 220 0xDC */
    SET_EEPROM_TIXLATER3,                /* 221 0xDD */
    SET_EEPROM_TIXLATER4,                /* 222 0xDE */
    SET_EEPROM_IP12,                     /* 223 0xDF */
    SET_EEPROM_IP34,                     /* 224 0xE0 */
    SET_EEPROM_COINMETER_1,              /* 225 0xE1 */
    SET_EEPROM_COINMETER_2,              /* 226 0xE2 */
    SET_EEPROM_COINMETER_3,              /* 227 0xE3 */
    SET_EEPROM_COINMETER_4,              /* 228 0xE4 */
    SET_EEPROM_GUNCALIB0X,               /* 229 0xE5 */
    SET_EEPROM_GUNCALIB0X2,              /* 230 0xE6 */
    SET_EEPROM_GUNCALIB0Y,               /* 231 0xE7 */
    SET_EEPROM_GUNCALIB0Y2,              /* 232 0xE8 */
    SET_EEPROM_GUNCALIB1X,               /* 233 0xE9 */
    SET_EEPROM_GUNCALIB1X2,              /* 234 0xEA */
    SET_EEPROM_GUNCALIB1Y,               /* 235 0xEB */
    SET_EEPROM_GUNCALIB1Y2,              /* 236 0xEC */
    SET_EEPROM_CHECKSUM_END,             /* 237 0xED */
    SET_EEPROM_LAST,                     /* 238 0xEE */
};

#define NUM_SETTINGS 239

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

/* A collision sphere on a bone in a .mxs file, 0x14 bytes. */
typedef struct MESH_SPHERE {
    int bone;                       /* 0x00 */
    VEC3 ofs;                       /* 0x04: in bone space */
    float radius;                   /* 0x10 */
} MESH_SPHERE;

/* Skinned mesh (skins.c), 0x4C bytes; the arrays point into the loaded
 * .mxs file. */
typedef struct MESH {
    void *tex1;                     /* 0x00 */
    void *tex2;                     /* 0x04 */
    int mode;                       /* 0x08: 0xB00 */
    int fmt;                        /* 0x0C: vertex format (ShaderSetArrays) */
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
    int sphereCount;                /* 0x40 */
    struct MESH_SPHERE *spheres;    /* 0x44: collision spheres (BodyCollInit) */
    float lodDist;                  /* 0x48: set by SkinAttach */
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
extern ACTOR *g_actorList;              /* 0x71638CC: head of the live actors */
extern int g_actorCount;                /* 0x71638D0 */
extern ACTOR *g_unk71638DC;
extern int g_unk71638E0;
extern float g_unk71636FC[16];          /* camera rotation (editor placement) */
extern struct LIGHT *g_lights[3];         /* 0x71635A0: scene lights */
extern int g_unk71637D0;                /* frame counter (blinking, text cycling) */
extern float g_unk716363C[16];
extern float g_unk71636BC[16];
extern float g_radarHeading[10];
extern int g_radarAhead;
extern int g_missionTime;
extern int g_volumeShow;
extern int g_unkA0A594;
extern unsigned int g_unk7163818;
extern float g_gameVolume;
extern float g_attractVolume;
extern float g_attractPercent;
extern int g_unk71638C4;
extern int g_unk71638C8;
extern unsigned int g_unk71638F0;          /* culling view matrix */
extern int g_unk7163920;
extern SKIN *g_skinTab;                 /* 0x716392C */
extern int g_skinCount;                 /* 0x7163930 */
extern VEC3 g_unkA05728;               /* owner unknown, a zero vector */
extern float g_rotY90[4];               /* 0x520F48: Euler angles, quarter turn about Y */
extern int g_unkA058B8, g_unkA058BC;    /* SpawnActor counters, owner unknown */
extern int g_memPool;
extern void (__stdcall *g_glActiveTextureARB)(unsigned int unit);
extern int g_unk71637CC;

/* ARB extension entry points, from wglGetProcAddress at 0x491E20. */
extern void (__stdcall *g_glClientActiveTextureARB)(unsigned int unit);
extern unsigned int (__stdcall *g_glCreateShaderObjectARB)(unsigned int type);
extern void (__stdcall *g_glShaderSourceARB)(unsigned int sh, int count, char **src, int *len);
extern void (__stdcall *g_glCompileShaderARB)(unsigned int sh);
extern unsigned int (__stdcall *g_glCreateProgramObjectARB)(void);
extern void (__stdcall *g_glAttachObjectARB)(unsigned int prog, unsigned int sh);
extern void (__stdcall *g_glLinkProgramARB)(unsigned int prog);
extern void (__stdcall *g_glUseProgramObjectARB)(unsigned int prog);
extern void (__stdcall *g_glUniform1fARB)(int loc, float x);
extern void (__stdcall *g_glUniform3fARB)(int loc, float x, float y, float z);
extern void (__stdcall *g_glUniform4fARB)(int loc, float x, float y, float z, float w);
extern void (__stdcall *g_glUniform1iARB)(int loc, int x);
extern void (__stdcall *g_glGetInfoLogARB)(unsigned int obj, int max, int *len, char *log);
extern int (__stdcall *g_glGetUniformLocationARB)(unsigned int prog, char *name);
extern int (__stdcall *g_glGetAttribLocationARB)(unsigned int prog, char *name);
extern void (__stdcall *g_glVertexAttribPointerARB)(unsigned int index, int size, unsigned int type,
                                                    unsigned char norm, int stride, void *ptr);
extern void (__stdcall *g_glEnableVertexAttribArrayARB)(unsigned int index);
extern void (__stdcall *g_glDisableVertexAttribArrayARB)(unsigned int index);
extern TEXTURE g_textures[];
extern int g_visionTex;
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
extern int g_settingsReset;
extern unsigned int g_auditFrames;
extern int g_freeCam;                   /* 0x71633E8 */
extern float g_seekFrame;               /* 0x7163578 */
extern float g_viewMatrixInv[16];       /* 0x71635FC */
extern float g_unk716367C[16];
extern float g_focalX, g_focalY;        /* 0x716373C */
extern float g_screenCX, g_screenCY;    /* 0x7163744 */
extern float g_fov;                     /* 0x7163754 */
extern float g_tanHalfFov;              /* 0x7163770 */
extern float g_unk7163774[16];
extern float g_unk71637B4, g_unk71637B8;
extern int g_bossCamTime;               /* 0x71638C0 */
extern unsigned int g_upSeconds;
extern unsigned int g_lastSave;
extern unsigned int g_diskSerial;
extern SETTING g_settings[NUM_SETTINGS];
extern int g_unk7163A34, g_unk7163A38, g_unk7163A3C, g_unk7163A40;
extern IMAGE g_sprites[];                /* HUD atlas, texture 1 */
extern IMAGE g_sprites46[];
extern IMAGE g_unk9F06C0[];             /* image table, owner unknown */
extern IMAGE g_unk9F0BA0[];             /* spark frames (ctower), owner unknown */
extern INPUT_STATE g_input[4];          /* 0x716243C */
extern char g_version[];                /* 0x71633C0: "VERSION 1.0.2" */
extern char g_menuMsg[];                /* 0x7163E44: operator menu message */
extern int g_menuMsgTime;               /* 0x7163F44: frames left to show it */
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

/* ---- hid.c (0x4608C0..0x462521) --------------------------------------- */
int   GunVersion(int n);
int   IoVersion(void);
void  GunInitRecoil(void);
void  SetDigitsRaw(int idx, unsigned char hi, unsigned char lo);
int   GunSend(int idx, char a, char b, char c);
int   KeyboardScan(void);

/* ---- menu.c (0x481910..0x485EAB) -------------------------------------- */
void  MenuStart(void);
void  MenuEnter(void);
void  MenuMessage(char *text);

/* ---- not decompiled yet (src/stubs.c) ---------------------------------- */
int   __cdecl main(int argc, char **argv);      /* 0x44AA60 */
float FastSin(float x);                         /* 0x44F340, polynomial */
float FastCos(float x);                         /* 0x44F460, polynomial */
void *PoolAlloc(int pool, int size);            /* 0x496000 */
int   PoolRelease(int pool, void *top);         /* 0x496100: free back to top */
int   ZsysPowerup(void);                        /* 0x496AC0 */
void  __cdecl Display(void);                    /* 0x496E10 */

void  MatMul(float *a, float *b, float *out);   /* 0x44B950 */
void  MatrixFromEuler(float *m, VEC3 *ang);     /* 0x44DA10 */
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
void  HudGameOver(void);
void  HudFadeOut(void);
void  HudStatsSkip(PLAYER *p);
void  HudStats(void);
void  MeshBindPowerup(MESH *mesh);                    /* MODEL.bind */

/* Called from queen.c; names and return types provisional. */
void  MatTransform(VEC3 *v, float *m, VEC3 *out);
void  MatRotate(VEC3 *v, float *m, VEC3 *out);
void  BossBarDraw(int bar, float health, float armor, int flags, float unused);
void  BossBarResetTrail(int bar, float health, float armor);
void  BossBarHold(void);
void  VolumeBarDraw(void);
void  Unk47FA80(void);

/* settings.c */
void  SettingSet(int id, int value);
void  SettingAdd(int id, int delta);
int   SettingGet(int id);
float SettingGetF(int id);
int   SettingSum(int first, int last);
void  SettingMax(int id, int value);
void  SettingAverageAll(int n);
void  SettingAverage(int id, int n);
void  SettingDefaults(int first, int last);
void  AudUpdate(int frames);
int   AudInit(void);
void  AudFlush(void);
int   AudLoad(void);
int   AudSave(void);
int   AdjFileRead(char *path, ADJHEADER *h, void *data);
int   AdjFileWrite(char *path, ADJHEADER *h, void *data);
void  AudClearTickets(void);
void  AudClearCredits(void);
void  AudReset(int mask);
void  AudPlayerStart(int player);
void  AudPlayerFinish(int player);
void  AudPlayerStats(int player);
void  Unk481840(void);
unsigned int Crc32(unsigned char *p, int len);

/* Called from rocket.c; names and return types provisional. */
void  MatRotateInv(VEC3 *v, float *m, VEC3 *out);
void  MatFromAnglesPosScale(float *m, VEC3 *ang, VEC3 *pos, float *scale);
void  DirToAngles(VEC3 *ang, VEC3 *dir);

/* Called from scene.c; names and return types provisional. */

/* Called from script.c; names and return types provisional. */
void  Unk452E60(int id);                   /* prop.c */
void  Unk4533F0(int id);                   /* prop.c */
int   Unk458500(int id);                   /* prop.c */
int   Unk459450(int id);                   /* prop.c */
int   TextDrawMarkup(char *text, int n, float x, float y);
void  TextMeasureMarkup(char *text, float *w, float *h);   /* text size */

/* Called from skins.c; names and return types provisional. */

/* Called from draw.c; names and return types provisional. */

/* Called from skin.c; weighted variants of MatTransform/MatRotate. */
void  MatTransformScale(VEC3 *v, float *m, VEC3 *out, float w);
void  MatTransformAdd(VEC3 *v, float *m, VEC3 *out, float w);
void  MatRotateScale(VEC3 *v, float *m, VEC3 *out, float w);
void  MatRotateAdd(VEC3 *v, float *m, VEC3 *out, float w);

/* Called from select.c; names and return types provisional. */
void *TexUnkData(void);
void  TexFree(TEXTURE *t);
void  TexFreePool(int pool);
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
void  MatRotZ(float angle, float *m);            /* rotation about z */
void  MatScale(float *m, float x, float y, float z);   /* scale */

/* Called from pug.c PugHandle; names and return types provisional. */

/* Called from menu.c; names and return types provisional. */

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
int  PickupTossForward(int type, VEC3 pos, int unused);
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
void  SkinAttach(BODY *body, int idx, int lod, float dist);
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
int   Unk42CA60(ACTOR *a, PLAYER *p, char *hit);
int   Unk42CBA0(ACTOR *a, PLAYER *p, char *hit);
void  MatFromEulerPos(float *m, VEC3 *ang, VEC3 *pos);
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
int   Unk457460(ACTOR *a, PLAYER *p, char *hit);
int   Unk45A110(ACTOR *a, PLAYER *p, char *hit);
int   Unk45A170(ACTOR *a, PLAYER *p, char *hit);
int   Unk45AA80(ACTOR *a, PLAYER *p, char *hit);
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
void  QuatFromEuler(float *q, VEC3 *ang);    /* quaternion from Euler angles */
void  QuatSlerp(float *q0, float *q1, float *out, float t);   /* slerp */
void  QuatToEuler(VEC3 *ang, float *q);    /* Euler angles from quaternion */

/* camera.c */
extern int g_spawnUnk44, g_spawnUnk4C;  /* spawn.c: queued spawn record / placement type */
void  CamLookMatrix(float *m, VEC3 *dir, VEC3 *up);
void  BossCamStart(int id);
void  BossCamGetRect(float *rect);
void  CamSetFar(float f);
void  CamSeek(float frame);
float CamFovToFocal(float fov);
float CamFocalToFovX(float focal);
float CamFocalToFovY(float focal);
void  CamShake(float amount);
void  CamSetSpeed(int pct);
void  CamStop(void);
void  CamGo(void);
void  CamAddTime(float dt);
void  CamSetTime(float frame);
/* Camera path key, 0x20 bytes. */
typedef struct CAMKEY {
    VEC3 pos;
    VEC3 ang;                       /* 0x0C: degrees */
    float fov;                      /* 0x18 */
    int unk1C;
} CAMKEY;

/* Camera, 0x80 bytes. */
typedef struct CAMERA {
    VEC3 pos;
    VEC3 prevPos;                   /* 0x0C: position last frame */
    VEC3 dir;                       /* 0x18: forward */
    VEC3 up;                        /* 0x24 */
    float fov;                      /* 0x30: degrees */
    VEC3 shake;                     /* 0x34: spring offset (CamShake) */
    VEC3 shakeVel;                  /* 0x40 */
    VEC3 shakeRest;                 /* 0x4C */
    int unk58;
    float time;                     /* 0x5C: position along the path (key) */
    float minTime;                  /* 0x60 */
    float maxTime;                  /* 0x64: number of keys */
    float speed;                    /* 0x68: keys per frame */
    CAMKEY *path;                   /* 0x6C */
    int rampPct;                    /* 0x70: speed percentage to ease to */
    int rampFrames;                 /* 0x74 */
    int rampLeft;                   /* 0x78 */
    float rampFactor;               /* 0x7C */
} CAMERA;

CAMKEY *CamKey(int i);
float CamGetTime(void);
float CamGetEnd(void);
void  CamGetPos(VEC3 *out);
float CamGetFov(void);
void  CamGetVel(VEC3 *out);
void  CamGetDir(VEC3 *out);
void  CamGetUp(VEC3 *out);
float CamGetSpeed(void);
void  CamAlongDir(VEC3 *out, VEC3 *in);
void  CamSetSpeedRamp(int pct, int frames);
void  CamApplyShake(float *m);
void  BossCamEnd(void);
void  BossCamSkip(PLAYER *p);
void  CamUpdate(void);
void  CamReset(void);
void  CamGameStart(int level);
void  CamRestart(void);
void  FreeCamMove(float dx, float dy, float dz);
void  FreeCamRotate(float rx, float ry, float rz);
void  FreeCamZoom(float f);
void  FreeCamResetDir(void);
void  CamSetFov(float fov);
void  CamScreenToWorld(VEC3 *in, VEC3 *out);
void  CamWorldToScreen(VEC3 *world, VEC3 *screen);
void  CamSetupFixed(void);
void  MatRotAxis(VEC3 *axis, float angle, float *m);  /* rotation about an axis */
void  MatFromAngles(float *m, VEC3 *ang);  /* rotation from Euler angles */
void  MatFromEulerXYZ(float *m, VEC3 *ang);  /* rotation from Euler angles */
void  MatInvert(float *m);             /* invert in place */
void  MatFromQuat(float *m, float *q);   /* matrix from quaternion */
void  QuatFromMat(float *q, float *m);   /* quaternion from matrix */
float RandRange(float lo, float hi);   /* random number in [lo, hi] */

/* shader.c */
extern int g_curVertFmt;
extern int g_curGlState;
extern int g_unk609079C;                /* bytes held in display lists */
extern int g_arrVertex, g_arrNormal, g_arrColor, g_arrTex0, g_arrTex1;

void  ShaderInitUniforms(void);
void  MeshBindClear(MESH *mesh, int pass);
void  MeshBind(MESH *mesh);
void  MeshBindLevel(MESH *mesh);
void  MeshBindTex(MESH *mesh);
void  MeshBindCreature(MESH *mesh);
void  MeshBindSimple(MESH *mesh);
void  MeshBindDual(MESH *mesh);
void  ShaderDrawStrip(int count);
void  ShaderSetArrays(int fmt, void *verts);
void  ShaderClientState(int mode);
void  ShaderSetLights(int mode);
void  ShaderSetKC(float a, float *color);
void  ShaderSetXray(VEC3 *color, float *rect, float a);
void  ShaderSetLmod(float r, float g, float b, float a);
void  ShaderSetKColor(float a, VEC3 *color);
void  ShaderDisableAttribs(int id);
void  ShaderUse(int id);
void  GlSetState(int state);
void  ShaderSet(int mode, int fmt, void *verts);
char *ShaderReadFile(char *name);
unsigned int ShaderCompileVert(char *name);
unsigned int ShaderCompileFrag(char *name);
int   ShaderLoadAll(void);

/* Vertex layouts by format number (ShaderSetArrays). */
typedef struct VTX0 {               /* 0: position, normal, texcoord */
    VEC3 pos;
    VEC3 normal;
    float u, v;
    float unk20[2];
} VTX0;

typedef struct VTX2 {               /* 2: position, texcoord, colour */
    VEC3 pos;
    float u, v;
    unsigned int color;             /* RGBA bytes */
} VTX2;

typedef struct VTX3 {               /* 3: position, colour */
    VEC3 pos;
    float unk0C;
    float color[4];
} VTX3;

typedef struct VTX4 {               /* 4: position, 4D texcoord, colour */
    VEC3 pos;
    float uv[4];
    float color[4];
} VTX4;

typedef struct VTX5 {               /* 5: position, normal, texcoord, colour */
    VEC3 pos;
    VEC3 normal;
    float u, v;
    unsigned int color;             /* RGBA bytes */
} VTX5;

/* zg.c */
extern int g_unk7163934;
extern unsigned int g_unk7163F5C;           /* clear colour, RGBA */

int   ZgPowerup(void);
void  ModelDraw(MODEL *m);
void  ModelDrawBlink(MODEL *m);
void  ModelDrawTinted(MODEL *m);
void  ModelDrawXray(MODEL *m, float *rect);
int   ZgListBytes(void);
int   ModelListBytes(MODEL *m);
void  ModelCompile(MODEL *m);
void  ModelRelease(MODEL *m);
void  MeshDrawStrips(MESH *mesh);
void  MeshDrawWire(MESH *mesh);
void  ZgLoadTextures(void);
int   Unk48F5A0(void);
void  DrawRect(float x0, float y0, float x1, float y1, unsigned int color);
void  DrawTri(float x0, float y0, float x1, float y1, float x2, float y2,
              unsigned int color);
void  DrawLine3D(VEC3 *a, VEC3 *b, float alpha, float *color);
void  DrawLine3DWidth(VEC3 *a, VEC3 *b, float alpha, float *color, float width);
void  DrawLine(float x0, float y0, float x1, float y1, unsigned int color);
void  DrawGradientRect(float x0, float y0, float x1, float y1,
                       unsigned int left, unsigned int right);
void  DrawFadeRect(float x0, float y0, float x1, float y1,
                   unsigned int edge, unsigned int fill, float width);
void  Unk490340(float x0, float y0, float x1, float y1,
                unsigned int c1, unsigned int c2);
void  DrawBorderRect(float x0, float y0, float x1, float y1,
                     unsigned int border, unsigned int fill, float width);
void  DrawBorder(float x0, float y0, float x1, float y1, unsigned int color,
                 float width);
void  DrawImage(int tex, float x0, float y0, float u0, float v0,
                float x1, float y1, float u1, float v1);
void  DrawImageColor(int tex, float x0, float y0, float u0, float v0,
                     float x1, float y1, float u1, float v1, unsigned int color);
void  DrawImageXform(int tex, float x0, float y0, float u0, float v0,
                     float x1, float y1, float u1, float v1, unsigned int color,
                     float *m);
void  DrawBar(float fill, float x, float y, float phase, unsigned int color,
              float dir);
void  DrawBorderRect2(float x0, float y0, float x1, float y1,
                      unsigned int border, unsigned int fill, float width);
void  DrawBillboard(IMAGE *img, int tex, VEC3 *pos, float angle, float size,
                    unsigned int color);
void  DrawBillboardRect(IMAGE *img, int tex, VEC3 *pos, float angle, float w,
                        float h, unsigned int color);
void  DrawImageZ(int tex, float x0, float y0, float u0, float v0,
                 float x1, float y1, float u1, float v1, float z);
void  DrawImageRot(IMAGE *img, float x, float y, float angle, float *clip,
                   unsigned int color, float scale);
void  VtxLerp(VTX2 *a, VTX2 *b, VTX2 *out, float t);
void  DrawTriClipped(int mode, VTX2 *a, VTX2 *b, VTX2 *c, float *clip);
void  ZgLoadExtensions(void);
void  ZgSetClearColor(unsigned int color);
void  ZgSetFogStart(float x);
void  ZgSetFogEnd(float x);
void  DrawAtlasImage(int n, int x, int y);

/* Not decompiled yet; called from zg.c. */

/* zio.c */
extern unsigned int g_zioFrame;         /* 0x716242C */
extern int g_unk71633F0[12];
extern float g_unk7163420[12];
extern int g_unk7163450;
extern int g_unk716357C;

unsigned int InputSwitches(void);               /* player 1 held[0] */
void  ZioPowerup(void);
void  __cdecl MouseButton(int button, int state, int x, int y);
void  __cdecl MouseMotion(int x, int y);
void  __cdecl KeyDown(unsigned char key, int x, int y);
void  __cdecl SpecialKeyDown(int key, int x, int y);
void  MouseUpdate(void);
int   MouseGet(int *x, int *y, int *mods);
int   InputDoubleTap(INPUT_STATE *in, unsigned int mask);
int   InputUpdate(INPUT_STATE *in, int player);
void  FreeCamClearKeys(INPUT_STATE *in);
void  FreeCamInput(INPUT_STATE *in);
void  ZioUpdate(void);
void  LampOn(int bits);
void  LampOff(int bits);
void  LampsUpdate(void);
void  Unk4957E0(void);
void  GunAxesNormalize(GUNAXIS *ax);
void  ZioRecord(INPUT_STATE *a, INPUT_STATE *b);
void  ZioPlay(INPUT_STATE *a, INPUT_STATE *b);
void  ZioLoad(int level);
void  ZioSave(void);
int   GunUpdate(UINT id, INPUT_STATE *in);      /* hid.c */
int   KeyboardUpdate(int a, unsigned int *buttons);   /* hid.c */
void  SetLamps(int bits);                       /* hid.c */
void  SetDigits(int idx, int value);            /* hid.c */
void  FreeCamGrab(void);                        /* camera.c */

/* avi.c */
extern int g_unk71633BC;

int   AviPowerup(void);
void  AviCloseAll(void);
void  AviSelect(int n);
int   AviLoops(void);
int   AviAdvance(void);
void  AviDraw(int full);

/* pool.c */
int   PoolAlign(int n);
int   PoolResetWave(void);
int   PoolResetHeap(void);
int   PoolResetAll(void);
int   PoolUsed(int pool);

/* zsys.c */
extern int g_unk7162438;
extern int g_unk71633E4;
extern int g_unk716346C;
extern char g_unk7163470[256];
extern int g_unk7163570;
extern int g_unk7163584;
extern float g_unk716381C;
extern int g_unk7163824;
extern int g_unk7163828;
extern int g_unk716393C;
extern float g_unk7163940;

int   ZsysLoadUpdate(int n);
int   ZsysLoadDraw(int n);
int   ZsysLoadSound(int n);
void  SetFrameFn(int (*fn)(int n));
void  Unk496840(unsigned int mode);
void  ZsysModeUpdate(void);
void  Unk496C50(void);
void  ZsysFrameTick(void);
int   Unk4977F0(int n);
float RandF(float max);
void  RandDir(float *v);
void  RandDirSigned(float *v);
struct CAMERA *CamMain(void);                   /* camera.c */
void  RegionDetect(void);                       /* menu.c */
int   GunCount(void);                           /* hid.c */
int   IoCount(void);                            /* hid.c */
void  GunInit(void);                            /* hid.c */
void  Unk42CD70(void);
int   Unk42CE20(int n);
int   Unk42CF50(int n);

/* ---- audio.c (0x45D3C0..0x45F48F) ------------------------------------ */
void  AudioCheck(void);                         /* 0x45D3C0 */
int   SoundStopAll(void);                       /* 0x45D4C0 */
void  SoundStop(int n);                         /* 0x45D530 */
int   SoundNextChannel(void);                   /* 0x45D5D0 */
void  SoundTogglePause(int n);                  /* 0x45D650 */
void  SoundPauseAll(void);                      /* 0x45D720 */
void  SoundResumeAll(void);                     /* 0x45D7C0 */
void  SoundStart(int n);                        /* 0x45D860 */
void  SoundSetLooping(int n, int loop);         /* 0x45D8D0 */
void  SoundQueue(int id, int n);                /* 0x45D950 */
int   SoundUnqueue(int n);                      /* 0x45DA10 */
void  SoundFlush(int n);                        /* 0x45DAC0 */
void  SoundSetPos(int n, float *pos);           /* 0x45DB80 */
void  SoundPlay3D(int id, int channel, int flags, float volume, float pitch,
                  VEC3 pos);                    /* 0x45DC30 */
int   AudioPowerup(void);                       /* 0x45E1F0 */
void  SoundPlayLooped(int id, int channel);     /* 0x45E8B0 */
void  SoundSetFlags(int n, int flags);          /* 0x45E950 */
void  SetListenerGain(float gain);              /* 0x45E9B0 */
void  VolumeAdjust(float delta);                /* 0x45EA50 */
float ListenerGetGain(void);                    /* 0x45EB60 */
void  VolumeSet(float volume);                  /* 0x45EBC0 */
void  SetMasterGain(float gain);                /* 0x45EC20: attract percent */
void  AudioUpdate(void);                        /* 0x45EC90 */
void  Unk45F240(void);                          /* 0x45F240: empty */
void  SoundFlushAll(void);                      /* 0x45F270 */
void  SoundDebugState(int n);                   /* 0x45F2D0 */
float SoundLoadNext(void);                      /* 0x45F3F0: fraction loaded */

/* ---- prop.c (0x455F80..) ---------------------------------------------- */
int   Unk455F80(ACTOR *a, PLAYER *p, char *hit);
void  Unk456060(ACTOR *a);
int   Unk456170(ACTOR *a, PLAYER *p, char *hit);
int   Unk456250(ACTOR *a, PLAYER *p, char *hit);
int   Unk456340(ACTOR *a, PLAYER *p, char *hit);
int   Unk456430(ACTOR *a, PLAYER *p, char *hit);
int   PropTouchDamage(ACTOR *a, PLAYER *p, char *hit);  /* 0x456530 */
int   PropHitKnock(ACTOR *a, VEC3 *p, float radius);     /* 0x456700 */
int   Unk456840(ACTOR *a, PLAYER *p, char *hit);
int   PropTouchKnock(ACTOR *a, PLAYER *p, char *hit);   /* 0x4568D0 */
int   PropFollowBone(ACTOR *a);                 /* 0x456A30 */
int   PropMatrix(ACTOR *a);                     /* 0x456B30 */
int   PropPathAnimate(ACTOR *a);                /* 0x456C70 */
int   PropPathLoop(ACTOR *a);                   /* 0x456CC0 */
int   PropPathSync(ACTOR *a);                   /* 0x456D30 */
int   PropSpinX(ACTOR *a);                      /* 0x456D80 */
int   PropSpinY(ACTOR *a);                      /* 0x456E20 */
int   PropSpinZ(ACTOR *a);                      /* 0x456EC0 */
void  PropPathStep(ACTOR *a);                   /* 0x456F60 */
int   PropInitPathStep(ACTOR *a);               /* 0x456FB0 */
int   PropDraw(ACTOR *a);                       /* 0x456FF0 */
int   PropDrawXray(ACTOR *a, float *rect, unsigned int color);  /* 0x457110 */
int   PropHitExplode(ACTOR *a, VEC3 *p, float radius);   /* 0x4571D0 */
int   PropHitBreak(ACTOR *a, VEC3 *p, float radius);     /* 0x457310 */
void  MatRotX(float ang, float *m);           /* rotation about x */
void  MatGetRotation(float *out, float *m);
int   Unk454EF0(ACTOR *a);
int   Unk452810(ACTOR *a, PLAYER *p, char *hit);
int   Unk452900(ACTOR *a);
int   Unk4529A0(ACTOR *a);
void  Unk452A30(ACTOR *a);
int   Unk452A90(ACTOR *a);


/* model.c */
extern MODEL_REC g_models[495];
extern MODEL_REC g_debugModels[1];
extern MODEL_REC *g_modelTable;
extern int g_modelCount;
MODEL *ModelGetDebug(int i);
MODEL *ModelGet(int id);
void  InstSetModel(ACTOR_INST *inst, int id);
void  ModelsInit(void);
void  ModelRequest(unsigned int type);                      /* preload actor type */
void  ModelsReload(int unused);
void  ModelsFree(void);
char *ModelParse(void *data, MODEL *m, int tex1, int tex2, unsigned int flags);
int   ModelLoadFile(MODEL *m, MODEL_REC *r);
void  ModelSetTextures(int type, int tex1, int tex2);
void  ModelScaleColors(MODEL *m, float s);
void  ModelAddColors(MODEL *m, float r, float g, float b);
void  ModelBrightenColors(MODEL *m);
void  ModelRecLoad(MODEL_REC *r);                           /* mdlload.c */
void  ModelRecStep(MODEL_REC *r);
void  ModelRecStream(MODEL_REC *r);


/* math3d.c */
extern float g_glMatrix[16];
int   Approach(float *v, float target, float step);      /* move v toward target, 1 when there */
void  GlLoadMatrix(float *m);
void  GlProject(VEC3 *v, int unused);
void  GlProjectTo(VEC3 *v, int unused, VEC3 *out);
float FSqrt2(float x);
float FSqrt(float x);
float FAbs(float x);
void  MatTransformInPlace(VEC3 *v, float *m);

void  VecCross(VEC3 *out, VEC3 *a, VEC3 *b);
float VecNormalize(float *v);                   /* returns length */
float VecSetLength(float *v, float len);
float VecDist(VEC3 *a, VEC3 *b);
float VecDistXY(VEC3 *a, VEC3 *b);
float VecDistSq(VEC3 *a, VEC3 *b);
float VecLength(float *v);
float VecLengthSq(VEC3 *v);
float VecDistXZ(VEC3 *a, VEC3 *b);
float VecDot(float *a, float *b);

/* math3d.c chunk 3 */
float VecLerp(VEC3 *a, VEC3 *b, float t);
int   SolveQuadratic(float *r1, float *r2, float a, float b, float c);
void  VecSub(VEC3 *a, VEC3 *b, VEC3 *out);
void  VecAdd(VEC3 *a, VEC3 *b, VEC3 *out);

void  MatIdentity(float *m);
void  MatTranslate(float *m, float x, float y, float z);

void  MatRotAxisPos(VEC3 *axis, float angle, VEC3 *pos, float *m);
void  MatRotY(float ang, float *m);
void  MatFromAngles2(float *m, VEC3 *ang);
void  MatFromEulerDeg(float *m, VEC3 *ang);
void  MatFromTranslation(float *m, VEC3 *pos);
void  MatFromScale(float *m, float *scale);
void  MatFromAnglesScale(float *m, VEC3 *ang, float *scale);
void  MatFromEulerYZX(float *m, VEC3 *ang);



void  QuatMul(float *a, float *b, float *out);
void  QuatFromEulerDeg(float *q, float x, float y, float z);
void  MatFromQuatPos(float *m, float *q, VEC3 *pos);
float FastSin0(float x);
float FastCos0(float x);
float FastTan(float x);
float FastTan0(float x);
float FastInvSin(float x);
float FastInvCos(float x);
float FastInvTan(float x);
float FastInvTan0(float x);
float InvSqrt(float x);
void  QuatToEuler2(VEC3 *ang, float *q);
void  TriNormal(VEC3 *a, VEC3 *b, VEC3 *c, VEC3 *out);
void  TriCentroid(VEC3 *a, VEC3 *b, VEC3 *c, VEC3 *out);
void  MatToEuler(VEC3 *ang, float *m);

/* main.c */
void  ScreenText(int x, int y, unsigned short color, char *text);
void  __cdecl ScreenPrintf(int x, int y, unsigned short color, char *fmt, ...);
void  BootScreen(int unused);
int   PointOffScreen(VEC3 *p);


/* loader.c */
int  LoaderShowBar(ACTOR *a);
int  LoaderUpdate(ACTOR *a);
int  LoaderHitTest(ACTOR *a, VEC3 *p, float radius);
int  LoaderTouch(ACTOR *a, PLAYER *p, char *hit);
int  LoaderDraw(ACTOR *a);
int  LoaderInit(ACTOR *a);
void ActorFaceCamera(ACTOR *a);

/* Not yet matched: actor helpers used by loader.c. */


/* light.c */
extern LIGHT *g_lightSel;
extern int g_lightCount, g_dynLightCount, g_visLightCount;
extern LIGHT *g_lightList, *g_dynLights, *g_visLights;
extern LIGHT *g_lightNext;
extern int g_lightNextId, g_levelLightCount;
extern char *g_lightFile;
extern LIGHT g_levelLights[0x400];
void  LightAddChase(void);
void  LightInit(void);
int   LightCmpRef(const void *a, const void *b);
void  LightSelect(VEC3 *pos, float s);
void  ShadowMatrix(float *m, float *plane, float *light);
void  PlaneFromPoint(float *plane, float *p, float *n);
int   LightShadowMatrix(VEC3 *pos, LIGHT *light, float *m, float ground);
void  LightUpdate(float prev, float frame);
void  LightAdd(LIGHT *l);
int   LightCulled(LIGHT *l);
void  LightFrame(void);
int   __cdecl LightCmpStart(const void *a, const void *b);
void  LightSortLevel(void);
void  LightLoad(char *name);
void  LightSave(char *name);
void  LightPlaceLevel(void);
void  LightReset(void);
void  LightAddKarl(void);
void  LightLevelStart(int level);
LIGHT *LightNew(void);
void  LightDrawDebug(void);
void  LightDrawInfo(void);
void  LightEditToggle(void);
LIGHT *LightFind(int id);
void  LightEditSync(void);
void  LightEditMove(float x, float y, float z);
void  LightEditColor(float r, float g, float b);
void  LightEditMouse(MOUSE *m);
int   LightNextId(void);
LIGHT *LightEditNew(void);
void  LightNull(void *p);
void  LightAddXmas(void);
int   __cdecl LightCmpWeight(const void *a, const void *b);
void  LightSort(VEC3 *pos);

/* Not yet matched: used by light.c. */


/* ---- special.c (0x440F40..0x443DAF) ------------------------------------ */
extern DROP g_specialDrops[4];
extern VEC3 g_queenDrops[6][4];
void  Special0(void);
void  Special1(void);
void  Special2(void);
void  Special22(void);
void  Special23(void);
void  Special24(void);
void  Special25(void);
void  Special26(void);
void  Special27(void);
void  Special30(void);
void  Special31(void);
void  Special34(void);
int   InfraredHold(ACTOR *a);
int   TunnelHold(ACTOR *a);
void  Special33(void);
void  Special41(void);
void  Special42(void);
void  Special43(void);
void  Special44(void);
void  Special45(void);
void  Special46(void);
void  Special40(void);


/* ---- hiscore.c (0x43EFD0..0x440F3F) ------------------------------------ */
typedef struct HSENTRY {
    int score;
    char name[4];
} HSENTRY;

/* hstd.dat, 0x400 bytes; the checksum covers the five tables. */
typedef struct HSTD {
    HSENTRY scores[5][10];
    char unk190[0x370 - 0x190];
    unsigned int crc;               /* 0x370 */
    char unk374[0x400 - 0x374];
} HSTD;

/* One high score category, 0x5C bytes. */
typedef struct HSCAT {
    int table;                      /* 0x00: index in g_hstd.scores */
    char title[0x40];               /* 0x04 */
    int unk44;
    int unk48;
    int rank[2];                    /* 0x4C: place reached by player 1/2, -1 none */
    int shown[2];                   /* 0x54: places highlighted on the page */
} HSCAT;

extern HSTD g_hstd;                     /* 0x7163A44, game block */
extern HSCAT g_hsCats[5];
extern IMAGE g_statsBack;               /* hud.c */
void  HsCensor(char *name);
void  HsNextPage(void);
void  HsDrawPage(void);
int   HsInsertHigh(HSENTRY *tab, PLAYER *p, int score);
int   HsInsertLow(HSENTRY *tab, PLAYER *p, int score);
int   HsQualify(HSCAT *c, PLAYER *p1, PLAYER *p2);
int   HsCheck(void);
int   HsFindEntry(void);
void  HsStartEntry(void);
void  HsBegin(void);
void  HsAccept(void);
void  HsEnd(void);
void  HsUpdate(int dt);
char  HsLetterAt(float x, float y);
int   HsInput(void);
void  HsDrawEntry(void);
void  HiscoreReset(void);
void  HiscoreLoad(void);
void  HiscoreSave(void);


/* ---- hier.c (0x43DEE0..0x43EFCF) --------------------------------------- */

/* One node of a hierarchy (0x98 bytes). */
typedef struct HIER_NODE {
    int unk00;
    int parent;                     /* 0x04: index; node 0 hangs off the root */
    float unk08;                    /* 0x08: 1.0 (rover) */
    int unk0C;                      /* 0x0C: 1 (rover) */
    VEC3 pos;                       /* 0x10 */
    VEC3 ang;                       /* 0x1C */
    char unk28[0x34 - 0x28];
    VEC3 posOfs;                    /* 0x34: added to pos */
    VEC3 angOfs;                    /* 0x40: added to ang */
    char unk4C[0x58 - 0x4C];
    float matrix[16];               /* 0x58: world matrix (HierPose) */
} HIER_NODE;

/* A loaded .mxh hierarchy: nodes, the meshes hung on them and hit meshes
 * (0x4FC bytes). */
typedef struct HIER {
    float matrix[16];               /* 0x000: root, from the actor */
    int id;                         /* 0x040: g_hiers index in the low byte */
    int nodeCount;                  /* 0x044 */
    int meshCount;                  /* 0x048 */
    int hitCount;                   /* 0x04C */
    HIER_NODE *nodes;               /* 0x050 */
    MODEL *meshes;                  /* 0x054 */
    HIER_HIT *hits;                 /* 0x058 */
    int unk05C;
    struct ACTOR *actor;            /* 0x060 */
    AI_CTRL ai;                     /* 0x064: AI state of a hierarchy actor (rover) */
    HIT_WORK hitWork;               /* 0x1F0: a hit mesh moved into place */
} HIER;

/* Hierarchy table entry (0x5CC bytes). */
typedef struct HIER_REC {
    char file[0x40];                /* 0x00: .mxh */
    char tex1[0x40];                /* 0x40 */
    int tex1Id;                     /* 0x80 */
    char tex2[0x40];                /* 0x84 */
    int tex2Id;                     /* 0xC4 */
    unsigned int flags;             /* 0xC8: vertex format and bind (ModelParse) */
    int unkCC;
    HIER hier;                      /* 0xD0: the master copy (HierCopy) */
} HIER_REC;

extern HIER_REC g_hiers[6];

void  HierLoadAll(void);
void  HierBindAll(int unused);
void  HierCopy(HIER *h, int id);
int   HierLoad(HIER *h, char *file, int tex1, int tex2, unsigned int flags);
int   HierPose(ACTOR *a);
int   HierDraw(ACTOR *a);
int   HierDrawTinted(ACTOR *a);
int   HierDrawXray(ACTOR *a, float *rect, int sel);
void  HierSwap(ACTOR *a, int off, int on);
int   HierBreak(ACTOR *a, int mesh, int hit);
int   HierTouch(ACTOR *a, PLAYER *p, char *hit);
int   HierHitTest(ACTOR *a, PLAYER *p, HIT *hit);
void  HierDrawNodes(HIER *h);
void  HierDrawHits(HIER *h);


/* ---- gun.c (0x43CC50..0x43DEDF) ---------------------------------------- */
int   GrenadeTouch(ACTOR *a, PLAYER *p, char *hit);
int   GrenadeHit(ACTOR *a);
int   GrenadeUpdate(ACTOR *a);
int   GrenadeInit(ACTOR *a);
int   GrenadeHitTest(ACTOR *a, VEC3 *p, float radius);
int   GrenadeGive(PLAYER *p);
int   GrenadeFire(PLAYER *p);
int   GunAddAmmo(PLAYER *p);
int   GunRifleCounted(PLAYER *p);
int   GunRifleUnlimited(PLAYER *p);
int   GunShoot(PLAYER *p);
void  GunAim(PLAYER *p);
int   GunFlamerReset(PLAYER *p);


/* ---- gameobj.c (0x439440..0x43CC4F) ------------------------------------ */

/* Creature type record (0x28 bytes, g_actorTypes). */
typedef struct ACTOR_TYPE {
    int skin;                       /* 0x00: SKIN of LOD 0; LOD n is skin + n */
    float lodDist[4];               /* 0x04: 0 = no such LOD */
    int anim;                       /* 0x14: BodySetAnim */
    float radius;                   /* 0x18: BodyCollInit */
    float unk1C;                    /* 0x1C: BODY.coll.unk08 */
    int (*onDraw)(ACTOR *a);        /* 0x20: 0 = ActorDrawCreature */
    int (*onShot)(ACTOR *a, PLAYER *p, HIT *hit);   /* 0x24: 0 = ActorShotBody */
} ACTOR_TYPE;

extern ACTOR g_actors[256];
extern ACTOR_TYPE g_actorTypes[19];

void  Unk439440(void);
ACTOR *ActorBoss(void);                         /* boss of the current stage */
void  ActorCheck(ACTOR *a);
ACTOR *ActorById(int id);                       /* actor spawned from record id */
void  ActorHitTestAll(VEC3 *pos, float radius, PLAYER *owner);
void  Unk439720(int a, int b);
ACTOR *ActorById2(int id);
void  ActorCallType(unsigned int type);
ACTOR *ActorChild(ACTOR *parent, unsigned int type);
void  ActorRemove(ACTOR *a);
void  ActorRemoveChildren(ACTOR *parent);
void  ActorRemoveAll(void);
int   ActorCountAlive(void);                    /* live creatures */
int   ActorTypeAlive(unsigned int type);
void  ActorPurge(void);
int   ActorLockdownAlive(int lock);
int   ActorIdAlive(int id);
ACTOR *ActorFreeSlot(void);
int   ActorLink(ACTOR *a);
ACTOR *ActorAlloc(int type);
ACTOR *ActorAllocBody(int type, BODY *body);
int   ActorReset(void);
ACTOR *ActorFirst(void);
ACTOR *ActorNext(ACTOR *a);
int   ActorSetCull(ACTOR *a);
void  ActorSaveBase(ACTOR *a);
void  ActorInit(ACTOR *a, int type);
void  ActorInitBody(ACTOR *a, int type, void *data);


/* gameobj.c, the visible list and the editor */
extern ACTOR *g_nearCreatures[10];
extern int g_visCount;
extern ACTOR *g_visActors[256];
extern int g_actorIds[256];

void  ActorRemoveDead(void);
int   __cdecl ActorCompareDepth(const void *x, const void *y);
void  ActorSortVisible(void);
void  ActorDrawVisible(void);
void  ActorDebugInfo(void);
void  ActorPick(ACTOR *a);
void  ActorPickToggle(void);
void  ActorPickNext(int unused);
void  ActorPickId(int id);
void  ActorApplyDef(void);
void  ActorMoveView(float x, float y, float z);
void  ActorRotate(float x, float y, float z);
void  ActorClearRot(void);
void  ActorDropDown(void);
void  ActorDropUp(void);
void  ActorFitPath(void);
void  ActorMouse(MOUSE *m);
int   ActorFilter(ACTOR *a, unsigned int filter);
void  ActorListIds(char **data, int *count, unsigned int filter);
void  ActorRetype(int type);

/* tv.c */
extern IMAGE g_tvImages[65];
extern int g_tvAnims[10][64];
extern int g_tvNext;
extern int g_tvCount;
struct TV;
void  TvRemove(struct TV *tv);
void  TvShot(HIT *hit);
void  TvHitTest(int unused, HIT *hit);
void  TvInit(void);
void  TvReset(void);
void  TvUpdate(int frames);
void  TvDraw(void);
void  TvAdd(ACTOR *a, ACTOR_INST *inst, VEC3 *pos, VEC3 *ang, float w, float h, int anim);
void  TvRemoveActor(ACTOR *a);
void  TvRemoveAll(void);

/* hitfx.c */
void  HitFxInit(void);
void  HitFxReset(void);
void  HitFxDraw(void);
void  HitFxAdd(VEC3 *pos, VEC3 *dir);

/* spray.c */
struct SPRAY;
void  SprayInit(void);
void  SprayReset(void);
void  SprayUpdate(void);
void  SprayDraw(void);
struct SPRAY *SprayAlloc(int *index);
void  SprayAdd(VEC3 *pos, VEC3 *vel, float *rgb, float *range);
void  SprayBurst(VEC3 *pos, VEC3 *vel, float speed, float *rgb, float *range);
void  SprayStream(VEC3 *pos, VEC3 *vel, float speed, float *rgb, float *range, float spread);

/* pfx.c */
struct PFX;
struct PFX_DEF;
void  PfxDrawOne(struct PFX *p);
void  PfxInit(void);
void  PfxReset(void);
void  PfxDraw(void);
struct PFX *PfxAlloc(void);
void  PfxStart(struct PFX *p, struct PFX_DEF *def);
void  PfxPlay(int id, VEC3 *pos, VEC3 *ang);
void  PfxPlayOn(int id, ACTOR *owner, float *parent, VEC3 *pos, VEC3 *ang);
void  PfxPlayHitOn(int id, ACTOR *owner, HIT *hit, ACTOR_INST *inst, VEC3 *origin);
void  PfxPlayHit(int id, HIT *hit);
void  PfxRemoveActor(ACTOR *a);

/* muzzle.c */
void  MuzzleInit(void);
void  MuzzleUpdate(void);
void  MuzzleReset(void);
void  MuzzleDraw(void);
void  MuzzleAdd(VEC3 *pos, VEC3 *dir, float dist);

/* shard.c */
void  ShardInit(void);
void  ShardReset(void);
void  ShardDraw(void);
void  ShardBurst(ACTOR *a);

/* piece.c */
typedef struct PIECE PIECE;
void  PieceInit(void);
void  PieceReset(void);
void  PieceClear(void);
void  PieceUpdate(void);
void  PieceDraw(void);
PIECE *PieceAlloc(void);
PIECE *PieceAdd(int n, VEC3 *pos, VEC3 *ang, MODEL *model, int flags);
PIECE *PieceSpawn(int n, VEC3 *pos, VEC3 *ang, int type, int flags);
PIECE *PieceFromMatrix(float *m, MODEL *model, int flags);
void  PieceFling(PIECE *p, MATRIX m);   /* random fling in m's frame */
extern float g_unk520E88[4], g_unk520E98[4], g_unk520EC8[4], g_unk520ED8[4];   /* blood colour and spread pairs */

/* flame.c */
void  FlameInit(void);
void  FlameReset(void);
void  FlameDraw(void);
void  FlameUpdate(void);
void  FlameLights(void);
void  FlameFire(PLAYER *p);
void  FlameAddFuel(PLAYER *p);

/* firering.c */
extern IMAGE g_flameImages[42];   /* flame.c */
void  FireRingInit(void);
void  FireRingReset(void);
void  FireRingUpdate(int frames);
void  FireRingDraw(void);
void  FireRingAdd(VEC3 *pos, float scale);

/* trail.c */
extern float g_unk520E18[4];
void  TrailInit(void);
void  TrailReset(void);
void  TrailClear(void);
void  TrailUpdate(void);
void  TrailDraw(void);
void  TrailRemoveActor(ACTOR *a);
void  TrailStart(ACTOR *a, float *m, VEC3 *offset);

/* blast.c */
void  BlastLights(void);
void  BlastInit(void);
void  BlastReset(void);
void  BlastDraw(void);
BLAST *BlastAdd(VEC3 *pos, float radius, float damage, PLAYER *owner);

/* effects.c */
extern int g_visionPrev;               /* 0x71637C0 */
extern int g_vision;                   /* 0x71637C4: VISION_* asked for */
extern int g_visionFlicker;            /* 0x71637C8: frames of switching left */
void  EffectsEarlyInit(void);
void  EffectsInit(void);
void  EffectsRemoveActor(ACTOR *a);
void  EffectsDraw(void);
void  EffectsUpdate(int frames);
int   EffectsReset(void);
int   EffectsClear(void);
void  EffectsHitTest(int unused, HIT *hit);
void  FlashWhite(void);
void  Flash(unsigned int color, int speed);
void  FlashDim(void);
void  FlashOff(void);
void  EffectsDrawOverlay(void);
void  FillScreen(unsigned int color);
void  VisionUpdate(void);
void  VisionDraw(void);
void  VisionSet(int tex);


/* blood.c */
void  BloodInit(void);
void  BloodReset(void);
void  BloodUpdate(void);
void  BloodDraw(void);
void  BloodAdd(VEC3 *pos, VEC3 *vel, float *rgb, float *range);
void  BloodBurst(VEC3 *pos, VEC3 *vel, float speed, float *rgb, float *range);
void  BloodTest(void);


/* text.c */
#define TEXT_CENTER     0x100       /* in TextDraw's font: centre on x */
#define TEXT_RIGHT      0x200       /* in TextDraw's font: end at x */
void  FontLoad(int i);
void  FontInit(void);
void  TextColor(unsigned int color);
void  TextPushColor(void);
void  TextPopColor(void);
float TextGlyph(int font, char c, float x, float y);   /* returns the advance */
void  TextGlyphCentered(int font, char c, float x, float y, float scale, unsigned int color);
float TextWidth(int font, char *text);
float TextCharWidth(int font, char c);
void  TextDraw(int font, char *text, float x, float y);
void  TextDrawScaled(int font, char *text, float x, float y, float scale);


/* debug.c */
/* Cheat-code entry state (g_cheats), 0xB0 bytes. A code is three digits,
   a byte each: the button entering it (1..3) << 4 | the direction held
   (1..4). */
typedef struct CHEATS {
    int entering[4];                /* 0x00: per player, code entry open */
    unsigned int code[4];           /* 0x10 */
    int digits[4];                  /* 0x20: entered so far */
    char msg[4][16];                /* 0x30: result shown */
    int msgTimer[4];                /* 0x70: frames left to show msg */
    int blink[4];                   /* 0x80: blinks the digit being entered */
    int timer;                      /* 0x90: passes left */
    int anime;                      /* 0x94 */
    int unk98;
    int smallCode;                  /* 0x9C: SMALL */
    int teensy;                     /* 0xA0 */
    int superfly;                   /* 0xA4 */
    int cabesa;                     /* 0xA8 */
    int cabesaGrande;               /* 0xAC */
} CHEATS;

extern CHEATS g_cheats;
extern float g_unk520E38[4];        /* blue (game.c) */

void  ProfDraw(void);
void  Unk42D0A0(void);
void  DebugShadowMesh(MESH *m);
void  ProfReset(void);
void  ProfFrame(void);
unsigned int ProfMark(int n);
void  ProfAdd(int n, int t);
void  DebugDrawHitMesh(HIER_HIT *hh, float *m);
void  DebugDrawTris(int n, VEC3 *v);
void  DebugDrawTriEdges(VEC3 *v);
void  DebugDrawTri(VEC3 *v);
void  DebugDrawLine(VEC3 *a, VEC3 *b, float *color);
void  DebugDrawRay(VEC3 *p, VEC3 *d);
void  DebugDrawBox(float *b, float *color);
void  FloatFixNaN(float *f);
void  DebugDrawCamPath(CAMERA *cam, unsigned int color);
void  DebugDrawFrustum(CAMERA *cam, unsigned int color);
void  DebugDrawActor(ACTOR *a);
void  DebugDrawBones(BODY *body);
void  DebugFlagToggle(int bit);
void  DebugLabelActor(ACTOR *a);
void  DebugLabel(ACTOR *a, char *text);
void  DebugLabelBody(BODY *body);
void  DebugSphere(VEC3 *pos, float size, VEC3 *color);
void  DebugTitle(char *title);
void  DebugLine(char *line);
void  ConsolePrint(char *text);
void  DebugDrawPath(SCENE_REC *rec, float *color);
void  DebugDrawTimes(void);
void  CheatEntry(void);
void  CheatDrawCode(unsigned int code, float x, float y, int i);
void  CheatInput(CHEATS *c, INPUT_STATE *in, PLAYER *p, int i);
int   CheatDraw(void);
int   CheatActive(void);


/* chunk.c */

/* A box with a count, 0x30 bytes: the header of a chunk's model file (the
   box round all of it and its model count) and the box of each model. */
typedef struct CHUNK_HDR {
    VEC3 min;                       /* 0x00 */
    VEC3 max;                       /* 0x0C */
    int unk18;
    int count;                      /* 0x1C */
    char unk20[0x30 - 0x20];
} CHUNK_HDR;

/* Collision grid (.wcd) header, 0x30 bytes; its cells follow it and their
   triangles follow those. */
typedef struct GRID {
    VEC3 min;                       /* 0x00 */
    VEC3 max;                       /* 0x0C */
    int unk18;
    int count;                      /* 0x1C: cells */
    float cellSize;                 /* 0x20 */
    int dim[3];                     /* 0x24: cells along x, y, z */
} GRID;

/* A grid cell, 0x30 bytes. */
typedef struct GRID_CELL {
    VEC3 min;                       /* 0x00 */
    VEC3 max;                       /* 0x0C */
    VEC3 *tris;                     /* 0x18: count triangles, each a vertex and two edges */
    int count;                      /* 0x1C */
    float size;                     /* 0x20 */
    int x, y, z;                    /* 0x24: place in the grid */
} GRID_CELL;

/* A chunk of level geometry, 0xF4 bytes (per-level tables in .data). */
typedef struct CHUNK {
    int id;                         /* 0x00: group (ChunkWant), -1 ends */
    char model[0x40];               /* 0x04: .mxo */
    char tex[0x40];                 /* 0x44: .tga */
    char coll[0x40];                /* 0x84: .wcd, "" for none */
    int unkC4;
    int state;                      /* 0xC8: CHUNK_* (chunk.c) */
    int prevState;                  /* 0xCC: before ChunkReset */
    struct CHUNK_SLOT *slot;        /* 0xD0: loaded into */
    int texId;                      /* 0xD4: slot index + 2 */
    char unkD8[0xE0 - 0xD8];
    FLOAD load;                     /* 0xE0 */
} CHUNK;

/* A slot a chunk is loaded into, 0x60 bytes; 8 at 0x7161FC0. */
typedef struct CHUNK_SLOT {
    MODEL *models;                  /* 0x00: hdr.count */
    CHUNK_HDR *bounds;              /* 0x04: box of each model */
    int state;                      /* 0x08: SLOT_* (chunk.c) */
    int prevState;                  /* 0x0C */
    int id;                         /* 0x10: group loaded, -1 none */
    CHUNK_HDR hdr;                  /* 0x14 */
    int visible;                    /* 0x44: ChunkHide/ChunkShow */
    char *data;                     /* 0x48: model file */
    char *read;                     /* 0x4C: parse position */
    GRID *grid;                     /* 0x50: collision, NULL if none */
    GRID_CELL *cells;               /* 0x54 */
    char *gridData;                 /* 0x58: collision file */
    VEC3 *tris;                     /* 0x5C */
} CHUNK_SLOT;

extern int g_unk71633B8;

void  ChunkInit(void);
void  ChunkGridSetup(CHUNK_SLOT *s);
void  ChunkGridLoad(CHUNK_SLOT *s, char *name);
int   ChunkTrace(PLAYER *p, HIT *hit);
int   ChunkRay(VEC3 *from, VEC3 *dir, VEC3 *hit, VEC3 *normal);
void  ChunkWant(int id);
void  ChunkRestore(void);
void  ChunkReset(void);
int   ChunkGameStart(int level);
int   ChunkReleaseAll(void);
int   ChunkCull(CHUNK_HDR *box, float *m);
int   ChunkDraw(void);
void *ChunkTex(int id);
void  ChunkRelease(int id);
void  ChunkHide(int id);
void  ChunkShow(int id);
void  ChunkUpdate(int ms);
void  ChunkCellsReset(void);
void  ChunkCellAdd(GRID_CELL *c);
void  ChunkCellsDraw(void);


/* collide.c */

/* A cone: apex, unit axis and the cosine and sine of its half angle. */
typedef struct CONE {
    float cos;                      /* 0x00 */
    VEC3 apex;                      /* 0x04 */
    VEC3 axis;                      /* 0x10 */
    char unk1C[0x5C - 0x1C];
    float sin;                      /* 0x5C */
} CONE;

int   CollTrace(PLAYER *p, HIT *hit, VEC3 *origin, VEC3 *dir);   /* traces a shot ray into hit; nonzero if it hit */
int   RayTriEdges(float *orig, float *dir, float *vert0, float *edge1, float *edge2, float *t, float *u, float *v);
int   ActorShotBody(ACTOR *a, PLAYER *p, HIT *hit);    /* shot against a creature */
void  HitMeshMove(HIER_HIT *hh, float *m, HIT_WORK *w);    /* moves a hit mesh */
int   HitMeshShot(PLAYER *p, HIT_WORK *w, HIER_HIT *hh, VEC3 *dir, HIT *hit);  /* shot against a hit mesh */
int   ActorShotModel(ACTOR *a, PLAYER *p, HIT *hit);    /* shot against a prop */
int   CollActors(PLAYER *p, HIT *hit);
int   Unk427E10(int a, int b);
float Sq(float x);
int   RaySphere(VEC3 *p1, VEC3 *p2, VEC3 *sc, float r);
int   SegSphere(VEC3 *p1, VEC3 *p2, VEC3 *sc, float r);
int   BodyCollOverlap(BODY_COLL *a, BODY_COLL *b);
void  BodyCollUpdate(BODY_COLL *c);               /* readies the bone spheres */
void  BodyCollResetAll(void);
void  BodyCollInit(BODY *body, float radius);
int   ConeHasPoint(VEC3 *p, CONE *c);
int   ConeHasSphere(VEC3 *p, CONE *c, float r);
int   EllipseHasPoint(VEC3 *p, VEC3 *c, float rx, float rz);
int   RayTri(VEC3 *orig, VEC3 *dir, VEC3 *v0, VEC3 *v1, VEC3 *v2, float *t, float *u, float *v);
int   ActorNearest(ACTOR *self, VEC3 *pos);
int   MeshShot(MESH *mesh, float *m, HIT *hit, PLAYER *p);
int   RayPlane(float *plane, VEC3 *orig, VEC3 *dir, VEC3 *out);
int   RayBox(VEC3 *box, VEC3 *orig, VEC3 *dir, VEC3 *out);
GRID_CELL *GridStep(CHUNK_SLOT *s, GRID *g, GRID_CELL *cell, VEC3 *from, VEC3 *dir);
int   GridTrace(CHUNK_SLOT *s, VEC3 *from, VEC3 *dir, VEC3 *hit, VEC3 *normal);  /* trace through a grid */
int   CellTrace(GRID_CELL *c, float *orig, float *dir, float *hit, float *normal);
int   NearPlaneCross(VEC3 *pos, VEC3 *vel);    /* pos + vel crosses the near plane */
int   ActorSegHit(ACTOR *a, VEC3 *pos, VEC3 *move);       /* hit test */
int   ActorSegHitMesh(ACTOR *a, VEC3 *pos, VEC3 *move);
int   MeshSegHit(MESH *mesh, float *m, HIT *hit, VEC3 *orig, VEC3 *dir);
int   StripShot(VTX0 *verts, int n, HIT *hit, VEC3 *origin, VEC3 *dir);  /* ray against a strip */


/* game.c: game states, level start and end, animation tables */
typedef struct ANIM_FILE {
    char name[0x40];
    int stride;                     /* 0x40: bytes per frame, rounded up to 4 once loaded */
    int flags;                      /* 0x44 */
    char *data;                     /* 0x48 */
} ANIM_FILE;

extern QANIM g_queenAnimsDbg[13];        /* copy of queen.c's g_queenAnims */
extern ANIM_FILE g_animFiles[14];
extern float g_animFrame;
extern float g_unk7164800[16];
extern int g_unk71633B4;
extern int g_unk71638D8;
extern int g_unk71638E4;
extern int g_unk71638F4;
extern int g_unk7163938;
extern int g_gunsFiring;                /* guns firing now (GunFireStart) */
extern ACTOR *g_gunFiring1;             /* the last two to start */
extern ACTOR *g_gunFiring2;
extern unsigned int g_gunFireTime;      /* g_blinkFlags at the last shot (GunFired) */
extern int g_gunCount;                  /* gun bases and rovers alive */
extern ACTOR *g_gunLast;                /* the last two to fire */
extern ACTOR *g_gunPrev;

float LoadProgress(void);
void  LoadStep(void);
int   GameUpdate(int n);
int   GameDraw(int n);
int   GameLogic(int ms);
void  GameSetState(unsigned int state);
void  GlobalPowerup(void);
void  GameReset(void);
void  GameStart(int demo);
void  LevelStart(unsigned int level);
void  LevelFree(void);
void  LevelDone(void);
void  GameStop(void);
void  QueenAnimDebug(void);
void  AnimLoadAll(void);
void  BodySetAnim(BODY *body, int anim);

/* A bone of a skinned mesh (MESH.boneData, BODY.boneData), 0x60 bytes. */
typedef struct BONE {
    int unk00;
    int parent;                     /* 0x04: bone index, -1 for a root */
    VEC3 ang;                       /* 0x08: degrees */
    VEC3 ang2;                      /* 0x14: degrees, applied before ang */
    char unk20[0x50 - 0x20];
    VEC3 pos;                       /* 0x50: bind-pose translation */
    int unk5C;
} BONE;

void  QuatUnpack(short *s, float *q);
void  BodyAnimPose(BODY *body, float quats[][4], float *pos, float frame);
void  QuatSlerpPacked(short *a, short *b, float *out, float t);
int   QuatBad(float *q);
void  BodyAnimate(BODY *body);
void  BodyPose(BODY *body);
void  BodyAnimPoseRaw(BODY *body, float quats[][4], VEC3 *pos, float frame);
void  BodyAnimateRaw(BODY *body);


/* game.c: attract mode, credits and coins */
extern int g_logoNext;
extern unsigned int g_attractTime;
extern int g_attractStep;
extern void (*g_attractDraw)(void);
extern char g_creditPrompt[64];
extern char g_creditText[64];
void  AttractLogoStart(void);
void  AttractLogoDraw(void);
void  AttractNoStart(void);
void  AttractBlankDraw(void);
void  AttractMovie0Start(void);
void  AttractMovie1Start(void);
void  AttractMovieDraw(void);
int   AttractTimeout(void);
int   AttractShortTimeout(void);
void  AttractScoresStart(void);
int   AttractScoresDone(void);
int   AttractMovieDone(void);
void  AttractDemo(void);
void  DemoStop(void);
void  AttractStart(void);
void  AttractCheckStart(void);
int   AttractDraw(int dt);
int   AttractUpdate(int dt);
int   PropTouchExplode(ACTOR *a, PLAYER *p, char *hit);
int   PropHitKill(ACTOR *a, VEC3 *p, float radius);
void  CabPowerup(void);
int   CreditsTotal(void);
int   PlayerCanStart(int i);
void  CreditsSpend(int i, int count);
char *CreditPrompt(int player);
char *CreditText(int player);
int   PlayerStartButton(int i);
void  CoinInsert(int i, int count);
void  CabButtons(void);


/* warrior.c */
extern QANIM g_warriorAnims[114];
extern QMOVE g_warHitBody[7], g_warHitHead[3], g_warDie[3], g_warDieHead[6],
             g_warDieBody[5], g_warAttacks[9], g_warRun[1];
QANIM *WarriorAnimFind(int id);
QMOVE *MovePick(QMOVE *m);
int   WarriorInit(ACTOR *a);
int   WarriorDraw(ACTOR *a);
int   WarriorDeathDone(ACTOR *a);
int   WarriorWake(ACTOR *a);
int   WarriorLeap(ACTOR *a);                /* leaps at the camera */
int   WarriorSetJump(ACTOR *a, VEC3 *p);
int   WarriorStaggerDone(ACTOR *a);
int   WarriorGib(ACTOR *a);
int   WarriorHitTest(ACTOR *a, VEC3 *p, float radius);
int   WarriorHit(ACTOR *a, PLAYER *p, HIT *hit);
int   WarriorScript(ACTOR *a);

int   WarriorAttackHit(ACTOR *a);
int   WarriorAttack(ACTOR *a);
int   WarriorAttackLoop(ACTOR *a);
int   WarriorAttackAnim(ACTOR *a);
int   WarriorRun(ACTOR *a);
int   WarriorChase(ACTOR *a);
void  WarriorBoneAdjust(ACTOR *a);
int   WarriorUpdate(ACTOR *a);
void  CreatureLodPick(ACTOR **list, int n);   /* sets their lod */
int   LoaderTurnToward(ACTOR *a, VEC3 *target, float step);


/* utility_light.c */
int   UtilLightInit(ACTOR *a);
int   UtilLightOff(ACTOR *a);
int   UtilLightEffect(ACTOR *a);
int   UtilLightTouch(ACTOR *a, PLAYER *p, char *hit);   /* shot out */
int   UtilLightUpdate(ACTOR *a);

/* victim.c */
extern QANIM g_victimAnims[3];
int   VictimBurst(ACTOR *a);                /* the chestburster comes out */
int   VictimShot(ACTOR *a);
QANIM *VictimAnimFind(int id);
int   VictimInit(ACTOR *a);
int   VictimDeathDone(ACTOR *a);
int   VictimDraw(ACTOR *a);
int   VictimTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   VictimScript(ACTOR *a);
int   VictimUpdate(ACTOR *a);
extern float g_unk520EA8[4], g_unk520EB8[4];      /* blood colour and spread (game.c) */


/* synthload.c */
extern QANIM g_synthLoadAnims[18];
QANIM *SynthLoadAnimFind(int id);
int   SynthLoadInit(ACTOR *a);
int   SynthLoadDeathDone(ACTOR *a);
int   SynthLoadDraw(ACTOR *a);
int   SynthLoadTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   SynthLoadUpdate(ACTOR *a);


/* synth.c */
extern QANIM g_synthAnims[78];
extern QMOVE g_synDie[3], g_synShootStart[1], g_synShootEnd[1], g_synShootTail[1],
             g_synShootStart2[1], g_synShootEnd2[1], g_synShootTail2[1];
QANIM *SynthAnimFind(int id);
int   SynthMuzzle(ACTOR *a);
int   SynthInit(ACTOR *a);
int   SynthDrawGun(ACTOR *a);
int   SynthDraw(ACTOR *a);
int   SynthDeathDone(ACTOR *a);
int   SynthStaggerDone(ACTOR *a);
int   SynthGib(ACTOR *a);
int   SynthHitTest(ACTOR *a, VEC3 *p, float radius);
void  SynthDropGun(ACTOR *a);
int   SynthHit(ACTOR *a, PLAYER *p, HIT *hit);
int   SynthFire(ACTOR *a);
int   SynthSpread(ACTOR *a);
int   SynthShootStart(ACTOR *a);
int   SynthShoot(ACTOR *a);
int   SynthShootTail(ACTOR *a);
int   SynthShootAgain(ACTOR *a);
int   SynthScript(ACTOR *a);
int   SynthUpdate(ACTOR *a);
void  SynthFlash(ACTOR *a, VEC3 *pos);

/* slug.c */
extern QANIM g_slugAnims[18];
QANIM *SlugAnimFind(int id);
int   SlugInit(ACTOR *a);
int   SlugCrawl(ACTOR *a);
int   SlugDeathDone(ACTOR *a);
int   SlugFall(ACTOR *a);
int   SlugDraw(ACTOR *a);
int   SlugShot(ACTOR *a, PLAYER *p, HIT *hit);
int   SlugHitTest(ACTOR *a, VEC3 *p, float radius);
int   SlugTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   SlugLeap(ACTOR *a);
int   SlugBite(ACTOR *a);
int   SlugLand(ACTOR *a);
int   SlugScript(ACTOR *a);
int   SlugUpdate(ACTOR *a);

/* rover.c */
int   RoverCharge(ACTOR *a);
int   RoverDrive(ACTOR *a);
int   RoverTrack(ACTOR *a);
void  RoverShoot(ACTOR *a, VEC3 *ofs, float *m);
int   RoverLaser(ACTOR *a);
int   RoverDraw(ACTOR *a);
int   RoverInit(ACTOR *a);
void  RoverBreak(ACTOR *a, VEC3 *pos);
int   RoverHitTest(ACTOR *a, VEC3 *p, float radius);
int   RoverTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   RoverInRange(ACTOR *a);
int   RoverUpdate(ACTOR *a);


/* playerctl.c */
extern int g_nextPrey;                  /* 0xA05700 */
void  ActorFall(ACTOR *a);
int   ActorInRange(ACTOR *a, VEC3 *p, float dist);
float ActorMoveTo(ACTOR *a, VEC3 *p, float step);
float ActorWalkTo(ACTOR *a, VEC3 *target, float step);   /* 1.0 if it moved */
void  ActorFaceVel(ACTOR *a);
void  ActorTurnToVel(ACTOR *a, float step);
void  AttackPointLevel(ACTOR *a, VEC3 *out, float dist);
void  AttackPoint(ACTOR *a, VEC3 *out, float dist);
void  PlayerSkipMessage(PLAYER *p);
int   ActorNextPrey(ACTOR *a);
int   ActorCheckPrey(ACTOR *a);
int   PlayerHeal(PLAYER *p, float amount);
int   ActorHitPlayer(ACTOR *a, float range, int kind);
PLAYER *PlayerNextAlive(ACTOR *a);
int   PlayerHeld(PLAYER *p);
void  PlayerDie(PLAYER *p);
void  QueenAnimKeys(INPUT_STATE *in);
int   PlayerInput(PLAYER *p);
void  PlayerAddKill(PLAYER *p);
void  PlayerScore(PLAYER *p, int what);

/* jarhead.c */
extern QANIM g_jarheadAnims[78];
int   JarheadFire(ACTOR *a);
int   JarheadDraw(ACTOR *a);
QANIM *JarheadAnimFind(int id);
int   JarheadCarried(ACTOR *a);
int   JarheadInit(ACTOR *a);
int   JarheadDeathDone(ACTOR *a);
int   JarheadTouch(ACTOR *a, PLAYER *p, char *hit);
int   JarheadIdle(ACTOR *a);
int   JarheadScript(ACTOR *a);
int   JarheadUpdate(ACTOR *a);

/* huggy.c */
extern QANIM g_huggyAnims[26];
QANIM *HuggyAnimFind(int id);
int   HuggyInit(ACTOR *a);
int   HuggyCrawl(ACTOR *a);
int   HuggyHatch(ACTOR *a);
int   HuggyJumpOut(ACTOR *a);
int   HuggyDeathDone(ACTOR *a);
int   HuggyNop(ACTOR *a);
int   HuggyShot(ACTOR *a, PLAYER *p, HIT *hit);
int   HuggyHitTest(ACTOR *a, VEC3 *p, float radius);
int   HuggyTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   HuggyLeap(ACTOR *a);
int   HuggyBite(ACTOR *a);
int   HuggyLand(ACTOR *a);
int   HuggyInTube(ACTOR *a);
int   HuggyScript(ACTOR *a);
int   HuggyUpdate(ACTOR *a);

/* hose.c */
int   HoseInit(ACTOR *a);
int   HoseDie(ACTOR *a);
int   HoseTouch(ACTOR *a, PLAYER *p, char *hit);
int   HoseUpdate(ACTOR *a);


/* gunbase.c */
void  GunbaseFire(ACTOR *a, VEC3 *ofs, float *m);   /* a shot from ofs in m */
int   GunbaseTrack(VEC3 *ang, float *m, VEC3 *ofs, float step, VEC3 *angOfs);
void  GunbaseLaser(VEC3 *ofs, float len, float *m);
int   GunbaseShake(ACTOR *a);
int   GunbaseDraw(ACTOR *a);
int   GunbaseInit(ACTOR *a);
void  GunbaseBreak(ACTOR *a, VEC3 *pos);
int   GunbaseHitTest(ACTOR *a, VEC3 *p, float radius);
int   GunbaseTouch(ACTOR *a, PLAYER *p, HIT *hit);
void  GunfxInit(GUNFX *g);
void  GunfxDrawFlash(ACTOR *a, VEC3 *pos);
void  GunfxDrawGlow(ACTOR *a, VEC3 *pos, GUNFX *g);
int   GunbaseUpdate(ACTOR *a);

/* guntri.c */
int   GuntriDraw(ACTOR *a);
int   GuntriInit(ACTOR *a);
int   GuntriHitTest(ACTOR *a, VEC3 *p, float radius);
int   GuntriTouch(ACTOR *a, PLAYER *p, HIT *hit);
void  GuntriCharge(ACTOR *a);
int   GuntriUpdate(ACTOR *a);


/* egg.c */
extern QANIM g_eggAnims[4];
QANIM *EggAnimFind(int id);
int   EggInit(ACTOR *a);
int   EggOpen(ACTOR *a);
int   EggDie(ACTOR *a);
int   EggNop(ACTOR *a);
int   EggHitTest(ACTOR *a, VEC3 *p, float radius);
int   EggTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   EggScript(ACTOR *a);
int   EggUpdate(ACTOR *a);


/* dragon.c */
QANIM *DragonAnimFind(int id);
int   DragonActivate(ACTOR *a);
int   DragonInit(ACTOR *a);
void  DragonEscortSet(ACTOR *a, int dead);
int   DragonDraw(ACTOR *a);
int   DragonScannerUpdate(ACTOR *a);
void  DragonDie(ACTOR *a);
int   DragonHurt(ACTOR *a, float dmg, float armorDmg);
int   DragonHitTest(ACTOR *a, VEC3 *p, float radius);
int   DragonTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   DragonEscortIn(ACTOR *a);
int   DragonUpdate(ACTOR *a);
int   DragonDrawHud(ACTOR *a);
int   DragonDrop(VEC3 pos);

/* dburster.c */
QANIM *DbursterAnimFind(int id);
int   DbursterInit(ACTOR *a);
int   DbursterShot(ACTOR *a, PLAYER *p, HIT *hit);
int   DbursterDie(ACTOR *a);
int   DbursterNop(ACTOR *a);
void  DbursterBurst(ACTOR *a, VEC3 *dir, int quiet);
int   DbursterHitTest(ACTOR *a, VEC3 *p, float radius);
int   DbursterTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   DbursterUpdate(ACTOR *a);

/* ctower.c */
extern float g_ctRate;
void  CtowerBeamReset(ACTOR *a);
int   CtowerActivate(ACTOR *a);
float CtowerRate(void);
void  GunFireStart(ACTOR *a);
void  GunFireEnd(ACTOR *a);
void  GunFireReset(void);
int   GunFireRecent(void);
int   GunCanFire(ACTOR *a);
void  GunFired(ACTOR *a);
int   CtowerLockdown1(ACTOR *a);
int   CtowerLockdown2(ACTOR *a);
int   CtowerLockdown3(ACTOR *a);
int   CtowerDrawScan(ACTOR *a);
int   CtowerDrawBeam(ACTOR *a);
int   CtowerDraw(ACTOR *a);
int   CtowerInit(ACTOR *a);
int   CtowerFinish(ACTOR *a);
int   CtowerHitTest(ACTOR *a, VEC3 *p, float radius);
int   CtowerTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   CtowerSpawn(ACTOR *a, int tower);
int   CtowerChildGone(ACTOR *a);
void  CtowerDrawSpark(int frame, VEC3 *pos);
int   CtowerUpdate(ACTOR *a);
int   CtowerDrop(VEC3 pos);


/* bursty.c */
extern QANIM g_burstyAnims[9];
QANIM *BurstyAnimFind(int id);
int   BurstyAim(ACTOR *a);
int   BurstyBite(ACTOR *a);
int   BurstyLand(ACTOR *a);
int   BurstyLeap(ACTOR *a);
int   BurstyCrawl(ACTOR *a);
int   BurstyEmerge(ACTOR *a, VEC3 *pos, VEC3 *dir);      /* out of the chest, then a leap */
int   BurstyEmergeBite(ACTOR *a, VEC3 *pos, VEC3 *dir);  /* stays in the chest, biting */
int   BurstyDrop(ACTOR *a);
int   BurstyInit(ACTOR *a);
int   BurstyDie(ACTOR *a);
int   BurstyHitTest(ACTOR *a, VEC3 *p, float radius);
int   BurstyTouch(ACTOR *a, PLAYER *p, HIT *hit);
int   BurstyScript(ACTOR *a);
int   BurstyUpdate(ACTOR *a);


/* apc.c */
int   ApcInit(ACTOR *a);
int   ApcShot(ACTOR *a, PLAYER *p);
int   ApcUpdate(ACTOR *a);
int   ApcRide(ACTOR *a);

/* ai.c */
AI_CTRL *ActorAi(ACTOR *a);
void  AiScriptGoto(ACTOR *a, int n);
void  AiLeapMove(ACTOR *a);
int   Chance(float p);
int   ActorStartFall(ACTOR *a);
int   AiFlag(BODY *body);
void  AiReset(BODY *body);
void  AiSetState(AI_CTRL *ai, unsigned int state);
void  MatLookAt(VEC3 *pos, VEC3 *at, float *m);
void  MatLookAtRoll(VEC3 *pos, VEC3 *at, float angle, float *out);
void  ActorFaceDir(ACTOR *a, VEC3 *d);
void  ActorFaceActor(ACTOR *a, ACTOR *b);
void  ActorFacePoint(ACTOR *a, VEC3 *p);
int   ActorTurnTo(ACTOR *a, VEC3 *target, float step);
int   ActorTurnToActor(ACTOR *a, ACTOR *b, float step);
void  ActorFaceMatrix(ACTOR *a, VEC3 *p, float *m);
void  ActorPointToward(ACTOR *a, ACTOR *b, float dist, VEC3 *out);
void  ActorPlaceAt(ACTOR *a, ACTOR *b, VEC3 *ofs);
void  AiNop(void);
void  AiTick(BODY *body);
void  ActorsUpdate(void);
void  ActorsPose(void);
void  ActorsReset(void);
void  PickWeighted(int *tbl, int *a, int *b);
void  AnimPlay(ACTOR *a, float start, float end);
void  AnimPlayBlended(ACTOR *a, float start, float end);
void  AnimSet(ACTOR *a, float start, float end);
void  AnimSetHold(ACTOR *a, float start, float end);
void  AnimPlayKeep(ACTOR *a, float start, float end);
void  AnimPlayThen(ACTOR *a, float start, float end, ACTOR_CB done);
void  AnimSetSpeed(ACTOR *a, float speed);
void  AnimSetThen(ACTOR *a, float start, float end, ACTOR_CB done);
void  AnimInterrupt(ACTOR *a, float start, float end, ACTOR_CB done);
void  AnimEventOnce(ACTOR *a, float frame, ACTOR_CB fn);
void  AnimEvent(ACTOR *a, float frame, ACTOR_CB fn);
void  AnimFreeze(ACTOR *a, float frame);
int   AnimStop(ACTOR *a);
int   AnimPause(ACTOR *a);
void  AnimReset(BODY *body);
void  AnimSlowBoth(BODY *a, BODY *b);
float AnimTimeToEvent(BODY *body);
int   AnimStep(ACTOR *a);
int   AnimNop(ACTOR *a);
void  AnimBlendTo(BODY *body, AI_ANIM *anim, float frame, float blendSpeed);
void  AnimRootMove(BODY *body);
int   AnimHold(ACTOR *a);
int   AnimLoop(ACTOR *a);
int   AnimLoopBlend(ACTOR *a);
int   BodyRootYaw(BODY *body);
void  ActorRootDelta(ACTOR *a, float *q1, float *q2, VEC3 *from, VEC3 *to);

/* Source mods (mods branch only). */
#include "modres.h"

#endif /* ABH_H */