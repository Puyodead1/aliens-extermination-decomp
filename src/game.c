/*
 * game.c - provisional home for functions of the large game object that
 * uses the globals around 0x7162000..0x7165000. Its real extent is not
 * known yet (roughly 0x41D000..0x427000); functions move out when object
 * boundaries become clear.
 */
#include "abh.h"
#include <string.h>

/* Red, for the debug trail's spheres (trail.c); owner unknown. */
// GLOBAL: ABH 0x520e18
float g_unk520E18[4] = { 1.0f, 0, 0, 0 };

/* Green, for the debug shadow mesh and scene paths (debug.c); owner unknown. */
// GLOBAL: ABH 0x520e28
float g_unk520E28[4] = { 0, 1.0f, 0, 0 };

/* Blue, for normals, rays and second radii in the debug draws (debug.c). */
// GLOBAL: ABH 0x520e38
float g_unk520E38[4] = { 0, 0, 1.0f, 0 };

/* White and yellow; unreferenced. */
// GLOBAL: ABH 0x520e48
float g_unk520E48[4] = { 1.0f, 1.0f, 1.0f, 0 };

// GLOBAL: ABH 0x520e58
float g_unk520E58[4] = { 1.0f, 1.0f, 0, 0 };

/* Cyan, for the debug area outlines (scene.c) and triangles (debug.c);
   owner unknown. */
// GLOBAL: ABH 0x520e68
float g_unk520E68[4] = { 0, 1.0f, 1.0f, 0 };

/* Smoke colours and their random ranges for model pieces (piece.c) and
 * others; owner unknown. */
// GLOBAL: ABH 0x520e88
float g_unk520E88[4] = { 0.45f, 0.7f, 0, 0 };

// GLOBAL: ABH 0x520e98
float g_unk520E98[4] = { 0.1f, 0.1f, 0.1f, 0 };

// GLOBAL: ABH 0x520ec8
float g_unk520EC8[4] = { 0.9f, 0.9f, 0.9f, 0 };

// GLOBAL: ABH 0x520ed8
float g_unk520ED8[4] = { 0.05f, 0.05f, 0.05f, 0 };

/* Colours passed to the queen's breath effect; owner unknown. */
// GLOBAL: ABH 0x520ef8
float g_unk520EF8[4] = { 0.5f, 0.7f, 0, 0 };

// GLOBAL: ABH 0x520f08
float g_unk520F08[4] = { 0.4f, 0.4f, 0.3f, 0 };

/* Unit axes; owner unknown (used by rocket.c). */
// GLOBAL: ABH 0x520f18
float g_axisX[4] = { 1.0f, 0, 0, 0 };

// GLOBAL: ABH 0x520f28
float g_axisY[4] = { 0, 1.0f, 0, 0 };

// GLOBAL: ABH 0x520f38
float g_axisZ[4] = { 0, 0, 1.0f, 0 };

/* Euler angles: a quarter turn about Y; owner unknown (SpawnActor). */
// GLOBAL: ABH 0x520f48
float g_rotY90[4] = { 0, 1.5707964f, 0, 0 };

/* Owner unknown; passed to SoundPlay3D as the position. */
// GLOBAL: ABH 0x6910c90
VEC3 g_listenerPos;

/* Owner unknown; only its address is used (queen hit effects). */
// GLOBAL: ABH 0xa05728
VEC3 g_unkA05728;

/* Counters used by SpawnActor to vary actors; owner unknown. */
// GLOBAL: ABH 0xa058b8
int g_unkA058B8;

// GLOBAL: ABH 0xa058bc
int g_unkA058BC;

/* Texture atlas entries for the HUD; owner unknown, contents not reproduced
 * yet (initialised .data in the original). Size unknown. */
// GLOBAL: ABH 0x9f06c0
IMAGE g_unk9F06C0[1];

// GLOBAL: ABH 0x71637cc
int g_unk71637CC;

/* Frames advanced this tick. */
// GLOBAL: ABH 0x7162420
int g_unk7162420;

// GLOBAL: ABH 0x7163820
int g_unk7163820;

/* Set in game mode 4 while the camera time is between 300 and 2900. */
// GLOBAL: ABH 0x7163824
int g_unk7163824;

/* Set while the missing-dongle screen is up. */
// GLOBAL: ABH 0x7163828
int g_unk7163828;

// GLOBAL: ABH 0x71636bc
float g_unk71636BC[16];

/* Sound volumes shown by the debug overlay. */
/* Frames left to show the volume bar. */
// GLOBAL: ABH 0x7163804
int g_volumeShow;

