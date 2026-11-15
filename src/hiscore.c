/*
 * hiscore.c - the high score tables: five categories of ten entries, the
 * attract mode pages showing them, checking both players against them at
 * the end of a game, entering initials with the gun and the hstd.dat file.
 *
 * Original object boundaries: functions 0x43EFD0..0x440F3F, strings from
 * 0x511EBC, .data 0x9B2370..0x9B25B7, bss 0x694238C..0x69423A7. The table
 * block itself (g_hstd, 0x7163A44) sits in the game block.
 */
#include "abh.h"

#define HS_CATS (sizeof(g_hsCats) / sizeof(g_hsCats[0]))

// GLOBAL: ABH 0x9b2370
HSCAT g_hsCats[5] = {
    { 0, "MOST POINTS", 10, 30 },
    { 1, "FASTEST MISSION TIME", 50, 250 },
    { 2, "HIGHEST BODY COUNT", 200, 400 },
    { 3, "MOST DAMAGE", 200, 400 },
    { 4, "BISHOP OF BATTLE=" },
};

/* Initials that are replaced with "GVR". */
// GLOBAL: ABH 0x9b253c
char *g_hsBad[3] = { "FUK", "FUC", "ASS" };

/* The letter grid on the initials screen, 8 per row; 1 is DEL, 2 END. */
// GLOBAL: ABH 0x9b2548
char g_hsLetters[32] = "ABCDEFGHIJKLMNOPQRSTU\1VWXYZ\2";

// GLOBAL: ABH 0x9b2568
char *g_hsPlaces[10] = {
    "1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH", "9TH", "10TH",
};

/* Initials of the default tables. */
// GLOBAL: ABH 0x9b2590
char g_hsDefNames[10][4] = {
    "SAM", "DIO", "JAY", "POW", "JIM", "ERC", "DVS", "JEF", "ROY", "CBY",
};

/* Frames left to enter the initials. */
// GLOBAL: ABH 0x694238c
int g_hsTimer;

/* Letter of the initials being entered, 3 = on END. */
// GLOBAL: ABH 0x6942390
int g_hsCursor;

/* Category and place being entered. */
// GLOBAL: ABH 0x6942394
int g_hsCat;

// GLOBAL: ABH 0x6942398
int *g_hsRank;

/* Player entering initials, 0 when done. */
// GLOBAL: ABH 0x69423a0
PLAYER *g_hsPlayer;

/* Category shown by the attract page. */
// GLOBAL: ABH 0x69423a4
unsigned int g_hsPage;

// FUNCTION: ABH 0x43efd0
void HsCensor(char *name)
{
    int i;

    for (i = 0; i < sizeof(g_hsBad) / sizeof(g_hsBad[0]); i++) {
        if (!strcmp(name, g_hsBad[i]))
            strcpy(name, "GVR");
    }
}

// FUNCTION: ABH 0x43f070
void HsNextPage(void)
{
    g_hsPage++;
    g_hsPage %= 5;
}

/* Attract mode page: one category's table, or the three big initials of
 * the "BISHOP OF BATTLE". Places just reached are highlighted. */
// FUNCTION: ABH 0x43f0d0
void HsDrawPage(void)
{
    int page;
    HSCAT *c;
    HSENTRY *tab;
    int n;
    int t;
    IMAGE *img = &g_statsBack;
    float x;
    float lineH;
    float y;
    float y2;
    int line;
    int i;
    char style[16];

    page = g_hsPage;
    c = &g_hsCats[page];
    tab = g_hstd.scores[c->table];
    DrawImage(0x381, -img->ox, -img->oy, img->u0, img->v0,
              -img->ox + img->w, -img->oy + img->h, img->u1, img->v1);
    if (page == 4) {
        TextDraw(TEXT_CENTER | 8, c->title, 400.0f, 100.0f);
        for (i = 0; i < 3; i++)
            TextGlyphCentered(8, tab->name[i], (i - 1) * 180 + 400, 330.0f, 4.0f, g_unk7163818);
    } else {
        x = 40.0f;
        y = 40.0f;
        lineH = 40.0f;
        TextDraw(TEXT_CENTER | 8, c->title, 400.0f, y);
        y += lineH * 1.5f;
        t = g_unk7162424;
        line = 0;
        y2 = y;
        for (i = 0; i < 10; i++) {
            if (c->shown[0] == i)
                strcpy(style, "cif");
            else if (c->shown[1] == i)
                strcpy(style, "cjf");
            else
                strcpy(style, "cf");
            n = t - line * 10;
            line++;
            sprintf(g_tmpStr, "%s%s", style, tab[i].name);
            TextDrawMarkup(g_tmpStr, n, 150.0f, y2);
            sprintf(g_tmpStr, "%s%d", style, tab[i].score);
            if (c->table == 1)
                sprintf(g_tmpStr, "%s%d:%02d", style, tab[i].score / 60 / 60,
                        tab[i].score / 60 % 60);
            TextDrawMarkup(g_tmpStr, n, 500.0f, y2);
            y2 += lineH;
        }
    }
}

