/*
 * modres.c - source mod: internal render resolution.
 *
 * Not part of the original. The game hard-codes an 800x600 frame: the GLUT
 * window or fullscreen mode, the 3D viewport (SetPerspective) and the 2D
 * coordinate space (SetOrtho). This mod keeps the 800x600 coordinate space
 * but renders each frame into a framebuffer object of g_modResW x
 * g_modResH, then scales it to the window with the 4:3 shape kept (black
 * bars when the window is wider or taller).
 *
 * Things measured in pixels, not in the 800x600 space, are scaled by
 * g_modResScale so they keep their size on screen: point-sprite particle
 * sizes and gl_FragCoord in the shaders, line widths and line stipple.
 *
 * Command line: -ires <height> sets the buffer height (width = height * 4/3).
 * The default is 2160. -ires 600 renders at the original size.
 */
#define WIN32_LEAN_AND_MEAN
#include "abh.h"
#include <string.h>
#include <GL/gl.h>

#define GAME_W 800
#define GAME_H 600

/* GL_EXT_framebuffer_object / GL_EXT_framebuffer_blit */
#define GL_FRAMEBUFFER_EXT              0x8D40
#define GL_RENDERBUFFER_EXT             0x8D41
#define GL_READ_FRAMEBUFFER_EXT         0x8CA8
#define GL_DRAW_FRAMEBUFFER_EXT         0x8CA9
#define GL_COLOR_ATTACHMENT0_EXT        0x8CE0
#define GL_DEPTH_ATTACHMENT_EXT         0x8D00
#define GL_FRAMEBUFFER_COMPLETE_EXT     0x8CD5
#define GL_DEPTH_COMPONENT24            0x81A6
#define GL_RGBA8_                       0x8058

typedef void   (APIENTRY *PFN_GENFB)(GLsizei n, GLuint *ids);
typedef void   (APIENTRY *PFN_BINDFB)(GLenum target, GLuint id);
typedef void   (APIENTRY *PFN_FBTEX)(GLenum target, GLenum att, GLenum textarget,
                                     GLuint tex, GLint level);
typedef void   (APIENTRY *PFN_RBSTORAGE)(GLenum target, GLenum fmt, GLsizei w, GLsizei h);
typedef void   (APIENTRY *PFN_FBRB)(GLenum target, GLenum att, GLenum rbtarget, GLuint rb);
typedef GLenum (APIENTRY *PFN_FBSTATUS)(GLenum target);
typedef void   (APIENTRY *PFN_GENMIP)(GLenum target);
typedef void   (APIENTRY *PFN_BLIT)(GLint sx0, GLint sy0, GLint sx1, GLint sy1,
                                    GLint dx0, GLint dy0, GLint dx1, GLint dy1,
                                    GLbitfield mask, GLenum filter);

static PFN_GENFB     s_glGenFramebuffers;
static PFN_BINDFB    s_glBindFramebuffer;
static PFN_FBTEX     s_glFramebufferTexture2D;
static PFN_GENFB     s_glGenRenderbuffers;
static PFN_BINDFB    s_glBindRenderbuffer;
static PFN_RBSTORAGE s_glRenderbufferStorage;
static PFN_FBRB      s_glFramebufferRenderbuffer;
static PFN_FBSTATUS  s_glCheckFramebufferStatus;
static PFN_GENMIP    s_glGenerateMipmap;
static PFN_BLIT      s_glBlitFramebuffer;

int   g_modResW = 2880;
int   g_modResH = 2160;
float g_modResScale = 2160.0f / GAME_H;

static int    s_ready;            /* framebuffer objects created */
static GLuint s_fbo;              /* render target: colour texture + depth */
static GLuint s_readFbo;          /* reads one mip level of the colour texture */
static GLuint s_colorTex;
static GLuint s_depthRb;
static int    s_levels;           /* mip levels of s_colorTex */

/* Window size and the 4:3 area inside it that shows the game. */
static int s_winW = GAME_W, s_winH = GAME_H;
static int s_viewX, s_viewY, s_viewW = GAME_W, s_viewH = GAME_H;

static char s_shaderSrc[0x6000];