// GLOBAL: ABH 0x7163808
float g_gameVolume;

// GLOBAL: ABH 0x716380c
float g_attractVolume;

// GLOBAL: ABH 0x7163810
float g_attractPercent;

/* Threat pedal hint: shown while >= 0, frames shown. */
// GLOBAL: ABH 0x71638c4
int g_unk71638C4;

// GLOBAL: ABH 0x71638c8
int g_unk71638C8;

/* Frames the MISSION COMPLETE text has shown. */
// GLOBAL: ABH 0x71638f0
unsigned int g_unk71638F0;

/* Camera heading of the last 10 frames; the radar shows the oldest. */
// GLOBAL: ABH 0x71637dc
float g_radarHeading[10];

/* Blips in front on the radar (never set: they are all behind). */
// GLOBAL: ABH 0xa0a590
int g_radarAhead;

/* Set while the typing sound of the markup text plays. */
// GLOBAL: ABH 0xa0a594
int g_unkA0A594;

/* Frames since the mission started. */
// GLOBAL: ABH 0x71638bc
int g_missionTime;

/* Player colour used by the 'i'/'j' markup codes. */
// GLOBAL: ABH 0x7163818
unsigned int g_unk7163818;

/* Pulse scale, 1.0 and up. */
// GLOBAL: ABH 0x716381c
float g_unk716381C;

// GLOBAL: ABH 0x7162424
unsigned int g_unk7162424;

/* Frame of the zio recording being played or recorded. */
// GLOBAL: ABH 0x716242c
unsigned int g_zioFrame;

// GLOBAL: ABH 0x7162430
unsigned int g_gameFlags;

/* One per player; PLAYER.control points here (set up at 0x423DD0). */
// GLOBAL: ABH 0x716243c
INPUT_STATE g_input[4];

/* Which of the two attract movies is playing (Unk42CD70, Unk42CE20). */
// GLOBAL: ABH 0x71633b8
int g_unk71633B8;

/* Set when a movie frame advanced (AviAdvance). */
// GLOBAL: ABH 0x71633bc
int g_unk71633BC;

/* "VERSION 1.0.2", written at 0x423DD0. */
// GLOBAL: ABH 0x71633c0
char g_version[32];

/* Debug switches; bit 0x4000000 forces a fixed fog. */
// GLOBAL: ABH 0x71633e0
unsigned int g_debugFlags;

/* Nonzero: record input to levelN.zio, else play it back. */
// GLOBAL: ABH 0x71633e4
int g_unk71633E4;
/* Nonzero while the debug (free) camera drives the view (camera.c). */
// GLOBAL: ABH 0x71633e8
int g_freeCam;


// GLOBAL: ABH 0x71633ec
int g_unk71633EC;

/* Written only by the unused Unk495350 (zio.c). */
// GLOBAL: ABH 0x71633f4
int g_unk71633F4[2];

/* Written by the unused Unk495260 (zio.c) and at 0x424043. */
// GLOBAL: ABH 0x7163420
float g_unk7163420[3];

/* Page up/down in the debug keyboard. */
// GLOBAL: ABH 0x7163450
int g_unk7163450;

/* Actor picked in the debug view. */
// GLOBAL: ABH 0x716345c
ACTOR *g_unk716345C;

/* Light being edited in the light editor (light.c). */
// GLOBAL: ABH 0x7163460
LIGHT *g_lightSel;

// GLOBAL: ABH 0x716346c
int g_unk716346C;

/* Centre-screen message and the frames left to show it. */
// GLOBAL: ABH 0x7163470
char g_unk7163470[256];

// GLOBAL: ABH 0x7163570
int g_unk7163570;

// GLOBAL: ABH 0x7163574
int g_unk7163574;
/* Frame the camera last seeked to (CamSeek). */
// GLOBAL: ABH 0x7163578
float g_seekFrame;

/* Space bar; consumed by Display. */
// GLOBAL: ABH 0x716357c
int g_unk716357C;


/* Nonzero while the game is paused; AI timers stop. */
// GLOBAL: ABH 0x7163580
int g_paused;

/* Frame step while paused: 1 runs one frame, 2 pauses again. */
// GLOBAL: ABH 0x7163584
int g_unk7163584;

/* Active lights (light.c): 128 records each, allocated by LightInit. */
// GLOBAL: ABH 0x7163588
int g_lightCount;

// GLOBAL: ABH 0x716358c
LIGHT *g_lightList;

