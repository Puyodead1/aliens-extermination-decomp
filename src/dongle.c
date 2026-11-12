/*
 * dongle.c - game side of the copy protection: reads game name, version
 * and region from the dongle library and re-checks them from a thread
 * every 15 seconds. The library itself (HASP based, linked after LIBCD at
 * 0x4AF5C0..) is not decompiled; src/lib/dongle.c stands in for it.
 *
 * Original object: functions 0x45F490..0x45F7D0, data 0xA05750..0xA05878,
 * .rdata strings 0x512E3C..0x512E4C.
 */
#include "abh.h"
#include <string.h>

// GLOBAL: ABH 0xa05750
HANDLE g_dongleThread;

// GLOBAL: ABH 0xa05754
DWORD g_dongleThreadId;

// GLOBAL: ABH 0xa05758
int g_dongleValid;

// GLOBAL: ABH 0xa0575c
char *g_dongleRegion;

// GLOBAL: ABH 0xa05760
char *g_dongleGame;

// GLOBAL: ABH 0xa05764
char *g_dongleVersion;

// GLOBAL: ABH 0xa05768
char *g_dongleField1;

// GLOBAL: ABH 0xa0576c
char *g_dongleField2;

// GLOBAL: ABH 0xa05770
char *g_dongleField3;

// GLOBAL: ABH 0xa05774
char g_dongleRegionName[256];

// GLOBAL: ABH 0xa05874
int g_dongleNumber;

// FUNCTION: ABH 0x45f490
void DongleRead(void)
{
    if (g_dongleRegion) {
        if (strcmp(g_dongleRegion, "US"))
            g_dongleRegion = DongleGetRegion();
    } else {
        g_dongleRegion = DongleGetRegion();
    }
    g_dongleGame = DongleGetGame();
    g_dongleVersion = DongleGetVersion();
    g_dongleField1 = DongleGetField1();
    g_dongleField2 = DongleGetField2();
    g_dongleField3 = DongleGetField3();
    g_dongleNumber = DongleGetNumber();
    strcpy(g_dongleRegionName, g_dongleRegion);

    if (strcmp(g_dongleGame, "ALIENS"))
        g_dongleValid = 0;
    else if (strcmp(g_dongleVersion, "1.0"))
        g_dongleValid = 0;
    else if (strcmp(g_dongleRegion, "US") && strcmp(g_dongleRegion, "JP"))
        g_dongleValid = 0;
    else
        g_dongleValid = 1;
}

// FUNCTION: ABH 0x45f620
void DonglePoll(void)
{
    int ok;

    ok = DongleCheck();
    if (ok)
        DongleRead();
    else
        g_dongleValid = 0;
}

// FUNCTION: ABH 0x45f680
DWORD WINAPI DongleThread(LPVOID param)
{
    while (1) {
        DonglePoll();
        while (!g_dongleValid) {
            Sleep(100);
            DonglePoll();
        }
        Sleep(15000);
    }
}

// FUNCTION: ABH 0x45f710
int DongleIsValid(void)
{
    return g_dongleValid;
}

// FUNCTION: ABH 0x45f740
int DongleStart(void)
{
    int ok;

    ok = DongleOpen();
    if (ok)
        DonglePoll();
    g_dongleThread = CreateThread(NULL, 0, DongleThread, NULL, 0, &g_dongleThreadId);
    return g_dongleValid;
}

// FUNCTION: ABH 0x45f7d0
char *DongleRegionName(void)
{
    return g_dongleRegionName;
}
