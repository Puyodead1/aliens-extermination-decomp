/*
 * settings.c - operator adjustments and audit counters ("vpAdj"/"Aud").
 *
 * One table of 239 SETTING records holds the adjustments (ADJ FIRST..ADJ
 * LAST), the bookkeeping audits (AUD FIRST..AUD LAST), system counters and
 * values the original hardware kept in EEPROM. The values are saved to
 * C:\PC\ALIENS\DATA\ABH.ADJ behind a header with a CRC-32 and the volume
 * serial number of the hard disk, so a file copied to another machine is
 * rejected and the defaults are restored.
 *
 * Original object boundaries: functions 0x47FAB0..0x4818EF, data
 * 0x9F2960..0x9F9D67 (table, CRC table).
 */
#include <stdio.h>
#include <string.h>
#include "abh.h"

#define ADJ_FILE "C:\\PC\\ALIENS\\DATA\\ABH.ADJ"
#define ADJ_MAGIC 0x44414D50 /* "PMAD" */
#define ADJ_SIZE (NUM_SETTINGS * 4)
#define SETTING_COUNT (sizeof(g_settings) / sizeof(g_settings[0]))

char *FmtInt(SETTING *s);
char *FmtIntOff(SETTING *s);
char *FmtNormalFlipped(SETTING *s);
char *FmtColors(SETTING *s);
char *FmtCoinMode(SETTING *s);
char *FmtHardware(SETTING *s);
char *FmtRevision(SETTING *s);
char *FmtLevels(SETTING *s);
char *FmtOnOff(SETTING *s);
char *FmtOnOffSome(SETTING *s);
char *FmtMoney(SETTING *s);
char *FmtPercent(SETTING *s);
char *FmtRatioNext(SETTING *s);
char *FmtRatioPrev(SETTING *s);
char *FmtDuration(SETTING *s);
char *FmtAvgTime(SETTING *s);
char *FmtTime(SETTING *s);
char *FmtAvgDecimal(SETTING *s);

