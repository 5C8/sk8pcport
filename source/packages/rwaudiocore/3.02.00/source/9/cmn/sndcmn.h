// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Common internals of SND9 (the Snd9 sound library inside rwaudiocore): the global sound state, the public
/// channel record, SND9 memory allocation through the audio core system, and the Snd9 utilities (variable timer
/// clients, azimuth conversion).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name and
/// Snd9::Util come from the Skate 2 PDB (rwaudiocore 4.04.00: Util's inline members in sndcmn.h); the other
/// declarations were placed here because every SND9 source needs them (their 4.04.00 header is not known).

#ifndef SNDCMN_H
#define SNDCMN_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>
#include "snd/sndo.h"
#include "rw/audio/core/system.h"
#include "slinklist.h"

struct BANKLIST;
struct FXVOLUME;
struct SCALINGTABLE;
struct SNDUSERDATACBINFO;

/// One segment of a channel's volume envelope (CHANPUB::paenvelope): ramp to targetvol over duration ticks of the
/// 100 Hz server (a negative duration holds the segment forever). Layout of the Skate 2 PDB (8 bytes), as the
/// 3.02.00 SNDSYSI_100hzserver reads it.
struct ENVELOPE
{
    int duration;
    int targetvol;
};

/// Public part of a sound channel (a playing sound, sndgs.chan): its voices, patch, azimuth, volumes (fade,
/// programmed, envelope, final), LFOs and pitch. Layout of the Skate 2 PDB (132 bytes); 3.02.00 checked only
/// where code in this tree reads it (Snd9::Util::FastVol).
struct CHANPUB
{
    int handle;
    short voices[6];
    unsigned short patnum;
    short bhandle;
    unsigned int frames;
    int sustainend;
    unsigned short azimuth;
    signed char progfxlevel;
    unsigned char isLfe;
    unsigned short samplerate;
    unsigned char samplerep;
    unsigned char numchan;
    unsigned char patchkey;
    unsigned char ismaster;
    short pitchlfodepth;
    short masterchan;
    unsigned char priority;
    signed char builtinvol;
    unsigned int timestamp;
    float fadePer100Hz;
    float fadeTargetVol;
    float programmedVol;
    int envpertick;
    int envvol;
    int envduration;
    float finalvol;
    unsigned short builtinazimuth;
    unsigned char vollfolength;
    unsigned char pitchlfolength;
    unsigned char curvollfoentry;
    char pad[3];
    unsigned short azimuthOffsets[6];
    signed char numenvelopes;
    signed char curenvelope;
    signed char releaseenvelope;
    signed char drylevel;
    FXVOLUME *pFxVolume;
    unsigned char curpitchlfoentry;
    signed char status;
    unsigned short timemult;
    ENVELOPE *paenvelope;
    SCALINGTABLE *pvoltable;
    SCALINGTABLE *pvollfo;
    SCALINGTABLE *ppitchlfo;
    short initialdetune;
    unsigned short detunepitch;
    unsigned short progpitch;
    unsigned short finalpitch;
};

/// Global state of the sound system (sndgs, 216 bytes): the options and the previous settings, whether the
/// system is installed, the server, 100 Hz and user data clients, the restore hooks of the subsystems, the
/// channels, the bank list and the 3D source channel configuration. Rebuilt from the 3.02.00 code: up to
/// userdataclient it is the Skate 2 PDB layout (every access agrees); from 0x78 on 3.02.00 differs from 4.04.00
/// (aemsrestore is set by SNDAEMSI_resolvemodulebank, bankremove by SNDbankadd, streamrestore by SNDSTRMI_create;
/// SNDSYS_restore calls the hooks), and the names of those members are reconstructions.
struct SNDGLOBALSTATE
{
    SNDSYSOPTS sso;
    SNDSYSSET prevset;
    signed char installed;
    signed char numserverclients100hz;
    signed char numserverclients;
    short voicestotal;
    signed char numuserdataclients;
    unsigned char cputypes;
    volatile unsigned int audiotick;
    void (*serverclient100hz[6])();
    void (*serverclient[6])();
    void (*userdataclient[4])(SNDUSERDATACBINFO *);
    void (*aemsrestore)();
    void (*otherrestore)();     // called by SNDSYS_restore; no 3.02.00 code sets it
    int (*bankremove)(int);
    void (*streamrestore)();
    CHANPUB *chan;
    BANKLIST *banklist;
    unsigned short srcchancfg3d[6][6];
};

