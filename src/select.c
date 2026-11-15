/*
 * select.c - level select screen: four level buttons that fade in, light
 * up under a gun and blink when shot, and a countdown that picks a level
 * when nobody chooses.
 */
#include "abh.h"
#include <stdio.h>

// GLOBAL: ABH 0x9ea690
IMAGE g_selectImages[13] = {
    { 0, 0, 430.0f, 94.0f, 0, 93.0f, 215.0f, 47.0f, 0.000488f, 0.908691f, 0.419434f, 0.817871f },
    { 370.0f, 11.0f, 430.0f, 94.0f, 0, 187.0f, 215.0f, 47.0f, 0.000488f, 0.816895f, 0.419434f, 0.726074f },
    { 9.0f, 361.0f, 428.0f, 92.0f, 430.0f, 281.0f, 214.0f, 46.0f, 0.42041f, 0.725098f, 0.837402f, 0.63623f },
    { 370.0f, 273.0f, 430.0f, 94.0f, 0, 281.0f, 215.0f, 47.0f, 0.000488f, 0.725098f, 0.419434f, 0.634277f },
    { 0, 124.0f, 430.0f, 94.0f, 0, 375.0f, 215.0f, 47.0f, 0.000488f, 0.633301f, 0.419434f, 0.54248f },
    { 370.0f, 132.0f, 430.0f, 94.0f, 0, 469.0f, 215.0f, 47.0f, 0.000488f, 0.541504f, 0.419434f, 0.450684f },
    { 0, 220.0f, 430.0f, 94.0f, 0, 563.0f, 215.0f, 47.0f, 0.000488f, 0.449707f, 0.419434f, 0.358887f },
    { 370.0f, 231.0f, 430.0f, 94.0f, 0, 657.0f, 215.0f, 47.0f, 0.000488f, 0.35791f, 0.419434f, 0.26709f },
    { 370.0f, 350.0f, 430.0f, 94.0f, 0, 751.0f, 215.0f, 47.0f, 0.000488f, 0.266113f, 0.419434f, 0.175293f },
    { 370.0f, 454.0f, 430.0f, 94.0f, 0, 845.0f, 215.0f, 47.0f, 0.000488f, 0.174316f, 0.419434f, 0.083496f },
    { 21.0f, 315.0f, 430.0f, 94.0f, 430.0f, 93.0f, 215.0f, 47.0f, 0.42041f, 0.908691f, 0.839355f, 0.817871f },
    { 5.0f, 448.0f, 430.0f, 94.0f, 430.0f, 187.0f, 215.0f, 47.0f, 0.42041f, 0.816895f, 0.839355f, 0.726074f },
    { 0, 92.0f, 560.0f, 93.0f, 0, 0, 274.5f, 46.5f, 0.000488f, 0.999512f, 0.546387f, 0.909668f },
};

// GLOBAL: ABH 0x9ea900
SELECT g_select[4] = {
    { 1, 400.0f, 198.0f, 0, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0 },
    { 4, 400.0f, 416.0f, 6, 8, 7, 1, 0, 0, 0, 0, 0, 0, 0 },
    { 2, 400.0f, 307.0f, 3, 5, 4, 1, 0, 0, 0, 0, 0, 0, 0 },
    { 8, 400.0f, 525.0f, 9, 11, 10, 1, 0, 0, 0, 0, 0, 0, 0 },
};

#define NUM_SELECT (sizeof(g_select) / sizeof(g_select[0]))

