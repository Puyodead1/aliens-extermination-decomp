/*
 * zg.c - low-level drawing layer: GL extension loading, model display
 * lists, screen-space rectangles, lines and images, billboards, and the
 * clear and fog settings.
 *
 * Colours are packed RGBA, red in the low byte.
 */
#include "abh.h"
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Quad for DrawRect and friends (format 3). */
// GLOBAL: ABH 0x608fb80
VTX3 g_rectVerts[4];

/* Triangle for DrawTriClipped (format 2). */
// GLOBAL: ABH 0x608fc20
VTX2 g_triVerts[3];

// GLOBAL: ABH 0x60907e0
char g_extError[1024];

/* Quad for the DrawImage family (format 2). */
// GLOBAL: ABH 0x6090c00
VTX2 g_imageVerts[4];

/* Quad for the billboards (format 2). */
// GLOBAL: ABH 0x60900c0
VTX2 g_billboardVerts[4];

/* Line stipple patterns of DrawLine3D and DrawLine3DWidth, random
   every frame for a crackling beam. */
// GLOBAL: ABH 0xa0a59c
unsigned short g_stipple0;

// GLOBAL: ABH 0xa0a59e
unsigned short g_stipple1;

/* Extension entry points (ZgLoadExtensions). The game only calls some of
   them; the rest keep the generic PROC type. */
// GLOBAL: ABH 0x608fc94
PROC g_glBlendEquation;

// GLOBAL: ABH 0x6090134
PROC g_glPointParameterfARB;

// GLOBAL: ABH 0x608fb64
PROC g_glPointParameterfvARB;

// GLOBAL: ABH 0x6090be0
void (__stdcall *g_glActiveTextureARB)(unsigned int unit);

// GLOBAL: ABH 0x60907b4
void (__stdcall *g_glClientActiveTextureARB)(unsigned int unit);

// GLOBAL: ABH 0x6090124
PROC g_glDeleteObjectARB;

// GLOBAL: ABH 0x608ab48
PROC g_glGetHandleARB;

// GLOBAL: ABH 0x608fc98
PROC g_glDetachObjectARB;

// GLOBAL: ABH 0x608fc00
unsigned int (__stdcall *g_glCreateShaderObjectARB)(unsigned int type);

// GLOBAL: ABH 0x608ab44
void (__stdcall *g_glShaderSourceARB)(unsigned int sh, int count, char **src, int *len);

// GLOBAL: ABH 0x608fb60
void (__stdcall *g_glCompileShaderARB)(unsigned int sh);

// GLOBAL: ABH 0x608fc7c
unsigned int (__stdcall *g_glCreateProgramObjectARB)(void);

// GLOBAL: ABH 0x6091478
void (__stdcall *g_glAttachObjectARB)(unsigned int prog, unsigned int sh);

// GLOBAL: ABH 0x608fc70
void (__stdcall *g_glLinkProgramARB)(unsigned int prog);

// GLOBAL: ABH 0x6090120
void (__stdcall *g_glUseProgramObjectARB)(unsigned int prog);

// GLOBAL: ABH 0x608fc68
PROC g_glValidateProgramARB;

// GLOBAL: ABH 0x608fc88
void (__stdcall *g_glUniform1fARB)(int loc, float x);

// GLOBAL: ABH 0x6090130
PROC g_glUniform2fARB;

// GLOBAL: ABH 0x6091464
void (__stdcall *g_glUniform3fARB)(int loc, float x, float y, float z);

// GLOBAL: ABH 0x6090128
void (__stdcall *g_glUniform4fARB)(int loc, float x, float y, float z, float w);

// GLOBAL: ABH 0x60907b8
void (__stdcall *g_glUniform1iARB)(int loc, int x);

// GLOBAL: ABH 0x6091470
PROC g_glUniform2iARB;

// GLOBAL: ABH 0x608ab50
PROC g_glUniform3iARB;

// GLOBAL: ABH 0x608fc78
PROC g_glUniform4iARB;

// GLOBAL: ABH 0x609012c
PROC g_glUniform1fvARB;

// GLOBAL: ABH 0x6090138
PROC g_glUniform2fvARB;

// GLOBAL: ABH 0x60907bc
PROC g_glUniform3fvARB;

// GLOBAL: ABH 0x608fc08
PROC g_glUniform4fvARB;

// GLOBAL: ABH 0x6091468
PROC g_glUniform1ivARB;

// GLOBAL: ABH 0x609147c
PROC g_glUniform2ivARB;

// GLOBAL: ABH 0x60907c4
PROC g_glUniform3ivARB;

// GLOBAL: ABH 0x608fc74
PROC g_glUniform4ivARB;

// GLOBAL: ABH 0x608fc04
PROC g_glUniformMatrix2fvARB;

// GLOBAL: ABH 0x608fc90
PROC g_glUniformMatrix3fvARB;

// GLOBAL: ABH 0x608fc84
PROC g_glUniformMatrix4fvARB;

// GLOBAL: ABH 0x6091460
PROC g_glGetObjectParameterfvARB;

// GLOBAL: ABH 0x6090144
PROC g_glGetObjectParameterivARB;

// GLOBAL: ABH 0x6089644
void (__stdcall *g_glGetInfoLogARB)(unsigned int obj, int max, int *len, char *log);

// GLOBAL: ABH 0x608ab40
PROC g_glGetAttachedObjectsARB;

