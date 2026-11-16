/*
 * zio.c - per-frame player input, the GLUT keyboard/mouse callbacks
 * (debug keys), the debug free camera driven by the third input slot,
 * lamps and score digits, and the "zio" input recordings
 * (C:\PC\ALIENS\DATA\levelN.zio, 0x800 frames of both players' input).
 *
 * Original object: functions 0x493C30..0x495E3F, .bss 0x6071020..0x6089080.
 * The next object (memory pools) starts at 0x495E40.
 */
#define WIN32_LEAN_AND_MEAN
#include "abh.h"
#include <string.h>
#include <GL/glut.h>

#define ZIO_FRAMES  0x800

/* One player's input in a recording frame. Only bits 0x70 are kept. */
typedef struct ZIO_INPUT {
    float aimX, aimY;
    unsigned int held;
    unsigned int released;
    unsigned int pressed;
} ZIO_INPUT;

typedef struct ZIO_FRAME {
    ZIO_INPUT p[2];
} ZIO_FRAME;

// GLOBAL: ABH 0x6071020
ZIO_FRAME g_zioFrames[ZIO_FRAMES];

/* Lamp bits sent to the I/O card each frame (0x30 by default). */
// GLOBAL: ABH 0x6089038
int g_lamps;

// GLOBAL: ABH 0x6089040
MOUSE g_mouse;

/* Debug keys, turned into switch bits of player 1 by InputUpdate. */
// GLOBAL: ABH 0x6089070
int g_keyBackspace;

// GLOBAL: ABH 0x6089074
int g_keyEquals;

// GLOBAL: ABH 0x6089078
int g_keyMinus;

// GLOBAL: ABH 0x608907c
int g_keyBackslash;

// FUNCTION: ABH 0x493c30
unsigned int InputSwitches(void)
{
    unsigned int bits;

    bits = g_input[0].held[0];
    return bits;
}

// FUNCTION: ABH 0x493c70
void ZioPowerup(void)
{
    int i;
    INPUT_STATE *in;

    g_keyBackspace = 0;
    g_keyEquals = 0;
    g_keyMinus = 0;
    g_keyBackslash = 0;
    g_lamps = 0x30;
    for (i = 0; i < 4; i++) {
        in = &g_input[i];
        in->joyEnabled = 1;
        in->useJoy = SettingGet(27);
    }
    g_input[0].joyCal[0].lo = -127.0f;
    g_input[0].joyCal[0].hi = 127.0f;
    g_input[0].joyCal[0].range = g_input[0].joyCal[0].hi - g_input[0].joyCal[0].lo;
    g_input[0].joyCal[0].dir = 1.0f;
    g_input[0].joyCal[1].lo = -127.0f;
    g_input[0].joyCal[1].hi = 127.0f;
    g_input[0].joyCal[1].range = g_input[0].joyCal[1].hi - g_input[0].joyCal[1].lo;
    g_input[0].joyCal[1].dir = 1.0f;
    g_input[1].joyCal[0].lo = -127.0f;
    g_input[1].joyCal[0].hi = 127.0f;
    g_input[1].joyCal[0].range = g_input[1].joyCal[0].hi - g_input[1].joyCal[0].lo;
    g_input[1].joyCal[0].dir = 1.0f;
    g_input[1].joyCal[1].lo = -127.0f;
    g_input[1].joyCal[1].hi = 127.0f;
    g_input[1].joyCal[1].range = g_input[1].joyCal[1].hi - g_input[1].joyCal[1].lo;
    g_input[1].joyCal[1].dir = 1.0f;
    g_input[0].cal[0].lo = SettingGet(229);
    g_input[0].cal[0].hi = SettingGet(230);
    g_input[0].cal[1].lo = SettingGet(231);
    g_input[0].cal[1].hi = SettingGet(232);
    GunAxesNormalize(g_input[0].cal);
    g_input[1].cal[0].lo = SettingGet(233);
    g_input[1].cal[0].hi = SettingGet(234);
    g_input[1].cal[1].lo = SettingGet(235);
    g_input[1].cal[1].hi = SettingGet(236);
    GunAxesNormalize(g_input[1].cal);
    ZioLoad(1);
}

