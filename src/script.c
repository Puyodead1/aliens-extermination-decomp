/*
 * script.c - level scripts (.scr): camera-frame triggered commands,
 * lockdowns (the camera holds at a frame until a condition is met),
 * waits and on-screen mission messages.
 */
#include "abh.h"
#include <stdlib.h>
#include <string.h>

// GLOBAL: ABH 0x9ea000
char g_txtMission1[] = "sPLANETOID: LV-426epppnsMARINE TEAM OVERDUEepppnsINVESTIGATE LIFE SIGNSepppnsSEARCH AND RESCUEepppnsrbEXTERMINATE HOSTILESbewpppppppppppppppppppppppp";

// GLOBAL: ABH 0x9ea098
char g_txtMission2[] = "sMISSION 2epppnsMULTIPLE MOTION READINGSnsDETECTED IN WAREHOUSEepppnsINVESTIGATE CAUSEepppnsrbEXTERMINATE HOSTILESbewpppppppppppppppppppppppp";

// GLOBAL: ABH 0x9ea128
char g_txtMission3[] = "sMISSION 3epppnsUNDOCUMENTED SERVICE TUNNELeppppnsSUSPECTED COMPANY ACTIVITYeppppnsINVESTIGATE TERMINALeppppnsrbEXTERMINATE HOSTILESbewpppppppppppppppppppppppp";

// GLOBAL: ABH 0x9ea1c8
char g_txtMission4[] = "sMISSION 4epppnsILLEGAL WEYLAND-YUTANIensRESEARCH FACILITY FOUNDeppppnsINVESTIGATE ACTIVITYeppppnsrbEXTERMINATE HOSTILESbewpppppppppppppppppppppppp";

// GLOBAL: ABH 0x9ea25c
char g_txtMission5[] = "sMISSION 5epppnssSELF DESTRUCT SETeppppppnsrb90 SECONDSbwes UNTIL DETONATIONeppppp";

// GLOBAL: ABH 0x9ea2b0
char g_txtPerimeter[] = "srbWARNINGwbensPERIMETER DEFENSE ACTIVATEDensDESTROY rbSAT-COM TOWERSbwensTO DISABLE DEFENSE SYSTEMe";

// GLOBAL: ABH 0x9ea318
char g_txtInfrared[] = "sNEGATIVE VISIBILITYensrbSWITCHING TO INFRAREDwbe";

// GLOBAL: ABH 0x9ea34c
char g_txtUltraviolet[] = "sbULTRAVIOLET ACTIVATEDbe";

// GLOBAL: ABH 0x9ea368
char g_txtVisibility[] = "sVISIBILITY RESTOREDe";

