/*
 * tex.c - textures: a fixed table of 0x400 slots loaded from uncompressed
 * TGA files (or TGA images already in memory), the GL texture units, and
 * a list of the GL textures and display lists created while the level
 * pool is current, so that they can be freed with it.
 */
#include "abh.h"
#include <stdio.h>
#include <string.h>
#include <GL/gl.h>
#include <GL/glu.h>

#define GL_TEXTURE0_ARB 0x84C0
#define GL_TEXTURE1_ARB 0x84C1
#define GL_TEXTURE2_ARB 0x84C2

/* TGA file header. */
#pragma pack(1)
typedef struct TGA_HEADER {
    unsigned char idLen;
    unsigned char cmapType;
    unsigned char imageType;        /* 2: uncompressed true color */
    short cmapStart;
    short cmapLen;
    unsigned char cmapBits;
    short x, y;
    short width, height;            /* 0x0C */
    unsigned char bpp;              /* 0x10 */
    unsigned char desc;             /* 0x11: bit 0x20 top-down */
} TGA_HEADER;
#pragma pack()

/* A GL object to delete in GlFreeAll. */
typedef struct GL_OBJ {
    int type;                       /* 1 display list, 2 texture */
    GLuint id;
} GL_OBJ;

// GLOBAL: ABH 0x609201c
int g_texMem;

// GLOBAL: ABH 0x619a6a0
TEXTURE g_textures[0x400];

// GLOBAL: ABH 0x61b46a0
GL_OBJ g_glObjs[0x2000];

/* Only its address is used (TexUnkData). Type and size unknown. */
// GLOBAL: ABH 0x61c46a0
int g_texUnk61C46A0;

// GLOBAL: ABH 0x66c46a0
int g_texCount;

// GLOBAL: ABH 0x66c46a4
int g_glObjCount;

/* Texture 0: a 64x64 black and white checkerboard. */
// GLOBAL: ABH 0xa058c4
unsigned char g_texChecker[64][64][4];

// FUNCTION: ABH 0x479fe0
void *TexUnkData(void)
{
    return &g_texUnk61C46A0;
}

// FUNCTION: ABH 0x47a010
void TexFree(TEXTURE *t)
{
    g_texMem -= t->w * t->h * 5;
    g_texCount--;
    t->flags = 0;
    t->pool = (void *)-1;
}

/* Frees the textures loaded while pool was current, except the select
 * screen. */
// FUNCTION: ABH 0x47a090
void TexFreePool(void *pool)
{
    TEXTURE *t;
    int i;

    for (i = 0; i < 0x400; i++) {
        t = &g_textures[i];
        if (i != 0x381 && t->pool == pool)
            TexFree(t);
    }
}

// FUNCTION: ABH 0x47a130
void TexMakeChecker(void)
{
    int i;
    int j;
    int c;

    for (i = 0; i < 64; i++) {
        for (j = 0; j < 64; j++) {
            c = (!(i & 8) ^ !(j & 8)) * 255;
            g_texChecker[i][j][0] = c;
            g_texChecker[i][j][1] = c;
            g_texChecker[i][j][2] = c;
            g_texChecker[i][j][3] = 255;
        }
    }
}

// FUNCTION: ABH 0x47a230
int TexInit(void)
{
    TEXTURE *t;
    int i;

    g_texMem = 0;
    g_texCount = 0;
    GlObjReset();
    for (i = 0; i < 0x400; i++) {
        t = &g_textures[i];
        t->flags = 0;
    }
    t = g_textures;
    t->flags |= 1;
    t->pool = 0;
    strcpy(t->name, "DEFAULT");
    TexMakeChecker();
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    t->glId = GlGenTexture();
    glBindTexture(GL_TEXTURE_2D, t->glId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 g_texChecker);
    g_texMem = 0x4000;
    g_texCount = 1;
    TexLoad("dongle.tga", 0x37D, 0);
    TexLoad("rubg.tga", 0x381, 0);
    return 0;
}

/* Loads file into slot id unless the slot is in use. Flag 2: no mipmaps.
 * Returns the default texture on failure. */
// FUNCTION: ABH 0x47a480
TEXTURE *TexLoad(char *file, unsigned int id, int flags)
{
    TEXTURE *t;
    int time;

    if (id < 0 || id >= 0x400) {
        DebugPrintf("FUCK YOU");
        return TexGet(0);
    }
    time = TimerMicroseconds();
    t = &g_textures[id];
    if (t->flags & 1) {
        glBindTexture(GL_TEXTURE_2D, t->glId);
        return t;
    }
    if (!TgaLoad(file, t)) {
        time = TimerMicroseconds() - time;
        time = TimerMicroseconds();
        t->flags |= 1;
        strcpy(t->name, file);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        t->glId = GlGenTexture();
        glBindTexture(GL_TEXTURE_2D, t->glId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        if (flags & 2) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D, 0, t->components, t->w, t->h, 0, t->format,
                         GL_UNSIGNED_BYTE, t->data);
        } else {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            gluBuild2DMipmaps(GL_TEXTURE_2D, t->components, t->w, t->h, t->format,
                              GL_UNSIGNED_BYTE, t->data);
        }
        if (id == 0x381)
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 0.0f);
        else if (g_memPool == 0)
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 1.0f);
        else
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 0.5f);
        PoolRelease(g_memPool, t->data);
        t->pool = g_memPool;
        g_texMem += t->w * t->h * 5;
        g_texCount++;
        time = TimerMicroseconds() - time;
        time = TimerMicroseconds();
        return t;
    }
    return g_textures;
}

