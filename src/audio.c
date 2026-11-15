/*
 * audio.c - OpenAL sound: device and context setup, the wave table and its
 * loader, the 24 sources ("channels"), 3D playback, volume, fades and the
 * per-frame listener update.
 *
 * Channels 0..16 are fixed (callers pick them); 17..23 are handed out in
 * turn by SoundNextChannel for one-shot sounds. Channel 15 plays the music,
 * a queue of buffers that AudioUpdate trims at the end of each loop.
 * Channels 0..15 start out relative to the listener.
 *
 * Original object: functions 0x45D3C0..0x45F48F, .data 0x9E3060 (the wave
 * table), .bss 0x6910680 (AUDIO).
 */
#include "abh.h"
#include <stdio.h>
#include <stdlib.h>
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/alut.h>

#define NUM_BUFFERS     230
#define NUM_SOURCES     24
#define FIRST_FREE      17      /* first channel SoundNextChannel hands out */
#define MUSIC_CHANNEL   15

/* AUDIO.flags */
#define FADE_OUT        1
#define FADE_IN         2

#define FADE_STEP       0.005f

/* One wave, 0x58 bytes. The loader fills in everything after the gain. */
typedef struct SOUNDDEF {
    char name[0x40];
    float gain;                     /* 0x40 */
    ALsizei size;                   /* 0x44 */
    ALsizei freq;                   /* 0x48 */
    ALenum format;                  /* 0x4C */
    ALvoid *data;                   /* 0x50 */
    ALboolean loop;                 /* 0x54 */
} SOUNDDEF;

typedef struct AUDIO {
    ALCdevice *device;              /* 0x000 */
    ALCcontext *context;            /* 0x004 */
    ALfloat pos[3];                 /* 0x008: listener */
    ALfloat vel[3];                 /* 0x014 */
    ALfloat ori[6];                 /* 0x020: at, up */
    ALuint buffers[NUM_BUFFERS];    /* 0x038: one per wave */
    ALuint sources[NUM_SOURCES];    /* 0x3D0 */
    int flags[NUM_SOURCES];         /* 0x430: FADE_ */
    float gains[NUM_SOURCES];       /* 0x490: fade-in target */
    int next;                       /* 0x4F0: next free channel */
    int loaded;                     /* 0x4F4: waves loaded so far */
    int count;                      /* 0x4F8: waves to load */
} AUDIO;

