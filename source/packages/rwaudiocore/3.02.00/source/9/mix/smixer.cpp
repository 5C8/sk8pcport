// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 software mixer: creates the mixer buffers and voice states, starts and stops voices (their filter
/// chains: unpacker, time stretch, user filters), and mixes all playing voices into the output and effect buses in
/// slices of up to 512 frames, ramping gain changes over 16 frames.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and the function names are the Skate 2 PDB's (smixer.cpp); the definition order merges the
/// binary's four emission runs with the Skate 2 line numbers (MIX_setresamplequality, MIX_reset, MIXI_stop and
/// the gain setters UNPROVEN within it). The four static time-stretch helpers that follow MIX_getframe in the
/// binary belong to stretch.cpp (their only callers).

#include <string.h>
#include "rw/audio/core/system.h"
#include "snd/sfilter.h"
#include "../cmn/sndcmn.h"
#include "../extern/coda/include/coda.h"
#include "smixer.h"
#include "supf.h"
#include "suplf.h"
#include "suppf.h"
#include "supxaf.h"
#include "supxalf.h"
#include "supxapf.h"
#include "supmtf.h"
#include "supmtlf.h"
#include "supmtpf.h"

enum
{
    /// Frames a gain change is ramped over (MIXI_interpolatemix, SNDMIXI_volramp).
    kRampFrames = 16,
    /// Frames MIX_audio mixes per slice.
    kSliceFrames = 512,
};

/// SNDMIXVOICE::status values.
enum
{
    kMixVoiceStopped = 0,
    kMixVoiceReady = 1,     ///< MIX_playinit set the voice up.
    kMixVoicePlaying = 2,
};

/// SFILTERNODE::priority of the unpack filter MIX_playinit adds (kTimeStretchPriority: sfstrtch.h).
enum
{
    kUnpackPriority = 240,
};

/// Scale from the mixer's 16-bit sample range to the output's -1..1 (the binary's constant, not exactly 1/32768).
static const float kOutputScale = 0.0000305f;

// Skate 1 map: sndmix (BB_runtime.rwaudiocore.obj), C linkage (see smixer.h).
SNDMIXSTATE sndmix;

/**
  \brief Fades a stopped voice's last level to 0 over kRampFrames frames into a buffer, then clears the level.
  \param pLevel  The level (the summed last sample times gain of the voices stopped since the last slice).
  \param pDst    The buffer it is mixed into.
*/
// 0x8313C270
void MIXI_interpolateto0(float *pLevel, float *pDst)
{
    pDst[0] += *pLevel * (16.0f / 17.0f);
    pDst[1] += *pLevel * (15.0f / 17.0f);
    pDst[2] += *pLevel * (14.0f / 17.0f);
    pDst[3] += *pLevel * (13.0f / 17.0f);
    pDst[4] += *pLevel * (12.0f / 17.0f);
    pDst[5] += *pLevel * (11.0f / 17.0f);
    pDst[6] += *pLevel * (10.0f / 17.0f);
    pDst[7] += *pLevel * (9.0f / 17.0f);
    pDst[8] += *pLevel * (8.0f / 17.0f);
    pDst[9] += *pLevel * (7.0f / 17.0f);
    pDst[10] += *pLevel * (6.0f / 17.0f);
    pDst[11] += *pLevel * (5.0f / 17.0f);
    pDst[12] += *pLevel * (4.0f / 17.0f);
    pDst[13] += *pLevel * (3.0f / 17.0f);
    pDst[14] += *pLevel * (2.0f / 17.0f);
    pDst[15] += *pLevel * (1.0f / 17.0f);
    *pLevel = 0.0f;
}