/* -ires <height> */
void ModResParse(char *cmdline)
{
    char *p;
    int h;

    p = strstr(cmdline, "-ires");
    if (p) {
        p += 5;
        while (*p == ' ' || *p == '=')
            p++;
        h = 0;
        while (*p >= '0' && *p <= '9')
            h = h * 10 + (*p++ - '0');
        if (h >= 300 && h <= 8640) {
            g_modResH = h & ~1;
            g_modResW = g_modResH * 4 / 3;
        }
    }
    g_modResScale = (float)g_modResH / GAME_H;
}

/* Windowed: a 4:3 window three quarters of the screen height. */
void ModResWindowSize(int *w, int *h)
{
    *h = GetSystemMetrics(SM_CYSCREEN) * 3 / 4;
    if (*h < GAME_H)
        *h = GAME_H;
    *w = *h * 4 / 3;
}

/* Fullscreen: the desktop's own resolution, instead of switching the
   display to 800x600. */
void ModResGameMode(char *buf)
{
    sprintf(buf, "%dx%d:32", GetSystemMetrics(SM_CXSCREEN),
            GetSystemMetrics(SM_CYSCREEN));
}

void ModResReshape(int w, int h)
{
    s_winW = w;
    s_winH = h;
    if (w * 3 > h * 4) {
        s_viewH = h;
        s_viewW = h * 4 / 3;
    } else {
        s_viewW = w;
        s_viewH = w * 3 / 4;
    }
    s_viewX = (w - s_viewW) / 2;
    s_viewY = (h - s_viewH) / 2;
}

static PROC GetProc(char *name)
{
    PROC p;

    p = wglGetProcAddress(name);
    if (!p) {
        sprintf(g_tmpStr, "Internal resolution mod: %s is not available.\r\n", name);
        FatalError(g_tmpStr);
    }
    return p;
}

static void Init(void)
{
    GLint old;
    int n;

    s_glGenFramebuffers = (PFN_GENFB)GetProc("glGenFramebuffersEXT");
    s_glBindFramebuffer = (PFN_BINDFB)GetProc("glBindFramebufferEXT");
    s_glFramebufferTexture2D = (PFN_FBTEX)GetProc("glFramebufferTexture2DEXT");
    s_glGenRenderbuffers = (PFN_GENFB)GetProc("glGenRenderbuffersEXT");
    s_glBindRenderbuffer = (PFN_BINDFB)GetProc("glBindRenderbufferEXT");
    s_glRenderbufferStorage = (PFN_RBSTORAGE)GetProc("glRenderbufferStorageEXT");
    s_glFramebufferRenderbuffer = (PFN_FBRB)GetProc("glFramebufferRenderbufferEXT");
    s_glCheckFramebufferStatus = (PFN_FBSTATUS)GetProc("glCheckFramebufferStatusEXT");
    s_glGenerateMipmap = (PFN_GENMIP)GetProc("glGenerateMipmapEXT");
    s_glBlitFramebuffer = (PFN_BLIT)GetProc("glBlitFramebufferEXT");

    /* Colour texture with a full mip chain, so the final scale-down can
       start from the level nearest the window size. */
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &old);
    glGenTextures(1, &s_colorTex);
    glBindTexture(GL_TEXTURE_2D, s_colorTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8_, g_modResW, g_modResH, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    s_glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, old);
    s_levels = 1;
    for (n = g_modResH; n > 1; n >>= 1)
        s_levels++;

    s_glGenRenderbuffers(1, &s_depthRb);
    s_glBindRenderbuffer(GL_RENDERBUFFER_EXT, s_depthRb);
    s_glRenderbufferStorage(GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT24, g_modResW, g_modResH);
    s_glBindRenderbuffer(GL_RENDERBUFFER_EXT, 0);

    s_glGenFramebuffers(1, &s_fbo);
    s_glBindFramebuffer(GL_FRAMEBUFFER_EXT, s_fbo);
    s_glFramebufferTexture2D(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT,
                             GL_TEXTURE_2D, s_colorTex, 0);
    s_glFramebufferRenderbuffer(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT,
                                GL_RENDERBUFFER_EXT, s_depthRb);
    if (s_glCheckFramebufferStatus(GL_FRAMEBUFFER_EXT) != GL_FRAMEBUFFER_COMPLETE_EXT) {
        sprintf(g_tmpStr, "Internal resolution mod: cannot render at %dx%d.\r\n",
                g_modResW, g_modResH);
        FatalError(g_tmpStr);
    }
    s_glGenFramebuffers(1, &s_readFbo);
    s_glBindFramebuffer(GL_FRAMEBUFFER_EXT, 0);
    s_ready = 1;
}

