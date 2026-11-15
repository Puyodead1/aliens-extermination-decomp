/*
 * effects.c - the effects dispatcher: init, reset, clear, update and draw
 * of every effect module (particle effects, pieces, shards, sprays, blood,
 * blasts, flames, fire rings, muzzle flashes, hit effects, TVs), plus the
 * full-screen flash and the vision modes (infrared and ultraviolet), which
 * swap the scene's second texture after a short flicker and print their
 * name at the top of the screen.
 *
 * Original object boundaries: functions 0x4312B0..0x431CFF, bss
 * 0x6A2DF8C..0x6A2DFA3. The vision mode state lives with the game globals
 * (0x71637BC..0x71637CB).
 */
#include "abh.h"

#define VISION_INFRARED 0x4E        /* texture ids */
#define VISION_UV       0x4F

// GLOBAL: ABH 0x6a2df8c
int g_flashAlpha;

// GLOBAL: ABH 0x6a2df9c
unsigned int g_flashColor;

// GLOBAL: ABH 0x6a2dfa0
int g_flashStep;                    /* added to the alpha every frame */

// FUNCTION: ABH 0x4312b0
void EffectsEarlyInit(void)
{
    MuzzleInit();
}

// FUNCTION: ABH 0x4312f0
void EffectsInit(void)
{
    PfxInit();
    PieceInit();
    BloodInit();
    SprayInit();
    TrailInit();
    BlastInit();
    ShardInit();
    HitFxInit();
    FlameInit();
    FireRingInit();
    TvInit();
}

// FUNCTION: ABH 0x431370
void EffectsRemoveActor(ACTOR *a)
{
    PfxRemoveActor(a);
    TrailRemoveActor(a);
    TvRemoveActor(a);
}

// FUNCTION: ABH 0x4313d0
void EffectsDraw(void)
{
    g_unk71637CC = 1;
    TvDraw();
    g_unk71637CC = 0;
    PieceDraw();
    g_unk71637CC = 1;
    HitFxDraw();
    BlastDraw();
    SetOrtho();
    MuzzleDraw();
    SetPerspective();
    BloodDraw();
    SprayDraw();
    TrailDraw();
    PfxDraw();
    ShardDraw();
    FireRingDraw();
    FlameDraw();
    g_unk71637CC = 0;
    VisionDraw();
}

// FUNCTION: ABH 0x4314a0
void EffectsUpdate(int frames)
{
    PieceUpdate();
    TvUpdate(frames);
    FlameUpdate();
    FireRingUpdate(frames);
    BloodUpdate();
    SprayUpdate();
    TrailUpdate();
}

// FUNCTION: ABH 0x431510
int EffectsReset(void)
{
    g_flashAlpha = 0;
    PieceReset();
    BloodReset();
    SprayReset();
    TrailReset();
    BlastReset();
    FlameReset();
    FireRingReset();
    TvReset();
    PfxReset();
    MuzzleReset();
    HitFxReset();
    ShardReset();
    g_visionTex = 0;
    g_visionPrev = 0;
    g_vision = 0;
    g_visionFlicker = 0;
    return 0;
}

// FUNCTION: ABH 0x4315e0
int EffectsClear(void)
{
    PLAYER *p;
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        p = &g_players[i];
        p->unk1A8 = 0;
    }
    PieceClear();
    TrailClear();
    TvRemoveAll();
    g_visionTex = 0;
    g_visionPrev = 0;
    g_vision = 0;
    g_visionFlicker = 0;
    return 0;
}

// FUNCTION: ABH 0x4316b0
void EffectsHitTest(int unused, HIT *hit)
{
    TvHitTest(unused, hit);
}

/* A white flash that fades in 16 frames. */
// FUNCTION: ABH 0x431700
void FlashWhite(void)
{
    g_flashAlpha = 255;
    g_flashColor = 0xFFFFFF;
    g_flashStep = -16;
}