extern SNDGLOBALSTATE sndgs;

namespace rw { namespace audio { namespace core { class Voice; } } }

/// The rwaudiocore voice that runs the Snd9 service plug-in (defined in ssysinit.cpp, UNPROVEN).
extern rw::audio::core::Voice *gpSnd9ServiceVoice;

/**
  \brief Allocates SND9 memory from the audio core system's allocator (MEM_PERM, 16-byte aligned).
  \param name  Name of the allocation.
  \param size  Bytes to allocate.
  \return      The memory, NULL when out of memory.
*/
// 0x83164B50
inline void *SNDMEMI_alloc(char *name, int size)
{
    return rw::audio::core::System::GetInstance()->Alloc(size, name);
}

/**
  \brief Frees memory allocated with SNDMEMI_alloc.
  \param pMemory  The memory.
*/
// 0x83164B80
inline void SNDMEMI_free(void *pMemory)
{
    rw::audio::core::System::GetInstance()->Free(pMemory);
}

/// Reads the sound system's options (capabilities, settings and hooks).
int SNDSYS_getopts(SNDSYSOPTS *pOpts);

/// Applies the sound system's settings (clamped to its limits) and keeps them as the previous settings.
int SNDSYS_setopts(SNDSYSOPTS *pOpts);

/// Allocates the voices' common state (sndgs.chan) with each voice's effect levels behind it (ssysinit.cpp).
int SNDSYSI_chanpubinit();

/// Installs the sound system: options, voice state, bank list, platform driver and mixer (ssysinit.cpp).
int SNDSYSI_init();

/// Uninstalls the sound system: the subsystems' restore hooks, the mixer, the platform driver and the memory
/// SNDSYSI_init allocated (ssysinit.cpp).
int SNDSYS_restore();

/// Adds a service client, called by SNDSYS_service once per mixer frame (ssysserv.cpp).
void iSNDserveraddclient(void (*pClient)());

/// Removes a service client (ssysserv.cpp).
void iSNDserverremoveclient(void (*pClient)());

/// Calls the service clients, once the system is installed (ssysserv.cpp; Snd9Service runs it each mixer frame).
void SNDSYS_service();

/// Runs the variable timer clients (sserver.cpp).
void SNDSYSI_variabletimerservice();

/// The 100 Hz server: volume fades, envelopes and the 100 Hz clients (sserver.cpp).
void SNDSYSI_100hzserver();

/// The next number of the sound system's random generator.
unsigned int iSNDrandom();

/// Fixed-point sine of a fixed-point angle (as SNDAEMSI_updateoscillator uses it: a full cycle is 1024 and the
/// result has 16 fraction bits).
int iSNDsin(int angle);

/// Enters the sound system's critical section (the audio core system's lock).
void SNDSYS_entercritical();

/// Leaves the sound system's critical section.
void SNDSYS_leavecritical();

/// Recomputes a channel's final volume (programmed volume, fade, envelope, volume LFO).
void iSNDcalcvol(int chan);

/// Recomputes a channel's final pitch (programmed pitch, detune, pitch LFO).
void iSNDcalcpitch(int chan);

/// Applies a channel's final pitch to its platform voices.
int SNDPLATFORM_setpitch(int chan);

/// Stops the sound with the given handle.
int SNDstop(int handle);

/// SND error codes (the SND functions return 0 or one of these); names are reconstructions.
enum
{
    kSndErrorFile = -19,
    kSndErrorInUse = -18,
    kSndErrorUnsupported = -15,
    kSndErrorNotInstalled = -14,
    kSndErrorFull = -13,
    kSndErrorDriver = -10,
    kSndErrorNoMemory = -9,
    kSndErrorParam = -8,
    kSndErrorDataFormat = -7,
    kSndErrorMemory = -6,
    kSndErrorNone = 0
};

/// CHANPUB::status of a voice (names are reconstructions).
enum
{
    kChanStatusFree = 0,        ///< Not allocated.
    kChanStatusPlaying = 1,     ///< Allocated to a sound (SNDVOICEI_alloc).
    kChanStatusFreePending = 2  ///< A patch-key master freed while other sounds of its patch key still play; freed
                                ///< with the last of them (SNDVOICEI_free).
};

/**
  \brief Rounds to the nearest integer, halves away from zero.
  \param value  The value.
  \return       The rounded value.
*/
static inline int RoundToInt(float value)
{
    return value >= 0.0f ? static_cast<int>(value + 0.5f) : static_cast<int>(value - 0.5f);
}

