/*
 * hid.c - light-gun and I/O board input over USB HID: device discovery
 * through SetupAPI, recoil/lamp/score-digit output reports, a polling
 * thread for the trigger keys, keyboard button mapping and a service-mode
 * key sequence driven by Scroll Lock.
 *
 * Original object boundaries: functions 0x4608C0..0x462521, bss
 * 0x690DD80..0x690F098, .data tables 0x9E8F40..0x9E9008.
 */
#include "abh.h"
#include <stdlib.h>
#include <string.h>
#include <setupapi.h>
#include <hidsdi.h>

#define GUN_VID     0x04B4
#define GUN_PID     0x6870
#define IO_PID      0x7013
#define IO_VID_ALT  0x1AB7

/* One opened HID device. 0x4E0 bytes. */
typedef struct HIDDEV {
    char path[1024];                /* 0x000 */
    int pathLen;                    /* 0x400 */
    HANDLE handle;                  /* 0x404 */
    PHIDP_PREPARSED_DATA ppd;       /* 0x408 */
    HIDP_CAPS caps;                 /* 0x40C */
    HIDD_ATTRIBUTES attr;           /* 0x44C */
    unsigned char outBuf[64];       /* 0x458 */
    DWORD written;                  /* 0x498 */
    DWORD bytesRead;                /* 0x49C */
    unsigned char inBuf[64];        /* 0x4A0 */
} HIDDEV;

/* Debounced key watched by GunThread. */
typedef struct KEYREC {
    int count;                      /* 0x00: completed presses */
    SHORT state;                    /* 0x04: last GetAsyncKeyState */
    int down;                       /* 0x08 */
    int wasDown;                    /* 0x0C */
    int vkey;                       /* 0x10 */
    DWORD downTime;                 /* 0x14 */
} KEYREC;

typedef struct KEYMAP {
    unsigned char vkey;
    int bits;
} KEYMAP;

/* Scroll Lock service sequence. */
typedef struct SEQ {
    int state;                      /* 0x0 */
    int setting;                    /* 0x4 */
    DWORD time;                     /* 0x8 */
    int counter;                    /* 0xC */
} SEQ;

int  GunCount(void);
int  IoCount(void);
int  GunVersion(int n);
int  IoVersion(void);
JOYINFOEX *GunRead(UINT id);
void GunInitRecoil(void);
int  GunUpdate(UINT id, INPUT_STATE *in);
void SetLamps(int bits);
void SetDigits(int idx, int value);
void SetDigitsRaw(int idx, unsigned char hi, unsigned char lo);
void GunReadReport(int idx, int unused);
int  HidWrite(HIDDEV *dev, char a, char b, char c);
int  GunSend(int idx, char a, char b, char c);
void GunRecoil(int idx);
int  HidOpen(HIDDEV *dev, char *path, unsigned short vid, unsigned short pid);
void GunInit(void);
DWORD WINAPI GunThread(LPVOID param);
int  KeyboardUpdate(int a, unsigned int *buttons);
int  KeyboardScan(void);
void ScrollLockOn(SEQ *s);
void ScrollLockOff(SEQ *s);
void SequenceReset(void);
void SequenceUpdate(void);

// GLOBAL: ABH 0x9e8f40
KEYMAP g_keyMapA[11] = {
    { 0xA2, 0x01000000 },           /* VK_LCONTROL */
    { 0xA0, 0x02000000 },           /* VK_LSHIFT */
    { 0xA4, 0x04000000 },           /* VK_LMENU */
    { 0x5B, 0x08000000 },           /* VK_LWIN */
    { '1',  0x00010000 },
    { '2',  0x00020000 },
    { '5',  0x00100000 },
    { '6',  0x00200000 },
    { '9',  0x00400000 },
    { '0',  0x00800000 },
    { '8',  0x10000000 },
};

