/*
 * modres.h - source mod: internal render resolution (src/modres.c).
 *
 * The game draws everything in an 800x600 frame. With this mod it draws into
 * an off-screen buffer of g_modResW x g_modResH (default 2880x2160, 4:3 at
 * 4K height) and scales that to the window or screen at the end of the frame.
 * See docs/mods.md.
 */
#ifndef MODRES_H
#define MODRES_H

extern int   g_modResW, g_modResH;   /* off-screen buffer size */
extern float g_modResScale;          /* g_modResH / 600 */

void  ModResParse(char *cmdline);
void  ModResWindowSize(int *w, int *h);
void  ModResGameMode(char *buf);
void  ModResReshape(int w, int h);
void  ModResBegin(void);
void  ModResPresent(void);
int   ModResMouseX(int x);
int   ModResMouseY(int y);
float ModResLineWidth(float w);
int   ModResStipple(void);
char *ModResPatchShader(char *src);

#endif /* MODRES_H */
