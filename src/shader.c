/*
 * shader.c - GLSL programs (ARB_shader_objects): load and link the 22
 * programs from C:\PC\ALIENS\SHADERS, look up their light uniforms, and
 * per draw set the GL state bits, client arrays, program, vertex pointers
 * and light uniforms for a render mode.
 *
 * A render mode is (state bits << 8) | program: 0x100 cull, 0x200 depth
 * test, 0x400 alpha blend, 0x800 depth write.
 */
#include "abh.h"
#include <GL/gl.h>
#include <stdio.h>

#define GL_TEXTURE0_ARB         0x84C0
#define GL_TEXTURE1_ARB         0x84C1
#define GL_FRAGMENT_SHADER_ARB  0x8B30
#define GL_VERTEX_SHADER_ARB    0x8B31

/* Light uniform locations of one program. */
typedef struct SHADER_LIGHT {
    int pos;                        /* lightposN */
    int col;                        /* lightcolN */
    int hv;                         /* lighthvN */
} SHADER_LIGHT;

/* One program, 0x48 bytes. */
typedef struct SHADER {
    unsigned int prog;              /* 0x00 */
    unsigned int vs;                /* 0x04 */
    unsigned int fs;                /* 0x08 */
    int gloss;                      /* 0x0C: uniform location */
    float glossVal;                 /* 0x10 */
    SHADER_LIGHT light[3];          /* 0x14 */
    int unk38[4];
} SHADER;

/* Vertex layouts by format number (ShaderSetArrays). */
typedef struct VTX0 {               /* 0: position, normal, texcoord */
    VEC3 pos;
    VEC3 normal;
    float u, v;
    float unk20[2];
} VTX0;

typedef struct VTX2 {               /* 2: position, texcoord, colour */
    VEC3 pos;
    float u, v;
    unsigned char color[4];
} VTX2;

typedef struct VTX3 {               /* 3: position, colour */
    VEC3 pos;
    float unk0C;
    float color[4];
} VTX3;

typedef struct VTX4 {               /* 4: position, 4D texcoord, colour */
    VEC3 pos;
    float uv[4];
    float color[4];
} VTX4;

typedef struct VTX5 {               /* 5: position, normal, texcoord, colour */
    VEC3 pos;
    VEC3 normal;
    float u, v;
    unsigned char color[4];
} VTX5;

// GLOBAL: ABH 0x608ab60
char g_shaderSrc[0x5000];

// GLOBAL: ABH 0x608fc6c
int g_shaderSrcLen;

// GLOBAL: ABH 0x608fca0
char g_shaderPath[256];

// GLOBAL: ABH 0x609013c
FILE *g_shaderLog;

// GLOBAL: ABH 0x6090160
int g_curShader;

// GLOBAL: ABH 0x6090164
SHADER g_shaders[22];

// GLOBAL: ABH 0x6090794
int g_curVertFmt;

// GLOBAL: ABH 0x6090798
int g_curGlState;

// GLOBAL: ABH 0x609079c
int g_unk609079C;

// GLOBAL: ABH 0x60907a0
int g_arrVertex;

// GLOBAL: ABH 0x60907a4
int g_arrNormal;

// GLOBAL: ABH 0x60907a8
int g_arrColor;

// GLOBAL: ABH 0x60907ac
int g_arrTex0;

// GLOBAL: ABH 0x60907b0
int g_arrTex1;

// GLOBAL: ABH 0x6090c60
char g_shaderInfoLog[0x800];

// FUNCTION: ABH 0x489d00
void ShaderInitUniforms(void)
{
    int i;
    SHADER *s;

    for (i = 0; i < 22; i++) {
        s = &g_shaders[i];
        g_glUseProgramObjectARB(s->prog);
        switch (i) {
        case 0:
        case 6:
        case 10:
        case 16:
        case 18:
        case 19:
            s->gloss = g_glGetUniformLocationARB(g_shaders[i].prog, "gloss");
            s->glossVal = 30.0f;
            g_glUniform1fARB(s->gloss, 30.0f);
            s->light[0].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos0");
            s->light[0].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol0");
            s->light[1].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos1");
            s->light[1].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol1");
            s->light[2].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos2");
            s->light[2].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol2");
            break;
        case 2:
        case 7:
        case 14:
        case 15:
            s->gloss = g_glGetUniformLocationARB(g_shaders[i].prog, "gloss");
            s->glossVal = 30.0f;
            g_glUniform1fARB(s->gloss, 30.0f);
            s->light[0].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos0");
            s->light[0].hv = g_glGetUniformLocationARB(g_shaders[i].prog, "lighthv0");
            s->light[0].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol0");
            s->light[1].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos1");
            s->light[1].hv = g_glGetUniformLocationARB(g_shaders[i].prog, "lighthv1");
            s->light[1].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol1");
            s->light[2].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos2");
            s->light[2].hv = g_glGetUniformLocationARB(g_shaders[i].prog, "lighthv2");
            s->light[2].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol2");
            break;
        case 11:
        case 20:
            s->gloss = g_glGetUniformLocationARB(g_shaders[i].prog, "gloss");
            s->glossVal = 30.0f;
            g_glUniform1fARB(s->gloss, 30.0f);
            s->light[0].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos0");
            s->light[0].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol0");
            s->light[1].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos1");
            s->light[1].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol1");
            s->light[2].pos = g_glGetUniformLocationARB(g_shaders[i].prog, "lightpos2");
            s->light[2].col = g_glGetUniformLocationARB(g_shaders[i].prog, "lightcol2");
            break;
        }
    }
}