/* Inserts score into a table where higher is better; returns the place or
 * -1. Idle players never place. */
// FUNCTION: ABH 0x43f470
int HsInsertHigh(HSENTRY *tab, PLAYER *p, int score)
{
    int i;
    int rank = -1;

    if (p->state == PLAYER_IDLE)
        return rank;
    for (i = 0; i < 10; i++) {
        if (score >= tab[i].score) {
            rank = i;
            break;
        }
    }
    if (rank >= 0) {
        for (i = 9; i > rank; i--)
            memcpy(&tab[i], &tab[i - 1], sizeof(HSENTRY));
        tab[rank].score = score;
    }
    return rank;
}

/* Same where lower is better (mission time). */
// FUNCTION: ABH 0x43f570
int HsInsertLow(HSENTRY *tab, PLAYER *p, int score)
{
    int i;
    int rank = -1;

    if (p->state == PLAYER_IDLE)
        return rank;
    for (i = 0; i < 10; i++) {
        if (score <= tab[i].score) {
            rank = i;
            break;
        }
    }
    if (rank >= 0) {
        for (i = 9; i > rank; i--)
            memcpy(&tab[i], &tab[i - 1], sizeof(HSENTRY));
        tab[rank].score = score;
    }
    return rank;
}

/* Enters both players into category c, the better one first; returns
 * nonzero if either placed. The "BISHOP OF BATTLE" is a 1 in 100 draw. */
// FUNCTION: ABH 0x43f670
int HsQualify(HSCAT *c, PLAYER *p1, PLAYER *p2)
{
    int unused = 0;
    int r;

    switch (c->table) {
    case 0:
        if (p1->score >= p2->score) {
            c->rank[0] = HsInsertHigh(g_hstd.scores[c->table], p1, p1->score);
            c->rank[1] = HsInsertHigh(g_hstd.scores[c->table], p2, p2->score);
        } else {
            c->rank[1] = HsInsertHigh(g_hstd.scores[c->table], p2, p2->score);
            c->rank[0] = HsInsertHigh(g_hstd.scores[c->table], p1, p1->score);
        }
        break;
    case 1:
        if (g_levelsDone == 0x1F) {
            if (p1->missionTime <= p2->missionTime) {
                if (p1->levels == 0x1F)
                    c->rank[0] = HsInsertLow(g_hstd.scores[c->table], p1, p1->missionTime);
                if (p2->levels == 0x1F)
                    c->rank[1] = HsInsertLow(g_hstd.scores[c->table], p2, p2->missionTime);
            } else {
                if (p2->levels == 0x1F)
                    c->rank[1] = HsInsertLow(g_hstd.scores[c->table], p2, p2->missionTime);
                if (p1->levels == 0x1F)
                    c->rank[0] = HsInsertLow(g_hstd.scores[c->table], p1, p1->missionTime);
            }
        }
        break;
    case 2:
        if (p1->kills >= p2->kills) {
            c->rank[0] = HsInsertHigh(g_hstd.scores[c->table], p1, p1->kills);
            c->rank[1] = HsInsertHigh(g_hstd.scores[c->table], p2, p2->kills);
        } else {
            c->rank[1] = HsInsertHigh(g_hstd.scores[c->table], p2, p2->kills);
            c->rank[0] = HsInsertHigh(g_hstd.scores[c->table], p1, p1->kills);
        }
        break;
    case 3:
        if (p1->damage >= p2->damage) {
            c->rank[0] = HsInsertHigh(g_hstd.scores[c->table], p1, p1->damage);
            c->rank[1] = HsInsertHigh(g_hstd.scores[c->table], p2, p2->damage);
        } else {
            c->rank[1] = HsInsertHigh(g_hstd.scores[c->table], p2, p2->damage);
            c->rank[0] = HsInsertHigh(g_hstd.scores[c->table], p1, p1->damage);
        }
        break;
    case 4:
        c->rank[0] = -1;
        c->rank[1] = -1;
        r = rand() % 100;
        if (r == 43) {
            if (p2->state != PLAYER_IDLE)
                c->rank[1] = 0;
            else if (p1->state != PLAYER_IDLE)
                c->rank[0] = 0;
        }
        break;
    }
    if (c->rank[0] >= 0 || c->rank[1] >= 0)
        return 1;
    return 0;
}

