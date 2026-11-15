/*
 * hud.c - the in-game HUD: hint boxes, pickup popups, player panels and
 * text drawn with the markup font.
 */
#include "abh.h"

/* Hint texts (markup: r/y/b colour codes, n new line, p pause). */
// GLOBAL: ABH 0x9f23d0
char g_hintAvoid[] = "brAVOIDbw SHOOTING ATnFELLOW MARINESppp";

// GLOBAL: ABH 0x9f23f8
char g_hintReload[] = "SHOOT AMMO rbPOWERUPSbwn TO RELOAD M41-Appp";

// GLOBAL: ABH 0x9f2424
char g_hintRed[] = "PRESS rbREDbw BUTTONnTO LAUNCH SPECIAL WEAPONSppp";

// GLOBAL: ABH 0x9f2458
char g_hintYellow[] = "PRESS ybYELLOWbw BUTTONnTO USE FLAME UNITppp";

#define HINT_RELOAD 1
#define HINT_AVOID  2
#define HINT_RED    3
#define HINT_YELLOW 4

/* Starts showing a hint for 6 seconds unless one is up; counts hints shown. */
// FUNCTION: ABH 0x47bb80
void HintShow(PLAYER *p, int hint)
{
    if (p->unk0C0 > 0)
        return;
    p->unk0C0 = 360;
    p->unk0C4 = hint;
    switch (p->unk0C4) {
    case HINT_AVOID:
        p->stats[9]++;
        break;
    case HINT_RELOAD:
        p->stats[10]++;
        break;
    case HINT_RED:
        p->stats[11]++;
        break;
    case HINT_YELLOW:
        p->stats[12]++;
        break;
    }
}

/* Per frame: picks a hint from the play time and what the player has done
   (first two credits only), or draws the one showing. */
// FUNCTION: ABH 0x47bca0
void HintUpdate(PLAYER *p)
{
    float x;
    float y;
    float w;
    float h;
    float border = 10.0f;
    int *s = p->stats;
    char *text;
    int img;
    IMAGE *e;

    if (p->unk0C0 <= 0) {
        if (p->credits < 2) {
            if (s[0] > 3600 && p->stats[5] == 0 && p->stats[6] == 0 && s[11] == 0) {
                HintShow(p, HINT_RED);
                return;
            }
            if (s[0] > 4200 && s[12] == 0 && p->stats[7] == 0) {
                HintShow(p, HINT_YELLOW);
                return;
            }
            if (s[0] < 3600 && s[10] == 0 && p->guns[0].type == 0) {
                HintShow(p, HINT_RELOAD);
                return;
            }
        }
        return;
    }

    switch (p->unk0C4) {
    case HINT_AVOID:
        text = g_hintAvoid;
        img = 0;
        break;
    case HINT_RELOAD:
        text = g_hintReload;
        img = 13;
        break;
    case HINT_RED:
        text = g_hintRed;
        img = 20;
        break;
    case HINT_YELLOW:
        text = g_hintYellow;
        img = 21;
        break;
    }

    if (g_unk7163F7C == 1) {
        /* pre-rendered (Japanese) text images */
        e = &g_unk9F06C0[img];
        if (p->id == 0) {
            x = p->x - 30.0f;
            y = p->y - 50.0f;
        } else {
            x = p->x + 30.0f;
            y = p->y - 50.0f;
        }
        Unk4905C0(0x379, x - e->ox, y - e->oy, e->u0, e->v0,
                  x - e->ox + e->w, y - e->oy + e->h, e->u1, e->v1);
    } else {
        Unk47E500(text, &w, &h);
        x = p->x - w / 2.0f;
        y = p->y - h / 2.0f;
        if (p->id == 0)
            x = 20.0f;
        else
            x = 800.0f - (20.0f + w);
        y = 500.0f - (h + 30.0f);
        Unk490380(x - border, y - border, x + w + border, y + h + border,
                  p->color, 0x80000000, 1.0f);
        Unk47E120(text, 360 - p->unk0C0, x, y);
    }
    p->unk0C0--;
}

/* Starts a popup flying from a pickup's screen position to the player's
   HUD corner (the ammo counter for type 1). */
// FUNCTION: ABH 0x47c090
void PopupAdd(PLAYER *p, unsigned int type, VEC3 *pos)
{
    POPUP *e;

    e = &p->popups[p->popupNext];
    p->popupNext++;
    p->popupNext %= 4;
    e->active = 1;
    e->time = 0;
    e->type = type;
    Unk489A10(pos, &e->from);
    e->to.x = p->unk018;
    if (p->id)
        e->to.x -= 160.0f;
    e->to.y = p->unk024;
    if (type == 1)
        e->to.y = p->unk020;
    e->delta.x = e->to.x - e->from.x;
    e->delta.y = e->to.y - e->from.y;
    e->delta.z = e->to.z - e->from.z;
}

