/*
 * avi.c - movie playback (attract, gun, select, ending and credits).
 *
 * Each movie is a Video for Windows stream decoded frame by frame with
 * DrawDib into a 512x512 24-bit DIB section, which is copied into texture
 * 0x383 and drawn as a screen quad. The code follows the well-known
 * NeHe lesson 35 player.
 */
#include "abh.h"
#include <vfw.h>
#include <GL/gl.h>

#define AVI_TEX     0x383
#define AVI_COUNT   5

/* One movie, 0xF4 bytes. */
typedef struct AVI {
    AVISTREAMINFO psi;              /* 0x00 */
    PAVISTREAM pavi;                /* 0x8C */
    PGETFRAME pgf;                  /* 0x90 */
    BITMAPINFOHEADER bmih;          /* 0x94 */
    int lastframe;                  /* 0xBC */
    int width;                      /* 0xC0 */
    int height;                     /* 0xC4 */
    char *pdata;                    /* 0xC8 */
    int mpf;                        /* 0xCC: milliseconds per frame */
    int unkD0;
    int frame;                      /* 0xD4 */
    HDRAWDIB hdd;                   /* 0xD8 */
    HBITMAP hBitmap;                /* 0xDC */
    HDC hdc;                        /* 0xE0 */
    unsigned char *data;            /* 0xE4: DIB section pixels */
    int loops;                      /* 0xE8: times played through */
    int repeat;                     /* 0xEC: loop instead of holding the last frame */
    int open;                       /* 0xF0 */
} AVI;

// GLOBAL: ABH 0x6089080
AVI g_avis[AVI_COUNT];

// GLOBAL: ABH 0x6089640
AVI *g_curAvi;

void AviGrabFrame(AVI *avi, int frame);

// FUNCTION: ABH 0x4930e0
void AviOpen(AVI *avi, char *file)
{
    avi->hdd = DrawDibOpen();
    avi->hdc = CreateCompatibleDC(NULL);
    if (AVIStreamOpenFromFile(&avi->pavi, file, streamtypeVIDEO, 0, OF_READ, NULL) != 0) {
        MessageBox(NULL, "Failed To Open The AVI Stream", "Error", MB_OK | MB_ICONEXCLAMATION);
        return;
    }
    AVIStreamInfo(avi->pavi, &avi->psi, sizeof(avi->psi));
    avi->width = avi->psi.rcFrame.right - avi->psi.rcFrame.left;
    avi->height = avi->psi.rcFrame.bottom - avi->psi.rcFrame.top;
    avi->lastframe = AVIStreamLength(avi->pavi) - 1;
    avi->data = NULL;
    avi->mpf = AVIStreamSampleToTime(avi->pavi, avi->lastframe) / avi->lastframe;
    avi->bmih.biSize = sizeof(BITMAPINFOHEADER);
    avi->bmih.biPlanes = 1;
    avi->bmih.biBitCount = 24;
    avi->bmih.biWidth = 512;
    avi->bmih.biHeight = 512;
    avi->bmih.biCompression = BI_RGB;
    avi->hBitmap = CreateDIBSection(avi->hdc, (BITMAPINFO *)&avi->bmih, DIB_RGB_COLORS,
                                    (void **)&avi->data, NULL, 0);
    SelectObject(avi->hdc, avi->hBitmap);
    avi->pgf = AVIStreamGetFrameOpen(avi->pavi, NULL);
    if (avi->pgf == NULL) {
        MessageBox(NULL, "Failed To Open The AVI Frame", "Error", MB_OK | MB_ICONEXCLAMATION);
        return;
    }
    avi->frame = 0;
    avi->unkD0 = 0;
    avi->loops = 0;
    avi->repeat = 0;
    AviGrabFrame(avi, avi->frame);
    avi->open = 1;
}

/* Decodes the current frame (frame is not used) into the texture. */
// FUNCTION: ABH 0x493400
void AviGrabFrame(AVI *avi, int frame)
{
    LPBITMAPINFOHEADER lpbi;

    lpbi = (LPBITMAPINFOHEADER)AVIStreamGetFrame(avi->pgf, avi->frame);
    avi->pdata = (char *)lpbi + lpbi->biSize + lpbi->biClrUsed * sizeof(RGBQUAD);
    DrawDibDraw(avi->hdd, avi->hdc, 0, 0, 512, 512, lpbi, avi->pdata,
                0, 0, avi->width, avi->height, 0);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 512, 512, GL_BGR_EXT, GL_UNSIGNED_BYTE, avi->data);
}