// FUNCTION: ABH 0x493f40
void __cdecl MouseButton(int button, int state, int x, int y)
{
    int mods;

    mods = glutGetModifiers();
    if (mods & GLUT_ACTIVE_ALT)
        g_mouse.alt = 1;
    else
        g_mouse.alt = 0;
    g_mouse.moved = 1;
    g_mouse.rawX = ModResMouseX(x);   /* mod: window to 800x600 */
    g_mouse.rawY = ModResMouseY(y);
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN)
            g_mouse.left = 1;
        else
            g_mouse.left = 0;
    }
    if (button == GLUT_MIDDLE_BUTTON) {
        if (state == GLUT_DOWN)
            g_mouse.middle = 1;
        else
            g_mouse.middle = 0;
    }
    if (button == GLUT_RIGHT_BUTTON) {
        if (state == GLUT_DOWN)
            g_mouse.right = 1;
        else
            g_mouse.right = 0;
    }
}

// FUNCTION: ABH 0x494050
void __cdecl MouseMotion(int x, int y)
{
    int mods;

    mods = glutGetModifiers();
    g_mouse.moved = 1;
    g_mouse.rawX = ModResMouseX(x);   /* mod */
    g_mouse.rawY = ModResMouseY(y);
}

/* Debug keyboard: spawn test objects, camera seeks, reloads. */
// FUNCTION: ABH 0x4940b0
void __cdecl KeyDown(unsigned char key, int x, int y)
{
    int mods;

    mods = glutGetModifiers();
    if (mods & GLUT_ACTIVE_ALT)
        g_mouse.alt = 1;
    else
        g_mouse.alt = 0;
    if (key == 27)
        GsShutdown();
    if (key == ' ')
        g_unk716357C = 1;
    if (key == 'A') {
        SpawnPlace(0x200A9);
        SpawnPlace(0x200AA);
    }
    if (key == 'a')
        ActorsReset();
    if (key == 'b')
        SpawnPlace(0x20038);
    if (key == 'B')
        SpawnPlace(0x1000F);
    if (key == 'c')
        BossCamStart(0x44B);
    if (key == 'C')
        SpawnPlace(0x40004);
    if (key == 'D')
        SpawnPlace(0x1000C);
    if (key == 'd')
        SpawnDuplicate();
    if (key == 'E')
        SpawnPlace(0x10011);
    if (key == 'F')
        SpawnPlace(0x20141);
    if (key == 'G')
        SpawnPlace(0x40001);
    if (key == 'g')
        SpawnPlace(0x20137);
    if (key == 'H')
        SpawnPlace(0x10001);
    if (key == 'j')
        SpawnPlace(0x10007);
    if (key == 'K')
        SpawnPlace(0x1000E);
    if (key == 'L')
        SpawnPlace(0x10003);
    if (key == 'l')
        LightEditNew();
    if (key == 'q')
        SpawnPlace(0x20125);
    if (key == 'R')
        SpawnPlace(0x40000);
    if (key == 'r')
        GunAddAmmo(&g_players[0]);
    if (key == 'S')
        SpawnPlace(0x1000D);
    if (key == 's')
        SpawnSave(NULL);
    if (key == 't')
        TexReload("uv.tga", 0x4F);
    if (key == 'T')
        SpawnPlace(0x40003);
    if (key == 'v')
        SpawnPlace(0x20009);
    if (key == 'V')
        SpawnPlace(0x10012);
    if (key == 'w')
        SpawnPlace(0x10000);
    if (key == 'W')
        SpawnPlace(0x10010);
    if (key == 'x')
        CamSeek(1300.0f);
    if (key == 'z')
        ActorClearRot();
    if (key == '\t')
        PugStop();
    if (key == '\b')
        g_keyBackspace = 1;
    if (key == '\\')
        g_keyBackslash = 1;
    if (key == '=')
        g_keyEquals = 1;
    if (key == '-')
        g_keyMinus = 1;
    if (key == '-')
        g_keyMinus = 1;
    if (key == '.')
        CamSeek(g_seekFrame);
}

