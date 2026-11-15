/*
 * special.c - the level script's special events (ScriptSpecial, script.c):
 * a chain of explosions, a prop, two runs of scorch decals, pickups and
 * queen drops at fixed spots, message screens and the "Infrared" and
 * "eotunnel" lockdowns. Each function is one case of ScriptSpecial; the
 * comment gives the case number.
 *
 * Original object boundaries: functions 0x440F40..0x443DAF (0x3C5 bytes of
 * padding after the last one), .data 0x9B2630..0x9B285F.
 */
#include "abh.h"

/* Three spots for the random pickups of one special. */
typedef struct DROPSPOT {
    VEC3 pos[3];
    int unused;
} DROPSPOT;

/* What the pickups of cases 22..27 are: chance out of 100, pickup type. */
// GLOBAL: ABH 0x9b2630
DROP g_specialDrops[4] = {
    { 50, 0x200A9 },
    { 85, 0x20141 },
    { 94, 0x200AA },
    { 100, 0x200AC },
};

// GLOBAL: ABH 0x9b2650
DROPSPOT g_dropSpots[6] = {
    { { { -160.4f, -29.2f, 66.5f }, { -157.1f, -30.5f, 61.9f }, { -155.1f, -28.0f, 65.2f } }, 0 },
    { { { -135.7f, -30.8f, 57.0f }, { -141.9f, -30.5f, 49.1f }, { -141.9f, -30.5f, 49.1f } }, 0 },
    { { { -150.6f, -30.7f, 26.4f }, { -157.3f, -27.3f, 31.8f }, { -150.4f, -28.1f, 30.8f } }, 0 },
    { { { -161.6f, -30.9f, 30.8f }, { -162.6f, -30.4f, 36.3f }, { -156.1f, -27.4f, 38.2f } }, 0 },
    { { { -158.9f, -30.2f, 40.7f }, { -158.8f, -28.5f, 46.2f }, { -157.2f, -27.8f, 41.5f } }, 0 },
    { { { -157.8f, -30.0f, 56.9f }, { -161.9f, -29.9f, 51.1f }, { -154.3f, -26.0f, 56.0f } }, 0 },
};

/* Where the queen drops pickups in cases 41..46: three spots, a fourth
 * with two players. */
// GLOBAL: ABH 0x9b2740
VEC3 g_queenDrops[6][4] = {
    { { -679.094f, -146.263f, 16.876f }, { -674.226f, -145.033f, 15.909f }, { -673.183f, -149.924f, 12.39f }, { -681.838f, -146.976f, 10.815f } },
    { { -668.687f, -140.343f, 15.101f }, { -675.369f, -140.902f, 21.002f }, { -675.5f, -143.938f, 21.513f }, { -666.682f, -146.116f, 19.516f } },
    { { -672.528f, -148.191f, 15.358f }, { -679.761f, -150.132f, 12.94f }, { -678.362f, -145.258f, 12.672f }, { -673.173f, -149.613f, 12.861f } },
    { { -680.474f, -144.33f, 9.212f }, { -677.869f, -144.979f, 2.966f }, { -677.255f, -139.021f, 8.55f }, { -675.919f, -140.462f, 2.654f } },
    { { -675.668f, -141.611f, 9.313f }, { -672.796f, -139.652f, 12.698f }, { -670.246f, -147.042f, 14.314f }, { -676.746f, -137.35f, 5.143f } },
    { { -677.076f, -140.393f, 8.157f }, { -680.787f, -136.755f, 9.04f }, { -671.597f, -136.033f, 8.217f }, { -677.526f, -134.592f, 8.292f } },
};

/* Case 0: a big explosion with smaller ones following it, each a frame
 * later than the one before. */
