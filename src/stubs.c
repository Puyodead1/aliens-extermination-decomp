/*
 * stubs.c - placeholders for functions not decompiled yet.
 *
 * Each stub carries the original address so reccmp can resolve calls to it.
 * When a function is decompiled it moves to the file of its original object.
 * Functions here must stay in ascending address order.
 */
#include "abh.h"

// STUB: ABH 0x44aa60
int __cdecl main(int argc, char **argv)
{
    return 0;
}

// STUB: ABH 0x45f800
void __cdecl DebugPrintf(const char *fmt, ...)
{
}

// STUB: ABH 0x466910
void PugReceive(char *buf, int len)
{
}

// STUB: ABH 0x4669e0
int PugBuildReply(char *buf)
{
    return 0;
}
