/*
 * menu.c - the operator (service) menu: menu pages of adjustments, audits,
 * resets and system tests, the switch, gun, video, sound and keyboard
 * tests, gun calibration and the audit histograms.
 *
 * Original object: functions 0x481910..0x485EAB, .data 0x9FB4A0..0xA008AF
 * (21 MENU pages, switch-test, gun-calibration, colour-bar and key-name
 * tables), .bss 0x609188C..0x60919FD. The game-block variables it uses
 * (g_input, g_version, g_menuMsg) are in game.c. 0x485EF0 (a look-at
 * matrix) starts the camera object.
 *
 * Each menu item has a handler called with an operation: MENU_PREV and
 * MENU_NEXT move the cursor, MENU_SELECT activates the item, MENU_DRAW
 * draws it and MENU_BACK jumps to the page's last item ("BACK TO ...").
 * A page's setting items take their text from the SETTING when opened.
 */
#include <stdio.h>
#include <string.h>
#include "abh.h"

#define MENU_PREV   1
#define MENU_NEXT   2
#define MENU_SELECT 3
#define MENU_DRAW   4
#define MENU_BACK   5

/* Menu line, 0x40 bytes. */
typedef struct MENUITEM {
    char text[0x20];
    void (*fn)(int op, struct MENUITEM *item);  /* 0x20 */
    void *arg;                      /* 0x24: SETTING *, MENU * or a number */
    int editing;                    /* 0x28: a value is being changed */
    int highlight;                  /* 0x2C: under the cursor */
    int x, y;                       /* 0x30: set before each draw */
    int blink;                      /* 0x38: page frame counter */
    int index;                      /* 0x3C: line number */
} MENUITEM;

/* Menu page, 0x370 bytes. */
typedef struct MENU {
    char title[0x20];
    MENUITEM items[13];             /* 0x20 */
    int cur;                        /* 0x360: line under the cursor */
    int frames;                     /* 0x364: frames since opened */
    int count;                      /* 0x368: lines with text */
    int unk36C;
} MENU;

/* Switch input test line, 0x48 bytes. */
typedef struct SWITCHTEST {
    unsigned int mask;              /* bit in INPUT_STATE.held[0] */
    int player;                     /* 0x04 */
    char name[0x40];                /* 0x08 */
} SWITCHTEST;

/* Gun calibration step, 0x68 bytes: the player shoots at an arrow. */
typedef struct GUNCAL {
    char name[0x40];
    float *cal;                     /* 0x40: GUNAXIS edge to set */
    int *raw;                       /* 0x44: raw gun reading */
    int setting;                    /* 0x48: where the edge is saved */
    float x, y;                     /* 0x4C: arrow tip */
    float arrow[4];                 /* 0x54: the two other corners, relative */
    float value;                    /* 0x64: reading taken */
} GUNCAL;

void MenuText(int x, int y, unsigned int color, char *text, int font);
void MenuLast(void);
void MenuPrev(void);
void MenuNext(void);
void MenuOpen(MENU *m);
void MenuItem(int op, MENUITEM *item);
void MenuBack(int op, MENUITEM *item);
void MenuExit(int op, MENUITEM *item);
void MenuAdjust(int op, MENUITEM *item);
void MenuVolume(int op, MENUITEM *item);
void MenuGamma(int op, MENUITEM *item);
void MenuAudit(int op, MENUITEM *item);
void MenuSound(int op, MENUITEM *item);
void MenuReset(int op, MENUITEM *item);
int  MenuUpdate(int n);
void InfoLine(float *x, float *y, float *w);
void RegionDetect(void);
void SystemInfo(void);
void MenuHeader(void);
int  MenuDraw(int n);
void Unk483880(void);
int  SwitchTestUpdate(int n);
int  SwitchTestDraw(int n);
void MenuSwitchTest(int op, MENUITEM *item);
void GunTestInit(void);
int  GunCalUpdate(int n);
int  GunCalDraw(int n);
void GunTestDraw(float x, float y, int gun);
int  GunTestUpdate(int n);
void MenuGunTest(int op, MENUITEM *item);
int  VideoTestUpdate(int n);
void ColorBars(void);
void ColorRamp(unsigned int color);
void ScreenGrid(void);
int  VideoTestDraw(int n);
void MenuVideoTest(int op, MENUITEM *item);
void HistogramDraw(void);
int  HistogramUpdate(int n);
void MenuContinueHistogram(int op, MENUITEM *item);
void MenuTimeHistogram(int op, MENUITEM *item);
int  KeyTestDraw(int n);
int  KeyTestUpdate(int n);
void MenuKeyTest(int op, MENUITEM *item);

/* forward declarations: the menus link to each other */
extern MENU g_scoreAuditsMenu, g_level1AuditsMenu, g_level2AuditsMenu, g_level3AuditsMenu, g_level4AuditsMenu, g_levelAuditsMenu, g_gunAuditsMenu, g_miscAuditsMenu, g_gameAuditsMenu, g_gameAdjustmentsMenu, g_gunAdjustmentsMenu, g_jeffPeleMenu, g_lightingAdjustmentsMenu, g_videoScreenTestsMenu, g_soundTestsMenu, g_systemTestsMenu, g_coinageAuditsMenu, g_systemAuditsMenu, g_coinageAdjustmentsMenu, g_systemAdjustmentsMenu, g_resetMenu, g_mainMenu;

// GLOBAL: ABH 0x9fb4a0
MENU g_scoreAuditsMenu = {
    "SCORE AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_AVERAGE_SCORE] },
        { "", MenuAudit, &g_settings[SET_HIGH_SCORE] },
        { "BACK TO GAME AUDIT MENU", MenuBack, &g_gameAuditsMenu },
    }
};

// GLOBAL: ABH 0x9fb810
MENU g_level1AuditsMenu = {
    "LEVEL 1 AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_LEVEL_1_START] },
        { "", MenuAudit, &g_settings[SET_LEVEL_1_FINISH] },
        { "", MenuAudit, &g_settings[SET_LEVEL_1_TIME] },
        { "", MenuAudit, &g_settings[SET_LEVEL_1_BOSS_START] },
        { "", MenuAudit, &g_settings[SET_LEVEL_1_BOSS_FINISH] },
        { "", MenuAudit, &g_settings[SET_LEVEL_1_BOSS_TIME] },
        { "BACK TO LEVEL AUDIT MENU", MenuBack, &g_levelAuditsMenu },
    }
};

// GLOBAL: ABH 0x9fbb80
MENU g_level2AuditsMenu = {
    "LEVEL 2 AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_LEVEL_2_START] },
        { "", MenuAudit, &g_settings[SET_LEVEL_2_FINISH] },
        { "", MenuAudit, &g_settings[SET_LEVEL_2_TIME] },
        { "", MenuAudit, &g_settings[SET_LEVEL_2_BOSS_START] },
        { "", MenuAudit, &g_settings[SET_LEVEL_2_BOSS_FINISH] },
        { "", MenuAudit, &g_settings[SET_LEVEL_2_BOSS_TIME] },
        { "BACK TO LEVEL AUDIT MENU", MenuBack, &g_levelAuditsMenu },
    }
};

// GLOBAL: ABH 0x9fbef0
MENU g_level3AuditsMenu = {
    "LEVEL 3 AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_LEVEL_3_START] },
        { "", MenuAudit, &g_settings[SET_LEVEL_3_FINISH] },
        { "", MenuAudit, &g_settings[SET_LEVEL_3_TIME] },
        { "", MenuAudit, &g_settings[SET_LEVEL_3_BOSS_START] },
        { "", MenuAudit, &g_settings[SET_LEVEL_3_BOSS_FINISH] },
        { "", MenuAudit, &g_settings[SET_LEVEL_3_BOSS_TIME] },
        { "BACK TO LEVEL AUDIT MENU", MenuBack, &g_levelAuditsMenu },
    }
};

// GLOBAL: ABH 0x9fc260
MENU g_level4AuditsMenu = {
    "LEVEL 4 AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_LEVEL_4_START] },
        { "", MenuAudit, &g_settings[SET_LEVEL_4_FINISH] },
        { "", MenuAudit, &g_settings[SET_LEVEL_4_TIME] },
        { "", MenuAudit, &g_settings[SET_LEVEL_4_BOSS_START] },
        { "", MenuAudit, &g_settings[SET_LEVEL_4_BOSS_FINISH] },
        { "", MenuAudit, &g_settings[SET_LEVEL_4_BOSS_TIME] },
        { "BACK TO LEVEL AUDIT MENU", MenuBack, &g_levelAuditsMenu },
    }
};