/* {value, default, min, max, format, name, help, average} */
// GLOBAL: ABH 0x9f2960
SETTING g_settings[NUM_SETTINGS] = {
    /*   0 */ {0, 0, 0, 0, FmtInt, "ADJ FIRST", "Place holder for reset functions", 0},
    /*   1 */ {0, 50, 0, 100, FmtInt, "MASTER VOLUME", "Master Volume ", 0},
    /*   2 */ {0, 50, 0, 100, FmtPercent, "ATTRACT VOLUME", "Percentage of Master Volume for attract mode", 0},
    /*   3 */ {0, 1, 0, 2, FmtOnOffSome, "PLAY ATTRACT SOUNDS", "Play sounds in attract mode", 0},
    /*   4 */ {0, 1, 0, 1, FmtOnOff, "WATCHDOG", "Enable system watchdog timer", 0},
    /*   5 */ {0, 0, -25, 50, FmtInt, "GAMMA", "Adjust monitor gamma", 0},
    /*   6 */ {0, 1, 0, 20, FmtIntOff, "COIN SLOT 1 UNITS", "Number of credits given at Coin Slot 1", 0},
    /*   7 */ {0, 1, 0, 20, FmtIntOff, "COIN SLOT 2 UNITS", "Number of credits given at Coin Slot 2", 0},
    /*   8 */ {0, 0, 0, 20, FmtIntOff, "COIN SLOT 3 UNITS", "Number of credits given at Coin Slot 3", 0},
    /*   9 */ {0, 0, 0, 20, FmtIntOff, "COIN SLOT 4 UNITS", "Number of credits given at Coin Slot 4", 0},
    /*  10 */ {0, 4, 1, 10, FmtInt, "CREDITS TO START", "Number of credits to start game", 0},
    /*  11 */ {0, 4, 1, 10, FmtInt, "CREDITS TO CONTINUE", "Number of credits to continue game", 0},
    /*  12 */ {0, 0, 0, 99, FmtIntOff, "MAXIMUM CREDITS", "Maximum credits allowed in game", 0},
    /*  13 */ {0, 0, 0, 1, FmtOnOff, "FREE PLAY", "Set game on Free Play", 0},
    /*  14 */ {0, 0, 0, 3, FmtCoinMode, "INSERT COIN MESSAGE", "Message displayed for Insert Coins", 0},
    /*  15 */ {0, 1, 0, 1, FmtOnOff, "TICKET DISPENSER", "Gives out tickets for play", 0},
    /*  16 */ {0, 10, 0, 100, FmtIntOff, "IDEAL PAYOUT", "Ideal ticket payout per game", 0},
    /*  17 */ {0, 1, 0, 10, FmtInt, "TICKET MINIMUM", "Minimum ticket payout per game", 0},
    /*  18 */ {0, 1, 0, 1, FmtOnOff, "DISPENSE WHILE PLAYING", "Allow tickets to dispense while game is playing", 0},
    /*  19 */ {0, 0, 0, 100, FmtIntOff, "TICKET MAXIMUM", "Maximum ticket payout per game", 0},
    /*  20 */ {0, 80, 0, 180, FmtIntOff, "MINIMUM GAME TIME", "Minimum time in seconds of one play", 0},
    /*  21 */ {0, 40, 0, 180, FmtIntOff, "MINIMUM BOSS FIGHT TIME", "Minimum time in seconds during boss fight", 0},
    /*  22 */ {0, 3, 0, 20, FmtIntOff, "MINIMUM RECOVERY TIME", "Grace period after player is hit until gcan be hit again", 0},
    /*  23 */ {0, 1, 0, 1, FmtOnOff, "CHESTBURSTER BLOOD", "Chestburster blood", 0},
    /*  24 */ {0, 1, 0, 1, FmtOnOff, "CHESTBURSTER GORE", "Chestburster gore", 0},
    /*  25 */ {0, 1, 0, 1, FmtOnOff, "SELECT SCREEN", "Level select screen on", 0},
    /*  26 */ {0, 0, 0, 1, FmtLevels, "GAME VERSION", "Lite or Full", 0},
    /*  27 */ {0, 0, 0, 3, FmtHardware, "CONTROLLER TYPE", "Controller type", 0},
    /*  28 */ {0, 100, 25, 400, FmtPercent, "LETHALNESS", "Damage to player multipler", 0},
    /*  29 */ {0, 100, 25, 400, FmtPercent, "BOSS1 AGGRESSIVENESS", "Boss 1 attack speed multiplier", 0},
    /*  30 */ {0, 100, 25, 400, FmtPercent, "BOSS1 HEARTINESS", "Boss 1 resistance to damage multiplier", 0},
    /*  31 */ {0, 100, 25, 400, FmtPercent, "BOSS1 LETHALNESS", "Boss 1 damage to player multiplier", 0},
    /*  32 */ {0, 0, 0, 1, FmtNormalFlipped, "GUN OUTPUT CONTROL", "Flipped or normal gun output", 0},
    /*  33 */ {0, 0, 0, 1, FmtNormalFlipped, "GUN INPUT CONTROL", "Flipped or normal gun input", 0},
    /*  34 */ {0, 1, 0, 1, FmtOnOff, "GUN KICKER", "Fire gun solenoid during gameplay", 0},
    /*  35 */ {0, 1, 0, 1, FmtOnOff, "GUN LED", "Show gun LEDs during gameplay", 0},
    /*  36 */ {0, 100, 25, 133, FmtPercent, "P1 GUN POWER", "Power to pulse player 1 gun", 0},
    /*  37 */ {0, 100, 25, 133, FmtPercent, "P2 GUN POWER", "Power to pulse player 2 gun", 0},
    /*  38 */ {0, 1, 0, 1, FmtRevision, "GUN BOARD REVISION", "Aliens Gun internal board revision", 0},
    /*  39 */ {0, 100, 25, 400, FmtPercent, "BOSS2 AGGRESSIVENESS", "Boss 2 attack speed multiplier", 0},
    /*  40 */ {0, 100, 25, 400, FmtPercent, "BOSS2 HEARTINESS", "Boss 2 resistance to damage multiplier", 0},
    /*  41 */ {0, 100, 25, 400, FmtPercent, "BOSS2 LETHALNESS", "Boss 2 damage to player multiplier", 0},
    /*  42 */ {0, 100, 25, 400, FmtPercent, "BOSS3 AGGRESSIVENESS", "Boss 3 attack speed multiplier", 0},
    /*  43 */ {0, 100, 25, 400, FmtPercent, "BOSS3 HEARTINESS", "Boss 3 resistance to damage multiplier", 0},
    /*  44 */ {0, 100, 25, 400, FmtPercent, "BOSS3 LETHALNESS", "Boss 3 damage to player multiplier", 0},
    /*  45 */ {0, 100, 25, 400, FmtPercent, "BOSS4 AGGRESSIVENESS", "Boss 4 attack speed multiplier", 0},
    /*  46 */ {0, 100, 25, 400, FmtPercent, "BOSS4 HEARTINESS", "Boss 4 resistance to damage multiplier", 0},
    /*  47 */ {0, 100, 25, 400, FmtPercent, "BOSS4 LETHALNESS", "Boss 4 damage to player multiplier", 0},
    /*  48 */ {0, 100, 25, 400, FmtPercent, "1P LAGTIME", "Timing break in spawn for 1 player mode", 0},
    /*  49 */ {0, 100, 25, 400, FmtPercent, "L1 VERTEX LIGHT", "Level 1 world lighting multiplier", 0},
    /*  50 */ {0, 100, 25, 400, FmtPercent, "L1 DYNAMIC LIGHT", "Level 1 dynamic lighting multiplier", 0},
    /*  51 */ {0, 100, 25, 400, FmtPercent, "L1 CAMERA LIGHT", "Level 1 camera lighting multiplier", 0},
    /*  52 */ {0, 100, 25, 400, FmtPercent, "L2 VERTEX LIGHT", "Level 2 world lighting multiplier", 0},
    /*  53 */ {0, 100, 25, 400, FmtPercent, "L2 DYNAMIC LIGHT", "Level 2 dynamic lighting multiplier", 0},
    /*  54 */ {0, 100, 25, 400, FmtPercent, "L2 CAMERA LIGHT", "Level 2 camera lighting multiplier", 0},
    /*  55 */ {0, 100, 25, 400, FmtPercent, "L3 VERTEX LIGHT", "Level 3 world lighting multiplier", 0},
    /*  56 */ {0, 100, 25, 400, FmtPercent, "L3 DYNAMIC LIGHT", "Level 3 dynamic lighting multiplier", 0},
    /*  57 */ {0, 100, 25, 800, FmtPercent, "L3 CAMERA LIGHT", "Level 3 camera lighting multiplier", 0},
    /*  58 */ {0, 100, 25, 400, FmtPercent, "L4 VERTEX LIGHT", "Level 4 world lighting multiplier", 0},
    /*  59 */ {0, 100, 25, 400, FmtPercent, "L4 DYNAMIC LIGHT", "Level 4 dynamic lighting multiplier", 0},
    /*  60 */ {0, 100, 25, 400, FmtPercent, "L4 CAMERA LIGHT", "Level 4 camera lighting multiplier", 0},
    /*  61 */ {0, 0, 0, 0, FmtInt, "ADJ LAST", "Place holder for reset functions", 0},
    /*  62 */ {0, 0, 0, 0, FmtInt, "AUD FIRST", "Place holder for reset functions", 0},
    /*  63 */ {0, 0, 0, 0, FmtInt, "COIN 1", "Number of times player 1 has started", 0},
    /*  64 */ {0, 0, 0, 0, FmtInt, "COIN 2", "Number of times player 1 has started", 0},
    /*  65 */ {0, 0, 0, 0, FmtInt, "COIN 3", "Number of times player 1 has started", 0},
    /*  66 */ {0, 0, 0, 0, FmtInt, "COIN 4", "Number of times player 1 has started", 0},
    /*  67 */ {0, 0, 0, 0, FmtInt, "PAID CREDITS", "Number of times player 1 has started", 0},
    /*  68 */ {0, 0, 0, 0, FmtInt, "UNSPENT CREDITS", "Credits lost to power cycle", 0},
    /*  69 */ {0, 0, 0, 0, FmtInt, "TOTAL GAMES", "Total played games", 0},
    /*  70 */ {0, 0, 0, 0, FmtInt, "PLAYER 1 STARTS", "Number of times player 1 has started", 0},
    /*  71 */ {0, 0, 0, 0, FmtInt, "PLAYER 2 STARTS", "Number of times player 2 has started", 0},
    /*  72 */ {0, 0, 0, 0, FmtInt, "PLAYER 3 STARTS", "Number of times player 3 has started", 0},
    /*  73 */ {0, 0, 0, 0, FmtInt, "PLAYER 4 STARTS", "Number of times player 4 has started", 0},
    /*  74 */ {0, 0, 0, 0, FmtInt, "PLAYER 1 FINISHES", "Number of times player 1 has finished", 0},
    /*  75 */ {0, 0, 0, 0, FmtInt, "PLAYER 2 FINISHES", "Number of times player 2 has finished", 0},
    /*  76 */ {0, 0, 0, 0, FmtInt, "PLAYER 3 FINISHES", "Number of times player 3 has finished", 0},
    /*  77 */ {0, 0, 0, 0, FmtInt, "PLAYER 4 FINISHES", "Number of times player 4 has finished", 0},
    /*  78 */ {0, 0, 0, 0, FmtDuration, "PLAY TIME", "Time game has been in play", 0},
    /*  79 */ {0, 0, 0, 0, FmtDuration, "UP TIME", "Time game has been on", 0},
    /*  80 */ {0, 0, 0, 0, FmtRatioNext, "1P TIME", "Time game has been in play in 1p mode", 0},
    /*  81 */ {0, 0, 0, 0, FmtRatioPrev, "2P TIME", "Time game has been in play in 2p mode", 0},
    /*  82 */ {0, 0, 0, 0, FmtDuration, "3P TIME", "Time game has been in play in 3p mode", 0},
    /*  83 */ {0, 0, 0, 0, FmtDuration, "4P TIME", "Time game has been in play in 4p mode", 0},
    /*  84 */ {0, 0, 0, 0, FmtAvgDecimal, "AVERAGE SCORE", "Average player score", 0},
    /*  85 */ {0, 0, 0, 0, FmtInt, "TICKETS WON", "Tickets won (not dispensed)", 0},
    /*  86 */ {0, 0, 0, 0, FmtAvgDecimal, "AVERAGE TIX", "Number of times player 2 has finished", 0},
    /*  87 */ {0, 0, 0, 0, FmtInt, "TIX DISPENSED 1", "Number of times player 2 has finished", 0},
    /*  88 */ {0, 0, 0, 0, FmtInt, "TIX DISPENSED 2", "Number of times player 2 has finished", 0},
    /*  89 */ {0, 0, 0, 0, FmtInt, "TIX DISPENSED 3", "Number of times player 2 has finished", 0},
    /*  90 */ {0, 0, 0, 0, FmtInt, "TIX DISPENSED 4", "Number of times player 2 has finished", 0},
    /*  91 */ {0, 0, 0, 0, FmtInt, "HIGH SCORE", "Number of times player 2 has finished", 0},
    /*  92 */ {0, 0, 0, 0, FmtInt, "HIGH TICKET", "Number of times player 2 has finished", 0},
    /*  93 */ {0, 0, 0, 0, FmtInt, "INITIAL STARTS", "", 0},
    /*  94 */ {0, 0, 0, 0, FmtInt, "CONTINUE 01", "", 0},
    /*  95 */ {0, 0, 0, 0, FmtInt, "CONTINUE 02", "", 0},
    /*  96 */ {0, 0, 0, 0, FmtInt, "CONTINUE 03", "", 0},
    /*  97 */ {0, 0, 0, 0, FmtInt, "CONTINUE 04", "", 0},
    /*  98 */ {0, 0, 0, 0, FmtInt, "CONTINUE 05", "", 0},
    /*  99 */ {0, 0, 0, 0, FmtInt, "CONTINUE 06", "", 0},
    /* 100 */ {0, 0, 0, 0, FmtInt, "CONTINUE 07", "", 0},
    /* 101 */ {0, 0, 0, 0, FmtInt, "CONTINUE 08", "", 0},
    /* 102 */ {0, 0, 0, 0, FmtInt, "CONTINUE 09", "", 0},
    /* 103 */ {0, 0, 0, 0, FmtInt, "CONTINUE 10", "", 0},
    /* 104 */ {0, 0, 0, 0, FmtInt, "CONTINUE 11", "", 0},
    /* 105 */ {0, 0, 0, 0, FmtInt, "CONTINUE 12", "", 0},
    /* 106 */ {0, 0, 0, 0, FmtInt, "CONTINUE 13", "", 0},
    /* 107 */ {0, 0, 0, 0, FmtInt, "CONTINUE 14", "", 0},
    /* 108 */ {0, 0, 0, 0, FmtInt, "CONTINUE 15", "", 0},
    /* 109 */ {0, 0, 0, 0, FmtInt, "CONTINUE 16", "", 0},
    /* 110 */ {0, 0, 0, 0, FmtInt, "CONTINUE 17", "", 0},
    /* 111 */ {0, 0, 0, 0, FmtInt, "CONTINUE 18", "", 0},
    /* 112 */ {0, 0, 0, 0, FmtInt, "CONTINUE 19", "", 0},
    /* 113 */ {0, 0, 0, 0, FmtInt, "CONTINUE OVER 19", "", 0},
    /* 114 */ {0, 0, 0, 0, FmtInt, "AUD_CONTINUE_TOTAL", "", 0},
    /* 115 */ {0, 0, 0, 0, FmtInt, "AUD_CONTINUE_AVG", "", 0},
    /* 116 */ {0, 0, 0, 0, FmtInt, "0:20", "", 0},
    /* 117 */ {0, 0, 0, 0, FmtInt, "0:40", "", 0},
    /* 118 */ {0, 0, 0, 0, FmtInt, "1:00", "", 0},
    /* 119 */ {0, 0, 0, 0, FmtInt, "1:20", "", 0},
    /* 120 */ {0, 0, 0, 0, FmtInt, "1:40", "", 0},
    /* 121 */ {0, 0, 0, 0, FmtInt, "2:00", "", 0},
    /* 122 */ {0, 0, 0, 0, FmtInt, "2:20", "", 0},
    /* 123 */ {0, 0, 0, 0, FmtInt, "2:40", "", 0},
    /* 124 */ {0, 0, 0, 0, FmtInt, "3:00", "", 0},
    /* 125 */ {0, 0, 0, 0, FmtInt, "3:20", "", 0},
    /* 126 */ {0, 0, 0, 0, FmtInt, "3:40", "", 0},
    /* 127 */ {0, 0, 0, 0, FmtInt, "4:00", "", 0},
    /* 128 */ {0, 0, 0, 0, FmtInt, "4:20", "", 0},
    /* 129 */ {0, 0, 0, 0, FmtInt, "4:40", "", 0},
    /* 130 */ {0, 0, 0, 0, FmtInt, "5:00", "", 0},
    /* 131 */ {0, 0, 0, 0, FmtInt, "5:20", "", 0},
    /* 132 */ {0, 0, 0, 0, FmtInt, "5:40", "", 0},
    /* 133 */ {0, 0, 0, 0, FmtInt, "6:00", "", 0},
    /* 134 */ {0, 0, 0, 0, FmtInt, "6:20", "", 0},
    /* 135 */ {0, 0, 0, 0, FmtInt, "6:40", "", 0},
    /* 136 */ {0, 0, 0, 0, FmtInt, "7:00", "", 0},
    /* 137 */ {0, 0, 0, 0, FmtInt, "7:20", "", 0},
    /* 138 */ {0, 0, 0, 0, FmtInt, "7:40", "", 0},
    /* 139 */ {0, 0, 0, 0, FmtInt, "8:00", "", 0},
    /* 140 */ {0, 0, 0, 0, FmtInt, "8:20", "", 0},
    /* 141 */ {0, 0, 0, 0, FmtInt, "8:40", "", 0},
    /* 142 */ {0, 0, 0, 0, FmtInt, "9:00", "", 0},
    /* 143 */ {0, 0, 0, 0, FmtInt, "9:20", "", 0},
    /* 144 */ {0, 0, 0, 0, FmtInt, "9:40", "", 0},
    /* 145 */ {0, 0, 0, 0, FmtInt, "10:00", "", 0},
    /* 146 */ {0, 0, 0, 0, FmtInt, "OVER 10:00", "", 0},
    /* 147 */ {0, 0, 0, 0, FmtAvgTime, "INITIAL START - AVG TIME", "", 0},
    /* 148 */ {0, 0, 0, 0, FmtAvgTime, "CONTINUE START - AVG TIME", "", 0},
    /* 149 */ {0, 0, 0, 0, FmtPercent, "CONTINUE PERCENTAGE", "", 0},
    /* 150 */ {0, 0, 0, 0, FmtInt, "LEVEL 1 START", "", 0},
    /* 151 */ {0, 0, 0, 0, FmtInt, "LEVEL 1 FINISH", "", 0},
    /* 152 */ {0, 0, 0, 0, FmtAvgTime, "LEVEL 1 TIME", "", 0},
    /* 153 */ {0, 0, 0, 0, FmtInt, "LEVEL 1 BOSS START", "", 0},
    /* 154 */ {0, 0, 0, 0, FmtInt, "LEVEL 1 BOSS FINISH", "", 0},
    /* 155 */ {0, 0, 0, 0, FmtAvgTime, "LEVEL 1 BOSS TIME", "", 0},
    /* 156 */ {0, 0, 0, 0, FmtInt, "LEVEL 2 START", "", 0},
    /* 157 */ {0, 0, 0, 0, FmtInt, "LEVEL 2 FINISH", "", 0},
    /* 158 */ {0, 0, 0, 0, FmtAvgTime, "LEVEL 2 TIME", "", 0},
    /* 159 */ {0, 0, 0, 0, FmtInt, "LEVEL 2 BOSS START", "", 0},
    /* 160 */ {0, 0, 0, 0, FmtInt, "LEVEL 2 BOSS FINISH", "", 0},
    /* 161 */ {0, 0, 0, 0, FmtAvgTime, "LEVEL 2 BOSS TIME", "", 0},
    /* 162 */ {0, 0, 0, 0, FmtInt, "LEVEL 3 START", "", 0},
    /* 163 */ {0, 0, 0, 0, FmtInt, "LEVEL 3 FINISH", "", 0},
    /* 164 */ {0, 0, 0, 0, FmtAvgTime, "LEVEL 3 TIME", "", 0},
    /* 165 */ {0, 0, 0, 0, FmtInt, "LEVEL 3 BOSS START", "", 0},
    /* 166 */ {0, 0, 0, 0, FmtInt, "LEVEL 3 BOSS FINISH", "", 0},
    /* 167 */ {0, 0, 0, 0, FmtAvgTime, "LEVEL 3 BOSS TIME", "", 0},
    /* 168 */ {0, 0, 0, 0, FmtInt, "LEVEL 4 START", "", 0},
    /* 169 */ {0, 0, 0, 0, FmtInt, "LEVEL 4 FINISH", "", 0},
    /* 170 */ {0, 0, 0, 0, FmtAvgTime, "LEVEL 4 TIME", "", 0},
    /* 171 */ {0, 0, 0, 0, FmtInt, "LEVEL 4 BOSS START", "", 0},
    /* 172 */ {0, 0, 0, 0, FmtInt, "LEVEL 4 BOSS FINISH", "", 0},
    /* 173 */ {0, 0, 0, 0, FmtAvgTime, "LEVEL 4 BOSS TIME", "", 0},
    /* 174 */ {0, 0, 0, 0, FmtInt, "GAME COMPLETED", "", 0},
    /* 175 */ {0, 0, 0, 0, FmtInt, "SHOTS", "", 0},
    /* 176 */ {0, 0, 0, 0, FmtInt, "HITS", "", 0},
    /* 177 */ {0, 0, 0, 0, FmtInt, "ROCKETS SHOT", "", 0},
    /* 178 */ {0, 0, 0, 0, FmtInt, "GRENADES SHOT", "", 0},
    /* 179 */ {0, 0, 0, 0, FmtInt, "FLAME SHOT", "", 0},
    /* 180 */ {0, 0, 0, 0, FmtRatioNext, "TIME W/M41A", "", 0},
    /* 181 */ {0, 0, 0, 0, FmtRatioPrev, "TIME W/9MM", "", 0},
    /* 182 */ {0, 0, 0, 0, FmtInt, "GUN KICKS LEFT", "", 0},
    /* 183 */ {0, 0, 0, 0, FmtInt, "GUN KICKS RIGHT", "", 0},
    /* 184 */ {0, 0, 0, 0, FmtInt, "AMMO COLLECTED", "", 0},
    /* 185 */ {0, 0, 0, 0, FmtInt, "GRENADES COLLECTED", "", 0},
    /* 186 */ {0, 0, 0, 0, FmtInt, "ROCKETS COLLECTED", "", 0},
    /* 187 */ {0, 0, 0, 0, FmtInt, "FLAME COLLECTED", "", 0},
    /* 188 */ {0, 0, 0, 0, FmtInt, "HEALTH COLLECTED", "", 0},
    /* 189 */ {0, 0, 0, 0, FmtInt, "POWERUPS MISSED", "", 0},
    /* 190 */ {0, 0, 0, 0, FmtInt, "MARINES SHOT", "", 0},
    /* 191 */ {0, 0, 0, 0, FmtInt, "MARINE WARNING", "", 0},
    /* 192 */ {0, 0, 0, 0, FmtInt, "AMMO WARNING", "", 0},
    /* 193 */ {0, 0, 0, 0, FmtInt, "GRENADE WARNING", "", 0},
    /* 194 */ {0, 0, 0, 0, FmtInt, "FLAME WARNING", "", 0},
    /* 195 */ {0, 0, 0, 0, FmtInt, "AUD LAST", "Place holder for reset functions", 0},
    /* 196 */ {0, 0, 0, 0, FmtInt, "SYS FIRST", "Place holder for reset functions", 0},
    /* 197 */ {0, 0, 0, 0, FmtInt, "LIFETIME COIN COUNT", "Number of times player 1 has started", 0},
    /* 198 */ {0, 0, 0, 0, FmtInt, "TICKET ERROR 1", "Number of times player 2 has finished", 0},
    /* 199 */ {0, 0, 0, 0, FmtInt, "TICKET ERROR 2", "Number of times player 2 has finished", 0},
    /* 200 */ {0, 0, 0, 0, FmtInt, "TICKET ERROR 3", "Number of times player 2 has finished", 0},
    /* 201 */ {0, 0, 0, 0, FmtInt, "TICKET ERROR 4", "Number of times player 2 has finished", 0},
    /* 202 */ {0, 0, 0, 0, FmtInt, "TICKET_PAYOUT_GAMES", "keep track of the last 100 games for ticket payout", 0},
    /* 203 */ {0, 0, 0, 0, FmtInt, "TICKET_PAYOUT_TOTAL", "keep track of the last 100 games for ticket payout", 0},
    /* 204 */ {0, 0, 0, 0, FmtInt, "TICKET_PAYOUT_FACTOR", "keep track of the last 100 games for ticket payout", 0},
    /* 205 */ {0, 0, 0, 0, FmtInt, "SYS LAST", "Place holder for reset functions", 0},
    /* 206 */ {0, 0, 0, 0, FmtInt, "EEPROM_FIRST", "Place holder for reset functions", 0},
    /* 207 */ {0, 0, 0, 0, FmtInt, "EEPROM_CHECKSUM", "", 0},
    /* 208 */ {0, 0, 0, 0, FmtInt, "EEPROM_CHECKSUM_START", "", 0},
    /* 209 */ {0, 0, 0, 0, FmtInt, "EEPROM_CREDITS_1", "", 0},
    /* 210 */ {0, 0, 0, 0, FmtInt, "EEPROM_CREDITS_2", "", 0},
    /* 211 */ {0, 0, 0, 0, FmtInt, "EEPROM_CREDITS_3", "", 0},
    /* 212 */ {0, 0, 0, 0, FmtInt, "EEPROM_CREDITS_4", "", 0},
    /* 213 */ {0, 0, 0, 0, FmtInt, "EEPROM_VOLUMEGAME", "", 0},
    /* 214 */ {0, 0, 0, 0, FmtInt, "EEPROM_VOLUMEATT", "", 0},
    /* 215 */ {0, 0, 0, 0, FmtInt, "EEPROM_TIXNOW1", "", 0},
    /* 216 */ {0, 0, 0, 0, FmtInt, "EEPROM_TIXNOW2", "", 0},
    /* 217 */ {0, 0, 0, 0, FmtInt, "EEPROM_TIXNOW3", "", 0},
    /* 218 */ {0, 0, 0, 0, FmtInt, "EEPROM_TIXNOW4", "", 0},
    /* 219 */ {0, 0, 0, 0, FmtInt, "EEPROM_TIXLATER1", "", 0},
    /* 220 */ {0, 0, 0, 0, FmtInt, "EEPROM_TIXLATER2", "", 0},
    /* 221 */ {0, 0, 0, 0, FmtInt, "EEPROM_TIXLATER3", "", 0},
    /* 222 */ {0, 0, 0, 0, FmtInt, "EEPROM_TIXLATER4", "", 0},
    /* 223 */ {0, 0, 0, 0, FmtInt, "EEPROM_IP12", "", 0},
    /* 224 */ {0, 0, 0, 0, FmtInt, "EEPROM_IP34", "", 0},
    /* 225 */ {0, 0, 0, 0, FmtInt, "EEPROM_COINMETER_1", "", 0},
    /* 226 */ {0, 0, 0, 0, FmtInt, "EEPROM_COINMETER_2", "", 0},
    /* 227 */ {0, 0, 0, 0, FmtInt, "EEPROM_COINMETER_3", "", 0},
    /* 228 */ {0, 0, 0, 0, FmtInt, "EEPROM_COINMETER_4", "", 0},
    /* 229 */ {0, 3700, 0, 0, FmtInt, "EEPROM_GUNCALIB0X", "", 0},
    /* 230 */ {0, 8100, 0, 0, FmtInt, "EEPROM_GUNCALIB0X2", "", 0},
    /* 231 */ {0, 4400, 0, 0, FmtInt, "EEPROM_GUNCALIB0Y", "", 0},
    /* 232 */ {0, 7500, 0, 0, FmtInt, "EEPROM_GUNCALIB0Y2", "", 0},
    /* 233 */ {0, 3700, 0, 0, FmtInt, "EEPROM_GUNCALIB1X", "", 0},
    /* 234 */ {0, 8100, 0, 0, FmtInt, "EEPROM_GUNCALIB1X2", "", 0},
    /* 235 */ {0, 4400, 0, 0, FmtInt, "EEPROM_GUNCALIB1Y", "", 0},
    /* 236 */ {0, 7500, 0, 0, FmtInt, "EEPROM_GUNCALIB1Y2", "", 0},
    /* 237 */ {0, 0, 0, 0, FmtInt, "EEPROM_CHECKSUM_END", "", 0},
    /* 238 */ {0, 0, 0, 0, FmtInt, "EEPROM_LAST", "Place holder for reset functions", 0},
};

