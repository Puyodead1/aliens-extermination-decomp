/*
 * win32.c - Win32 platform layer: WinMain, the "PUG" TCP service thread,
 * OEM revision / volume info, FPU control word, joystick, timer, message
 * boxes.
 *
 * Original object boundaries: functions 0x4625B0..0x463670, bss
 * 0x68F95E4..0x68FAA30, .rdata strings 0x512FF0..0x5130B4.
 */
/* winsock2.h, not the winsock.h of windows.h: the original calls the
 * socket API through __imp_ pointers (DECLSPEC_IMPORT), each followed by
 * a /GZ __chkesp check. */
#include <winsock2.h>
#include "abh.h"
#include <stdio.h>
#include <stdlib.h>

// GLOBAL: ABH 0x68f95e4
DWORD g_maxComponentLen;

// GLOBAL: ABH 0x68f9940
char g_fsName[1024];

// GLOBAL: ABH 0x68f9d40
char g_oemRev1[256];

// GLOBAL: ABH 0x68f9e40
DWORD g_volumeSerial;

// GLOBAL: ABH 0x68f9e60
char g_oemRev2[256];

// GLOBAL: ABH 0x68f9f60
char g_regData[1024];

// GLOBAL: ABH 0x68fa360
JOYINFOEX g_joyInfo;

// GLOBAL: ABH 0x68fa3a0
char g_oemRev4[256];

// GLOBAL: ABH 0x68fa4a0
LARGE_INTEGER g_perfFrequency;

// GLOBAL: ABH 0x68fa4c0
char g_volumeName[1024];

// GLOBAL: ABH 0x68fa8c0
double g_perfScale;

// GLOBAL: ABH 0x68fa8c8
DWORD g_fsFlags;

// GLOBAL: ABH 0x68fa8e0
char g_oemRev3[256];

// GLOBAL: ABH 0x68fa9e0
HANDLE g_pugThread;

// GLOBAL: ABH 0x68fa9e4
DWORD g_pugThreadId;

// GLOBAL: ABH 0x68fa9e8
char g_pugStatus[64];

// GLOBAL: ABH 0x68faa28
int g_pugConnected;

// GLOBAL: ABH 0x68faa2c
int g_pugIdle;

// GLOBAL: ABH 0x68faa30
struct in_addr g_pugAddr;

// GLOBAL: ABH 0x68fdd80
char g_pugBuf[0x10000];

// FUNCTION: ABH 0x4625b0
int PugIsConnected(void)
{
    return g_pugConnected;
}

// FUNCTION: ABH 0x4625e0
char *PugGetStatus(void)
{
    if (g_pugConnected) {
        sprintf(g_pugStatus, "PUG: %s %d", inet_ntoa(g_pugAddr), g_pugIdle);
    }
    else {
        sprintf(g_pugStatus, "PUG: NONE");
    }
    return g_pugStatus;
}

// FUNCTION: ABH 0x462680
int PugStart(void)
{
    g_pugConnected = 0;
    g_pugThread = CreateThread(NULL, 0, PugThread, NULL, 0, &g_pugThreadId);
    return 0;
}

// FUNCTION: ABH 0x462700
void PugStop(void)
{
    g_pugConnected = 0;
}

// FUNCTION: ABH 0x462740
DWORD WINAPI PugThread(LPVOID param)
{
    SOCKET listenSock;
    WSADATA wsaData;
    struct sockaddr_in local;
    SOCKET client;
    struct sockaddr_in remote;
    int err;
    int addrlen;
    int rc;
    int received;
    int len;
    int sent;
    u_long nonblock;

    addrlen = sizeof(remote);
    rc = WSAStartup(0x101, &wsaData);
    if (rc != 0) {
        return 0;
    }
    SetThreadPriority(g_pugThread, THREAD_PRIORITY_ABOVE_NORMAL);
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = INADDR_ANY;
    local.sin_port = htons(2112);
    listenSock = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSock == INVALID_SOCKET) {
        return 0;
    }
    if (bind(listenSock, (struct sockaddr *)&local, sizeof(local))) {
        return 0;
    }
    if (listen(listenSock, 10)) {
        return 0;
    }
    while (1) {
        nonblock = 1;
        g_pugConnected = 0;
        client = accept(listenSock, (struct sockaddr *)&remote, &addrlen);
        g_pugConnected = 1;
        g_pugAddr = remote.sin_addr;
        g_pugIdle = 0;
        ioctlsocket(client, FIONBIO, &nonblock);
        while (g_pugConnected) {
            received = recv(client, g_pugBuf, 0x10000, 0);
            if (received > 0) {
                PugReceive(g_pugBuf, received);
                g_pugIdle = 0;
            }
            if (received == SOCKET_ERROR) {
                err = WSAGetLastError();
                switch (err) {
                case WSAEWOULDBLOCK:
                    break;
                default:
                    g_pugConnected = 0;
                }
            }
            len = PugBuildReply(g_pugBuf);
            if (len > 0) {
                sent = send(client, g_pugBuf, len, 0);
                if (sent == SOCKET_ERROR) {
                    err = WSAGetLastError();
                    switch (err) {
                    default:
                        break;
                    }
                    Sleep(10);
                    continue;
                }
                if (len != sent) {
                    DebugPrintf("Bad send TCP/IP");
                }
                g_pugIdle = 0;
            }
            Sleep(1);
        }
        closesocket(client);
    }
    closesocket(listenSock);
    WSACleanup();
    return 0;
}