// FUNCTION: ABH 0x47a880
void TexClamp(void)
{
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
}

/* Loads name into slot id, replacing what is there unless it is already
 * name. */
// FUNCTION: ABH 0x47a900
TEXTURE *TexReload(char *name, int id)
{
    TEXTURE *t;

    t = &g_textures[id];
    if (t->flags & 1) {
        if (!strcmp(t->name, name))
            return t;
    } else {
        t->glId = GlGenTexture();
        g_texMem += t->w * t->h * 5;
        g_texCount++;
    }
    if (!TgaLoad(name, t)) {
        t->flags |= 1;
        strcpy(t->name, name);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glBindTexture(GL_TEXTURE_2D, t->glId);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        gluBuild2DMipmaps(GL_TEXTURE_2D, t->components, t->w, t->h, t->format,
                          GL_UNSIGNED_BYTE, t->data);
        if (id == 0x381)
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 0.0f);
        else if (g_memPool == 0)
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 1.0f);
        else
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 0.5f);
        PoolRelease((void *)1, t->data);
        t->pool = g_memPool;
        return t;
    }
    return g_textures;
}

// FUNCTION: ABH 0x47abe0
void TexBind(TEXTURE *t)
{
    GLint resident;

    g_glActiveTextureARB(GL_TEXTURE0_ARB);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, t->glId);
    glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_RESIDENT, &resident);
    if (resident == 0)
        DebugPrintf("Tex not resident!");
}

/* Binds t0 and t1 to texture units 0 and 1 (either may be NULL). */
// FUNCTION: ABH 0x47acb0
void TexBind2(TEXTURE *t0, TEXTURE *t1)
{
    GLint resident;

    if (t0) {
        g_glActiveTextureARB(GL_TEXTURE0_ARB);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, t0->glId);
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_RESIDENT, &resident);
        if (resident == 0)
            DebugPrintf("Tex not resident!");
    }
    if (t1) {
        g_glActiveTextureARB(GL_TEXTURE1_ARB);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, t1->glId);
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_RESIDENT, &resident);
        if (resident == 0)
            DebugPrintf("Tex not resident!");
    }
}

// FUNCTION: ABH 0x47ae20
void TexBindUnit2(TEXTURE *t)
{
    g_glActiveTextureARB(GL_TEXTURE2_ARB);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, t->glId);
}

// FUNCTION: ABH 0x47aeb0
void TexBindId(int id)
{
    TexBind(TexGet(id));
}

/* Texture id, or the default texture if it is not loaded. */
// FUNCTION: ABH 0x47af00
TEXTURE *TexGet(int id)
{
    TEXTURE *t;

    if (id & 0x1000)
        return g_textures;
    t = &g_textures[id];
    if (t->flags & 1)
        return t;
    return g_textures;
}

// FUNCTION: ABH 0x47af80
int TexLoaded(int id)
{
    if (g_textures[id].flags & 1)
        return 1;
    return 0;
}

/* Reads n pixels of bpp bytes, swapping BGR(A) to RGB(A). */
// FUNCTION: ABH 0x47afd0
void TgaReadPixels(FILE *fp, int n, int bpp, unsigned char *dst)
{
    unsigned char px[4];
    int i;
    unsigned char *p;

    p = dst;
    if (bpp == 3) {
        for (i = 0; i < n; i++) {
            fread(px, 3, 1, fp);
            *p = px[2];
            p++;
            *p = px[1];
            p++;
            *p = px[0];
            p++;
        }
    } else if (bpp == 4) {
        for (i = 0; i < n; i++) {
            fread(px, 4, 1, fp);
            *p = px[2];
            p++;
            *p = px[1];
            p++;
            *p = px[0];
            p++;
            *p = px[3];
            p++;
        }
    } else {
        fread(dst, n * bpp, 1, fp);
    }
}

/* Reads a 24 or 32 bit uncompressed TGA into t->data (from g_memPool).
 * 0 on success, -1 no file, -2 bad format, -3 out of memory. */