// GLOBAL: ABH 0x9fc5d0
MENU g_levelAuditsMenu = {
    "LEVEL AUDITS",
    {
        { "LEVEL 1 AUDITS", MenuItem, &g_level1AuditsMenu },
        { "LEVEL 2 AUDITS", MenuItem, &g_level2AuditsMenu },
        { "LEVEL 3 AUDITS", MenuItem, &g_level3AuditsMenu },
        { "LEVEL 4 AUDITS", MenuItem, &g_level4AuditsMenu },
        { "BACK TO GAME AUDIT MENU", MenuItem, &g_gameAuditsMenu },
    }
};

// GLOBAL: ABH 0x9fc940
MENU g_gunAuditsMenu = {
    "GUN AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_SHOTS] },
        { "", MenuAudit, &g_settings[SET_HITS] },
        { "", MenuAudit, &g_settings[SET_ROCKETS_SHOT] },
        { "", MenuAudit, &g_settings[SET_GRENADES_SHOT] },
        { "", MenuAudit, &g_settings[SET_FLAME_SHOT] },
        { "", MenuAudit, &g_settings[SET_AMMO_COLLECTED] },
        { "", MenuAudit, &g_settings[SET_GRENADES_COLLECTED] },
        { "", MenuAudit, &g_settings[SET_ROCKETS_COLLECTED] },
        { "", MenuAudit, &g_settings[SET_FLAME_COLLECTED] },
        { "", MenuAudit, &g_settings[SET_TIME_W_M41A] },
        { "", MenuAudit, &g_settings[SET_TIME_W_9MM] },
        { "BACK TO GAME AUDIT MENU", MenuBack, &g_gameAuditsMenu },
    }
};

// GLOBAL: ABH 0x9fccb0
MENU g_miscAuditsMenu = {
    "MISC AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_INITIAL_START_AVG_TIME] },
        { "", MenuAudit, &g_settings[SET_CONTINUE_START_AVG_TIME] },
        { "", MenuAudit, &g_settings[SET_CONTINUE_PERCENTAGE] },
        { "", MenuAudit, &g_settings[SET_MARINE_WARNING] },
        { "", MenuAudit, &g_settings[SET_GRENADE_WARNING] },
        { "", MenuAudit, &g_settings[SET_FLAME_WARNING] },
        { "", MenuAudit, &g_settings[SET_HEALTH_COLLECTED] },
        { "BACK TO GAME AUDIT MENU", MenuBack, &g_gameAuditsMenu },
    }
};

