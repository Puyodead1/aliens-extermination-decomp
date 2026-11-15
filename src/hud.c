/*
 * hud.c - the in-game HUD: hint boxes, pickup popups, player panels and
 * text drawn with the markup font.
 */
#include <math.h>
#include <string.h>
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
        DrawImage(0x379, x - e->ox, y - e->oy, e->u0, e->v0,
                  x - e->ox + e->w, y - e->oy + e->h, e->u1, e->v1);
    } else {
        TextMeasureMarkup(text, &w, &h);
        x = p->x - w / 2.0f;
        y = p->y - h / 2.0f;
        if (p->id == 0)
            x = 20.0f;
        else
            x = 800.0f - (20.0f + w);
        y = 500.0f - (h + 30.0f);
        DrawBorderRect(x - border, y - border, x + w + border, y + h + border,
                  p->color, 0x80000000, 1.0f);
        TextDrawMarkup(text, 360 - p->unk0C0, x, y);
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
    CamWorldToScreen(pos, &e->from);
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
            DrawLine(e->to.x, e->to.y, e->to.x, e->from.y, color);
            DrawLine(e->to.x, e->from.y, x, e->from.y, color);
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
                        TextDraw(7, g_tmpStr, x + 40.0f, e->from.y - 9.0f);
                } else if (g_unk7163F7C == 0) {
                    TextDraw(7, g_tmpStr, x + 20.0f, e->from.y - 9.0f);
                }
                if (e->time > 60
                    && Approach(&e->from.x, e->to.x, FAbs(e->delta.x / 30.0f))
                    && Approach(&e->from.y, e->to.y, FAbs(e->delta.y / 30.0f)))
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
            strcpy(g_tmpStr, CreditPrompt(p->id));
        else
            strcpy(g_tmpStr, CreditText(p->id));
    }
    TextDraw(TEXT_CENTER | 3, g_tmpStr, x, y);
}

// FUNCTION: ABH 0x47c820
void HudCreditPrompt(void)
{
    int t;

    t = g_unk71637D0 % 128 - 64;
    if (t > 0)
        strcpy(g_tmpStr, CreditPrompt(0));
    else
        strcpy(g_tmpStr, CreditText(0));
    TextDraw(TEXT_CENTER | 3, g_tmpStr, 400.0f, 558.0f);
}

/* Text at x + dx * scale; right aligned (0x200) when scale is not positive. */
// FUNCTION: ABH 0x47c8d0
void TextDrawOffset(int font, char *text, float x, float y, float dx, float scale)
{
    if (scale > 0.0f)
        font = font;
    else
        font |= TEXT_RIGHT;
    TextDraw(font, text, dx * scale + x, y);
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
    DrawBar(p->unk044, 2.0f * p->unk01C + x, y + 30.0f, p->unk048, color, p->unk01C);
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
    FormatThousands(g_tmpStr, p->score, ':');
    TextDraw(TEXT_RIGHT | 5, g_tmpStr, p->unk030, p->unk034 + 16.0f);
}