/**
  \brief Mixes kRampFrames frames of a source into a buffer with the gain ramping from prevGain towards gain.
  \param prevGain  Gain before the change.
  \param gain      Gain after the change.
  \param pSrc      The source frames.
  \param pDst      The buffer.
*/
// 0x8313C408
extern "C" void MIXI_interpolatemix(float prevGain, float gain, float *pSrc, float *pDst)
{
    float step = (gain - prevGain) * (1.0f / 17.0f);
    pDst[0] += (step + prevGain) * pSrc[0];
    pDst[1] += (step * 2.0f + prevGain) * pSrc[1];
    pDst[2] += (step * 3.0f + prevGain) * pSrc[2];
    pDst[3] += (step * 4.0f + prevGain) * pSrc[3];
    pDst[4] += (step * 5.0f + prevGain) * pSrc[4];
    pDst[5] += (step * 6.0f + prevGain) * pSrc[5];
    pDst[6] += (step * 7.0f + prevGain) * pSrc[6];
    pDst[7] += (step * 8.0f + prevGain) * pSrc[7];
    pDst[8] += (step * 9.0f + prevGain) * pSrc[8];
    pDst[9] += (step * 10.0f + prevGain) * pSrc[9];
    pDst[10] += (step * 11.0f + prevGain) * pSrc[10];
    pDst[11] += (step * 12.0f + prevGain) * pSrc[11];
    pDst[12] += (step * 13.0f + prevGain) * pSrc[12];
    pDst[13] += (step * 14.0f + prevGain) * pSrc[13];
    pDst[14] += (step * 15.0f + prevGain) * pSrc[14];
    pDst[15] += (step * 16.0f + prevGain) * pSrc[15];
}

/**
  \brief Applies a voice's new gains: decodes kRampFrames frames and mixes them into every bus whose gain changed
  with a ramp (the others at their gain), then makes the new gains current.
  \param pVoice  The voice.
  \return        kRampFrames, or 0 when the voice produced no frames (the gains are then taken over directly).
*/
// 0x8313C5F8
int SNDMIXI_volramp(SNDMIXVOICE *pVoice)
{
    int frames = pVoice->filterhead->filterfn(pVoice->filterhead, kRampFrames, sndmix.ptempbuf[0], sndmix.ptempbuf[1], 0);
    if (frames <= 0)
    {
        for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
        {
            pVoice->wetbusgainprev[bus] = pVoice->wetbusgain[bus];
        }
        for (int output = 0; output < sndmix.mc.outputchannels; ++output)
        {
            pVoice->drybusgainprev[output] = pVoice->drybusgain[output];
        }
        return 0;
    }

    // Kept as the binary does: the ramp assumes the voice produced all kRampFrames frames.
    pVoice->lastmixed = sndmix.ptempbuf[1][kRampFrames - 1];

    for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
    {
        if (sndmix.wetbusactive[bus])
        {
            float prevGain = pVoice->wetbusgainprev[bus];
            float gain = pVoice->wetbusgain[bus];
            if (prevGain != gain)
            {
                MIXI_interpolatemix(prevGain, gain, sndmix.ptempbuf[1], sndfx.inbuf[bus]);
                pVoice->wetbusgainprev[bus] = pVoice->wetbusgain[bus];
            }
            else if (gain != 0.0f)
            {
                sndmix.mix(kRampFrames, gain, sndmix.ptempbuf[1], sndfx.inbuf[bus]);
            }
        }
    }

    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        if (pVoice->drybusgainprev[output] != pVoice->drybusgain[output])
        {
            MIXI_interpolatemix(pVoice->drybusgainprev[output], pVoice->drybusgain[output], sndmix.ptempbuf[1], sndmix.pmixbuf[output]);
            pVoice->drybusgainprev[output] = pVoice->drybusgain[output];
        }
        else if (pVoice->drybusgain[output] != 0.0f)
        {
            sndmix.mix(kRampFrames, pVoice->drybusgain[output], sndmix.ptempbuf[1], sndmix.pmixbuf[output]);
        }
    }
    return kRampFrames;
}