// GLOBAL: ABH 0x9e3060
SOUNDDEF g_sounds[NUM_BUFFERS] = {
    { "ghoul3.wav", 1.0f },
    { "stereoTest.wav", 1.0f },
    { "100Hz.wav", 1.0f },
    { "1000Hz.wav", 1.0f },
    { "10000Hz.wav", 1.0f },
    { "PulseRifle_Loop_A.wav", 0.8f },
    { "PulseRifle_End_A.wav", 0.8f },
    { "motion_detector_loop1.wav", 0.5f },
    { "MD_Scan_pulse4-short.wav", 0.5f },
    { "grunt001.wav", 1.0f },
    { "grunt002.wav", 1.0f },
    { "cock_rifle_2.wav", 1.0f },
    { "9MX00098.wav", 1.0f },
    { "SPACFX 2.2-L.wav", 1.0f },
    { "power_up_40-A-SFX02.wav", 1.0f },
    { "grenade_launch_07.wav", 1.0f },
    { "missile_launch_02.wav", 1.0f },
    { "flame_loop.wav", 1.0f },
    { "flame-start.wav", 1.0f },
    { "ak470.wav", 0.8f },
    { "incoming_message_03a.wav", 1.0f },
    { "nocoin.wav", 1.0f },
    { "Hit_10439_SFX.wav", 1.0f },
    { "incoming_message_01.wav", 1.0f },
    { "10974_SFX_loop.wav", 1.0f },
    { "boss_scanner_01.wav", 1.0f },
    { "boss_scanner_02.wav", 1.0f },
    { "mgexplosion2.wav", 1.0f },
    { "mgexplosion3.wav", 1.0f },
    { "mgexplosion4.wav", 1.0f },
    { "mgexplosion5.wav", 1.0f },
    { "mgexplosion6.wav", 1.0f },
    { "ChandelierCrash_03.wav", 1.0f },
    { "ChandelierCrash_08.wav", 1.0f },
    { "glass_break_01.wav", 1.0f },
    { "Glass_Bottle_Shatter_08.wav", 1.0f },
    { "Metal_Impact_3.wav", 1.0f },
    { "Metal_Impact_4.wav", 1.0f },
    { "Metal_Impact_5.wav", 1.0f },
    { "Metal_Impact_6.wav", 1.0f },
    { "Comp_Mon_Explode_1.wav", 1.0f },
    { "Comp_Mon_Explode_2.wav", 1.0f },
    { "Comp_Mon_Explode_3.wav", 1.0f },
    { "Comp_Mon_Explode_4.wav", 1.0f },
    { "metal_rico1.wav", 1.0f },
    { "metal_rico2.wav", 1.0f },
    { "metal_rico3.wav", 1.0f },
    { "metal_rico4.wav", 1.0f },
    { "Metal_Impact_1.wav", 1.0f },
    { "Metal_Impact_14.wav", 1.0f },
    { "shoot_meat_04.wav", 1.0f },
    { "frogsplat3.wav", 1.0f },
    { "frogsplat4.wav", 1.0f },
    { "BulletHitImpactWall01.wav", 1.0f },
    { "BulletHitImpactWall02.wav", 1.0f },
    { "BulletHitImpactWall03.wav", 1.0f },
    { "BulletHitImpactWall04.wav", 1.0f },
    { "station_door_open_1.wav", 1.0f },
    { "station_door_open_2.wav", 1.0f },
    { "station_door_open_3.wav", 1.0f },
    { "station_door_open_4.wav", 1.0f },
    { "sci-fi_door_01.wav", 1.0f },
    { "sweep10.wav", 1.0f },
    { "GustyStormWinds_high_01ster.wav", 1.0f },
    { "Alien_Select.wav", 1.0f },
    { "Alien_Boss1_Loop032906.wav", 0.8f },
    { "WaterDripMineTunnel_01ster.wav", 1.0f },
    { "EmptyROOM_Hallway_01ster.wav", 1.0f },
    { "HowlingSpaceWind_01ster.wav", 1.0f },
    { "AlienTunnel0331Loop0613.wav", 1.0f },
    { "EeerieBreathBys_01.wav", 1.0f },
    { "EeerieBreathBys_02.wav", 1.0f },
    { "EeerieBreathBys_03.wav", 1.0f },
    { "Alien_Boss2_Loop040606.wav", 0.8f },
    { "AmbienceFantasyEerieTone01.wav", 1.0f },
    { "LowRumbleDistantAirAmb_01.wav", 1.0f },
    { "Machine_Room_Amb_01.wav", 1.0f },
    { "Alien_Boss3_Loop042506.wav", 0.8f },
    { "Alien_Boss4_Loop042506.wav", 0.7f },
    { "fmv.wav", 1.0f },
    { "Alien_Boss1_Intro032906.wav", 0.8f },
    { "Alien_Boss1_End032906.wav", 0.8f },
    { "Alien_Boss2_Intro040606.wav", 0.8f },
    { "Alien_Boss2_End040606.wav", 0.8f },
    { "GustyWind_HeavyHowl_01ster.wav", 1.0f },
    { "Alien_ChaptrEnd_051906.wav", 1.0f },
    { "Alien_GunMov_061406.wav", 1.0f },
    { "endmovie2.wav", 1.0f },
    { "AlienTunnel0331intro0613.wav", 1.0f },
    { "AlienTunnel0331End0613.wav", 1.0f },
    { "Alien_Boss3_Intro042506.wav", 0.8f },
    { "Alien_Boss3_End042506.wav", 0.8f },
    { "ConstantAirTunnelAmb02.wav", 1.0f },
    { "EerieSciFiTone_amb_01.wav", 1.0f },
    { "Alien_Boss4_Intro042506.wav", 0.7f },
    { "Alien_Boss4_End042506.wav", 0.7f },
    { "EERIE_LAB_AMBIENCE_01.wav", 1.0f },
    { "EerieRoomTone_wSteam_01.wav", 1.0f },
    { "EerieDistantMetalScrapeAmb.wav", 1.0f },
    { "Dome.wav", 1.0f },
    { "jibvrane.wav", 1.0f },
    { "Stasis.wav", 1.0f },
    { "large_fan_01.wav", 1.0f },
    { "AliensExCredits.wav", 1.0f },
    { "warrior_attack_01.wav", 1.0f },
    { "warrior_attack_02.wav", 1.0f },
    { "warrior_attack_03.wav", 1.0f },
    { "warrior_attack_04.wav", 1.0f },
    { "warrior_idol_01.wav", 1.0f },
    { "warrior_idol_02.wav", 1.0f },
    { "warrior_idol_03.wav", 1.0f },
    { "warrior_impact_03.wav", 1.0f },
    { "warrior_impact_04.wav", 1.0f },
    { "warrior_impact_05.wav", 1.0f },
    { "headblow1.wav", 1.0f },
    { "egg_open_01.wav", 1.0f },
    { "egg_open_02.wav", 1.0f },
    { "egg_destroyed_01.wav", 1.0f },
    { "egg_destroyed_04.wav", 1.0f },
    { "egg_hit_02.wav", 1.0f },
    { "egg_hit_03.wav", 1.0f },
    { "egg_hit_06.wav", 1.0f },
    { "face_hug_screech_01.wav", 1.0f },
    { "face_hug_screech_02.wav", 1.0f },
    { "face_hug_explode_01.wav", 1.0f },
    { "face_hug_explode_02.wav", 1.0f },
    { "face_hug_attach_01.wav", 1.0f },
    { "face_hug_attach_02.wav", 1.0f },
    { "face_hug_attack_01.wav", 1.0f },
    { "face_hug_attack_02.wav", 1.0f },
    { "WetGoopyCRT-05-26-04.wav", 1.0f },
    { "chest_burster_screech_01.wav", 1.0f },
    { "chest_burster_screech_02.wav", 1.0f },
    { "chest_burster_death_01.wav", 1.0f },
    { "chest_burster_death_02.wav", 1.0f },
    { "Synth_B2_death01.wav", 1.0f },
    { "Synth_B2_death02.wav", 1.0f },
    { "synth_gun_loop_02.wav", 1.0f },
    { "eric_ahhhh.wav", 1.0f },
    { "eric_bowthedoor.wav", 1.0f },
    { "eric_comeonpeopleletsgo.wav", 1.0f },
    { "eric_driversynthtakedown.wav", 1.0f },
    { "eric_getthatdooropen.wav", 1.0f },
    { "eric_lookout.wav", 1.0f },
    { "eric_movementanditsnotus.wav", 1.0f },
    { "eric_takeoutthetower.wav", 1.0f },
    { "eric_thereeverywhere.wav", 1.0f },
    { "eric_underfireshoottoers.wav", 1.0f },
    { "jay_ahhhhhh2.wav", 1.0f },
    { "jay_heretheycomecracked.wav", 1.0f },
    { "jay_lookout01.wav", 1.0f },
    { "jay_lookout.wav", 1.0f },
    { "jay_moveout00.wav", 1.0f },
    { "jay_wherearethey.wav", 1.0f },
    { "sam_ahhh.wav", 1.0f },
    { "sam_booyah.wav", 1.0f },
    { "sam_gameoverman.wav", 1.0f },
    { "sam_getitoffme.wav", 1.0f },
    { "sam_igotmovement.wav", 1.0f },
    { "sam_takeoutthetowers.wav", 1.0f },
    { "sam_watchit.wav", 1.0f },
    { "scott_aahhhhhh.wav", 1.0f },
    { "scott_ammo.wav", 1.0f },
    { "scott_followme.wav", 1.0f },
    { "scott_grenades.wav", 1.0f },
    { "scott_helpmeeee.wav", 1.0f },
    { "scott_hertheycome.wav", 1.0f },
    { "scott_keepitmovingquiet.wav", 1.0f },
    { "scott_lets_rock.wav", 1.0f },
    { "scott_lockontothetower.wav", 1.0f },
    { "scott_moveout.wav", 1.0f },
    { "scott_napalm.wav", 1.0f },
    { "scott_outofammo.wav", 1.0f },
    { "scott_rockets.wav", 1.0f },
    { "scott_seeyouinhell.wav", 1.0f },
    { "scott_stayfrosty.wav", 1.0f },
    { "scott_takeouttheguns.wav", 1.0f },
    { "scott_therecomingoutofthewalls.wav", 1.0f },
    { "scott_thereeverywhere.wav", 1.0f },
    { "scott_weareunderfire.wav", 1.0f },
    { "scott_wherearethey.wav", 1.0f },
    { "scott_youwantsummore2.wav", 1.0f },
    { "scott_therebehindus.wav", 1.0f },
    { "scott_steady.wav", 1.0f },
    { "scott_lookoutscream.wav", 1.0f },
    { "scott_isthatacid.wav", 1.0f },
    { "scott_imgetttingsignals.wav", 1.0f },
    { "scott_holdyourfire.wav", 1.0f },
    { "sam_whatisthat.wav", 1.0f },
    { "bigsignal.wav", 1.0f },
    { "climb_aboard.wav", 1.0f },
    { "icantseeanything.wav", 1.0f },
    { "shootsynthetics.wav", 1.0f },
    { "switch_to_ultraviolet.wav", 1.0f },
    { "whatthe_hell.wav", 1.0f },
    { "marinesopenfire.wav", 1.0f },
    { "nevergiveup.wav", 1.0f },
    { "stayinthefight.wav", 1.0f },
    { "weneedyoumarine.wav", 1.0f },
    { "donna_evacuate_immediately.wav", 1.0f },
    { "donna_2_minutes.wav", 1.0f },
    { "donna_1_minute.wav", 1.0f },
    { "donna_3_mintues.wav", 1.0f },
    { "donna_warning.wav", 1.0f },
    { "donna_destructsequence.wav", 1.0f },
    { "donna_emergency.wav", 1.0f },
    { "Synth_B_leaveus.wav", 1.0f },
    { "Synth_B_restricted.wav", 1.0f },
    { "Synth_B_stop.wav", 1.0f },
    { "Synth_B_theretheyare.wav", 1.0f },
    { "Synth_B_thisisfarenough.wav", 1.0f },
    { "Synth_B_freeze.wav", 1.0f },
    { "Synth_B_getthem.wav", 1.0f },
    { "gunbase_fire_short_01.wav", 1.0f },
    { "gunbase_out_ground_01.wav", 1.0f },
    { "gunbase_out_ground_02.wav", 1.0f },
    { "Saw_full.wav", 1.0f },
    { "alien_dragon_pain_01.wav", 1.0f },
    { "alien_dragon_pain_2.wav", 1.0f },
    { "alien_dragon_roar_01.wav", 1.0f },
    { "alien_dragon_roar_3.wav", 1.0f },
    { "alien_dragon_roar_2.wav", 1.0f },
    { "alien_queen_pain_1.wav", 1.0f },
    { "alien_queen_pain_2.wav", 1.0f },
    { "alien_queen_hiss_1.wav", 1.0f },
    { "alien_queen_hiss_2.wav", 1.0f },
    { "alien_queen_hiss_3.wav", 1.0f },
    { "alien_queen_scream_3.wav", 1.0f },
    { "alien_queen_death_1.wav", 1.0f },
    { "queen_vomit_02.wav", 1.0f },
};