// GLOBAL: ABH 0x6091480
int (__stdcall *g_glGetUniformLocationARB)(unsigned int prog, char *name);

// GLOBAL: ABH 0x6090be4
PROC g_glGetActiveUniformARB;

// GLOBAL: ABH 0x6090140
PROC g_glGetUniformfvARB;

// GLOBAL: ABH 0x608fc80
PROC g_glGetUniformivARB;

// GLOBAL: ABH 0x6091484
PROC g_glGetShaderSourceARB;

// GLOBAL: ABH 0x609146c
PROC g_glBindAttribLocationARB;

// GLOBAL: ABH 0x608ab4c
PROC g_glGetActiveAttribARB;

// GLOBAL: ABH 0x608fc8c
int (__stdcall *g_glGetAttribLocationARB)(unsigned int prog, char *name);

// GLOBAL: ABH 0x6091474
void (__stdcall *g_glVertexAttribPointerARB)(unsigned int index, int size, unsigned int type,
                                            unsigned char norm, int stride, void *ptr);

// GLOBAL: ABH 0x60907c0
void (__stdcall *g_glEnableVertexAttribArrayARB)(unsigned int index);

// GLOBAL: ABH 0x60900a0
void (__stdcall *g_glDisableVertexAttribArrayARB)(unsigned int index);

// FUNCTION: ABH 0x48eb50
int ZgPowerup(void)
{
    StartLog("zg_powerup start");
    ZgLoadExtensions();
    StartLog("zg_extension_powerup");
    ShaderLoadAll();
    StartLog("zg_shader_powerup");
    g_curGlState = -1;
    g_curVertFmt = -1;
    g_arrColor = 0;
    g_arrNormal = 0;
    g_arrTex0 = 0;
    g_arrTex1 = 0;
    g_arrVertex = 0;
    g_unk609079C = 0;
    g_focalX = 1024.0f;
    g_focalY = 1024.0f;
    g_screenCX = 400.0f;
    g_screenCY = 300.0f;
    ZgSetClearColor(0xFFFFFFFF);
    ZgSetFogStart(0.2f);
    ZgSetFogEnd(1.0f);
    StartLog("zg_powerup done");
    return 0;
}

// FUNCTION: ABH 0x48ec80
void ModelDraw(MODEL *m)
{
    m->bind(m);
    if (m->hasList)
        glCallList(m->list);
    else
        MeshDrawStrips((MESH *)m);
}

/* Flashes with the frame counter: every other 32 frames the model is drawn
   with the plain program 1. */
// FUNCTION: ABH 0x48ed10
void ModelDrawBlink(MODEL *m)
{
    m->bind(m);
    if (g_unk71637D0 & 0x20)
        ShaderSet(0xB01, m->fmt, m->verts);
    if (m->hasList)
        glCallList(m->list);
    else
        MeshDrawStrips((MESH *)m);
}

// FUNCTION: ABH 0x48edc0
void ModelDrawTinted(MODEL *m)
{
    float c[3];
    float a;

    m->bind(m);
    if (m->color) {
        ShaderSet(0xF05, m->fmt, m->verts);
        c[0] = (m->color & 0xFF) / 255.0f;
        c[1] = ((m->color >> 8) & 0xFF) / 255.0f;
        c[2] = ((m->color >> 16) & 0xFF) / 255.0f;
        a = ((m->color >> 24) & 0xFF) / 255.0f;
        ShaderSetKC(a, c);
    }
    if (m->hasList)
        glCallList(m->list);
    else
        MeshDrawStrips((MESH *)m);
}

/* X-ray outline; green unless the model has a colour of its own. */
// FUNCTION: ABH 0x48ef40
void ModelDrawXray(MODEL *m, float *rect)
{
    VEC3 c = { 0.0f, 1.0f, 0.0f };

    m->bind(m);
    if (m->color) {
        ShaderSet(0xF10, m->fmt, m->verts);
        c.x = (m->color & 0xFF) / 255.0f;
        c.y = ((m->color >> 8) & 0xFF) / 255.0f;
        c.z = ((m->color >> 16) & 0xFF) / 255.0f;
        ShaderSetXray(&c, rect, ((m->color >> 24) & 0xFF) / 255.0f);
    } else {
        ShaderSet(0xF10, m->fmt, m->verts);
        c.x = 0.0f;
        c.y = 1.0f;
        c.z = 0.0f;
        ShaderSetXray(&c, rect, 1.0f);
    }
    if (m->hasList)
        glCallList(m->list);
    else
        MeshDrawStrips((MESH *)m);
}

// FUNCTION: ABH 0x48f120
int ZgListBytes(void)
{
    return g_unk609079C;
}

/* Estimated display-list size of a model. */
// FUNCTION: ABH 0x48f150
int ModelListBytes(MODEL *m)
{
    return m->vertCount * 64;
}

// FUNCTION: ABH 0x48f190
void ModelCompile(MODEL *m)
{
    int saved;

    saved = g_visionTex;
    g_visionTex = 0;
    m->bind(m);
    m->list = GlGenList();
    glNewList(m->list, GL_COMPILE);
    MeshDrawStrips((MESH *)m);
    glEndList();
    m->hasList = 1;
    g_visionTex = saved;
    g_unk609079C += ModelListBytes(m);
}

/* Only the byte count; the list itself is left to GL teardown. */
// FUNCTION: ABH 0x48f280
void ModelRelease(MODEL *m)
{
    if (m->hasList) {
        g_unk609079C -= ModelListBytes(m);
        if (g_unk609079C < 0)
            DebugPrintf("FATAL ERROR");
    }
}