// GLOBAL: ABH 0x9f9968
unsigned int g_crcTable[256] = {
    0x00000000u, 0x77073096u, 0xEE0E612Cu, 0x990951BAu, 0x076DC419u, 0x706AF48Fu,
    0xE963A535u, 0x9E6495A3u, 0x0EDB8832u, 0x79DCB8A4u, 0xE0D5E91Eu, 0x97D2D988u,
    0x09B64C2Bu, 0x7EB17CBDu, 0xE7B82D07u, 0x90BF1D91u, 0x1DB71064u, 0x6AB020F2u,
    0xF3B97148u, 0x84BE41DEu, 0x1ADAD47Du, 0x6DDDE4EBu, 0xF4D4B551u, 0x83D385C7u,
    0x136C9856u, 0x646BA8C0u, 0xFD62F97Au, 0x8A65C9ECu, 0x14015C4Fu, 0x63066CD9u,
    0xFA0F3D63u, 0x8D080DF5u, 0x3B6E20C8u, 0x4C69105Eu, 0xD56041E4u, 0xA2677172u,
    0x3C03E4D1u, 0x4B04D447u, 0xD20D85FDu, 0xA50AB56Bu, 0x35B5A8FAu, 0x42B2986Cu,
    0xDBBBC9D6u, 0xACBCF940u, 0x32D86CE3u, 0x45DF5C75u, 0xDCD60DCFu, 0xABD13D59u,
    0x26D930ACu, 0x51DE003Au, 0xC8D75180u, 0xBFD06116u, 0x21B4F4B5u, 0x56B3C423u,
    0xCFBA9599u, 0xB8BDA50Fu, 0x2802B89Eu, 0x5F058808u, 0xC60CD9B2u, 0xB10BE924u,
    0x2F6F7C87u, 0x58684C11u, 0xC1611DABu, 0xB6662D3Du, 0x76DC4190u, 0x01DB7106u,
    0x98D220BCu, 0xEFD5102Au, 0x71B18589u, 0x06B6B51Fu, 0x9FBFE4A5u, 0xE8B8D433u,
    0x7807C9A2u, 0x0F00F934u, 0x9609A88Eu, 0xE10E9818u, 0x7F6A0DBBu, 0x086D3D2Du,
    0x91646C97u, 0xE6635C01u, 0x6B6B51F4u, 0x1C6C6162u, 0x856530D8u, 0xF262004Eu,
    0x6C0695EDu, 0x1B01A57Bu, 0x8208F4C1u, 0xF50FC457u, 0x65B0D9C6u, 0x12B7E950u,
    0x8BBEB8EAu, 0xFCB9887Cu, 0x62DD1DDFu, 0x15DA2D49u, 0x8CD37CF3u, 0xFBD44C65u,
    0x4DB26158u, 0x3AB551CEu, 0xA3BC0074u, 0xD4BB30E2u, 0x4ADFA541u, 0x3DD895D7u,
    0xA4D1C46Du, 0xD3D6F4FBu, 0x4369E96Au, 0x346ED9FCu, 0xAD678846u, 0xDA60B8D0u,
    0x44042D73u, 0x33031DE5u, 0xAA0A4C5Fu, 0xDD0D7CC9u, 0x5005713Cu, 0x270241AAu,
    0xBE0B1010u, 0xC90C2086u, 0x5768B525u, 0x206F85B3u, 0xB966D409u, 0xCE61E49Fu,
    0x5EDEF90Eu, 0x29D9C998u, 0xB0D09822u, 0xC7D7A8B4u, 0x59B33D17u, 0x2EB40D81u,
    0xB7BD5C3Bu, 0xC0BA6CADu, 0xEDB88320u, 0x9ABFB3B6u, 0x03B6E20Cu, 0x74B1D29Au,
    0xEAD54739u, 0x9DD277AFu, 0x04DB2615u, 0x73DC1683u, 0xE3630B12u, 0x94643B84u,
    0x0D6D6A3Eu, 0x7A6A5AA8u, 0xE40ECF0Bu, 0x9309FF9Du, 0x0A00AE27u, 0x7D079EB1u,
    0xF00F9344u, 0x8708A3D2u, 0x1E01F268u, 0x6906C2FEu, 0xF762575Du, 0x806567CBu,
    0x196C3671u, 0x6E6B06E7u, 0xFED41B76u, 0x89D32BE0u, 0x10DA7A5Au, 0x67DD4ACCu,
    0xF9B9DF6Fu, 0x8EBEEFF9u, 0x17B7BE43u, 0x60B08ED5u, 0xD6D6A3E8u, 0xA1D1937Eu,
    0x38D8C2C4u, 0x4FDFF252u, 0xD1BB67F1u, 0xA6BC5767u, 0x3FB506DDu, 0x48B2364Bu,
    0xD80D2BDAu, 0xAF0A1B4Cu, 0x36034AF6u, 0x41047A60u, 0xDF60EFC3u, 0xA867DF55u,
    0x316E8EEFu, 0x4669BE79u, 0xCB61B38Cu, 0xBC66831Au, 0x256FD2A0u, 0x5268E236u,
    0xCC0C7795u, 0xBB0B4703u, 0x220216B9u, 0x5505262Fu, 0xC5BA3BBEu, 0xB2BD0B28u,
    0x2BB45A92u, 0x5CB36A04u, 0xC2D7FFA7u, 0xB5D0CF31u, 0x2CD99E8Bu, 0x5BDEAE1Du,
    0x9B64C2B0u, 0xEC63F226u, 0x756AA39Cu, 0x026D930Au, 0x9C0906A9u, 0xEB0E363Fu,
    0x72076785u, 0x05005713u, 0x95BF4A82u, 0xE2B87A14u, 0x7BB12BAEu, 0x0CB61B38u,
    0x92D28E9Bu, 0xE5D5BE0Du, 0x7CDCEFB7u, 0x0BDBDF21u, 0x86D3D2D4u, 0xF1D4E242u,
    0x68DDB3F8u, 0x1FDA836Eu, 0x81BE16CDu, 0xF6B9265Bu, 0x6FB077E1u, 0x18B74777u,
    0x88085AE6u, 0xFF0F6A70u, 0x66063BCAu, 0x11010B5Cu, 0x8F659EFFu, 0xF862AE69u,
    0x616BFFD3u, 0x166CCF45u, 0xA00AE278u, 0xD70DD2EEu, 0x4E048354u, 0x3903B3C2u,
    0xA7672661u, 0xD06016F7u, 0x4969474Du, 0x3E6E77DBu, 0xAED16A4Au, 0xD9D65ADCu,
    0x40DF0B66u, 0x37D83BF0u, 0xA9BCAE53u, 0xDEBB9EC5u, 0x47B2CF7Fu, 0x30B5FFE9u,
    0xBDBDF21Cu, 0xCABAC28Au, 0x53B39330u, 0x24B4A3A6u, 0xBAD03605u, 0xCDD70693u,
    0x54DE5729u, 0x23D967BFu, 0xB3667A2Eu, 0xC4614AB8u, 0x5D681B02u, 0x2A6F2B94u,
    0xB40BBE37u, 0xC30C8EA1u, 0x5A05DF1Bu, 0x2D02EF8Du,
};

