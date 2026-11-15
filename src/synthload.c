/*
 * synthload.c - a synth model with its own animation set (SIDLE, SSAWWALK,
 * STANKTHROW, ...) that only stands, dies and takes hits; nothing spawns it.
 * Its AI state machine is synthload_ai.
 *
 * Original object boundaries: functions 0x41E890..0x41EBFF, constants
 * 0x51171C..0x51176F, data 0x51DBC0..0x51E117.
 */
#include "abh.h"
#include <stdlib.h>

/* Animation ranges, looked up by SynthLoadAnimFind. Only 15 of the 18 slots
 * are filled. */
// GLOBAL: ABH 0x51dbc0
QANIM g_synthLoadAnims[18] = {
    { "SIDLE", 0, 0, 100.0f },
    { "SSAWWALK", 101.0f, 101.0f, 181.0f },
    { "STANKTHROW", 182.0f, 182.0f, 322.0f },
    { "STHROW", 323.0f, 323.0f, 483.0f },
    { "STURN", 484.0f, 484.0f, 744.0f },
    { "SWALK", 745.0f, 745.0f, 825.0f },
    { "SDIE", 826.0f, 826.0f, 1026.0f },
    { "SHITL", 1027.0f, 1027.0f, 1087.0f },
    { "SINTRO", 1088.0f, 1088.0f, 1258.0f },
    { "SSHOOT", 1259.0f, 1259.0f, 1459.0f },
    { "SSHOOTEND", 1460.0f, 1460.0f, 1550.0f },
    { "SSHOOTSTART2", 1551.0f, 1551.0f, 1681.0f },
    { "SSAWRUN", 1682.0f, 1682.0f, 1742.0f },
    { "SSAWATTACK2", 1743.0f, 1743.0f, 1883.0f },
    { "SAFTERSAWATTACK", 1884.0f, 1884.0f, 2054.0f },
};

// FUNCTION: ABH 0x41e890
QANIM *SynthLoadAnimFind(int id)
{
    unsigned int i;
    QANIM *q;

    for (i = 0; i < 15; i++) {
        q = &g_synthLoadAnims[i];
        if (*(int *)q->name == id)
            return &g_synthLoadAnims[i];
    }
    DebugPrintf("Unresolved animation for synthload");
    return g_synthLoadAnims;
}

// FUNCTION: ABH 0x41e930
int SynthLoadInit(ACTOR *a)
{
    BODY *body;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    AnimSet(a, 0, 2055.0f);
    return 0;
}

// FUNCTION: ABH 0x41e9a0
int SynthLoadDeathDone(ACTOR *a)
{
    BODY *body;
    int r;
    AI_CTRL *ai;

    body = a->body;
    ai = &body->ai;
    a->state = 4;
    AnimStop(a);
    AiSetState(ai, 0xF01);
    r = rand() % 2;
    return 0;
}

// FUNCTION: ABH 0x41ea40
int SynthLoadDraw(ACTOR *a)
{
    return 0;
}

// FUNCTION: ABH 0x41ea70
int SynthLoadTouch(ACTOR *a, PLAYER *p, HIT *hit)
{
    BODY *body;
    int r;

    r = rand() % 2;
    if (a->state & 6)
        return 0;
    body = a->body;
    HitFxAdd(&hit->pos, &p->aimDir);
    return 0;
}

// FUNCTION: ABH 0x41eb10
int SynthLoadUpdate(ACTOR *a)
{
    AI_CTRL *ai;
    BODY *body;

    body = a->body;
    ai = &body->ai;
    if (ai->anim.saved)
        return 0;
    switch (ai->state) {
    case 1:
        AiSetState(ai, 0x200);
        break;
    case 0x200:
        break;
    case 0xE01:
    case 0xF01:
        break;
    default:
        DebugPrintf("synthload_ai: bad ai state 0x%08X", ai->state);
    }
    return 0;
}