// FUNCTION: ABH 0x48f300
void MeshDrawStrips(MESH *mesh)
{
    int len;
    int first;
    int n;
    int *p;

    first = 0;
    n = mesh->idxCount;
    p = mesh->idx;
    while (n) {
        len = *p++;
        n--;
        glDrawArrays(GL_TRIANGLE_STRIP, first, len);
        first += len;
    }
}

// FUNCTION: ABH 0x48f3b0
void MeshDrawWire(MESH *mesh)
{
    int len;
    int first;
    int n;
    int *p;

    first = 0;
    n = mesh->idxCount;
    p = mesh->idx;
    while (n) {
        len = *p++;
        n--;
        glDrawArrays(GL_LINE_STRIP, first, len);
        first += len;
    }
}

// FUNCTION: ABH 0x48f460
void ZgLoadTextures(void)
{
    TexLoad("PERMHQ.TGA", 1, 2);
    TexLoad("JAPAN.TGA", 0x379, 2);
    TexLoad("muzzle.tga", 0x49, 0);
    TexLoad("ir_mask.tga", 0x37A, 0);
    TexClamp();
    TexLoad("xray.tga", 0x4D, 0);
    TexLoad("infrared.tga", 0x4E, 0);
    TexLoad("uv.tga", 0x4F, 0);
    TexLoad("venom.tga", 0x45, 0);
    TexLoad("tower_arc.tga", 0x48, 0);
    ModelsInit();
    SkinInit();
    AnimLoadAll();
    AiNop();
    EffectsInit();
    HierLoadAll();
    g_unk7163934 = 1;
    g_unk7163920 = 1;
}

// FUNCTION: ABH 0x48f5a0
int Unk48F5A0(void)
{
    return 0;
}

/* The quad writers below store z through vertex 0 every time, so only
   vertex 0 gets an explicit z (the others keep what they had). */
// FUNCTION: ABH 0x48f5d0
void DrawRect(float x0, float y0, float x1, float y1, unsigned int color)
{
    int i;

    ShaderSet(0x604, 3, g_rectVerts);
    g_rectVerts[0].pos.x = x0;
    g_rectVerts[0].pos.y = y0;
    g_rectVerts[0].pos.z = 0.0f;
    g_rectVerts[1].pos.x = x0;
    g_rectVerts[1].pos.y = y1;
    g_rectVerts[0].pos.z = 0.0f;
    g_rectVerts[2].pos.x = x1;
    g_rectVerts[2].pos.y = y0;
    g_rectVerts[0].pos.z = 0.0f;
    g_rectVerts[3].pos.x = x1;
    g_rectVerts[3].pos.y = y1;
    g_rectVerts[0].pos.z = 0.0f;
    for (i = 0; i < 4; i++) {
        g_rectVerts[i].color[0] = (color & 0xFF) / 255.0f;
        g_rectVerts[i].color[1] = ((color >> 8) & 0xFF) / 255.0f;
        g_rectVerts[i].color[2] = ((color >> 16) & 0xFF) / 255.0f;
        g_rectVerts[i].color[3] = ((color >> 24) & 0xFF) / 255.0f;
    }
    ShaderDrawStrip(4);
}

// FUNCTION: ABH 0x48f7c0
void DrawTri(float x0, float y0, float x1, float y1, float x2, float y2,
             unsigned int color)
{
    int i;

    ShaderSet(0x604, 3, g_rectVerts);
    g_rectVerts[0].pos.x = x0;
    g_rectVerts[0].pos.y = y0;
    g_rectVerts[0].pos.z = 0.5f;
    g_rectVerts[1].pos.x = x1;
    g_rectVerts[1].pos.y = y1;
    g_rectVerts[0].pos.z = 0.5f;
    g_rectVerts[2].pos.x = x2;
    g_rectVerts[2].pos.y = y2;
    g_rectVerts[0].pos.z = 0.5f;
    for (i = 0; i < 3; i++) {
        g_rectVerts[i].color[0] = (color & 0xFF) / 255.0f;
        g_rectVerts[i].color[1] = ((color >> 8) & 0xFF) / 255.0f;
        g_rectVerts[i].color[2] = ((color >> 16) & 0xFF) / 255.0f;
        g_rectVerts[i].color[3] = ((color >> 24) & 0xFF) / 255.0f;
    }
    ShaderDrawStrip(3);
}

/* Additive stippled beam between two world points. */
// FUNCTION: ABH 0x48f990
void DrawLine3D(VEC3 *a, VEC3 *b, float alpha, float *color)
{
    GlLoadMatrix(g_viewMatrix);
    GlSetState(0x605);
    ShaderUse(5);
    ShaderSetKC(alpha, color);
    glLineWidth(ModResLineWidth(2.0f));   /* mod: line sizes follow the render scale */
    g_stipple0 = rand() & 0xFFFF;
    glLineStipple(ModResStipple(), g_stipple0);
    glEnable(GL_LINE_STIPPLE);
    glBlendFunc(GL_ONE, GL_ONE);
    glBegin(GL_LINES);
    glVertex3f(a->x, a->y, a->z);
    glVertex3f(b->x, b->y, b->z);
    glEnd();
    glLineWidth(ModResLineWidth(1.0f));
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LINE_STIPPLE);
}

