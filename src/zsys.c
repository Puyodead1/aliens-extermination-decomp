/*
 * zsys.c - the main loop: powerup of every subsystem, the game modes and
 * their per-frame callbacks, the loading screen, and Display (the GLUT
 * display callback that runs one whole frame). Also a few random helpers.
 *
 * A mode is a set of three callbacks: update (run before the scene),
 * draw (run after the HUD) and sound (run after the audio update).
 * Unk496840 queues the next mode; it takes over at the start of the
 * following frame.
 *
 * Original object: functions 0x496260..0x4979A8, .data 0xA01A20 (the
 * missing-dongle screen images), .bss 0xA0A5A0 and 0xA0A920..0xA0A974.
 * The game's own code ends here; import thunks and library code follow.
 */
#include "abh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Game modes (the argument of Unk496840). */
#define MODE_LOAD       0x01
#define MODE_02         0x02
#define MODE_04         0x04
#define MODE_MENU       0x20
#define MODE_40         0x40
#define MODE_SELECT     0x80
#define MODE_100        0x100

#define DONGLE_TEX      0x37D

typedef struct ZMODE {
    unsigned int mode;
    int pending;                    /* 0x04: a new mode is queued */
    int (*update)(int n);           /* 0x08 */
    int (*draw)(int n);             /* 0x0C */
    int (*sound)(int n);            /* 0x10 */
} ZMODE;

/* Shown in place of the game when the dongle check fails; only the first
   is used. */
// GLOBAL: ABH 0xa01a20
IMAGE g_dongleImages[2] = {
    { 0.0f, 0.0f, 400.0f, 300.0f, 0.0f, 200.0f, 0.0f, 0.0f, 0.000977f, 0.608398f, 0.780273f, 0.024414f },
    { 0.0f, 0.0f, 512.0f, 200.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.000977f, 0.999023f, 0.999023f, 0.610352f },
};

// GLOBAL: ABH 0xa0a920
ZMODE g_mode;

// GLOBAL: ABH 0xa0a960
ZMODE g_nextMode;

/* Loading screen, update: load one startup sound, then the textures, then
   one permanent resource per frame; when all is loaded go to mode 2. */
// FUNCTION: ABH 0x496260
int ZsysLoadUpdate(int n)
{
    CamSetupFixed();
    SetOrtho();
    DrawRect(0.0f, 0.0f, 800.0f, 600.0f, 0xFF000000);
    if (!g_unk716393C)
        g_unk7163940 = SoundLoadNext();
    else if (!g_unk7163934)
        ZgLoadTextures();
    else if (g_unk7163920)
        LoadStep();
    else {
        g_memPool = 1;
        Unk496840(MODE_02);
    }
    return 0;
}

/* Loading screen, draw: title, version, hardware checks and progress. */
// FUNCTION: ABH 0x496330
int ZsysLoadDraw(int n)
{
    float x;
    float y;
    float step;
    int pct;
    int guns;
    int io;

    x = 50.0f;
    y = 50.0f;
    step = 40.0f;
    TextDraw(8, "ALIENS: EXTERMINATION", x, y);
    y = y + step;
    if (g_unk7163F7C == 0)
        sprintf(g_tmpStr, "%s US", g_version);
    else if (g_unk7163F7C == 1)
        sprintf(g_tmpStr, "%s JP", g_version);
    TextDraw(3, g_tmpStr, x, y);
    y = y + step;
    TextDraw(3, "\"2006 GLOBALVR / PLAYMECHANIX", x, y);
    y = y + step;

    io = IoCount();
    if (io == 1) {
        sprintf(g_tmpStr, "I/O... GVRIO CARD FOUND");
        TextDraw(3, g_tmpStr, x, y);
        y = y + step;
    } else {
        TextColor(0xFF0000FF);
        sprintf(g_tmpStr, "I/O ERROR... NO GVRIO CARD FOUND");
        TextDraw(3, g_tmpStr, x, y);
        y = y + step;
        TextColor(0xFFFFFFFF);
    }

    guns = GunCount();
    if (guns == 2) {
        sprintf(g_tmpStr, "I/O... 2 ALIENS GUNS FOUND");
        TextDraw(3, g_tmpStr, x, y);
        y = y + step;
    } else {
        TextColor(0xFF0000FF);
        switch (guns) {
        case 0:
            sprintf(g_tmpStr, "I/O ERROR... NO ALIENS GUNS FOUND");
            break;
        case 1:
            sprintf(g_tmpStr, "I/O ERROR... ONLY ONE ALIENS GUN FOUND");
            break;
        default:
            sprintf(g_tmpStr, "I/O ERROR... %d ALIENS GUNS FOUND", guns);
            break;
        }
        TextDraw(3, g_tmpStr, x, y);
        y = y + step;
        TextColor(0xFFFFFFFF);
    }

    TextColor(0xFF0000FF);
    if (g_settingsReset) {
        TextDraw(3, "ADJUSTMENT FILE ERROR: RESTORING DEFAULTS", x, y);
        y = y + step;
    }
    if (g_unk7162438) {
        TextDraw(3, "HIGH SCORE FILE ERROR: RESTORING DEFAULTS", x, y);
        y = y + step;
    }
    TextColor(0xFFFFFFFF);

    sprintf(g_tmpStr, "LOADING AUDIO SYSTEMS...  %.f %%", g_unk7163940 * 100.0f);
    TextDraw(3, g_tmpStr, x, y);
    y = y + step;
    if (g_unk7163940 >= 1.0f) {
        if (!g_unk7163934) {
            sprintf(g_tmpStr, "LOADING PERMANENT MEMORY...");
            TextDraw(3, g_tmpStr, x, y);
            y = y + step;
        } else {
            sprintf(g_tmpStr, "LOADING PERMANENT MEMORY...COMPLETE");
            TextDraw(3, g_tmpStr, x, y);
            y = y + step;
            pct = (int)(LoadProgress() * 100.0f);
            sprintf(g_tmpStr, "LOADING GRAPHICS SYSTEMS...  %d %%", pct);
            TextDraw(3, g_tmpStr, x, y);
            y = y + step;
        }
    }
    return 0;
}