/* F1..F12 toggle debug flags 0..11 (ctrl 22..33, alt 10..21). */
// FUNCTION: ABH 0x494590
void __cdecl SpecialKeyDown(int key, int x, int y)
{
    int mods;

    mods = glutGetModifiers();
    switch (key) {
    case GLUT_KEY_F1:
    case GLUT_KEY_F2:
    case GLUT_KEY_F3:
    case GLUT_KEY_F4:
    case GLUT_KEY_F5:
    case GLUT_KEY_F6:
    case GLUT_KEY_F7:
    case GLUT_KEY_F8:
    case GLUT_KEY_F9:
    case GLUT_KEY_F10:
    case GLUT_KEY_F11:
    case GLUT_KEY_F12:
        if (mods & GLUT_ACTIVE_ALT)
            DebugFlagToggle(key + 11);
        else if (mods & GLUT_ACTIVE_CTRL)
            DebugFlagToggle(key + 23);
        else
            DebugFlagToggle(key - 1);
        break;
    case GLUT_KEY_PAGE_UP:
        g_unk7163450++;
        break;
    case GLUT_KEY_PAGE_DOWN:
        g_unk7163450--;
        break;
    }
}

/* Latches the position reported by the callbacks once a frame. */
// FUNCTION: ABH 0x494710
void MouseUpdate(void)
{
    if (g_mouse.moved) {
        g_mouse.moved = 0;
        g_mouse.prevX = g_mouse.x;
        g_mouse.x = g_mouse.rawX;
        g_mouse.prevY = g_mouse.y;
        g_mouse.y = g_mouse.rawY;
    } else {
        g_mouse.prevX = g_mouse.x;
        g_mouse.prevY = g_mouse.y;
    }
}

// FUNCTION: ABH 0x4947b0
int MouseGet(int *x, int *y, int *mods)
{
    *x = g_mouse.x;
    *y = g_mouse.y;
    *mods = 0;
    if (g_mouse.alt)
        *mods |= 1;
    return 0;
}

/* 1 when a mask bit went down this frame and also within the 23 before. */
// FUNCTION: ABH 0x494830
int InputDoubleTap(INPUT_STATE *in, unsigned int mask)
{
    int i;

    if (!(in->pressed[0] & mask))
        return 0;
    for (i = 1; i < 24; i++) {
        if (in->pressed[i] & mask)
            return 1;
    }
    return 0;
}

/* Reads one player's gun (or joystick) and switches, updates the edge
   histories and hold counters, and maps the gun position to -1..1. */
