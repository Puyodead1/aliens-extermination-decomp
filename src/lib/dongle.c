/*
 * dongle.c - stand-in for the dongle library linked into abh.exe after
 * LIBCD (0x4AF5C0..). It is a prebuilt, optimised third-party library:
 * accessors over a record read from a HASP4 key through hasp() (services
 * 1, 5 and 50 = IsHasp, HaspStatus, ReadBlock at 0x4AF9D0). It cannot be
 * obtained and is out of scope, so only the entry points the game calls
 * exist here, as empty functions.
 *
 * Built into build/dongle.lib without /ZI so that, as in the original,
 * calls to it are direct instead of going through incremental-link thunks.
 * The LIBRARY annotations (name references, as reccmp requires) keep these
 * out of the score with --nolib while calls to them still show names.
 */
#include <stddef.h>
#include "abh.h"

// LIBRARY: ABH 0x4af5c0
// DongleOpen

// LIBRARY: ABH 0x4af5e0
// DongleCheck

// LIBRARY: ABH 0x4af5f0
// DongleGetRegion

// LIBRARY: ABH 0x4af610
// DongleGetGame

// LIBRARY: ABH 0x4af630
// DongleGetVersion

// LIBRARY: ABH 0x4af650
// DongleGetNumber

// LIBRARY: ABH 0x4af670
// DongleGetField1

// LIBRARY: ABH 0x4af690
// DongleGetField2

// LIBRARY: ABH 0x4af6b0
// DongleGetField3

unsigned char __cdecl DongleOpen(void)
{
    return 0;
}

unsigned char __cdecl DongleCheck(void)
{
    return 0;
}

char *__cdecl DongleGetRegion(void)
{
    return NULL;
}

char *__cdecl DongleGetGame(void)
{
    return NULL;
}

char *__cdecl DongleGetVersion(void)
{
    return NULL;
}

int __cdecl DongleGetNumber(void)
{
    return 0;
}

char *__cdecl DongleGetField1(void)
{
    return NULL;
}

char *__cdecl DongleGetField2(void)
{
    return NULL;
}

char *__cdecl DongleGetField3(void)
{
    return NULL;
}