/// A pair of equal-power panning gains (SNDI_equalpower): gain1 for the first speaker, gain2 for the second.
/// Layout of the Skate 2 PDB (8 bytes).
struct SNDGAINPAIR
{
    float gain1;
    float gain2;
};

/// The voices the last SNDVOICEI_alloc reserved, in ascending order (the first is the sound's master voice).
extern short sndvoicereserved[6];

/// Speaker gain tables of the output channels (satospkr.cpp): sndaztospkr[output][azimuth >> 8] is the output's
/// gain (0-255) for a sound at that azimuth; all of them live in the one sndaztospkr_buf allocation.
extern unsigned char *sndaztospkr[6];
extern unsigned char **sndaztospkr_buf;

/// Allocates voicesneeded voices between minvoicerange and maxvoicerange (stealing lower priority ones) and
/// returns the master voice; *phandle receives the new sound handle.
int SNDVOICEI_alloc(int voicesneeded, int priority, int *phandle, int minvoicerange, int maxvoicerange);

/// Whether a voice is among the first numreserved entries of sndvoicereserved.
int SNDVOICEI_isreserved(int voice, int numreserved);

/// Frees a voice (or marks a patch-key master pending until the other sounds of its key are freed).
void SNDVOICEI_free(int voice);

/// The master voice of a sound handle, kSndErrorParam when the handle is no longer valid.
int SNDVOICEI_get(int handle);

/// Sine of an angle in radians (Taylor series; the angle is first reduced below 2 pi).
float SNDI_sin(float input);

/// Cosine of an angle in radians (Taylor series; the angle is first reduced below 2 pi).
float SNDI_cos(float input);

/// sqrt(1 + x) for |x| < 1 (Taylor series to x^7, sndi_root1x.cpp).
float SNDI_rootof1plusx(float x);

/// Integer square root (floor) by counting up (sndi_findprime.cpp).
int SNDI_cheapsqrt(int value);

/// The first prime from time * rate / 1000 on, at least 3 (sndi_findprime.cpp).
int SNDI_findprime(int time, int rate);

/// Equal-power panning gains of a sound at angle between two speakers at speaker1Angle and speaker2Angle.
void SNDI_equalpower(SNDGAINPAIR *pGains, float speaker1Angle, float speaker2Angle, float angle);

/// Builds the speaker gain tables (sndaztospkr) for the current output channels.
void SNDI_precalcaztospkrvol();

/// Frees the speaker gain tables.
void SNDI_freespkrtable();

/// The output channels' gains (0 to 1) for a sound at an azimuth; the LFE gain (balance[5]) is 0.
void SNDI_aztospkrvol(int azimuth, float balance[6]);

/// Sets the speaker angles and the default azimuths of multichannel sources.
void SNDI_spkrconfig();

/// A 128-entry scaling table (CHANPUB::pvoltable, pvollfo, ppitchlfo): an LFO's steps, centered on 64. Layout of
/// the Skate 2 PDB (128 bytes); 3.02.00 iSNDcalcpitch reads xlate as signed bytes.
struct SCALINGTABLE
{
    signed char xlate[128];
};

/// Linear pitch multiplier (4096 = unity) of a detune in cents (sclcptch.cpp).
int iSNDdetunetolinear(int detune);

/// Steps through the master voices of the sounds sharing chan's patch key: *psetchan (start with -1) receives the
/// next one (chan itself, once, when it has no patch key); returns 0 when there are no more.
int iSNDpatchkey(int chan, int *psetchan);

/// Sets a sound's dry level on all of its voices (and those of the other sounds of its patch key).
int SNDCTRL_drylevel(int shandle, int level);

namespace Snd9 {

/// The SND9 hardware abstraction: pushes a channel's volume, pan, dry level and effects to its rwaudiocore
/// voices. Static only (Skate 2 PDB: an empty class).
class Hal
{
public:
    static int SetFxOutputLevel(void *, Channel);
    static void *SetCustomFx(void *, void *);
    static void Reset(void *);
    static void SetDry(int voice);
    static void SetPan(int voice);
    static void SetVol(int voice);

private:
    static void SetVolInternal(int voice);
};

} // namespace Snd9

struct SNDFILTERDEF;