// GLOBAL: ABH 0x9e8f98
KEYMAP g_keyMapB[11] = {
    { 0x60, 0x01000000 },           /* numpad */
    { 0x63, 0x02000000 },
    { 0x64, 0x04000000 },
    { 0x65, 0x08000000 },
    { 0x61, 0x00010000 },
    { 0x62, 0x00020000 },
    { 0x67, 0x00100000 },
    { 0x68, 0x00200000 },
    { 0x69, 0x00400000 },
    { 0x66, 0x00800000 },
    { 0x6F, 0x10000000 },
};

// GLOBAL: ABH 0x9e8ff0
unsigned char g_scanKeys[24] = {
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0x5B, 0x5C,
    '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
    0x0D, 0x20, 0x25, 0x26, 0x27, 0x28,
};

// GLOBAL: ABH 0x690dd80
KEYREC g_keys[4];

// GLOBAL: ABH 0x690e120
HANDLE g_gunThread;

// GLOBAL: ABH 0x690e124
DWORD g_gunThreadId;

// GLOBAL: ABH 0x690e128
HIDDEV g_guns[2];

// GLOBAL: ABH 0x690eae8
HIDDEV g_ioBoard;

// GLOBAL: ABH 0x690efc8
int g_gunCount;

// GLOBAL: ABH 0x690efcc
int g_ioCount;

// GLOBAL: ABH 0x690efd0
int g_recoilPower[2];

// GLOBAL: ABH 0x690efd8
int g_recoilLen[2];

// GLOBAL: ABH 0x690efe0
unsigned short g_digits[2];

// GLOBAL: ABH 0x690efe4
unsigned char g_lamp[2];

// GLOBAL: ABH 0x690efe6
unsigned char g_lampPulse[2];

// GLOBAL: ABH 0x690efe8
JOYINFOEX g_gunJoy[2];

// GLOBAL: ABH 0x690f050
MMRESULT g_gunJoyErr[2];

// GLOBAL: ABH 0x690f058
int g_recoilCount[2];

// GLOBAL: ABH 0x690f060
unsigned short g_digitsSent[2];

// GLOBAL: ABH 0x690f064
unsigned char g_lampSent[2];

// GLOBAL: ABH 0x690f070
SEQ g_seq;

// GLOBAL: ABH 0x690f080
CRITICAL_SECTION g_keyLock;

// FUNCTION: ABH 0x4608c0
int GunCount(void)
{
    return g_gunCount;
}

// FUNCTION: ABH 0x4608f0
int IoCount(void)
{
    return g_ioCount;
}

// FUNCTION: ABH 0x460920
int GunVersion(int n)
{
    HIDDEV *d;

    if (n >= g_gunCount)
        return 0;
    d = &g_guns[n];
    return d->attr.VersionNumber;
}

// FUNCTION: ABH 0x460990
int IoVersion(void)
{
    if (g_ioCount < 1)
        return 0;
    return g_ioBoard.attr.VersionNumber;
}

// FUNCTION: ABH 0x4609e0
JOYINFOEX *GunRead(UINT id)
{
    MMRESULT err;

    g_gunJoy[id].dwSize = sizeof(JOYINFOEX);
    g_gunJoy[id].dwFlags = JOY_RETURNALL;
    err = joyGetPosEx(id, &g_gunJoy[id]);
    if (err) {
        DebugPrintf("GUN INPUT %d ERROR %d", id, err);
        g_gunJoyErr[id] = err;
        return NULL;
    }
    if (g_gunJoyErr[id]) {
        g_recoilCount[0] = 10;
        g_recoilCount[1] = 10;
        g_gunJoyErr[id] = err;
    }
    return &g_gunJoy[id];
}

// FUNCTION: ABH 0x460af0
void GunInitRecoil(void)
{
    g_recoilPower[0] = SettingGet(SET_P1_GUN_POWER) * 24 / 100;
    g_recoilLen[0] = 64;
    g_recoilPower[1] = SettingGet(SET_P2_GUN_POWER) * 24 / 100;
    g_recoilLen[1] = 64;
    GunRecoil(0);
    GunRecoil(1);
}

