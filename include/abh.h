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

/* ---- pug protocol (0x466910..) ---------------------------------------- */
void PugReceive(char *buf, int len);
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