/**
  \brief Sets the resample quality of the mixer's sample rate converters.
  \param quality  The quality.
*/
// 0x8313C800
void MIX_setresamplequality(int quality)
{
    sndmix.resamplequality = static_cast<unsigned char>(quality);
}

/**
  \brief Allocates memory for the CODA decoders (Snd::CODANew).
  \param size  Bytes to allocate.
  \return      The memory.
*/
// 0x8316A888
void *SNDI_New(unsigned int size)
{
    return rw::audio::core::System::GetInstance()->Alloc(size, "New Dummy ID");
}

/**
  \brief Frees memory of the CODA decoders (Snd::CODADelete).
  \param pMemory  The memory.
*/
// 0x8316A8C0
void SNDI_Delete(void *pMemory)
{
    rw::audio::core::System::GetInstance()->Free(pMemory);
}

/**
  \brief Creates the mixer: sets the CODA hooks, takes the configuration, creates the effect buses, allocates the
  temporary and output buffers and the voice states (each voice's wet gains follow the voice array), and sets the
  unpack filters per sample representation and play type.
  \param pConfig  The configuration.
*/
// 0x83194830
void MIX_create(MIXCONFIG *pConfig)
{
    Snd::CODANew = SNDI_New;
    Snd::CODADelete = SNDI_Delete;
    Snd::Coda::gpMemCpy = Snd9::Util::MemCpy;
    sndmix.mc = *pConfig;

    SNDSYS_entercritical();
    MIX_createFxglobals();
    for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
    {
        sndmix.wetbusactive[bus] = 0;
    }

    // Temporary buffers: aligned to 64 bytes 8 bytes into the allocation.
    for (int i = 0; i < 2; ++i)
    {
        sndmix.punalignedtempbuf[i] = static_cast<float *>(SNDMEMI_alloc("Mixer Ping Pong Temp Buf", 8380));
        sndmix.ptempbuf[i] = reinterpret_cast<float *>((reinterpret_cast<unsigned int>(sndmix.punalignedtempbuf[i]) + 71) & ~63u);
    }
    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        sndmix.punalignedmixbuf[output] = static_cast<float *>(SNDMEMI_alloc("Mixer Output Buffer", 2112));
        sndmix.pmixbuf[output] = reinterpret_cast<float *>((reinterpret_cast<unsigned int>(sndmix.punalignedmixbuf[output]) + 63) & ~63u);
    }

    if (sndmix.mc.inputchannels)
    {
        sndmix.smv = static_cast<SNDMIXVOICE *>(SNDMEMI_alloc("Mixer Voice State",
            (sizeof(SNDMIXVOICE) + 2 * Snd9::gMaxFxBuses * sizeof(float)) * sndmix.mc.inputchannels));
        memset(sndmix.smv, 0, (sizeof(SNDMIXVOICE) + 2 * Snd9::gMaxFxBuses * sizeof(float)) * sndmix.mc.inputchannels);

        float *pWetGains = reinterpret_cast<float *>(sndmix.smv + sndmix.mc.inputchannels);
        for (int voice = 0; voice < sndmix.mc.inputchannels; ++voice)
        {
            sndmix.smv[voice].wetbusgainprev = pWetGains;
            pWetGains += Snd9::gMaxFxBuses;
            sndmix.smv[voice].wetbusgain = pWetGains;
            pWetGains += Snd9::gMaxFxBuses;
        }
    }
    SNDSYS_leavecritical();

    // Unpack filters per sample representation (row, see MIX_playinit) and play type (column: one shot, looped,
    // streamed); with the sizes of the unpackers' states.
    sndmix.filterunpackinit[0][0] = SFILTER_unpackfinit;
    sndmix.filterunpacksize[0][0] = sizeof(UNPACKFSTATE);
    sndmix.filterunpackinit[0][1] = SFILTER_unpacklfinit;
    sndmix.filterunpacksize[0][1] = sizeof(UNPACKLFSTATE);
    sndmix.filterunpackinit[0][2] = SFILTER_unpackpfinit;
    sndmix.filterunpacksize[0][2] = sizeof(UNPACKPFSTATE);
    sndmix.filterunpackinit[1][0] = SFILTER_unpackxafinit;
    sndmix.filterunpacksize[1][0] = sizeof(UNPACKXAFSTATE);
    sndmix.filterunpackinit[1][1] = SFILTER_unpackxalfinit;
    sndmix.filterunpacksize[1][1] = sizeof(UNPACKXALFSTATE);
    sndmix.filterunpackinit[1][2] = SFILTER_unpackxapfinit;
    sndmix.filterunpacksize[1][2] = sizeof(UNPACKXAPFSTATE);
    sndmix.filterunpackinit[2][0] = SFILTER_unpackmtfinit;
    sndmix.filterunpacksize[2][0] = sizeof(UNPACKMTFSTATE);
    sndmix.filterunpackinit[2][1] = SFILTER_unpackmtlfinit;
    sndmix.filterunpacksize[2][1] = sizeof(UNPACKMTLFSTATE);
    sndmix.filterunpackinit[2][2] = SFILTER_unpackmtpfinit;
    sndmix.filterunpacksize[2][2] = sizeof(UNPACKMTPFSTATE);
    sndmix.filterunpackinit[3][0] = SFILTER_unpackmtfinit;
    sndmix.filterunpacksize[3][0] = sizeof(UNPACKMTFSTATE);
    sndmix.filterunpackinit[3][1] = SFILTER_unpackmtlfinit;
    sndmix.filterunpacksize[3][1] = sizeof(UNPACKMTLFSTATE);
    sndmix.filterunpackinit[3][2] = SFILTER_unpackmtpfinit;
    sndmix.filterunpacksize[3][2] = sizeof(UNPACKMTPFSTATE);
    sndmix.decode16 = decode16x87;
    sndmix.mix = mixc;

    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        memset(sndmix.pmixbuf[output], 0, kSliceFrames * sizeof(float));
    }
}