// FUNCTION: ABH 0x460ba0
int GunUpdate(UINT id, INPUT_STATE *in)
{
    JOYINFOEX *joy;

    joy = GunRead(id);
    if (joy) {
        in->buttons = 0;
        if (joy->dwButtons & 1)
            in->buttons |= 0x10;
        if (joy->dwButtons & 2)
            in->buttons |= 0x20;
        if (joy->dwButtons & 4)
            in->buttons |= 0x40;
        in->joyRawX = joy->dwXpos;
        in->joyRawY = joy->dwYpos;
        return 1;
    } else {
        return 0;
    }
}

// FUNCTION: ABH 0x460c90
void SetLamps(int bits)
{
    if (bits & 1)
        g_lampPulse[0] |= 1;
    if (bits & 2)
        g_lampPulse[1] |= 1;
    if (SettingGet(SET_GUN_BOARD_REVISION) == 1) {
        if (bits & 4)
            g_lamp[0] |= 4;
        else
            g_lamp[0] &= ~4;
        if (bits & 8)
            g_lamp[1] |= 4;
        else
            g_lamp[1] &= ~4;
    } else {
        if (bits & 4)
            g_lamp[0] |= 2;
        else
            g_lamp[0] &= ~2;
        if (bits & 8)
            g_lamp[1] |= 2;
        else
            g_lamp[1] &= ~2;
    }
}

// FUNCTION: ABH 0x460de0
void SetDigits(int idx, int value)
{
    unsigned short lo;
    unsigned short hi;

    if (value < 0) {
        g_digits[idx] = 0x0A0A;
    } else {
        lo = value % 10;
        hi = value / 10;
        g_digits[idx] = (hi << 8) | lo;
    }
}

// FUNCTION: ABH 0x460e80
void SetDigitsRaw(int idx, unsigned char h, unsigned char l)
{
    unsigned short lo;
    unsigned short hi;

    hi = h;
    lo = l;
    g_digits[idx] = (hi << 8) | lo;
}

// FUNCTION: ABH 0x460f00
void GunReadReport(int idx, int unused)
{
    HIDDEV *dev;

    if (idx + 1 > g_gunCount)
        return;
    dev = &g_guns[idx];
    ReadFile(dev->handle, dev->inBuf, 6, &dev->bytesRead, NULL);
}

// FUNCTION: ABH 0x460fb0
int HidWrite(HIDDEV *dev, char a, char b, char c)
{
    DWORD len;

    len = dev->caps.OutputReportByteLength;
    memset(dev->outBuf, 0, len);
    dev->outBuf[0] = a;
    dev->outBuf[1] = b;
    dev->outBuf[2] = c;
    WriteFile(dev->handle, dev->outBuf, len, &dev->written, NULL);
    if (dev->written != len) {
        DebugPrintf("HID ERROR");
        CloseHandle(dev->handle);
        HidOpen(dev, dev->path, GUN_VID, GUN_PID);
    }
    return 0;
}

// FUNCTION: ABH 0x4610f0
int GunSend(int idx, char a, char b, char c)
{
    HIDDEV *dev;

    if (idx + 1 > g_gunCount)
        return 0;
    dev = &g_guns[idx];
    HidWrite(dev, a, b, c);
    return 0;
}

// FUNCTION: ABH 0x461180
void GunRecoil(int idx)
{
    char power;
    char len;
    HIDDEV *dev;

    if (SettingGet(SET_GUN_OUTPUT_CONTROL))
        idx = 1 - idx;
    if (idx + 1 > g_gunCount)
        return;
    if (idx < 0)
        return;
    dev = &g_guns[idx];
    power = g_recoilPower[idx];
    len = g_recoilLen[idx] / 4;
    HidWrite(dev, 4, power, len);
}