/* Text returned by the formatters. */
// GLOBAL: ABH 0x6091b40
char g_settingText[0x120];

/* Values as written to the file. */
// GLOBAL: ABH 0x6091c60
int g_settingFile[NUM_SETTINGS];

/* File header; .dirty shares the record but is not part of what matters. */
// GLOBAL: ABH 0x6091a00
ADJHEADER g_adjHeader;

// FUNCTION: ABH 0x47fab0
char *FmtInt(SETTING *s)
{
    sprintf(g_settingText, "%d", s->value);
    return g_settingText;
}

// FUNCTION: ABH 0x47fb10
char *FmtIntOff(SETTING *s)
{
    int v;

    v = s->value;
    if (v == 0)
        strcpy(g_settingText, "OFF");
    else
        sprintf(g_settingText, "%d", v);
    return g_settingText;
}

// FUNCTION: ABH 0x47fba0
char *FmtNormalFlipped(SETTING *s)
{
    int v;

    v = s->value;
    switch (v) {
    case 0:
        strcpy(g_settingText, "NORMAL");
        break;
    default:
        strcpy(g_settingText, "FLIPPED");
        break;
    }
    return g_settingText;
}

// FUNCTION: ABH 0x47fc30
char *FmtColors(SETTING *s)
{
    int v;

    v = s->value;
    switch (v) {
    case 0:
        strcpy(g_settingText, "CLASSIC");
        break;
    case 1:
        strcpy(g_settingText, "BLUE/YELLOW");
        break;
    default:
        strcpy(g_settingText, "ORANGE/GREEN");
        break;
    }
    return g_settingText;
}