// FUNCTION: ABH 0x47b160
int TgaLoad(char *name, TEXTURE *t)
{
    TGA_HEADER hdr;
    FILE *fp;
    int i;

    fp = DataOpen(name, "rb");
    if (fp == NULL)
        return -1;
    fread(&hdr, 1, sizeof(hdr), fp);
    if (hdr.cmapType) {
        DebugPrintf("ERR %s:%s\n", name, "Pallete found");
        fclose(fp);
        return -2;
    }
    if (hdr.imageType != 2) {
        DebugPrintf("ERR %s:%s\n", name, "Only handling uncompressed true color images");
        fclose(fp);
        return -2;
    }
    if (hdr.cmapLen) {
        DebugPrintf("ERR %s:%s\n", name, "Must use a NO color palette");
        fclose(fp);
        return -2;
    }
    switch (hdr.bpp) {
    case 24:
        t->bpp = 3;
        t->components = GL_RGB;
        t->format = GL_BGR_EXT;
        break;
    case 32:
        t->bpp = 4;
        t->components = GL_RGBA;
        t->format = GL_BGRA_EXT;
        break;
    default:
        DebugPrintf("ERR %s:%s\n", name, "Pixel depth must be 24 or 32 bit");
        fclose(fp);
        return -2;
    }
    t->w = hdr.width;
    t->h = hdr.height;
    t->flags = 0;
    t->data = PoolAlloc(g_memPool, t->w * t->h * t->bpp);
    if (t->data == NULL) {
        fclose(fp);
        return -3;
    }
    if (hdr.idLen)
        fseek(fp, hdr.idLen, SEEK_CUR);
    if (hdr.desc & 0x20) {
        for (i = t->h - 1; i >= 0; i--)
            fread(t->data + i * t->w * t->bpp, hdr.width * t->bpp, 1, fp);
    } else {
        fread(t->data, hdr.width * t->bpp, hdr.height, fp);
    }
    fclose(fp);
    return 0;
}

// FUNCTION: ABH 0x47b4c0
int TexMemUsed(void)
{
    return g_texMem;
}

/* TgaLoad for a TGA file image in memory; t->data points into src. */
// FUNCTION: ABH 0x47b4f0
int TgaParse(unsigned char *src, TEXTURE *t)
{
    TGA_HEADER hdr;

    memcpy(&hdr, src, sizeof(hdr));
    src += sizeof(hdr);
    if (hdr.cmapType)
        return -2;
    if (hdr.imageType != 2)
        return -2;
    if (hdr.cmapLen)
        return -2;
    switch (hdr.bpp) {
    case 24:
        t->bpp = 3;
        t->components = GL_RGB;
        t->format = GL_BGR_EXT;
        break;
    case 32:
        t->bpp = 4;
        t->components = GL_RGBA;
        t->format = GL_BGRA_EXT;
        break;
    default:
        return -2;
    }
    t->w = hdr.width;
    t->h = hdr.height;
    t->flags = 0;
    if (hdr.idLen)
        src += hdr.idLen;
    t->data = src;
    return 0;
}

/* TexReload from a TGA image in memory. */
// FUNCTION: ABH 0x47b670
TEXTURE *TexFromTga(unsigned char *src, int id, int flags)
{
    TEXTURE *t;

    t = &g_textures[id];
    if (t->flags & 1)
        ;
    else {
        t->glId = GlGenTexture();
        g_texMem += t->w * t->h * 5;
        g_texCount++;
    }
    TgaParse(src, t);
    t->flags |= 1;
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glBindTexture(GL_TEXTURE_2D, t->glId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gluBuild2DMipmaps(GL_TEXTURE_2D, t->components, t->w, t->h, t->format,
                      GL_UNSIGNED_BYTE, t->data);
    if (id == 0x381)
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 0.0f);
    else if (g_memPool == 0)
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 1.0f);
    else
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_PRIORITY, 0.5f);
    t->pool = g_memPool;
    return t;
}

// FUNCTION: ABH 0x47b8f0
void GlObjReset(void)
{
    g_glObjCount = 0;
}

/* glGenLists(1), remembered for GlFreeAll while the level pool is
 * current. */
// FUNCTION: ABH 0x47b930
GLuint GlGenList(void)
{
    GLuint id;

    id = glGenLists(1);
    if (g_memPool != (void *)1)
        return id;
    g_glObjs[g_glObjCount].type = 1;
    g_glObjs[g_glObjCount].id = id;
    g_glObjCount++;
    return id;
}

// FUNCTION: ABH 0x47b9d0
GLuint GlGenTexture(void)
{
    GLuint id;

    glGenTextures(1, &id);
    if (g_memPool != (void *)1)
        return id;
    g_glObjs[g_glObjCount].type = 2;
    g_glObjs[g_glObjCount].id = id;
    g_glObjCount++;
    return id;
}

/* Deletes the remembered GL objects, newest first. */
// FUNCTION: ABH 0x47ba80
void GlFreeAll(int unused)
{
    int i;

    glFinish();
    while (g_glObjCount > 0) {
        i = g_glObjCount - 1;
        switch (g_glObjs[i].type) {
        case 1:
            glDeleteLists(g_glObjs[i].id, 1);
            break;
        case 2:
            glDeleteTextures(1, &g_glObjs[i].id);
            break;
        }
        g_glObjCount--;
    }
    glFinish();
}
