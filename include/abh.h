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

void  Unk43D390(PLAYER *p);
void  Unk43D9B0(PLAYER *p);
void  Unk43DE50(PLAYER *p);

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

/* ---- pug.c (0x465E30..0x466A4B)--------------------------------------- */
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