// FUNCTION: ABH 0x4948c0
int InputUpdate(INPUT_STATE *in, int player)
{
    unsigned int *src;
    unsigned int *dst;
    int joy;
    int i;
    GUNAXIS *cal;
    float t;
    float raw;
    int j;
    int gun;
    unsigned int bit;

    joy = 0;
    in->buttons = 0;
    gun = player;
    if (SettingGet(33))
        gun = 1 - gun;
    if (!SettingGet(27) && player < 2) {
        GunUpdate(gun, in);
    } else if (JoyUpdate(gun, in)) {
        joy = 1;
    }
    if (!KeyboardUpdate(player, &in->buttons))
        DebugPrintf("No I/O card found");
    if (player == 0) {
        if (g_keyBackspace) {
            g_input[0].buttons |= 0x100000;
            g_keyBackspace = 0;
        }
        if (g_keyBackslash) {
            g_input[0].buttons |= 0x200000;
            g_keyBackslash = 0;
        }
        if (g_keyEquals) {
            g_input[0].buttons |= 0x400000;
            g_keyEquals = 0;
        }
        if (g_keyMinus) {
            g_input[0].buttons |= 0x800000;
            g_keyMinus = 0;
        }
    }
    src = &in->held[22];
    dst = src + 1;
    for (i = 0; i < 23; i++) {
        *dst = *src;
        dst--;
        src--;
    }
    src = &in->pressed[22];
    dst = src + 1;
    for (i = 0; i < 23; i++) {
        *dst = *src;
        dst--;
        src--;
    }
    src = &in->released[22];
    dst = src + 1;
    for (i = 0; i < 23; i++) {
        *dst = *src;
        dst--;
        src--;
    }
    src = (unsigned int *)&in->aimHistX[22];
    dst = src + 1;
    for (i = 0; i < 23; i++) {
        *dst = *src;
        dst--;
        src--;
    }
    src = (unsigned int *)&in->aimHistY[22];
    dst = src + 1;
    for (i = 0; i < 23; i++) {
        *dst = *src;
        dst--;
        src--;
    }
    in->held[0] = in->buttons;
    in->pressed[0] = (in->held[0] ^ in->held[1]) & in->held[0];
    in->released[0] = (in->held[0] ^ in->held[1]) & in->held[1];
    for (i = 0; i < 24; i++) {
        bit = 1 << i;
        if (in->held[0] & bit) {
            in->holdFrames[i]++;
            in->idleFrames[i] = 0;
        } else {
            in->idleFrames[i]++;
            in->holdFrames[i] = 0;
        }
    }
    if (player >= 2)
        return 0;
    if (!joy)
        cal = in->cal;
    else
        cal = in->joyCal;
    raw = in->joyRawX;
    t = (raw - cal[0].lo) / cal[0].range;
    t = t * 2.0f - 1.0f;
    t = t * cal[0].dir;
    in->aimHistX[0] = t;
    raw = in->joyRawY;
    t = (raw - cal[1].lo) / cal[1].range;
    t = t * 2.0f - 1.0f;
    t = t * cal[1].dir;
    in->aimHistY[0] = t;
    in->aimX = 0.0f;
    in->aimY = 0.0f;
    for (j = 0; j < 4; j++) {
        in->aimX += (4 - j) * in->aimHistX[j];
        in->aimY += (4 - j) * in->aimHistY[j];
    }
    in->aimX /= 10.0f;
    in->aimY /= 10.0f;
    return 0;
}

/* Keeps the free camera keys from reaching the game. */
// FUNCTION: ABH 0x494f00
void FreeCamClearKeys(INPUT_STATE *in)
{
    unsigned int *bits;

    bits = &in->held[0];
    *bits &= ~0x8;
    *bits &= ~0x4;
    *bits &= ~0x1;
    *bits &= ~0x2;
    *bits &= ~0x20;
    *bits &= ~0x40;
    *bits &= ~0x10;
    *bits &= ~0x80;
    *bits &= ~0x100;
}

/* Free camera from the third input slot: buttons rotate and zoom (0x100
   slows down), the joystick axes move. */
// FUNCTION: ABH 0x494fd0
void FreeCamInput(INPUT_STATE *in)
{
    unsigned int bits;
    float rot;
    float move;

    rot = 0.034906585f;
    move = 0.25f;
    bits = in->held[0];
    if (bits & 0x100) {
        rot *= 0.1f;
        move *= 0.1f;
    }
    if (bits & 0x400)
        FreeCamResetDir();
    if (bits & 0x80)
        FreeCamRotate(-rot, 0.0f, 0.0f);
    if (bits & 0x20)
        FreeCamRotate(rot, 0.0f, 0.0f);
    if (bits & 0x10)
        FreeCamZoom(0.99f);
    if (bits & 0x40)
        FreeCamZoom(1.01f);
    if (FAbs(in->joyX) > FAbs(in->joyY)) {
        if (FAbs(in->joyX) > 0.05f)
            FreeCamRotate(0.0f, -rot * in->joyX, 0.0f);
    } else {
        if (FAbs(in->joyY) > 0.05f)
            FreeCamMove(0.0f, 0.0f, -move * in->joyY);
    }
    if (FAbs(in->joyZ) > FAbs(in->joyR)) {
        if (FAbs(in->joyZ) > 0.05f)
            FreeCamMove(move * in->joyZ, 0.0f, 0.0f);
    } else {
        if (FAbs(in->joyR) > 0.5f)
            FreeCamMove(0.0f, move * in->joyR, 0.0f);
    }
}