// FUNCTION: ABH 0x47fce0
char *FmtCoinMode(SETTING *s)
{
    int v;

    v = s->value;
    switch (v) {
    case 1:
        strcpy(g_settingText, "SWIPE CARD");
        break;
    case 2:
        strcpy(g_settingText, "INSERT KEY");
        break;
    case 3:
        strcpy(g_settingText, "INSERT CARD");
        break;
    default:
        strcpy(g_settingText, "INSERT COINS");
        break;
    }
    return g_settingText;
}

// FUNCTION: ABH 0x47fdb0
char *FmtHardware(SETTING *s)
{
    int v;

    v = s->value;
    switch (v) {
    case 3:
        strcpy(g_settingText, "ALIENS PROTO");
        break;
    case 2:
        strcpy(g_settingText, "GUNBLADE PROTO");
        break;
    case 1:
        strcpy(g_settingText, "GVR TEST FIXTURE");
        break;
    default:
        strcpy(g_settingText, "ALIENS PRODUCTION");
        break;
    }
    return g_settingText;
}

// FUNCTION: ABH 0x47fe80
char *FmtRevision(SETTING *s)
{
    int v;

    v = s->value;
    switch (v) {
    case 1:
        strcpy(g_settingText, "REVISION 2 - 2FF");
        break;
    default:
        strcpy(g_settingText, "REVISION 1 - 1FF");
        break;
    }
    return g_settingText;
}

