/*
 * main.c - the program entry point and the boot screen text helpers.
 *
 * Original object boundaries: functions 0x44AA60..0x44ADFF (the end is
 * assumed: math3d.c's vector helpers follow), bss 0x6910D00 (text buffer).
 * The boot screen strings sit in .rdata.
 */
#include "abh.h"
#include <stdarg.h>
#include <stdio.h>

/* Formatting buffer for ScreenPrintf; the size is not known, 0x280 bytes
 * lie between it and the next variable. */
// GLOBAL: ABH 0x6910d00
char g_screenText[0x280];

// FUNCTION: ABH 0x44aa60
int __cdecl main(int argc, char **argv)
{
    return gs_init(argc, argv);
}

/* Converts the RGB565 colour and then does nothing: the drawing code was
 * removed from this build. */
// FUNCTION: ABH 0x44aab0
void ScreenText(int x, int y, unsigned short color, char *text)
{
    unsigned int argb;

    argb = (color & 0x1f) << 3 | 0xff000000 | (color & 0x7e0) << 5 | (color & 0xf800) << 8;
}

// FUNCTION: ABH 0x44ab30
void __cdecl ScreenPrintf(int x, int y, unsigned short color, char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsprintf(g_screenText, fmt, ap);
    ScreenText(x, y, color, g_screenText);
}

/* The power-on text; it goes nowhere since ScreenText is empty. */
// FUNCTION: ABH 0x44aba0
void BootScreen(int unused)
{
    ScreenPrintf(10, 5, 0xffff, "ALIENS: EXTERMINATION");
    ScreenPrintf(10, 0x16, 0xffff, "(c) 2005 PlayMechanix.");
    ScreenPrintf(10, 0x38, 0xff00, "Video Game Operating System");
    ScreenPrintf(10, 0x49, 0xff00, "(c) 2000-5 Play Mechanix, Inc.");
    ScreenPrintf(10, 0x62, 0xffff, "Build: %s, %s", "18:29:13", "Dec 21 2006");
    ScreenPrintf(10, 0x73, 0xffff, "Software Revision: %2.2d.%2.2d.%2.2d", 1, 0, 2);
    ScreenPrintf(10, 0xd8, 0xff00, "System Status OK");
    ScreenPrintf(10, 0xf1, 0xffff, "Initializing, Please Wait...");
}

/* Nonzero when p falls outside the view frustum. */
// FUNCTION: ABH 0x44ace0
int PointOffScreen(VEC3 *p)
{
    VEC3 v;
    float sx;
    float sy;
    float s;

    MatTransform(p, g_unk716363C, &v);
    if (v.z < 0.4f) {
        return 1;
    }
    if (v.z > g_frustFar) {
        return 1;
    }
    s = g_frustNear / v.z;
    if ((sx = v.x * s) < g_frustLeft) {
        return 1;
    }
    if (sx > g_frustRight) {
        return 1;
    }
    if ((sy = v.y * s) < g_frustBottom) {
        return 1;
    }
    if (sy > g_frustTop) {
        return 1;
    }
    return 0;
}