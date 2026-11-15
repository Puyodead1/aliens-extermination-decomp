/*
 * skins.c - skinned mesh table: per-level preloading, staged loading of
 * textures and .mxs files, attaching meshes to bodies, and the view
 * frustum test for actors.
 */
#include "abh.h"

#define SKIN_ENTRY(file, tex1, id1, tex2, id2) { file, tex1, id1, tex2, id2 }

// GLOBAL: ABH 0x9eaa90
SKIN g_skins[59] = {
    SKIN_ENTRY("warrior_weighted.mxs", "warrior_weightedTex1.tga", 0x14, "warrior_weightedTex2.tga", 0x15),
    SKIN_ENTRY("Huggy_LOD1_weightedL.mxs", "Huggy_LOD1_weightedLTex1.tga", 0x16, "Huggy_LOD1_weightedLTex2.tga", 0x17),
    SKIN_ENTRY("egg.mxs", "egg001Tex1.tga", 0x18, "egg001Tex2.tga", 0x19),
    SKIN_ENTRY("loader_weighted.mxs", "loader_weightedTex1.tga", 0x1A, "loader_weightedTex2.tga", 0x1B),
    SKIN_ENTRY("jarhead_gearout.mxs", "jarhead_gearoutTex1.tga", 0x1C, "jarhead_gearoutTex2.tga", 0x1D),
    SKIN_ENTRY("jarhead_fleshout.mxs", "jarhead_fleshoutTex1.tga", 0x1E, "jarhead_fleshoutTex2.tga", 0x1F),
    SKIN_ENTRY("bursty_weighted.mxs", "bursty_weightedTex1.tga", 0x20, "bursty_weightedTex2.tga", 0x21),
    SKIN_ENTRY("warrior_shad_col.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("queen_weighted.mxs", "queen_weightedTex1.tga", 0x22, "queen_weightedTex2.tga", 0x23),
    SKIN_ENTRY("hose_unbroken_weighted.mxs", "hose_unbroken_weightedTex1.tga", 0x24, "hose_unbroken_weightedTex2.tga", 0x25),
    SKIN_ENTRY("jarhead_shadow.mxs", "", 0x1C, "", 0x1D),
    SKIN_ENTRY("queen_shad_col.mxs", "", 0x22, "", 0x23),
    SKIN_ENTRY("jarheadblk_fleshout.mxs", "jarheadblk_fleshoutTex1.tga", 0x26, "jarheadblk_fleshoutTex2.tga", 0x27),
    SKIN_ENTRY("jarheadfat_fleshout.mxs", "jarheadfat_fleshoutTex1.tga", 0x28, "jarheadfat_fleshoutTex2.tga", 0x29),
    SKIN_ENTRY("jarheadfat_gearout.mxs", "", 0x1C, "", 0x1D),
    SKIN_ENTRY("jarheadblk2_fleshout.mxs", "jarheadblk2_fleshoutTex1.tga", 0x2A, "jarheadblk2_fleshoutTex2.tga", 0x2B),
    SKIN_ENTRY("bursty_shad_col.mxs", "", 0x20, "", 0x21),
    SKIN_ENTRY("egg_shad_col.mxs", "", 0x20, "", 0x21),
    SKIN_ENTRY("Huggy_shad_col.mxs", "", 0x16, "", 0x17),
    SKIN_ENTRY("hose_broken_weighted.mxs", "", 0x24, "", 0x25),
    SKIN_ENTRY("hose_broken_shadow_col.mxs", "", 0x24, "", 0x25),
    SKIN_ENTRY("hose_unbroken_shadow_col.mxs", "", 0x24, "", 0x25),
    SKIN_ENTRY("utility_light_weighted.mxs", "utility_light_weightedTex1.tga", 0x10, "utility_light_weightedTex2.tga", 0x11),
    SKIN_ENTRY("utility_light_shadow_col.mxs", "", 0x10, "", 0x11),
    SKIN_ENTRY("warrior_d_head_01.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("warrior_d_torso_01.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("dragon_weighted.mxs", "dragon_weightedTex1.tga", 0x2E, "dragon_weightedTex2.tga", 0x2F),
    SKIN_ENTRY("loader_shad_col.mxs", "loader_weightedTex1.tga", 0x1A, "loader_weightedTex2.tga", 0x1B),
    SKIN_ENTRY("slug_weighted.mxs", "slug_weightedTex1.tga", 0x30, "slug_weightedTex2.tga", 0x31),
    SKIN_ENTRY("Synth_Loader_weighted.mxs", "loader_weightedTex1.tga", 0x98, "loader_weightedTex2.tga", 0x99),
    SKIN_ENTRY("warrior_d_headsplit.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("warrior_d_split_torso.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("Huggy_d_body.mxs", "", 0x16, "", 0x17),
    SKIN_ENTRY("warrior_dam_head.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("warrior_dam_torso.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("warrior_dam_head2.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("warrior_dam_torso2.mxs", "", 0x14, "", 0x15),
    SKIN_ENTRY("dragon_shad_col.mxs", "", 0x2E, "", 0x2F),
    SKIN_ENTRY("dragonburster_weighted.mxs", "dragonburster_weightedTex1.tga", 0xD4, "dragonburster_weightedTex2.tga", 0xD5),
    SKIN_ENTRY("Red_Warrior_weighted.mxs", "Red_Warrior_weightedTex1.tga", 0xD6, "", 0x15),
    SKIN_ENTRY("Synth_A_Weighted.mxs", "Synth_A_WeightedTex1.tga", 0xD8, "Synth_A_WeightedTex2.tga", 0xD9),
    SKIN_ENTRY("Synth_A_shad_col.mxs", "", 0xD8, "", 0xD9),
    SKIN_ENTRY("dragonburster_shad_col.mxs", "", 0xD4, "", 0xD5),
    SKIN_ENTRY("Red_Warrior_d_head_01.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Red_Warrior_d_headsplit.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Red_Warrior_d_split_torso.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Red_Warrior_d_torso_01.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Red_Warrior_dam_Head2.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Red_Warrior_dam_Torso2.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Red_Warrior_dam_Head.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Red_Warrior_dam_Torso.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Red_Warrior_shad_col.mxs", "", 0xD6, "", 0x15),
    SKIN_ENTRY("Victim_A_Weighted.mxs", "Victim_A_WeightedTex1.tga", 0xDA, "Victim_A_WeightedTex2.tga", 0xDB),
    SKIN_ENTRY("slug_shad_col.mxs", "", 0x30, "", 0x31),
    SKIN_ENTRY("Synth_A_d_decap.mxs", "", 0xD8, "", 0xD9),
    SKIN_ENTRY("Synth_A_d_head2.mxs", "", 0xD8, "", 0xD9),
    SKIN_ENTRY("Synth_A_dam_01.mxs", "", 0xD8, "", 0xD9),
    SKIN_ENTRY("dragon_d_01.mxs", "", 0x2E, "", 0x2F),
    SKIN_ENTRY("dragon_dead.mxs", "", 0x2E, "", 0x2F),
};

// FUNCTION: ABH 0x470190
void SkinPreload(int level)
{
    SKIN *s;
    int group;
    int i;

    group = level & 0xFF0000;
    if (group != 0x10000) {
        return;
    }
    switch (level) {
    case 0x10004:
    case 0x10005:
    case 0x10009:
    case 0x1000A:
        s = g_skinTab + 4;
        s->needed = 1;
        s = g_skinTab + 5;
        s->needed = 1;
        s = g_skinTab + 10;
        s->needed = 1;
        s = g_skinTab + 12;
        s->needed = 1;
        s = g_skinTab + 4;
        s->needed = 1;
        s = g_skinTab + 13;
        s->needed = 1;
        s = g_skinTab + 14;
        s->needed = 1;
        s = g_skinTab + 15;
        s->needed = 1;
        ModelRequest(0x20041);
        ModelRequest(0x20042);
        ModelRequest(0x20043);
        ModelRequest(0x20044);
        ModelRequest(0x20045);
        ModelRequest(0x20046);
        ModelRequest(0x20092);
        ModelRequest(0x20070);
        ModelRequest(0x20071);
        ModelRequest(0x20072);
        break;
    case 0x10000:
        s = g_skinTab;
        s->needed = 1;
        s = g_skinTab + 7;
        s->needed = 1;
        s = g_skinTab + 24;
        s->needed = 1;
        s = g_skinTab + 25;
        s->needed = 1;
        s = g_skinTab + 30;
        s->needed = 1;
        s = g_skinTab + 31;
        s->needed = 1;
        s = g_skinTab + 33;
        s->needed = 1;
        s = g_skinTab + 34;
        s->needed = 1;
        s = g_skinTab + 35;
        s->needed = 1;
        s = g_skinTab + 36;
        s->needed = 1;
        ModelRequest(0x20040);
        ModelSetTextures(0x200AE, 0x14, 0x15);
        ModelRequest(0x200AE);
        ModelSetTextures(0x200AF, 0x14, 0x15);
        ModelRequest(0x200AF);
        ModelSetTextures(0x200B0, 0x14, 0x15);
        ModelRequest(0x200B0);
        ModelSetTextures(0x200E9, 0x14, 0x15);
        ModelRequest(0x200E9);
        ModelSetTextures(0x200EA, 0x14, 0x15);
        ModelRequest(0x200EA);
        ModelSetTextures(0x200EB, 0x14, 0x15);
        ModelRequest(0x200EB);
        ModelSetTextures(0x200EC, 0x14, 0x15);
        ModelRequest(0x200EC);
        ModelSetTextures(0x200ED, 0x14, 0x15);
        ModelRequest(0x200ED);
        ModelSetTextures(0x200EE, 0x14, 0x15);
        ModelRequest(0x200EE);
        ModelSetTextures(0x200EF, 0x14, 0x15);
        ModelRequest(0x200EF);
        ModelSetTextures(0x200F0, 0x14, 0x15);
        ModelRequest(0x200F0);
        ModelSetTextures(0x200F1, 0x14, 0x15);
        ModelRequest(0x200F1);
        ModelSetTextures(0x200F2, 0x14, 0x15);
        ModelRequest(0x200F2);
        ModelSetTextures(0x200F3, 0x14, 0x15);
        ModelRequest(0x200F3);
        ModelSetTextures(0x200F4, 0x14, 0x15);
        ModelRequest(0x200F4);
        ModelSetTextures(0x200F5, 0x14, 0x15);
        ModelRequest(0x200F5);
        ModelSetTextures(0x200F6, 0x14, 0x15);
        ModelRequest(0x200F6);
        ModelSetTextures(0x200F7, 0x14, 0x15);
        ModelRequest(0x200F7);
        ModelSetTextures(0x200F8, 0x14, 0x15);
        ModelRequest(0x200F8);
        ModelSetTextures(0x200F9, 0x14, 0x15);
        ModelRequest(0x200F9);
        break;
    case 0x10010:
        s = g_skinTab + 39;
        s->needed = 1;
        s = g_skinTab + 51;
        s->needed = 1;
        s = g_skinTab + 43;
        s->needed = 1;
        s = g_skinTab + 46;
        s->needed = 1;
        s = g_skinTab + 44;
        s->needed = 1;
        s = g_skinTab + 45;
        s->needed = 1;
        s = g_skinTab + 49;
        s->needed = 1;
        s = g_skinTab + 50;
        s->needed = 1;
        s = g_skinTab + 47;
        s->needed = 1;
        s = g_skinTab + 48;
        s->needed = 1;
        ModelSetTextures(0x20165, 0xD6, 0x15);
        ModelRequest(0x20165);
        ModelSetTextures(0x20166, 0xD6, 0x15);
        ModelRequest(0x20166);
        ModelSetTextures(0x20167, 0xD6, 0x15);
        ModelRequest(0x20167);
        ModelSetTextures(0x20153, 0xD6, 0x15);
        ModelRequest(0x20153);
        ModelSetTextures(0x20154, 0xD6, 0x15);
        ModelRequest(0x20154);
        ModelSetTextures(0x20156, 0xD6, 0x15);
        ModelRequest(0x20156);
        ModelSetTextures(0x20157, 0xD6, 0x15);
        ModelRequest(0x20157);
        ModelSetTextures(0x20158, 0xD6, 0x15);
        ModelRequest(0x20158);
        ModelSetTextures(0x20159, 0xD6, 0x15);
        ModelRequest(0x20159);
        ModelSetTextures(0x2015A, 0xD6, 0x15);
        ModelRequest(0x2015A);
        ModelSetTextures(0x2015B, 0xD6, 0x15);
        ModelRequest(0x2015B);
        ModelSetTextures(0x2015C, 0xD6, 0x15);
        ModelRequest(0x2015C);
        ModelSetTextures(0x2015D, 0xD6, 0x15);
        ModelRequest(0x2015D);
        ModelSetTextures(0x2015E, 0xD6, 0x15);
        ModelRequest(0x2015E);
        ModelSetTextures(0x2015F, 0xD6, 0x15);
        ModelRequest(0x2015F);
        ModelSetTextures(0x20160, 0xD6, 0x15);
        ModelRequest(0x20160);
        ModelSetTextures(0x20161, 0xD6, 0x15);
        ModelRequest(0x20161);
        ModelSetTextures(0x20162, 0xD6, 0x15);
        ModelRequest(0x20162);
        ModelSetTextures(0x20163, 0xD6, 0x15);
        ModelRequest(0x20163);
        ModelSetTextures(0x20164, 0xD6, 0x15);
        ModelRequest(0x20164);
        break;
    case 0x10001:
        s = g_skinTab + 1;
        s->needed = 1;
        s = g_skinTab + 18;
        s->needed = 1;
        s = g_skinTab + 32;
        s->needed = 1;
        ModelSetTextures(0x200FA, 0x16, 0x17);
        ModelRequest(0x200FA);
        ModelSetTextures(0x200FB, 0x16, 0x17);
        ModelRequest(0x200FB);
        ModelSetTextures(0x200FC, 0x16, 0x17);
        ModelRequest(0x200FC);
        break;
    case 0x10002:
        s = g_skinTab + 2;
        s->needed = 1;
        s = g_skinTab + 17;
        s->needed = 1;
        ModelSetTextures(0x2001E, 0x18, 0x19);
        ModelRequest(0x2001E);
        for (i = 0; i < 0x16; i++) {
            ModelSetTextures(i + 0x200D2, 0x18, 0x19);
            ModelRequest(i + 0x200D2);
        }
        break;
    case 0x10003:
        s = g_skinTab + 3;
        s->needed = 1;
        s = g_skinTab + 27;
        s->needed = 1;
        s = g_skinTab + 29;
        s->needed = 1;
        ModelRequest(0x2001C);
        ModelRequest(0x2001D);
        ModelRequest(0x200BF);
        break;
    case 0x1000E:
        s = g_skinTab + 29;
        s->needed = 1;
        break;
    case 0x10006:
        s = g_skinTab + 6;
        s->needed = 1;
        s = g_skinTab + 16;
        s->needed = 1;
        ModelSetTextures(0x201A5, 0x20, 0x21);
        ModelRequest(0x201A5);
        ModelSetTextures(0x201A4, 0x20, 0x21);
        ModelRequest(0x201A4);
        ModelSetTextures(0x201A3, 0x20, 0x21);
        ModelRequest(0x201A3);
        ModelSetTextures(0x201A2, 0x20, 0x21);
        ModelRequest(0x201A2);
        break;
    case 0x1000B:
        s = g_skinTab + 22;
        s->needed = 1;
        s = g_skinTab + 23;
        s->needed = 1;
        break;
    case 0x10007:
        s = g_skinTab + 8;
        s->needed = 1;
        s = g_skinTab + 11;
        s->needed = 1;
        break;
    case 0x10008:
        s = g_skinTab + 9;
        s->needed = 1;
        s = g_skinTab + 19;
        s->needed = 1;
        s = g_skinTab + 21;
        s->needed = 1;
        s = g_skinTab + 20;
        s->needed = 1;
        break;
    case 0x1000C:
        s = g_skinTab + 26;
        s->needed = 1;
        s = g_skinTab + 37;
        s->needed = 1;
        s = g_skinTab + 57;
        s->needed = 1;
        s = g_skinTab + 58;
        s->needed = 1;
        s = g_skinTab + 38;
        s->needed = 1;
        s = g_skinTab + 42;
        s->needed = 1;
        ModelSetTextures(0x2016C, 0x2E, 0x2F);
        ModelRequest(0x2016C);
        ModelSetTextures(0x2016D, 0xD4, 0xD5);
        ModelRequest(0x2016D);
        ModelSetTextures(0x2016E, 0xD4, 0xD5);
        ModelRequest(0x2016E);
        ModelSetTextures(0x2016D, 0xD4, 0xD5);
        ModelRequest(0x2016F);
        break;
    case 0x1000D:
        s = g_skinTab + 28;
        s->needed = 1;
        s = g_skinTab + 53;
        s->needed = 1;
        ModelSetTextures(0x201E0, 0x30, 0x31);
        ModelRequest(0x201E0);
        ModelSetTextures(0x201E1, 0x30, 0x31);
        ModelRequest(0x201E1);
        break;
    case 0x10011:
        s = g_skinTab + 40;
        s->needed = 1;
        s = g_skinTab + 41;
        s->needed = 1;
        s = g_skinTab + 54;
        s->needed = 1;
        s = g_skinTab + 55;
        s->needed = 1;
        s = g_skinTab + 56;
        s->needed = 1;
        ModelRequest(0x2013F);
        ModelSetTextures(0x201E2, 0xD8, 0xD9);
        ModelRequest(0x201E2);
        ModelSetTextures(0x201E3, 0xD8, 0xD9);
        ModelRequest(0x201E3);
        ModelSetTextures(0x201E4, 0xD8, 0xD9);
        ModelRequest(0x201E4);
        ModelSetTextures(0x201E7, 0xD8, 0xD9);
        ModelRequest(0x201E7);
        ModelSetTextures(0x201E8, 0xD8, 0xD9);
        ModelRequest(0x201E8);
        ModelSetTextures(0x201E9, 0xD8, 0xD9);
        ModelRequest(0x201E9);
        ModelSetTextures(0x201EA, 0xD8, 0xD9);
        ModelRequest(0x201EA);
        ModelSetTextures(0x201EB, 0xD8, 0xD9);
        ModelRequest(0x201EB);
        ModelSetTextures(0x201EC, 0xD8, 0xD9);
        ModelRequest(0x201EC);
        ModelSetTextures(0x201ED, 0xD8, 0xD9);
        ModelRequest(0x201ED);
        ModelSetTextures(0x201EE, 0xD8, 0xD9);
        ModelRequest(0x201EE);
        break;
    case 0x10012:
        s = g_skinTab + 52;
        s->needed = 1;
        TexLoad("Victim_A_WeightedTex1D.tga", 0x37C, 0);
        SkinPreload(0x10006);
    }
}

// FUNCTION: ABH 0x4714e0
int SkinInit(void)
{
    int i;
    SKIN *s;

    g_skinCount = 59;
    g_skinTab = g_skins;
    for (i = 0; i < g_skinCount; i++) {
        s = &g_skinTab[i];
        s->loaded = 0;
        s->keep = 0;
        s->needed = 0;
        s->stage = 0;
    }
    SkinPreload(0x10004);
    SkinPreload(0x10000);
    SkinPreload(0x10002);
    SkinPreload(0x10010);
    SkinPreload(0x10001);
    return 0;
}

// FUNCTION: ABH 0x4715f0
int SkinLevelStart(int level)
{
    int i;
    int n;
    ACTOR_DEF *sp;
    SKIN *s;

    g_skinCount = 59;
    g_skinTab = g_skins;
    g_unk7163920 = 1;
    for (i = 0; i < g_skinCount; i++) {
        s = &g_skinTab[i];
        if (!s->keep) {
            s->needed = 0;
            s->loaded = 0;
            s->stage = 0;
        } else {
            TexBindId(s->tex1Id);
            TexBindId(s->tex2Id);
        }
    }
    n = SpawnCount();
    for (i = 0; i < n; i++) {
        sp = SpawnGet(i);
        SkinPreload(sp->type);
    }
    return 0;
}

// FUNCTION: ABH 0x471740
void SkinUnk471740(void)
{
}

// FUNCTION: ABH 0x471770
void SkinAttach(BODY *body, int idx, int lod, float dist)
{
    SKIN *s;

    s = &g_skins[idx];
    if (!s->loaded) {
        DebugPrintf("Skin %s not loaded", s->file);
        s->needed = 1;
        while (!s->loaded) {
            SkinLoadStep(s);
        }
    }
    body->meshes[lod] = &s->mesh;
    body->meshes[lod]->lodDist = dist;
}

// FUNCTION: ABH 0x471850
void SkinAttachExtra(BODY *body, int idx)
{
    SKIN *s;

    s = &g_skins[idx];
    if (!s->loaded) {
        DebugPrintf("Skin %s not loaded", s->file);
        s->needed = 1;
        while (!s->loaded) {
            SkinLoadStep(s);
        }
    }
    body->extra = &s->mesh;
}

// FUNCTION: ABH 0x471910
void SkinAttachShadow(BODY *body, int idx)
{
    SKIN *s;

    s = &g_skins[idx];
    if (!s->loaded) {
        DebugPrintf("Skin %s not loaded", s->file);
        s->needed = 1;
        while (!s->loaded) {
            SkinLoadStep(s);
        }
    }
    body->shadow = &s->mesh;
}

// FUNCTION: ABH 0x4719d0
int SkinLoadStep(SKIN *s)
{
    MESH *mesh;

    mesh = &s->mesh;
    if (!s->needed) {
        return 0;
    }
    switch (s->stage) {
    case 0:
        if (s->tex1[0]) {
            TexLoad(s->tex1, s->tex1Id, 0);
        }
        break;
    case 1:
        if (s->tex2[0] && s->tex2Id) {
            TexLoad(s->tex2, s->tex2Id, 0);
        }
        break;
    case 2:
        SkinLoadFile(mesh, s->file);
        break;
    case 3:
        mesh->tex1 = TexGet(s->tex1Id);
        mesh->tex2 = TexGet(s->tex2Id);
        s->loaded = 1;
        if (!g_memPool) {
            s->keep = 1;
        }
        break;
    }
    s->stage++;
    return 0;
}

/*
 * .mxs layout: a 0x40-byte header (counts), then bones (0x60 bytes each),
 * vertices, indices, the skin stream, seam pairs and a last table.
 */
// FUNCTION: ABH 0x471b70
int SkinLoadFile(MESH *mesh, char *file)
{
    void *buf;
    int *hdr;
    char *p;

    mesh->mode = 0xB00;
    mesh->fmt = 1;
    if (fload_alloc(file, &buf) >= 0) {
        hdr = buf;
        p = buf;
        mesh->bones = hdr[0];
        p += 0x40;
        mesh->boneData = p;
        p += hdr[0] * 0x60;
        mesh->vertCount = hdr[3];
        mesh->verts = (MESH_VERT *)p;
        p += mesh->vertCount * 0x40;
        mesh->idxCount = hdr[5];
        mesh->idx = (int *)p;
        p += mesh->idxCount * 4;
        mesh->skin = (int *)p;
        p += hdr[1] * 0x2C;
        p += mesh->bones * 0xC;
        mesh->seamCount = hdr[2];
        mesh->seams = (int *)p;
        p += mesh->seamCount * 8;
        mesh->sphereCount = hdr[4];
        mesh->spheres = (MESH_SPHERE *)p;
    } else {
        DebugPrintf("skin_load could not load file %s", file);
    }
    mesh->unk24 = 0;
    mesh->unk20 = 0;
    return 0;
}

/* Returns nonzero when the actor is outside the view frustum. */
// FUNCTION: ABH 0x471d40
int ActorCulled(ACTOR *a)
{
    VEC3 *pos;
    float f;
    float x;
    float y;

    if (a->unk014 == 0x10000) {
        BODY *body;

        body = a->body;
        pos = &body->skel->pos;
    } else {
        pos = &a->pos;
    }
    MatTransform(pos, g_unk716363C, &a->viewPos);
    if (a->type == 0x200D1) {
        return 0;
    }
    if (a->unkAC > 99.0f) {
        return 0;
    }
    if (a->viewPos.z < a->unkAC) {
        return 1;
    }
    if (a->viewPos.z > g_frustFar) {
        return 1;
    }
    if (a->viewPos.z < 0.0f) {
        f = g_frustNear / -a->viewPos.z;
    } else {
        f = g_frustNear / a->viewPos.z;
    }
    x = f * a->viewPos.x;
    if (g_frustLeft * a->unkA4 > x) {
        return 1;
    }
    if (g_frustRight * a->unkA4 < x) {
        return 1;
    }
    y = f * a->viewPos.y;
    if (g_frustBottom * a->unkA8 > y) {
        return 1;
    }
    if (g_frustTop * a->unkA8 < y) {
        return 1;
    }
    return 0;
}

// FUNCTION: ABH 0x471f80
void SkinUpdateRigid(BODY *body, MESH *mesh)
{
    SkinTransformRigid(mesh->skin, body->skel, mesh->verts, mesh->bones);
    SkinCopySeams(mesh);
}

/* Transforms by the bone matrix m, written out for speed. */
#define XF_POINT(m, c)  (x * m[c] + y * m[4 + c] + z * m[8 + c] + m[12 + c])
#define XF_DIR(m, c)    (x * m[c] + y * m[4 + c] + z * m[8 + c])
#define LOAD(vec)       x = (vec).x; y = (vec).y; z = (vec).z

/* SkinTransform with the matrix products inlined. */
// FUNCTION: ABH 0x472000
void SkinTransformFast(int *data, SKEL *skel, MESH_VERT *verts, int bones)
{
    float x;
    float y;
    float z;
    float w;
    int i;
    float *m;
    int n;
    MESH_VERT *v;
    SKIN_INF *e;
    int *p;

    p = data;
    for (i = 0; i < bones; i++) {
        m = skel->bones[i];
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            LOAD(e->pos);
            v->pos.x = XF_POINT(m, 0);
            v->pos.y = XF_POINT(m, 1);
            v->pos.z = XF_POINT(m, 2);
            LOAD(e->normal);
            v->normal.x = XF_DIR(m, 0);
            v->normal.y = XF_DIR(m, 1);
            v->normal.z = XF_DIR(m, 2);
            LOAD(e->tangent);
            v->tangent.x = XF_DIR(m, 0);
            v->tangent.y = XF_DIR(m, 1);
            v->tangent.z = XF_DIR(m, 2);
            n--;
            e++;
        }
        p = (int *)e;
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            w = e->weight;
            LOAD(e->pos);
            v->pos.x = XF_POINT(m, 0) * w;
            v->pos.y = XF_POINT(m, 1) * w;
            v->pos.z = XF_POINT(m, 2) * w;
            LOAD(e->normal);
            v->normal.x = XF_DIR(m, 0) * w;
            v->normal.y = XF_DIR(m, 1) * w;
            v->normal.z = XF_DIR(m, 2) * w;
            LOAD(e->tangent);
            v->tangent.x = XF_DIR(m, 0) * w;
            v->tangent.y = XF_DIR(m, 1) * w;
            v->tangent.z = XF_DIR(m, 2) * w;
            n--;
            e++;
        }
        p = (int *)e;
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            w = e->weight;
            LOAD(e->pos);
            v->pos.x += XF_POINT(m, 0) * w;
            v->pos.y += XF_POINT(m, 1) * w;
            v->pos.z += XF_POINT(m, 2) * w;
            LOAD(e->normal);
            v->normal.x += XF_DIR(m, 0) * w;
            v->normal.y += XF_DIR(m, 1) * w;
            v->normal.z += XF_DIR(m, 2) * w;
            LOAD(e->tangent);
            v->tangent.x += XF_DIR(m, 0) * w;
            v->tangent.y += XF_DIR(m, 1) * w;
            v->tangent.z += XF_DIR(m, 2) * w;
            n--;
            e++;
        }
        p = (int *)e;
    }
}

/* SkinTransformFast that also sets each vertex's glow from the bone's
 * hit flash and counts the flash down. */
// FUNCTION: ABH 0x472880
void SkinTransformFlash(int *data, SKEL *skel, MESH_VERT *verts, int bones, BODY_PART *parts)
{
    float x;
    float y;
    float z;
    float w;
    int i;
    float *m;
    int n;
    MESH_VERT *v;
    SKIN_INF *e;
    int *p;

    p = data;
    for (i = 0; i < bones; i++) {
        m = skel->bones[i];
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            LOAD(e->pos);
            v->pos.x = XF_POINT(m, 0);
            v->pos.y = XF_POINT(m, 1);
            v->pos.z = XF_POINT(m, 2);
            LOAD(e->normal);
            v->normal.x = XF_DIR(m, 0);
            v->normal.y = XF_DIR(m, 1);
            v->normal.z = XF_DIR(m, 2);
            LOAD(e->tangent);
            v->tangent.x = XF_DIR(m, 0);
            v->tangent.y = XF_DIR(m, 1);
            v->tangent.z = XF_DIR(m, 2);
            if (parts->flash) {
                v->glow = 0.5f;
            } else {
                v->glow = 0;
            }
            n--;
            e++;
        }
        p = (int *)e;
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            w = e->weight;
            LOAD(e->pos);
            v->pos.x = XF_POINT(m, 0) * w;
            v->pos.y = XF_POINT(m, 1) * w;
            v->pos.z = XF_POINT(m, 2) * w;
            LOAD(e->normal);
            v->normal.x = XF_DIR(m, 0) * w;
            v->normal.y = XF_DIR(m, 1) * w;
            v->normal.z = XF_DIR(m, 2) * w;
            LOAD(e->tangent);
            v->tangent.x = XF_DIR(m, 0) * w;
            v->tangent.y = XF_DIR(m, 1) * w;
            v->tangent.z = XF_DIR(m, 2) * w;
            if (parts->flash) {
                v->glow = w * 0.5f;
            } else {
                v->glow = 0;
            }
            n--;
            e++;
        }
        p = (int *)e;
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            w = e->weight;
            LOAD(e->pos);
            v->pos.x += XF_POINT(m, 0) * w;
            v->pos.y += XF_POINT(m, 1) * w;
            v->pos.z += XF_POINT(m, 2) * w;
            LOAD(e->normal);
            v->normal.x += XF_DIR(m, 0) * w;
            v->normal.y += XF_DIR(m, 1) * w;
            v->normal.z += XF_DIR(m, 2) * w;
            LOAD(e->tangent);
            v->tangent.x += XF_DIR(m, 0) * w;
            v->tangent.y += XF_DIR(m, 1) * w;
            v->tangent.z += XF_DIR(m, 2) * w;
            if (parts->flash) {
                v->glow += w * 0.5f;
            }
            n--;
            e++;
        }
        p = (int *)e;
        if (parts->flash > 0) {
            parts->flash--;
        }
        parts++;
    }
}