// FUNCTION: ABH 0x440f40
void Special0(void)
{
    VEC3 v;
    int i;
    BLAST *b;

    v.x = 41.0f;
    v.y = 1.1f;
    v.z = 74.6f;
    Unk4335D0(&v, 5.0f, 1.0f, 0);
    SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, v);
    for (i = 0; i < 10; i++) {
        v.x = 41.0f;
        v.y = RandF(2.3f);
        v.z = RandF(3.0f) + 73.3f;
        b = Unk4335D0(&v, 1.0f, 0.0f, 0);
        b->unk0C -= i;
    }
    SoundPlay3D(Unk4977F0(5) + 0x1B, -1, 0, 1.0f, 1.0f, v);
}

/* Case 1. */
// FUNCTION: ABH 0x4410c0
void Special1(void)
{
    Unk452E60(0x44D);
}

/* Case 2: scorch marks. */
// FUNCTION: ABH 0x441110
void Special2(void)
{
    VEC3 p;
    VEC3 d;

    p.x = -173.93681f;
    p.y = 7.1847396f;
    p.z = 52.33015f;
    d.x = 0.21972822f;
    d.y = -1.5651762f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.9295446f, 0.65929276f, Unk4977F0(5));
    p.x = -173.92888f;
    p.y = 7.183198f;
    p.z = 53.626404f;
    d.x = 0.6222595f;
    d.y = -1.5618234f;
    d.z = -0.3986788f;
    Unk4391B0(0, 0, &p, &d, 0.9094911f, 0.65929276f, Unk4977F0(5));
    p.x = -184.12088f;
    p.y = 8.385544f;
    p.z = 50.59707f;
    d.x = 0.44732076f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -181.76854f;
    p.y = 8.385544f;
    p.z = 50.59707f;
    d.x = 0.44732076f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -180.59514f;
    p.y = 8.385544f;
    p.z = 50.59707f;
    d.x = 0.44732076f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6393368f, 0.5595581f, Unk4977F0(5));
    p.x = -182.94093f;
    p.y = 8.513952f;
    p.z = 50.658672f;
    d.x = 0.44732076f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -182.94093f;
    p.y = 8.249899f;
    p.z = 50.53199f;
    d.x = 0.44732076f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -185.31087f;
    p.y = 8.249899f;
    p.z = 50.53199f;
    d.x = 0.44732076f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -185.30669f;
    p.y = 8.513952f;
    p.z = 50.658672f;
    d.x = 0.44732076f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -184.74956f;
    p.y = 7.4008365f;
    p.z = 50.347458f;
    d.x = 0.21972822f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.9023296f, 0.65929276f, Unk4977F0(5));
    p.x = -180.68884f;
    p.y = 7.4009633f;
    p.z = 50.552113f;
    d.x = 0.236411f;
    d.y = 0.41991594f;
    d.z = -0.00019046893f;
    Unk4391B0(0, 0, &p, &d, 0.9094911f, 0.65929276f, Unk4977F0(5));
    p.x = -190.12556f;
    p.y = 6.6420875f;
    p.z = 50.29006f;
    d.x = -2.9948478f;
    d.y = 1.5260271f;
    d.z = -3.2218473f;
    Unk4391B0(0, 0, &p, &d, 0.9159671f, 0.65929276f, Unk4977F0(5));
    p.x = -190.18742f;
    p.y = 6.631505f;
    p.z = 48.983925f;
    d.x = -2.9948478f;
    d.y = 1.5260271f;
    d.z = -3.2218473f;
    Unk4391B0(0, 0, &p, &d, 0.9442087f, 0.65929276f, Unk4977F0(5));
    p.x = -174.28206f;
    p.y = 8.079896f;
    p.z = 51.357525f;
    d.x = 0.44732076f;
    d.y = -1.5651762f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -174.28079f;
    p.y = 8.075279f;
    p.z = 53.70989f;
    d.x = 0.44732076f;
    d.y = -1.5651762f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -174.27698f;
    p.y = 8.075514f;
    p.z = 54.89273f;
    d.x = 0.44732076f;
    d.y = -1.5651762f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6393368f, 0.55060476f, Unk4977F0(5));
    p.x = -174.34111f;
    p.y = 8.207839f;
    p.z = 52.53782f;
    d.x = 0.44732076f;
    d.y = -1.5651762f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -174.21251f;
    p.y = 7.94421f;
    p.z = 52.537094f;
    d.x = 0.44732076f;
    d.y = -1.5651762f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -174.21477f;
    p.y = 7.943938f;
    p.z = 50.167137f;
    d.x = 0.44732076f;
    d.y = -1.5651762f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -174.34268f;
    p.y = 8.206316f;
    p.z = 50.17204f;
    d.x = 0.44732076f;
    d.y = -1.5651762f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -176.5951f;
    p.y = 8.136078f;
    p.z = 43.25996f;
    d.x = 0.44732076f;
    d.y = -1.0816317f;
    d.z = -1.181368e-16f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -175.50032f;
    p.y = 8.131461f;
    p.z = 45.342045f;
    d.x = 0.44732076f;
    d.y = -1.0816317f;
    d.z = -1.181368e-16f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -174.94702f;
    p.y = 8.131695f;
    p.z = 46.387505f;
    d.x = 0.44732076f;
    d.y = -1.0816317f;
    d.z = -1.181368e-16f;
    Unk4391B0(0, 0, &p, &d, 0.6393368f, 0.55060476f, Unk4977F0(5));
    p.x = -176.09865f;
    p.y = 8.264021f;
    p.z = 44.33239f;
    d.x = 0.44732076f;
    d.y = -1.0816317f;
    d.z = -5.90684e-17f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -175.98512f;
    p.y = 8.000391f;
    p.z = 44.27196f;
    d.x = 0.44732076f;
    d.y = -1.0816317f;
    d.z = -5.90684e-17f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -177.08897f;
    p.y = 8.000119f;
    p.z = 42.174767f;
    d.x = 0.44732076f;
    d.y = -1.0816317f;
    d.z = -5.90684e-17f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -177.19992f;
    p.y = 8.262497f;
    p.z = 42.23857f;
    d.x = 0.44732076f;
    d.y = -1.0816317f;
    d.z = -5.90684e-17f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -189.77449f;
    p.y = 7.5030937f;
    p.z = 51.347805f;
    d.x = 0.44732076f;
    d.y = 1.6509266f;
    d.z = 4.440892e-16f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -189.94633f;
    p.y = 7.496299f;
    p.z = 49.001698f;
    d.x = 0.44732076f;
    d.y = 1.6509266f;
    d.z = 4.440892e-16f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -190.03856f;
    p.y = 7.496716f;
    p.z = 47.822453f;
    d.x = 0.44732076f;
    d.y = 1.6509266f;
    d.z = 4.440892e-16f;
    Unk4391B0(0, 0, &p, &d, 0.6393368f, 0.55060476f, Unk4977F0(5));
    p.x = -189.79568f;
    p.y = 7.636623f;
    p.z = 50.165768f;
    d.x = 0.44732076f;
    d.y = 1.6509266f;
    d.z = 4.440892e-16f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -189.92146f;
    p.y = 7.3780417f;
    p.z = 50.17587f;
    d.x = 0.44732076f;
    d.y = 1.6509266f;
    d.z = 4.440892e-16f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -189.74469f;
    p.y = 7.383133f;
    p.z = 52.539234f;
    d.x = 0.44732076f;
    d.y = 1.6509266f;
    d.z = 4.440892e-16f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -189.62227f;
    p.y = 7.641359f;
    p.z = 52.525208f;
    d.x = 0.44732076f;
    d.y = 1.6509266f;
    d.z = 4.440892e-16f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -185.78116f;
    p.y = 6.262766f;
    p.z = 41.86458f;
    d.x = 0.44732076f;
    d.y = 3.1518574f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -188.1335f;
    p.y = 6.258149f;
    p.z = 41.876766f;
    d.x = 0.44732076f;
    d.y = 3.1518574f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0977331f, 0.5595581f, Unk4977F0(5));
    p.x = -189.3163f;
    p.y = 6.2583838f;
    p.z = 41.886066f;
    d.x = 0.44732076f;
    d.y = 3.1518574f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6393368f, 0.55060476f, Unk4977F0(5));
    p.x = -186.96172f;
    p.y = 6.3907094f;
    p.z = 41.811f;
    d.x = 0.44732076f;
    d.y = 3.1518574f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -186.9604f;
    p.y = 6.12708f;
    p.z = 41.9396f;
    d.x = 0.44732076f;
    d.y = 3.1518574f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -184.59047f;
    p.y = 6.1268077f;
    p.z = 41.926327f;
    d.x = 0.44732076f;
    d.y = 3.1518574f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
    p.x = -184.59596f;
    p.y = 6.3891854f;
    p.z = 41.79845f;
    d.x = 0.44732076f;
    d.y = 3.1518574f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65409464f, 0.25937995f, Unk4977F0(5));
}