/* Draws a player's pickup popups: lines from the HUD corner, the item's
   icon blinking, a ring animation, then the label, until the icon has
   flown to the corner. */
// FUNCTION: ABH 0x47c200
void PopupDraw(PLAYER *p)
{
    int i;
    int icon;
    int label;
    POPUP *e;
    float x;
    float y;
    unsigned int color;

    for (i = 0; i < 4; i++) {
        e = &p->popups[i];
        if (e->active) {
            x = e->from.x;
            y = e->from.y;
            color = p->color | 0x80000000;
            switch (e->type) {
            case 0x200A9:
                sprintf(g_tmpStr, "AMMO UP");
                icon = 0x18;
                label = 0x16;
                break;
            case 0x200AA:
                sprintf(g_tmpStr, "GRENADES");
                icon = 0x15;
                label = 0x0F;
                break;
            case 0x200AB:
                sprintf(g_tmpStr, "HEALTH UP");
                icon = 0x16;
                label = 0x10;
                break;
            case 0x200AC:
                sprintf(g_tmpStr, "ROCKETS");
                icon = 0x17;
                label = 0x13;
                break;
            case 0x20141:
                sprintf(g_tmpStr, "NAPALM");
                icon = 0x19;
                label = 0x12;
                break;
            case 1:
                sprintf(g_tmpStr, "LOSE LIFE");
                icon = 0;
                color = 0x800000FF;
                label = 0x11;
                break;
            default:
                sprintf(g_tmpStr, "HUD TEST");
                break;
            }
            Unk48FD20(e->to.x, e->to.y, e->to.x, e->from.y, color);
            Unk48FD20(e->to.x, e->from.y, x, e->from.y, color);
            if (e->time < 30) {
                if (icon && !(e->time & 4))
                    SpriteDraw(icon, x, y);
            } else if (e->time < 39) {
                SpriteDrawColor((e->time - 30) / 4 % 4 + 17, x, y, color);
                if (icon)
                    SpriteDraw(icon, x, y);
            } else {
                if (g_unk7163F7C == 1) {
                    if (p->id == 0)
                        color = p->color | 0xFF000000;
                    else
                        color = 0xFFFFF000;
                    SpriteDrawColor379(label, x, y, color);
                } else {
                    SpriteDrawColor(20, x, y, color);
                }
                if (icon) {
                    SpriteDraw(icon, x, y);
                    if (g_unk7163F7C == 0)
                        Unk430E80(7, g_tmpStr, x + 40.0f, e->from.y - 9.0f);
                } else if (g_unk7163F7C == 0) {
                    Unk430E80(7, g_tmpStr, x + 20.0f, e->from.y - 9.0f);
                }
                if (e->time > 60
                    && Unk44AE00(&e->from.x, e->to.x, Unk44B260(e->delta.x / 30.0f))
                    && Unk44AE00(&e->from.y, e->to.y, Unk44B260(e->delta.y / 30.0f)))
                    e->active = 0;
            }
            e->time++;
        }
    }
}

/* Under a player in the select screen: "MARINE n", alternating with the
   credit texts. */
// FUNCTION: ABH 0x47c6f0
void HudMarineLabel(PLAYER *p)
{
    float x;
    float y;
    int t;

    x = p->x;
    y = p->y + 40.0f;
    t = g_unk71637D0 % 128 - 64;
    if (t > 0) {
        sprintf(g_tmpStr, "MARINE %d", p->id + 1);
    } else {
        t = g_unk71637D0 % 256 - 128;
        if (t >= 0)
            strcpy(g_tmpStr, Unk426DD0(p->id));
        else
            strcpy(g_tmpStr, Unk426ED0(p->id));
    }
    Unk430E80(0x103, g_tmpStr, x, y);
}

// FUNCTION: ABH 0x47c820
void HudCreditPrompt(void)
{
    int t;

    t = g_unk71637D0 % 128 - 64;
    if (t > 0)
        strcpy(g_tmpStr, Unk426DD0(0));
    else
        strcpy(g_tmpStr, Unk426ED0(0));
    Unk430E80(0x103, g_tmpStr, 400.0f, 558.0f);
}

/* Text at x + dx * scale; right aligned (0x200) when scale is not positive. */
// FUNCTION: ABH 0x47c8d0
void TextDrawOffset(int font, char *text, float x, float y, float dx, float scale)
{
    if (scale > 0.0f)
        font = font;
    else
        font |= 0x200;
    Unk430E80(font, text, dx * scale + x, y);
}

