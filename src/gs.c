/*
 * gs.c - debug output, data file loading, gamma ramp and the OpenGL/GLUT
 * window setup ("gs_init").
 *
 * Original object: functions 0x45F800..0x46087D,
 * .bss 0x690F098..0x690FE80 (debug buffer, file name, gamma ramp, GL info).
 * The next object (HID gun input) starts at 0x4608C0 with data below
 * 0x690F080.
 *
 * glut.h defines static glutInit/glutCreateWindow wrappers (the "ATEXIT
 * hack"); VC6 emits the referenced ones right after gs_init, at 0x4604D0 and
 * 0x460520.
 *
 * <stdlib.h> must not be included: it declares exit() noreturn, and the
 * original keeps the stack cleanup and "return 0" after exit() in
 * GsShutdown. glut.h declares exit() without noreturn. A full <windows.h>
 * pulls stdlib.h in through rpcndr.h, so this file uses WIN32_LEAN_AND_MEAN.
 */
#define WIN32_LEAN_AND_MEAN
#include "abh.h"
#include <stdarg.h>
#include <time.h>
#include <GL/glut.h>

// GLOBAL: ABH 0x690f098
const GLubyte *g_glExtensions;

// GLOBAL: ABH 0x690f1dc
int g_gsUnk690F1DC;

// GLOBAL: ABH 0x690f1e0
int g_window;

// GLOBAL: ABH 0x690f1e4
const GLubyte *g_glVersion;

// GLOBAL: ABH 0x690f1e8
const GLubyte *g_glRenderer;

// GLOBAL: ABH 0x690f1ec
const GLubyte *g_glVendor;

/* red, green, blue (SetDeviceGammaRamp layout) */
// GLOBAL: ABH 0x690f200
WORD g_gammaRamp[3][256];

/* size unknown */
// GLOBAL: ABH 0x690f800
char g_fileName[256];

/* size unknown */
// GLOBAL: ABH 0x690fe80
char g_debugBuf[1024];

// FUNCTION: ABH 0x45f800
void __cdecl DebugPrintf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsprintf(g_debugBuf, fmt, ap);
    va_end(ap);
    if (g_optMessages)
        ConsolePrint(g_debugBuf);
}

// FUNCTION: ABH 0x45f880
char *MakeTempFileName(char *prefix)
{
    time_t now;
    struct tm *t;

    time(&now);
    t = localtime(&now);
    sprintf(g_fileName, "c:\\PC\\ALIENS\\TEMP\\%s%04d%02d%02d_%02d%02d%02d", prefix,
            t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
            t->tm_hour, t->tm_min, t->tm_sec);
    return g_fileName;
}

// FUNCTION: ABH 0x45f940
FILE *DataOpen(char *name, char *mode)
{
    FILE *f;

    sprintf(g_fileName, "c:\\PC\\ALIENS\\DATA\\%s", name);
    f = fopen(g_fileName, mode);
    if (!f)
        DebugPrintf("FILE ERROR %s", name);
    return f;
}