// FUNCTION: ABH 0x48fb60
void DrawLine3DWidth(VEC3 *a, VEC3 *b, float alpha, float *color, float width)
{
    GlLoadMatrix(g_viewMatrix);
    GlSetState(0x605);
    ShaderUse(5);
    ShaderSetKC(alpha, color);
    glLineWidth(ModResLineWidth(width));   /* mod */
    g_stipple1 = rand() & 0xFFFF;
    glLineStipple(ModResStipple(), g_stipple1);
    glEnable(GL_LINE_STIPPLE);
    glBlendFunc(GL_ONE, GL_ONE);
    glBegin(GL_LINES);
    glVertex3f(a->x, a->y, a->z);
    glVertex3f(b->x, b->y, b->z);
    glEnd();
    glLineWidth(ModResLineWidth(1.0f));
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LINE_STIPPLE);
}

// FUNCTION: ABH 0x48fd20
void DrawLine(float x0, float y0, float x1, float y1, unsigned int color)
{
    float c[3];
    float a;

    c[0] = (color & 0xFF) / 255.0f;
    c[1] = ((color >> 8) & 0xFF) / 255.0f;
    c[2] = ((color >> 16) & 0xFF) / 255.0f;
    a = ((color >> 24) & 0xFF) / 255.0f;
    GlSetState(0x605);
    ShaderUse(5);
    ShaderSetKC(a, c);
    glBegin(GL_LINES);
    glVertex3f(x0, y0, 1.0f);
    glVertex3f(x1, y1, 1.0f);
    glEnd();
}

/* Horizontal gradient from left (x0) to right (x1). */
// FUNCTION: ABH 0x48fea0
void DrawGradientRect(float x0, float y0, float x1, float y1,
                      unsigned int left, unsigned int right)
{
    ShaderSet(0x604, 3, g_rectVerts);
    g_rectVerts[0].pos.x = x0;
    g_rectVerts[0].pos.y = y0;
    g_rectVerts[0].pos.z = 0.0f;
    g_rectVerts[1].pos.x = x0;
    g_rectVerts[1].pos.y = y1;
    g_rectVerts[0].pos.z = 0.0f;
    g_rectVerts[2].pos.x = x1;
    g_rectVerts[2].pos.y = y0;
    g_rectVerts[0].pos.z = 0.0f;
    g_rectVerts[3].pos.x = x1;
    g_rectVerts[3].pos.y = y1;
    g_rectVerts[0].pos.z = 0.0f;
    g_rectVerts[0].color[0] = (left & 0xFF) / 255.0f;
    g_rectVerts[0].color[1] = ((left >> 8) & 0xFF) / 255.0f;
    g_rectVerts[0].color[2] = ((left >> 16) & 0xFF) / 255.0f;
    g_rectVerts[0].color[3] = ((left >> 24) & 0xFF) / 255.0f;
    g_rectVerts[1].color[0] = (left & 0xFF) / 255.0f;
    g_rectVerts[1].color[1] = ((left >> 8) & 0xFF) / 255.0f;
    g_rectVerts[1].color[2] = ((left >> 16) & 0xFF) / 255.0f;
    g_rectVerts[1].color[3] = ((left >> 24) & 0xFF) / 255.0f;
    g_rectVerts[2].color[0] = (right & 0xFF) / 255.0f;
    g_rectVerts[2].color[1] = ((right >> 8) & 0xFF) / 255.0f;
    g_rectVerts[2].color[2] = ((right >> 16) & 0xFF) / 255.0f;
    g_rectVerts[2].color[3] = ((right >> 24) & 0xFF) / 255.0f;
    g_rectVerts[3].color[0] = (right & 0xFF) / 255.0f;
    g_rectVerts[3].color[1] = ((right >> 8) & 0xFF) / 255.0f;
    g_rectVerts[3].color[2] = ((right >> 16) & 0xFF) / 255.0f;
    g_rectVerts[3].color[3] = ((right >> 24) & 0xFF) / 255.0f;
    ShaderDrawStrip(4);
}

/* Solid middle with both ends fading to the edge colour. */
// FUNCTION: ABH 0x490280
void DrawFadeRect(float x0, float y0, float x1, float y1,
                  unsigned int edge, unsigned int fill, float width)
{
    DrawGradientRect(x0, y0, x0 + width, y1, edge, fill);
    DrawRect(x0 + width, y0, x1 - width, y1, fill);
    DrawGradientRect(x1 - width, y0, x1, y1, fill, edge);
}

// FUNCTION: ABH 0x490340
void Unk490340(float x0, float y0, float x1, float y1,
               unsigned int c1, unsigned int c2)
{
}

/* Filled rectangle with a border; the border takes the fill's alpha. */
// FUNCTION: ABH 0x490380
void DrawBorderRect(float x0, float y0, float x1, float y1,
                    unsigned int border, unsigned int fill, float width)
{
    border &= 0xFFFFFF;
    border |= fill;
    DrawRect(x0, y0, x1, y0 + width, border);
    y0 += width;
    DrawRect(x0, y1, x1, y1 - width, border);
    y1 -= width;
    DrawRect(x0, y0, x0 + width, y1, border);
    x0 += width;
    DrawRect(x1 - width, y0, x1, y1, border);
    x1 -= width;
    DrawRect(x0, y0, x1, y1, fill);
}