/* End of a game: enters both players everywhere; returns how many
 * categories they placed in and starts the initials entry if any. */
// FUNCTION: ABH 0x43fb30
int HsCheck(void)
{
    int i;
    int n;
    HSCAT *c;

    n = 0;
    for (i = 0; i < HS_CATS; i++) {
        c = &g_hsCats[i];
        c->rank[0] = -1;
        c->rank[1] = -1;
        n += HsQualify(&g_hsCats[i], g_players, &g_players[1]);
        c->shown[0] = c->rank[0];
        c->shown[1] = c->rank[1];
    }
    if (n)
        HsBegin();
    return n;
}

/* Picks the next place still waiting for initials; returns 0 if none. */
// FUNCTION: ABH 0x43fc20
int HsFindEntry(void)
{
    int i;
    HSCAT *c;

    g_hsPlayer = 0;
    for (i = 0; i < HS_CATS; i++) {
        c = &g_hsCats[i];
        g_hsCat = i;
        if (c->rank[0] >= 0) {
            g_hsPlayer = g_players;
            g_hsRank = &c->rank[0];
            SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, g_listenerPos);
            g_hsPage = i;
            return 1;
        }
        if (c->rank[1] >= 0) {
            g_hsPlayer = &g_players[1];
            g_hsRank = &c->rank[1];
            SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, g_listenerPos);
            g_hsPage = i;
            return 1;
        }
    }
    return 0;
}

/* 30 seconds to enter initials, 3 once they were entered for an earlier
 * category. */
// FUNCTION: ABH 0x43fdd0
void HsStartEntry(void)
{
    if (!g_hsPlayer)
        return;
    if (g_hsPlayer->nameDone) {
        g_hsCursor = 0;
        g_hsTimer = 180;
    } else {
        g_hsCursor = 0;
        g_hsTimer = 1800;
    }
}

// FUNCTION: ABH 0x43fe50
void HsBegin(void)
{
    LevelFree();
    SoundStopAll();
    TexReload("rubg.tga", 0x381);
    HsFindEntry();
    HsStartEntry();
}

/* Initials finished (END or time out): the first time they are censored
 * and kept for 3 seconds, then written into the place and the next one is
 * picked. */
// FUNCTION: ABH 0x43fec0
void HsAccept(void)
{
    HSENTRY *e;

    if (!g_hsPlayer->nameDone) {
        g_hsTimer = 180;
        HsCensor(g_hsPlayer->name);
        g_hsPlayer->nameDone = 1;
        SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, g_listenerPos);
    } else {
        e = &g_hstd.scores[g_hsCat][*g_hsRank];
        e->name[0] = g_hsPlayer->name[0];
        e->name[1] = g_hsPlayer->name[1];
        e->name[2] = g_hsPlayer->name[2];
        e->name[3] = g_hsPlayer->name[3];
        *g_hsRank = -1;
        HsFindEntry();
        HsStartEntry();
    }
}

// FUNCTION: ABH 0x440010
void HsEnd(void)
{
    HiscoreSave();
    GameSetState(0x100);
}

/* One frame of the initials screen. */
// FUNCTION: ABH 0x440060
void HsUpdate(int dt)
{
    int done = 0;

    if (!g_hsPlayer) {
        HsEnd();
        return;
    }
    if (!g_paused)
        g_hsTimer -= dt;
    if (g_hsTimer < 0)
        done = 1;
    done |= HsInput();
    HsDrawEntry();
    if (done)
        HsAccept();
}

