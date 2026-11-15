/*
 * pug.c - the "pug" debug protocol spoken over the win32.c socket.
 *
 * Packets are 'C', type, 16-bit length, payload, 8-bit sum of the payload.
 * Received bytes go through a 64 KB ring buffer and are parsed into
 * g_packet; replies are queued in g_txBuf and collected by the socket
 * thread through PugBuildReply.
 *
 * Original object boundaries: functions 0x465E30..0x466A4B,
 * bss 0x68BFC04..0x68F95E0 (interleaved with other objects' data).
 */
#include "abh.h"
#include <string.h>

// GLOBAL: ABH 0x68bfc04
int g_txLen;

// GLOBAL: ABH 0x68c95ac
int g_rxHead;

// GLOBAL: ABH 0x68c95c0
unsigned char g_rxBuf[0x10000];

// GLOBAL: ABH 0x68d95c0
int g_rxState;

// GLOBAL: ABH 0x68d95e0
char g_txBuf[0x10000];

// GLOBAL: ABH 0x68e95e0
unsigned char g_packet[0x10000];

// GLOBAL: ABH 0x68f95e0
int g_rxTail;

// FUNCTION: ABH 0x465e30
int PugReset(void)
{
    g_rxState = 1;
    g_rxTail = 0;
    g_rxHead = 0;
    g_txLen = 0;
    return 0;
}

// FUNCTION: ABH 0x465e90
void PugQueue(char *src, int len)
{
    char *dst;

    dst = g_txBuf + g_txLen;
    if (g_txLen + len > 0x10000)
        return;
    while (len > 0) {
        *dst = *src;
        dst++;
        src++;
        g_txLen++;
        len--;
    }
}

// FUNCTION: ABH 0x465f40
void PugSend(char type, unsigned short len, char *data)
{
    char *p;
    int i;
    char sum;
    char sync;

    sum = 0;
    sync = 'C';
    if (!PugIsConnected())
        return;
    p = data;
    for (i = 0; i < len; i++) {
        sum += *p;
        p++;
    }
    PugQueue(&sync, 1);
    PugQueue(&type, 1);
    PugQueue((char *)&len, 2);
    PugQueue(data, len);
    PugQueue(&sum, 1);
}

// FUNCTION: ABH 0x466040
void PugHandle(unsigned char type, char *data, unsigned short len)
{
    int n;
    float f;
    int arg;
    char *reply;
    char buf[0x2E4];
    char *list;

    switch (type) {
    case 144:
        f = CamGetTime();
        PugSend(2, 4, (char *)&f);
        break;
    case 145:
        CamStop();
        break;
    case 146:
        CamGo();
        break;
    case 147:
        memcpy(&f, data, 4);
        CamAddTime(f);
        break;
    case 148:
        memcpy(&f, data, 4);
        CamSetSpeed((int)(f * 100.0f));
        break;
    case 48:
        memcpy(&f, data, 4);
        CamSeek(f);
        break;
    case 3:
        memcpy(&arg, data, 4);
        g_debugFlags |= arg;
        break;
    case 4:
        memcpy(&arg, data, 4);
        g_debugFlags &= ~arg;
        break;
    case 6:
        memcpy(&arg, data, 4);
        g_debugFlags = arg;
        break;
    case 160:
        memcpy(&arg, data, 4);
        ActorListIds(&reply, &n, arg);
        if (n > 63)
            n = 63;
        PugSend(0x10, (unsigned char)(n * 4), reply);
        break;
    case 161:
        memcpy(&arg, data, 4);
        if (SpawnCopy(arg, buf))
            PugSend(0x11, 0x2E4, buf);
        break;
    case 162:
        memcpy(&arg, data, 4);
        if (SpawnCopy(arg, buf))
            PugSend(0x13, 0x2E4, buf);
        break;
    case 163:
        n = SceneListAreas((SCENE_REC **)&list);
        if (n)
            PugSend(0x16, n * 0x50, list);
        break;
    case 18:
        memcpy(&arg, data, 4);
        ActorPickId(arg);
        break;
    case 20:
        SpawnEdit((ACTOR_DEF *)data);
        break;
    case 5:
        memcpy(&n, data, 4);
        g_unk7163574 = (int)SceneFindId(n);
        break;
    case 23:
        memcpy(&arg, data, 4);
        SpawnDelete(arg);
        break;
    case 24:
        memcpy(&arg, data, 4);
        SpawnSetUnk4C(arg);
        break;
    case 25:
        SpawnDuplicate();
        break;
    case 27:
        ActorDropDown();
        break;
    case 28:
        ActorDropUp();
        break;
    case 29:
        ActorFitPath();
        break;
    case 64:
        memcpy(&arg, data, 4);
        ZgSetClearColor(arg);
        break;
    case 65:
        memcpy(&f, data, 4);
        ZgSetFogStart(f);
        break;
    case 66:
        memcpy(&f, data, 4);
        ZgSetFogEnd(f);
        break;
    }
}

// FUNCTION: ABH 0x4665e0
int PugParse(void)
{
    unsigned char hi;
    unsigned char lo;
    unsigned char type;
    unsigned char check;
    unsigned char sum;
    unsigned short len;
    int i;
    int avail;
    unsigned char c;

    avail = g_rxHead - g_rxTail;
    avail += 0x10000;
    avail %= 0x10000;
    if (g_rxState == 1) {
        c = g_rxBuf[g_rxTail];
        while (avail > 0 && c != 'C') {
            avail--;
            g_rxTail++;
            g_rxTail %= 0x10000;
            c = g_rxBuf[g_rxTail];
        }
        if (avail <= 0)
            return 0;
        g_rxState = 2;
    }
    if (g_rxState == 2) {
        if (avail < 3)
            return 0;
        type = g_rxBuf[(g_rxTail + 1) % 0x10000];
        lo = g_rxBuf[(g_rxTail + 2) % 0x10000];
        hi = g_rxBuf[(g_rxTail + 3) % 0x10000];
        len = hi;
        len <<= 8;
        len |= lo;
        if (avail < len + 4)
            return 0;
        sum = 0;
        for (i = 0; i < len; i++) {
            g_packet[i] = g_rxBuf[(g_rxTail + i + 4) % 0x10000];
            sum += g_packet[i];
        }
        check = g_rxBuf[(g_rxTail + i + 4) % 0x10000];
        g_rxTail = g_rxTail + len + 5;
        g_rxTail %= 0x10000;
        g_rxState = 1;
        if (check == sum) {
            PugHandle(type, (char *)g_packet, len);
            return 1;
        }
    }
    return 0;
}

// FUNCTION: ABH 0x466910
int PugReceive(char *buf, int len)
{
    int any;

    while (len > 0) {
        g_rxBuf[g_rxHead] = *buf;
        buf++;
        g_rxHead++;
        g_rxHead %= 0x10000;
        len--;
    }
    any = 0;
    while (PugParse())
        any = 1;
    return any;
}

// FUNCTION: ABH 0x4669e0
int PugBuildReply(char *buf)
{
    int n;

    n = 0;
    if (g_txLen) {
        n = g_txLen;
        memcpy(buf, g_txBuf, g_txLen);
        g_txLen = 0;
    }
    return n;
}