// FUNCTION: ABH 0x47ccf0
void HudCursor(PLAYER *p)
{
    ACTOR *target;

    if (!g_unk7163820)
        return;
    if (p->shot.kind == 2) {
        target = p->shot.actor;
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
        DrawRect(x0, y0, x0 + w, y0 - h, 0xFF0078FF);
    } else {
        x0 = x + 37.5;
        y0 = y + 13.5 + 19.0;
        w = -g->ammo * 1.57f;
        h = 19.0f;
        DrawRect(x0, y0, x0 + w, y0 - h, 0xFF0078FF);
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

    n = p->guns[2].ammo;
    switch (p->guns[2].type) {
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

// GLOBAL: ABH 0x9f2488
char g_missionComplete[] = "fsMISSION COMPLETEe";

/* Radar sweep radius, 0.1..1.82 (1.0 at start). */
// GLOBAL: ABH 0x9f249c
float g_radarSweep = 1.0f;

// GLOBAL: ABH 0x9f24a0
char g_hintPedal[] = "sHOLD DOWNnrnbTHREAT PEDALnwbFOR ALTERNATE VIEWe";

/* Radar at the bottom of the screen: rotates with the camera (9 frames
   late), plots the creatures behind the player, fading after the sweep
   passes them, and pings once per sweep, higher as the nearest gets
   closer. */
// FUNCTION: ABH 0x47d270
void HudRadar(void)
{
    int i;
    float x;
    float y;
    ACTOR *a;
    float r;
    int ping = 0;
    float nearest = 1000.0f;
    int ahead = 0;
    IMAGE *img = &g_sprites[6];
    float angle;
    float y2;
    float m[3];
    BODY *b;
    unsigned int color;
    float dist;
    int inside;
    float pitch;

    if (g_unk7163904)
        return;
    x = 400.0f;
    y = 588.0f;
    angle = atan2(g_unk71636BC[1], -g_unk71636BC[9]);
    for (i = 0; i < 9; i++)
        g_radarHeading[i] = g_radarHeading[i + 1];
    g_radarHeading[9] = angle;
    angle = g_radarHeading[0];
    y2 = y;
    DrawImageRot(img, x, y, angle, m, 0xAAFFFFFF, 1.5f);
    DrawImageRot(&g_sprites[7], x + 0.5f, y, angle, m, 0x88FFFFFF, 1.5f * g_radarSweep);
    SpriteDrawDir(0x1E, x, y, 0xFFFFFFFF, 1.0f);
    if ((g_radarSweep += g_unk7162420 * 0.04f) >= 1.82f) {
        g_radarSweep = 0.1f;
        ping = 1;
    }
    r = 40.5f * g_radarSweep;

    a = ActorFirst();
    while (a) {
        if (a->unk014 == 0x10000 && a->type != 0x10008) {
            b = a->body;
            MatTransform(&a->pos, g_unk71636BC, &b->radarPos);
            b->radarPos.x *= 5.3333335f;
            b->radarPos.y *= 5.3333335f;
            dist = FSqrt(b->radarPos.x * b->radarPos.x + b->radarPos.y * b->radarPos.y);
            if (b->radarPos.y < 0.0f && dist <= 73.71f && a->state == 1) {
                if (dist <= r)
                    inside = 1;
                else
                    inside = 0;
                if (g_radarSweep == 0.1f) {
                    if (inside)
                        b->radarAlpha = 1.0f;
                    else
                        b->radarAlpha -= g_unk7162420 * 0.014f;
                } else {
                    if (b->radarInside ^ inside)
                        b->radarAlpha = 1.0f;
                    else
                        b->radarAlpha -= g_unk7162420 * 0.014f;
                }
                b->radarInside = inside;
                if (b->radarAlpha < 0.1f)
                    b->radarAlpha = 0.1f;
                if (dist < nearest)
                    nearest = dist;
                color = 255.0f * b->radarAlpha;
                color <<= 24;
                SpriteDrawColor(0xD, x + b->radarPos.x, y + b->radarPos.y, color | 0xFFFFFF);
                if (b->radarPos.y > 0.0f)
                    ahead++;
            }
        }
        a = ActorNext(a);
    }
    g_radarAhead = ahead;
    if (ping && g_gameFlags != 0x80000) {
        SoundPlay3D(8, 7, 0, 1.0f, 1.0f, g_listenerPos);
        if (nearest == 1000.0f)
            return;
        pitch = (73.71f - nearest) * 0.003f * 0.6666667f + 0.9f;
        SoundPlay3D(7, 8, 0, 1.0f, pitch, g_listenerPos);
    }
}

/* Draws the whole HUD for one frame: per-player panels, continue
   countdowns, the radar, the threat pedal hint, MISSION COMPLETE and the
   end-of-game screens. */
// FUNCTION: ABH 0x47d840
int HudDraw(void)
{
    int i;
    PLAYER *p;
    int shown = 0;
    float x;
    float y;
    ACTOR *stage;
    unsigned int color;
    unsigned int c2;
    float w;
    float h;

    if (g_gameFlags & 0x34C02)
        return 0;
    if (g_debugFlags & 0x40000000) {
        sprintf(g_tmpStr, "GAME VOLUME %.02f", g_gameVolume);
        TextDrawOffset(0x100, g_tmpStr, 100.0f, 300.0f, 0, 1.0f);
        sprintf(g_tmpStr, "ATTRACT VOLUME %.02f", g_attractVolume);
        TextDrawOffset(0x100, g_tmpStr, 100.0f, 320.0f, 0, 1.0f);
        sprintf(g_tmpStr, "ATTRACT PERCENT %.02f%%", g_attractPercent);
        TextDrawOffset(0x100, g_tmpStr, 100.0f, 340.0f, 0, 1.0f);
        sprintf(g_tmpStr, "LISTENER VOLUME %.02f", ListenerGetGain());
        TextDrawOffset(0x100, g_tmpStr, 100.0f, 360.0f, 0, 1.0f);
        sprintf(g_tmpStr, "CAN PLAY ATTRACT %d", g_unk7163814);
        TextDrawOffset(0x100, g_tmpStr, 100.0f, 380.0f, 0, 1.0f);
        SoundDebugState(9);
    }
    for (i = 0; i < g_numPlayers; i++) {
        p = &g_players[i];
        if (p->state & 0xC) {
            HudHealth(p);
            SpriteDrawDir(4, 58.0f * p->unk01C + p->unk018, p->unk020 + 100.0f, 0xFFFFFFFF, 1.0f);
            sprintf(g_tmpStr, "%d", p->unk050);
            TextDrawOffset(4, g_tmpStr, 140.0f * p->unk01C + p->unk018, p->unk020 + 69.0f, 0, p->unk01C);
            if (p->unk0A4 >= 0) {
                color = p->unk0A4 << 2;
                color <<= 24;
                color |= p->color;
                SpriteDrawDir(4, 58.0f * p->unk01C + p->unk018, p->unk020 + 100.0f, color, 1.0f);
                sprintf(g_tmpStr, "%d", p->unk050);
                TextColor(color);
                TextDrawOffset(4, g_tmpStr, 140.0f * p->unk01C + p->unk018, p->unk020 + 69.0f, 0, p->unk01C);
                TextColor(0xFFFFFFFF);
                p->unk0A4 -= 3;
            }
            shown = 1;
            if (p->unk1A8 > 0) {
                if (p->unk1A4 > 0) {
                    c2 = p->unk1A8 << 24;
                    c2 |= 0xFFFFFF;
                    SpriteDrawRot(p->unk1A4, p->x, 300.0f, c2, p->unk1AC, p->unk1B0);
                    p->unk1A8 -= 12;
                } else {
                    c2 = 0xFFFFFFFF;
                    SpriteDrawRot46(0x1D - p->unk1A8, p->x, 300.0f, c2, p->unk1AC, p->unk1B0);
                    p->unk1A8 -= 1;
                }
            }
            MessageDraw();
        }
        if (p->state & 4) {
            HudCursor(p);
            HudAmmo(p);
            PopupDraw(p);
            HintUpdate(p);
        }
        if (p->state & 8) {
            x = p->x - 100.0f;
            y = 250.0f;
            DrawBorderRect(x, y, x + 200.0f, y + 150.0f, p->color, 0x80000000, 1.0f);
            TextDraw(TEXT_CENTER | 3, "CONTINUE ?", p->x, y + 20.0f);
            sprintf(g_tmpStr, "%d", p->timer / 60 + 1);
            TextDraw(TEXT_CENTER | 8, g_tmpStr, p->x, y + 55.0f);
            if (g_blinkFlags & 0xC)
                TextDraw(TEXT_CENTER | 3, CreditPrompt(p->id), p->x, y + 100.0f);
        }
    }
    if (shown && !(g_debugFlags & 0x1000)) {
        HudRadar();
        if (g_unk71638C4 >= 0) {
            TextDrawMarkup(g_hintPedal, g_unk71638C8, 200.0f, 180.0f);
            g_unk71638C8 += g_unk7162420;
        }
        stage = ActorBoss();
        if (stage && (stage->state & 6)) {
            TextMeasureMarkup(g_missionComplete, &w, &h);
            w = 400.0f - w / 2.0f;
            h = 300.0f - h / 2.0f;
            h = h + 55.0f;
            TextDrawMarkup(g_missionComplete, g_unk71638F0, w, h);
            g_unk71638F0++;
            if (g_unk7163F7C == 1 && g_unk71638F0 > 60)
                DrawAtlasImage(0x18, 0xE1, (int)(h + 45.0f));
        }
    }
    if ((g_gameFlags & 0x8001) && !g_unk7163904) {
        for (i = 0; i < g_numPlayers; i++) {
            p = &g_players[i];
            if (p->state & 0x19)
                HudMarineLabel(p);
        }
    } else {
        HudCreditPrompt();
    }
    switch (g_gameFlags) {
    case 0x40000:
        HudFadeOut();
        break;
    case 0x80000:
        HudStats();
        break;
    case 4:
        HudGameOver();
        break;
    }
    return 0;
}

/*
 * Markup text: lower-case letters are control codes, everything else is
 * drawn (so the text itself is upper case).
 *   a g o r w y   colour (blue, green, orange, red, white, yellow)
 *   i j           player colour (green / blue part only)
 *   b             toggle blinking
 *   c             no cursor at the end
 *   e / s         stop / start the typing sound
 *   f             large font
 *   n             new line
 *   p             pause (shows the cursor)
 */

/* Types out the first n/4 characters of a markup text at x, y with a
   cursor after them; returns nonzero once the whole text is out. */
// FUNCTION: ABH 0x47e120
int TextDrawMarkup(char *text, int n, float x0, float y0)
{
    int count;
    float x;
    float y;
    char *s;
    int blink = 0;
    int font;
    int done = 0;
    int cursor = 1;

    x = x0;
    y = y0;
    count = n / 4;
    s = text;
    if (n <= 0)
        return done;
    font = 3;
    while (*s && count > 0) {
        switch (*s) {
        case 'a':
            TextColor(0xFFFF0000);
            break;
        case 'b':
            blink = ~blink;
            break;
        case 'c':
            cursor = 0;
            break;
        case 'e':
            if (count > 1)
                break;
            SoundStop(9);
            g_unkA0A594 = 0;
            break;
        case 'f':
            font = 8;
            break;
        case 'g':
            TextColor(0xFF00FF00);
            break;
        case 'i':
            TextColor(g_unk7163818 & 0xFF00FF00);
            break;
        case 'j':
            TextColor(g_unk7163818 & 0xFFFF0000);
            break;
        case 'n':
            x = x0;
            y += 30.0f;
            break;
        case 'o':
            TextColor(0xFF0088FF);
            break;
        case 'p':
            break;
        case 'r':
            TextColor(0xFF0000FF);
            break;
        case 's':
            if (count > 1)
                break;
            if (!g_unkA0A594) {
                SoundPlayLooped(0x14, 9);
                g_unkA0A594 = 1;
            }
            break;
        case 'w':
            TextColor(0xFFFFFFFF);
            break;
        case 'y':
            TextColor(0xFF00FFFF);
            break;
        default:
            if (blink) {
                if (g_unk71637D0 & 8)
                    x += TextGlyph(font, *s, x, y);
                else
                    x += TextCharWidth(font, *s);
            } else {
                x += TextGlyph(font, *s, x, y);
            }
            break;
        }
        s++;
        count--;
    }
    if (!*s)
        done = 1;
    s--;
    if (count > 0 || *s == 'p') {
        if (cursor && (g_unk71637D0 & 8))
            TextGlyph(font, '[', x, y);
    } else {
        TextGlyph(font, '[', x, y);
    }
    TextColor(0xFFFFFFFF);
    return done;
}

/* Size of a markup text: widest line and 30 per line. */
// FUNCTION: ABH 0x47e500
void TextMeasureMarkup(char *text, float *w, float *h)
{
    char *s;
    float lineW;
    float lines;
    int font = 3;

    s = text;
    lineW = 0;
    lines = 1.0f;
    *w = 0;
    *h = 0;
    while (*s) {
        switch (*s) {
        case 'a':
        case 'b':
        case 'c':
        case 'e':
        case 'g':
        case 'i':
        case 'j':
        case 'o':
        case 'p':
        case 'r':
        case 's':
        case 'w':
        case 'y':
            break;
        case 'f':
            font = 8;
            break;
        case 'n':
            lines += 1.0f;
            lineW += TextCharWidth(font, *s);
            if (lineW > *w)
                *w = lineW;
            lineW = 0;
            break;
        default:
            lineW += TextCharWidth(font, *s);
            break;
        }
        s++;
    }
    lineW += TextCharWidth(font, *s);
    if (lineW > *w)
        *w = lineW;
    *h = lines * 30.0f;
}

// GLOBAL: ABH 0x9f24d0
char g_gameOverEnd[] = "fsGAME OVEReppppppppppppppppppnsEND TRANSMISSIONe";

// GLOBAL: ABH 0x9f2504
char g_gameOver[] = "fsGAME OVERe";

/* Not used. */
// GLOBAL: ABH 0x9f2514
char g_demoEnd[] = "sALIENS:EXTERMINATIONeppppppppppppppppppnsDEMONSTRATION ENDEDe"
                   "ppppppppppppppppppns9 MONTHS PROGRESSeppppppppppppppppppns"
                   "ESTIMATED ARRIVAL TIME:eppppppppppppppppppn  sJULY 2006e"
                   "ppppppppppppppppppnsTRANSMISSION COMPLETEe";

/* Full screen backdrop of the mission statistics. */
// GLOBAL: ABH 0x9f25f0
IMAGE g_statsBack = {
    0, 0, 800.0f, 600.0f, 0, 0, 0, 0,
    0.000488f, 0.999512f, 0.780762f, 0.414551f
};

/* GAME OVER: fades the screen to black over 210 frames while the text
   types out. */
// FUNCTION: ABH 0x47e6c0
void HudGameOver(void)
{
    float t;
    unsigned int color;
    float frames = 300.0f;
    float w;
    float h;
    float x;
    float y;

    frames *= 0.7f;
    if ((t = g_unk7162424 / frames) <= 1.0f) {
        color = t = t * 255.0f;
        color <<= 24;
    } else {
        color = 0xFF000000;
    }
    FillScreen(color);
    if (g_unk7163F7C == 1) {
        TextMeasureMarkup(g_gameOver, &w, &h);
        x = 400.0f - w / 2.0f;
        y = 300.0f - h / 2.0f;
        if (TextDrawMarkup(g_gameOver, g_unk7162424, x, y))
            DrawAtlasImage(0x17, (int)(x - 12.0f), (int)(y + 45.0f));
    } else {
        TextMeasureMarkup(g_gameOverEnd, &w, &h);
        x = 400.0f - w / 2.0f;
        y = 300.0f - h / 2.0f;
        TextDrawMarkup(g_gameOverEnd, g_unk7162424, x, y);
    }
}

/* Fades to black over 126 frames, then goes on to the statistics (or,
   in the attract mode, back to the attract loop). */
// FUNCTION: ABH 0x47e880
void HudFadeOut(void)
{
    float t;
    unsigned int color;
    float frames = 180.0f;

    frames *= 0.7f;
    if ((t = g_unk7162424 / frames) <= 1.0f) {
        color = t = t * 255.0f;
        color <<= 24;
    } else {
        color = 0xFF000000;
        if (g_unk7163904) {
            GameStop();
            DemoStop();
            Unk496840(2);
        } else {
            GameSetState(0x80000);
        }
    }
    FillScreen(color);
}

/* Start pressed on the statistics: show them all at once. */
// FUNCTION: ABH 0x47e970
void HudStatsSkip(PLAYER *p)
{
    unsigned int all = 780;

    if (g_unk7162424 < all)
        g_unk7162424 = all;
}

/* Mission statistics of each player, typed out one line after the
   other (40 frames apart). */
// FUNCTION: ABH 0x47e9c0
void HudStats(void)
{
    float x;
    float y;
    float y2;
    int i;
    PLAYER *p;
    float lineH = 30.0f;
    int n;
    unsigned int t;
    int line = 0;
    int damage;
    char buf[32];
    int mins;
    int secs;
    int frames;
    float pct;
    IMAGE *img = &g_statsBack;
    int other;

    DrawImage(0x381, -img->ox, -img->oy, img->u0, img->v0,
              -img->ox + img->w, -img->oy + img->h, img->u1, img->v1);
    x = 40.0f;
    y = 40.0f;
    TextDraw(TEXT_CENTER | 8, "MISSION COMPLETE", 400.0f, y);
    y += lineH * 1.5f;
    frames = g_missionTime;
    secs = frames / 60;
    mins = secs / 60;
    frames %= 60;
    secs %= 60;
    sprintf(g_tmpStr, "MISSION TIME %02d:%02d.%02d", mins, secs, frames);
    TextDraw(TEXT_CENTER | 3, g_tmpStr, 400.0f, y);
    y += lineH * 1.5f;
    other = 0;
    for (i = 0; i < g_numPlayers; i++) {
        t = g_unk7162424;
        line = 0;
        y2 = y;
        p = &g_players[i];
        if (p->state == PLAYER_PLAYING) {
            n = t - line * 40;
            line++;
            sprintf(g_tmpStr, "cMARINE %d", p->id + 1);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH * 1.5f;
            n = t - line * 40;
            line++;
            sprintf(g_tmpStr, "cSCORE %d", p->score);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH * 1.5f;
            n = t - line * 40;
            line++;
            sprintf(g_tmpStr, "cSHOTS FIRED g%d", p->statsTotal[3]);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
            n = t - line * 40;
            line++;
            if (p->statsTotal[3] > 0)
                pct = (float)p->statsTotal[4] / p->statsTotal[3] * 100.0f;
            else
                pct = 0;
            sprintf(g_tmpStr, "cHIT PERCENTAGE g%.1f%%", pct);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH * 1.5f;
            n = t - line * 40;
            line++;
            sprintf(g_tmpStr, "cXENOMOPHS EXTERMINATED");
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
            n = t - line * 40;
            line++;
            sprintf(g_tmpStr, "c WARRIORS: g%d", p->tally[0]);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
            n = t - line * 40;
            line++;
            sprintf(g_tmpStr, "c FACE HUGGERS: g%d", p->tally[2]);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
            n = t - line * 40;
            line++;
            sprintf(g_tmpStr, "c EGGS: g%d", p->tally[1]);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
            n = t - line * 40;
            line++;
            other = p->tally[7] + p->tally[8] + p->tally[9] + p->tally[17];
            sprintf(g_tmpStr, "c UNKNOWN: g%d", other);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
            y2 += lineH;
            n = t - line * 40;
            line++;
            if (p->tally[3])
                sprintf(g_tmpStr, "crMARINES HIT %d", p->tally[3]);
            else
                sprintf(g_tmpStr, "cMARINES HIT %d", p->tally[3]);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
            n = t - line * 40;
            line++;
            sprintf(g_tmpStr, "cPOWERUPS COLLECTED g%d", p->tally[18]);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
            n = t - line * 40;
            line++;
            damage = p->tally[4] * 1350;
            damage += p->tally[5] * 3790;
            damage += p->tally[6] * 28760;
            FormatThousands(buf, damage, ',');
            sprintf(g_tmpStr, "DAMAGE TO COMPANY b$%sb", buf);
            TextDrawMarkup(g_tmpStr, n, i * 400 + x, y2);
            y2 += lineH;
        }
    }
}