// FUNCTION: ABH 0x46dc10
void SelectStart(void)
{
    SELECT *s;
    int i;

    SoundStopAll();
    g_selectShown = 0;
    g_selectChosen = 0;
    SoundPlay3D(0x40, 0xb, 0, 1.0f, 1.0f, g_listenerPos);
    if (g_levelsDone == 0xf) {
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].state == PLAYER_JOINED)
                PlayerSetPlaying(&g_players[i]);
        }
        LevelStart(0x10);
        return;
    }
    if (g_levelsDone == 0x1f) {
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].state == PLAYER_PLAYING) {
                AudPlayerStats(i);
                AudPlayerFinish(i);
            }
            PlayerSetGameOver(&g_players[i]);
        }
        SettingAdd(SET_GAME_COMPLETED, 1);
        Unk496840(0x80);
        return;
    }
    if (SettingGet(SET_GAME_VERSION)) {
        g_levelsDone |= 0xc;
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].state == PLAYER_JOINED)
                PlayerSetPlaying(&g_players[i]);
        }
        if (!(g_levelsDone & 1))
            LevelStart(1);
        else if (!(g_levelsDone & 2))
            LevelStart(2);
    } else if (SettingGet(SET_SELECT_SCREEN)) {
        AviSelect(2);
        TexReload("selectscreen.tga", 0x381);
        GameSetState(0x4000);
    } else {
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].state == PLAYER_JOINED)
                PlayerSetPlaying(&g_players[i]);
        }
        if (!(g_levelsDone & 1))
            LevelStart(1);
        else if (!(g_levelsDone & 2))
            LevelStart(2);
        else if (!(g_levelsDone & 4))
            LevelStart(4);
        else
            LevelStart(8);
    }
    for (i = 0; i < NUM_SELECT; i++) {
        s = &g_select[i];
        s->alpha = 0;
        s->step = 15;
        s->pulse = 0;
        s->pulseStep = 20;
        s->pulseDir = 0;
        s->state = 0;
    }
    g_selectIndex = -1;
}

// FUNCTION: ABH 0x46e010
void SelectDefault(void)
{
    if (!(g_levelsDone & 1))
        LevelStart(1);
    else if (!(g_levelsDone & 2))
        LevelStart(2);
    else if (!(g_levelsDone & 4))
        LevelStart(4);
    else
        LevelStart(8);
}

// FUNCTION: ABH 0x46e0b0
void SelectReset(void)
{
    int i;
    SELECT *s;

    AviAdvance();
    AviDraw(1);
    for (i = 0; i < NUM_SELECT; i++) {
        s = &g_select[i];
        s->hover = 0;
    }
}

// FUNCTION: ABH 0x46e140
void SelectDrawImage(int img, float x, float y, unsigned int color)
{
    IMAGE *e;

    e = &g_selectImages[img];
    DrawImageColor(0x381, x - e->ox, y - e->oy, e->u0, e->v0,
              x - e->ox + e->w, y - e->oy + e->h, e->u1, e->v1, color);
}