/* Bind for the clear-black pass: pass 2 uses the black texture with the
 * mesh's second map, otherwise a flat blue kcolor. */
// FUNCTION: ABH 0x48a310
void MeshBindClear(MESH *mesh, int pass)
{
    VEC3 c;

    if (pass == 2) {
        ShaderSet(0xB0C, mesh->fmt, mesh->verts);
        TexBind2(TexGet(g_clearBlack), mesh->tex2);
    } else {
        c.x = 0.2f;
        c.y = 0.2f;
        c.z = 1.2f;
        ShaderSet(0xB14, mesh->fmt, mesh->verts);
        ShaderSetKColor(1.0f, &c);
        TexBind(mesh->tex1);
    }
}

// FUNCTION: ABH 0x48a3f0
void MeshBind(MESH *mesh)
{
    if (g_clearBlack) {
        MeshBindClear(mesh, 1);
    } else {
        ShaderSet(mesh->mode, mesh->fmt, mesh->verts);
        TexBind(mesh->tex1);
    }
}

// FUNCTION: ABH 0x48a480
void MeshBindPowerup(MESH *mesh)
{
    int loc;

    ShaderSet(mesh->mode, mesh->fmt, mesh->verts);
    TexBind(mesh->tex1);
    loc = g_glGetUniformLocationARB(g_shaders[14].prog, "gel");
    if (g_clearBlack) {
        g_glUniform4fARB(loc, 0.0f, 0.0f, 1.0f, 1.0f);
    } else {
        g_glUniform4fARB(loc, 1.0f, 1.0f, 1.0f, 1.0f);
    }
}

// FUNCTION: ABH 0x48a580
void MeshBindLevel(MESH *mesh)
{
    if (g_clearBlack) {
        MeshBindClear(mesh, 1);
    } else {
        ShaderSet(mesh->mode, mesh->fmt, mesh->verts);
        if (g_gameMode == 8) {
            TexBind(TexGet(4));
        } else {
            TexBind(TexGet(2));
        }
    }
}

// FUNCTION: ABH 0x48a630
void MeshBindTex(MESH *mesh)
{
    if (g_clearBlack) {
        MeshBindClear(mesh, 1);
    } else {
        ShaderSet(mesh->mode, mesh->fmt, mesh->verts);
        TexBind(mesh->tex1);
    }
}

// FUNCTION: ABH 0x48a6c0
void MeshBindCreature(MESH *mesh)
{
    if (g_clearBlack) {
        MeshBindClear(mesh, 2);
    } else if (g_debugFlags & 0x80000000) {
        ShaderSet(0xB13, 7, mesh->verts);
        TexBind2(mesh->tex1, mesh->tex2);
    } else {
        ShaderSet(mesh->mode, mesh->fmt, mesh->verts);
        TexBind2(mesh->tex1, mesh->tex2);
    }
}

// FUNCTION: ABH 0x48a790
void MeshBindSimple(MESH *mesh)
{
    if (g_clearBlack) {
        MeshBindClear(mesh, 2);
    } else {
        ShaderSet(0xB13, 7, mesh->verts);
        TexBind2(mesh->tex1, mesh->tex2);
    }
}

// FUNCTION: ABH 0x48a820
void MeshBindDual(MESH *mesh)
{
    if (g_clearBlack) {
        MeshBindClear(mesh, 2);
    } else {
        ShaderSet(mesh->mode, mesh->fmt, mesh->verts);
        TexBind2(mesh->tex1, mesh->tex2);
    }
}