// GLOBAL: ABH 0x6910680
AUDIO g_audio;

/* Reports the pending OpenAL error, if any. */
// FUNCTION: ABH 0x45d3c0
void AudioCheck(void)
{
    ALenum err;

    err = alGetError();
    if (err) {
        switch (err) {
        case AL_INVALID_NAME:
            DebugPrintf("AL_INVALID_NAME");
            break;
        case AL_INVALID_VALUE:
            DebugPrintf("AL_INVALID_VALUE");
            break;
        case AL_ILLEGAL_COMMAND:
            DebugPrintf("AL_ILLEGAL_COMMAND");
            break;
        case AL_OUT_OF_MEMORY:
            DebugPrintf("AL_OUT_OF_MEMORY");
            break;
        default:
            DebugPrintf("alSourcePlay : 0x%04X", err);
        }
    }
}

/* Stops every channel but 0. */
// FUNCTION: ABH 0x45d4c0
int SoundStopAll(void)
{
    int i;

    for (i = 1; i < NUM_SOURCES; i++)
        SoundStop(i);
    return 0;
}

// FUNCTION: ABH 0x45d530
void SoundStop(int n)
{
    AUDIO *a;
    ALuint src;

    a = &g_audio;
    src = a->sources[n];
    a->flags[n] = 0;
    AudioCheck();
    alSourceStop(src);
    AudioCheck();
}

