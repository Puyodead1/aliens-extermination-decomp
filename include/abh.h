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

/* Player record, 0x394 bytes, array at 0x7164840 (player.c). */
typedef struct PLAYER_SLOT {
    int active;                     /* 0x00 */
    float x, y, z;                  /* 0x04: slot 3 holds the cursor (400, 300) */
    char unk10[0x30 - 0x10];
} PLAYER_SLOT;

typedef struct PLAYER {
    int id;                         /* 0x000: index in g_players */
    int state;                      /* 0x004: PLAYER_* */
    int unk008;
    unsigned int color;             /* 0x00C: 0xAA00 player 1, 0xAA0000 player 2 */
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
    int unk054[20];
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
    int unk1B8;
    char unk1BC[0x1E8 - 0x1BC];
    PLAYER_SLOT slots[4];           /* 0x1E8 */
    char unk2A8[0x2B0 - 0x2A8];
    int unk2B0;
    char unk2B4[0x2C8 - 0x2B4];
    float unk2C8;
    int unk2CC;
    int unk2D0;
    char unk2D4[0x2F0 - 0x2D4];
    float unk2F0;
    int unk2F4;
    int unk2F8;
    char unk2FC[0x394 - 0x2FC];
} PLAYER;

#define PLAYER_IDLE     1
#define PLAYER_PLAYING  2
#define PLAYER_DEAD     4
#define PLAYER_CONTINUE 8
#define PLAYER_GAMEOVER 16

typedef struct VEC3 {
    float x, y, z;
} VEC3;

/* Animation state of a model instance. */
typedef struct MODEL_STATE {
    int unk00;
    int unk04;
    int anim;                       /* 0x08 */
    char unk0C[0x28 - 0x0C];
    void (*onAnimEnd)();            /* 0x28 */
} MODEL_STATE;

/* Per-type part of an actor (0x3E0 bytes at ACTOR+0x1E0). */
typedef struct ACTOR_INST {
    float matrix[16];               /* 0x000 */
    char unk040[0x80 - 0x40];
    MODEL_STATE *model;             /* 0x080 */
    char unk084[0x3DC - 0x84];
    unsigned int timer;             /* 0x3DC */
} ACTOR_INST;

/* Game object (enemies, pickups, ...). Only the fields used so far are
 * named; the size is at least 0x5D8. */
typedef struct ACTOR ACTOR;
struct ACTOR {
    char unk000[0x0C];
    int unk00C;
    void *unk010;
    char unk014[0x18 - 0x14];
    int state;                      /* 0x018 */
    char unk01C[0x54 - 0x1C];
    unsigned int type;              /* 0x054 */
    char unk058[0x5C - 0x58];
    VEC3 pos;                       /* 0x05C */
    char unk068[0x6C - 0x68];
    float rot;                      /* 0x06C */
    char unk070[0x74 - 0x70];
    float scale[3];                 /* 0x074 */
    char unk080[0x130 - 0x80];
    int moving;                     /* 0x130 */
    VEC3 vel;                       /* 0x134 */
    float unk140;
    float gravity;                  /* 0x144 */
    float unk148;
    char unk14C[0x194 - 0x14C];
    int unk194;
    char unk198[0x1C0 - 0x198];
    unsigned int age;               /* 0x1C0: frames */
    char unk1C4[0x1D0 - 0x1C4];
    float spin[2];                  /* 0x1D0 */
    char unk1D8[0x1E0 - 0x1D8];
    ACTOR_INST inst;                /* 0x1E0 */
    int  (*onInit)(ACTOR *a);       /* 0x5C0 */
    int unk5C4;
    int unk5C8;
    int  (*onTouch)(ACTOR *a, PLAYER *p, char *hit);   /* 0x5CC */
    void (*onUpdate)(ACTOR *a);     /* 0x5D0 */
    int  (*onDraw)(ACTOR *a);       /* 0x5D4 */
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
extern int g_unk670E760;                /* owner unknown, only its address is used */
extern void *g_memPool;
extern int g_clearBlack;
extern float g_clearAlpha, g_clearRed, g_clearGreen, g_clearBlue;
extern float g_fogStart, g_fogEnd, g_fogScale;
extern float g_frustLeft, g_frustRight, g_frustBottom, g_frustTop,
             g_frustNear, g_frustFar;
extern char g_tmpStr[];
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
void  Unk46AE20(PLAYER *p);
void  Unk47C090(PLAYER *p, unsigned int type, char *hit);
void  Unk486D60(VEC3 *out);
void  Unk48A480(void);                          /* MODEL_STATE.onAnimEnd */
void  ModelDraw(int model);                     /* 0x48EC80 */

/* Called from pug.c PugHandle; names and return types provisional. */
void  Unk43C0C0(int arg);
void  Unk43C420(void);
void  Unk43C4E0(void);
void  Unk43C5A0(void);
void  Unk43CB10(char **data, int *count, int arg);
int   Unk46B900(int arg);
int   Unk46BE20(char **list);                   /* returns count of 0x50-byte records */
void  Unk477550(char *data);
int   Unk477690(int arg, char *buf);            /* fills 0x2E4 bytes */
void  Unk477710(int arg);
void  Unk4777C0(void);
void  Unk477BC0(int arg);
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
void PlayerSetDead(PLAYER *p);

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

#endif /* ABH_H */