// GLOBAL: ABH 0x9ea380
MESSAGE g_msgs[14] = {
    { g_txtMission1, 0, 0, 540, 2, 0, 1, 1, 1, 1, 1, 0, 0, 0 },
    { g_txtMission2, 0, 0, 540, 4, 0, 1, 1, 1, 1, 1, 0, 0, 0 },
    { g_txtMission3, 0, 0, 360, 6, 0, 1, 1, 1, 1, 1, 0, 0, 0 },
    { g_txtMission4, 0, 0, 720, 8, 0, 1, 1, 1, 1, 1, 0, 0, 0 },
    { g_txtPerimeter, 0, 0, 480, 11, 0, 1, 1, 0, 0, 0, 0, 0, 0 },
    { g_txtInfrared, 0, 100.0f, 600, 10, 0, 1, 1, 0, 0, 0, 0, 0, 0 },
    { g_txtMission5, 0, 0, 360, 9, 0, 1, 1, 1, 1, 1, 0, 0, 0 },
    { g_txtUltraviolet, 0, 100.0f, 180, 14, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
    { g_txtVisibility, 0, 100.0f, 180, 12, 0, 0, 1, 0, 0, 0, 0, 0, 0 },
};

// GLOBAL: ABH 0x6880a80
SCRIPT_CMD *g_scriptPos;

// GLOBAL: ABH 0x6880a84
SCRIPT_CMD *g_script;

// GLOBAL: ABH 0x6880a88
LOCKDOWN *g_locks;

// GLOBAL: ABH 0x6880a8c
int g_scriptCount;

// GLOBAL: ABH 0x6880a90
int g_lockCount;

/* Wait flags, set by command 0x80000 and waited on by 0x80001. */
// GLOBAL: ABH 0x6880a98
int g_waitFlags[10];

// GLOBAL: ABH 0x6880ac0
int g_lockIndex;

/* Frames spent in the current lockdown. */
// GLOBAL: ABH 0x6880ac4
int g_lockTimer;

// GLOBAL: ABH 0x6880ac8
int g_lockFrameI;

// GLOBAL: ABH 0x6880acc
int g_lockFrame;

// GLOBAL: ABH 0x6880ad0
ACTOR_CB g_lockFn;

// GLOBAL: ABH 0x6880ad4
int g_lockdown;

// GLOBAL: ABH 0x6880ad8
int g_waitFlag;

// GLOBAL: ABH 0x6880adc
int g_waitIndex;

// GLOBAL: ABH 0x6880ae0
int g_waitTimer;

// GLOBAL: ABH 0x6880ae4
MESSAGE *g_msg;

// GLOBAL: ABH 0x6880ae8
int g_msgTimer;

// GLOBAL: ABH 0x6880aec
int g_unk6880AEC;

// FUNCTION: ABH 0x46bf70
int LockdownActive(void)
{
    if (g_lockdown)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x46bfb0
void ScriptSpecial(int n)
{
    switch (n) {
    case 0:
        Special0();
        break;
    case 1:
        Special1();
        break;
    case 2:
        Special2();
        break;
    case 22:
        Special22();
        break;
    case 23:
        Special23();
        break;
    case 24:
        Special24();
        break;
    case 25:
        Special25();
        break;
    case 26:
        Special26();
        break;
    case 27:
        Special27();
        break;
    case 30:
        Special30();
        break;
    case 31:
        Special31();
        break;
    case 32:
        SpawnSkipFlagged();
        break;
    case 33:
        Special33();
        break;
    case 34:
        Special34();
        break;
    case 40:
        Special40();
        break;
    case 41:
        Special41();
        break;
    case 42:
        Special42();
        break;
    case 43:
        Special43();
        break;
    case 44:
        Special44();
        break;
    case 45:
        Special45();
        break;
    case 46:
        Special46();
        break;
    default:
        DebugPrintf("Unknown special function");
        break;
    }
}

// FUNCTION: ABH 0x46c1a0
void MessageEnd(void)
{
    g_msg = 0;
    SoundStop(9);
}

// FUNCTION: ABH 0x46c1f0
void MessageSkip(int unused)
{
    MESSAGE *m;

    m = g_msg;
    if (!m)
        return;
    if (m->unk34)
        MessageEnd();
}

// FUNCTION: ABH 0x46c250
void MessageStart(int n)
{
    MESSAGE *m;

    if (g_msg)
        MessageEnd();
    m = &g_msgs[n];
    g_msg = m;
    g_msgTimer = 0;
    m->done = 0;
    m->unk34 = 0;
    if (m->unk20)
        m->start = TimerMicroseconds();
}

// FUNCTION: ABH 0x46c300
int MessageWaits(void)
{
    MESSAGE *m;

    m = g_msg;
    if (!m)
        return 0;
    if (m->unk18)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x46c360
void MessageDraw(void)
{
    MESSAGE *m;
    int elapsed;
    float x;
    float y;
    float w;
    float h;
    float b = 10.0f;
    IMAGE *img;

    m = g_msg;
    if (!m)
        return;
    if (m->unk28) {
        if (g_msgTimer > 120 && g_gameFlags != 0x8000)
            m->unk34 = 1;
    } else if (g_msgTimer > 180)
        m->unk34 = 1;
    if (m->unk1C) {
        if (g_unk7163F7C == 1) {
            img = &g_unk9F06C0[m->img];
            x = 400.0f + m->x - g_unk9F06C0[m->img].w / 2.0f;
            y = 300.0f + m->y - g_unk9F06C0[m->img].h / 2.0f;
            DrawImage(0x379, x - img->ox, y - img->oy, img->u0, img->v0,
                      x - img->ox + img->w, y - img->oy + img->h, img->u1, img->v1);
            if (m->unk34)
                DrawAtlasImage(25, 300, (int)(y + 180.0f));
            elapsed = (TimerMicroseconds() - m->start) / 16666;
            if (elapsed >= m->duration - 120)
                m->done = 1;
        } else {
            TextMeasureMarkup(m->text, &w, &h);
            x = 400.0f + m->x - w / 2.0f;
            y = 300.0f + m->y - h / 2.0f;
            DrawBorderRect(x - b, y - b, x + w + b, y + h + b * 2, 0xff00, 0xb0000000, 2.0f);
            SpriteDraw(0x27, 400.0f, y - b);
            if (m->unk34)
                SpriteDraw(0x2c, 400.0f, y + h + b * 2);
            else
                SpriteDraw(0x2b, 400.0f, y + h + b * 2);
            if (m->unk20) {
                elapsed = (TimerMicroseconds() - m->start) / 16666;
                if (TextDrawMarkup(m->text, elapsed, x, y))
                    m->done = 1;
            } else if (TextDrawMarkup(m->text, g_msgTimer, x, y))
                m->done = 1;
        }
    } else
        TextDraw(TEXT_CENTER | 3, m->text, 400.0f, 300.0f);
}

// FUNCTION: ABH 0x46c760
void ScriptSeek(float frame)
{
    SCRIPT_CMD *cmd;

    ScriptReset();
    cmd = g_scriptPos;
    while (frame > cmd->frame) {
        g_scriptPos++;
        cmd = g_scriptPos;
    }
    ScriptStop();
    CamSetTime(frame);
}

// FUNCTION: ABH 0x46c7f0
void LockdownSetCallback(char *name, ACTOR_CB fn)
{
    int i;
    LOCKDOWN *lock;

    for (i = 0; i < g_lockCount; i++) {
        lock = &g_locks[i];
        if (!strcmp(lock->name, name)) {
            lock->fn = fn;
            break;
        }
    }
}

// FUNCTION: ABH 0x46c890
int LockDefault(int lock)
{
    if (g_lockTimer > 3600)
        return 0;
    if (g_lockTimer < 60)
        return 1;
    if (ActorLockdownAlive(lock))
        return 1;
    if (SpawnLockdownDue(CamGetTime(), lock))
        return 1;
    if (g_lockTimer < 60)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x46c950
int ScriptExec(SCRIPT_CMD *cmd)
{
    int ret = 1;
    int unk = -1;
    LOCKDOWN *lock;
    float f;

    switch (cmd->type) {
    case 0x10001:
        CamStop();
        break;
    case 0x10007:
        CamSetSpeed(cmd->a20);
        break;
    case 0x10008:
        f = cmd->a20;
        CamSetFar(f);
        break;
    case 0x20001:
        ZgSetClearColor(cmd->a20);
        break;
    case 0x20002:
        ZgSetFogStart(cmd->f10);
        break;
    case 0x20003:
        ZgSetFogEnd(cmd->f10);
        break;
    case 0x10003:
        g_lockIndex = cmd->lockIdx;
        lock = &g_locks[cmd->lockIdx];
        g_lockFn = lock->fn;
        g_lockFrameI = (int)cmd->frame;
        g_lockFrame = (int)cmd->frame;
        g_lockdown = 1;
        CamSetTime(cmd->frame);
        CamSetSpeedRamp(100, 0);
        break;
    case 0x30005:
        ChunkRelease(cmd->a20);
        ChunkWant(cmd->a24);
        break;
    case 0x30001:
        ChunkWant(cmd->a20);
        break;
    case 0x30002:
        ChunkRelease(cmd->a20);
        break;
    case 0x30003:
        ChunkHide(cmd->a20);
        break;
    case 0x30004:
        ChunkShow(cmd->a20);
        break;
    case 0x50001:
        if (cmd->flags & 4)
            SoundPlay3D(cmd->a20, cmd->a24, 1, 1.0f, 1.0f, g_listenerPos);
        else
            SoundPlay3D(cmd->a20, cmd->a24, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    case 0x50005:
        SoundPlay3D(cmd->a20 + 0x8a, -1, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    case 0x50004:
        if ((g_gameFlags == 0x200000 || g_unk7163904) && !g_unk7163814)
            break;
        SoundSetFlags(cmd->a24 + 0xb, cmd->flags);
        if (cmd->flags & 4)
            SoundPlay3D(cmd->a20 + 0x3f, cmd->a24 + 0xb, 1, 1.0f, 1.0f, g_listenerPos);
        else if (cmd->flags & 8)
            SoundQueue(cmd->a20 + 0x3f, cmd->a24 + 0xb);
        else if (cmd->flags & 0x10) {
            SoundSetLooping(cmd->a24 + 0xb, 0);
            SoundUnqueue(cmd->a24 + 0xb);
        } else if (cmd->flags & 0x20)
            SoundStart(cmd->a24 + 0xb);
        else if (cmd->flags & 0x40)
            SoundStop(cmd->a24 + 0xb);
        else if (cmd->flags & 0x80)
            SoundFlush(cmd->a24 + 0xb);
        else
            SoundPlay3D(cmd->a20 + 0x3f, cmd->a24 + 0xb, 0, 1.0f, 1.0f, g_listenerPos);
        break;
    case 0x50002:
        SoundStop(cmd->a20);
        break;
    case 0x50003:
        SoundSetFlags(cmd->a20 + 0xb, 1);
        break;
    case 0x10002:
        g_bossDead = 1;
        break;
    case 0x10005:
        GameSetState(0x8000);
        break;
    case 0x80000:
        g_waitFlags[cmd->a20] = 1;
        break;
    case 0x80001:
        g_waitFlag = 1;
        g_waitIndex = cmd->a20;
        g_waitTimer = 0;
        break;
    case 0x40004:
        Unk452E60(cmd->a20);
        break;
    case 0x40006:
        Unk4533F0(cmd->a20);
        break;
    case 0x60000:
        MessageStart(cmd->a20);
        break;
    case 0x40005:
        ScriptSpecial(cmd->a20);
        break;
    case 0x10004:
        CamSetSpeedRamp(cmd->a20, cmd->a24);
        break;
    case 0x10006:
        BossCamStart(cmd->a20);
        break;
    case 0x40007:
        Unk459450(cmd->a20);
        break;
    case 0x40008:
        Unk458500(cmd->a20);
        break;
    default:
        DebugPrintf("Unknown script command 0x%08X", cmd->type);
        break;
    }
    return ret;
}

// FUNCTION: ABH 0x46d190
int ScriptRun(float from, float to)
{
    SCRIPT_CMD *cmd;
    float frame;
    int minLoop;
    MESSAGE *msg;
    int elapsed;

    if (g_gameMode == 1 && from <= 10940.0f && 10940.0f < to)
        BossCamStart(0x44b);
    cmd = g_scriptPos;
    frame = cmd->frame;
    if (from <= frame && frame < to) {
        minLoop = cmd->minLoop;
        if (minLoop <= g_lockTimer && ScriptExec(cmd)) {
            g_scriptPos++;
            ScriptRun(from, to);
        }
    }
    if (g_unk6880AEC)
        g_lockdown = 0;
    msg = g_msg;
    if (msg) {
        if (msg->unk14)
            CamSetTime(from);
        g_msgTimer++;
        if (msg->unk20) {
            elapsed = (int)(TimerMicroseconds() - msg->start) / 16666;
            if (elapsed >= msg->duration && msg->done)
                MessageEnd();
        } else if (g_msgTimer >= msg->duration)
            MessageEnd();
    }
    if (g_waitFlag) {
        g_waitTimer += g_unk7162420;
        if (g_waitTimer > 600)
            g_waitFlags[g_waitIndex] = 0;
        if (g_waitFlags[g_waitIndex])
            CamSetTime(from);
        else
            g_waitFlag = 0;
    }
    if (g_lockdown && g_lockFrame <= to) {
        if (g_lockFn((ACTOR *)g_lockIndex) && !g_unk71633EC) {
            CamSetTime(g_lockFrameI);
            if (g_debugFlags & 0x80)
                ;
            else
                g_lockTimer += g_unk7162420;
        } else {
            g_lockTimer = 0;
            g_lockdown = 0;
        }
    }
    return 0;
}

// FUNCTION: ABH 0x46d450
int LockdownTimer(void)
{
    return g_lockTimer;
}

// FUNCTION: ABH 0x46d480
int ScriptUnk46D480(void)
{
    return g_unk6880AEC;
}

// FUNCTION: ABH 0x46d4b0
int __cdecl ScriptCompare(const void *a, const void *b)
{
    SCRIPT_CMD *ca = (SCRIPT_CMD *)a;
    SCRIPT_CMD *cb = (SCRIPT_CMD *)b;

    if (ca->frame < cb->frame)
        return -1;
    if (ca->frame > cb->frame)
        return 1;
    return 0;
}

// FUNCTION: ABH 0x46d530
void ScriptSort(void)
{
    qsort(g_script, g_scriptCount, sizeof(SCRIPT_CMD), ScriptCompare);
}

// FUNCTION: ABH 0x46d590
int ScriptPrepare(void)
{
    SCRIPT_CMD *cmd;
    LOCKDOWN *lock;
    int n;
    int i;

    ScriptSort();
    n = 0;
    for (i = 0; i < g_scriptCount; i++) {
        cmd = &g_script[i];
        if (cmd->type == 0x10003)
            n++;
    }
    g_locks = PoolAlloc(1, n * sizeof(LOCKDOWN));
    g_lockCount = 0;
    for (i = 0; i < g_scriptCount; i++) {
        cmd = &g_script[i];
        if (cmd->type == 0x10003) {
            lock = &g_locks[g_lockCount];
            lock->fn = (ACTOR_CB)LockDefault;
            lock->index = g_lockCount;
            cmd->lockIdx = lock->index;
            strcpy(lock->name, cmd->name);
            g_lockCount++;
        }
    }
    g_lockIndex = -1;
    return 0;
}

// FUNCTION: ABH 0x46d720
int ScriptReset(void)
{
    int i;

    g_scriptPos = g_script;
    g_lockTimer = 0;
    g_waitFlag = 0;
    g_unk6880AEC = 0;
    g_lockdown = 0;
    g_lockFrameI = 0;
    g_lockFrame = 0;
    g_lockIndex = -1;
    for (i = 0; i < 10; i++)
        g_waitFlags[i] = 0;
    g_msg = 0;
    return 0;
}

// FUNCTION: ABH 0x46d7f0
int ScriptGameStart(int level)
{
    switch (level) {
    case 1:
        ScriptLoad("C01.scr");
        break;
    case 2:
        ScriptLoad("C02.scr");
        break;
    case 4:
        ScriptLoad("C03.scr");
        break;
    case 8:
        ScriptLoad("C04.scr");
        break;
    case 16:
        ScriptLoad("C05.scr");
        break;
    default:
        DebugPrintf("Unknown level in script_gamestart");
        break;
    }
    ScriptPrepare();
    ScriptReset();
    return 0;
}

// FUNCTION: ABH 0x46d900
int ScriptLoad(char *name)
{
    FILE *fp;

    fp = DataOpen(name, "rb");
    if (!fp) {
        DebugPrintf("Could not open %s.", name);
        return -1;
    }
    fseek(fp, 0, SEEK_END);
    g_scriptCount = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    g_script = PoolAlloc(1, g_scriptCount);
    fread(g_script, 1, g_scriptCount, fp);
    fclose(fp);
    g_scriptCount /= sizeof(SCRIPT_CMD);
    return 0;
}

// FUNCTION: ABH 0x46da10
int LockdownFind(char *name)
{
    int i;
    LOCKDOWN *lock;

    if (!*name)
        return -1;
    for (i = 0; i < g_lockCount; i++) {
        lock = &g_locks[i];
        if (!strcmp(lock->name, name))
            return lock->index;
    }
    return -1;
}

// FUNCTION: ABH 0x46dac0
void ScriptDebugDraw(void)
{
    LOCKDOWN *lock;

    DebugTitle("SCRIPT");
    if (g_debugFlags & 0x80)
        sprintf(g_tmpStr, "FRAME %.1f LOOP OFF", CamGetTime());
    else
        sprintf(g_tmpStr, "FRAME %.1f LOOP %d", CamGetTime(), g_lockTimer);
    DebugLine(g_tmpStr);
    if (g_lockIndex >= 0) {
        lock = &g_locks[g_lockIndex];
        sprintf(g_tmpStr, "LOCKDOWN %s", lock->name);
        DebugLine(g_tmpStr);
    }
}

// FUNCTION: ABH 0x46dbc0
void ScriptStop(void)
{
    g_lockdown = 0;
    g_msg = 0;
}