// FUNCTION: ABH 0x45d5d0
int SoundNextChannel(void)
{
    int n;
    AUDIO *a;

    a = &g_audio;
    n = a->next;
    a->next++;
    if (a->next >= NUM_SOURCES)
        a->next = FIRST_FREE;
    return n;
}

// FUNCTION: ABH 0x45d650
void SoundTogglePause(int n)
{
    AUDIO *a;
    ALuint src;
    ALint state;

    a = &g_audio;
    src = a->sources[n];
    alGetSourcei(src, AL_SOURCE_STATE, &state);
    if (state != AL_PAUSED) {
        alSourcePause(src);
        AudioCheck();
    } else {
        alSourcePlay(src);
        AudioCheck();
    }
}

// FUNCTION: ABH 0x45d720
void SoundPauseAll(void)
{
    AUDIO *a;
    ALuint src;
    int i;

    a = &g_audio;
    for (i = 0; i < NUM_SOURCES; i++) {
        src = a->sources[i];
        alSourcePause(src);
        AudioCheck();
    }
}

// FUNCTION: ABH 0x45d7c0
void SoundResumeAll(void)
{
    AUDIO *a;
    ALuint src;
    int i;

    a = &g_audio;
    for (i = 0; i < NUM_SOURCES; i++) {
        src = a->sources[i];
        alSourcePlay(src);
        AudioCheck();
    }
}