/* Letter of the grid nearest to (x, y), or 0 if none is within 30. */
// FUNCTION: ABH 0x440110
char HsLetterAt(float x, float y)
{
    int i;
    float kx;
    float ky;
    int best;
    char ch;
    float bestD;
    float d;

    kx = 100.0f;
    ky = 200.0f;
    for (i = 0; i < 32; i++) {
        ch = g_hsLetters[i];
        d = (x - kx) * (x - kx) + (y - ky) * (y - ky);
        if (i == 0 || d < bestD) {
            bestD = d;
            best = i;
        }
        if ((kx += 100.0f) > 700.0f) {
            kx = 100.0f;
            ky += 70.0f;
        }
    }
    if (bestD < 900.0f)
        return g_hsLetters[best];
    else
        return 0;
}

/* Aiming picks a letter, the trigger moves on, DEL goes back; returns 1
 * on END. */
// FUNCTION: ABH 0x440230
int HsInput(void)
{
    char *slot;
    INPUT_STATE *in;
    char c;

    slot = &g_hsPlayer->name[g_hsCursor];
    in = g_hsPlayer->control;
    g_hsPlayer->cursor.x = 400.0f * in->aimX + 400.0f;
    g_hsPlayer->cursor.y = 300.0f * in->aimY + 300.0f;
    c = HsLetterAt(g_hsPlayer->cursor.x, g_hsPlayer->cursor.y);
    if (!g_hsPlayer->nameDone) {
        if (c >= 'A' && g_hsCursor <= 2)
            *slot = c;
        if (g_hsPlayer->control->pressed[0] & 0x10) {
            switch (c) {
            case 1:
                SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, g_listenerPos);
                g_hsCursor--;
                if (g_hsCursor < 0)
                    g_hsCursor = 0;
                break;
            case 2:
                SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, g_listenerPos);
                return 1;
            default:
                g_hsCursor++;
                SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, g_listenerPos);
                if (g_hsCursor > 3)
                    g_hsCursor = 3;
                break;
            }
        }
    }
    return 0;
}

/* The initials screen: player, place and category, the letter grid, the
 * three initials, the gun cursor and the time left. */
// FUNCTION: ABH 0x4404e0
void HsDrawEntry(void)
{
    float bx;
    float by;
    float bw;
    float bh;
    float cx;
    float cy;
    int secs;
    int font;
    int i;
    IMAGE *img = &g_statsBack;
    char ch;
    float kx;
    float ky;
    unsigned int color;
    char sel;

    DrawImage(0x381, -img->ox, -img->oy, img->u0, img->v0,
              -img->ox + img->w, -img->oy + img->h, img->u1, img->v1);
    bx = 50.0f;
    by = 30.0f;
    bw = 700.0f;
    bh = 500.0f;
    cx = bw * 0.5f + bx;
    cy = bh * 0.5f + by;
    secs = g_hsTimer / 60;
    TextColor(g_unk7163818);
    sprintf(g_tmpStr, "PLAYER %d", g_hsPlayer->id + 1);
    TextDraw(TEXT_CENTER | 3, g_tmpStr, cx, by);
    TextColor(0xFFFFFFFF);
    if (g_hsCat <= 4) {
        sprintf(g_tmpStr, "%s PLACE RECORD FOR", g_hsPlaces[*g_hsRank]);
        TextDraw(TEXT_CENTER | 3, g_tmpStr, cx, by + 40.0f);
    } else {
        TextDraw(TEXT_CENTER | 3, "YOU ARE THE", cx, by + 40.0f);
    }
    TextDraw(TEXT_CENTER | 3, g_hsCats[g_hsCat].title, cx, by + 75.0f);
    if (!g_hsPlayer->nameDone)
        TextDraw(TEXT_CENTER | 3, "ENTER YOUR INITIALS", cx, by + 110.0f);
    kx = 100.0f;
    ky = 200.0f;
    sel = HsLetterAt(g_hsPlayer->cursor.x, g_hsPlayer->cursor.y);
    if (g_hsCursor == 3)
        sel = 2;
    if (g_hsPlayer->nameDone)
        sel = 0;
    for (i = 0; i < 32; i++) {
        ch = g_hsLetters[i];
        if (ch == sel)
            color = g_unk7163818 | 0xFFFF0000;
        else
            color = 0xFFFFFFFF;
        switch (ch) {
        case 1:
            TextColor(color);
            TextDraw(TEXT_CENTER | 3, "DEL", kx, ky - 15.0f);
            break;
        case 2:
            TextColor(color);
            TextDraw(TEXT_CENTER | 3, "END", kx, ky - 15.0f);
            break;
        default:
            TextGlyphCentered(8, ch, kx, ky, 1.0f, color);
            break;
        }
        if ((kx += 100.0f) > 700.0f) {
            kx = 100.0f;
            ky += 70.0f;
        }
    }
    font = 8;
    for (i = 0; i < 3; i++) {
        if (i < g_hsCursor)
            color = 0xFF00FFFF;
        else if (i == g_hsCursor)
            color = g_unk7163818 | 0xFF00FF00;
        else
            color = 0xFF777777;
        if (g_hsCursor == 3)
            color = g_unk7163818 | 0xFF00FF00;
        if (g_hsPlayer->nameDone)
            color = g_unk7163818;
        TextGlyphCentered(font, g_hsPlayer->name[i], (i - 1) * 120 + cx, by + 460.0f, 2.5f, color);
    }
    SpriteDrawColor(1, g_hsPlayer->cursor.x, g_hsPlayer->cursor.y, g_hsPlayer->color3);
    TextColor(0xFFFFFFFF);
    if (!g_hsPlayer->nameDone) {
        sprintf(g_tmpStr, ":%02d", secs);
        TextDraw(TEXT_CENTER | 3, g_tmpStr, cx, by + 510.0f);
        TextDraw(TEXT_CENTER, "PULL TRIGGER TO SELECT LETTERS", cx, by + 550.0f);
    }
}