/// A voice's effect (wet) level on one effect bus (CHANPUB::pFxVolume[bus], 0 to 1; SNDfxlevel). Layout of the
/// Skate 2 PDB (4 bytes); 3.02.00 SNDfxlevel and SNDPLATFORM_setfxlevel index it in 4-byte steps.
struct FXVOLUME
{
    float fxLevel;
};

/// Output channel of the LFE, which panning never feeds (satospkr.cpp, sdriver.cpp).
enum
{
    kOutputLfe = 5
};

/// The platform state of one voice (snddrv.voice): its gain on each output channel, from its azimuth
/// (Snd9::Hal::SetPan), which Snd9::Hal::SetVol scales by the voice's volume. Layout of the Skate 2 PDB (24 bytes).
struct SNDDRVVOICE
{
    float balances[6];
};

/// The platform driver's state (snddrv): one SNDDRVVOICE per voice, allocated by SNDPLATFORM_init. Layout of the
/// Skate 2 PDB (4 bytes, as the Skate 1 map leaves room for).
struct SNDDRV
{
    SNDDRVVOICE *voice;
};

extern SNDDRV snddrv;

/// A patch (timbre) of a sound bank as SNDPLATFORM_playtimbre plays it: the playback parameters and the
/// per-channel sample, loop and time-stretch data. Layout of the Skate 2 PDB (196 bytes); the 3.02.00
/// SNDPLATFORM_playtimbre reads platformver, samplerep, sustainstart, sustainend, sampleoffset, loopoffset and
/// ptimestretchdata at its offsets.
struct SNDIPATCHHEADER
{
    short masterranddetune;
    signed char platformver;
    signed char numchan;
    short detune;
    short randdetune;
    signed char velmin;
    signed char velmax;
    signed char keymin;
    signed char keymax;
    signed char priority;
    signed char basekey;
    signed char releaseenvelope;
    signed char numenvelopes;
    signed char pan;
    signed char randpan;
    unsigned char samplerep;
    signed char vol;
    signed char randvol;
    signed char fxlevel0;
    signed char numuserdata;
    signed char initialenvvol;
    unsigned char lfovollength;
    char pad[3];
    signed char lfovolrand;
    unsigned char lfopitchlength;
    unsigned char lfopitchrand;
    signed char panmult;
    void *pvoltable;
    void *penvelope;
    void *plfovol;
    void *plfopitch;
    void *puserdata[4];
    int userdatasize[4];
    short lfopitchdepth;
    unsigned short samplerate;
    int totalframes;
    int sustainstart;
    int sustainend;
    int sampleoffset[6];
    int loopoffset[6];
    void *ptimestretchdata[6];
    unsigned short timestretchsize[6];
    unsigned short azimuth[6];
    void *ptimbre;
};

// The SND9 platform driver (sdriver.cpp): plays, stops and configures a channel's voices on the mixer.
void SNDDRV_mixvoicefree(int voice);
int SNDPLATFORM_outputcaps();
int SNDDRV_getmastervoice(int voice);
int SNDDRV_getsamplechan(int voice);
int SNDPLATFORM_outputset();
int SNDPLATFORM_setfxlevel(int voice, int bus);
int SNDPLATFORM_getcurframe(int voice);
int SNDPLATFORM_init();
int SNDPLATFORM_restore();
int SNDPLATFORM_timemult(int voice, int timemult);

/// SNDPLAYOPTS::timemult range (0x1000 = unity): half to twice the normal speed.
enum
{
    kMinTimeMult = 0x800,
    kMaxTimeMult = 0x2000
};

void SNDPLATFORM_lowpass(int voice, int lowpasscutoff);
void SNDPLATFORM_highpass(int voice, int highpasscutoff);
int SNDPLATFORM_stop(int voice);
int SNDPLATFORM_filteradd(int voice, SNDFILTERDEF *pFilterDef);
int SNDPLATFORM_filterremove(int voice, int filterId);
int SNDPLATFORM_playtimbre(SNDIPATCHHEADER *pPatch, void *pSampleData, int voice, int lowpasscutoff,
                           int highpasscutoff);
int SNDPLATFORM_packetplay(int voice, int timemult, int lowpasscutoff, int highpasscutoff, SNDSAMPLEATTR *pssa);

/// Sets the high-pass / low-pass filter cutoff of a sound (shipass.cpp, slowpass.cpp).
int SNDCTRL_highpass(int shandle, int highPassCutOff);
int SNDCTRL_lowpass(int shandle, int lowpasscutoff);