// GLOBAL: ABH 0x9fd020
MENU g_gameAuditsMenu = {
    "GAME AUDITS",
    {
        { "SCORE AUDITS", MenuItem, &g_scoreAuditsMenu },
        { "CONTINUE HISTOGRAM", MenuContinueHistogram, (void *)0 },
        { "TIME HISTOGRAM", MenuTimeHistogram, (void *)0 },
        { "LEVEL AUDITS", MenuItem, &g_levelAuditsMenu },
        { "GUN AUDITS", MenuItem, &g_gunAuditsMenu },
        { "MISC AUDITS", MenuItem, &g_miscAuditsMenu },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9fd390
MENU g_gameAdjustmentsMenu = {
    "GAME ADJUSTMENTS",
    {
        { "", MenuAdjust, &g_settings[SET_MINIMUM_GAME_TIME] },
        { "", MenuAdjust, &g_settings[SET_MINIMUM_BOSS_FIGHT_TIME] },
        { "", MenuAdjust, &g_settings[SET_MINIMUM_RECOVERY_TIME] },
        { "", MenuAdjust, &g_settings[SET_SELECT_SCREEN] },
        { "", MenuAdjust, &g_settings[SET_GAME_VERSION] },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9fd700
MENU g_gunAdjustmentsMenu = {
    "GUN ADJUSTMENTS",
    {
        { "", MenuAdjust, &g_settings[SET_CONTROLLER_TYPE] },
        { "", MenuAdjust, &g_settings[SET_GUN_BOARD_REVISION] },
        { "", MenuAdjust, &g_settings[SET_GUN_OUTPUT_CONTROL] },
        { "", MenuAdjust, &g_settings[SET_GUN_INPUT_CONTROL] },
        { "", MenuAdjust, &g_settings[SET_GUN_KICKER] },
        { "", MenuAdjust, &g_settings[SET_P1_GUN_POWER] },
        { "", MenuAdjust, &g_settings[SET_P2_GUN_POWER] },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9fda70
MENU g_jeffPeleMenu = {
    "JEFF & PELE",
    {
        { "", MenuAdjust, &g_settings[SET_LETHALNESS] },
        { "", MenuAdjust, &g_settings[SET_1P_LAGTIME] },
        { "", MenuAdjust, &g_settings[SET_BOSS1_AGGRESSIVENESS] },
        { "", MenuAdjust, &g_settings[SET_BOSS1_HEARTINESS] },
        { "", MenuAdjust, &g_settings[SET_BOSS1_LETHALNESS] },
        { "", MenuAdjust, &g_settings[SET_BOSS2_AGGRESSIVENESS] },
        { "", MenuAdjust, &g_settings[SET_BOSS2_HEARTINESS] },
        { "", MenuAdjust, &g_settings[SET_BOSS2_LETHALNESS] },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9fdde0
MENU g_lightingAdjustmentsMenu = {
    "LIGHTING ADJUSTMENTS",
    {
        { "", MenuAdjust, &g_settings[SET_L1_VERTEX_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L1_DYNAMIC_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L1_CAMERA_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L2_VERTEX_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L2_DYNAMIC_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L2_CAMERA_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L3_VERTEX_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L3_DYNAMIC_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L3_CAMERA_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L4_VERTEX_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L4_DYNAMIC_LIGHT] },
        { "", MenuAdjust, &g_settings[SET_L4_CAMERA_LIGHT] },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9fe150
MENU g_videoScreenTestsMenu = {
    "VIDEO SCREEN TESTS",
    {
        { "COLOR BARS", MenuVideoTest, (void *)0 },
        { "SCREEN SIZE ADJUSTMENT", MenuVideoTest, (void *)1 },
        { "WHITE SCREEN", MenuVideoTest, (void *)2 },
        { "RED SCREEN", MenuVideoTest, (void *)3 },
        { "GREEN SCREEN", MenuVideoTest, (void *)4 },
        { "BLUE SCREEN", MenuVideoTest, (void *)5 },
        { "BACK TO SYSTEM TESTS MENU", MenuItem, &g_systemTestsMenu },
    }
};

// GLOBAL: ABH 0x9fe4c0
MENU g_soundTestsMenu = {
    "SOUND TESTS",
    {
        { "MUSIC TEST", MenuSound, (void *)0 },
        { "SPEAKER TEST", MenuSound, (void *)1 },
        { "100 Hz", MenuSound, (void *)2 },
        { "1000 Hz", MenuSound, (void *)3 },
        { "10000 Hz", MenuSound, (void *)4 },
        { "BACK TO SYSTEM TESTS MENU", MenuItem, &g_systemTestsMenu },
    }
};

// GLOBAL: ABH 0x9fe830
MENU g_systemTestsMenu = {
    "SYSTEM TESTS MENU",
    {
        { "GUN TEST & CALIBRATE", MenuGunTest, &g_mainMenu },
        { "SWITCH INPUT TEST", MenuSwitchTest, &g_mainMenu },
        { "VIDEO SCREEN TESTS", MenuItem, &g_videoScreenTestsMenu },
        { "SOUND TEST", MenuItem, &g_soundTestsMenu },
        { "DANIEL TEST", MenuKeyTest, &g_mainMenu },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9feba0
MENU g_coinageAuditsMenu = {
    "COINAGE AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_COIN_1] },
        { "", MenuAudit, &g_settings[SET_COIN_2] },
        { "", MenuAudit, &g_settings[SET_COIN_3] },
        { "", MenuAudit, &g_settings[SET_COIN_4] },
        { "", MenuAudit, &g_settings[SET_PAID_CREDITS] },
        { "", MenuAudit, &g_settings[SET_UNSPENT_CREDITS] },
        { "", MenuAudit, &g_settings[SET_LIFETIME_COIN_COUNT] },
        { "BACK TO MAIN MENU", MenuBack, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9fef10
MENU g_systemAuditsMenu = {
    "SYSTEM AUDITS",
    {
        { "", MenuAudit, &g_settings[SET_UP_TIME] },
        { "", MenuAudit, &g_settings[SET_PLAY_TIME] },
        { "", MenuAudit, &g_settings[SET_1P_TIME] },
        { "", MenuAudit, &g_settings[SET_2P_TIME] },
        { "", MenuAudit, &g_settings[SET_PLAYER_1_STARTS] },
        { "", MenuAudit, &g_settings[SET_PLAYER_1_FINISHES] },
        { "", MenuAudit, &g_settings[SET_PLAYER_2_STARTS] },
        { "", MenuAudit, &g_settings[SET_PLAYER_2_FINISHES] },
        { "BACK TO MAIN MENU", MenuBack, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9ff280
MENU g_coinageAdjustmentsMenu = {
    "COINAGE ADJUSTMENTS",
    {
        { "", MenuAdjust, &g_settings[SET_COIN_SLOT_1_UNITS] },
        { "", MenuAdjust, &g_settings[SET_COIN_SLOT_2_UNITS] },
        { "", MenuAdjust, &g_settings[SET_COIN_SLOT_3_UNITS] },
        { "", MenuAdjust, &g_settings[SET_COIN_SLOT_4_UNITS] },
        { "", MenuAdjust, &g_settings[SET_CREDITS_TO_START] },
        { "", MenuAdjust, &g_settings[SET_CREDITS_TO_CONTINUE] },
        { "", MenuAdjust, &g_settings[SET_MAXIMUM_CREDITS] },
        { "", MenuAdjust, &g_settings[SET_FREE_PLAY] },
        { "", MenuAdjust, &g_settings[SET_INSERT_COIN_MESSAGE] },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9ff5f0
MENU g_systemAdjustmentsMenu = {
    "SYSTEM ADJUSTMENTS",
    {
        { "", MenuVolume, &g_settings[SET_MASTER_VOLUME] },
        { "", MenuVolume, &g_settings[SET_ATTRACT_VOLUME] },
        { "", MenuAdjust, &g_settings[SET_PLAY_ATTRACT_SOUNDS] },
        { "", MenuGamma, &g_settings[SET_GAMMA] },
        { "", MenuAdjust, &g_settings[SET_WATCHDOG] },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9ff960
MENU g_resetMenu = {
    "RESET MENU",
    {
        { "RESET HIGH SCORES", MenuReset, (void *)0x10 },
        { "RESET CREDITS", MenuReset, (void *)1 },
        { "RESET AUDITS", MenuReset, (void *)4 },
        { "RESET ADJUSTMENTS", MenuReset, (void *)8 },
        { "FACTORY RESET", MenuReset, (void *)0x1F },
        { "BACK TO MAIN MENU", MenuItem, &g_mainMenu },
    }
};

// GLOBAL: ABH 0x9ffcd0
MENU g_mainMenu = {
    "MAIN MENU",
    {
        { "SYSTEM TESTS MENU", MenuItem, &g_systemTestsMenu },
        { "COIN AUDITS", MenuItem, &g_coinageAuditsMenu },
        { "SYSTEM AUDITS", MenuItem, &g_systemAuditsMenu },
        { "GAME AUDITS", MenuItem, &g_gameAuditsMenu },
        { "COINAGE ADJUSTMENTS", MenuItem, &g_coinageAdjustmentsMenu },
        { "SYSTEM ADJUSTMENTS", MenuItem, &g_systemAdjustmentsMenu },
        { "GAME ADJUSTMENTS", MenuItem, &g_gameAdjustmentsMenu },
        { "GUN ADJUSTMENTS", MenuItem, &g_gunAdjustmentsMenu },
        { "JEFF & PELE", MenuItem, &g_jeffPeleMenu },
        { "LIGHTING ADJUSTMENTS", MenuItem, &g_lightingAdjustmentsMenu },
        { "RESET MENU", MenuItem, &g_resetMenu },
        { "EXIT TO GAME", MenuExit, (void *)0 },
    }
};

// GLOBAL: ABH 0xa00040
SWITCHTEST g_switchTests[16] = {
    { 0x1000000, 0, "COIN 1" },
    { 0x2000000, 0, "COIN 2" },
    { 0x4000000, 0, "COIN 3" },
    { 0x8000000, 0, "COIN 4" },
    { 0x10000, 0, "START 1" },
    { 0x20000, 0, "START 2" },
    { 0x400000, 0, "VOLUME UP" },
    { 0x800000, 0, "VOLUME DOWN" },
    { 0x100000, 0, "TEST" },
    { 0x200000, 0, "SELECT" },
    { 0x10, 0, "TRIGGER 1" },
    { 0x10, 1, "TRIGGER 2" },
    { 0x20, 0, "SPECIAL 1" },
    { 0x20, 1, "SPECIAL 2" },
    { 0x40, 0, "FLAME 1" },
    { 0x40, 1, "FLAME 2" },
};

#define SWITCH_COUNT (sizeof(g_switchTests) / sizeof(g_switchTests[0]))

// GLOBAL: ABH 0xa004c0
GUNCAL g_gunCal[2][4] = {
    {
        { "PLAYER 1 GUN LEFT", &g_input[0].cal[0].lo, &g_input[0].joyRawX,
          SET_EEPROM_GUNCALIB0X, 0, 300.0f, { 20.0f, -10.0f, 20.0f, 10.0f } },
        { "PLAYER 1 GUN RIGHT", &g_input[0].cal[0].hi, &g_input[0].joyRawX,
          SET_EEPROM_GUNCALIB0X2, 800.0f, 300.0f, { -20.0f, 10.0f, -20.0f, -10.0f } },
        { "PLAYER 1 GUN UP", &g_input[0].cal[1].lo, &g_input[0].joyRawY,
          SET_EEPROM_GUNCALIB0Y, 400.0f, 0, { -10.0f, 20.0f, 10.0f, 20.0f } },
        { "PLAYER 1 GUN DOWN", &g_input[0].cal[1].hi, &g_input[0].joyRawY,
          SET_EEPROM_GUNCALIB0Y2, 400.0f, 600.0f, { -10.0f, -20.0f, 10.0f, -20.0f } },
    },
    {
        { "PLAYER 2 GUN LEFT", &g_input[1].cal[0].lo, &g_input[1].joyRawX,
          SET_EEPROM_GUNCALIB1X, 0, 300.0f, { 20.0f, -10.0f, 20.0f, 10.0f } },
        { "PLAYER 2 GUN RIGHT", &g_input[1].cal[0].hi, &g_input[1].joyRawX,
          SET_EEPROM_GUNCALIB1X2, 800.0f, 300.0f, { -20.0f, 10.0f, -20.0f, -10.0f } },
        { "PLAYER 2 GUN UP", &g_input[1].cal[1].lo, &g_input[1].joyRawY,
          SET_EEPROM_GUNCALIB1Y, 400.0f, 0, { -10.0f, 20.0f, 10.0f, 20.0f } },
        { "PLAYER 2 GUN DOWN", &g_input[1].cal[1].hi, &g_input[1].joyRawY,
          SET_EEPROM_GUNCALIB1Y2, 400.0f, 600.0f, { -10.0f, -20.0f, 10.0f, -20.0f } },
    },
};

/* Colour bars: the top, middle and bottom rows. */
// GLOBAL: ABH 0xa00800
unsigned int g_barsTop[7] = {
    0xC0C0C0, 0x00C0C0, 0xC0C000, 0x00C000, 0xC000C0, 0x0000C0, 0xC00000
};

// GLOBAL: ABH 0xa0081c
unsigned int g_barsMiddle[7] = {
    0xC00000, 0x131313, 0xC000C0, 0x131313, 0xC0C000, 0x131313, 0xC0C0C0
};

/* Entry 4 is drawn as three near-black steps instead. */
// GLOBAL: ABH 0xa00838
unsigned int g_barsBottom[6] = {
    0x421D00, 0xFFFFFF, 0x5C002C, 0x131313, 0x131313, 0x131313
};

/* Bits of KeyboardScan(). */
// GLOBAL: ABH 0xa00850
char *g_keyNames[24] = {
    "LSHIFT", "RSHIFT", "LCONTROL", "RCONTROL", "LMENU", "RMENU", "LWIN", "RWIN",
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0",
    "ENTER", "SPACE", "LEFT", "UP", "RIGHT", "DOWN",
};

/* Settings shown by the histogram, and its title. */
// GLOBAL: ABH 0x609188c
int g_histFirst;

// GLOBAL: ABH 0x60918e0
char g_histTitle[256];

// GLOBAL: ABH 0x60919e0
int g_calibrating;

// GLOBAL: ABH 0x60919e4
int g_videoTest;

// GLOBAL: ABH 0x60919e8
int g_calStep;

/* Score digits shown on the guns during the gun test, per gun. */
// GLOBAL: ABH 0x60919ec
unsigned char g_ledTens[2];

// GLOBAL: ABH 0x60919f0
int g_histLast;

// GLOBAL: ABH 0x60919f4
int g_calGun;

// GLOBAL: ABH 0x60919f8
MENU *g_menu;

// GLOBAL: ABH 0x60919fc
unsigned char g_ledOnes[2];

// FUNCTION: ABH 0x481910
void MenuText(int x, int y, unsigned int color, char *text, int font)
{
    TextColor(color | 0xFF000000);
    TextDraw(font | 3, text, (float)x, (float)y);
    TextColor(0xFFFFFFFF);
}

// FUNCTION: ABH 0x481990
void MenuLast(void)
{
    MENU *m;

    m = g_menu;
    m->cur = m->count - 1;
}

// FUNCTION: ABH 0x4819e0
void MenuPrev(void)
{
    MENU *m;

    m = g_menu;
    m->cur--;
    if (m->cur < 0)
        m->cur = m->count - 1;
}

// FUNCTION: ABH 0x481a60
void MenuNext(void)
{
    MENU *m;

    m = g_menu;
    m->cur++;
    if (m->cur >= m->count)
        m->cur = 0;
}

// FUNCTION: ABH 0x481ae0
void MenuOpen(MENU *m)
{
    int i;
    MENUITEM *it;
    SETTING *s;

    SoundStopAll();
    g_menu = m;
    g_menu->frames = 0;
    g_menu->count = 0;
    for (i = 0; i < 13; i++) {
        it = &g_menu->items[i];
        it->index = i;
        if (it->fn == MenuAdjust || it->fn == MenuAudit || it->fn == MenuVolume
            || it->fn == MenuGamma) {
            s = it->arg;
            strcpy(it->text, s->name);
        }
        if (it->fn == MenuBack)
            g_menu->cur = i;
        if (it->text[0])
            g_menu->count++;
        else
            break;
    }
}

/* Plain line: opens the MENU in arg when selected. */
// FUNCTION: ABH 0x481c50
void MenuItem(int op, MENUITEM *item)
{
    unsigned int color;

    switch (op) {
    case MENU_PREV:
        MenuPrev();
        break;
    case MENU_NEXT:
        MenuNext();
        break;
    case MENU_BACK:
        MenuLast();
        break;
    case MENU_SELECT:
        MenuOpen(item->arg);
        break;
    case MENU_DRAW:
        color = 0xAAAAAA;
        if (item->highlight) {
            if (item->blink & 8)
                color = 0xFFFFFF;
            else
                color = 0xFF;
        }
        MenuText(item->x, item->y, color, item->text, 0);
        break;
    }
}

/* "BACK TO ..." line of a page whose other lines are audits. */
// FUNCTION: ABH 0x481d60
void MenuBack(int op, MENUITEM *item)
{
    unsigned int color;

    switch (op) {
    case MENU_BACK:
        MenuLast();
        break;
    case MENU_SELECT:
        MenuOpen(item->arg);
        break;
    case MENU_DRAW:
        color = 0xAAAAAA;
        if (item->highlight) {
            if (item->blink & 8)
                color = 0xFFFFFF;
            else
                color = 0xFF;
        }
        MenuText(item->x, item->y, color, item->text, 0);
        break;
    }
}

// FUNCTION: ABH 0x481e30
void MenuExit(int op, MENUITEM *item)
{
    switch (op) {
    case MENU_PREV:
    case MENU_NEXT:
    case MENU_DRAW:
        MenuItem(op, item);
        break;
    case MENU_SELECT:
        AudSave();
        GunInitRecoil();
        Unk496840(2);
        break;
    }
}

/* Adjustment: select to edit, then PREV/NEXT change the value. */
// FUNCTION: ABH 0x481ee0
void MenuAdjust(int op, MENUITEM *item)
{
    SETTING *s;
    unsigned int color;

    s = item->arg;
    if (!item->editing) {
        switch (op) {
        case MENU_PREV:
            MenuPrev();
            break;
        case MENU_NEXT:
            MenuNext();
            break;
        case MENU_BACK:
            MenuLast();
            break;
        case MENU_SELECT:
            item->editing = 1;
            break;
        case MENU_DRAW:
            MenuItem(op, item);
            MenuText(item->x + 400, item->y, 0xAAAAAA, s->format(s), 0);
            break;
        }
    } else {
        switch (op) {
        case MENU_PREV:
            s->value++;
            if (s->value > s->max)
                s->value = s->min;
            break;
        case MENU_NEXT:
            s->value--;
            if (s->value < s->min)
                s->value = s->max;
            break;
        case MENU_BACK:
            item->editing = 0;
            MenuLast();
            break;
        case MENU_SELECT:
            item->editing = 0;
            break;
        case MENU_DRAW:
            item->highlight = 0;
            MenuItem(op, item);
            if (item->blink & 8)
                color = 0xFFFFFF;
            else
                color = 0xFF;
            MenuText(item->x + 400, item->y, color, s->format(s), 0);
            TextDrawScaled(3, s->help, (float)(item->x + 400), (float)(item->y + 23), 0.4f);
            break;
        }
    }
}

/* Volume adjustment: applied and heard while editing. */
// FUNCTION: ABH 0x4821a0
void MenuVolume(int op, MENUITEM *item)
{
    SETTING *s;
    unsigned int color;
    float gain;

    s = item->arg;
    if (!item->editing) {
        switch (op) {
        case MENU_PREV:
            MenuPrev();
            break;
        case MENU_NEXT:
            MenuNext();
            break;
        case MENU_BACK:
            MenuLast();
            break;
        case MENU_SELECT:
            item->editing = 1;
            SoundStopAll();
            gain = s->value / 100.0f;
            SoundPlay3D(0x40, 0xB, 1, 1.0f, 1.0f, g_listenerPos);
            if (item->index == 0)
                SetListenerGain(gain);
            if (item->index == 1)
                SetMasterGain(gain);
            break;
        case MENU_DRAW:
            MenuItem(op, item);
            MenuText(item->x + 400, item->y, 0xAAAAAA, s->format(s), 0);
            break;
        }
    } else {
        switch (op) {
        case MENU_PREV:
            s->value++;
            if (s->value > s->max)
                s->value = s->min;
            gain = s->value / 100.0f;
            if (item->index == 0) {
                g_gameVolume = gain;
                SetListenerGain(gain);
            } else {
                SetMasterGain(gain);
            }
            break;
        case MENU_NEXT:
            s->value--;
            if (s->value < s->min)
                s->value = s->max;
            gain = s->value / 100.0f;
            if (item->index == 0) {
                g_gameVolume = gain;
                SetListenerGain(gain);
            } else {
                SetMasterGain(gain);
            }
            break;
        case MENU_BACK:
            item->editing = 0;
            SoundStopAll();
            MenuLast();
            break;
        case MENU_SELECT:
            item->editing = 0;
            SoundStopAll();
            break;
        case MENU_DRAW:
            item->highlight = 0;
            MenuItem(op, item);
            if (item->blink & 8)
                color = 0xFFFFFF;
            else
                color = 0xFF;
            MenuText(item->x + 400, item->y, color, s->format(s), 0);
            TextDrawScaled(3, s->help, (float)(item->x + 400), (float)(item->y + 23), 0.4f);
            break;
        }
    }
}

/* Gamma adjustment: the ramp is set and a test image shown while editing. */
// FUNCTION: ABH 0x482580
void MenuGamma(int op, MENUITEM *item)
{
    SETTING *s;
    unsigned int color;

    s = item->arg;
    if (!item->editing) {
        switch (op) {
        case MENU_PREV:
            MenuPrev();
            break;
        case MENU_NEXT:
            MenuNext();
            break;
        case MENU_BACK:
            MenuLast();
            break;
        case MENU_SELECT:
            item->editing = 1;
            break;
        case MENU_DRAW:
            MenuItem(op, item);
            MenuText(item->x + 400, item->y, 0xAAAAAA, s->format(s), 0);
            break;
        }
    } else {
        switch (op) {
        case MENU_PREV:
            s->value++;
            if (s->value > s->max)
                s->value = s->min;
            SetGamma(s->value);
            break;
        case MENU_NEXT:
            s->value--;
            if (s->value < s->min)
                s->value = s->max;
            SetGamma(s->value);
            break;
        case MENU_BACK:
            item->editing = 0;
            MenuLast();
            break;
        case MENU_SELECT:
            item->editing = 0;
            break;
        case MENU_DRAW:
            item->highlight = 0;
            MenuItem(op, item);
            if (item->blink & 8)
                color = 0xFFFFFF;
            else
                color = 0xFF;
            MenuText(item->x + 400, item->y, color, s->format(s), 0);
            TextDrawScaled(3, s->help, (float)(item->x + 400), (float)(item->y + 23), 0.4f);
            break;
        }
    }
}

/* Audit counter: read only, the help text goes at the bottom. */
// FUNCTION: ABH 0x482850
void MenuAudit(int op, MENUITEM *item)
{
    SETTING *s;
    unsigned int color;

    s = item->arg;
    switch (op) {
    case MENU_PREV:
        MenuPrev();
        break;
    case MENU_NEXT:
        MenuNext();
        break;
    case MENU_DRAW:
        if (item->index & 1)
            color = 0x888888;
        else
            color = 0xAAAAAA;
        MenuText(item->x, item->y, color, item->text, 0);
        MenuText(item->x + 400, item->y, color, s->format(s), 0);
        if (item->highlight)
            MenuText(10, 530, color, s->help, 0);
        break;
    }
}

/* Sound test: arg is the sound to play. */
// FUNCTION: ABH 0x482990
void MenuSound(int op, MENUITEM *item)
{
    int id;

    if (!item->editing) {
        switch (op) {
        case MENU_PREV:
            MenuPrev();
            break;
        case MENU_NEXT:
            MenuNext();
            break;
        case MENU_BACK:
            SoundStopAll();
            MenuLast();
            break;
        case MENU_SELECT:
            SoundStopAll();
            id = (int)item->arg;
            SoundPlay3D(id, 0xB, 1, 1.0f, 1.0f, g_listenerPos);
            break;
        case MENU_DRAW:
            MenuItem(op, item);
            break;
        }
    }
}

/* Reset: arg is the AudReset() mask. */
// FUNCTION: ABH 0x482ab0
void MenuReset(int op, MENUITEM *item)
{
    int mask;

    if (!item->editing) {
        switch (op) {
        case MENU_PREV:
            MenuPrev();
            break;
        case MENU_NEXT:
            MenuNext();
            break;
        case MENU_BACK:
            MenuLast();
            break;
        case MENU_SELECT:
            mask = (int)item->arg;
            AudReset(mask);
            sprintf(g_tmpStr, "%s COMPLETED", item->text);
            MenuMessage(g_tmpStr);
            break;
        case MENU_DRAW:
            MenuItem(op, item);
            break;
        }
    }
}

/* Frame function while the menu is up: SELECT selects, TEST goes to the
   last line, VOL UP/DN (repeating when held) move. */
// FUNCTION: ABH 0x482ba0
int MenuUpdate(int n)
{
    MENU *m;
    MENUITEM *it;

    if (g_menuMsgTime > 0) {
        MenuDraw(n);
        return 0;
    }
    m = g_menu;
    it = &m->items[m->cur];
    m->frames++;
    if (g_input[0].pressed[0] & 0x200000) {
        it->fn(MENU_SELECT, it);
    } else if (g_input[0].pressed[0] & 0x100000) {
        it->fn(MENU_BACK, it);
    } else if ((g_input[0].pressed[0] & 0x400000)
               || (g_input[0].holdFrames[22] > 36 && g_input[0].holdFrames[22] % 6 == 0)) {
        it->fn(MENU_PREV, it);
    } else if ((g_input[0].pressed[0] & 0x800000)
               || (g_input[0].holdFrames[23] > 36 && g_input[0].holdFrames[23] % 6 == 0)) {
        it->fn(MENU_NEXT, it);
    }
    MenuDraw(n);
    return 0;
}

/* One line of the system info box, growing its width. */
// FUNCTION: ABH 0x482d60
void InfoLine(float *x, float *y, float *w)
{
    float width;

    width = TextWidth(0, g_tmpStr);
    if (width > *w)
        *w = width;
    TextDraw(0, g_tmpStr, *x, *y);
    *y += 25.0f;
}

// FUNCTION: ABH 0x482e10
void RegionDetect(void)
{
    if (!strcmp(DongleRegionName(), "US"))
        g_unk7163F7C = 0;
    else if (!strcmp(DongleRegionName(), "JP"))
        g_unk7163F7C = 1;
}

// FUNCTION: ABH 0x482ea0
void SystemInfo(void)
{
    float x;
    float y;
    float w;
    float x0;
    float y0;

    x0 = 500.0f;
    y0 = 150.0f;
    x = x0;
    y = y0;
    w = 0;
    TextColor(0xFFFFFFFF);
    sprintf(g_tmpStr, "SYSTEM INFO");
    InfoLine(&x, &y, &w);
    TextColor(0xFF888888);
    sprintf(g_tmpStr, "GAME:%s", GetOemRev1());
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "%s", g_version);
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "REGION:%s", DongleRegionName());
    InfoLine(&x, &y, &w);
    /* __DATE__ and __TIME__ of the original build */
    sprintf(g_tmpStr, "Build date %s %s", "Dec 21 2006", "18:29:20");
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "OS:%s", GetOemRev2());
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "OS DATE:%s", GetOemRev4());
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "CHIPSET:%s", GetOemRev3());
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "GUN BOARD 1 VERSION:%04X", GunVersion(0));
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "GUN BOARD 2 VERSION:%04X", GunVersion(1));
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "GVRIO BOARD VERSION:%04X", IoVersion());
    InfoLine(&x, &y, &w);
    sprintf(g_tmpStr, "Hard Disk ID:%08X", g_diskSerial);
    InfoLine(&x, &y, &w);
    TextColor(0xFFFFFFFF);
    DrawBorder(x0 - 10.0f, y0 - 10.0f, x0 + 10.0f + w, y + 10.0f, 0xFFFF0000, 1.0f);
}

// FUNCTION: ABH 0x4831d0
void MenuHeader(void)
{
    sprintf(g_tmpStr, "ALIENS: EXTERMINATION");
    MenuText(100, 10, 0xAAAAAA, g_tmpStr, 0);
    sprintf(g_tmpStr, "%s", DongleRegionName());
    MenuText(400, 10, 0xAAAAAA, g_tmpStr, 0);
    sprintf(g_tmpStr, "%s", g_version);
    MenuText(700, 10, 0xAAAAAA, g_tmpStr, 0x200);
    if (g_menu == &g_mainMenu)
        SystemInfo();
}

// FUNCTION: ABH 0x4832e0
int MenuDraw(int n)
{
    MENU *m;
    MENUITEM *it;
    int i;
    int x;
    int y;
    int step;
    IMAGE *img;
    MENUITEM *line;

    m = g_menu;
    it = &m->items[m->cur];
    if (it->fn == MenuGamma && it->editing) {
        img = &g_sprites[0];
        DrawImage(0x381, -img->ox, -img->oy, img->u0, img->v0,
                  -img->ox + img->w, -img->oy + img->h, img->u1, img->v1);
    } else {
        DrawRect(0, 0, 800.0f, 600.0f, 0xFF000000);
    }
    MenuHeader();
    x = 60;
    y = 60;
    step = 34;
    if (g_menuMsgTime > 0) {
        MenuText(400, 120, 0xFF, g_menuMsg, 0x100);
        g_menuMsgTime--;
        return 0;
    }
    MenuText(x, y, 0xFFFFFF, m->title, 0);
    y += step * 3 / 2;
    for (i = 0; i < m->count; i++) {
        line = &m->items[i];
        if (i == m->cur)
            line->highlight = 1;
        else
            line->highlight = 0;
        line->x = x;
        line->y = y + i * step;
        line->blink = m->frames;
        line->fn(MENU_DRAW, line);
    }
    MenuText(400, 560, 0xAAAAAA, "USE VOL UP & VOL DN TO MOVE   SELECT TO SELECT", 0x100);
    return 0;
}

// FUNCTION: ABH 0x483590
void MenuStart(void)
{
    SetFrameFn(MenuUpdate);
    MenuOpen(&g_mainMenu);
}

/* Entering the operator menu: idles the players, works out the derived
   audits and loads the gamma test image. */
// FUNCTION: ABH 0x4835e0
void MenuEnter(void)
{
    int i;
    int games;
    int continues;
    int initial;
    int continued;

    for (i = 0; i < g_numPlayers; i++)
        PlayerSetIdle(&g_players[i]);
    Unk424920();
    SoundStopAll();
    g_menuMsgTime = 0;
    SettingSet(SET_TOTAL_GAMES, SettingSum(SET_PLAYER_1_FINISHES, SET_PLAYER_4_FINISHES));
    games = SettingGet(SET_TOTAL_GAMES) - SettingGet(SET_GAME_COMPLETED);
    continues = SettingSum(SET_CONTINUE_01, SET_CONTINUE_OVER_19);
    if (games)
        SettingSet(SET_CONTINUE_PERCENTAGE, continues * 100 / games);
    else
        SettingSet(SET_CONTINUE_PERCENTAGE, 0);
    SettingAverageAll(SettingGet(SET_TOTAL_GAMES));
    initial = SettingGet(SET_INITIAL_STARTS);
    continued = SettingSum(SET_CONTINUE_01, SET_CONTINUE_OVER_19);
    SettingAverage(SET_INITIAL_START_AVG_TIME, initial);
    SettingAverage(SET_CONTINUE_START_AVG_TIME, continued);
    SettingAverage(SET_LEVEL_1_TIME, SettingGet(SET_LEVEL_1_FINISH));
    SettingAverage(SET_LEVEL_2_TIME, SettingGet(SET_LEVEL_2_FINISH));
    SettingAverage(SET_LEVEL_3_TIME, SettingGet(SET_LEVEL_3_FINISH));
    SettingAverage(SET_LEVEL_4_TIME, SettingGet(SET_LEVEL_4_FINISH));
    SettingAverage(SET_LEVEL_1_BOSS_TIME, SettingGet(SET_LEVEL_1_BOSS_FINISH));
    SettingAverage(SET_LEVEL_2_BOSS_TIME, SettingGet(SET_LEVEL_2_BOSS_FINISH));
    SettingAverage(SET_LEVEL_3_BOSS_TIME, SettingGet(SET_LEVEL_3_BOSS_FINISH));
    SettingAverage(SET_LEVEL_4_BOSS_TIME, SettingGet(SET_LEVEL_4_BOSS_FINISH));
    g_mainMenu.cur = 0;
    ZgSetClearColor(0);
    ZgSetFogStart(0.99f);
    ZgSetFogEnd(1.0f);
    TexReload("gamma.tga", 0x381);
    MenuStart();
}

// FUNCTION: ABH 0x483880
void Unk483880(void)
{
}

/* Frame function of the switch test; VOL UP and VOL DN together leave. */
// FUNCTION: ABH 0x4838b0
int SwitchTestUpdate(int n)
{
    if ((g_input[0].held[0] & 0x400000) && (g_input[0].held[0] & 0x800000)) {
        MenuStart();
        MenuOpen(&g_systemTestsMenu);
    }
    SwitchTestDraw(n);
    return 0;
}

// FUNCTION: ABH 0x483930
int SwitchTestDraw(int n)
{
    unsigned int i;
    int x;
    int y;
    int step;
    unsigned int color;
    SWITCHTEST *t;

    MenuHeader();
    x = 60;
    y = 60;
    step = 34;
    for (i = 0; i < SWITCH_COUNT; i++) {
        t = &g_switchTests[i];
        if (g_input[t->player].held[0] & t->mask)
            color = 0xFF00;
        else
            color = 0xAAAAAA;
        MenuText(x, y, color, t->name, 0);
        if (i & 1) {
            y += step;
            x = 60;
        } else {
            x = 460;
        }
    }
    y += step;
    sprintf(g_tmpStr, "SWITCH REGISTER 1 0x%08X", g_input[0].held[0]);
    MenuText(400, y, 0xAAAAAA, g_tmpStr, 0x100);
    y += step;
    sprintf(g_tmpStr, "SWITCH REGISTER 2 0x%08X", g_input[1].held[0]);
    MenuText(400, y, 0xAAAAAA, g_tmpStr, 0x100);
    MenuText(400, 560, 0xAAAAAA, "PRESS VOL UP & VOL DN TO EXIT", 0x100);
    return 0;
}

// FUNCTION: ABH 0x483b10
void MenuSwitchTest(int op, MENUITEM *item)
{
    switch (op) {
    case MENU_PREV:
        MenuPrev();
        break;
    case MENU_NEXT:
        MenuNext();
        break;
    case MENU_BACK:
        MenuLast();
        break;
    case MENU_SELECT:
        SetFrameFn(SwitchTestUpdate);
        break;
    case MENU_DRAW:
        MenuItem(op, item);
        break;
    }
}

// FUNCTION: ABH 0x483bd0
void GunTestInit(void)
{
    g_calStep = 0;
    g_calibrating = 0;
    g_ledOnes[0] = 8;
    g_ledTens[0] = 8;
    g_ledOnes[1] = 8;
    g_ledTens[1] = 8;
}

/* A trigger pull on either gun takes the reading for the current step;
   after the fourth the edges are stored and saved. */
// FUNCTION: ABH 0x483c40
int GunCalUpdate(int n)
{
    GUNCAL *cal;
    GUNCAL *c;
    GUNAXIS *ax;
    int i;

    if (g_calGun == 0)
        cal = g_gunCal[0];
    else
        cal = g_gunCal[1];
    if ((g_input[0].pressed[0] & 0x10) || (g_input[1].pressed[0] & 0x10)) {
        c = &cal[g_calStep];
        c->value = *c->raw;
        g_calStep++;
        if (g_calStep >= 4) {
            for (i = 0; i < 4; i++) {
                *cal[i].cal = cal[i].value;
                SettingSet(cal[i].setting, *cal[i].cal);
            }
            ax = g_input[g_calGun].cal;
            GunAxesNormalize(ax);
            g_calStep = 0;
            g_calibrating = 0;
        }
    }
    return 0;
}

// FUNCTION: ABH 0x483dc0
int GunCalDraw(int n)
{
    int i;
    GUNCAL *cal;
    GUNCAL *c;
    unsigned int color;

    CamSetupFixed();
    if (g_calGun == 0)
        cal = g_gunCal[0];
    else
        cal = g_gunCal[1];
    TextDraw(TEXT_CENTER, "GUN CALIBRATION", 400.0f, 100.0f);
    for (i = 0; i < 4; i++) {
        c = &cal[i];
        if (i == g_calStep) {
            if (g_blinkFlags & 4)
                color = 0xFFFF0000;
            else
                color = 0xFFFFFF00;
            DrawTri(c->x, c->y, c->x + c->arrow[0], c->y + c->arrow[1],
                      c->x + c->arrow[2], c->y + c->arrow[3], color);
        }
        if (i > g_calStep)
            TextColor(0xFF888888);
        else if (i < g_calStep)
            TextColor(0xFF00FF00);
        else if (g_blinkFlags & 8)
            TextColor(0xFFFFFFFF);
        else
            TextColor(0xFF00FFFF);
        sprintf(g_tmpStr, "%s", c->name);
        TextDraw(0, g_tmpStr, 100.0f, (float)(i * 20 + 140));
        if (i < g_calStep)
            sprintf(g_tmpStr, "%.02f", c->value);
        else if (i == g_calStep)
            sprintf(g_tmpStr, "%d", *c->raw);
        if (i <= g_calStep)
            TextDraw(0, g_tmpStr, 380.0f, (float)(i * 20 + 140));
    }
    TextColor(0xFFFFFFFF);
    return 0;
}

/* Cross-hair of one gun and its buttons/readings in a corner. */
// FUNCTION: ABH 0x484080
void GunTestDraw(float x, float y, int gun)
{
    unsigned int color;
    float step;
    char *p;

    if (g_input[gun].held[0] & 0x10)
        color = 0xFF00FF00;
    else if (g_input[gun].held[0] & 0x20)
        color = 0xFF0000FF;
    else if (g_input[gun].held[0] & 0x40)
        color = 0xFF00FFFF;
    else
        color = 0xFFFFFFFF;
    DrawTri(x, y, x - 6.0f, y + 20.0f, x + 6.0f, y + 20.0f, color);
    DrawTri(x, y, x + 6.0f, y - 20.0f, x - 6.0f, y - 20.0f, color);
    DrawTri(x, y, x - 20.0f, y - 6.0f, x - 20.0f, y + 6.0f, color);
    DrawTri(x, y, x + 20.0f, y + 6.0f, x + 20.0f, y - 6.0f, color);
    if (gun == 0) {
        TextColor(0xFF00FF00);
        sprintf(g_tmpStr, "LEFT GUN");
    } else {
        TextColor(0xFFFF0000);
        sprintf(g_tmpStr, "RIGHT GUN");
    }
    TextDraw(TEXT_CENTER, g_tmpStr, x, y + 24.0f);
    TextColor(0xFFFFFFFF);
    if (gun == 0) {
        x = 30.0f;
        y = 440.0f;
        step = 20.0f;
        sprintf(g_tmpStr, "X: %d", g_input[gun].joyRawX);
        TextDraw(0, g_tmpStr, x, y);
        y += step;
        sprintf(g_tmpStr, "Y: %d", g_input[gun].joyRawY);
        TextDraw(0, g_tmpStr, x, y);
        y += step;
        if (g_input[gun].held[0] & 0x10)
            TextColor(0xFF00FF00);
        else
            TextColor(0xFF888888);
        TextDraw(0, "TRIGGER", x, y);
        y += step;
        if (g_input[gun].held[0] & 0x20)
            TextColor(0xFF00FF00);
        else
            TextColor(0xFF888888);
        TextDraw(0, "GRENADES", x, y);
        y += step;
        if (g_input[gun].held[0] & 0x40)
            TextColor(0xFF00FF00);
        else
            TextColor(0xFF888888);
        TextDraw(0, "FLAMETHROWER", x, y);
        y += step;
        sprintf(g_tmpStr, "LED:%1X%1X", g_ledTens[0], g_ledOnes[0]);
        p = g_tmpStr;
        while (*p) {
            if (*p == 'A')
                *p = 'X';
            p++;
        }
        TextColor(0xFF888888);
        TextDraw(0, g_tmpStr, x, y);
        y += step;
    } else {
        x = 770.0f;
        y = 440.0f;
        step = 20.0f;
        sprintf(g_tmpStr, "X: %d", g_input[gun].joyRawX);
        TextDraw(TEXT_RIGHT, g_tmpStr, x, y);
        y += step;
        sprintf(g_tmpStr, "Y: %d", g_input[gun].joyRawY);
        TextDraw(TEXT_RIGHT, g_tmpStr, x, y);
        y += step;
        if (g_input[gun].held[0] & 0x10)
            TextColor(0xFF00FF00);
        else
            TextColor(0xFF888888);
        TextDraw(TEXT_RIGHT, "TRIGGER", x, y);
        y += step;
        if (g_input[gun].held[0] & 0x20)
            TextColor(0xFF00FF00);
        else
            TextColor(0xFF888888);
        TextDraw(TEXT_RIGHT, "GRENADES", x, y);
        y += step;
        if (g_input[gun].held[0] & 0x40)
            TextColor(0xFF00FF00);
        else
            TextColor(0xFF888888);
        TextDraw(TEXT_RIGHT, "FLAMETHROWER", x, y);
        y += step;
        sprintf(g_tmpStr, "LED:%1X%1X", g_ledTens[1], g_ledOnes[1]);
        p = g_tmpStr;
        while (*p) {
            if (*p == 'A')
                *p = 'X';
            p++;
        }
        TextColor(0xFF888888);
        TextDraw(TEXT_RIGHT, g_tmpStr, x, y);
        y += step;
    }
    TextColor(0xFFFFFFFF);
}

/* Frame function of the gun test: cross-hairs, kicker, gun LEDs, the
   input/output swap switches and calibration. */
// FUNCTION: ABH 0x484800
int GunTestUpdate(int n)
{
    float x;
    float y;
    int i;
    float ty;
    float step;
    int gun;
    int out0;
    int out1;

    DrawRect(0, 0, 800.0f, 600.0f, 0xFF000000);
    if (g_calibrating) {
        GunCalUpdate(n);
        return GunCalDraw(n);
    }
    if (SettingGet(SET_GUN_OUTPUT_CONTROL)) {
        out0 = 1;
        out1 = 0;
    } else {
        out0 = 0;
        out1 = 1;
    }
    for (i = 0; i < 2; i++) {
        if (SettingGet(SET_GUN_INPUT_CONTROL))
            gun = i;
        else
            gun = 1 - i;
        x = g_input[gun].aimHistX[0];
        y = g_input[gun].aimHistY[0];
        x = (x *= 400.0f) + 400.0f;
        y = (y *= 300.0f) + 300.0f;
        GunTestDraw(x, y, gun);
    }
    ty = 400.0f;
    step = 20.0f;
    TextDraw(TEXT_CENTER, "PRESS LEFT START TO CALIBRATE LEFT GUN", 400.0f, ty);
    ty += step;
    TextDraw(TEXT_CENTER, "PRESS RIGHT START TO CALIBRATE RIGHT GUN", 400.0f, ty);
    ty += step;
    TextDraw(TEXT_CENTER, "PULL TRIGGER TO TEST KICKER", 400.0f, ty);
    ty += step;
    TextDraw(TEXT_CENTER, "PRESS GRENADES TO CYCLE ONES LEDS", 400.0f, ty);
    ty += step;
    TextDraw(TEXT_CENTER, "PRESS FLAMETHROWER TO CYCLE TENS LEDS", 400.0f, ty);
    ty = (ty += step) + step;
    SetDigitsRaw(0, g_ledTens[0], g_ledOnes[0]);
    SetDigitsRaw(1, g_ledTens[1], g_ledOnes[1]);
    if (SettingGet(SET_GUN_INPUT_CONTROL)) {
        TextDraw(TEXT_CENTER, "GUN INPUT IS FLIPPED. PRESS VOL UP FOR NORMAL", 400.0f, ty);
        ty += step;
    } else {
        TextDraw(TEXT_CENTER, "GUN INPUT IS NORMAL. PRESS VOL UP FOR FLIPPED", 400.0f, ty);
        ty += step;
    }
    if (SettingGet(SET_GUN_OUTPUT_CONTROL)) {
        TextDraw(TEXT_CENTER, "GUN OUTPUT IS FLIPPED. PRESS VOL DN FOR NORMAL", 400.0f, ty);
        ty += step;
    } else {
        TextDraw(TEXT_CENTER, "GUN OUTPUT IS NORMAL. PRESS VOL DN FOR FLIPPED", 400.0f, ty);
        ty += step;
    }
    TextDraw(TEXT_CENTER, "PRESS SELECT TO EXIT", 400.0f, 580.0f);
    if (g_input[0].pressed[0] & 0x400000)
        SettingSet(SET_GUN_INPUT_CONTROL, 1 - SettingGet(SET_GUN_INPUT_CONTROL));
    if (g_input[0].pressed[0] & 0x800000) {
        SettingSet(SET_GUN_OUTPUT_CONTROL, 1 - SettingGet(SET_GUN_OUTPUT_CONTROL));
        SetDigitsRaw(0, 0xB, 0xB);
        SetDigitsRaw(1, 0xB, 0xB);
    }
    if (g_input[0].pressed[0] & 0x10)
        GunSend(out0, 2, 1, 0);
    if (g_input[0].pressed[0] & 0x20) {
        g_ledOnes[0]++;
        if (g_ledOnes[0] > 10)
            g_ledOnes[0] = 0;
    }
    if (g_input[0].pressed[0] & 0x40) {
        g_ledTens[0]++;
        if (g_ledTens[0] > 10)
            g_ledTens[0] = 0;
    }
    if (g_input[1].pressed[0] & 0x10)
        GunSend(out1, 2, 1, 0);
    if (g_input[1].pressed[0] & 0x20) {
        g_ledOnes[1]++;
        if (g_ledOnes[1] > 10)
            g_ledOnes[1] = 0;
    }
    if (g_input[1].pressed[0] & 0x40) {
        g_ledTens[1]++;
        if (g_ledTens[1] > 10)
            g_ledTens[1] = 0;
    }
    if (g_input[0].pressed[0] & 0x10000) {
        g_calibrating = 1;
        g_calStep = 0;
        g_calGun = 0;
    } else if (g_input[0].pressed[0] & 0x20000) {
        g_calibrating = 1;
        g_calStep = 0;
        g_calGun = 1;
    } else if (g_input[0].pressed[0] & 0x200000) {
        MenuStart();
        MenuOpen(&g_systemTestsMenu);
    }
    return 0;
}

// FUNCTION: ABH 0x484de0
void MenuGunTest(int op, MENUITEM *item)
{
    switch (op) {
    case MENU_PREV:
        MenuPrev();
        break;
    case MENU_NEXT:
        MenuNext();
        break;
    case MENU_BACK:
        MenuLast();
        break;
    case MENU_SELECT:
        GunTestInit();
        SetFrameFn(GunTestUpdate);
        break;
    case MENU_DRAW:
        MenuItem(op, item);
        break;
    }
}

// FUNCTION: ABH 0x484ea0
int VideoTestUpdate(int n)
{
    if (g_input[0].pressed[0] & 0x200000) {
        MenuStart();
        MenuOpen(&g_videoScreenTestsMenu);
    }
    VideoTestDraw(n);
    return 0;
}

// FUNCTION: ABH 0x484f10
void ColorBars(void)
{
    float x0;
    float x1;
    float y0;
    float y1;
    int i;

    y0 = 0;
    y1 = 396.00003f;
    for (i = 0; i < 7; i++) {
        x1 = (x0 = i * 114.285713f) + 114.285713f;
        DrawRect(x0, y0, x1, y1, g_barsTop[i] | 0xFF000000);
    }
    y0 = y1;
    y1 = 450.0f;
    for (i = 0; i < 7; i++) {
        x1 = (x0 = i * 114.285713f) + 114.285713f;
        DrawRect(x0, y0, x1, y1, g_barsMiddle[i] | 0xFF000000);
    }
    y0 = y1;
    y1 = 600.0f;
    for (i = 0; i < 6; i++) {
        if (i == 4) {
            x1 = (x0 = i * 133.333328f) + 44.4444427f;
            DrawRect(x0, y0, x1, y1, 0xFF0C0C0C);
            x0 = x1;
            x1 = x1 + 44.4444427f;
            DrawRect(x0, y0, x1, y1, 0xFF131313);
            x0 = x1;
            x1 = x1 + 44.4444427f;
            DrawRect(x0, y0, x1, y1, 0xFF191919);
        } else {
            x1 = (x0 = i * 133.333328f) + 133.333328f;
            DrawRect(x0, y0, x1, y1, g_barsBottom[i] | 0xFF000000);
        }
    }
}

/* Sixteen steps from black to the given colour. */
// FUNCTION: ABH 0x485180
void ColorRamp(unsigned int color)
{
    float x0;
    float x1;
    float y0;
    float y1;
    float r;
    float g;
    float b;
    int i;
    unsigned int c;

    y0 = 0;
    y1 = 600.0f;
    r = (color & 0xFF) / 255.0f;
    g = ((color >> 8) & 0xFF) / 255.0f;
    b = ((color >> 16) & 0xFF) / 255.0f;
    for (i = 0; i < 16; i++) {
        x1 = (x0 = i * 50.0f) + 50.0f;
        c = ((int)(i * r / 15.0f * 255.0f) & 0xFF)
            | (((int)(i * g / 15.0f * 255.0f) & 0xFF) << 8)
            | (((int)(i * b / 15.0f * 255.0f) & 0xFF) << 16);
        DrawRect(x0, y0, x1, y1, c | 0xFF000000);
    }
}

/* Screen size adjustment: a 100-pixel grid. */
// FUNCTION: ABH 0x485340
void ScreenGrid(void)
{
    float x;
    float y;

    for (y = 0; y < 600.0f; y += 100.0f)
        for (x = 0; x < 800.0f; x += 100.0f)
            DrawBorderRect(x, y, x + 100.0f, y + 100.0f, 0xFFFFFF, 0xFF000000, 1.0f);
}

// FUNCTION: ABH 0x485420
int VideoTestDraw(int n)
{
    switch (g_videoTest) {
    case 0:
        ColorBars();
        MenuText(400, 560, 0xAAAAAA, "PRESS SELECT TO EXIT", 0x100);
        break;
    case 1:
        ScreenGrid();
        MenuText(400, 560, 0xAAAAAA, "PRESS SELECT TO EXIT", 0x100);
        break;
    case 2:
        ColorRamp(0xFFFFFF);
        MenuText(400, 560, 0xAAAAAA, "PRESS SELECT TO EXIT", 0x100);
        break;
    case 3:
        ColorRamp(0xFF);
        MenuText(400, 560, 0xAAAAAA, "PRESS SELECT TO EXIT", 0x100);
        break;
    case 4:
        ColorRamp(0xFF00);
        MenuText(400, 560, 0xAAAAAA, "PRESS SELECT TO EXIT", 0x100);
        break;
    case 5:
        ColorRamp(0xFF0000);
        MenuText(400, 560, 0xAAAAAA, "PRESS SELECT TO EXIT", 0x100);
        break;
    }
    return 0;
}

/* Video test: arg is the screen to show. */
// FUNCTION: ABH 0x4855d0
void MenuVideoTest(int op, MENUITEM *item)
{
    switch (op) {
    case MENU_PREV:
        MenuPrev();
        break;
    case MENU_NEXT:
        MenuNext();
        break;
    case MENU_BACK:
        MenuLast();
        break;
    case MENU_SELECT:
        g_videoTest = (int)item->arg;
        SetFrameFn(VideoTestUpdate);
        break;
    case MENU_DRAW:
        MenuItem(op, item);
        break;
    }
}

/* Shows text over the menu for three seconds. */
// FUNCTION: ABH 0x4856a0
void MenuMessage(char *text)
{
    strcpy(g_menuMsg, text);
    g_menuMsgTime = 180;
}

/* Bar chart of the settings g_histFirst..g_histLast, one row each. */
// FUNCTION: ABH 0x485700
void HistogramDraw(void)
{
    int count;
    float top;
    float bottom;
    float height;
    float left;
    float right;
    float width;
    float lo;
    float hi;
    float range;
    int i;
    int v;
    float rowH;
    SETTING *s;
    unsigned int color;
    float f;

    count = g_histLast - g_histFirst + 1;
    top = 100.0f;
    bottom = 550.0f;
    height = bottom - top;
    left = 100.0f;
    right = 700.0f;
    width = right - left;
    for (i = 0; i < count; i++) {
        v = SettingGet(g_histFirst + i);
        if (i == 0) {
            lo = v;
            hi = v;
        } else {
            if (v < lo)
                lo = v;
            if (v > hi)
                hi = v;
        }
    }
    if (hi == 0.0f)
        hi = 1.0f;
    range = hi - lo;
    rowH = height / count;
    TextDraw(TEXT_CENTER | 3, g_histTitle, 400.0f, 50.0f);
    for (i = 0; i < count; i++) {
        s = &g_settings[g_histFirst + i];
        if (i & 1)
            color = 0xFFAAFFAA;
        else
            color = 0xFFFFAA88;
        f = s->value / hi;
        TextColor(color);
        DrawRect(left, i * rowH + top, width * f + left, (i + 1) * rowH + top, color);
        sprintf(g_tmpStr, "%s", s->name);
        TextDraw(0, g_tmpStr, left, i * rowH + top);
        sprintf(g_tmpStr, "%d", s->value);
        TextDraw(0, g_tmpStr, left + 150.0f, i * rowH + top);
    }
    TextColor(0xFFFFFFFF);
    MenuText(400, 560, 0xAAAAAA, "PRESS SELECT TO EXIT", 0x100);
}

// FUNCTION: ABH 0x4859f0
int HistogramUpdate(int n)
{
    if (g_input[0].pressed[0] & 0x200000) {
        MenuStart();
        MenuOpen(&g_gameAuditsMenu);
    }
    HistogramDraw();
    return 0;
}

// FUNCTION: ABH 0x485a60
void MenuContinueHistogram(int op, MENUITEM *item)
{
    switch (op) {
    case MENU_PREV:
        MenuPrev();
        break;
    case MENU_NEXT:
        MenuNext();
        break;
    case MENU_BACK:
        MenuLast();
        break;
    case MENU_SELECT:
        g_histFirst = SET_INITIAL_STARTS;
        g_histLast = SET_CONTINUE_OVER_19;
        sprintf(g_histTitle, "CONTINUE HISTOGRAM");
        SetFrameFn(HistogramUpdate);
        break;
    case MENU_DRAW:
        MenuItem(op, item);
        break;
    }
}

// FUNCTION: ABH 0x485b50
void MenuTimeHistogram(int op, MENUITEM *item)
{
    switch (op) {
    case MENU_PREV:
        MenuPrev();
        break;
    case MENU_NEXT:
        MenuNext();
        break;
    case MENU_BACK:
        MenuLast();
        break;
    case MENU_SELECT:
        g_histFirst = SET_TIME_0_20;
        g_histLast = SET_TIME_OVER_10_00;
        sprintf(g_histTitle, "GAME TIME HISTOGRAM");
        SetFrameFn(HistogramUpdate);
        break;
    case MENU_DRAW:
        MenuItem(op, item);
        break;
    }
}

/* Keyboard test ("DANIEL TEST"). */
// FUNCTION: ABH 0x485c40
int KeyTestDraw(int n)
{
    int i;
    int x;
    int y;
    unsigned int color;
    int keys;

    keys = KeyboardScan();
    MenuHeader();
    for (i = 0; i < 24; i++) {
        if (keys & (1 << i))
            color = 0xFF00;
        else
            color = 0xAAAAAA;
        x = (i % 4) * 200 + 100;
        y = (i / 4) * 70 + 100;
        MenuText(x, y, color, g_keyNames[i], 0x100);
    }
    sprintf(g_tmpStr, "0x%08X", keys);
    MenuText(400, 500, 0xAAAAAA, g_tmpStr, 0x100);
    MenuText(400, 560, 0xAAAAAA, "PRESS VOL UP & VOL DN TO EXIT", 0x100);
    return 0;
}

// FUNCTION: ABH 0x485db0
int KeyTestUpdate(int n)
{
    if ((g_input[0].held[0] & 0x400000) && (g_input[0].held[0] & 0x800000)) {
        MenuStart();
        MenuOpen(&g_systemTestsMenu);
    }
    KeyTestDraw(n);
    return 0;
}

// FUNCTION: ABH 0x485e30
void MenuKeyTest(int op, MENUITEM *item)
{
    switch (op) {
    case MENU_PREV:
        MenuPrev();
        break;
    case MENU_NEXT:
        MenuNext();
        break;
    case MENU_BACK:
        MenuLast();
        break;
    case MENU_SELECT:
        SetFrameFn(KeyTestUpdate);
        break;
    case MENU_DRAW:
        MenuItem(op, item);
        break;
    }
}