// FUNCTION: ABH 0x47ff10
char *FmtLevels(SETTING *s)
{
    int v;

    v = s->value;
    if (v == 0)
        strcpy(g_settingText, "Full - 5 Levels");
    else
        strcpy(g_settingText, "Lite - 3 Levels");
    return g_settingText;
}

// FUNCTION: ABH 0x47ff90
char *FmtOnOff(SETTING *s)
{
    int v;

    v = s->value;
    if (v == 0)
        strcpy(g_settingText, "OFF");
    else
        strcpy(g_settingText, "ON");
    return g_settingText;
}

// FUNCTION: ABH 0x480010
char *FmtOnOffSome(SETTING *s)
{
    int v;

    v = s->value;
    switch (v) {
    case 0:
        strcpy(g_settingText, "OFF");
        break;
    case 1:
        strcpy(g_settingText, "ON");
        break;
    case 2:
        strcpy(g_settingText, "OCCASIONALLY");
        break;
    }
    return g_settingText;
}

/* Cents as dollars. */
// FUNCTION: ABH 0x4800d0
char *FmtMoney(SETTING *s)
{
    int dollars;
    int cents;
    int v;

    v = s->value;
    dollars = v / 100;
    cents = v % 100;
    sprintf(g_settingText, "$%d.%02d", dollars, cents);
    return g_settingText;
}

// FUNCTION: ABH 0x480160
char *FmtPercent(SETTING *s)
{
    int v;

    v = s->value;
    sprintf(g_settingText, "%d%%", v);
    return g_settingText;
}

/* Share of this setting in the sum with the next one (1P/2P time). */
// FUNCTION: ABH 0x4801d0
char *FmtRatioNext(SETTING *s)
{
    int v;
    int total;
    float pct;

    v = s->value;
    s++;
    total = v + s->value;
    if (total)
        pct = v * 100.0f / total;
    else
        pct = 0;
    sprintf(g_settingText, "%.1f%%", pct);
    return g_settingText;
}