// FUNCTION: ABH 0x48a8b0
void ShaderDrawStrip(int count)
{
    glDrawArrays(GL_TRIANGLE_STRIP, 0, count);
}

/* Point the client arrays (and the tangent/binormal/extra attributes of
 * the current program) at a vertex buffer of the given format. */
// FUNCTION: ABH 0x48a910
void ShaderSetArrays(int fmt, void *verts)
{
    MESH_VERT *mv;
    VTX0 *v0;
    VTX2 *v2;
    VTX3 *v3;
    VTX4 *v4;
    VTX5 *v5;
    int loc;

    g_curVertFmt = fmt;
    switch (fmt) {
    case 0:
        v0 = verts;
        glVertexPointer(3, GL_FLOAT, sizeof(VTX0), v0);
        glNormalPointer(GL_FLOAT, sizeof(VTX0), &v0->normal);
        g_glClientActiveTextureARB(GL_TEXTURE0_ARB);
        glTexCoordPointer(2, GL_FLOAT, sizeof(VTX0), &v0->u);
        break;
    case 1:
        mv = verts;
        glVertexPointer(3, GL_FLOAT, sizeof(MESH_VERT), mv);
        if (g_curShader != 5 && g_curShader != 9) {
            glNormalPointer(GL_FLOAT, sizeof(MESH_VERT), &mv->normal);
            g_glClientActiveTextureARB(GL_TEXTURE0_ARB);
            glTexCoordPointer(2, GL_FLOAT, sizeof(MESH_VERT), &mv->u);
            if (g_curShader != 12 && g_curShader != 2 && g_curShader != 20) {
                loc = g_glGetAttribLocationARB(g_shaders[g_curShader].prog, "tangent");
                g_glVertexAttribPointerARB(loc, 3, GL_FLOAT, 0, sizeof(MESH_VERT), &mv->tangent);
                loc = g_glGetAttribLocationARB(g_shaders[g_curShader].prog, "binormal");
                g_glVertexAttribPointerARB(loc, 3, GL_FLOAT, 0, sizeof(MESH_VERT), &mv->binormal);
            }
        }
        break;
    case 6:
        mv = verts;
        glVertexPointer(3, GL_FLOAT, sizeof(MESH_VERT), mv);
        glNormalPointer(GL_FLOAT, sizeof(MESH_VERT), &mv->normal);
        g_glClientActiveTextureARB(GL_TEXTURE0_ARB);
        glTexCoordPointer(2, GL_FLOAT, sizeof(MESH_VERT), &mv->u);
        loc = g_glGetAttribLocationARB(g_shaders[g_curShader].prog, "tangent");
        g_glVertexAttribPointerARB(loc, 3, GL_FLOAT, 0, sizeof(MESH_VERT), &mv->tangent);
        loc = g_glGetAttribLocationARB(g_shaders[g_curShader].prog, "binormal");
        g_glVertexAttribPointerARB(loc, 3, GL_FLOAT, 0, sizeof(MESH_VERT), &mv->binormal);
        loc = g_glGetAttribLocationARB(g_shaders[g_curShader].prog, "extra");
        g_glVertexAttribPointerARB(loc, 1, GL_FLOAT, 0, sizeof(MESH_VERT), &mv->glow);
        break;
    case 2:
        v2 = verts;
        glVertexPointer(3, GL_FLOAT, sizeof(VTX2), v2);
        glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(VTX2), v2->color);
        g_glClientActiveTextureARB(GL_TEXTURE0_ARB);
        glTexCoordPointer(2, GL_FLOAT, sizeof(VTX2), &v2->u);
        break;
    case 5:
        v5 = verts;
        glVertexPointer(3, GL_FLOAT, sizeof(VTX5), v5);
        glNormalPointer(GL_FLOAT, sizeof(VTX5), &v5->normal);
        glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(VTX5), v5->color);
        g_glClientActiveTextureARB(GL_TEXTURE0_ARB);
        glTexCoordPointer(2, GL_FLOAT, sizeof(VTX5), &v5->u);
        break;
    case 3:
        v3 = verts;
        glVertexPointer(3, GL_FLOAT, sizeof(VTX3), v3);
        glColorPointer(4, GL_FLOAT, sizeof(VTX3), v3->color);
        break;
    case 4:
        v4 = verts;
        glVertexPointer(3, GL_FLOAT, sizeof(VTX4), v4);
        glColorPointer(4, GL_FLOAT, sizeof(VTX4), v4->color);
        g_glClientActiveTextureARB(GL_TEXTURE0_ARB);
        glTexCoordPointer(4, GL_FLOAT, sizeof(VTX4), v4->uv);
        break;
    case 7:
        mv = verts;
        glVertexPointer(3, GL_FLOAT, sizeof(MESH_VERT), mv);
        glNormalPointer(GL_FLOAT, sizeof(MESH_VERT), &mv->normal);
        g_glClientActiveTextureARB(GL_TEXTURE0_ARB);
        glTexCoordPointer(2, GL_FLOAT, sizeof(MESH_VERT), &mv->u);
        loc = g_glGetAttribLocationARB(g_shaders[g_curShader].prog, "tangent");
        g_glVertexAttribPointerARB(loc, 4, GL_FLOAT, 0, sizeof(MESH_VERT), &mv->tangent);
        break;
    }
}

