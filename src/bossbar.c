/*
 * bossbar.c - boss health bars at the top of the screen (health, and for
 * some bosses an armour bar with a lagging trail) and the volume bar.
 *
 * Original object boundaries: functions 0x47F2C0..0x47FAA1, data
 * 0x9F2620..0x9F286F.
 */
#include "abh.h"

// GLOBAL: ABH 0x9f2620
BOSSBAR g_bossBars[4] = {
    { "SAT-COM TOWERS", 1, 0x26 },
    { "LOADER", 1, 0x2E },
    { "POUGH", 1, 0x32 },
    { "QUEEN", 1, 0x31 },
};

/* The armour trail jumps back to full. */
// FUNCTION: ABH 0x47f2c0
void BossBarResetTrail(int bar, float health, float armor)
{
    BOSSBAR *b;

    b = &g_bossBars[bar];
    b->trail = 1.0f;
}

// FUNCTION: ABH 0x47f320
void BossBarHold(void)
{
    BOSSBAR *b = &g_bossBars[0];

    b->hold = 15.0f;
}

/* Health bar with the boss icon; below it the armour bar (unless flags
   bit 0), whose trail shrinks 0.002 a frame down to the armour value.
   The icon under it is the boss's own (bars 1..3) or, for the towers,
   one of three chosen by flags 0x10 / 0x100. */
// FUNCTION: ABH 0x47f370
void BossBarDraw(int bar, float health, float armor, int flags, float unused)
{
    BOSSBAR *b;
    int icon;

    b = &g_bossBars[bar];
    SetOrtho();
    b->x0 = 250.0f;
    b->y0 = 25.0f;
    b->x1 = b->x0 + 300.0f;
    b->y1 = b->y0 + 16.0f;
    b->border = 1.0f;
    b->fillX0 = b->x0 + b->border;
    b->fillY0 = b->y0 + b->border;
    b->fillX1 = b->x1 - b->border;
    b->fillY1 = b->y1 - b->border;
    b->fillW = b->fillX1 - b->fillX0;
    b->fillW = health * b->fillW;
    b->drop = 20.0f;
    DrawBorderRect(b->x0, b->y0, b->x1, b->y1, 0xFFFFFF, 0xFF000000, b->border);
    DrawRect(b->fillX0, b->fillY0, b->fillX0 + b->fillW, b->fillY1, 0xFF0000FF);
    SpriteDrawDir(b->icon, 400.0f, 16.0f, 0xFFFFFFFF, 1.0f);

    b->x0 = 275.0f;
    b->y0 = 25.0f;
    b->x1 = b->x0 + 250.0f;
    b->y1 = b->y0 + 12.0f;
    b->border = 1.0f;
    b->fillX0 = b->x0 + b->border;
    b->fillY0 = b->y0 + b->border;
    b->fillX1 = b->x1 - b->border;
    b->fillY1 = b->y1 - b->border;
    b->fillW = b->fillX1 - b->fillX0;
    if (b->hold != 0.0f)
        b->hold -= 1.0f;
    if (b->armored && !(flags & 1)) {
        if (b->hold == 0.0f) {
            b->trail -= 0.002f;
            if (b->trail < armor)
                b->trail = armor;
        }
        b->fillW = b->fillX1 - b->fillX0;
        b->fillW = armor * b->fillW;
        b->trailW = b->fillX1 - b->fillX0;
        b->trailW = b->trailW * b->trail;
        DrawBorderRect(b->x0, b->y0 + b->drop, b->x1, b->y1 + b->drop,
                  0xFFFFFF, 0xFF000000, b->border);
        DrawRect(b->fillX0, b->fillY0 + b->drop, b->fillX0 + b->fillW,
                  b->fillY1 + b->drop, 0xFF2D5D94);
        DrawRect(b->fillX0 + b->fillW, b->fillY0 + b->drop, b->fillX0 + b->trailW,
                  b->fillY1 + b->drop, 0xFF00FFFF);
        if (bar) {
            SpriteDrawDir(0x2D, 400.0f, 66.0f, 0xFFFFFFFF, 1.0f);
        } else {
            if (flags & 0x10)
                icon = 0;
            else if (flags & 0x100)
                icon = 1;
            else
                icon = 2;
            SpriteDrawDir(icon + 0x23, 400.0f, 66.0f, 0xFFFFFFFF, 1.0f);
        }
    }
    SetPerspective();
}

/* Game volume bar, shown for a while after the volume changes. */
// FUNCTION: ABH 0x47f8d0
void VolumeBarDraw(void)
{
    float vol;
    int x0;
    int y0;
    int x1;
    int y1;
    int w;

    if (g_volumeShow) {
        g_volumeShow--;
        x0 = 200;
        y0 = 525;
        x1 = x0 + 400;
        y1 = y0 + 20;
        vol = g_gameVolume;
        DrawBorderRect((float)x0, (float)y0, (float)x1, (float)y1, 0xFF00, 0xFF000000, 1.0f);
        w = x1 - x0;
        w = w * vol;
        if (vol > 0.0f)
            DrawRect((float)(x0 + 1), (float)(y0 + 1), (float)(x0 + w - 1),
                      (float)(y1 - 1), 0xFFFF0000);
        sprintf(g_tmpStr, "VOLUME %.00f", vol * 100.0f);
        TextDraw(TEXT_CENTER, g_tmpStr, 400.0f, (float)y0);
    }
}

// FUNCTION: ABH 0x47fa80
void Unk47FA80(void)
{
}