/* Default tables. */
// FUNCTION: ABH 0x440ab0
void HiscoreReset(void)
{
    int i;
    int j;
    HSENTRY *e;
    HSCAT *c;

    g_hsPage = 0;
    for (i = 0; i < HS_CATS; i++) {
        c = &g_hsCats[i];
        c->rank[0] = -1;
        c->rank[1] = -1;
        c->shown[0] = c->rank[0];
        c->shown[1] = c->rank[1];
    }
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 10; j++) {
            e = &g_hstd.scores[i][j];
            e->score = 0;
            sprintf(e->name, g_hsDefNames[(i + j) % 10]);
        }
    }
    for (j = 0; j < 10; j++) {
        e = &g_hstd.scores[0][j];
        e->score = 400000 - j * 30000;
        e = &g_hstd.scores[1][j];
        e->score = (j * 67 + 2400) * 60;
        e = &g_hstd.scores[2][j];
        e->score = 500 - j * 40;
        e = &g_hstd.scores[3][j];
        e->score = 1000000 - j * 80000;
        e = &g_hstd.scores[4][j];
        e->score = 0;
    }
    g_hstd.crc = Crc32((unsigned char *)g_hstd.scores, sizeof(g_hstd.scores));
    g_unk7162438 = 1;
    DebugPrintf("HIGH SCORES RESET");
    HiscoreSave();
}

/* Reads hstd.dat; resets the tables if it is missing, short or its
 * checksum is wrong. */
// FUNCTION: ABH 0x440d20
void HiscoreLoad(void)
{
    FILE *fp;
    int n;
    unsigned int crc;
    int i;
    HSCAT *c;

    g_hsPage = 0;
    for (i = 0; i < HS_CATS; i++) {
        c = &g_hsCats[i];
        c->rank[0] = -1;
        c->rank[1] = -1;
        c->shown[0] = c->rank[0];
        c->shown[1] = c->rank[1];
    }
    fp = DataOpen("hstd.dat", "rb");
    if (!fp) {
        HiscoreReset();
        return;
    }
    n = fread(&g_hstd, 1, sizeof(g_hstd), fp);
    fclose(fp);
    if (n != sizeof(g_hstd)) {
        HiscoreReset();
        return;
    }
    crc = Crc32((unsigned char *)g_hstd.scores, sizeof(g_hstd.scores));
    if (crc != g_hstd.crc)
        HiscoreReset();
}

// FUNCTION: ABH 0x440e70
void HiscoreSave(void)
{
    FILE *fp;
    int n;

    fp = DataOpen("hstd.dat", "wb");
    if (!fp) {
        DebugPrintf("ERROR WRITING HSTD FILE");
        return;
    }
    g_hstd.crc = Crc32((unsigned char *)g_hstd.scores, sizeof(g_hstd.scores));
    n = fwrite(&g_hstd, 1, sizeof(g_hstd), fp);
    fclose(fp);
    if (n != sizeof(g_hstd))
        DebugPrintf("ERROR WRITING HSTD FILE");
}