// FUNCTION: ABH 0x45f9e0
int fload_alloc(char *name, void **buf)
{
    int size;
    FILE *f;

    f = DataOpen(name, "rb");
    if (!f) {
        DebugPrintf("Error opening file %s in fload_alloc\n", name);
        return -1;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    *buf = PoolAlloc(g_memPool, size);
    fread(*buf, 1, size, f);
    fclose(f);
    return size;
}

// FUNCTION: ABH 0x45fae0
int fload_open(char *name, FLOAD *fl)
{
    if (fl->fp) {
        DebugPrintf("ERROR. FIle already open");
        fclose(fl->fp);
        fl->fp = 0;
    }
    fl->fp = DataOpen(name, "rb");
    if (!fl->fp) {
        DebugPrintf("Error opening file %s in fload_alloc\n", name);
        return -1;
    }
    fseek(fl->fp, 0, SEEK_END);
    fl->size = ftell(fl->fp);
    fseek(fl->fp, 0, SEEK_SET);
    fl->pos = 0;
    fl->state = FLOAD_READING;
    return fl->size;
}

/* Reads in 16 KB chunks until timeLimit microseconds have passed. */
// FUNCTION: ABH 0x45fc00
int fload_partial(FLOAD *fl, unsigned int timeLimit)
{
    int chunk;
    int remain;
    size_t got;
    unsigned int start;

    got = 0;
    start = TimerMicroseconds();
    while (TimerMicroseconds() - start < timeLimit) {
        chunk = 0x4000;
        remain = fl->size - fl->pos;
        if (remain < chunk)
            chunk = remain;
        switch (fl->state) {
        case FLOAD_READING:
            got = fread(fl->buf + fl->pos, 1, chunk, fl->fp);
            if (chunk != got) {
                DebugPrintf("Error reading file fload_partial\n");
                return -1;
            }
            fl->pos += got;
            if (fl->pos == fl->size)
                fl->state = FLOAD_READ;
            break;
        case FLOAD_READ:
            fclose(fl->fp);
            fl->fp = 0;
            fl->state = FLOAD_DONE;
            return 0;
        }
    }
    return got;
}

// FUNCTION: ABH 0x45fd70
void SetGamma(int level)
{
    HDC hdc;
    int i;
    BOOL ok;
    int v;

    level = level * 5;
    level = level + 128;
    hdc = GetDC(NULL);
    if (hdc) {
        for (i = 0; i < 256; i++) {
            v = i * (level + 128);
            if (v > 0xFFFF)
                v = 0xFFFF;
            if (v < 0)
                v = 0;
            g_gammaRamp[2][i] = (WORD)v;
            g_gammaRamp[1][i] = (WORD)v;
            g_gammaRamp[0][i] = (WORD)v;
        }
        ok = SetDeviceGammaRamp(hdc, g_gammaRamp);
    }
    ReleaseDC(NULL, hdc);
}

// FUNCTION: ABH 0x45fec0
void ApplyGammaSetting(void)
{
    int level;

    level = SettingGet(SET_GAMMA);
    SetGamma(level);
}

// FUNCTION: ABH 0x45ff10
void GlFinish(void)
{
    glFinish();
}

// FUNCTION: ABH 0x45ff60
void SetPerspective(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(g_frustLeft, g_frustRight, g_frustBottom, g_frustTop,
              g_frustNear, g_frustFar);
    glViewport(0, 0, g_modResW, g_modResH);   /* mod: was 800x600 */
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

/* 800x600 screen coordinates, origin top left. */
// FUNCTION: ABH 0x460080
void SetOrtho(void)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, 800.0, 0.0, 600.0, -1.0, 1.0);
    glScalef(1.0f, -1.0f, 1.0f);
    glTranslatef(0.0f, -600.0f, 0.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// FUNCTION: ABH 0x460190
void GLUTCALLBACK Reshape(int width, int height)
{
    GLenum err;
    GLint texUnits;

    glViewport(0, 0, width, height);
    ModResReshape(width, height);   /* mod */
    SetOrtho();
    err = 0;
    err = glGetError();
    g_glVendor = glGetString(GL_VENDOR);
    err = glGetError();
    g_glRenderer = glGetString(GL_RENDERER);
    err = glGetError();
    g_glVersion = glGetString(GL_VERSION);
    err = glGetError();
    g_glExtensions = glGetString(GL_EXTENSIONS);
    err = glGetError();
    glGetIntegerv(0x84E2 /* GL_MAX_TEXTURE_UNITS_ARB */, &texUnits);
    ApplyGammaSetting();
}

// FUNCTION: ABH 0x460310
int gs_init(int argc, char **argv)
{
    int winW, winH;

    StartLog("gs_init");
    glutInit(&argc, argv);
    StartLog("glutInit");
    /* mod: window sized for the screen, fullscreen at the desktop
       resolution (was 800x600 for both) */
    ModResWindowSize(&winW, &winH);
    glutInitWindowSize(winW, winH);
    glutInitWindowPosition(470, 10);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    StartLog("glutInitWindow");
    if (g_optFullscreen) {
        ModResGameMode(g_tmpStr);
        glutGameModeString(g_tmpStr);
        g_window = glutEnterGameMode();
    } else {
        g_window = glutCreateWindow("Aliens: Extermination");
    }
    StartLog("glutCreateWindow");
    glutSetWindow(g_window);
    glutSetCursor(GLUT_CURSOR_NONE);
    StartLog("glutSetWindow");
    ZsysPowerup();
    StartLog("zsys_powerup");
    g_gsUnk690F1DC = 0;
    glutMotionFunc(MouseMotion);
    glutPassiveMotionFunc(MouseMotion);
    glutMouseFunc(MouseButton);
    glutKeyboardFunc(KeyDown);
    glutSpecialFunc(SpecialKeyDown);
    glutDisplayFunc(Display);
    glutReshapeFunc(Reshape);
    StartLog("going to main");
    glutShowWindow();
    glutMainLoop();
    return 0;
}

// LIBRARY: ABH 0x4604d0
// glutInit_ATEXIT_HACK

// LIBRARY: ABH 0x460520
// glutCreateWindow_ATEXIT_HACK

// FUNCTION: ABH 0x460570
int GsShutdown(void)
{
    SetGamma(0);
    SoundStopAll();
    Unk4957E0();
    AviCloseAll();
    glutDestroyWindow(g_window);
    exit(0);
    return 0;
}

// FUNCTION: ABH 0x4605e0
void GlSetup(void)
{
    GLfloat color[4];

    ModResBegin();   /* mod: draw the frame off screen */
    color[0] = g_clearRed;
    color[1] = g_clearGreen;
    color[2] = g_clearBlue;
    color[3] = g_clearAlpha;
    if (g_visionTex)
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    else
        glClearColor(color[0], color[1], color[2], color[3]);
    SetFog(color);
    GlSetState(0xB01);
    glDepthFunc(GL_LEQUAL);
    glShadeModel(GL_SMOOTH);
    glDisable(GL_DITHER);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glutPostRedisplay();
}

// FUNCTION: ABH 0x460740
void GsSwapBuffers(void)
{
    ModResPresent();   /* mod */
    glutSwapBuffers();
}

// FUNCTION: ABH 0x460780
void SetFog(GLfloat *color)
{
    glEnable(GL_FOG);
    glFogfv(GL_FOG_COLOR, color);
    glFogf(GL_FOG_START, g_fogScale * g_fogStart);
    glFogf(GL_FOG_END, g_fogScale * g_fogEnd);
    if (g_debugFlags & 0x4000000) {
        glFogf(GL_FOG_START, 100.0f);
        glFogf(GL_FOG_END, 200.0f);
        glFogf(GL_FOG_DENSITY, 0.1f);
    }
}