// FUNCTION: ABH 0x461250
int HidOpen(HIDDEV *dev, char *path, unsigned short vid, unsigned short pid)
{
    DWORD access;
    DWORD share;

    access = 0;
    share = 0;
    dev->pathLen = strlen(path) + 1;
    if (dev->pathLen > 1024)
        return 0;
    strcpy(dev->path, path);
    access |= GENERIC_WRITE;
    share = FILE_SHARE_READ | FILE_SHARE_WRITE;
    dev->handle = CreateFile(path, access, share, NULL, OPEN_EXISTING, 0, NULL);
    if (dev->handle == INVALID_HANDLE_VALUE)
        return 0;
    if (!HidD_GetPreparsedData(dev->handle, &dev->ppd))
        return 0;
    if (!HidD_GetAttributes(dev->handle, &dev->attr))
        return 0;
    if (!HidP_GetCaps(dev->ppd, &dev->caps))
        return 0;
    if (dev->attr.VendorID == vid && dev->attr.ProductID == pid)
        return 1;
    CloseHandle(dev->handle);
    return 0;
}

// FUNCTION: ABH 0x461450
void GunInit(void)
{
    GUID hidGuid;
    HDEVINFO devInfo;
    SP_DEVICE_INTERFACE_DATA ifData;
    PSP_DEVICE_INTERFACE_DETAIL_DATA detail;
    DWORD index;
    int done;
    DWORD required;
    DWORD detailSize;

    detail = NULL;
    required = 0;
    detailSize = 0;
    g_gunCount = 0;
    g_ioCount = 0;
    ifData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
    HidD_GetHidGuid(&hidGuid);
    devInfo = SetupDiGetClassDevs(&hidGuid, NULL, NULL,
                                  DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    done = 0;
    for (index = 0; !done; index++) {
        if (SetupDiEnumDeviceInterfaces(devInfo, NULL, &hidGuid, index, &ifData)) {
            SetupDiGetDeviceInterfaceDetail(devInfo, &ifData, NULL, 0, &required, NULL);
            detailSize = required;
            detail = malloc(detailSize);
            detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);
            SetupDiGetDeviceInterfaceDetail(devInfo, &ifData, detail, detailSize,
                                            &required, NULL);
            if (g_gunCount < 2
                && HidOpen(&g_guns[g_gunCount], detail->DevicePath, GUN_VID, GUN_PID))
                g_gunCount++;
            if (g_ioCount < 1
                && HidOpen(&g_ioBoard, detail->DevicePath, GUN_VID, IO_PID))
                g_ioCount++;
            if (g_ioCount < 1
                && HidOpen(&g_ioBoard, detail->DevicePath, IO_VID_ALT, IO_PID))
                g_ioCount++;
            free(detail);
        } else if (GetLastError() == ERROR_NO_MORE_ITEMS) {
            done = 1;
        }
    }
    SetupDiDestroyDeviceInfoList(devInfo);

    g_lamp[0] = 0;
    g_lamp[1] = 0;
    g_digits[0] = 0xAAAA;
    g_digits[1] = 0xAAAA;
    g_lampPulse[0] = 0;
    g_lampPulse[1] = 0;
    g_lampSent[0] = ~g_lamp[0];
    g_lampSent[1] = ~g_lamp[1];
    g_digitsSent[0] = ~g_digits[0];
    g_digitsSent[1] = ~g_digits[1];
    GunInitRecoil();
    g_gunJoy[0].dwSize = sizeof(JOYINFOEX);
    g_gunJoy[0].dwFlags = JOY_RETURNALL;
    g_gunJoyErr[0] = joyGetPosEx(0, &g_gunJoy[0]);
    g_gunJoy[1].dwSize = sizeof(JOYINFOEX);
    g_gunJoy[1].dwFlags = JOY_RETURNALL;
    g_gunJoyErr[1] = joyGetPosEx(1, &g_gunJoy[1]);
    g_recoilCount[0] = 0;
    g_recoilCount[1] = 0;
    g_gunThread = CreateThread(NULL, 0, GunThread, NULL, 0, &g_gunThreadId);
}