/* Start of a frame (GlSetup): draw into the off-screen buffer. */
void ModResBegin(void)
{
    if (!s_ready)
        Init();
    s_glBindFramebuffer(GL_FRAMEBUFFER_EXT, s_fbo);
    glViewport(0, 0, g_modResW, g_modResH);
    glLineWidth(g_modResScale);
}

/* End of a frame (GsSwapBuffers): scale the buffer into the window. */
void ModResPresent(void)
{
    GLint old;
    GLfloat clear[4];
    int level;
    int w, h;

    if (!s_ready)
        return;

    /* Scaling down by more than 2 with bilinear filtering skips pixels.
       Start from the smallest mip level that is still at least the size
       of the target area, so the last step is at most 2:1. */
    level = 0;
    while (level + 1 < s_levels && (g_modResH >> (level + 1)) >= s_viewH)
        level++;
    w = g_modResW >> level;
    h = g_modResH >> level;
    if (level > 0) {
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &old);
        glBindTexture(GL_TEXTURE_2D, s_colorTex);
        s_glGenerateMipmap(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, old);
    }
    s_glBindFramebuffer(GL_READ_FRAMEBUFFER_EXT, s_readFbo);
    s_glFramebufferTexture2D(GL_READ_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT,
                             GL_TEXTURE_2D, s_colorTex, level);
    s_glBindFramebuffer(GL_DRAW_FRAMEBUFFER_EXT, 0);

    /* Black bars around the 4:3 area. */
    glGetFloatv(GL_COLOR_CLEAR_VALUE, clear);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glClearColor(clear[0], clear[1], clear[2], clear[3]);

    if (s_viewW > 0 && s_viewH > 0) {
        s_glBlitFramebuffer(0, 0, w, h,
                            s_viewX, s_viewY, s_viewX + s_viewW, s_viewY + s_viewH,
                            GL_COLOR_BUFFER_BIT,
                            (w == s_viewW && h == s_viewH) ? GL_NEAREST : GL_LINEAR);
    }
    s_glBindFramebuffer(GL_FRAMEBUFFER_EXT, 0);
}

/* Window position to the game's 800x600 space. */
int ModResMouseX(int x)
{
    if (s_viewW <= 0)
        return x;
    return (x - s_viewX) * GAME_W / s_viewW;
}

int ModResMouseY(int y)
{
    if (s_viewH <= 0)
        return y;
    return (y - s_viewY) * GAME_H / s_viewH;
}

float ModResLineWidth(float w)
{
    return w * g_modResScale;
}

int ModResStipple(void)
{
    int f;

    f = (int)(g_modResScale + 0.5f);
    if (f < 1)
        f = 1;
    return f;
}

/* Rewrites a GLSL source so pixel sizes follow the render scale:
   "gl_PointSize = e;" becomes "gl_PointSize = ABH_PX * (e);", and
   gl_FragCoord reads give positions in the 800x600 space. The game's
   shaders have no #version line, so the defines can go first. */
char *ModResPatchShader(char *src)
{
    char *d;
    char *end;
    char *p;
    int inSize;

    if (g_modResH == GAME_H)
        return src;
    d = s_shaderSrc;
    end = s_shaderSrc + sizeof(s_shaderSrc) - 64;
    d += sprintf(d, "#define ABH_PX %f\n"
                    "#define abh_FragCoord (gl_FragCoord * vec4(%f, %f, 1.0, 1.0))\n",
                 g_modResScale, 1.0f / g_modResScale, 1.0f / g_modResScale);
    inSize = 0;
    while (*src && d < end) {
        if (strncmp(src, "gl_FragCoord", 12) == 0) {
            strcpy(d, "abh_FragCoord");
            d += 13;
            src += 12;
            continue;
        }
        if (!inSize && strncmp(src, "gl_PointSize", 12) == 0) {
            p = src + 12;
            while (*p == ' ' || *p == '\t')
                p++;
            if (p[0] == '=' && p[1] != '=') {
                strcpy(d, "gl_PointSize = ABH_PX * (");
                d += 25;
                src = p + 1;
                inSize = 1;
                continue;
            }
        }
        if (inSize && (*src == ';' || *src == '\n')) {
            *d++ = ')';
            inSize = 0;
        }
        *d++ = *src++;
    }
    *d = 0;
    return s_shaderSrc;
}