// FUNCTION: ABH 0x4904c0
void DrawBorder(float x0, float y0, float x1, float y1, unsigned int color,
                float width)
{
    DrawRect(x0, y0, x1, y0 + width, color);
    y0 += width;
    DrawRect(x0, y1, x1, y1 - width, color);
    y1 -= width;
    DrawRect(x0, y0, x0 + width, y1, color);
    x0 += width;
    DrawRect(x1 - width, y0, x1, y1, color);
    x1 -= width;
}

// FUNCTION: ABH 0x4905c0
void DrawImage(int tex, float x0, float y0, float u0, float v0,
               float x1, float y1, float u1, float v1)
{
    VTX2 *v;

    TexBindId(tex);
    v = g_imageVerts;
    v->pos.x = x0;
    v->pos.y = y0;
    v->pos.z = 0.0f;
    v->u = u0;
    v->v = v0;
    v->color = 0xFFFFFFFF;
    v++;
    v->pos.x = x0;
    v->pos.y = y1;
    v->pos.z = 0.0f;
    v->u = u0;
    v->v = v1;
    v->color = 0xFFFFFFFF;
    v++;
    v->pos.x = x1;
    v->pos.y = y0;
    v->pos.z = 0.0f;
    v->u = u1;
    v->v = v0;
    v->color = 0xFFFFFFFF;
    v++;
    v->pos.x = x1;
    v->pos.y = y1;
    v->pos.z = 0.0f;
    v->u = u1;
    v->v = v1;
    v->color = 0xFFFFFFFF;
    v++;
    ShaderSet(0x403, 2, g_imageVerts);
    ShaderDrawStrip(4);
}

// FUNCTION: ABH 0x490780
void DrawImageColor(int tex, float x0, float y0, float u0, float v0,
                    float x1, float y1, float u1, float v1, unsigned int color)
{
    VTX2 *v;

    TexBindId(tex);
    v = g_imageVerts;
    v->pos.x = x0;
    v->pos.y = y0;
    v->pos.z = 0.5f;
    v->u = u0;
    v->v = v0;
    v->color = color;
    v++;
    v->pos.x = x0;
    v->pos.y = y1;
    v->pos.z = 0.5f;
    v->u = u0;
    v->v = v1;
    v->color = color;
    v++;
    v->pos.x = x1;
    v->pos.y = y0;
    v->pos.z = 0.5f;
    v->u = u1;
    v->v = v0;
    v->color = color;
    v++;
    v->pos.x = x1;
    v->pos.y = y1;
    v->pos.z = 0.5f;
    v->u = u1;
    v->v = v1;
    v->color = color;
    v++;
    ShaderSet(0x403, 2, g_imageVerts);
    ShaderDrawStrip(4);
}

/* As DrawImageColor, with the corners transformed by m. */
// FUNCTION: ABH 0x490940
void DrawImageXform(int tex, float x0, float y0, float u0, float v0,
                    float x1, float y1, float u1, float v1, unsigned int color,
                    float *m)
{
    VTX2 *v;

    TexBindId(tex);
    v = g_imageVerts;
    v->pos.x = x0;
    v->pos.y = y0;
    v->pos.z = 0.5f;
    MatTransform(&v->pos, m, &v->pos);
    v->u = u0;
    v->v = v0;
    v->color = color;
    v++;
    v->pos.x = x0;
    v->pos.y = y1;
    v->pos.z = 0.5f;
    MatTransform(&v->pos, m, &v->pos);
    v->u = u0;
    v->v = v1;
    v->color = color;
    v++;
    v->pos.x = x1;
    v->pos.y = y0;
    v->pos.z = 0.5f;
    MatTransform(&v->pos, m, &v->pos);
    v->u = u1;
    v->v = v0;
    v->color = color;
    v++;
    v->pos.x = x1;
    v->pos.y = y1;
    v->pos.z = 0.5f;
    MatTransform(&v->pos, m, &v->pos);
    v->u = u1;
    v->v = v1;
    v->color = color;
    v++;
    ShaderSet(0x403, 2, g_imageVerts);
    ShaderDrawStrip(4);
}

/* Bar 182 units long at full fill, 20 high, growing in direction dir
   (+1 or -1); phase (0..1) brightens it from 60% to full. */
// FUNCTION: ABH 0x490b40
void DrawBar(float fill, float x, float y, float phase, unsigned int color,
             float dir)
{
    float r;
    float g;
    float b;
    float a;

    r = (color & 0xFF) / 255.0f;
    g = ((color >> 8) & 0xFF) / 255.0f;
    b = ((color >> 16) & 0xFF) / 255.0f;
    a = ((color >> 24) & 0xFF) / 255.0f;
    r *= 0.4f * phase + 0.6f;
    g *= 0.4f * phase + 0.6f;
    b *= 0.4f * phase + 0.6f;
    a *= 0.4f * phase + 0.6f;
    color = ((int)(r * 255.0f) & 0xFF) | (((int)(g * 255.0f) & 0xFF) << 8)
          | (((int)(b * 255.0f) & 0xFF) << 16) | (((int)(a * 255.0f) & 0xFF) << 24);
    DrawRect(x, y, 182.0f * fill * dir + x, y + 20.0f, color);
}

/* DrawBorderRect without the alpha merge. */
// FUNCTION: ABH 0x490d40
void DrawBorderRect2(float x0, float y0, float x1, float y1,
                     unsigned int border, unsigned int fill, float width)
{
    DrawRect(x0, y0, x1, y0 + width, border);
    y0 += width;
    DrawRect(x0, y1, x1, y1 - width, border);
    y1 -= width;
    DrawRect(x0, y0, x0 + width, y1, border);
    x0 += width;
    DrawRect(x1 - width, y0, x1, y1, border);
    x1 -= width;
    DrawRect(x0, y0, x1, y1, fill);
}