/**
  \brief Destroys the mixer: the effect buses, the voice states and the buffers.
*/
// 0x8316A8E8
void MIX_destroy()
{
    SNDSYS_entercritical();
    MIX_destroyFxglobals();
    if (sndmix.smv)
    {
        SNDMEMI_free(sndmix.smv);
        sndmix.smv = 0;
    }
    for (int i = 0; i < 2; ++i)
    {
        if (sndmix.punalignedtempbuf[i])
        {
            SNDMEMI_free(sndmix.punalignedtempbuf[i]);
            sndmix.punalignedtempbuf[i] = 0;
        }
    }
    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        if (sndmix.punalignedmixbuf[output])
        {
            SNDMEMI_free(sndmix.punalignedmixbuf[output]);
            sndmix.punalignedmixbuf[output] = 0;
        }
    }
    SNDSYS_leavecritical();
}

/**
  \brief Restores the default (C) sample conversion and mix functions.
*/
// 0x8316AA30
void MIX_reset()
{
    sndmix.decode16 = decode16x87;
    sndmix.mix = mixc;
}

/**
  \brief Sets up a voice to play a sample: its unpack (decoder) filter, chosen by sample representation and play
  type, and a time-stretch filter when the sample has side band data. MIX_play starts it.
  \param voice         The voice.
  \param samplerep     Sample representation of the data.
  \param playtype      0 streamed, 1 one shot or looped (a sustain end makes it looped).
  \param psample       The sample data.
  \param ploopstart    Loop start in the data.
  \param ptsdata       Time-stretch side band data, or NULL.
  \param numchan       Channels of the data.
  \param totalframes   Frames of the sample.
  \param sustainstart  Sustain loop start frame.
  \param sustainend    Sustain loop end frame.
  \param platformver   Platform version of the data.
  \param requester     Requester recorded in the filters.
*/
// 0x8317D360
void MIX_playinit(int voice, int samplerep, int playtype, void *psample, void *ploopstart, void *ptsdata, int numchan,
                  int totalframes, int sustainstart, int sustainend, int platformver, int requester)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];
    UNPACKINITPARAMS params;
    int row = -1;
    int column = 0;

    pVoice->prss = 0;
    pVoice->plps = 0;
    pVoice->phps = 0;
    pVoice->filterhead = 0;
    pVoice->pups = 0;
    pVoice->ptss = 0;
    params.unpackgetframe = 0;

    // Unpack filter row per sample representation.
    if (samplerep == 7)
        row = 0;
    else if (samplerep == 10)
        row = 1;
    else if (samplerep == 4)
        row = 2;
    else if (samplerep == 22)
        row = 3;
    else if (samplerep == 16)
        row = 4;
    else if (samplerep == 23)
        row = 5;

    if (playtype == 1)
    {
        if (sustainend > 0)
            column = 1;
    }
    else if (playtype == 0)
    {
        column = 2;
    }

    if (sndmix.filterunpackinit[row][column])
    {
        pVoice->pups = SNDMEMI_alloc("Mixer Decoder Instance Data", sndmix.filterunpacksize[row][column]);
        params.platformver = platformver;
        params.psample = psample;
        params.ploopstart = ploopstart;
        params.numchan = numchan;
        params.totalframes = totalframes;
        params.sustainstart = sustainstart;
        params.sustainend = sustainend;
        params.voice = voice;
        params.cpu = sndgs.cputypes;
        static_cast<SFILTERNODE *>(pVoice->pups)->restorefn = 0;
        static_cast<SFILTERNODE *>(pVoice->pups)->priority = kUnpackPriority;
        static_cast<SFILTERNODE *>(pVoice->pups)->requester = static_cast<unsigned char>(requester);
        sndmix.filterunpackinit[row][column](pVoice->pups, &params);
        pVoice->unpackgetframe = params.unpackgetframe;
        SFILTER_add(&pVoice->filterhead, static_cast<SFILTERNODE *>(pVoice->pups));
    }

    if (ptsdata)
    {
        // A streamed voice's time stretch gets no voice.
        if (playtype != 0)
            voice = -1;
        pVoice->ptss = static_cast<TIMESTRETCHSTATE *>(SNDMEMI_alloc("Mixer Time Stretch Instance Data", 6196));
        reinterpret_cast<SFILTERNODE *>(pVoice->ptss)->restorefn = 0;
        reinterpret_cast<SFILTERNODE *>(pVoice->ptss)->priority = kTimeStretchPriority;
        reinterpret_cast<SFILTERNODE *>(pVoice->ptss)->requester = static_cast<unsigned char>(requester);
        SFILTER_timestretchinit(pVoice->ptss, static_cast<unsigned char *>(ptsdata), voice);
        SFILTER_add(&pVoice->filterhead, reinterpret_cast<SFILTERNODE *>(pVoice->ptss));
    }
    pVoice->status = kMixVoiceReady;
}