/// Seeds the sound system's random generator (srandom.cpp).
void SNDI_randomseed(unsigned int seed);

/// The random generator's state and its initial value (srandom.cpp).
extern unsigned int SNDIrandseedorig[6];
extern unsigned int SNDIrandseed[6];

/// Reads a big-endian integer of 1 to 4 bytes, sign-extended (sgetdata.cpp).
int SNDI_getb(void *psrc, int bytes);

/// Sets the effect (wet) level of a sound on one effect bus, on every voice of the sound and of the other sounds
/// sharing its patch key (sfxlevel.cpp).
int SNDfxlevel(int shandle, int bus, int level);

namespace Snd9 {

/// The data behind a Snd9::GlobalFxProcessor handle (sndfxbus.cpp; "GlobalFxProcessorData Instance", 40 bytes):
/// a tag, the effect bus, the bus's output level per output channel, and the mixer's reverb instance (NULL while
/// reset). Layout of the Skate 2 PDB; 3.02.00 GlobalFxProcessor::CreateInstance, SetCustom and Reset agree.
class GlobalFxProcessorData
{
public:
    int fxBusTag;
    int busId;
    float fxBusOutputLevel[6];
    int isReset;
    void *instanceHandle;
};

/// Number of output channels of the mixer (2 for stereo, 6 for 5.1).
extern unsigned char gTotalOutputChannels;

/// Number of effect buses (defined in ssysinit.cpp, UNPROVEN); a generic player allocates one send level per bus.
extern int gMaxFxBuses;

/// Master volume of the sound system (SNDSYSI_init resets it to 1; defined in ssysinit.cpp, UNPROVEN).
extern float gMasterVol;

/// The mixer output channel of a speaker channel (soutputmap.cpp).
int mapChannelToOutput(Channel channel);

/// Source channel (SNDSTREAMCHANNEL::sourceChannelState) of each voice of a stream, per channel count:
/// gVoiceIndexToChannelLut[channels - 1][voice] (-128 = unused; defined in soutputmap.cpp, UNPROVEN).
extern signed char gVoiceIndexToChannelLut[6][6];

} // namespace Snd9

namespace Snd9 {

/// A function SND9's variable timer calls with pClientData each period (Util::AddVariableTimerClient).
struct VariableTimerClient
{
    CListDNode ln;
    void (*pClientFunc)(void *);
    void *pClientData;
};

/// Volume fade driven by the variable timer: moves towards targetVol by incrementPerUpdate each period. Layout
/// of the Skate 2 PDB (24 bytes); 3.02.00 has the same size in SNDSTREAMCHANNEL::sourceChannelState (stride 36).
struct Fader
{
    VariableTimerClient variableTimerClient;
    float targetVol;
    float incrementPerUpdate;
};

/// Converts a SND error code (0 or negative) into a Snd9::Result.
Result SndErrToResult(int sndErr);

/// Period of the variable timer, in seconds.
extern float gVariableTimerPeriod;

/// The variable timer's clients.
extern CListDStack gVariableTimerList;

/// Azimuth spacing of the speakers per output channel configuration (unit: 1/256 of the azimuth range).
extern const unsigned char gAzimuthSpacingsLut[6][6];

/// Angles of the output speakers in degrees (SNDI_spkrconfig), as SNDI_precalcaztospkrvol pans between them.
extern float gSpeakerPositions[5];

/// SND9 utilities. Static only.
class Util
{
public:
    static void ReallocBuf(void **, int *, int, int);

    // 0x83127F90
    static void *MemCpy(void *pDst, const void *pSrc, unsigned int bytes)
    {
        return memcpy(pDst, pSrc, bytes);
    }

    static void SetDefaultAzimuths(CHANPUB *);

    /// Converts an azimuth from 16-bit units (65536 = a full circle) to degrees.
    // 0x83127F98
    static float Az65536To360(unsigned short azimuth)
    {
        return static_cast<float>(azimuth) * (360.0f / 65536.0f);
    }

    /// Sets the channel's final volume to its programmed volume, skipping the envelope and LFO.
    // 0x83127FC0
    static void FastVol(CHANPUB *pChannel)
    {
        pChannel->finalvol = pChannel->programmedVol;
    }

    // 0x83127FD0
    static void AddVariableTimerClient(Snd9::VariableTimerClient *pClient)
    {
        gVariableTimerList.Push(&pClient->ln);
    }