#define ARRAY_ON(flag, arr) \
    if (!(flag)) { glEnableClientState(arr); (flag) = 1; }
#define ARRAY_OFF(flag, arr) \
    if (flag) { glDisableClientState(arr); (flag) = 0; }
#define TEX_ON(flag, unit) \
    if (!(flag)) { \
        g_glClientActiveTextureARB(unit); \
        glEnableClientState(GL_TEXTURE_COORD_ARRAY); \
        (flag) = 1; \
    }
#define TEX_OFF(flag, unit) \
    if (flag) { \
        g_glClientActiveTextureARB(unit); \
        glDisableClientState(GL_TEXTURE_COORD_ARRAY); \
        (flag) = 0; \
    }

/* Enable the client arrays the program of a render mode reads. */
// FUNCTION: ABH 0x48b0c0
void ShaderClientState(int mode)
{
    int prog = mode & 0xFF;

    switch (prog) {
    case 11:
    case 20:
        ARRAY_ON(g_arrVertex, GL_VERTEX_ARRAY);
        ARRAY_ON(g_arrNormal, GL_NORMAL_ARRAY);
        ARRAY_ON(g_arrColor, GL_COLOR_ARRAY);
        TEX_ON(g_arrTex0, GL_TEXTURE0_ARB);
        TEX_OFF(g_arrTex1, GL_TEXTURE1_ARB);
        break;
    case 1:
    case 2:
    case 7:
    case 13:
    case 14:
    case 15:
        ARRAY_ON(g_arrVertex, GL_VERTEX_ARRAY);
        ARRAY_ON(g_arrNormal, GL_NORMAL_ARRAY);
        ARRAY_OFF(g_arrColor, GL_COLOR_ARRAY);
        TEX_ON(g_arrTex0, GL_TEXTURE0_ARB);
        TEX_OFF(g_arrTex1, GL_TEXTURE1_ARB);
        break;
    case 0:
    case 6:
    case 10:
    case 12:
    case 16:
    case 18:
    case 19:
        ARRAY_ON(g_arrVertex, GL_VERTEX_ARRAY);
        ARRAY_ON(g_arrNormal, GL_NORMAL_ARRAY);
        ARRAY_OFF(g_arrColor, GL_COLOR_ARRAY);
        TEX_ON(g_arrTex0, GL_TEXTURE0_ARB);
        TEX_OFF(g_arrTex1, GL_TEXTURE1_ARB);
        break;
    case 3:
    case 17:
        ARRAY_ON(g_arrVertex, GL_VERTEX_ARRAY);
        ARRAY_OFF(g_arrNormal, GL_NORMAL_ARRAY);
        ARRAY_ON(g_arrColor, GL_COLOR_ARRAY);
        TEX_ON(g_arrTex0, GL_TEXTURE0_ARB);
        TEX_OFF(g_arrTex1, GL_TEXTURE1_ARB);
        break;
    case 5:
    case 9:
        ARRAY_ON(g_arrVertex, GL_VERTEX_ARRAY);
        ARRAY_OFF(g_arrNormal, GL_NORMAL_ARRAY);
        ARRAY_OFF(g_arrColor, GL_COLOR_ARRAY);
        TEX_OFF(g_arrTex0, GL_TEXTURE0_ARB);
        TEX_OFF(g_arrTex1, GL_TEXTURE1_ARB);
        break;
    case 4:
        ARRAY_ON(g_arrVertex, GL_VERTEX_ARRAY);
        ARRAY_OFF(g_arrNormal, GL_NORMAL_ARRAY);
        ARRAY_ON(g_arrColor, GL_COLOR_ARRAY);
        TEX_OFF(g_arrTex0, GL_TEXTURE0_ARB);
        TEX_OFF(g_arrTex1, GL_TEXTURE1_ARB);
        break;
    case 8:
    case 21:
        ARRAY_ON(g_arrVertex, GL_VERTEX_ARRAY);
        ARRAY_OFF(g_arrNormal, GL_NORMAL_ARRAY);
        ARRAY_ON(g_arrColor, GL_COLOR_ARRAY);
        TEX_ON(g_arrTex0, GL_TEXTURE0_ARB);
        TEX_OFF(g_arrTex1, GL_TEXTURE1_ARB);
        break;
    }
}