/* Visible lights that are not LIGHT_STATIC (LightSort). */
// GLOBAL: ABH 0x7163590
int g_dynLightCount;

// GLOBAL: ABH 0x7163594
LIGHT *g_dynLights;

/* Visible lights (LightSelect). */
// GLOBAL: ABH 0x7163598
int g_visLightCount;

// GLOBAL: ABH 0x716359c
LIGHT *g_visLights;

/* Scene lights (three slots); owner unknown. */
// GLOBAL: ABH 0x71635a0
LIGHT *g_lights[3];

// GLOBAL: ABH 0x71635bc
float g_viewMatrix[16];
/* Inverse of g_viewMatrix (camera to world). */
// GLOBAL: ABH 0x71635fc
float g_viewMatrixInv[16];


/* World-to-view matrix used for culling. */
// GLOBAL: ABH 0x716363c
float g_unk716363C[16];
/* Inverse of g_unk716363C; CamScreenToWorld uses it. */
// GLOBAL: ABH 0x716367c
float g_unk716367C[16];


// GLOBAL: ABH 0x71636fc
float g_unk71636FC[16];
/* Projection: focal lengths in pixels and the screen centre. */
// GLOBAL: ABH 0x716373c
float g_focalX;

// GLOBAL: ABH 0x7163740
float g_focalY;

// GLOBAL: ABH 0x7163744
float g_screenCX;

// GLOBAL: ABH 0x7163748
float g_screenCY;

/* Vertical field of view (CamSetFov). */
// GLOBAL: ABH 0x7163754
float g_fov;


// GLOBAL: ABH 0x7163758
float g_frustLeft;

// GLOBAL: ABH 0x716375c
float g_frustRight;

// GLOBAL: ABH 0x7163760
float g_frustBottom;

// GLOBAL: ABH 0x7163764
float g_frustTop;

// GLOBAL: ABH 0x7163768
float g_frustNear;

// GLOBAL: ABH 0x716376c
float g_frustFar;
// GLOBAL: ABH 0x7163770
float g_tanHalfFov;

/* Copy of g_unk716367C taken while the free camera is active. */
// GLOBAL: ABH 0x7163774
float g_unk7163774[16];

// GLOBAL: ABH 0x71637b4
float g_unk71637B4;

// GLOBAL: ABH 0x71637b8
float g_unk71637B8;


/* Debug view switches; bit 0x20 outlines the picked actor. */
// GLOBAL: ABH 0x71637d0
int g_unk71637D0;

/* Bit 3 toggles for blinking text. */
// GLOBAL: ABH 0x71637d4
unsigned int g_blinkFlags;

/* Second texture of the scene in a vision mode (effects.c), 0 normally. */
// GLOBAL: ABH 0x71637bc
int g_visionTex;

// GLOBAL: ABH 0x71637c0
int g_visionPrev;

// GLOBAL: ABH 0x71637c4
int g_vision;

// GLOBAL: ABH 0x71637c8
int g_visionFlicker;

/* Bit per player, cleared when the player joins. */
// GLOBAL: ABH 0x7163814
int g_unk7163814;

// GLOBAL: ABH 0x71638ac
unsigned int g_playerMask;

/* Set when a boss dies. */
// GLOBAL: ABH 0x71638b0
int g_bossDead;

// GLOBAL: ABH 0x71638b4
int g_gameMode;

/* Bit per completed level (1, 2, 4, 8; 0x10 final). */
// GLOBAL: ABH 0x71638b8
unsigned int g_levelsDone;
/* g_missionTime when the boss camera started. */
// GLOBAL: ABH 0x71638c0
int g_bossCamTime;

/* Head of the live actor list and its count (gameobj.c). */
// GLOBAL: ABH 0x71638cc
ACTOR *g_actorList;

// GLOBAL: ABH 0x71638d0
int g_actorCount;

// GLOBAL: ABH 0x71638dc
ACTOR *g_unk71638DC;

// GLOBAL: ABH 0x71638e0
int g_unk71638E0;


// GLOBAL: ABH 0x71638d4
int g_memPool;

// GLOBAL: ABH 0x7163904
int g_unk7163904;

// GLOBAL: ABH 0x7163908
int g_numPlayers;

/* 1 for a one-player game; scales boss toughness. */
// GLOBAL: ABH 0x716390c
int g_activePlayers;

/* Size unknown. */
// GLOBAL: ABH 0x7163910
int g_playerPresent[2];

/* Set when a level starts (SkinLevelStart). */
// GLOBAL: ABH 0x7163920
int g_unk7163920;