/*
 * For rigid pieces: transforms positions and normals only, and stores in
 * the tangent slot the index and weight of the bone with the most
 * influence on each vertex.
 */
// FUNCTION: ABH 0x4731a0
void SkinTransformRigid(int *data, SKEL *skel, MESH_VERT *verts, int bones)
{
    int i;
    float *m;
    int n;
    MESH_VERT *v;
    SKIN_INF *e;
    int *p;

    p = data;
    for (i = 0; i < bones; i++) {
        m = skel->bones[i];
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            MatTransform(&e->pos, m, &v->pos);
            MatRotate(&e->normal, m, &v->normal);
            v->tangent.x = i;
            v->tangent.y = e->weight;
            n--;
            e++;
        }
        p = (int *)e;
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            MatTransformScale(&e->pos, m, &v->pos, e->weight);
            MatRotateScale(&e->normal, m, &v->normal, e->weight);
            v->tangent.x = i;
            v->tangent.y = e->weight;
            n--;
            e++;
        }
        p = (int *)e;
        n = *p;
        p++;
        e = (SKIN_INF *)p;
        while (n > 0) {
            v = &verts[e->index];
            MatTransformAdd(&e->pos, m, &v->pos, e->weight);
            MatRotateAdd(&e->normal, m, &v->normal, e->weight);
            if (e->weight > v->tangent.y && e->weight > v->tangent.y) {
                v->tangent.x = i;
                v->tangent.y = e->weight;
            }
            n--;
            e++;
        }
        p = (int *)e;
    }
}