/* Cases 22..27: three random pickups at one set of spots. */
// FUNCTION: ABH 0x442150
void Special22(void)
{
    int i;

    for (i = 0; i < 3; i++)
        PickupSpawn(DropPick(g_specialDrops)->type, &g_dropSpots[0].pos[i].x, 500);
}

// FUNCTION: ABH 0x4421e0
void Special23(void)
{
    int i;

    for (i = 0; i < 3; i++)
        PickupSpawn(DropPick(g_specialDrops)->type, &g_dropSpots[1].pos[i].x, 500);
}

// FUNCTION: ABH 0x442270
void Special24(void)
{
    int i;

    for (i = 0; i < 3; i++)
        PickupSpawn(DropPick(g_specialDrops)->type, &g_dropSpots[2].pos[i].x, 500);
}

// FUNCTION: ABH 0x442300
void Special25(void)
{
    int i;

    for (i = 0; i < 3; i++)
        PickupSpawn(DropPick(g_specialDrops)->type, &g_dropSpots[3].pos[i].x, 500);
}

// FUNCTION: ABH 0x442390
void Special26(void)
{
    int i;

    for (i = 0; i < 3; i++)
        PickupSpawn(DropPick(g_specialDrops)->type, &g_dropSpots[4].pos[i].x, 500);
}

