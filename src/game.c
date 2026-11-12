/*
 * game.c - provisional home for functions of the large game object that
 * uses the globals around 0x7162000..0x7165000. Its real extent is not
 * known yet (roughly 0x41D000..0x427000); functions move out when object
 * boundaries become clear.
 */
#include "abh.h"
#include <string.h>

// GLOBAL: ABH 0x7163f48
int g_optLog;

// GLOBAL: ABH 0x7163f4c
int g_optFullscreen;

// GLOBAL: ABH 0x7163f50
int g_optMessages;

// GLOBAL: ABH 0x7163f54
int g_optNoAvi;

// GLOBAL: ABH 0x7163f58
int g_optNoOverload;

// FUNCTION: ABH 0x423c30
void ParseCommandLine(char *cmdline)
{
    g_optFullscreen = 1;
    g_optLog = 0;
    g_optMessages = 0;
    g_optNoAvi = 0;
    g_optNoOverload = 0;
    if (strstr(cmdline, "-noavi"))
        g_optNoAvi = 1;
    if (strstr(cmdline, "-nooverload"))
        g_optNoOverload = 1;
    if (strstr(cmdline, "-log"))
        g_optLog = 1;
    if (strstr(cmdline, "-win")) {
        g_optFullscreen = 0;
        g_optMessages = 1;
    }
    if (strstr(cmdline, "-message"))
        g_optMessages = 1;
    if (strstr(cmdline, "-full"))
        g_optFullscreen = 1;
}

// FUNCTION: ABH 0x423da0
int LogEnabled(void)
{
    return g_optLog;
}
