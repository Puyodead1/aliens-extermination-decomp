/*
 * dongle.c - stand-in for the dongle library linked into abh.exe after
 * LIBCD (0x4AF5C0..). It is a prebuilt, optimised third-party library:
 * accessors over a record read from a HASP4 key through hasp() (services
 * 1, 5 and 50 = IsHasp, HaspStatus, ReadBlock at 0x4AF9D0). It cannot be
 * obtained and is out of scope, so only the entry points the game calls
 * exist here.
 *
 * The real library does nothing a key-less stand-in cannot: it checks that
 * a key answers, reads a 56-byte block from it and copies the strings in
 * that block into a record. This stand-in fills the same record from a
 * built-in block, as if an Aliens key were attached (tools/patch_dongle.py
 * does the same to a copy of the original exe).
 *
 * Built into build/dongle.lib without /ZI so that, as in the original,
 * calls to it are direct instead of going through incremental-link thunks.
 * The LIBRARY annotations (name references, as reccmp requires) keep these
 * out of the score with --nolib while calls to them still show names.
 */
#include <stddef.h>
#include <string.h>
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

/* The record the library keeps at 0xA0A8F8, each string terminated. */
typedef struct {
    unsigned char present;
    char game[7];       /* +0x01 */
    char version[4];    /* +0x08 */
    char region[4];     /* +0x0C */
    char field1[5];     /* +0x10 */
    char field2[4];     /* +0x15 */
    char field3[2];     /* +0x19 */
} DONGLE_RECORD;

/* The start of the key's memory block, laid out as the library reads it:
 * game (6), version (3), field 1 (4), region (2), one unused byte,
 * field 2 (3), field 3 (1). The game checks game, version and region
 * ("US" or "JP"); the fields and the key ID are read but never used. */
static const char s_keyBlock[20] = "ALIENS" "1.0" "\0\0\0\0" "US" "\0" "\0\0\0" "\0";

static DONGLE_RECORD s_record;

/* ReadBlock (service 50) and the copy into the record (0x4AF7D0). */
static unsigned char KeyRead(void)
{
    memset(&s_record, 0, sizeof(s_record));
    memcpy(s_record.game, s_keyBlock + 0, 6);
    memcpy(s_record.version, s_keyBlock + 6, 3);
    memcpy(s_record.field1, s_keyBlock + 9, 4);
    memcpy(s_record.region, s_keyBlock + 13, 2);
    memcpy(s_record.field2, s_keyBlock + 16, 3);
    memcpy(s_record.field3, s_keyBlock + 19, 1);
    s_record.present = 1;
    return 1;
}

unsigned char __cdecl DongleOpen(void)
{
    KeyRead();
    return KeyRead();
}

unsigned char __cdecl DongleCheck(void)
{
    return KeyRead();
}

char *__cdecl DongleGetRegion(void)
{
    return s_record.present ? s_record.region : NULL;
}

char *__cdecl DongleGetGame(void)
{
    return s_record.present ? s_record.game : NULL;
}

char *__cdecl DongleGetVersion(void)
{
    return s_record.present ? s_record.version : NULL;
}

/* The key ID (service 6); the game stores it but never uses it. */
int __cdecl DongleGetNumber(void)
{
    return 0;
}

char *__cdecl DongleGetField1(void)
{
    return s_record.present ? s_record.field1 : NULL;
}

char *__cdecl DongleGetField2(void)
{
    return s_record.present ? s_record.field2 : NULL;
}

char *__cdecl DongleGetField3(void)
{
    return s_record.present ? s_record.field3 : NULL;
}