/**
  \brief Stops a voice that ran out of data and reports it through the configuration's channel-over callback.
  \param voice  The voice.
*/
// 0x8317D5B8
void MIXI_stop(int voice)
{
    MIX_stop(voice);
    sndmix.mc.chanovercallback(voice);
}

/**
  \brief Starts a voice set up by MIX_playinit; its gains start at their targets.
  \param voice  The voice.
*/
// 0x8313C810
void MIX_play(int voice)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];
    pVoice->lastmixed = 0.0f;
    pVoice->gainchanged = 0;
    for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
    {
        pVoice->wetbusgainprev[bus] = pVoice->wetbusgain[bus];
    }
    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        pVoice->drybusgainprev[output] = pVoice->drybusgain[output];
    }
    pVoice->status = kMixVoicePlaying;
}

/**
  \brief Sets a voice's target gain to one output; the mixer ramps to it.
  \param voice   The voice.
  \param output  The output channel.
  \param gain    The gain.
*/
// 0x8313C8B0
void SNDMIX_setdrygain(int voice, int output, float gain)
{
    sndmix.smv[voice].drybusgain[output] = gain;
    sndmix.smv[voice].gainchanged = 1;
}

/**
  \brief Sets a voice's target gain to one effect bus; the mixer ramps to it.
  \param voice  The voice.
  \param bus    The effect bus.
  \param gain   The gain.
*/
// 0x8313C8E8
void SNDMIX_setwetgain(int voice, int bus, float gain)
{
    sndmix.smv[voice].wetbusgain[bus] = gain;
    sndmix.smv[voice].gainchanged = 1;
}