// FUNCTION: ABH 0x45d860
void SoundStart(int n)
{
    alSourcePlay(g_audio.sources[n]);
    AudioCheck();
}

// FUNCTION: ABH 0x45d8d0
void SoundSetLooping(int n, int loop)
{
    alSourcei(g_audio.sources[n], AL_LOOPING, loop);
    AudioCheck();
}

/* Queues wave id on channel n, starting the channel if it was empty. */
// FUNCTION: ABH 0x45d950
void SoundQueue(int id, int n)
{
    ALint queued;

    alGetSourcei(g_audio.sources[n], AL_BUFFERS_QUEUED, &queued);
    AudioCheck();
    alSourceQueueBuffers(g_audio.sources[n], 1, &g_audio.buffers[id]);
    AudioCheck();
    if (queued == 0)
        SoundStart(n);
}

// FUNCTION: ABH 0x45da10
int SoundUnqueue(int n)
{
    ALuint bufs[4];
    ALint queued;

    alGetSourcei(g_audio.sources[n], AL_BUFFERS_QUEUED, &queued);
    AudioCheck();
    if (queued) {
        alSourceUnqueueBuffers(g_audio.sources[n], 1, &bufs[queued]);
        AudioCheck();
    }
    return 0;
}

/* Unqueues everything queued on channel n. */
// FUNCTION: ABH 0x45dac0
void SoundFlush(int n)
{
    ALint queued;

    alGetSourcei(g_audio.sources[n], AL_BUFFERS_QUEUED, &queued);
    AudioCheck();
    while (queued) {
        SoundUnqueue(n);
        AudioCheck();
        alGetSourcei(g_audio.sources[n], AL_BUFFERS_QUEUED, &queued);
        AudioCheck();
    }
}

// FUNCTION: ABH 0x45db80
void SoundSetPos(int n, float *pos)
{
    AUDIO *a;
    ALfloat v[3];
    ALuint src;

    a = &g_audio;
    src = a->sources[n];
    v[0] = pos[0];
    v[1] = pos[1];
    v[2] = pos[2];
    alSourcefv(src, AL_POSITION, v);
    AudioCheck();
}

/*
 * Plays wave id on a channel (-1 picks a free one) at pos. A sound at the
 * listener is played relative to it, unattenuated. The volume argument is
 * ignored: the wave's own gain is used, or with a fade-in pending the
 * channel starts silent and fades up to it.
 */
// FUNCTION: ABH 0x45dc30
void SoundPlay3D(int id, int channel, int flags, float volume, float pitch,
                 VEC3 pos)
{
    AUDIO *a;
    ALuint src;
    ALfloat v[3];

    a = &g_audio;
    v[0] = pos.x;
    v[1] = pos.y;
    v[2] = pos.z;
    if ((g_gameFlags == 0x200000 || g_unk7163904) && channel && !g_unk7163814)
        return;
    if (channel == -1) {
        channel = SoundNextChannel();
        src = a->sources[channel];
    } else {
        src = a->sources[channel];
    }
    if (pos.x == g_listenerPos.x && pos.y == g_listenerPos.y &&
        pos.z == g_listenerPos.z) {
        alSourcef(src, AL_REFERENCE_DISTANCE, 0.0f);
        alSourcei(src, AL_SOURCE_RELATIVE, AL_TRUE);
    } else {
        alSourcei(src, AL_SOURCE_RELATIVE, AL_FALSE);
        alSourcef(src, AL_REFERENCE_DISTANCE, 25.0f);
    }
    if (a->flags[channel] & FADE_IN) {
        a->gains[channel] = g_sounds[id].gain;
        volume = 0.0f;
    } else {
        volume = g_sounds[id].gain;
    }
    AudioCheck();
    alSourceStop(src);
    AudioCheck();
    alSourcei(src, AL_BUFFER, a->buffers[id]);
    AudioCheck();
    alSourcef(src, AL_PITCH, pitch);
    AudioCheck();
    alSourcef(src, AL_GAIN, volume);
    AudioCheck();
    alSourcei(src, AL_LOOPING, flags);
    AudioCheck();
    alSourcefv(src, AL_POSITION, v);
    AudioCheck();
    alSourcePlay(src);
    AudioCheck();
}