/* The same with the previous setting. */
// FUNCTION: ABH 0x480280
char *FmtRatioPrev(SETTING *s)
{
    int v;
    int total;
    float pct;

    v = s->value;
    s--;
    total = v + s->value;
    if (total)
        pct = v * 100.0f / total;
    else
        pct = 0;
    sprintf(g_settingText, "%.1f%%", pct);
    return g_settingText;
}

/* Seconds as years, days and time of day. */
// FUNCTION: ABH 0x480330
char *FmtDuration(SETTING *s)
{
    int years;
    int days;
    int hours;
    int mins;
    int secs;
    int t;

    t = s->value;
    secs = t % 60;
    t /= 60;
    mins = t % 60;
    t /= 60;
    hours = t % 24;
    t /= 24;
    days = t % 365;
    t /= 365;
    years = t;
    sprintf(g_settingText, "%dY %dD %02d:%02d:%02d", years, days, hours, mins, secs);
    return g_settingText;
}

// FUNCTION: ABH 0x480440
char *FmtAvgTime(SETTING *s)
{
    int mins;
    int secs;
    int t;

    t = (int)s->avg;
    secs = t % 60;
    t /= 60;
    mins = t;
    sprintf(g_settingText, "%02d:%02d", mins, secs);
    return g_settingText;
}

// FUNCTION: ABH 0x4804e0
char *FmtTime(SETTING *s)
{
    int mins;
    int secs;
    int t;

    t = s->value;
    secs = t % 60;
    t /= 60;
    mins = t;
    sprintf(g_settingText, "%02d:%02d", mins, secs);
    return g_settingText;
}

// FUNCTION: ABH 0x480580
char *FmtAvgDecimal(SETTING *s)
{
    float f;
    int whole;
    int frac;

    f = s->avg;
    whole = (int)f;
    frac = (int)(f * 100.0f);
    frac %= 100;
    sprintf(g_settingText, "%d.%02d", whole, frac);
    return g_settingText;
}

// FUNCTION: ABH 0x480620
void SettingSet(int id, int value)
{
    if (g_settings[id].value == value)
        return;
    g_settings[id].value = value;
    g_adjHeader.dirty = 1;
}

// FUNCTION: ABH 0x480690
void SettingAdd(int id, int delta)
{
    int v;

    v = g_settings[id].value + delta;
    SettingSet(id, v);
}

// FUNCTION: ABH 0x480700
int SettingGet(int id)
{
    return g_settings[id].value;
}

/* Percentage settings as a factor. */
// FUNCTION: ABH 0x480740
float SettingGetF(int id)
{
    float f;

    return f = g_settings[id].value * 0.01f;
}

// FUNCTION: ABH 0x480790
int SettingSum(int first, int last)
{
    int sum;
    int i;

    sum = 0;
    for (i = first; i <= last; i++)
        sum += SettingGet(i);
    return sum;
}

// FUNCTION: ABH 0x480810
void SettingMax(int id, int value)
{
    int cur;

    cur = g_settings[id].value;
    if (value > cur)
        SettingSet(id, value);
}

/* Average of every setting over n games. */
// FUNCTION: ABH 0x480880
void SettingAverageAll(int n)
{
    float fn;
    float f;
    int i;
    SETTING *s;

    fn = (float)n;
    for (i = 0; i < SETTING_COUNT; i++) {
        s = &g_settings[i];
        f = (float)s->value;
        if (n == 0)
            s->avg = 0;
        else
            s->avg = f / fn;
    }
}

// FUNCTION: ABH 0x480920
void SettingAverage(int id, int n)
{
    float fn;
    float f;
    SETTING *s;

    fn = (float)n;
    s = &g_settings[id];
    f = (float)s->value;
    if (n == 0)
        s->avg = 0;
    else
        s->avg = f / fn;
}

/* Counts up time once per second and saves at most every 37 seconds when
 * only the clocks changed. */
// FUNCTION: ABH 0x4809a0
void AudUpdate(int frames)
{
    unsigned int d;
    int dirty;
    int saved;

    saved = 0;
    dirty = g_adjHeader.dirty;
    g_auditFrames += frames;
    while (g_auditFrames >= 60) {
        g_auditFrames -= 60;
        g_upSeconds++;
        SettingAdd(SET_UP_TIME, 1);
        if ((g_gameFlags & 1) && !g_unk7163904) {
            SettingAdd(SET_PLAY_TIME, 1);
            if (g_activePlayers == 2)
                SettingAdd(SET_2P_TIME, 1);
            else
                SettingAdd(SET_1P_TIME, 1);
        }
        d = g_upSeconds - g_lastSave;
        if (d >= 37) {
            g_lastSave = g_upSeconds;
            saved = 1;
        }
    }
    if (!saved)
        g_adjHeader.dirty = dirty;
    if (g_adjHeader.dirty)
        AudSave();
}

// FUNCTION: ABH 0x480b00
int AudInit(void)
{
    g_auditFrames = 0;
    g_upSeconds = 0;
    g_lastSave = 0;
    g_diskSerial = GetVolumeSerial();
    AudLoad();
    HiscoreLoad();
    return 0;
}

// FUNCTION: ABH 0x480b80
void AudFlush(void)
{
    AudSave();
}

// FUNCTION: ABH 0x480bc0
void SettingDefaults(int first, int last)
{
    int i;
    SETTING *s;

    DebugPrintf("vpAdjDefault: Restoring to defaults.\n");
    g_settingsReset = 1;
    for (i = first; i <= last; i++) {
        s = &g_settings[i];
        s->value = s->def;
    }
    g_adjHeader.dirty = 1;
}

// FUNCTION: ABH 0x480c70
int AudLoad(void)
{
    int i;
    unsigned int crc;
    char path[0x40];
    SETTING *s;

    strcpy(path, ADJ_FILE);
    if (AdjFileRead(path, &g_adjHeader, g_settingFile)) {
        DebugPrintf("AudLoadAllData: error, file %s, not read.\n", path);
        SettingDefaults(0, NUM_SETTINGS - 1);
        return -4;
    }
    crc = Crc32((unsigned char *)g_settingFile, g_adjHeader.size);
    if (crc != g_adjHeader.checksum) {
        DebugPrintf("AudLoadAllData: error, corrupt data in file %s.\n", path);
        SettingDefaults(0, NUM_SETTINGS - 1);
        return -5;
    }
    if (g_adjHeader.serial != g_diskSerial) {
        DebugPrintf("AudLoadAllData: error, serial numbers do not match %s.\n", path);
        SettingDefaults(0, NUM_SETTINGS - 1);
        return -6;
    }
    for (i = 0; i < SETTING_COUNT; i++) {
        s = &g_settings[i];
        s->value = g_settingFile[i];
    }
    return 0;
}