/**
  \brief Reads a voice's play position from its unpacker.
  \param voice  The voice.
  \return       The frame, -1 without an unpacker.
*/
// 0x8313C920
int MIX_getframe(int voice)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];
    if (pVoice->unpackgetframe)
    {
        return pVoice->unpackgetframe(pVoice->pups);
    }
    return -1;
}

/**
  \brief Stops a voice: its last sample times its gains goes to the stopped-voice levels (faded out by the next
  slices), and its filters are restored and freed.
  \param voice  The voice.
*/
// 0x8316AA58
void MIX_stop(int voice)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];
    for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
    {
        sndmix.stoppedvoiceaccwet[bus] += pVoice->wetbusgainprev[bus] * pVoice->lastmixed;
    }
    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        sndmix.stoppedvoiceaccdry[output] += pVoice->drybusgainprev[output] * pVoice->lastmixed;
    }

    // The binary expects at least one filter (no NULL test before the first).
    do
    {
        if (pVoice->filterhead->restorefn)
        {
            pVoice->filterhead->restorefn(pVoice->filterhead);
        }
        SFILTERNODE *pNext = pVoice->filterhead->pfnnext;
        SNDMEMI_free(pVoice->filterhead);
        pVoice->filterhead = pNext;
    } while (pVoice->filterhead);
    pVoice->status = kMixVoiceStopped;
}

/**
  \brief Adds a user filter to a voice: allocates its state, lets the definition initialise it and inserts it.
  \param voice       The voice.
  \param requester   Passed to the filter's init.
  \param pFilterDef  The filter definition.
*/
// 0x8316AB68
void MIX_filteradd(int voice, int requester, SNDFILTERDEF *pFilterDef)
{
    SNDMIXVOICE *pVoice = &sndmix.smv[voice];
    SFILTERNODE *pNode = static_cast<SFILTERNODE *>(SNDMEMI_alloc("User Provided Filter State", pFilterDef->statesize));
    pFilterDef->filterinit(pNode, pFilterDef->id, requester);
    pNode->priority = static_cast<unsigned short>(pFilterDef->priority);
    pNode->filterfn = pFilterDef->filter;
    pNode->restorefn = pFilterDef->filterrestore;
    pNode->requester = 0;
    SFILTER_add(&pVoice->filterhead, pNode);
}

/**
  \brief Removes a user filter from a voice, found by its priority, and frees it.
  \param voice     The voice.
  \param filterId  Priority of the filter.
*/
// 0x8316AC18
void MIX_filterremove(int voice, int filterId)
{
    SFILTERNODE **ppHead = &sndmix.smv[voice].filterhead;
    SFILTERNODE *pNode = *ppHead;
    do
    {
        if (pNode->priority == filterId)
        {
            if (pNode->restorefn)
            {
                pNode->restorefn(pNode);
            }
            SFILTER_remove(ppHead, pNode);
            SNDMEMI_free(pNode);
            return;
        }
        pNode = pNode->pfnnext;
    } while (pNode);
}