/* Loads one wave file into buffer n. */
// FUNCTION: ABH 0x45df60
int SoundLoad(SOUNDDEF *d, int n)
{
    AUDIO *a;
    ALenum err;
    char path[0x80];

    a = &g_audio;
    sprintf(path, "C:\\PC\\ALIENS\\AUDIO\\%s", d->name);
    alutLoadWAVFile(path, &d->format, &d->data, &d->size, &d->freq, &d->loop);
    err = alGetError();
    if (err) {
        DebugPrintf("alutLoadWAVFile %s:0x%04X ", path, err);
        return -1;
    }
    alBufferData(a->buffers[n], d->format, d->data, d->size, d->freq);
    err = alGetError();
    if (err) {
        DebugPrintf("alBufferData ERROR %s:0x%04X ", path, err);
        return -1;
    }
    alutUnloadWAV(d->format, d->data, d->size, d->freq);
    err = alGetError();
    if (err) {
        DebugPrintf("alutUnloadWAV : %d", err);
        return -1;
    }
    return 0;
}

// FUNCTION: ABH 0x45e160
int SoundLoadTable(SOUNDDEF *tab, int count)
{
    int i;
    int base;

    base = 0;
    for (i = 0; i < count; i++)
        SoundLoad(&tab[i], i + base);
    return 0;
}

/* Opens the device and sets up the listener, buffers and sources. The
   waves themselves are loaded one per frame by SoundLoadNext. */
// FUNCTION: ABH 0x45e1f0
int AudioPowerup(void)
{
    AUDIO *a;
    ALenum err;
    int i;
    ALfloat pos[3] = { 0.0f, 0.0f, -2.0f };
    ALfloat vel[3] = { 0.0f, 0.0f, 0.0f };

    g_listenerPos.x = 0.0f;
    g_listenerPos.y = 0.0f;
    g_listenerPos.z = 1.0f;
    a = &g_audio;
    a->device = alcOpenDevice(NULL);
    if (!a->device) {
        DebugPrintf("Failed to Initialize Open AL alcOpenDevice\n");
        return -1;
    }
    a->context = alcCreateContext(a->device, NULL);
    if (!a->context) {
        DebugPrintf("Failed to initialize Open AL alcCreateContext\n");
        return -1;
    }
    alcGetError(a->device);
    alcMakeContextCurrent(a->context);
    if (alcGetError(a->device)) {
        DebugPrintf("Failed to Make Context Current\n");
        return -1;
    }
    alGetError();
    alcGetError(a->device);

    a->pos[0] = 0.0f;
    a->pos[1] = 0.0f;
    a->pos[2] = 0.0f;
    a->vel[0] = 0.0f;
    a->vel[1] = 0.0f;
    a->vel[2] = 0.0f;
    a->ori[0] = 0.0f;
    a->ori[1] = 0.0f;
    a->ori[2] = -1.0f;
    a->ori[3] = 0.0f;
    a->ori[4] = 1.0f;
    a->ori[5] = 0.0f;
    alDistanceModel(AL_LINEAR_DISTANCE);
    alListenerfv(AL_POSITION, a->pos);
    err = alGetError();
    alListenerfv(AL_VELOCITY, a->vel);
    err = alGetError();
    alListenerfv(AL_ORIENTATION, a->ori);
    err = alGetError();

    g_gameVolume = SettingGet(SET_MASTER_VOLUME);
    g_attractPercent = SettingGet(SET_ATTRACT_VOLUME);
    g_attractPercent = g_attractPercent / 100.0f;
    g_gameVolume = g_gameVolume / 100.0f;
    SetMasterGain(g_attractPercent);

    alGenBuffers(NUM_BUFFERS, a->buffers);
    err = alGetError();
    if (err) {
        DebugPrintf("alGena->buffers :%d", err);
        exit(-1);
    }
    alGenSources(NUM_SOURCES, a->sources);
    for (i = 0; i < NUM_SOURCES; i++) {
        alSourcef(a->sources[i], AL_PITCH, 1.0f);
        alSourcef(a->sources[i], AL_GAIN, 1.0f);
        alSourcefv(a->sources[i], AL_POSITION, pos);
        alSourcefv(a->sources[i], AL_VELOCITY, vel);
        alSourcei(a->sources[i], AL_LOOPING, AL_FALSE);
        alSourcef(a->sources[i], AL_REFERENCE_DISTANCE, 25.0f);
        alSource3f(a->sources[i], AL_DIRECTION, 0.0f, 0.0f, 1.0f);
        a->flags[i] = 0;
        a->gains[i] = 0.0f;
        if (i <= MUSIC_CHANNEL) {
            alSourcef(a->sources[i], AL_REFERENCE_DISTANCE, 0.0f);
            alSourcei(a->sources[i], AL_SOURCE_RELATIVE, AL_TRUE);
        } else {
            alSourcei(a->sources[i], AL_SOURCE_RELATIVE, AL_FALSE);
        }
    }
    a->next = FIRST_FREE;
    a->loaded = 0;
    a->count = NUM_BUFFERS;
    return 0;
}