// FUNCTION: ABH 0x4967d0
int ZsysLoadSound(int n)
{
    return 0;
}

/* Replaces the draw callback of the current mode. */
// FUNCTION: ABH 0x496800
void SetFrameFn(int (*fn)(int n))
{
    g_mode.draw = fn;
}

/* Queues a mode change; it takes effect in the next frame. */
// FUNCTION: ABH 0x496840
void Unk496840(unsigned int mode)
{
    g_nextMode.mode = mode;
    switch (mode) {
    case MODE_LOAD:
        GameSetState(0x10000);
        g_nextMode.update = ZsysLoadUpdate;
        g_nextMode.draw = ZsysLoadDraw;
        g_nextMode.sound = ZsysLoadSound;
        StartLog("zg_powerup_load");
        break;
    case MODE_04:
    case MODE_40:
    case MODE_100:
        g_nextMode.update = GameUpdate;
        g_nextMode.draw = GameDraw;
        g_nextMode.sound = GameLogic;
        break;
    case MODE_02:
        GameSetState(0x200000);
        g_nextMode.update = AttractDraw;
        g_nextMode.draw = NULL;
        g_nextMode.sound = AttractUpdate;
        break;
    case MODE_SELECT:
        Unk42CD70();
        g_nextMode.update = Unk42CE20;
        g_nextMode.draw = NULL;
        g_nextMode.sound = Unk42CF50;
        break;
    case MODE_MENU:
        g_nextMode.update = NULL;
        g_nextMode.draw = NULL;
        g_nextMode.sound = NULL;
        break;
    }
    g_mode.pending = 1;
}

/* Switches to the queued mode. */
// FUNCTION: ABH 0x4969f0
void ZsysModeUpdate(void)
{
    if (g_mode.pending) {
        memcpy(&g_mode, &g_nextMode, sizeof(g_mode));
        memset(&g_nextMode, 0xA5, sizeof(g_nextMode));
        g_mode.pending = 0;
        switch (g_mode.mode) {
        case MODE_02:
            AttractStart();
            break;
        case MODE_04:
            GameStart(0);
            break;
        case MODE_MENU:
            GameSetState(0x800);
            MenuEnter();
            break;
        }
    }
}

// FUNCTION: ABH 0x496ac0
int ZsysPowerup(void)
{
    PoolResetAll();
    ChunkInit();
    Unk439440();
    LightInit();
    EffectsEarlyInit();
    StartLog("zmem_powerup");
    GlobalPowerup();
    StartLog("global_powerup");
    AudInit();
    StartLog("vpAdj_powerup");
    ZioPowerup();
    StartLog("zio_powerup");
    GunInit();
    StartLog("gun");
    ZgPowerup();
    StartLog("zg_powerup");
    TexInit();
    StartLog("tex_powerup");
    FontInit();
    StartLog("font_powerup");
    CamRestart();
    StartLog("zcam_powerup");
    SpawnReset();
    StartLog("spawn_powerup");
    PugReset();
    StartLog("pug_powerup");
    PlayersInit();
    StartLog("player_powerup");
    Unk42D0A0();
    StartLog("debug_powerup");
    AudioPowerup();
    StartLog("audio_powerup");
    AviPowerup();
    StartLog("zgavi_powerup");
    CabPowerup();
    StartLog("cab_powerup");
    Unk496840(MODE_LOAD);
    return 0;
}