/* Camera-facing square of half-size size at pos, rolled by angle. */
// FUNCTION: ABH 0x490e60
void DrawBillboard(IMAGE *img, int tex, VEC3 *pos, float angle, float size,
                   unsigned int color)
{
    VTX2 *v;
    float m[16];
    float mv[16];
    VEC3 eye;

    CamGetPos(&eye);
    TexBindId(tex);
    MatLookAtRoll(pos, &eye, angle, m);
    MatMul(g_viewMatrix, m, mv);
    GlLoadMatrix(mv);
    v = g_billboardVerts;
    v->pos.x = -size;
    v->pos.y = -size;
    v->pos.z = 0.0f;
    v->color = color;
    v->u = img->u0;
    v->v = img->v0;
    v++;
    v->pos.x = -size;
    v->pos.y = size;
    v->pos.z = 0.0f;
    v->color = color;
    v->u = img->u0;
    v->v = img->v1;
    v++;
    v->pos.x = size;
    v->pos.y = -size;
    v->pos.z = 0.0f;
    v->color = color;
    v->u = img->u1;
    v->v = img->v0;
    v++;
    v->pos.x = size;
    v->pos.y = size;
    v->pos.z = 0.0f;
    v->color = color;
    v->u = img->u1;
    v->v = img->v1;
    v++;
    ShaderSet(0x403, 2, g_billboardVerts);
    ShaderDrawStrip(4);
}

// FUNCTION: ABH 0x4910a0
void DrawBillboardRect(IMAGE *img, int tex, VEC3 *pos, float angle, float w,
                       float h, unsigned int color)
{
    VTX2 *v;
    float m[16];
    float mv[16];
    VEC3 eye;

    CamGetPos(&eye);
    TexBindId(tex);
    MatLookAtRoll(pos, &eye, angle, m);
    MatMul(g_viewMatrix, m, mv);
    GlLoadMatrix(mv);
    v = g_billboardVerts;
    v->pos.x = -w;
    v->pos.y = -h;
    v->pos.z = 0.0f;
    v->color = color;
    v->u = img->u0;
    v->v = img->v0;
    v++;
    v->pos.x = -w;
    v->pos.y = h;
    v->pos.z = 0.0f;
    v->color = color;
    v->u = img->u0;
    v->v = img->v1;
    v++;
    v->pos.x = w;
    v->pos.y = -h;
    v->pos.z = 0.0f;
    v->color = color;
    v->u = img->u1;
    v->v = img->v0;
    v++;
    v->pos.x = w;
    v->pos.y = h;
    v->pos.z = 0.0f;
    v->color = color;
    v->u = img->u1;
    v->v = img->v1;
    v++;
    ShaderSet(0x603, 2, g_billboardVerts);
    ShaderDrawStrip(4);
}

// FUNCTION: ABH 0x4912e0
void DrawImageZ(int tex, float x0, float y0, float u0, float v0,
                float x1, float y1, float u1, float v1, float z)
{
    VTX2 *v;

    TexBindId(tex);
    v = g_imageVerts;
    v->pos.x = x0;
    v->pos.y = y0;
    v->pos.z = z;
    v->u = u0;
    v->v = v0;
    v->color = 0xFFFFFFFF;
    v++;
    v->pos.x = x0;
    v->pos.y = y1;
    v->pos.z = z;
    v->u = u0;
    v->v = v1;
    v->color = 0xFFFFFFFF;
    v++;
    v->pos.x = x1;
    v->pos.y = y0;
    v->pos.z = z;
    v->u = u1;
    v->v = v0;
    v->color = 0xFFFFFFFF;
    v++;
    v->pos.x = x1;
    v->pos.y = y1;
    v->pos.z = z;
    v->u = u1;
    v->v = v1;
    v->color = 0xFFFFFFFF;
    v++;
    ShaderSet(0x403, 2, g_imageVerts);
    ShaderDrawStrip(4);
}

/* Image from the HUD atlas (texture 1), centred on (x, y), rotated and
   scaled, cut off below clip[3]. */
// FUNCTION: ABH 0x491490
void DrawImageRot(IMAGE *img, float x, float y, float angle, float *clip,
                  unsigned int color, float scale)
{
    VTX2 *v;
    float m[16];
    float hw;
    float hh;
    float tu0;
    float tu1;
    float tv0;
    float tv1;
    float eps;

    TexBindId(1);
    MatRotZ(angle, m);
    hw = img->w * 0.5f * scale;
    hh = img->h * 0.5f * scale;
    eps = 1.0f / 1024.0f;
    tu0 = img->u0;
    tu1 = img->u1;
    tv0 = img->v0;
    tv1 = img->v1;
    v = g_imageVerts;
    v->pos.x = -hw;
    v->pos.y = -hh;
    v->pos.z = 0.0f;
    MatTransform(&v->pos, m, &v->pos);
    v->pos.x = x + v->pos.x;
    v->pos.y = y + v->pos.y;
    v->u = tu0;
    v->v = tv0;
    v->color = color;
    v++;
    v->pos.x = -hw;
    v->pos.y = hh;
    v->pos.z = 0.0f;
    MatTransform(&v->pos, m, &v->pos);
    v->pos.x = x + v->pos.x;
    v->pos.y = y + v->pos.y;
    v->u = tu0;
    v->v = tv1;
    v->color = color;
    v++;
    v->pos.x = hw;
    v->pos.y = -hh;
    v->pos.z = 0.0f;
    MatTransform(&v->pos, m, &v->pos);
    v->pos.x = x + v->pos.x;
    v->pos.y = y + v->pos.y;
    v->u = tu1;
    v->v = tv0;
    v->color = color;
    v++;
    v->pos.x = hw;
    v->pos.y = hh;
    v->pos.z = 0.0f;
    MatTransform(&v->pos, m, &v->pos);
    v->pos.x = x + v->pos.x;
    v->pos.y = y + v->pos.y;
    v->u = tu1;
    v->v = tv1;
    v->color = color;
    v++;
    DrawTriClipped(0x403, &g_imageVerts[0], &g_imageVerts[1], &g_imageVerts[2], clip);
    DrawTriClipped(0x403, &g_imageVerts[2], &g_imageVerts[1], &g_imageVerts[3], clip);
}