// FUNCTION: ABH 0x46e220
void SelectDraw(void)
{
    int i;
    SELECT *s;
    PLAYER *p;
    int secs;
    int t;
    int n;
    unsigned int c;

    c = 0xffffffff;
    SelectDrawImage(12, 400.0f, 100.0f, c);
    t = 900 - g_unk7162424;
    t *= 2;
    if (g_selectChosen) {
        if (g_selectIndex < 0) {
            SelectDefault();
            return;
        }
        s = &g_select[g_selectIndex];
        SelectDrawImage(s->imgSel, s->x, s->y, c);
        LevelStart(s->level);
    } else if (g_selectIndex > -1 && !g_selectChosen) {
        n = 0;
        for (i = 0; i < NUM_SELECT; i++) {
            s = &g_select[i];
            if (g_selectIndex == i) {
                c = 0xffffffff;
                if (!(g_unk7162424 % 4))
                    s->pulseDir++;
                if (s->pulseDir % 2)
                    SelectDrawImage(s->imgSel, s->x, s->y, c);
                if (s->pulseDir > 8)
                    g_selectChosen = 1;
            } else {
                s->step = 7;
                s->alpha -= s->step;
                if (s->alpha < s->step) {
                    s->alpha = 0;
                    n++;
                }
                c = s->alpha;
                c <<= 24;
                c |= 0xffffff;
                if (g_levelsDone & s->level)
                    SelectDrawImage(s->imgDone, s->x, s->y, c);
                else
                    SelectDrawImage(s->img, s->x, s->y, c);
            }
        }
    } else if (!g_selectShown) {
        for (i = 0; i < NUM_SELECT; i++) {
            s = &g_select[i];
            if (g_unk7162424 > i * 5) {
                switch (s->state) {
                case 0:
                    if (!s->alpha)
                        SoundPlay3D(0x17, -1, 0, 1.0f, 1.0f, g_listenerPos);
                    s->step = 100;
                    s->alpha += s->step;
                    if (s->alpha > 255) {
                        s->alpha = 255;
                        s->state++;
                    }
                    break;
                case 1:
                    s->step = 60;
                    s->alpha -= s->step;
                    if (s->alpha < 160)
                        s->state++;
                    break;
                case 2:
                    s->step = 100;
                    s->alpha += s->step;
                    if (s->alpha > 255) {
                        s->alpha = 255;
                        s->state++;
                    }
                    break;
                case 3:
                    s->step = 40;
                    s->alpha -= s->step;
                    if (s->alpha < 210)
                        s->state++;
                    break;
                case 4:
                    s->step = 10;
                    s->alpha += s->step;
                    if (s->alpha > 255) {
                        s->alpha = 255;
                        s->state++;
                    }
                    break;
                default:
                    s->alpha = 255;
                    break;
                }
            }
            c = s->alpha;
            c <<= 24;
            c |= 0xffffff;
            if (i == 3 && s->state >= 5)
                g_selectShown = 1;
            if (g_levelsDone & s->level)
                SelectDrawImage(s->imgDone, s->x, s->y, c);
            else
                SelectDrawImage(s->img, s->x, s->y, c);
        }
    } else {
        for (i = 0; i < NUM_SELECT; i++) {
            s = &g_select[i];
            c = s->alpha;
            c <<= 24;
            c |= 0xffffff;
            if (g_levelsDone & s->level)
                SelectDrawImage(s->imgDone, s->x, s->y, c);
            else
                SelectDrawImage(s->img, s->x, s->y, c);
            if (s->hover) {
                if (s->pulseDir)
                    s->pulse -= s->pulseStep;
                else
                    s->pulse += s->pulseStep;
                if (s->pulse < s->pulseStep) {
                    s->pulse = 0;
                    s->pulseDir = 0;
                } else if (s->pulse >= 255.0f) {
                    s->pulse = 255;
                    s->pulseDir = 1;
                }
                c = s->pulse;
                c <<= 24;
                c |= 0xffffff;
                SelectDrawImage(s->imgSel, s->x, s->y, c);
            }
        }
        for (i = 0; i < g_numPlayers; i++) {
            p = &g_players[i];
            if (p->state == PLAYER_PLAYING)
                SpriteDrawColor(1, p->cursor.x, p->cursor.y, p->color3);
        }
        secs = t / 60 + 1;
        sprintf(g_tmpStr, "%d", secs);
        if (secs <= 5) {
            if (!(t % 60))
                SoundPlay3D(8, -1, 0, 1.0f, 1.0f, g_listenerPos);
            TextColor(0xff0000ff);
        }
        TextDraw(TEXT_CENTER | 8, g_tmpStr, 716.0f, 530.0f);
        TextColor(0xffffffff);
    }
}

// FUNCTION: ABH 0x46eb10
void SelectCheck(PLAYER *p)
{
    INPUT_STATE *in;
    int i;
    int hit;
    SELECT *s;
    float x0;
    float x1;
    float y0;
    float y1;

    in = p->control;
    p->cursor.x = 400.0f * in->aimX + 400.0f;
    p->cursor.y = 300.0f * in->aimY + 300.0f;
    if (p->cursor.y > 600.0f)
        p->cursor.y = 600.0f;
    hit = 0;
    if (!g_selectShown)
        return;
    if (g_selectIndex > -1)
        return;
    for (i = 0; i < NUM_SELECT; i++) {
        s = &g_select[i];
        if (s->enabled) {
            x0 = s->x - 210.0f;
            x1 = s->x + 210.0f;
            y0 = s->y - 45.0f;
            y1 = s->y + 45.0f;
            if (x0 < p->cursor.x && p->cursor.x <= x1
                && y0 < p->cursor.y && p->cursor.y <= y1) {
                if (!p->unk0BC) {
                    SoundPlay3D(0xd, -1, 0, 1.0f, 1.0f, g_listenerPos);
                    p->unk0BC = 1;
                }
                s->hover = 1;
                hit = 1;
                if (p->control->pressed[0] & 0x10) {
                    SoundPlay3D(Unk4977F0(5) + 0x1b, -1, 0, 1.0f, 1.0f, g_listenerPos);
                    g_selectIndex = i;
                    s->pulseDir = 0;
                }
            }
        }
    }
    if (!hit)
        p->unk0BC = 0;
}