/* Up to five tries. */
// FUNCTION: ABH 0x480df0
int AudSave(void)
{
    int r;
    int i;
    SETTING *s;

    r = 0;
    g_adjHeader.size = ADJ_SIZE;
    g_adjHeader.serial = g_diskSerial;
    g_adjHeader.magic = ADJ_MAGIC;
    g_adjHeader.dirty = 0;
    for (i = 0; i < SETTING_COUNT; i++) {
        s = &g_settings[i];
        g_settingFile[i] = s->value;
    }
    g_adjHeader.checksum = Crc32((unsigned char *)g_settingFile, g_adjHeader.size);
    for (i = 0; i < 5; i++) {
        r = AdjFileWrite(ADJ_FILE, &g_adjHeader, g_settingFile);
        if (!r)
            return r;
    }
    return r;
}

// FUNCTION: ABH 0x480f20
int AdjFileRead(char *path, ADJHEADER *h, void *data)
{
    int r;
    FILE *fp;
    int n;
    int extra;

    r = 0;
    fp = fopen(path, "rb");
    if (!fp) {
        DebugPrintf("vpAdjFileRead: error opening file %s\n", path);
        return -7;
    }
    n = fread(h, sizeof(ADJHEADER), 1, fp);
    if (n != 1 || h->magic != ADJ_MAGIC) {
        fclose(fp);
        DebugPrintf("vpAdjFileRead: error reading header from file %s\n", path);
        return -4;
    }
    if (h->size != ADJ_SIZE) {
        fclose(fp);
        DebugPrintf("vpAdjFileRead: eSize of file incorrect %s\n", path);
        return -4;
    }
    n = fread(data, 1, h->size, fp);
    if (n != h->size) {
        fclose(fp);
        DebugPrintf("vpAdjFileRead: error reading data from file %s\n", path);
        return -4;
    }
    n = fread(&extra, 1, 4, fp);
    if (n != 0) {
        fclose(fp);
        DebugPrintf("vpAdjFileRead: data size does not match%s\n", path);
        return -4;
    }
    fclose(fp);
    return r;
}

// FUNCTION: ABH 0x481110
int AdjFileWrite(char *path, ADJHEADER *h, void *data)
{
    int r;
    FILE *fp;
    int n;

    r = 0;
    fp = fopen(path, "wb");
    if (!fp) {
        DebugPrintf("vpAdjFileWrite: error opening file %s.\n", path);
        return -7;
    }
    n = fwrite(h, 1, sizeof(ADJHEADER), fp);
    if (n != sizeof(ADJHEADER)) {
        fclose(fp);
        DebugPrintf("vpAdjFileWrite: error writing header to file %s.\n", path);
        return -8;
    }
    n = fwrite(data, 1, h->size, fp);
    if (n != h->size) {
        fclose(fp);
        DebugPrintf("vpAdjFileWrite: error writing data to file %s.\n", path);
        return -8;
    }
    fclose(fp);
    return r;
}

/* Clears the ticket counters. */
// FUNCTION: ABH 0x481260
void AudClearTickets(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        SettingSet(i + SET_EEPROM_TIXNOW1, 0);
        SettingSet(i + SET_EEPROM_TIXLATER1, 0);
        SettingSet(i + SET_TICKET_ERROR_1, 0);
    }
    Unk47FA80();
}

/* Credits left in the machine at power-up are booked as unspent. */
// FUNCTION: ABH 0x481300
void AudClearCredits(void)
{
    int i;
    int v;

    for (i = 0; i < 4; i++) {
        v = SettingGet(i + SET_EEPROM_CREDITS_1);
        if (v) {
            SettingSet(i + SET_EEPROM_CREDITS_1, 0);
            SettingAdd(SET_UNSPENT_CREDITS, v);
        }
    }
    g_unk7163A34 = 0;
    g_unk7163A38 = 0;
    g_unk7163A3C = 0;
    g_unk7163A40 = 0;
}

// FUNCTION: ABH 0x4813d0
void AudReset(int mask)
{
    if (mask & 0x10)
        HiscoreReset();
    if (mask & 8)
        SettingDefaults(SET_ADJ_FIRST, SET_ADJ_LAST);
    if (mask & 4)
        SettingDefaults(SET_AUD_FIRST, SET_AUD_LAST);
    if (mask & 1)
        AudClearCredits();
    if (mask & 2)
        AudClearTickets();
}

// FUNCTION: ABH 0x481480
void AudPlayerStart(int player)
{
    SettingAdd(player + SET_PLAYER_1_STARTS, 1);
}

/* A player's game ended: continues used and time played. */
// FUNCTION: ABH 0x4814d0
void AudPlayerFinish(int player)
{
    PLAYER *p;
    int secs;
    int bucket;

    p = &g_players[player];
    SettingAdd(player + SET_PLAYER_1_FINISHES, 1);
    if (p->credits >= 20)
        SettingAdd(SET_CONTINUE_OVER_19, 1);
    else
        SettingAdd(p->credits + SET_INITIAL_STARTS, 1);
    secs = p->stats[0] / 60;
    if (secs > 600) {
        SettingAdd(SET_TIME_OVER_10_00, 1);
    } else {
        bucket = secs / 20;
        SettingAdd(bucket + SET_TIME_0_20, 1);
    }
    if (p->credits == 0)
        SettingAdd(SET_INITIAL_START_AVG_TIME, secs);
    else
        SettingAdd(SET_CONTINUE_START_AVG_TIME, secs);
}

/* Adds a player's statistics to the audits. AMMO COLLECTED is counted
 * twice. */
// FUNCTION: ABH 0x481610
void AudPlayerStats(int player)
{
    PLAYER *p;
    int *st;

    p = &g_players[player];
    StatsAdd(p->stats, p->statsSession);
    st = p->statsSession;
    SettingAdd(SET_SHOTS, st[3]);
    SettingAdd(SET_HITS, st[4]);
    SettingAdd(SET_ROCKETS_SHOT, st[6]);
    SettingAdd(SET_GRENADES_SHOT, st[5]);
    SettingAdd(SET_FLAME_SHOT, st[7]);
    SettingAdd(SET_AMMO_COLLECTED, st[13]);
    SettingAdd(SET_TIME_W_M41A, st[2] / 60);
    SettingAdd(SET_TIME_W_9MM, st[1] / 60);
    SettingAdd(SET_AMMO_COLLECTED, st[13]);
    SettingAdd(SET_GRENADES_COLLECTED, st[14]);
    SettingAdd(SET_ROCKETS_COLLECTED, st[15]);
    SettingAdd(SET_FLAME_COLLECTED, st[16]);
    SettingAdd(SET_HEALTH_COLLECTED, st[17]);
    SettingAdd(SET_MARINES_SHOT, st[8]);
    SettingAdd(SET_MARINE_WARNING, st[9]);
    SettingAdd(SET_AMMO_WARNING, st[10]);
    SettingAdd(SET_GRENADE_WARNING, st[11]);
    SettingAdd(SET_FLAME_WARNING, st[12]);
    SettingAdd(SET_AVERAGE_SCORE, p->score);
    SettingMax(SET_HIGH_SCORE, p->score);
}

// FUNCTION: ABH 0x481840
void Unk481840(void)
{
}

// FUNCTION: ABH 0x481870
unsigned int Crc32(unsigned char *p, int len)
{
    int i;
    unsigned int crc;

    crc = 0xFFFFFFFF;
    for (i = 0; i < len; i++) {
        crc = ((crc >> 8) & 0x00FFFFFF) ^ g_crcTable[(crc ^ *p) & 0xFF];
        p++;
    }
    return crc ^ 0xFFFFFFFF;
}