/* Unused: accumulates the raw axes into g_unk7163420. */
// FUNCTION: ABH 0x495260
void Unk495260(INPUT_STATE *in, int i)
{
    float f;

    f = in->joyRawX;
    f = f / 12700.0f;
    g_unk7163420[i] += f;
    f = in->joyRawY;
    f = f / 12700.0f;
    g_unk7163420[i + 1] += f;
    f = in->unk1E4 - in->unk1E8;
    f = f / 25500.0f;
    g_unk7163420[i + 2] += f;
}

/* Unused: accumulates the raw axes into g_unk71633F0[1..]. */
// FUNCTION: ABH 0x495350
void Unk495350(INPUT_STATE *in, int i)
{
    float f;
    int n;

    f = in->joyRawX;
    f = f / 51.2f;
    n = f;
    f = in->joyRawY;
    f = f / 51.2f;
    n = f;
    g_unk71633F0[i + 1] += (int)f;
    f = in->unk1E4 - in->unk1E8;
    f = f / 102.4f;
    n = f;
    g_unk71633F0[i + 2] += (int)f;
}

/* Once a frame: all players, the mouse, the shared switches, and the
   debug free camera (toggled by switch 0x2000 of the third slot). */
// FUNCTION: ABH 0x495450
void ZioUpdate(void)
{
    int i;
    INPUT_STATE *in;

    for (i = 0; i < g_numPlayers; i++) {
        in = &g_input[i];
        InputUpdate(in, i);
    }
    MouseUpdate();
    CabButtons();
    if (g_numPlayers != 4)
        InputUpdate(&g_input[2], 2);
    if (g_input[2].pressed[0] & 0x2000) {
        if (g_freeCam) {
            g_freeCam = 0;
        } else {
            g_freeCam = 1;
            FreeCamGrab();
        }
    }
    if (g_input[2].pressed[0] & 0x1000)
        ActorPickToggle();
    if (g_input[2].held[0] & 0x200)
        g_unk71633EC = 1;
    else
        g_unk71633EC = 0;
    if (g_freeCam) {
        FreeCamInput(&g_input[2]);
        FreeCamClearKeys(&g_input[2]);
    }
    if (g_debugFlags & 0x80000)
        ActorMouse(&g_mouse);
    if (g_debugFlags & 0x2000)
        LightEditMouse(&g_mouse);
}

// FUNCTION: ABH 0x4955f0
void LampOn(int bits)
{
    g_lamps |= bits;
}

// FUNCTION: ABH 0x495630
void LampOff(int bits)
{
    g_lamps &= ~bits;
}

/* Sends the lamps and shows each player's ammo or continue countdown. */
// FUNCTION: ABH 0x495680
void LampsUpdate(void)
{
    PLAYER *p;
    GUN *gun;
    int i;

    if (g_gameFlags == 0x800)
        return;
    SetLamps(g_lamps);
    for (i = 0; i < 2; i++) {
        p = &g_players[i];
        gun = &p->guns[0];
        switch (p->state) {
        case PLAYER_PLAYING:
            if (gun->type == 1)
                SetDigits(i, gun->ammo);
            else if (g_blinkFlags & 0x10)
                SetDigits(i, 0);
            else
                SetDigits(i, -1);
            break;
        case PLAYER_CONTINUE:
            SetDigits(i, p->timer / 60 + 1);
            break;
        default:
            SetDigits(i, -1);
            break;
        }
    }
    g_lamps = 0x30;
}

// FUNCTION: ABH 0x4957e0
void Unk4957E0(void)
{
}