/* A flash of color losing speed alpha a frame. */
// FUNCTION: ABH 0x431750
void Flash(unsigned int color, int speed)
{
    g_flashAlpha = 255;
    g_flashColor = color;
    g_flashStep = -speed;
}

/* Darkens the screen by half until FlashOff. */
// FUNCTION: ABH 0x4317b0
void FlashDim(void)
{
    g_flashAlpha = 128;
    g_flashColor = 0;
    g_flashStep = 0;
}

// FUNCTION: ABH 0x431800
void FlashOff(void)
{
    g_flashAlpha = 0;
    g_flashColor = 0xFFFFFF;
    g_flashStep = 0;
}

/* Full-screen overlays: each player's red edge (unk1A8) on their half, and
   the flash. */
// FUNCTION: ABH 0x431850
void EffectsDrawOverlay(void)
{
    unsigned int color;
    int a;

    if (g_players[0].unk1A8 > 0) {
        a = g_players[0].unk1A8;
        a <<= 24;
        color = a | 0xFF;
        DrawGradientRect(0, 0, 400.0f, 600.0f, color, 0);
    }
    if (g_players[1].unk1A8 > 0) {
        a = g_players[1].unk1A8;
        a <<= 24;
        color = a | 0xFF;
        DrawGradientRect(400.0f, 0, 800.0f, 600.0f, 0, color);
    }
    if (g_flashAlpha) {
        a = g_flashAlpha;
        a <<= 24;
        color = a | g_flashColor;
        DrawRect(0, 0, 800.0f, 600.0f, color);
        g_flashAlpha += g_flashStep;
        if (g_flashAlpha < 0)
            g_flashAlpha = 0;
    }
}

// FUNCTION: ABH 0x4319a0
void FillScreen(unsigned int color)
{
    DrawRect(0, 0, 800.0f, 600.0f, color);
}

/* While switching, flickers between the old and the new mode. */
// FUNCTION: ABH 0x431a00
void VisionUpdate(void)
{
    if (g_visionFlicker > 0) {
        if (g_vision && g_visionPrev) {
            if (g_visionFlicker % 19 < 12)
                g_visionTex = g_vision;
            else
                g_visionTex = g_visionPrev;
        } else {
            if (g_visionFlicker % 6 < 4)
                g_visionTex = g_vision;
            else
                g_visionTex = g_visionPrev;
        }
        g_visionFlicker--;
        if (g_visionFlicker <= 0)
            g_visionTex = g_vision;
    }
}

/* The vision mode's frame (texture 0x37A, mirrored on the right half) and
   its name, pulsing. */
// FUNCTION: ABH 0x431af0
void VisionDraw(void)
{
    float e;
    float f;
    int on;
    unsigned int pulse;

    e = 0.001953125f;
    f = 1.0f - e;
    on = 0;
    if (g_visionTex || g_visionFlicker > 0)
        on = 1;
    if (on) {
        SetOrtho();
        DrawImageZ(0x37A, 0, 0, e, f, 400.0f, 600.0f, f, e, 0.01f);
        DrawImageZ(0x37A, 400.0f, 0, f, f, 800.0f, 600.0f, e, e, 0.01f);
        pulse = (g_unk7162424 >> 2) % 16;
        if (pulse > 7)
            pulse = 15 - pulse;
        pulse *= 0x11111111;
        pulse -= 0x77777778;
        TextColor(pulse);
        if (g_vision == VISION_INFRARED)
            TextDraw(TEXT_CENTER | 3, "INFRARED MODE", 400.0f, 9.0f);
        else
            TextDraw(TEXT_CENTER | 3, "ULTRAVIOLET MODE", 400.0f, 9.0f);
        TextColor(0xFFFFFFFF);
    }
}

/* Switches to vision mode tex (VISION_*, or 0 for normal sight). */
// FUNCTION: ABH 0x431ca0
void VisionSet(int tex)
{
    g_visionPrev = g_vision;
    g_vision = tex;
    g_visionFlicker = 65;
}