/* value as decimal text with sep between groups of three digits. */
// FUNCTION: ABH 0x47c960
void FormatThousands(char *dst, int value, char sep)
{
    char buf[64];
    int len;
    int n;
    int i;
    char *s;

    sprintf(buf, "%d", value);
    len = strlen(buf);
    n = len % 3;
    s = buf;
    for (i = 0; i < len; i++) {
        if (n <= 0) {
            if (i != 0)
                *dst++ = sep;
            n = 3;
        }
        *dst++ = *s++;
        n--;
    }
    *dst = 0;
}

/* Health bar (red below 20 %, pulsing faster as health drops) and score. */
// FUNCTION: ABH 0x47ca80
void HudHealth(PLAYER *p)
{
    float x;
    float y;
    float rate;
    unsigned int color;

    x = p->unk018;
    y = p->unk020;
    if (p->unk044 >= 0.2f)
        color = p->color2;
    else
        color = 0xFF0000FF;
    Unk490B40(p->unk044, 2.0f * p->unk01C + x, y + 30.0f, p->unk048, color, p->unk01C);
    SpriteDrawDir(0x30, 92.0f * p->unk01C + x, y + 40.0f, color, 1.0f);
    if (p->id == 0)
        SpriteDrawDir(0x20, 84.0f * p->unk01C + x, y + 30.0f, p->color2, p->unk01C);
    else
        SpriteDrawDir(0x21, 84.0f * p->unk01C + x, y + 30.0f, p->color2, 1.0f);
    rate = 1.0f - p->unk044;
    rate = rate + 1.0f;
    if (p->unk044 <= 0.0f)
        rate = 1.0f;
    p->unk048 += g_unk7162420 * 0.02f * rate;
    if (p->unk048 >= 1.0f)
        p->unk048 = 0;
    FormatThousands(g_tmpStr, p->unk040, ':');
    Unk430E80(0x205, g_tmpStr, p->unk030, p->unk034 + 16.0f);
}

// FUNCTION: ABH 0x47ccf0
void HudCursor(PLAYER *p)
{
    ACTOR *target;

    if (!g_unk7163820)
        return;
    if (p->lockState == 2) {
        target = p->lockTarget;
        SpriteDrawColor(1, p->cursor.x, p->cursor.y, p->color3);
    } else {
        SpriteDrawColor(1, p->cursor.x, p->cursor.y, p->color3);
    }
}

/* Flame unit fuel bar, rifle ammo (counted rifle types) and the special
   weapon's remaining shots. */
// FUNCTION: ABH 0x47cdc0
void HudAmmo(PLAYER *p)
{
    float x;
    float y;
    int n;
    int i;
    GUN *g;
    float x0;
    float y0;
    float w;
    float h;

    x = 100.0f * p->unk01C + p->unk018;
    y = p->unk024 - 35.0f;
    g = &p->guns[1];
    if (p->id == 0) {
        x0 = x - 34.5;
        y0 = y + 13.5 + 19.0;
        w = 1.57f * g->ammo;
        h = 19.0f;
        Unk48F5D0(x0, y0, x0 + w, y0 - h, 0xFF0078FF);
    } else {
        x0 = x + 37.5;
        y0 = y + 13.5 + 19.0;
        w = -g->ammo * 1.57f;
        h = 19.0f;
        Unk48F5D0(x0, y0, x0 + w, y0 - h, 0xFF0078FF);
    }
    if (p->id == 0)
        SpriteDrawDir(0x1A, x, y, p->color2, p->unk01C);
    else
        SpriteDrawDir(0x1B, x, y, p->color2, 1.0f);
    SpriteDrawDir(0x22, 45.0f * p->unk01C + x, y + 23.0f, 0xFF00FFFF, 1.0f);

    g = &p->guns[0];
    switch (g->type) {
    case 1:
        SpriteDrawDir(0x1F, x - 80.0f * p->unk01C, y - 4.0f, p->color2, 1.0f);
        n = g->ammo;
        SpriteDrawDir(3, x - 80.0f * p->unk01C, y + 17.0f, p->color2, p->unk01C);
        sprintf(g_tmpStr, "%02d", n % 100);
        TextDrawOffset(1, g_tmpStr, x - 100.0f * p->unk01C, y + 5.0f, 2.0f, p->unk01C);
        break;
    case 0:
        SpriteDrawDir(0xE, x - 80.0f * p->unk01C, y + 17.0f, p->color2, p->unk01C);
        break;
    }

    n = p->weapon.rockets;
    switch (p->weapon.type) {
    case 2:
        for (i = 0; i < n; i++)
            SpriteDrawDir(0x1C, x - 20.0f * p->unk01C + (i << 5) * p->unk01C, y,
                          0xFF3333FF, p->unk01C);
        break;
    case 6:
        for (i = 0; i < n; i++)
            SpriteDrawDir(0x1D, x - 44.0f * p->unk01C + i * 24 * p->unk01C, y - 6.0f,
                          0xFF3333FF, p->unk01C);
        break;
    }
}