/* Plays wave id on a channel at the listener. */
// FUNCTION: ABH 0x45e8b0
void SoundPlayLooped(int id, int channel)
{
    AUDIO *a;
    ALuint src;

    a = &g_audio;
    src = a->sources[channel];
    SoundPlay3D(id, channel, 1, 1.0f, 1.0f, g_listenerPos);
}

// FUNCTION: ABH 0x45e950
void SoundSetFlags(int n, int flags)
{
    AUDIO *a;

    a = &g_audio;
    a->flags[n] |= flags;
}

// FUNCTION: ABH 0x45e9b0
void SetListenerGain(float gain)
{
    if (gain < 0.0f)
        gain = 0.0f;
    if (gain > 1.0f)
        gain = 1.0f;
    gain = gain * gain;
    alListenerf(AL_GAIN, gain);
}

/* Volume up/down keys. */
// FUNCTION: ABH 0x45ea50
void VolumeAdjust(float delta)
{
    if (g_gameFlags == 0x10000)
        return;
    g_gameVolume = g_gameVolume + delta;
    if (g_gameVolume < 0.0f)
        g_gameVolume = 0.0f;
    if (g_gameVolume > 1.0f)
        g_gameVolume = 1.0f;
    if (g_gameFlags == 0x200000 || g_unk7163904)
        SetMasterGain(g_attractPercent);
    else
        VolumeSet(g_gameVolume);
    SettingSet(SET_MASTER_VOLUME, (int)(g_gameVolume * 100.0f));
    g_volumeShow = 120;
}

// FUNCTION: ABH 0x45eb60
float ListenerGetGain(void)
{
    ALfloat gain;

    alGetListenerf(AL_GAIN, &gain);
    return gain;
}

// FUNCTION: ABH 0x45ebc0
void VolumeSet(float volume)
{
    g_gameVolume = volume;
    SetListenerGain(g_gameVolume);
}

/* Attract mode plays at a percentage of the game volume. */
// FUNCTION: ABH 0x45ec20
void SetMasterGain(float gain)
{
    g_attractPercent = gain;
    g_attractVolume = g_attractPercent * g_gameVolume;
    SetListenerGain(g_attractVolume);
}

/* Per frame: moves the listener with the camera, runs the fades and trims
   the music queue once its intro has played. */
