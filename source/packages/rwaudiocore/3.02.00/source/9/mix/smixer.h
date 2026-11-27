// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 software mixer: its state (sndmix, one SNDMIXVOICE per voice) and the MIX_ functions the platform
/// driver (sdriver.cpp) calls.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name is in the
/// Skate 2 PDB's file lists (rwaudiocore 4.04.00 source\9\mix\smixer.h, next to smixapi.h, which may have held the
/// MIX_ prototypes: UNPROVEN); the layouts are the Skate 2 PDB's, checked against 3.02.00 code where noted.

#ifndef SMIXER_H
#define SMIXER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fxheader.h"
#include "sfiltmisc.h"
#include "sfstrtch.h"
#include "sunpack.h"

/// Columns of sndmix's unpack filter tables (filterunpackinit, filterunpacksize; see MIX_playinit).
enum
{
    kUnpackColumnOneShot = 0, ///< Column of one-shot play.
    kUnpackColumnLooped = 1,  ///< Column of looped play.
    kUnpackColumnPacket = 2   ///< Column of streamed (packet) play.
};

struct HPFSTATE;
struct LPFRCSTATE;
struct RSFSTATE;
struct SNDFILTERDEF;

// SNDMIXFXSTATE (sndfx) and MIX_createFxglobals/MIX_destroyFxglobals moved to fxheader.h (strip92). UNPACKINITPARAMS,
// mixc, decode16x87 and MIXI_interpolatemix moved to sunpack.h, the unpack inits to the sup*.h headers (strip67);
// SFILTERNODE to sfiltmisc.h, TIMESTRETCHSTATE to sfstrtch.h (strip64).

/// Configuration of the mixer (MIX_create): output sample rate, the callback for a voice that ran out of data,
/// and the input/output channel counts. Layout of the Skate 2 PDB (12 bytes).
struct MIXCONFIG
{
    int outputrate;
    void (*chanovercallback)(int);
    unsigned char inputchannels;
    unsigned char outputchannels;
    unsigned char outputinterleaved;
};

/// Mixer state of one voice (sndmix.smv): dry and wet bus gains (previous and target, ramped by the mixer;
/// gainchanged flags a new target), the voice's filter chain with its unpacker, and the time-stretch, resample,
/// low-pass and high-pass filter states. Layout of the Skate 2 PDB (92 bytes); 3.02.00 code uses the 92-byte stride
/// and gainchanged, drybusgain, wetbusgain, filterhead, unpackgetframe, pups, ptss and prss at these offsets.
struct SNDMIXVOICE
{
    char status;
    signed char gainchanged;
    short pad;
    float drybusgainprev[6];
    float drybusgain[6];
    float *wetbusgainprev;
    float *wetbusgain;
    float lastmixed;
    SFILTERNODE *filterhead;
    int (*unpackgetframe)(void *);
    void *pups;
    TIMESTRETCHSTATE *ptss;
    RSFSTATE *prss;
    LPFRCSTATE *plps;
    HPFSTATE *phps;
};

/// Global state of the mixer (sndmix, 272 bytes as in the Skate 1 map): the configuration, resample quality, the
/// effect hooks, the unpack filters per format, the temporary and mix buffers, and the voices. Layout of the
/// Skate 2 PDB; 3.02.00 code reads resamplequality (+0xC) and smv (+0x104) at these offsets.
struct SNDMIXSTATE
{
    MIXCONFIG mc;
    unsigned char resamplequality;
    char pad[3];
    void (*fxadd)(int);
    int *wetbusactive;
    void (*filterunpackinit[6][3])(void *, UNPACKINITPARAMS *);
    int filterunpacksize[6][3];
    float *punalignedtempbuf[2];
    float *ptempbuf[2];
    float *punalignedmixbuf[6];
    float *pmixbuf[6];
    float stoppedvoiceaccdry[6];
    float *stoppedvoiceaccwet;
    SNDMIXVOICE *smv;
    void (*mix)(int, float, void *, void *);
    void (*decode16)(int, short *, float *);
};

/// The mixer's state. Its symbol in the binary is the plain C name (Skate 1 map: `sndmix`).
extern "C" SNDMIXSTATE sndmix;

// Mixer functions (smixer.cpp, smixptch.cpp, smixlowp.cpp, smixhip.cpp, sfxrevc.cpp, sfrsf.cpp); parameter names
// of the Skate 2 PDB where it has the function.
void MIX_create(MIXCONFIG *pConfig);
void MIX_destroy();
void MIX_reset();
void MIX_audio(void *pOutput[], int numFrames);
void MIX_audioslice(void *pOutput[], int numFrames);
void MIXI_stop(int voice);
void MIXI_interpolateto0(float *pLevel, float *pDst);
int SNDMIXI_volramp(SNDMIXVOICE *pVoice);
void *SNDI_New(unsigned int size);
void SNDI_Delete(void *pMemory);
void MIX_playinit(int voice, int samplerep, int playtype, void *psample, void *ploopstart, void *ptsdata, int numchan,
                  int totalframes, int sustainstart, int sustainend, int platformver, int requester);
void MIX_play(int voice);
void MIX_stop(int voice);
int MIX_getframe(int voice);
void MIX_setresamplequality(int quality);
void MIX_filteradd(int voice, int requester, SNDFILTERDEF *pFilterDef);
void MIX_filterremove(int voice, int filterId);
void SNDMIX_setdrygain(int voice, int output, float gain);
void SNDMIX_setwetgain(int voice, int bus, float gain);
void MIX_setpitch(int voice, int pitchmult);
void MIX_settimemult(int voice, int timemult);
void MIX_setlowpass(int voice, float leakage);
void MIX_sethighpass(int voice, int cutofffreq);
void *MIX_initreverb(int sampleRate, int busId, void *pCustom);
void MIX_restorereverb(int busId, void *pInstance);
void MIX_setFxOutputLevel(int output, float level, void *pInstance);

#endif // SMIXER_H