// FUNCTION: ABH 0x442420
void Special27(void)
{
    int i;

    for (i = 0; i < 3; i++)
        PickupSpawn(DropPick(g_specialDrops)->type, &g_dropSpots[5].pos[i].x, 500);
}

/* Case 30. */
// FUNCTION: ABH 0x4424b0
void Special30(void)
{
    Unk431CA0(0x4F);
    MessageStart(7);
}

/* Case 31. */
// FUNCTION: ABH 0x442500
void Special31(void)
{
    Unk431CA0(0);
    MessageStart(8);
}

/* Case 34. */
// FUNCTION: ABH 0x442550
void Special34(void)
{
    Unk431CA0(0x4E);
}

/* "Infrared" lockdown: holds for 240 ticks, then ends the message. */
// FUNCTION: ABH 0x4425a0
int InfraredHold(ACTOR *a)
{
    if (LockdownTimer() < 240)
        return 1;
    MessageEnd();
    return 0;
}

/* "eotunnel" lockdown: holds while creatures are alive. */
// FUNCTION: ABH 0x442600
int TunnelHold(ACTOR *a)
{
    if (ActorCountAlive())
        return 1;
    return 0;
}

/* Case 33. */
// FUNCTION: ABH 0x442650
void Special33(void)
{
    ACTOR *a;

    LockdownSetCallback("Infrared", InfraredHold);
    LockdownSetCallback("eotunnel", TunnelHold);
    a = ActorFirst();
    while (a) {
        if (a->type == 0x10000)
            Unk420050(a);
        a = ActorNext(a);
    }
}