    // 0x83128000
    static void RemoveVariableTimerClient(Snd9::VariableTimerClient *pClient)
    {
        gVariableTimerList.Remove(&pClient->ln);
    }
};

} // namespace Snd9

/// One submitted packet in a packet player's ring (SNDPACKETCHAN::pe): the packet's handle, frame count,
/// continuation flag and sample pointers. Layout of the Skate 2 PDB (32 bytes).
struct SNDPACKETENTRY
{
    int handle;
    int numframes : 31;
    int continuation : 1;
    void *psamples[6];
};

/// A packet player instance, in the memory the client gives SNDPKTPLAY_create: the sound handle, the ring of
/// maxpackets entries (pe runs on past the struct) with the submit, release and per-channel play positions, the
/// frame counts in flight and the client's callbacks. Layout of the Skate 2 PDB (152 bytes, one entry included);
/// 3.02.00 spktplay.cpp agrees at every offset.
struct SNDPACKETCHAN
{
    volatile int shandle;
    volatile int lastpackethandle;
    volatile unsigned int masterReleasePacket;
    volatile unsigned int masterCurrentPacket;
    volatile unsigned int numPacketsProcessed[6];
    volatile short playpacket[6];
    volatile short outstandingpackets[6];
    volatile short maxpackets;
    volatile signed char masterpacketchan;
    char pad;
    volatile short releasepacket;
    volatile short submitpacket;
    volatile unsigned int outstandingframes;
    volatile unsigned int outstandingplatformframes;
    void (*preleasefunc)(void *, void *);
    void (*pframesfunc)(int, int, void *);
    void *pclientdata;
    SNDSAMPLEFORMAT sampleformat;
    void *ptsdata[6];
    SNDPACKETENTRY pe[1];
};

/// A packet player callback queued by the mixer side (SNDPKTPLAYI_get/_freeframes) and made later by
/// SNDPKTPLAYI_flushcallbackdata: type 1 releases a packet's samples, type 0 reports played frames.
struct SNDIPACKETCALLBACK
{
    unsigned short type;
    unsigned short chan;
    union
    {
        unsigned int frames;
        void *psamples;
    } u;
};

/// State of all packet players (sndpps): the queued callbacks and the instance per handle. Skate 2 PDB layout.
struct SNDPACKETSTATE
{
    int callbackindex;
    SNDIPACKETCALLBACK spcb[96];
    SNDPACKETCHAN *ppc[32];
};

/// SNDIPACKETCALLBACK::type values (names are reconstructions).
enum
{
    kPacketCallbackFrames = 0,  ///< pframesfunc(chan, frames, pclientdata)
    kPacketCallbackRelease = 1  ///< preleasefunc(psamples, pclientdata)
};

extern SNDPACKETSTATE sndpps;

// Packet player internals (spktplay.cpp, spktctoh.cpp); parameter names of the Skate 2 PDB.
void *SNDPKTPLAYI_get(int packetinstancehandle, int chan, int *pframes, int *pcontinuation);
void SNDPKTPLAYI_freeframes(int packetinstancehandle, int chan, int frames);
void SNDPKTPLAYI_flushcallbackdata();
int SNDPKTPLAYI_voicetopackethandle(int chan);
int SNDPKTPLAYI_gethighchannel(int chan, int numchan);
int SNDPKTPLAYI_overhead(int maxpackets);

/// A sound bank image (version 5): its id and version, whether its patches were resolved, the patch count, the
/// sizes of its header and sample data, and per patch the offset of its TAGGEDPATCH from the patch[] entry (0 = no
/// patch). Layout of the Skate 2 PDB (2068 bytes).
struct BANKVER5
{
    int id;
    unsigned char ver;
    char resolved;
    unsigned short numpatches;
    int hdrsize;
    int spusize;
    int iopcpusize;
    unsigned int patch[512];
};

/// A patch of a bank: its id, platform and flags, and the size of its header; the timbre data follows it. Layout of
/// the Skate 2 PDB (8 bytes).
struct TAGGEDPATCH
{
    short id;
    unsigned char platform;
    unsigned char flags;
    int hdrsize;
};

/// One slot of the bank list (sndgs.banklist, sndgs.sso.set.maxbanks slots): the bank (NULL when the slot is
/// free) and whether it is locked (still being added). Layout of the Skate 2 PDB (8 bytes).
struct BANKLIST
{
    BANKVER5 *phdr;
    signed char locked;
    char pad[3];
};

