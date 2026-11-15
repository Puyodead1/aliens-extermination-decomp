/*
 * player.c - player records: joining, continues, per-game and session
 * statistics, name entry defaults.
 *
 * Original object boundaries: functions 0x464230..0x464E3D. Its data
 * (g_players, g_numPlayers, ...) lives in the big game block around
 * 0x7163000 and is defined in game.c for now.
 */
#include "abh.h"
#include <string.h>

/* Restarts the continue countdown (599 frames) of every player waiting
 * to continue; returns how many there are. */
// FUNCTION: ABH 0x464230
int PlayersStartContinue(void)
{
    int i;
    PLAYER *p;
    int count;

    count = 0;
    for (i = 0; i < g_numPlayers; i++) {
        p = &g_players[i];
        switch (p->state) {
        case PLAYER_CONTINUE:
            p->timer = 599;
            count++;
            break;
        }
    }
    return count;
}

/* Rounds the timer down to whole seconds. */
// FUNCTION: ABH 0x4642d0
void PlayerRoundTimer(PLAYER *p)
{
    p->timer /= 60;
    p->timer *= 60;
}

// FUNCTION: ABH 0x464330
void PlayerResetStats(PLAYER *p)
{
    int i;

    p->unk050 = 0;
    for (i = 0; i < 20; i++)
        p->tally[i] = 0;
    memset(p->statsTotal, 0, sizeof(p->statsTotal));
    GunRifleCounted(p);
    p->guns[0].ammo = 99.0f;
    GunFlamerReset(p);
    if (g_gameMode != 16)
        p->guns[1].ammo = 100.0f;
    else
        p->guns[1].ammo = 0;
    GrenadeGive(p);
}

// FUNCTION: ABH 0x464420
void PlayerResetSession(PLAYER *p)
{
    p->score = 0;
    p->kills = 0;
    p->missionTime = 0;
    p->damage = 0;
    p->levels = 0;
    PlayerResetStats(p);
    memset(p->statsSession, 0, sizeof(p->statsSession));
    p->credits = 0;
}

// FUNCTION: ABH 0x4644e0
void StatsAdd(int *src, int *dst)
{
    int n;
    int i;
    int *s;
    int *d;

    n = 18;
    s = src;
    d = dst;
    for (i = 0; i < n; i++) {
        *d += *s;
        s++;
        d++;
    }
}

/* Continue: carries this game's statistics into the totals. */
// FUNCTION: ABH 0x464580
void PlayerAddStats(PLAYER *p)
{
    p->credits++;
    StatsAdd(p->stats, p->statsTotal);
    StatsAdd(p->stats, p->statsSession);
}

// FUNCTION: ABH 0x464610
void PlayerJoin(PLAYER *p)
{
    int i;

    switch (p->state) {
    case PLAYER_IDLE:
    case PLAYER_GAMEOVER:
        PlayerResetSession(p);
        break;
    case PLAYER_CONTINUE:
        PlayerAddStats(p);
        break;
    case PLAYER_JOINED:
    case PLAYER_PLAYING:
        DebugPrintf("Player error");
        break;
    }
    p->state = PLAYER_JOINED;
    p->unk0B8 = 0;
    g_playerMask &= ~(1 << p->id);
    GunRifleCounted(p);
    p->guns[0].ammo = 99.0f;
    GunFlamerReset(p);
    p->guns[1].ammo = 100.0f;
    GrenadeGive(p);
    p->unk020 = 24.960001f;
    p->unk024 = 574.98f;
    p->unk044 = 1.0f;
    p->unk048 = 0;
    p->unk1A4 = 9;
    p->unk1AC = 2.3f;
    p->unk1B0 = 2.0f;
    p->unk1A8 = 0;
    p->color3 = p->color | 0xFF000000;
    p->color2 = p->color | 0xE0333333;
    if (p->id == 1)
        p->color2 = 0xE0FF6644;
    p->unk0C0 = 0;
    p->unk0C4 = 0;
    memset(p->stats, 0, sizeof(p->stats));
    p->unk1B4 = p->stats[0];
    p->unk0A4 = 0;
    p->popupNext = 0;
    for (i = 0; i < 4; i++)
        p->popups[i].active = 0;
}

// FUNCTION: ABH 0x4648b0
void PlayerSetGameOver(PLAYER *p)
{
    p->state = PLAYER_GAMEOVER;
    p->guns[0].unk04 = 0;
}

// FUNCTION: ABH 0x464900
void PlayerSetIdle(PLAYER *p)
{
    p->state = PLAYER_IDLE;
    p->guns[0].unk04 = 0;
}

// FUNCTION: ABH 0x464950
void PlayerResetName(PLAYER *p)
{
    p->name[0] = 'A';
    p->name[1] = 'A';
    p->name[2] = 'A';
    p->name[3] = 0;
    p->nameDone = 0;
    p->cursor.x = 400.0f;
    p->cursor.y = 300.0f;
    p->cursor.z = 0;
}

// FUNCTION: ABH 0x4649e0
void PlayersStart(void)
{
    int i;
    PLAYER *p;

    for (i = 0; i < g_numPlayers; i++) {
        p = &g_players[i];
        PlayerResetName(p);
        if (g_playerPresent[p->id])
            PlayerJoin(p);
        else
            PlayerSetIdle(p);
    }
}

// FUNCTION: ABH 0x464a90
void PlayersInit(void)
{
    int i;
    PLAYER *p;

    g_numPlayers = 2;
    for (i = 0; i < g_numPlayers; i++) {
        p = &g_players[i];
        p->id = i;
        p->x = p->id * 400.0f + 200.0f;
        p->y = 510.0f;
        p->state = PLAYER_IDLE;
        if (p->id == 0) {
            p->unk018 = 25.0f;
            p->unk01C = 1.0f;
            p->color = 0xAA00;
            p->guns[0].unk24 = 5;
            p->guns[1].unk24 = 0;
            p->unk030 = 211.99998f;
            p->unk034 = 12.999599f;
        } else {
            p->unk018 = 775.0f;
            p->unk01C = -1.0f;
            p->color = 0xAA0000;
            p->guns[0].unk24 = 10;
            p->guns[1].unk24 = 0;
            p->unk030 = 774.0f;
            p->unk034 = 12.999599f;
        }
    }
}

// FUNCTION: ABH 0x464c20
void PlayerRejoin(PLAYER *p)
{
    PlayerJoin(p);
}

// FUNCTION: ABH 0x464c70
int PlayerCanAct(int id)
{
    PLAYER *p;

    p = &g_players[id];
    if (g_gameFlags & 0x10C00)
        return 0;
    if (PlayerMaskIsSet(id))
        return 0;
    if (!p->unk0B8) {
        if (p->state == PLAYER_PLAYING)
            return 0;
        if (p->state == PLAYER_JOINED)
            return 0;
    }
    return 1;
}

// FUNCTION: ABH 0x464d30
int PlayerMaskIsSet(int id)
{
    if (g_playerMask & (1 << id))
        return 1;
    return 0;
}

// FUNCTION: ABH 0x464d90
int PlayersMaskCount(void)
{
    int i;
    int count;

    count = 0;
    for (i = 0; i < g_numPlayers; i++)
        count += PlayerMaskIsSet(i);
    return count;
}

// FUNCTION: ABH 0x464e10
void PlayerSetPlaying(PLAYER *p)
{
    p->state = PLAYER_PLAYING;
}