/**
  \brief Mixes one slice: fades out the levels of voices stopped since the last slice, mixes every playing voice
  (ramping changed gains first) into the output and effect buses, runs the effects and copies the scaled output.
  \param pOutput    One buffer per output channel.
  \param numFrames  Frames to mix (at most kSliceFrames).
*/
// 0x8317D600
void MIX_audioslice(void *pOutput[], int numFrames)
{
    for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
    {
        if (sndmix.wetbusactive[bus] && sndmix.stoppedvoiceaccwet[bus] != 0.0f)
        {
            MIXI_interpolateto0(&sndmix.stoppedvoiceaccwet[bus], sndfx.inbuf[bus]);
        }
    }
    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        memset(sndmix.pmixbuf[output], 0, numFrames * sizeof(float));
        if (sndmix.stoppedvoiceaccdry[output] != 0.0f)
        {
            MIXI_interpolateto0(&sndmix.stoppedvoiceaccdry[output], sndmix.pmixbuf[output]);
        }
    }

    for (int voice = 0; voice < sndmix.mc.inputchannels; ++voice)
    {
        SNDMIXVOICE *pVoice = &sndmix.smv[voice];
        if (pVoice->status != kMixVoicePlaying)
        {
            continue;
        }

        int rampFrames;
        int framesWanted;
        if (pVoice->gainchanged)
        {
            rampFrames = SNDMIXI_volramp(pVoice);
            pVoice->gainchanged = 0;
            framesWanted = numFrames - rampFrames;
        }
        else
        {
            rampFrames = 0;
            framesWanted = numFrames;
        }
        if (!framesWanted)
        {
            continue;
        }

        int frames = pVoice->filterhead->filterfn(pVoice->filterhead, framesWanted, sndmix.ptempbuf[0], sndmix.ptempbuf[1], 0);
        if (frames < 0)
        {
            // The voice ran out of data.
            MIXI_stop(voice);
        }
        else if (frames)
        {
            pVoice->lastmixed = sndmix.ptempbuf[1][frames - 1];
            for (int output = 0; output < sndmix.mc.outputchannels; ++output)
            {
                if (pVoice->drybusgain[output] != 0.0f)
                {
                    sndmix.mix(frames, pVoice->drybusgain[output], sndmix.ptempbuf[1], sndmix.pmixbuf[output] + rampFrames);
                }
            }
            for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
            {
                if (sndmix.wetbusactive[bus] && pVoice->wetbusgain[bus] != 0.0f)
                {
                    sndmix.mix(frames, pVoice->wetbusgain[bus], sndmix.ptempbuf[1], sndfx.inbuf[bus] + rampFrames);
                    sndfx.timeout = 0;
                }
            }
        }
    }

    if (sndmix.fxadd)
    {
        sndmix.fxadd(numFrames);
    }

    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        memcpy(pOutput[output], sndmix.pmixbuf[output], numFrames * sizeof(float));
    }
    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        float *pSamples = static_cast<float *>(pOutput[output]);
        for (int frame = 0; frame < numFrames; ++frame)
        {
            *pSamples++ *= kOutputScale;
        }
    }
}

/**
  \brief Mixes a block into the output buffers, in slices of kSliceFrames frames.
  \param pOutput    One buffer per output channel.
  \param numFrames  Frames to mix.
*/
// 0x8317D9B0
void MIX_audio(void *pOutput[], int numFrames)
{
    void *pSlice[6];
    for (int output = 0; output < sndmix.mc.outputchannels; ++output)
    {
        pSlice[output] = pOutput[output];
    }

    for (; numFrames > 0; numFrames -= kSliceFrames)
    {
        MIX_audioslice(pSlice, numFrames > kSliceFrames ? kSliceFrames : numFrames);
        for (int output = 0; output < sndmix.mc.outputchannels; ++output)
        {
            pSlice[output] = static_cast<float *>(pSlice[output]) + kSliceFrames;
        }
    }
}