// GLOBAL: ABH 0x7163924
MODEL_REC *g_modelTable;

// GLOBAL: ABH 0x7163928
int g_modelCount;

// GLOBAL: ABH 0x716392c
SKIN *g_skinTab;

// GLOBAL: ABH 0x7163930
int g_skinCount;

// GLOBAL: ABH 0x7163934
int g_unk7163934;

/* Set when every startup sound is loaded. */
// GLOBAL: ABH 0x716393c
int g_unk716393C;

/* Startup sound load progress, 0..1. */
// GLOBAL: ABH 0x7163940
float g_unk7163940;

/* Cheat-code entry (debug.c). */
// GLOBAL: ABH 0x7163944
CHEATS g_cheats;

/* Cycles 0..2 to vary the pickup sound. */
// GLOBAL: ABH 0x7163a10
int g_pickupSound;

// GLOBAL: ABH 0x7163a14
int g_selectShown;

// GLOBAL: ABH 0x7163a18
int g_selectChosen;

// GLOBAL: ABH 0x7163a1c
int g_selectIndex;

/* Set when the settings were restored to defaults. */
// GLOBAL: ABH 0x7162434
int g_settingsReset;

/* Set when the high scores were restored to defaults. */
// GLOBAL: ABH 0x7162438
int g_unk7162438;

/* Frames not yet counted as a second (settings.c). */
// GLOBAL: ABH 0x7163a20
unsigned int g_auditFrames;

// GLOBAL: ABH 0x7163a24
unsigned int g_upSeconds;

/* g_upSeconds at the last timed save. */
// GLOBAL: ABH 0x7163a28
unsigned int g_lastSave;

/* Volume serial of drive C:, stored in ABH.ADJ. */
// GLOBAL: ABH 0x7163a30
unsigned int g_diskSerial;

// GLOBAL: ABH 0x7163a34
int g_unk7163A34;

// GLOBAL: ABH 0x7163a38
int g_unk7163A38;

// GLOBAL: ABH 0x7163a3c
int g_unk7163A3C;

// GLOBAL: ABH 0x7163a40
int g_unk7163A40;

/* High score tables, the image of hstd.dat (hiscore.c). */
// GLOBAL: ABH 0x7163a44
HSTD g_hstd;

/* Operator menu message (menu.c) and the frames left to show it. */
// GLOBAL: ABH 0x7163e44
char g_menuMsg[256];

// GLOBAL: ABH 0x7163f44
int g_menuMsgTime;

// GLOBAL: ABH 0x7163f48
int g_optLog;

// GLOBAL: ABH 0x7163f4c
int g_optFullscreen;

// GLOBAL: ABH 0x7163f50
int g_optMessages;

// GLOBAL: ABH 0x7163f54
int g_optNoAvi;

// GLOBAL: ABH 0x7163f58
int g_optNoOverload;

// GLOBAL: ABH 0x7163f5c
unsigned int g_unk7163F5C;

// GLOBAL: ABH 0x7163f60
float g_clearAlpha;

// GLOBAL: ABH 0x7163f64
float g_clearRed;

// GLOBAL: ABH 0x7163f68
float g_clearGreen;

// GLOBAL: ABH 0x7163f6c
float g_clearBlue;

// GLOBAL: ABH 0x7163f70
float g_fogStart;

// GLOBAL: ABH 0x7163f74
float g_fogEnd;

// GLOBAL: ABH 0x7163f78
float g_fogScale;

// GLOBAL: ABH 0x7163f7c
int g_unk7163F7C;

/* Size unknown; the game sets up two. */
// GLOBAL: ABH 0x7164840
PLAYER g_players[2];

// FUNCTION: ABH 0x423c30
void ParseCommandLine(char *cmdline)
{
    g_optFullscreen = 1;
    g_optLog = 0;
    g_optMessages = 0;
    g_optNoAvi = 0;
    g_optNoOverload = 0;
    if (strstr(cmdline, "-noavi"))
        g_optNoAvi = 1;
    if (strstr(cmdline, "-nooverload"))
        g_optNoOverload = 1;
    if (strstr(cmdline, "-log"))
        g_optLog = 1;
    if (strstr(cmdline, "-win")) {
        g_optFullscreen = 0;
        g_optMessages = 1;
    }
    if (strstr(cmdline, "-message"))
        g_optMessages = 1;
    if (strstr(cmdline, "-full"))
        g_optFullscreen = 1;
}

// FUNCTION: ABH 0x423da0
int LogEnabled(void)
{
    return g_optLog;
}