/* out = b + (a - b) * t; the colour is a's. */
// FUNCTION: ABH 0x4917d0
void VtxLerp(VTX2 *a, VTX2 *b, VTX2 *out, float t)
{
    out->pos.x = (a->pos.x - b->pos.x) * t + b->pos.x;
    out->pos.y = (a->pos.y - b->pos.y) * t + b->pos.y;
    out->pos.z = (a->pos.z - b->pos.z) * t + b->pos.z;
    out->u = (a->u - b->u) * t + b->u;
    out->v = (a->v - b->v) * t + b->v;
    out->color = a->color;
}

/* Draws the part of triangle abc with y <= clip[3]. Each vertex below the
   line sets a bit; the cut edges are interpolated and the remaining
   polygon drawn as one or two triangles. */
// FUNCTION: ABH 0x4918c0
void DrawTriClipped(int mode, VTX2 *a, VTX2 *b, VTX2 *c, float *clip)
{
    VTX2 m0;
    VTX2 m1;
    float t;
    int mask;

    mask = 0;
    if (a->pos.y > clip[3])
        mask |= 1;
    if (b->pos.y > clip[3])
        mask |= 2;
    if (c->pos.y > clip[3])
        mask |= 4;
    switch (mask) {
    case 0:
        memcpy(&g_triVerts[0], a, sizeof(VTX2));
        memcpy(&g_triVerts[1], b, sizeof(VTX2));
        memcpy(&g_triVerts[2], c, sizeof(VTX2));
        ShaderSet(mode, 2, g_triVerts);
        ShaderDrawStrip(3);
        break;
    case 1:
        t = (clip[3] - b->pos.y) / (a->pos.y - b->pos.y);
        VtxLerp(a, b, &m0, t);
        t = (clip[3] - c->pos.y) / (a->pos.y - c->pos.y);
        VtxLerp(a, c, &m1, t);
        DrawTriClipped(mode, &m0, b, c, clip);
        DrawTriClipped(mode, &m0, c, &m1, clip);
        break;
    case 2:
        t = (clip[3] - a->pos.y) / (b->pos.y - a->pos.y);
        VtxLerp(b, a, &m0, t);
        t = (clip[3] - c->pos.y) / (b->pos.y - c->pos.y);
        VtxLerp(b, c, &m1, t);
        DrawTriClipped(mode, &m0, a, c, clip);
        DrawTriClipped(mode, &m0, c, &m1, clip);
        break;
    case 3:
        t = (clip[3] - c->pos.y) / (a->pos.y - c->pos.y);
        VtxLerp(a, c, &m0, t);
        t = (clip[3] - c->pos.y) / (b->pos.y - c->pos.y);
        VtxLerp(b, c, &m1, t);
        DrawTriClipped(mode, &m0, &m1, c, clip);
        break;
    case 4:
        t = (clip[3] - b->pos.y) / (c->pos.y - b->pos.y);
        VtxLerp(c, b, &m0, t);
        t = (clip[3] - a->pos.y) / (c->pos.y - a->pos.y);
        VtxLerp(c, a, &m1, t);
        DrawTriClipped(mode, &m0, b, a, clip);
        DrawTriClipped(mode, &m0, a, &m1, clip);
        break;
    case 5:
        t = (clip[3] - b->pos.y) / (a->pos.y - b->pos.y);
        VtxLerp(a, b, &m0, t);
        t = (clip[3] - b->pos.y) / (c->pos.y - b->pos.y);
        VtxLerp(c, b, &m1, t);
        DrawTriClipped(mode, &m0, &m1, b, clip);
        break;
    case 6:
        t = (clip[3] - a->pos.y) / (c->pos.y - a->pos.y);
        VtxLerp(c, a, &m0, t);
        t = (clip[3] - a->pos.y) / (b->pos.y - a->pos.y);
        VtxLerp(b, a, &m1, t);
        DrawTriClipped(mode, &m0, &m1, a, clip);
        break;
    }
}

#define LOAD_EXT(var, name)                                         \
    *(PROC *)&var = wglGetProcAddress(name);                        \
    if (var == NULL) {                                              \
        sprintf(g_extError, "Could not find extension %s", name);   \
        FatalError(g_extError);                                     \
    }