/* Load the three scene lights into the light uniforms of a program. */
// FUNCTION: ABH 0x48b9d0
void ShaderSetLights(int mode)
{
    VEC3 eye;
    SHADER *s;

    mode &= 0xFF;
    s = &g_shaders[mode];
    switch (mode) {
    case 0:
    case 6:
    case 10:
    case 16:
    case 18:
    case 19:
        if (g_lights[0]) {
            g_glUniform3fARB(s->light[0].pos, g_lights[0]->pos.x, g_lights[0]->pos.y, g_lights[0]->pos.z);
            g_glUniform4fARB(s->light[0].col, g_lights[0]->color.x, g_lights[0]->color.y, g_lights[0]->color.z, 0.0f);
        } else {
            g_glUniform3fARB(s->light[0].pos, 0.0f, 0.0f, -1.0f);
            g_glUniform4fARB(s->light[0].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        if (g_lights[1]) {
            g_glUniform3fARB(s->light[1].pos, g_lights[1]->pos.x, g_lights[1]->pos.y, g_lights[1]->pos.z);
            g_glUniform4fARB(s->light[1].col, g_lights[1]->color.x, g_lights[1]->color.y, g_lights[1]->color.z, 0.0f);
        } else {
            g_glUniform3fARB(s->light[1].pos, 0.0f, 0.0f, -1.0f);
            g_glUniform4fARB(s->light[1].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        if (g_lights[2]) {
            g_glUniform3fARB(s->light[2].pos, g_lights[2]->pos.x, g_lights[2]->pos.y, g_lights[2]->pos.z);
            g_glUniform4fARB(s->light[2].col, g_lights[2]->color.x, g_lights[2]->color.y, g_lights[2]->color.z, 0.0f);
        } else {
            g_glUniform3fARB(s->light[2].pos, 0.0f, 0.0f, -1.0f);
            g_glUniform4fARB(s->light[2].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        break;
    case 2:
    case 7:
    case 14:
    case 15:
        if (g_lights[0]) {
            g_glUniform3fARB(s->light[0].pos, g_lights[0]->pos.x, g_lights[0]->pos.y, g_lights[0]->pos.z);
            g_glUniform3fARB(s->light[0].hv, g_lights[0]->half.x, g_lights[0]->half.y, g_lights[0]->half.z);
            g_glUniform4fARB(s->light[0].col, g_lights[0]->color.x, g_lights[0]->color.y, g_lights[0]->color.z, 0.0f);
        } else {
            g_glUniform3fARB(s->light[0].pos, 0.0f, 0.0f, -1.0f);
            g_glUniform3fARB(s->light[0].hv, 0.0f, 1.0f, 0.0f);
            g_glUniform4fARB(s->light[0].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        if (g_lights[1]) {
            g_glUniform3fARB(s->light[1].pos, g_lights[1]->pos.x, g_lights[1]->pos.y, g_lights[1]->pos.z);
            g_glUniform3fARB(s->light[1].hv, g_lights[1]->half.x, g_lights[1]->half.y, g_lights[1]->half.z);
            g_glUniform4fARB(s->light[1].col, g_lights[1]->color.x, g_lights[1]->color.y, g_lights[1]->color.z, 0.0f);
        } else {
            g_glUniform3fARB(s->light[1].pos, 0.0f, 0.0f, -1.0f);
            g_glUniform3fARB(s->light[1].hv, 0.0f, 1.0f, 0.0f);
            g_glUniform4fARB(s->light[1].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        if (g_lights[2]) {
            g_glUniform3fARB(s->light[2].pos, g_lights[2]->pos.x, g_lights[2]->pos.y, g_lights[2]->pos.z);
            g_glUniform3fARB(s->light[2].hv, g_lights[2]->half.x, g_lights[2]->half.y, g_lights[2]->half.z);
            g_glUniform4fARB(s->light[2].col, g_lights[2]->color.x, g_lights[2]->color.y, g_lights[2]->color.z, 0.0f);
        } else {
            g_glUniform3fARB(s->light[2].pos, 0.0f, 0.0f, -1.0f);
            g_glUniform3fARB(s->light[2].hv, 0.0f, 1.0f, 0.0f);
            g_glUniform4fARB(s->light[2].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        break;
    case 11:
    case 20:
        if (g_lights[0]) {
            Unk44BFE0(&g_lights[0]->dir, g_viewMatrix, &eye);
            g_glUniform4fARB(s->light[0].pos, eye.x, eye.y, eye.z, g_lights[0]->range * g_lights[0]->range);
            g_glUniform4fARB(s->light[0].col, g_lights[0]->ambient.x, g_lights[0]->ambient.y, g_lights[0]->ambient.z, 0.0f);
        } else {
            g_glUniform4fARB(s->light[0].pos, 0.0f, 0.0f, 0.0f, 0.0f);
            g_glUniform4fARB(s->light[0].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        if (g_lights[1]) {
            Unk44BFE0(&g_lights[1]->dir, g_viewMatrix, &eye);
            g_glUniform4fARB(s->light[1].pos, eye.x, eye.y, eye.z, g_lights[1]->range * g_lights[1]->range);
            g_glUniform4fARB(s->light[1].col, g_lights[1]->ambient.x, g_lights[1]->ambient.y, g_lights[1]->ambient.z, 0.0f);
        } else {
            g_glUniform4fARB(s->light[1].pos, 0.0f, 0.0f, 0.0f, 0.0f);
            g_glUniform4fARB(s->light[1].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        if (g_lights[2]) {
            Unk44BFE0(&g_lights[2]->dir, g_viewMatrix, &eye);
            g_glUniform4fARB(s->light[2].pos, eye.x, eye.y, eye.z, g_lights[2]->range * g_lights[2]->range);
            g_glUniform4fARB(s->light[2].col, g_lights[2]->ambient.x, g_lights[2]->ambient.y, g_lights[2]->ambient.z, 0.0f);
        } else {
            g_glUniform4fARB(s->light[2].pos, 0.0f, 0.0f, 0.0f, 0.0f);
            g_glUniform4fARB(s->light[2].col, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        break;
    }
}

// FUNCTION: ABH 0x48c400
void ShaderSetKC(float a, float *color)
{
    int loc;

    loc = g_glGetUniformLocationARB(g_shaders[5].prog, "kC");
    g_glUniform4fARB(loc, color[0], color[1], color[2], a);
}

// FUNCTION: ABH 0x48c4a0
void ShaderSetXray(VEC3 *color, float *rect, float a)
{
    int loc;

    loc = g_glGetUniformLocationARB(g_shaders[16].prog, "xraycolor");
    g_glUniform4fARB(loc, color->x, color->y, color->z, a);
    loc = g_glGetUniformLocationARB(g_shaders[16].prog, "scanrect");
    g_glUniform4fARB(loc, rect[0], rect[1], rect[2], rect[3]);
}

// FUNCTION: ABH 0x48c5a0
void ShaderSetLmod(float r, float g, float b, float a)
{
    int loc;

    loc = g_glGetUniformLocationARB(g_shaders[17].prog, "lmod");
    g_glUniform4fARB(loc, r, g, b, a);
}

// FUNCTION: ABH 0x48c630
void ShaderSetKColor(float a, VEC3 *color)
{
    int loc;

    loc = g_glGetUniformLocationARB(g_shaders[20].prog, "kcolor");
    g_glUniform4fARB(loc, color->x, color->y, color->z, a);
}

/* Turn off the vertex attributes a program enabled in ShaderUse. */
// FUNCTION: ABH 0x48c6d0
void ShaderDisableAttribs(int id)
{
    int loc;

    switch (id) {
    case 0:
    case 6:
    case 10:
    case 16:
        loc = g_glGetAttribLocationARB(g_shaders[id].prog, "tangent");
        g_glDisableVertexAttribArrayARB(loc);
        loc = g_glGetAttribLocationARB(g_shaders[id].prog, "binormal");
        g_glDisableVertexAttribArrayARB(loc);
        break;
    case 18:
        loc = g_glGetAttribLocationARB(g_shaders[id].prog, "tangent");
        g_glDisableVertexAttribArrayARB(loc);
        loc = g_glGetAttribLocationARB(g_shaders[id].prog, "binormal");
        g_glDisableVertexAttribArrayARB(loc);
        loc = g_glGetAttribLocationARB(g_shaders[id].prog, "extra");
        g_glDisableVertexAttribArrayARB(loc);
        break;
    case 19:
        loc = g_glGetAttribLocationARB(g_shaders[id].prog, "tangent");
        g_glDisableVertexAttribArrayARB(loc);
        break;
    }
}

#define TU(n) \
    loc = g_glGetUniformLocationARB(g_shaders[id].prog, "tu" #n); \
    g_glUniform1iARB(loc, n)
#define ATTRIB(name) \
    loc = g_glGetAttribLocationARB(g_shaders[id].prog, name); \
    g_glEnableVertexAttribArrayARB(loc)

/* Make a program current: bind its samplers to texture units 0/1 and
 * enable its extra vertex attributes. */
// FUNCTION: ABH 0x48c910
void ShaderUse(int id)
{
    int loc;

    if (g_unk71637CC && g_clearBlack) {
        id = 20;
    }
    if (id == g_curShader) {
        return;
    }
    ShaderDisableAttribs(g_curShader);
    g_curShader = id;
    switch (id) {
    case 2:
        g_glUseProgramObjectARB(g_shaders[2].prog);
        break;
    case 0:
        g_glUseProgramObjectARB(g_shaders[0].prog);
        TU(0);
        TU(1);
        ATTRIB("tangent");
        ATTRIB("binormal");
        break;
    case 19:
        g_glUseProgramObjectARB(g_shaders[19].prog);
        TU(0);
        TU(1);
        ATTRIB("tangent");
        break;
    case 3:
        g_glUseProgramObjectARB(g_shaders[3].prog);
        break;
    case 4:
        g_glUseProgramObjectARB(g_shaders[4].prog);
        break;
    case 5:
        g_glUseProgramObjectARB(g_shaders[5].prog);
        break;
    case 6:
        g_glUseProgramObjectARB(g_shaders[6].prog);
        TU(0);
        TU(1);
        ATTRIB("tangent");
        ATTRIB("binormal");
        break;
    case 8:
        g_glUseProgramObjectARB(g_shaders[8].prog);
        TU(0);
        break;
    case 21:
        g_glUseProgramObjectARB(g_shaders[21].prog);
        TU(0);
        break;
    case 9:
        g_glUseProgramObjectARB(g_shaders[9].prog);
        break;
    case 7:
        g_glUseProgramObjectARB(g_shaders[7].prog);
        TU(0);
        break;
    case 10:
        g_glUseProgramObjectARB(g_shaders[10].prog);
        TU(0);
        TU(1);
        ATTRIB("tangent");
        ATTRIB("binormal");
        break;
    case 11:
        g_glUseProgramObjectARB(g_shaders[11].prog);
        TU(0);
        break;
    case 12:
        g_glUseProgramObjectARB(g_shaders[12].prog);
        TU(0);
        TU(1);
        break;
    case 13:
        g_glUseProgramObjectARB(g_shaders[13].prog);
        TU(0);
        break;
    case 14:
        g_glUseProgramObjectARB(g_shaders[14].prog);
        TU(0);
        break;
    case 15:
        g_glUseProgramObjectARB(g_shaders[15].prog);
        TU(0);
        break;
    case 16:
        g_glUseProgramObjectARB(g_shaders[16].prog);
        TU(0);
        TU(1);
        ATTRIB("tangent");
        ATTRIB("binormal");
        break;
    case 17:
        g_glUseProgramObjectARB(g_shaders[17].prog);
        TU(0);
        break;
    case 18:
        g_glUseProgramObjectARB(g_shaders[18].prog);
        TU(0);
        TU(1);
        ATTRIB("tangent");
        ATTRIB("binormal");
        ATTRIB("extra");
        loc = g_glGetUniformLocationARB(g_shaders[18].prog, "flashcolor");
        g_glUniform4fARB(loc, 1.0f, 1.0f, 1.0f, 1.0f);
        break;
    case 20:
        g_glUseProgramObjectARB(g_shaders[20].prog);
        TU(0);
        break;
    default:
        g_glUseProgramObjectARB(g_shaders[1].prog);
        break;
    }
}

/* Cache of the fixed-function state bits (0x100 cull, 0x200 depth test,
 * 0x400 blend, 0x800 depth write). */
// FUNCTION: ABH 0x48d6f0
void GlSetState(int state)
{
    if (state == g_curGlState) {
        return;
    }
    g_curGlState = state;
    if (state & 0x100) {
        glCullFace(GL_BACK);
        glEnable(GL_CULL_FACE);
    } else {
        glDisable(GL_CULL_FACE);
    }
    if (state & 0x200) {
        glEnable(GL_DEPTH_TEST);
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    if (state & 0x400) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glDisable(GL_BLEND);
    }
    if (state & 0x800) {
        glDepthMask(1);
    } else {
        glDepthMask(0);
    }
}

// FUNCTION: ABH 0x48d890
void ShaderSet(int mode, int fmt, void *verts)
{
    GlSetState(mode);
    ShaderClientState(mode);
    ShaderUse(mode & 0xFF);
    ShaderSetArrays(fmt, verts);
    ShaderSetLights(mode);
}

// FUNCTION: ABH 0x48d910
char *ShaderReadFile(char *name)
{
    FILE *fp;

    sprintf(g_shaderPath, "C:\\PC\\ALIENS\\SHADERS\\%s", name);
    fp = fopen(g_shaderPath, "rt");
    if (!fp) {
        FatalError("Could not load shader\r\n");
    }
    g_shaderSrcLen = fread(g_shaderSrc, 1, 0x5000, fp);
    fclose(fp);
    g_shaderSrc[g_shaderSrcLen] = 0;
    return g_shaderSrc;
}

// FUNCTION: ABH 0x48d9e0
unsigned int ShaderCompileVert(char *name)
{
    int len;
    char *src;
    unsigned int sh;

    sh = g_glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);
    src = ShaderReadFile(name);
    g_glShaderSourceARB(sh, 1, &src, NULL);
    g_glCompileShaderARB(sh);
    g_glGetInfoLogARB(sh, 0x800, &len, g_shaderInfoLog);
    fprintf(g_shaderLog, "%s\r\n", name);
    fwrite(g_shaderInfoLog, 1, len, g_shaderLog);
    return sh;
}

// FUNCTION: ABH 0x48daf0
unsigned int ShaderCompileFrag(char *name)
{
    int len;
    char *src;
    unsigned int sh;

    sh = g_glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);
    src = ShaderReadFile(name);
    g_glShaderSourceARB(sh, 1, &src, NULL);
    g_glCompileShaderARB(sh);
    g_glGetInfoLogARB(sh, 0x800, &len, g_shaderInfoLog);
    fprintf(g_shaderLog, "%s\r\n", name);
    fwrite(g_shaderInfoLog, 1, len, g_shaderLog);
    return sh;
}

#define LOAD_SHADER(i, name) \
    s = &g_shaders[i]; \
    s->prog = g_glCreateProgramObjectARB(); \
    s->vs = ShaderCompileVert(name ".vert"); \
    g_glAttachObjectARB(s->prog, s->vs); \
    s->fs = ShaderCompileFrag(name ".frag"); \
    g_glAttachObjectARB(s->prog, s->fs); \
    g_glLinkProgramARB(s->prog)

/* Compile and link every program, logging the info logs to abhshad.log. */
// FUNCTION: ABH 0x48dc00
int ShaderLoadAll(void)
{
    SHADER *s;

    g_shaderLog = fopen("abhshad.log", "wb");
    if (!g_shaderLog) {
        FatalError("Could not open abhshad.log");
    }
    LOAD_SHADER(1, "tex");
    LOAD_SHADER(0, "texLit3DirNM");
    LOAD_SHADER(2, "texLit3DPV_CS");
    LOAD_SHADER(3, "UC");
    LOAD_SHADER(5, "kC");
    LOAD_SHADER(4, "C");
    LOAD_SHADER(6, "texLit3DPP_CSNA");
    LOAD_SHADER(8, "smoke");
    LOAD_SHADER(21, "pointSprite");
    LOAD_SHADER(9, "shadow");
    LOAD_SHADER(7, "texLit3DPV_CSIA");
    LOAD_SHADER(10, "texLit3DPP_CSNI");
    LOAD_SHADER(11, "texLit3CPV_CSIA");
    LOAD_SHADER(12, "texLit3DPP_TN");
    LOAD_SHADER(13, "texLit3DPP_T");
    LOAD_SHADER(14, "texLit3DPV_powerup");
    LOAD_SHADER(15, "texLit3DPV_CSA");
    LOAD_SHADER(16, "scanner");
    LOAD_SHADER(17, "spriteMonitor");
    LOAD_SHADER(18, "texLit3DPP_CSN_flash");
    LOAD_SHADER(19, "texLit3DPP_CSN_T4");
    LOAD_SHADER(20, "texLit3CPV_CSIAkC");
    ShaderInitUniforms();
    g_curShader = 1;
    g_glUseProgramObjectARB(g_shaders[1].prog);
    fclose(g_shaderLog);
    return 0;
}