// FUNCTION: ABH 0x462b60
char *GetOemRev1(void)
{
    return g_oemRev1;
}

// FUNCTION: ABH 0x462b90
char *GetOemRev2(void)
{
    return g_oemRev2;
}

// FUNCTION: ABH 0x462bc0
char *GetOemRev3(void)
{
    return g_oemRev3;
}

// FUNCTION: ABH 0x462bf0
char *GetOemRev4(void)
{
    return g_oemRev4;
}

// FUNCTION: ABH 0x462c20
DWORD GetVolumeSerial(void)
{
    return g_volumeSerial;
}

// Forces 64-bit precision, all exceptions masked, round-to-nearest.
// Returns nonzero if the control word had to be changed.
// FUNCTION: ABH 0x462c50
int FpuSetup(unsigned short *saved)
{
    int changed;
    unsigned short newcw;
    unsigned short cw;

    changed = 0;
    __asm fstcw cw
    if ((cw & 0x300) || (cw & 0x3F) != 0x3F || (cw & 0xC00)) {
        __asm {
            mov ax, cw
            and ax, 0FCFFh
            or ax, 3Fh
            and ax, 0F3FFh
            mov newcw, ax
            fldcw newcw
        }
        changed = 1;
    }
    *saved = cw;
    return changed;
}

// FUNCTION: ABH 0x462d10
void FpuRestore(unsigned short cw)
{
    __asm fldcw cw
}

// RUNTIMEOEMREV (machine environment) holds up to four comma separated
// revision strings, e.g. for the cabinet's OEM image.
// FUNCTION: ABH 0x462d50
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
    DWORD minWorkingSet;
    DWORD maxWorkingSet;
    HANDLE hProcess;
    BOOL ok;
    DWORD err;
    DWORD cbData;
    LONG status;
    HKEY hKey;
    DWORD type;
    char *src;
    char *dst;

    ParseCommandLine(lpCmdLine);
    VersionInit();
    QueryPerformanceFrequency(&g_perfFrequency);
    g_perfScale = (double)g_perfFrequency.QuadPart;
    g_perfScale = g_perfScale / 1000000.0;
    sprintf(g_oemRev1, "ERROR");
    sprintf(g_oemRev2, "ERROR");
    sprintf(g_oemRev3, "ERROR");
    sprintf(g_oemRev4, "ERROR");
    status = RegOpenKeyExA(HKEY_LOCAL_MACHINE,
                           "System\\CurrentControlSet\\Control\\Session Manager\\Environment",
                           0, KEY_READ, &hKey);
    if (status == ERROR_SUCCESS) {
        type = REG_SZ;
        status = RegQueryValueExA(hKey, "RUNTIMEOEMREV", NULL, &type, (LPBYTE)g_regData, &cbData);
        if (status == ERROR_SUCCESS) {
            src = g_regData;

            dst = g_oemRev1;
            while (*src && *src != ',') {
                *dst = *src;
                dst++;
                src++;
            }
            if (dst != g_oemRev1) {
                *dst = 0;
            }
            if (*src) {
                src++;
            }

            dst = g_oemRev2;
            while (*src && *src != ',') {
                *dst = *src;
                dst++;
                src++;
            }
            if (dst != g_oemRev2) {
                *dst = 0;
            }
            if (*src) {
                src++;
            }

            dst = g_oemRev3;
            while (*src && *src != ',') {
                *dst = *src;
                dst++;
                src++;
            }
            if (dst != g_oemRev3) {
                *dst = 0;
            }
            if (*src) {
                src++;
            }

            dst = g_oemRev4;
            while (*src && *src != ',') {
                *dst = *src;
                dst++;
                src++;
            }
            if (dst != g_oemRev4) {
                *dst = 0;
            }
        }
    }
    ok = GetVolumeInformationA(NULL, g_volumeName, sizeof(g_volumeName), &g_volumeSerial,
                               &g_maxComponentLen, &g_fsFlags, g_fsName, sizeof(g_fsName));
    if (!ok) {
        err = GetLastError();
    }
    StartLog("start");
    PugStart();
    StartLog("pug");
    hProcess = GetCurrentProcess();
    GetProcessWorkingSetSize(hProcess, &minWorkingSet, &maxWorkingSet);
    minWorkingSet = 0x12000000;
    maxWorkingSet = 0x16000000;
    SetProcessWorkingSetSize(hProcess, minWorkingSet, maxWorkingSet);
    GetProcessWorkingSetSize(hProcess, &minWorkingSet, &maxWorkingSet);
    return main(nShowCmd, &lpCmdLine);
}