/* Cases 41..46: clear the pickups and let the queen drop new ones. */
// FUNCTION: ABH 0x4426f0
void Special41(void)
{
    int i;
    int n = 3;

    if (g_activePlayers == 2)
        n = 4;
    PickupsRemove();
    for (i = 0; i < n; i++)
        QueenDrop(g_queenDrops[0][i]);
}

// FUNCTION: ABH 0x4427a0
void Special42(void)
{
    int i;
    int n = 3;

    if (g_activePlayers == 2)
        n = 4;
    PickupsRemove();
    for (i = 0; i < n; i++)
        QueenDrop(g_queenDrops[1][i]);
}

// FUNCTION: ABH 0x442850
void Special43(void)
{
    int i;
    int n = 3;

    if (g_activePlayers == 2)
        n = 4;
    PickupsRemove();
    for (i = 0; i < n; i++)
        QueenDrop(g_queenDrops[2][i]);
}

// FUNCTION: ABH 0x442900
void Special44(void)
{
    int i;
    int n = 3;

    if (g_activePlayers == 2)
        n = 4;
    PickupsRemove();
    for (i = 0; i < n; i++)
        QueenDrop(g_queenDrops[3][i]);
}

// FUNCTION: ABH 0x4429b0
void Special45(void)
{
    int i;
    int n = 3;

    if (g_activePlayers == 2)
        n = 4;
    PickupsRemove();
    for (i = 0; i < n; i++)
        QueenDrop(g_queenDrops[4][i]);
}

// FUNCTION: ABH 0x442a60
void Special46(void)
{
    int i;
    int n = 3;

    if (g_activePlayers == 2)
        n = 4;
    PickupsRemove();
    for (i = 0; i < n; i++)
        QueenDrop(g_queenDrops[5][i]);
}