/// SNDUSERDATACBINFO::type: the user data of an added bank's patches (SNDbankadd), of a timbre that starts playing
/// (SNDBANKI_playpatch), of a removed bank's patches (SNDbankremove); names are reconstructions.
enum
{
    kUserDataBankAdded = 0,
    kUserDataPlay = 1,
    kUserDataBankRemoved = 2
};

// Sound banks (sbadd.cpp, sballoc.cpp, sbhdrcpy.cpp, sbhdrsze.cpp, sbnkuse.cpp, sbpatinf.cpp, sbpatpre.cpp,
// sbremove.cpp, sbvalid.cpp, spat2hdr.cpp, stpparse.cpp); names of the parameters are reconstructions.
void SNDBANKI_userdatacallback(SNDIPATCHHEADER *pPatch, int shandle, int type);
int SNDBANKI_alloc();
TAGGEDPATCH *SNDBANKI_getppatch(BANKVER5 *pBank, int patch);
int SNDBANKI_valid(int bank);
int SNDbankheadersize(int bank);
int SNDbankheadercopy(void *pDst, int bank);
int SNDbankpatpresent(int bank, int patch);
int SNDbankinuse(int bank);
int SNDBANK_patchinfo(int bank, int patch, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa, SNDSAMPLEDESC *pssd);
int SNDbankremove(int bank);
void SNDI_patchtohdr(void *pBank, TAGGEDPATCH *pPatch, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa,
                     SNDSAMPLEDESC *pssd, unsigned char *pIsGeneric);
int SNDI_parsetimbre(void **ppData, SNDIPATCHHEADER *pPatch);

/// Clamps a sound's time multiplier to 0x800..0x2000 (half to twice the normal speed; scheckpo.cpp).
void SNDI_checkplayopts(SNDPLAYOPTS *pOpts);

// Sound controls (s3dpos.cpp, sautovol.cpp, sctlfilt.cpp, sgetcurt.cpp, sgetpvol.cpp, stimerem.cpp).
int SNDautovol(int shandle, int ticks, int vol);
int SND3dpos(int shandle, int azimuth, int);
int SNDCTRL_filteradd(int shandle, SNDFILTERDEF *pFilterDef);
int SNDCTRL_filterremove(int shandle, int filterId);
int SNDCTRL_getcurtime(int shandle);
int SNDCTRL_getprogvol(int shandle);
int SNDtimeremaining(int shandle);
int SNDCTRL_timemult(int shandle, int timemult);

/// Azimuth of each pan position 0 to 127 (spantoaz.cpp), and the conversion.
extern unsigned short sndpantoazimuthtab[128];
int SNDI_pantoazimuth(int pan);

// Clients of the sound system (sclnt100.cpp, susercb.cpp).
void SNDSYS_add100hzclient(void (*pClient)());
void SNDSYS_remove100hzclient(void (*pClient)());
void SNDSYS_adduserdataclient(void (*pClient)(SNDUSERDATACBINFO *));
void SNDSYS_removeuserdataclient(void (*pClient)(SNDUSERDATACBINFO *));

/// The tag SNDI_gettag read last from a tagged data block (a patch's timbres, a stream header): the read position,
/// the tag's type, its value (when it has at most 4 bytes), its data and size. Layout of the Skate 2 PDB (20 bytes).
struct SNDTAGINFO
{
    unsigned char *ptag;
    int tagtype;
    int tagval;
    void *tagptr;
    unsigned int tagsize;
};