// FUNCTION: ABH 0x496c50
void Unk496C50(void)
{
}

/* Frame counters and the pulsing colour and scale. */
// FUNCTION: ABH 0x496c80
void ZsysFrameTick(void)
{
    float t;
    int r;
    int g;
    int b;

    g_zioFrame++;
    g_blinkFlags++;
    g_unk71637D0 += g_unk7162420;

    t = (float)(g_unk71637D0 % 16);
    t = FAbs(8.0f - t);
    t = t * 0.125f;
    t = t * 255.0f;
    r = (int)t;
    g = (int)t;
    b = (int)t;
    g_unk7163818 = 0xFF000000 | r << 16 | g << 8 | b;

    t = (float)(g_unk71637D0 / 2 % 16);
    t = FAbs(8.0f - t);
    t = t * 0.0625f;
    t = t + 0.75f;
    if (t >= 1.0f)
        g_unk716381C = t;
    else
        g_unk716381C = 1.0f;
}

/* The GLUT display callback: one whole frame. */
// FUNCTION: ABH 0x496e10
void __cdecl Display(void)
{
    // GLOBAL: ABH 0xa0a5a0
    static unsigned int lastFrame;
    int i;
    int unk;
    unsigned int start;
    unsigned int elapsed;
    int fps;
    VEC3 pos;
    IMAGE *img;
    float t;
    ACTOR *a;

    unk = 1;
    ProfReset();
    ProfFrame();
    start = TimerMicroseconds();
    ZsysModeUpdate();
    GlSetup();
    if (!DongleIsValid()) {
        img = &g_dongleImages[0];
        if (!g_unk7163828) {
            g_unk7163828 = 1;
            SoundPauseAll();
        }
        DrawImage(DONGLE_TEX, 0.0f, 0.0f, img->u0, img->v0, 800.0f, 600.0f, img->u1, img->v1);
    } else {
        if (g_unk7163828) {
            g_unk7163828 = 0;
            SoundResumeAll();
        }
        AudioUpdate();
        g_unk7162420 = 1;
        g_unk71633BC = 0;
        g_unk71637CC = 0;
        g_activePlayers = 0;
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].state == PLAYER_PLAYING)
                g_activePlayers++;
        }
        ZsysFrameTick();
        if (g_mode.update)
            g_mode.update(0);

        g_unk7163820 = 1;
        if (MessageWaits())
            g_unk7163820 = 0;
        if (g_gameFlags == 0x20000)
            g_unk7163820 = 0;
        g_unk7163824 = 0;
        if (g_gameMode == 4) {
            t = CamGetTime();
            if (t > 300.0f && t < 2900.0f)
                g_unk7163824 = 1;
        }

        SetPerspective();
        BodyCollResetAll();
        ProfMark(0);
        LightFrame();
        ProfMark(1);
        if (!(g_debugFlags & 0x200))
            ChunkDraw();
        ProfMark(2);
        if (g_debugFlags & 8) {
            SetOrtho();
            QueenAnimDebug();
            SetPerspective();
        }

        if (g_unk7163584 == 1) {
            g_unk7163584 = 2;
            g_paused = 0;
        } else if (g_unk7163584 == 2) {
            g_unk7163584 = 0;
            g_paused = -1;
        } else if (g_unk716357C) {
            g_unk716357C = 0;
            g_paused = ~g_paused;
        }
        if (g_paused)
            ActorsPose();
        else {
            g_unk7162424 += g_unk7162420;
            ActorsUpdate();
        }
        ActorSortVisible();
        ProfMark(7);
        ZioUpdate();
        if (g_gameFlags == 1 && g_unk7163904) {
            if (g_unk71633E4)
                ZioRecord(&g_input[0], &g_input[1]);
            else
                ZioPlay(&g_input[0], &g_input[1]);
        }
        ProfMark(3);
        PlayerInput(&g_players[0]);
        ProfMark(4);
        PlayerInput(&g_players[1]);
        ProfMark(5);
        LampsUpdate();
        ProfMark(6);
        if (!(g_debugFlags & 0x100))
            ActorDrawVisible();
        ProfMark(8);
        if (!(g_debugFlags & 0x800)) {
            if (!g_paused)
                EffectsUpdate(g_unk7162420);
            EffectsDraw();
        }
        ProfMark(9);

        SetPerspective();
        LightDrawDebug();
        if (g_debugFlags & 0x8000)
            DebugDrawFrustum(CamMain(), 0x80FF0000);
        if (g_debugFlags & 0x4000)
            DebugDrawCamPath(CamMain(), 0x80FF0000);
        if (g_debugFlags & 0x40000)
            SceneDrawAreas();
        if (g_unk7163574)
            DebugDrawPath((SCENE_REC *)g_unk7163574, g_unk520E28);
        RegionDetect();

        SetOrtho();
        if (!(g_debugFlags & 0x400))
            HudDraw();
        ProfMark(10);
        EffectsDrawOverlay();
        if (g_mode.draw)
            g_mode.draw(0);
        VolumeBarDraw();
        ProfMark(11);
        g_unk716346C = 25;
        if (g_debugFlags & 1) {
            a = ActorFirst();
            while (a) {
                DebugLabelActor(a);
                a = ActorNext(a);
            }
        }
        if (g_debugFlags & 2)
            ScriptDebugDraw();
        if (g_debugFlags & 0x80000)
            ActorDebugInfo();
        if (g_debugFlags & 0x2000)
            LightDrawInfo();
        if (g_freeCam) {
            DebugTitle("CAMERA");
            CamGetPos(&pos);
            sprintf(g_tmpStr, "%f %f %f   %f", pos.x, pos.y, pos.z, CamGetFov());
            DebugLine(g_tmpStr);
        }
        if (g_debugFlags & 0x40)
            ProfDraw();
        if (g_debugFlags & 0x800000) {
            TextDraw(0, PugGetStatus(), 130.0f, 10.0f);
            sprintf(g_tmpStr, "%d %d %d", PoolUsed(0), PoolUsed(1), PoolUsed(2));
            TextDraw(0, g_tmpStr, 500.0f, 10.0f);
            sprintf(g_tmpStr, "%d %d %dMb", TexMemUsed(), ZgListBytes(),
                    (TexMemUsed() + ZgListBytes()) / 0x100000);
            TextDraw(0, g_tmpStr, 500.0f, 30.0f);
            sprintf(g_tmpStr, "%d", TimerMicroseconds() - start);
            TextDraw(0, g_tmpStr, 350.0f, 10.0f);
            elapsed = TimerMicroseconds() - lastFrame;
            if (elapsed != 0)
                fps = 1000000 / elapsed;
            sprintf(g_tmpStr, "%d", fps);
            if (fps < 50)
                TextColor(0xFF0000FF);
            if (fps < 10)
                TextColor(0xFF00FFFF);
            TextDraw(0, g_tmpStr, 450.0f, 10.0f);
            lastFrame = TimerMicroseconds();
            TextColor(0xFFFFFFFF);
        }
        if (g_debugFlags & 0x400000)
            DebugDrawTimes();
        if (g_unk7163570 > 0) {
            g_unk7163570--;
            if (g_unk7163570 & 0x10)
                TextColor(0xFF0000FF);
            else
                TextColor(0xFF00FFFF);
            TextDraw(TEXT_CENTER, g_unk7163470, 400.0f, 300.0f);
            TextColor(0xFFFFFFFF);
        }
        if (g_paused) {
            if (g_blinkFlags & 0x10)
                TextColor(0xFF0000FF);
            else
                TextColor(0xFF00FFFF);
            TextDraw(TEXT_CENTER, "PAUSED", 400.0f, 330.0f);
            TextColor(0xFFFFFFFF);
        }
        AudUpdate(g_unk7162420);
        if (g_mode.sound)
            g_mode.sound(1000);
        ActorPurge();

        /* With a movie playing, hold the frame to 33.1 ms. */
        elapsed = TimerMicroseconds() - start;
        if (g_unk71633BC) {
            g_blinkFlags++;
            g_unk71637D0++;
            while (elapsed < 33100)
                elapsed = TimerMicroseconds() - start;
        }
    }
    GsSwapBuffers();
}

/* A random number in 0..n-1. */
// FUNCTION: ABH 0x4977f0
int Unk4977F0(int n)
{
    int r;

    r = rand();
    r = r % n;
    return r;
}

/* A random float in 0..max. */
// FUNCTION: ABH 0x497850
float RandF(float max)
{
    int r;
    float f;

    r = rand();
    f = (float)r;
    f = f / 32767.0f;
    f = f * max;
    return f;
}

/* A random unit vector with positive components. */
// FUNCTION: ABH 0x4978b0
void RandDir(float *v)
{
    v[0] = RandF(1.0f);
    v[1] = RandF(1.0f);
    v[2] = RandF(1.0f);
    VecNormalize(v);
}

/* A random unit vector. */
// FUNCTION: ABH 0x497930
void RandDirSigned(float *v)
{
    v[0] = RandF(2.0f) - 1.0f;
    v[1] = RandF(2.0f) - 1.0f;
    v[2] = RandF(2.0f) - 1.0f;
    VecNormalize(v);
}