/* Orders each axis' edges and records the direction and span. */
// FUNCTION: ABH 0x495810
void GunAxesNormalize(GUNAXIS *ax)
{
    float t;

    if (ax[0].lo > ax[0].hi) {
        t = ax[0].lo;
        ax[0].lo = ax[0].hi;
        ax[0].hi = t;
        ax[0].dir = -1.0f;
    } else {
        ax[0].dir = 1.0f;
    }
    ax[0].range = ax[0].hi - ax[0].lo;
    if (ax[1].lo > ax[1].hi) {
        t = ax[1].lo;
        ax[1].lo = ax[1].hi;
        ax[1].hi = t;
        ax[1].dir = -1.0f;
    } else {
        ax[1].dir = 1.0f;
    }
    ax[1].range = ax[1].hi - ax[1].lo;
}

// FUNCTION: ABH 0x495920
void ZioRecord(INPUT_STATE *a, INPUT_STATE *b)
{
    ZIO_FRAME *f;

    if (g_zioFrame >= ZIO_FRAMES)
        return;
    f = &g_zioFrames[g_zioFrame];
    f->p[0].aimX = a->aimX;
    f->p[0].aimY = a->aimY;
    f->p[0].pressed = a->pressed[0] & 0x70;
    f->p[0].released = a->released[0] & 0x70;
    f->p[0].held = a->held[0] & 0x70;
    f->p[1].aimX = b->aimX;
    f->p[1].aimY = b->aimY;
    f->p[1].pressed = b->pressed[0] & 0x70;
    f->p[1].released = b->released[0] & 0x70;
    f->p[1].held = b->held[0] & 0x70;
}

// FUNCTION: ABH 0x495a40
void ZioPlay(INPUT_STATE *a, INPUT_STATE *b)
{
    ZIO_FRAME *f;

    if (g_zioFrame >= ZIO_FRAMES)
        return;
    f = &g_zioFrames[g_zioFrame];
    a->aimX = f->p[0].aimX;
    a->aimY = f->p[0].aimY;
    a->pressed[0] &= ~0x70;
    a->released[0] &= ~0x70;
    a->held[0] &= ~0x70;
    a->pressed[0] |= f->p[0].pressed;
    a->released[0] |= f->p[0].released;
    a->held[0] |= f->p[0].held;
    b->aimX = f->p[1].aimX;
    b->aimY = f->p[1].aimY;
    b->pressed[0] &= ~0x70;
    b->released[0] &= ~0x70;
    b->held[0] &= ~0x70;
    b->pressed[0] |= f->p[1].pressed;
    b->released[0] |= f->p[1].released;
    b->held[0] |= f->p[1].held;
}

// FUNCTION: ABH 0x495c00
void ZioLoad(int level)
{
    FILE *fp;

    g_zioFrame = 0;
    switch (level) {
    case 1:
        fp = fopen("C:\\PC\\ALIENS\\DATA\\level1.zio", "rb");
        break;
    case 2:
        fp = fopen("C:\\PC\\ALIENS\\DATA\\level2.zio", "rb");
        break;
    case 4:
        fp = fopen("C:\\PC\\ALIENS\\DATA\\level3.zio", "rb");
        break;
    default:
        fp = fopen("C:\\PC\\ALIENS\\DATA\\level4.zio", "rb");
        break;
    }
    if (fp) {
        fread(g_zioFrames, ZIO_FRAMES, sizeof(ZIO_FRAME), fp);
        fclose(fp);
    } else {
        memset(g_zioFrames, 0, sizeof(g_zioFrames));
    }
}

// FUNCTION: ABH 0x495d30
void ZioSave(void)
{
    FILE *fp;

    switch (g_gameMode) {
    case 1:
        fp = fopen("C:\\PC\\ALIENS\\DATA\\level1.zio", "wb");
        break;
    case 2:
        fp = fopen("C:\\PC\\ALIENS\\DATA\\level2.zio", "wb");
        break;
    case 4:
        fp = fopen("C:\\PC\\ALIENS\\DATA\\level3.zio", "wb");
        break;
    default:
        fp = fopen("C:\\PC\\ALIENS\\DATA\\level4.zio", "wb");
        break;
    }
    if (fp) {
        fwrite(g_zioFrames, ZIO_FRAMES, sizeof(ZIO_FRAME), fp);
        fclose(fp);
    } else {
        DebugPrintf("ERROR SAVING IO FILE");
    }
}