// FUNCTION: ABH 0x493530
void AviClose(AVI *avi)
{
    if (!avi->open)
        return;
    DeleteObject(avi->hBitmap);
    DrawDibClose(avi->hdd);
    AVIStreamGetFrameClose(avi->pgf);
    AVIStreamRelease(avi->pavi);
    AVIFileExit();
    avi->open = 0;
}

/* Sets up texture 0x383 and opens the movies (unless -noavi). */
// FUNCTION: ABH 0x4935f0
int AviPowerup(void)
{
    int i;
    TEXTURE *t;
    void *buf;

    for (i = 0; i < AVI_COUNT; i++)
        g_avis[i].open = 0;
    AVIFileInit();
    t = &g_textures[AVI_TEX];
    t->flags |= 1;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    t->glId = GlGenTexture();
    glBindTexture(GL_TEXTURE_2D, t->glId);
    glEnable(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    buf = PoolAlloc(0, 0x100000);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 512, 512, 0, GL_BGR_EXT, GL_UNSIGNED_BYTE, buf);
    PoolRelease(0, buf);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 0.0f);
    if (!g_optNoAvi) {
        AviOpen(&g_avis[0], "C:\\pc\\aliens\\data\\attract.avi");
        AviOpen(&g_avis[1], "C:\\pc\\aliens\\data\\gunmovie.avi");
        AviOpen(&g_avis[2], "C:\\pc\\aliens\\data\\select.avi");
        AviOpen(&g_avis[3], "C:\\pc\\aliens\\data\\endmovie2.avi");
        AviOpen(&g_avis[4], "C:\\pc\\aliens\\data\\AliensExCredits.avi");
    }
    g_curAvi = &g_avis[0];
    return 0;
}

// FUNCTION: ABH 0x493880
void AviCloseAll(void)
{
    int i;
    AVI *avi;

    for (i = 0; i < AVI_COUNT; i++) {
        avi = &g_avis[i];
        AviClose(avi);
    }
}

/* Rewinds movie n and makes it current; the select movie (2) loops. */
// FUNCTION: ABH 0x493900
void AviSelect(int n)
{
    AVI *avi;

    avi = &g_avis[n];
    avi->frame = 0;
    avi->unkD0 = 0;
    avi->loops = 0;
    avi->repeat = 0;
    if (n == 2)
        avi->repeat = 1;
    g_curAvi = avi;
}

// FUNCTION: ABH 0x4939b0
int AviLoops(void)
{
    AVI *avi;

    avi = g_curAvi;
    return avi->loops;
}

/* Steps the current movie one frame; 1 when it reached the end (or is not
   open), 0 otherwise. */
// FUNCTION: ABH 0x4939f0
int AviAdvance(void)
{
    if (!g_curAvi->open) {
        g_curAvi->loops++;
        return 1;
    }
    g_curAvi->frame++;
    g_unk71633BC = 1;
    if (g_curAvi->frame >= g_curAvi->lastframe) {
        if (g_curAvi->repeat)
            g_curAvi->frame = 0;
        else
            g_curAvi->frame = g_curAvi->lastframe;
        g_curAvi->unkD0 = 0;
        g_curAvi->loops++;
        return 1;
    }
    return 0;
}

/* Full screen, or letterboxed to 800x450. */
// FUNCTION: ABH 0x493b30
void AviDraw(int full)
{
    if (!g_curAvi->open)
        return;
    if (!g_curAvi->pgf)
        return;
    TexBindId(AVI_TEX);
    AviGrabFrame(g_curAvi, g_curAvi->frame);
    if (!full)
        DrawImage(AVI_TEX, 0.0f, 75.0f, 0.0f, 1.0f, 800.0f, 525.0f, 1.0f, 0.0f);
    else
        DrawImage(AVI_TEX, 0.0f, 0.0f, 0.0f, 1.0f, 800.0f, 600.0f, 1.0f, 0.0f);
}