// FUNCTION: ABH 0x45ec90
void AudioUpdate(void)
{
    AUDIO *a;
    int i;
    ALuint src;
    int flags;
    ALfloat gain;
    float target;
    ALint queued;
    ALint buf;
    VEC3 pos;
    VEC3 dir;
    VEC3 up;
    VEC3 vel;

    a = &g_audio;
    CamGetPos(&pos);
    a->pos[0] = pos.x;
    a->pos[1] = pos.y;
    a->pos[2] = pos.z;
    alListenerfv(AL_POSITION, a->pos);
    CamGetDir(&dir);
    CamGetUp(&up);
    CamGetVel(&vel);
    a->ori[0] = dir.x;
    a->ori[1] = dir.y;
    a->ori[2] = dir.z;
    a->ori[3] = up.x;
    a->ori[4] = -up.y;
    a->ori[5] = up.z;
    alListenerfv(AL_ORIENTATION, a->ori);
    a->vel[0] = vel.x;
    a->vel[1] = vel.y;
    a->vel[2] = vel.z;
    alListenerfv(AL_VELOCITY, a->vel);
    AudioCheck();

    for (i = 0; i < NUM_SOURCES; i++) {
        flags = a->flags[i];
        src = a->sources[i];
        target = a->gains[i];
        if (flags & FADE_OUT) {
            alGetSourcef(src, AL_GAIN, &gain);
            AudioCheck();
            if (gain > 0.0f) {
                gain = gain - FADE_STEP;
                if (gain <= 0.0f) {
                    gain = 0.0f;
                    a->flags[i] &= ~FADE_OUT;
                    SoundStop(i);
                }
                alSourcef(src, AL_GAIN, gain);
                AudioCheck();
            }
        }
        if (flags & FADE_IN) {
            alGetSourcef(src, AL_GAIN, &gain);
            AudioCheck();
            if (gain < target) {
                gain = gain + FADE_STEP;
                if (gain >= target) {
                    gain = target;
                    a->flags[i] &= ~FADE_IN;
                }
                alSourcef(src, AL_GAIN, gain);
                AudioCheck();
            }
        }
    }

    /* Which wave is the music playing? */
    i = -1;
    alGetSourcei(g_audio.sources[MUSIC_CHANNEL], AL_BUFFERS_QUEUED, &queued);
    alGetSourcei(g_audio.sources[MUSIC_CHANNEL], AL_BUFFER, &buf);
    if (queued > 1) {
        for (i = 0; i < NUM_BUFFERS; i++) {
            if (buf == g_audio.buffers[i]) {
                buf = i;
                break;
            }
        }
    }
    switch (g_gameMode) {
    case 1:
        if (i == 0x41) {
            SoundSetLooping(MUSIC_CHANNEL, 0);
            SoundUnqueue(MUSIC_CHANNEL);
            SoundSetLooping(MUSIC_CHANNEL, 1);
        }
        break;
    case 2:
        if (i == 0x49) {
            SoundSetLooping(MUSIC_CHANNEL, 0);
            SoundUnqueue(MUSIC_CHANNEL);
            SoundSetLooping(MUSIC_CHANNEL, 1);
        }
        break;
    case 4:
        if (i == 0x4D || i == 0x45) {
            SoundSetLooping(MUSIC_CHANNEL, 0);
            SoundUnqueue(MUSIC_CHANNEL);
            SoundSetLooping(MUSIC_CHANNEL, 1);
        }
        break;
    case 8:
        if (i == 0x4E) {
            SoundSetLooping(MUSIC_CHANNEL, 0);
            SoundUnqueue(MUSIC_CHANNEL);
            SoundSetLooping(MUSIC_CHANNEL, 1);
        }
        break;
    case 16:
        if (i == 0x45) {
            SoundSetLooping(MUSIC_CHANNEL, 0);
            SoundUnqueue(MUSIC_CHANNEL);
            SoundSetLooping(MUSIC_CHANNEL, 1);
        }
    }
}

// FUNCTION: ABH 0x45f240
void Unk45F240(void)
{
}

/* Empties the queue of every channel but 0. */
// FUNCTION: ABH 0x45f270
void SoundFlushAll(void)
{
    int i;

    for (i = 1; i < NUM_SOURCES; i++)
        SoundFlush(i);
}

/* Debug overlay: the state of channel n. */
// FUNCTION: ABH 0x45f2d0
void SoundDebugState(int n)
{
    int x;
    int y;
    AUDIO *a;
    ALuint src;
    ALint state;

    a = &g_audio;
    x = 50;
    y = 400;
    src = a->sources[n];
    alGetSourcei(src, AL_SOURCE_STATE, &state);
    switch (state) {
    case AL_PAUSED:
        Unk430E80(0, "PAUSED", x, y);
        break;
    case AL_PLAYING:
        Unk430E80(0, "PLAYING", x, y);
        break;
    case AL_STOPPED:
        Unk430E80(0, "STOPPED", x, y);
        break;
    }
}

/* Loads the next wave of the table; returns the fraction loaded and sets
   g_unk716393C once all are in. */
// FUNCTION: ABH 0x45f3f0
float SoundLoadNext(void)
{
    float done;

    SoundLoad(&g_sounds[g_audio.loaded], g_audio.loaded);
    g_audio.loaded++;
    if (g_audio.loaded >= g_audio.count)
        g_unk716393C = 1;
    done = (float)g_audio.loaded / g_audio.count;
    return done;
}