// FUNCTION: ABH 0x461860
DWORD WINAPI GunThread(LPVOID param)
{
    unsigned char a;
    unsigned char b;
    int gunA;
    int gunB;
    KEYREC *k;
    int i;
    SHORT ks;
    DWORD dt;

    InitializeCriticalSection(&g_keyLock);
    SetThreadPriority(g_gunThread, THREAD_PRIORITY_ABOVE_NORMAL);

    ks = GetKeyState(VK_SCROLL);
    if (ks & 1) {
        keybd_event(VK_SCROLL, 0x45, KEYEVENTF_EXTENDEDKEY, 0);
        keybd_event(VK_SCROLL, 0x45, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
    }
    ks = GetKeyState(VK_NUMLOCK);
    if (ks & 1) {
        keybd_event(VK_NUMLOCK, 0x45, KEYEVENTF_EXTENDEDKEY, 0);
        keybd_event(VK_NUMLOCK, 0x45, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
    }
    ks = GetKeyState(VK_CAPITAL);
    if (ks & 1) {
        keybd_event(VK_CAPITAL, 0x45, KEYEVENTF_EXTENDEDKEY, 0);
        keybd_event(VK_CAPITAL, 0x45, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
    }

    SequenceReset();
    if (!SettingGet(SET_CONTROLLER_TYPE)) {
        g_keys[0].vkey = VK_LCONTROL;
        g_keys[1].vkey = VK_LSHIFT;
        g_keys[2].vkey = VK_RCONTROL;
        g_keys[3].vkey = VK_RSHIFT;
    } else {
        g_keys[0].vkey = VK_NUMPAD0;
        g_keys[1].vkey = VK_NUMPAD3;
        g_keys[2].vkey = VK_NUMPAD4;
        g_keys[3].vkey = VK_NUMPAD5;
    }
    for (i = 0; i < 4; i++) {
        k = &g_keys[i];
        k->count = 0;
        k->state = GetAsyncKeyState(k->vkey);
        if (k->state & 0x8000)
            k->down = 1;
        else
            k->down = 0;
        k->wasDown = k->down;
    }

    while (1) {
        EnterCriticalSection(&g_keyLock);
        for (i = 0; i < 4; i++) {
            k = &g_keys[i];
            k->wasDown = k->down;
            k->state = GetAsyncKeyState(k->vkey);
            if (k->state & 0x8000)
                k->down = 1;
            else if (k->state & 1)
                k->down = 1;
            else
                k->down = 0;
            if (!k->wasDown && k->down) {
                k->downTime = timeGetTime();
            } else if (k->wasDown && !k->down) {
                dt = timeGetTime() - k->downTime;
                if (dt >= 20 && dt <= 400)
                    k->count++;
            }
        }
        LeaveCriticalSection(&g_keyLock);

        if (SettingGet(SET_GUN_OUTPUT_CONTROL)) {
            gunA = 1;
            gunB = 0;
        } else {
            gunA = 0;
            gunB = 1;
        }

        if (g_recoilCount[0] > 0 || g_recoilCount[1] > 0) {
            if (g_recoilCount[0] >= g_recoilCount[1]) {
                GunRecoil(0);
                g_recoilCount[0]--;
            } else {
                GunRecoil(1);
                g_recoilCount[1]--;
            }
        } else if (g_lampSent[0] != g_lamp[0] || g_lampPulse[0]) {
            g_lampSent[0] = g_lamp[0];
            a = g_lampSent[0] | g_lampPulse[0];
            GunSend(gunA, 2, a, 0);
            g_lampPulse[0] = 0;
        } else if (g_lampSent[1] != g_lamp[1] || g_lampPulse[1]) {
            g_lampSent[1] = g_lamp[1];
            a = g_lampSent[1] | g_lampPulse[1];
            GunSend(gunB, 2, a, 0);
            g_lampPulse[1] = 0;
        } else if (g_digitsSent[0] != g_digits[0]) {
            g_digitsSent[0] = g_digits[0];
            a = (g_digitsSent[0] & 0xFF00) >> 8;
            b = g_digitsSent[0] & 0xFF;
            GunSend(gunA, 3, a, b);
        } else if (g_digitsSent[1] != g_digits[1]) {
            g_digitsSent[1] = g_digits[1];
            a = (g_digitsSent[1] & 0xFF00) >> 8;
            b = g_digitsSent[1] & 0xFF;
            GunSend(gunB, 3, a, b);
        }
        Sleep(2);
        SequenceUpdate();
        Sleep(2);
    }
}

// FUNCTION: ABH 0x461f60
int KeyboardUpdate(int a, unsigned int *buttons)
{
    SHORT ks;
    int pressed;
    int i;
    KEYMAP *map;
    int mask;
    KEYREC *k;

    if (a)
        return 1;
    pressed = 0;
    mask = 0;
    for (i = 0; i < sizeof(g_keyMapA) / sizeof(g_keyMapA[0]); i++) {
        if (!SettingGet(SET_CONTROLLER_TYPE))
            map = &g_keyMapA[i];
        else
            map = &g_keyMapB[i];
        ks = GetAsyncKeyState(map->vkey);
        if (ks & 0x8000)
            pressed |= map->bits;
        else if (ks & 1)
            pressed |= map->bits;
        mask |= map->bits;
    }
    *buttons &= ~mask;
    *buttons |= pressed;
    EnterCriticalSection(&g_keyLock);
    for (i = 0; i < 4; i++) {
        k = &g_keys[i];
        if (k->count) {
            Unk4271E0(i, k->count);
            k->count = 0;
        }
    }
    LeaveCriticalSection(&g_keyLock);
    return 1;
}

// FUNCTION: ABH 0x462150
int KeyboardScan(void)
{
    int bits;
    int i;
    SHORT ks;

    bits = 0;
    for (i = 0; i < 24; i++) {
        ks = GetAsyncKeyState(g_scanKeys[i]);
        if (ks & 0x8000)
            bits |= 1 << i;
    }
    return bits;
}

// FUNCTION: ABH 0x462200
void ScrollLockOn(SEQ *s)
{
    keybd_event(VK_SCROLL, 0x45, KEYEVENTF_EXTENDEDKEY, 0);
    keybd_event(VK_SCROLL, 0x45, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
}

// FUNCTION: ABH 0x462280
void ScrollLockOff(SEQ *s)
{
    keybd_event(VK_SCROLL, 0x45, KEYEVENTF_EXTENDEDKEY, 0);
    keybd_event(VK_SCROLL, 0x45, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
}

// FUNCTION: ABH 0x462300
void SequenceReset(void)
{
    SEQ *s;

    s = &g_seq;
    s->state = 0;
    s->time = 0;
    s->setting = 225;
}

// FUNCTION: ABH 0x462360
void SequenceUpdate(void)
{
    SEQ *s;
    DWORD dt;
    int buttons;

    s = &g_seq;
    buttons = Unk493C30();
    switch (s->state) {
    case 0:
        if (SettingGet(s->setting)) {
            ScrollLockOn(s);
            s->state = 1;
            s->counter = 0;
            SettingAdd(s->setting, -1);
        }
        break;
    case 1:
        if (buttons & 0x10000000) {
            s->time = timeGetTime();
            s->state = 2;
            s->counter = 0;
        }
        break;
    case 2:
        dt = timeGetTime() - s->time;
        if (dt >= 100) {
            ScrollLockOff(s);
            s->state = 3;
            s->counter = 0;
        }
        break;
    case 3:
        if (!(buttons & 0x10000000)) {
            s->time = timeGetTime();
            s->state = 4;
            s->counter = 0;
        }
        break;
    case 4:
        dt = timeGetTime() - s->time;
        if (dt >= 100) {
            s->state = 0;
            s->counter = 0;
            s->time = 0;
        }
        break;
    }
    if (s->state) {
        s->counter++;
        if (s->counter > 4000) {
            ScrollLockOff(s);
            s->state = 0;
            s->counter = 0;
            s->time = 0;
        }
    }
}