// FUNCTION: ABH 0x491e20
void ZgLoadExtensions(void)
{
    LOAD_EXT(g_glBlendEquation, "glBlendEquation");
    LOAD_EXT(g_glPointParameterfARB, "glPointParameterfARB");
    LOAD_EXT(g_glPointParameterfvARB, "glPointParameterfvARB");
    LOAD_EXT(g_glActiveTextureARB, "glActiveTextureARB");
    LOAD_EXT(g_glClientActiveTextureARB, "glClientActiveTextureARB");
    LOAD_EXT(g_glDeleteObjectARB, "glDeleteObjectARB");
    LOAD_EXT(g_glGetHandleARB, "glGetHandleARB");
    LOAD_EXT(g_glDetachObjectARB, "glDetachObjectARB");
    LOAD_EXT(g_glCreateShaderObjectARB, "glCreateShaderObjectARB");
    LOAD_EXT(g_glShaderSourceARB, "glShaderSourceARB");
    LOAD_EXT(g_glCompileShaderARB, "glCompileShaderARB");
    LOAD_EXT(g_glCreateProgramObjectARB, "glCreateProgramObjectARB");
    LOAD_EXT(g_glAttachObjectARB, "glAttachObjectARB");
    LOAD_EXT(g_glLinkProgramARB, "glLinkProgramARB");
    LOAD_EXT(g_glUseProgramObjectARB, "glUseProgramObjectARB");
    LOAD_EXT(g_glValidateProgramARB, "glValidateProgramARB");
    LOAD_EXT(g_glUniform1fARB, "glUniform1fARB");
    LOAD_EXT(g_glUniform2fARB, "glUniform2fARB");
    LOAD_EXT(g_glUniform3fARB, "glUniform3fARB");
    LOAD_EXT(g_glUniform4fARB, "glUniform4fARB");
    LOAD_EXT(g_glUniform1iARB, "glUniform1iARB");
    LOAD_EXT(g_glUniform2iARB, "glUniform2iARB");
    LOAD_EXT(g_glUniform3iARB, "glUniform3iARB");
    LOAD_EXT(g_glUniform4iARB, "glUniform4iARB");
    LOAD_EXT(g_glUniform1fvARB, "glUniform1fvARB");
    LOAD_EXT(g_glUniform2fvARB, "glUniform2fvARB");
    LOAD_EXT(g_glUniform3fvARB, "glUniform3fvARB");
    LOAD_EXT(g_glUniform4fvARB, "glUniform4fvARB");
    LOAD_EXT(g_glUniform1ivARB, "glUniform1ivARB");
    LOAD_EXT(g_glUniform2ivARB, "glUniform2ivARB");
    LOAD_EXT(g_glUniform3ivARB, "glUniform3ivARB");
    LOAD_EXT(g_glUniform4ivARB, "glUniform4ivARB");
    LOAD_EXT(g_glUniformMatrix2fvARB, "glUniformMatrix2fvARB");
    LOAD_EXT(g_glUniformMatrix3fvARB, "glUniformMatrix3fvARB");
    LOAD_EXT(g_glUniformMatrix4fvARB, "glUniformMatrix4fvARB");
    LOAD_EXT(g_glGetObjectParameterfvARB, "glGetObjectParameterfvARB");
    LOAD_EXT(g_glGetObjectParameterivARB, "glGetObjectParameterivARB");
    LOAD_EXT(g_glGetInfoLogARB, "glGetInfoLogARB");
    LOAD_EXT(g_glGetAttachedObjectsARB, "glGetAttachedObjectsARB");
    LOAD_EXT(g_glGetUniformLocationARB, "glGetUniformLocationARB");
    LOAD_EXT(g_glGetActiveUniformARB, "glGetActiveUniformARB");
    LOAD_EXT(g_glGetUniformfvARB, "glGetUniformfvARB");
    LOAD_EXT(g_glGetUniformivARB, "glGetUniformivARB");
    LOAD_EXT(g_glGetShaderSourceARB, "glGetShaderSourceARB");
    LOAD_EXT(g_glBindAttribLocationARB, "glBindAttribLocationARB");
    LOAD_EXT(g_glGetActiveAttribARB, "glGetActiveAttribARB");
    LOAD_EXT(g_glGetAttribLocationARB, "glGetAttribLocationARB");
    LOAD_EXT(g_glVertexAttribPointerARB, "glVertexAttribPointerARB");
    LOAD_EXT(g_glEnableVertexAttribArrayARB, "glEnableVertexAttribArrayARB");
    LOAD_EXT(g_glDisableVertexAttribArrayARB, "glDisableVertexAttribArrayARB");
}

// FUNCTION: ABH 0x492ec0
void ZgSetClearColor(unsigned int color)
{
    g_unk7163F5C = color;
    g_clearAlpha = 1.0f;
    g_clearRed = (color & 0xFF) / 255.0f;
    g_clearGreen = ((color >> 8) & 0xFF) / 255.0f;
    g_clearBlue = ((color >> 16) & 0xFF) / 255.0f;
}

// FUNCTION: ABH 0x492f90
void ZgSetFogStart(float x)
{
    g_fogStart = x;
}

// FUNCTION: ABH 0x492fd0
void ZgSetFogEnd(float x)
{
    g_fogEnd = x;
}

/* Atlas image n with its origin at (x, y), on texture 0x379. */
// FUNCTION: ABH 0x493010
void DrawAtlasImage(int n, int x, int y)
{
    IMAGE *img;

    img = &g_unk9F06C0[n];
    DrawImage(0x379, x - img->ox, y - img->oy, img->u0, img->v0,
              x - img->ox + img->w, y - img->oy + img->h, img->u1, img->v1);
}