/// Tags of a tagged data block (SNDTAGINFO::tagtype), as the 3.02.00 parsers use them (SNDI_parsetimbre,
/// SNDI_patchtohdr, SNDI_patchtohdrgen); the names are reconstructions. Tags below kSndNumBasicTags describe how a
/// timbre plays, tags from kSndTagFirstExtended on its sample data.
enum
{
    kSndTagVelMin = 1,
    kSndTagVelMax = 2,
    kSndTagKeyMin = 3,
    kSndTagKeyMax = 4,
    kSndTagPriority = 6,
    kSndTagBaseKey = 7,
    kSndTagReleaseEnvelope = 8,
    kSndTagNumEnvelopes = 9,
    kSndTagPan = 12,
    kSndTagRandPan = 13,
    kSndTagVol = 14,
    kSndTagRandVol = 15,
    kSndTagDetune = 16,
    kSndTagRandDetune = 17,
    kSndTagVolTable = 18,
    kSndTagFxLevel0 = 19,
    kSndTagUserData = 20,
    kSndTagEnvelope = 25,
    kSndTagLoopOffset0 = 26,
    kSndTagInitialEnvVol = 28,
    kSndTagLfoVol = 29,
    kSndTagLfoVolLength = 30,
    kSndTagLfoVolRand = 31,
    kSndTagLfoPitch = 32,
    kSndTagLfoPitchLength = 33,
    kSndTagLfoPitchDepth = 34,
    kSndTagLfoPitchRand = 35,
    kSndTagMasterRandDetune = 36,
    kSndTagPanMult = 37,
    kSndTagLoopOffset1 = 38,
    kSndTagLoopOffset2 = 39,
    kSndTagLoopOffset3 = 40,
    kSndTagLoopOffset4 = 41,
    kSndTagLoopOffset5 = 42,
    kSndNumBasicTags = 43,

    kSndTagFirstExtended = 128,
    kSndTagPlatformVer = 128,
    kSndTagNumChan = 130,
    kSndTagSampleRate = 132,
    kSndTagTotalFrames = 133,
    kSndTagSustainStart = 134,
    kSndTagSustainEnd = 135,
    kSndTagSampleOffset0 = 136,
    kSndTagSampleOffset1 = 137,
    kSndTagSampleOffset2 = 148,
    kSndTagSampleOffset3 = 149,
    kSndTagTimeStretch0 = 152,
    kSndTagTimeStretch1 = 153,
    kSndTagTimeStretch2 = 154,
    kSndTagTimeStretch3 = 155,
    kSndTagAzimuth0 = 156,
    kSndTagAzimuth1 = 157,
    kSndTagAzimuth2 = 158,
    kSndTagAzimuth3 = 159,
    kSndTagSampleRep = 160,
    kSndTagSampleOffset4 = 162,
    kSndTagSampleOffset5 = 163,
    kSndTagTimeStretch4 = 164,
    kSndTagTimeStretch5 = 165,
    kSndTagAzimuth4 = 166,
    kSndTagAzimuth5 = 167,
    kSndNumExtendedTags = 40,

    kSndTagPad = 0xFC,          ///< Padding byte, skipped.
    kSndTagMarker = 0xFD,       ///< A tag without size or data (the parsers ignore it).
    kSndTagEndOfTimbre = 0xFE,  ///< Ends a timbre; another timbre follows.
    kSndTagEndOfData = 0xFF     ///< Ends the block.
};

namespace Sndgendef { struct GENTAGGEDPATCH; }

// Tagged data (sgettag.cpp, sputb.cpp, sgparse.cpp).
int SNDI_gettag(SNDTAGINFO *pInfo);
void SNDI_putb(void *pdst, unsigned int value, int bytes);
void SNDI_patchtohdrgen(void *pBank, Sndgendef::GENTAGGEDPATCH *pPatch, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa,
                        SNDSAMPLEDESC *pssd);

/// The first multiple of 16 that is 16 times a prime, from time * rate / 1000 on (sndi_mult16.cpp).
int SNDI_findmult16(int time, int rate);

/// A random number between -range and range (range clamped to 0..0x10000; srrange.cpp).
int randrange(int range);

/// Voices of the main CPU's range that are in use (sprofvoc.cpp).
int SNDPROFILEI_voicesinrange();

// Playing a bank patch (stpparse.cpp); names of the parameters are reconstructions.
int SNDBANKI_findfreekey();
int SNDBANKI_playtimbre(int bhandle, int patnum, void *pSampleData, SNDPLAYOPTS *pOpts, SNDIPATCHHEADER *pTimbre,
                        int keynum, int velocity, int masterdetune);
int SNDBANKI_playpatch(void *pBank, TAGGEDPATCH *pPatch, int bhandle, int patnum, SNDPLAYOPTS *pOpts);

namespace Snd9 {

/// Voice (index into CHANPUB::voices) that plays each source channel of a sound, per channel count:
/// gChannelToVoiceIndexLut[channels - 1][channel] (-128 = the sound has no such channel; defined in sst3dpos.cpp,
/// UNPROVEN).
extern const signed char gChannelToVoiceIndexLut[6][6];

} // namespace Snd9

/// gChannelToVoiceIndexLut entry of a channel the sound does not have.
enum
{
    kSndNoVoiceIndex = -128
};

#endif // SNDCMN_H