// FUNCTION: ABH 0x463190
JOYINFOEX *JoyRead(UINT id)
{
    MMRESULT rc;

    g_joyInfo.dwSize = sizeof(JOYINFOEX);
    g_joyInfo.dwFlags = JOY_RETURNALL;
    rc = joyGetPosEx(id, &g_joyInfo);
    if (rc != JOYERR_NOERROR) {
        return NULL;
    }
    return &g_joyInfo;
}

// FUNCTION: ABH 0x463220
int JoyUpdate(UINT id, INPUT_STATE *in)
{
    JOYINFOEX *joy;

    if (!in->joyEnabled) {
        return 0;
    }
    joy = JoyRead(id);
    if (joy == NULL) {
        in->joyEnabled = 0;
        return 0;
    }
    if (joy->dwButtons & JOY_BUTTON1) {
        in->buttons |= 0x10;
    }
    if (joy->dwButtons & JOY_BUTTON2) {
        in->buttons |= 0x20;
    }
    if (joy->dwButtons & JOY_BUTTON3) {
        in->buttons |= 0x40;
    }
    if (joy->dwButtons & JOY_BUTTON4) {
        in->buttons |= 0x80;
    }
    if (joy->dwButtons & JOY_BUTTON5) {
        in->buttons |= 0x100;
    }
    if (joy->dwButtons & JOY_BUTTON6) {
        in->buttons |= 0x200;
    }
    if (joy->dwButtons & JOY_BUTTON7) {
        in->buttons |= 0x400;
    }
    if (joy->dwButtons & JOY_BUTTON8) {
        in->buttons |= 0x800;
    }
    if (joy->dwButtons & JOY_BUTTON9) {
        in->buttons |= 0x1000;
    }
    if (joy->dwButtons & JOY_BUTTON10) {
        in->buttons |= 0x2000;
    }
    if (joy->dwButtons & JOY_BUTTON11) {
        in->buttons |= 0x4000;
    }
    in->joyRawX = joy->dwXpos;
    in->joyRawY = joy->dwYpos;
    in->joyRawX -= 0x7FFF;
    in->joyRawY -= 0x7FFF;
    in->joyRawX /= 256;
    in->joyRawY /= 256;
    in->joyX = (joy->dwXpos - 32767.0f) / 32767.0f;
    in->joyY = (joy->dwYpos - 32767.0f) / 32767.0f;
    in->joyZ = (joy->dwZpos - 32767.0f) / 32767.0f;
    in->joyR = (joy->dwRpos - 32767.0f) / 32767.0f;
    return 1;
}

// FUNCTION: ABH 0x463590
int TimerMicroseconds(void)
{
    LARGE_INTEGER count;
    double ticks;
    double us;
    int result;

    QueryPerformanceCounter(&count);
    ticks = (double)count.QuadPart;
    us = ticks / g_perfScale;
    result = (int)us;
    return result;
}

// FUNCTION: ABH 0x463600
void StartLog(char *text)
{
    if (LogEnabled()) {
        MessageBoxA(NULL, text, "Start log", MB_ICONWARNING);
    }
}

// FUNCTION: ABH 0x463670
void FatalError(char *text)
{
    MessageBoxA(NULL, text, "FATAL ERROR", MB_ICONERROR);
    exit(1);
}