/* Case 40: scorch marks. */
// FUNCTION: ABH 0x442b10
void Special40(void)
{
    VEC3 p;
    VEC3 d;

    p.x = -628.82733f;
    p.y = -141.55095f;
    p.z = 203.22949f;
    d.x = 1.2251485e-16f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.9354994f, 0.8675837f, Unk4977F0(5));
    p.x = -646.83527f;
    p.y = -142.55754f;
    p.z = 225.36365f;
    d.x = -0.44397882f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6346473f, 0.5462473f, Unk4977F0(5));
    p.x = -648.0121f;
    p.y = -142.55754f;
    p.z = 225.36365f;
    d.x = -0.44397882f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0907335f, 0.5462473f, Unk4977F0(5));
    p.x = -650.365f;
    p.y = -142.55754f;
    p.z = 225.36365f;
    d.x = -0.44397882f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0907335f, 0.5462473f, Unk4977F0(5));
    p.x = -649.18866f;
    p.y = -142.42528f;
    p.z = 225.42656f;
    d.x = -0.44397882f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.63764113f, 0.26124617f, Unk4977F0(5));
    p.x = -649.18866f;
    p.y = -142.69086f;
    p.z = 225.30023f;
    d.x = -0.44397882f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.63764113f, 0.26124617f, Unk4977F0(5));
    p.x = -651.5446f;
    p.y = -142.69086f;
    p.z = 225.30023f;
    d.x = -0.44397882f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.63764113f, 0.26124617f, Unk4977F0(5));
    p.x = -651.5446f;
    p.y = -142.42528f;
    p.z = 225.42656f;
    d.x = -0.44397882f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.63764113f, 0.26124617f, Unk4977F0(5));
    p.x = -650.365f;
    p.y = -140.19398f;
    p.z = 225.25256f;
    d.x = 0.4456945f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0907335f, 0.5529686f, Unk4977F0(5));
    p.x = -649.184f;
    p.y = -140.05974f;
    p.z = 225.19328f;
    d.x = 0.4472396f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.26124617f, Unk4977F0(5));
    p.x = -651.5371f;
    p.y = -140.19417f;
    p.z = 225.2522f;
    d.x = 0.4456945f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6346473f, 0.5462473f, Unk4977F0(5));
    p.x = -649.184f;
    p.y = -140.32402f;
    p.z = 225.32005f;
    d.x = 0.4472396f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.26124617f, Unk4977F0(5));
    p.x = -646.8085f;
    p.y = -140.32402f;
    p.z = 225.32005f;
    d.x = 0.4472396f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.26124617f, Unk4977F0(5));
    p.x = -646.8085f;
    p.y = -140.05974f;
    p.z = 225.19328f;
    d.x = 0.4472396f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.26124617f, Unk4977F0(5));
    p.x = -647.99677f;
    p.y = -140.19398f;
    p.z = 225.25256f;
    d.x = 0.4456945f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0907335f, 0.5529686f, Unk4977F0(5));
    p.x = -651.4391f;
    p.y = -140.19107f;
    p.z = 214.6786f;
    d.x = 0.44225863f;
    d.y = -1.5707964f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.074877f, 0.5553703f, Unk4977F0(5));
    p.x = -651.4391f;
    p.y = -140.19107f;
    p.z = 217.03383f;
    d.x = 0.44225863f;
    d.y = -1.5707964f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.074877f, 0.5553703f, Unk4977F0(5));
    p.x = -651.4377f;
    p.y = -140.19403f;
    p.z = 218.21217f;
    d.x = 0.44225863f;
    d.y = -1.5707964f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65066135f, 0.5553703f, Unk4977F0(5));
    p.x = -651.5042f;
    p.y = -140.05345f;
    p.z = 215.85466f;
    d.x = 0.44225863f;
    d.y = -1.5707964f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65066135f, 0.26248685f, Unk4977F0(5));
    p.x = -651.377f;
    p.y = -140.32213f;
    p.z = 215.85466f;
    d.x = 0.44225863f;
    d.y = -1.5707964f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65066135f, 0.26248685f, Unk4977F0(5));
    p.x = -651.377f;
    p.y = -140.32213f;
    p.z = 213.50084f;
    d.x = 0.44225863f;
    d.y = -1.5707964f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65066135f, 0.26248685f, Unk4977F0(5));
    p.x = -651.5042f;
    p.y = -140.05345f;
    p.z = 213.50084f;
    d.x = 0.44225863f;
    d.y = -1.5707964f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65066135f, 0.26248685f, Unk4977F0(5));
    p.x = -647.1554f;
    p.y = -140.44829f;
    p.z = 204.87996f;
    d.x = 0.4472396f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.26196253f, Unk4977F0(5));
    p.x = -647.1554f;
    p.y = -140.184f;
    p.z = 205.00673f;
    d.x = 0.4472396f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.26558667f, Unk4977F0(5));
    p.x = -650.6963f;
    p.y = -140.31943f;
    p.z = 204.94716f;
    d.x = 0.4456945f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 1.0907335f, 0.5593687f, Unk4977F0(5));
    p.x = -649.509f;
    p.y = -140.44946f;
    p.z = 204.8794f;
    d.x = 0.4472396f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.2719559f, Unk4977F0(5));
    p.x = -649.509f;
    p.y = -140.18527f;
    p.z = 205.00612f;
    d.x = 0.4472396f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.2590262f, Unk4977F0(5));
    p.x = -648.3375f;
    p.y = -140.31905f;
    p.z = 204.9489f;
    d.x = 0.4456945f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 1.1024264f, 0.5616652f, Unk4977F0(5));
    p.x = -651.8687f;
    p.y = -140.32524f;
    p.z = 204.94484f;
    d.x = 0.4456945f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.64378124f, 0.5416055f, Unk4977F0(5));
    p.x = -651.8733f;
    p.y = -142.81937f;
    p.z = 204.88562f;
    d.x = -0.44397882f;
    d.y = -2.4492127e-16f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.64444834f, 0.26828742f, Unk4977F0(5));
    p.x = -651.8733f;
    p.y = -142.55379f;
    p.z = 204.7593f;
    d.x = -0.44397882f;
    d.y = -2.4492127e-16f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.64444834f, 0.26828742f, Unk4977F0(5));
    p.x = -648.3434f;
    p.y = -142.68298f;
    p.z = 204.82076f;
    d.x = -0.44397882f;
    d.y = -2.4492127e-16f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.0907335f, 0.56097007f, Unk4977F0(5));
    p.x = -649.5197f;
    p.y = -142.81631f;
    p.z = 204.88417f;
    d.x = -0.44397882f;
    d.y = -2.4492127e-16f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65636414f, 0.26828742f, Unk4977F0(5));
    p.x = -649.5197f;
    p.y = -142.55074f;
    p.z = 204.75784f;
    d.x = -0.44397882f;
    d.y = -2.4492127e-16f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65636414f, 0.26828742f, Unk4977F0(5));
    p.x = -650.6963f;
    p.y = -142.68298f;
    p.z = 204.82076f;
    d.x = -0.44397882f;
    d.y = -2.4492127e-16f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 1.1145761f, 0.56097007f, Unk4977F0(5));
    p.x = -647.1579f;
    p.y = -142.68298f;
    p.z = 204.82076f;
    d.x = -0.44397882f;
    d.y = -2.4492127e-16f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6346473f, 0.56097007f, Unk4977F0(5));
    p.x = -633.0357f;
    p.y = -140.52994f;
    p.z = 226.3656f;
    d.x = 0.0f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.9346015f, 0.87069297f, Unk4977F0(5));
    p.x = -633.57635f;
    p.y = -141.53862f;
    p.z = 226.3656f;
    d.x = 0.0f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.9346015f, 0.87069297f, Unk4977F0(5));
    p.x = -633.0377f;
    p.y = -142.37491f;
    p.z = 225.84155f;
    d.x = -0.43363896f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65515524f, 0.5485507f, Unk4977F0(5));
    p.x = -625.2668f;
    p.y = -142.38182f;
    p.z = 225.86388f;
    d.x = -0.44493315f;
    d.y = 3.1415927f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.65515524f, 0.5543196f, Unk4977F0(5));
    p.x = -628.8228f;
    p.y = -140.53188f;
    p.z = 203.22949f;
    d.x = 1.2251485e-16f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.9354994f, 0.88683105f, Unk4977F0(5));
    p.x = -628.8243f;
    p.y = -142.37009f;
    p.z = 203.71991f;
    d.x = -0.4439751f;
    d.y = 0.0f;
    d.z = 0.0f;
    Unk4391B0(0, 0, &p, &d, 0.6362539f, 0.55952644f, Unk4977F0(5));
    p.x = -649.21576f;
    p.y = -140.1932f;
    p.z = 219.27328f;
    d.x = 0.4456945f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 1.0907335f, 0.5593687f, Unk4977F0(5));
    p.x = -648.0394f;
    p.y = -140.32298f;
    p.z = 219.20546f;
    d.x = 0.4472396f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.2719559f, Unk4977F0(5));
    p.x = -648.0394f;
    p.y = -140.05591f;
    p.z = 219.33356f;
    d.x = 0.4472396f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.26111707f, Unk4977F0(5));
    p.x = -650.3933f;
    p.y = -140.05591f;
    p.z = 219.33356f;
    d.x = 0.4472396f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.26111707f, Unk4977F0(5));
    p.x = -650.3933f;
    p.y = -140.32298f;
    p.z = 219.20546f;
    d.x = 0.4472396f;
    d.y = -2.4492127e-16f;
    d.z = 3.081488e-33f;
    Unk4391B0(0, 0, &p, &d, 0.6484334f, 0.2719559f, Unk4977F0(5));
}
