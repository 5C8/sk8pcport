// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 software effects ("reverb"): each effect bus runs a graph of mixer filters, set up from an effect
/// description, over the frames the voices sent to the bus and mixes its outputs into the mix buffers.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// MIX_createFxglobals and MIX_destroyFxglobals are in the Skate 2 sfxrevc.cpp (lines 574 and 593, after about 570
/// lines of tables and effect code). SNDMIXI_modlapifxadd, SNDMIXI_restorefx2 and SNDMIXI_initfx (only callers in
/// this file), MIX_initreverb and MIX_restorereverb sit around them in the bulk unit's later filter run;
/// MIX_getwetbuffer, remap and MIX_setFxOutputLevel after sfupealayer3l.cpp's code in the first filter run, both
/// places fitting the ALPHA order (UNPROVEN; the order of the two runs within the file too). The globals are this
/// object's in the Skate 1 map; their order follows the binary's data. Names of locals and of the static are
/// reconstructions.

#include <string.h>
#include "rw/audio/core/system.h"
#include "../cmn/sndcmn.h"
#include "fxheader.h"
#include "smixer.h"
#include "sfamplf.h"
#include "sfbpffir8.h"
#include "sfecho.h"
#include "sfhpffir8.h"
#include "sflpf.h"
#include "sflpffir8.h"
#include "sfmixer.h"
#include "sfreson.h"
#include "sfsplit.h"
#include "sfsrc.h"

/// MIXFXFILTERMOD::type: the filter a record sets up.
enum
{
    kFxFilterSource = 0,        ///< SRCSTATE: the bus's send buffer (one per graph).
    kFxFilterLowPassRC = 1,     ///< LPFRCSTATE: params[1] cut-off, params[2] gain.
    kFxFilterLowPassFIR = 2,    ///< LPFSTATE: params[0] cut-off.
    kFxFilterHighPassFIR = 3,   ///< HPFSTATE: params[0] cut-off.
    kFxFilterBandPassFIR = 4,   ///< BPFSTATE: params[1], params[2] band.
    kFxFilterResonance = 5,     ///< RESONSTATE: params[0] frequency, params[1] band width, params[2] gain.
    kFxFilterAmplifier = 6,     ///< AMPLFSTATE: params[0] gain.
    kFxFilterEcho = 7,          ///< ECHOSTATE: params[0] delay, params[1] feedback.
    kFxFilterMixer = 8,         ///< MIXERSTATE.
    kFxFilterSplitter = 9,      ///< SPLITSTATE (drives two outputs).
    kFxFilterTypes = 10
};

enum
{
    /// Output channels of the largest configuration (5.1).
    kFxMaxOutputs = 6,
    /// Frames of an effect bus's send buffer (one mixer slice).
    kFxSendBufferFrames = 512,
    /// Slices after a voice last fed the effects (sndfx.timeout) after which they stop running; also the state
    /// MIX_initreverb leaves them in.
    kFxTimeout = 3000,
    /// Frames a change of output level is ramped over (MIXI_interpolatemix).
    kFxRampFrames = 16
};

// Skate 1 map: sndfx (BB_runtime.rwaudiocore.obj), C linkage (see fxheader.h).
SNDMIXFXSTATE sndfx;

/// For an effect description configuration (outputs - 1), the mixer's output count - 1 and an effect output (0-based):
/// the further mix buffers the output is copied to, -1 for none. Dumped from the binary (0x84476248).
signed char tablecopyto[6][6][6][6] = {
    {
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1,  2, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1,  2,  3, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1,  2,  3,  4, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1,  2,  3,  4,  5, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
    },
    {
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, {  3, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1,  2, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          {  4, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1,  2, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          {  4, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
    },
    {
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, {  3, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, {  2, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          {  4, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, {  2, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          {  4, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
    },
    {
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { {  1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
    },
    {
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
    },
    {
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
        { { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 },
          { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1, -1 } },
    },
};

/// For a configuration (outputs - 1), the mixer's output count - 1 and a filter record's output (1-based) - 1: the
/// entry of BUSNODE_INSTANCE::phead driving it (remap). Dumped from the binary (0x84476758).
unsigned char mapchannel[6][6][6] = {
    { {  1,  0,  0,  0,  0,  0 }, {  1,  0,  0,  0,  0,  0 }, {  1,  0,  0,  0,  0,  0 },
      {  1,  0,  0,  0,  0,  0 }, {  1,  0,  0,  0,  0,  0 }, {  1,  0,  0,  0,  0,  0 } },
    { {  0,  0,  0,  0,  0,  0 }, {  1,  2,  0,  0,  0,  0 }, {  1,  3,  0,  0,  0,  0 },
      {  1,  3,  0,  0,  0,  0 }, {  1,  4,  0,  0,  0,  0 }, {  1,  4,  0,  0,  0,  0 } },
    { {  0,  0,  0,  0,  0,  0 }, {  0,  0,  0,  0,  0,  0 }, {  1,  2,  3,  0,  0,  0 },
      {  1,  0,  3,  0,  0,  0 }, {  2,  1,  4,  0,  0,  0 }, {  2,  1,  4,  0,  0,  0 } },
    { {  0,  0,  0,  0,  0,  0 }, {  0,  0,  0,  0,  0,  0 }, {  0,  0,  0,  0,  0,  0 },
      {  1,  2,  3,  4,  0,  0 }, {  1,  3,  4,  5,  0,  0 }, {  1,  3,  4,  5,  0,  0 } },
    { {  0,  0,  0,  0,  0,  0 }, {  0,  0,  0,  0,  0,  0 }, {  0,  0,  0,  0,  0,  0 },
      {  0,  0,  0,  0,  0,  0 }, {  1,  2,  3,  4,  5,  0 }, {  1,  2,  3,  4,  5,  0 } },
    { {  0,  0,  0,  0,  0,  0 }, {  0,  0,  0,  0,  0,  0 }, {  0,  0,  0,  0,  0,  0 },
      {  0,  0,  0,  0,  0,  0 }, {  0,  0,  0,  0,  0,  0 }, {  1,  2,  3,  4,  5,  6 } },
};

/// Size of each filter type's state (kFxFilter*).
int filtersizetable[kFxFilterTypes] = {
    sizeof(SRCSTATE),   sizeof(LPFRCSTATE), sizeof(LPFSTATE), sizeof(HPFSTATE),   sizeof(BPFSTATE),
    sizeof(RESONSTATE), sizeof(AMPLFSTATE), sizeof(ECHOSTATE), sizeof(MIXERSTATE), sizeof(SPLITSTATE),
};

/// Size of each filter type's MIXFXFILTERMOD record in an effect description (kFxFilter*).
int filtermodsizetable[kFxFilterTypes] = { 4, 8, 4, 4, 8, 8, 4, 8, 4, 4 };

/// The effect instances of each bus (Snd9::gMaxFxBuses lists, MIX_createFxglobals).
CListStack *fxBusesLinkList;

/// The connections and filter records of the effect description MIX_initreverb is setting up (SNDMIXI_initfx).
MIXFXCONNECTION *conlist;
MIXFXFILTERMOD *modlist;

/// Non-zero between MIX_createFxglobals and MIX_destroyFxglobals.
static int sFxGlobalsCreated;

/**
  \brief The send buffer of an effect bus, which voices mix into.
  \param busId  The bus.
  \return       Its buffer (NULL while the bus has no effect).
*/
// 0x8313C140
void *MIX_getwetbuffer(int busId)
{
    return sndfx.inbuf[busId];
}

/**
  \brief The BUSNODE_INSTANCE::phead entry a filter record's output drives (mapchannel).
  \param srcchannels  Outputs of the effect description configuration in use (1 to 6).
  \param dstchannels  The mixer's output count (1 to 6).
  \param channel      The record's output (1-based).
  \return             The phead entry.
*/
// 0x8313C158
int remap(int srcchannels, int dstchannels, int channel)
{
    return mapchannel[srcchannels - 1][dstchannels - 1][channel - 1];
}

/**
  \brief Runs every effect bus for one slice (sndmix.fxadd): each bus instance's graph pulls the bus's send buffer
         through its filters, and each output is mixed into its mix buffer and the ones tablecopyto adds (ramping
         to new output levels); then the send buffer is cleared. Nothing runs once no voice fed the buses for
         kFxTimeout slices.
  \param frames  Frames in the slice.
*/
// 0x83169588
extern "C" void SNDMIXI_modlapifxadd(int frames)
{
    int outputdone[kFxMaxOutputs] = { 0 };
    float *ptempbuf0 = sndmix.ptempbuf[0];
    float *ptempbuf1 = sndmix.ptempbuf[1];
    if (++sndfx.timeout >= kFxTimeout)
    {
        return;
    }

    for (int bus = 0; bus < Snd9::gMaxFxBuses; bus++)
    {
        if (fxBusesLinkList[bus].IsEmpty())
        {
            continue;
        }

        BUSNODE_INSTANCE *pbus = (BUSNODE_INSTANCE *)fxBusesLinkList[bus].GetHead();
        while (pbus)
        {
            BUSNODE_INSTANCE *pnext = (BUSNODE_INSTANCE *)pbus->ln.GetNext();
            memset(outputdone, 0, sizeof(outputdone));
            if (SNDI_getb(pbus->headerInfo.numfiltersstruct[pbus->validstructoutputs - 1], 4))
            {
                float *pinbuf = sndfx.inbuf[bus];
                SRCSTATE *psrc = (SRCSTATE *)pbus->pfilterlist[pbus->indexToSrcModule];
                psrc->sfn.filterfn = SFILTER_src;
                psrc->sfn.restorefn = 0;
                psrc->pdata = pinbuf;
                for (int output = 0; output < sndmix.mc.outputchannels; output++)
                {
                    if (outputdone[output] || !pbus->phead[output + 1])
                    {
                        continue;
                    }
                    SFILTERNODE *phead = (SFILTERNODE *)pbus->phead[output + 1];

                    phead->filterfn(phead, frames, ptempbuf0, ptempbuf1, output + 1);
                    if (pbus->outputLevelChanged == 1)
                    {
                        MIXI_interpolatemix(pbus->outputLevelcur[output], pbus->outputLevelnew[output], ptempbuf1,
                                            sndmix.pmixbuf[output]);
                        sndmix.mix(frames - kFxRampFrames, pbus->outputLevelnew[output], ptempbuf1 + kFxRampFrames,
                                   sndmix.pmixbuf[output] + kFxRampFrames);
                    }
                    else
                    {
                        sndmix.mix(frames, pbus->outputLevelnew[output], ptempbuf1, sndmix.pmixbuf[output]);
                    }
                    outputdone[output] = 1;

                    // The same frames into the other mix buffers this output covers.
                    signed char *pcopyto =
                        tablecopyto[pbus->validstructoutputs - 1][sndmix.mc.outputchannels - 1][output];
                    for (int i = 0; i < sndmix.mc.outputchannels; pcopyto++, i++)
                    {
                        if (*pcopyto < 0)
                        {
                            continue;
                        }
                        if (pbus->outputLevelChanged == 1)
                        {
                            MIXI_interpolatemix(pbus->outputLevelcur[output], pbus->outputLevelnew[output], ptempbuf1,
                                                sndmix.pmixbuf[*pcopyto]);
                            sndmix.mix(frames - kFxRampFrames, pbus->outputLevelnew[output],
                                       ptempbuf1 + kFxRampFrames, sndmix.pmixbuf[*pcopyto] + kFxRampFrames);
                        }
                        else
                        {
                            // Binary bug, kept: the level of output i, not of this output.
                            sndmix.mix(frames, pbus->outputLevelnew[i], ptempbuf1, sndmix.pmixbuf[*pcopyto]);
                        }
                        outputdone[*pcopyto] = 1;
                    }

                    if (pbus->outputLevelChanged == 1)
                    {
                        pbus->outputLevelcur[output] = pbus->outputLevelnew[output];
                    }
                }
            }
            pbus->outputLevelChanged = 0;
            pbus = pnext;
        }
        memset(sndfx.inbuf[bus], 0, frames * sizeof(float));
    }
}

/**
  \brief Frees an effect instance's filters (each restored first) and filter tables, and clears the bus's send
         buffer. Nothing happens while the bus is not active.
  \param busId  The bus.
  \param pbus   The instance.
*/
// 0x831698E8
void SNDMIXI_restorefx2(int busId, BUSNODE_INSTANCE *pbus)
{
    if (!sndmix.wetbusactive[busId])
    {
        return;
    }

    int numfilters = SNDI_getb(pbus->headerInfo.numfiltersstruct[pbus->lastoutputchannels - 1], 4);
    for (int i = 0; i < numfilters; i++)
    {
        if (pbus->pfilterlist[i]->restorefn)
        {
            pbus->pfilterlist[i]->restorefn(pbus->pfilterlist[i]);
            pbus->pfilterlist[i]->restorefn = 0;
        }
        if (pbus->pfilterlist[i])
        {
            rw::audio::core::System::GetInstance()->Free(pbus->pfilterlist[i]);
            pbus->pfilterlist[i] = 0;
        }
    }
    if (pbus->pfilterlist)
    {
        rw::audio::core::System::GetInstance()->Free(pbus->pfilterlist);
        pbus->pfilterlist = 0;
    }

    for (int output = 0; output < kFxMaxOutputs; output++)
    {
        if (pbus->phead[output])
        {
            pbus->phead[output] = 0;
        }
    }
    if (pbus->phead)
    {
        rw::audio::core::System::GetInstance()->Free(pbus->phead);
        pbus->phead = 0;
    }
    memset(sndfx.inbuf[busId], 0, kFxSendBufferFrames * sizeof(float));
}

/**
  \brief Builds an effect instance's graph from the effect description (modlist, conlist; MIX_initreverb): one
         filter per record, set up with its parameters, the output each drives, then the connections. The effects
         start idle (kFxTimeout) with a clear send buffer and unity output levels.
  \param sampleRate  The mixer's sample rate.
  \param pCustom     The effect description (unused; MIX_initreverb set modlist and conlist from it).
  \param busId       The bus.
  \param pbus        The instance (headerInfo and validstructoutputs set).
*/
// 0x83169AB0
void SNDMIXI_initfx(int sampleRate, void *pCustom, int busId, BUSNODE_INSTANCE *pbus)
{
    void **pphead = (void **)rw::audio::core::System::GetInstance()->Alloc((kFxMaxOutputs + 1) * sizeof(void *),
                                                                         "Software Effect State (phead)");
    pbus->phead = pphead;
    for (int i = 0; i < kFxMaxOutputs + 1; i++)
    {
        pphead[i] = 0;
    }

    int config = pbus->validstructoutputs - 1;
    int numfilters = SNDI_getb(pbus->headerInfo.numfiltersstruct[config], 4);
    pbus->pfilterlist = (SFILTERNODE **)rw::audio::core::System::GetInstance()->Alloc(
        numfilters * sizeof(SFILTERNODE *), "Software Effect (pfilterlist)");

    MIXFXFILTERMOD *pmod = modlist;
    for (int i = 0; i < numfilters; i++)
    {
        pbus->pfilterlist[i] = (SFILTERNODE *)rw::audio::core::System::GetInstance()->Alloc(
            filtersizetable[pmod->type], "Software Effect Filter State");
        memset(pbus->pfilterlist[i], 0, filtersizetable[pmod->type]);

        // Parameters of the modify functions (the frequency ones in 24.8 fixed point).
        int params[4];
        memset(params, 0, sizeof(params));
        switch (pmod->type)
        {
        case kFxFilterSource:
            SFILTER_createSOURCE((SRCSTATE *)pbus->pfilterlist[i]);
            break;

        case kFxFilterLowPassRC:
        {
            LPFRCSTATE *pls = (LPFRCSTATE *)pbus->pfilterlist[i];
            params[0] = SNDI_getb(pmod->params[1], 2) << 8;
            params[1] = sampleRate << 8;
            params[2] = SNDI_getb(pmod->params[2], 2);
            SFILTER_createLPFRC(pls);
            SFILTER_modifyLPFRC(pls, params);
            break;
        }

        case kFxFilterLowPassFIR:
        {
            LPFSTATE *pls = (LPFSTATE *)pbus->pfilterlist[i];
            params[0] = SNDI_getb(pmod->params[0], 2) << 8;
            params[1] = sampleRate << 8;
            SFILTER_createLPFFIR8(pls);
            SFILTER_modifyLPFFIR8(pls, params);
            break;
        }

        case kFxFilterHighPassFIR:
        {
            HPFSTATE *phs = (HPFSTATE *)pbus->pfilterlist[i];
            params[0] = SNDI_getb(pmod->params[0], 2) << 8;
            params[1] = sampleRate << 8;
            SFILTER_createHPFFIR8(phs);
            SFILTER_modifyHPFFIR8(phs, params);
            break;
        }

        case kFxFilterBandPassFIR:
        {
            BPFSTATE *pbs = (BPFSTATE *)pbus->pfilterlist[i];
            params[0] = SNDI_getb(pmod->params[1], 2) << 8;
            params[1] = SNDI_getb(pmod->params[2], 2) << 8;
            params[2] = sampleRate << 8;
            SFILTER_createBPFFIR8(pbs);
            SFILTER_modifyBPFFIR8(pbs, params);
            break;
        }

        case kFxFilterResonance:
        {
            RESONSTATE *prs = (RESONSTATE *)pbus->pfilterlist[i];
            params[0] = SNDI_getb(pmod->params[0], 2) << 8;
            params[1] = sampleRate << 8;
            params[2] = SNDI_getb(pmod->params[1], 2) << 8;
            params[3] = SNDI_getb(pmod->params[2], 2);
            SFILTER_createRESON(prs);
            SFILTER_modifyRESON(prs, params);
            break;
        }

        case kFxFilterAmplifier:
        {
            AMPLFSTATE *pas = (AMPLFSTATE *)pbus->pfilterlist[i];
            params[0] = SNDI_getb(pmod->params[0], 2);
            SFILTER_createAMPLF(pas);
            SFILTER_modifyAMPLF(pas, params);
            break;
        }

        case kFxFilterEcho:
        {
            ECHOSTATE *pes = (ECHOSTATE *)pbus->pfilterlist[i];
            params[0] = SNDI_getb(pmod->params[0], 2);
            params[1] = sampleRate << 8;
            params[2] = SNDI_getb(pmod->params[1], 2) << 8;
            SFILTER_createECHO(pes);
            SFILTER_modifyECHO(pes, params);
            break;
        }

        case kFxFilterMixer:
            SFILTER_createMIX((MIXERSTATE *)pbus->pfilterlist[i]);
            break;

        case kFxFilterSplitter:
            SFILTER_createSPLIT((SPLITSTATE *)pbus->pfilterlist[i]);
            break;
        }

        if (pmod->head)
        {
            if (pmod->type == kFxFilterSplitter)
            {
                pbus->phead[remap(pbus->validstructoutputs, sndmix.mc.outputchannels, pmod->head & 0xF)] =
                    pbus->pfilterlist[i];
                pbus->phead[remap(pbus->validstructoutputs, sndmix.mc.outputchannels, pmod->head >> 4)] =
                    pbus->pfilterlist[i];
            }
            else
            {
                pbus->phead[remap(pbus->validstructoutputs, sndmix.mc.outputchannels, pmod->head)] =
                    pbus->pfilterlist[i];
            }
        }
        pmod = (MIXFXFILTERMOD *)((char *)pmod + filtermodsizetable[pmod->type]);
    }

    MIXFXCONNECTION *pcon = conlist;
    for (int i = 0; i < SNDI_getb(pbus->headerInfo.numconnectsstruct[config], 4); i++, pcon++)
    {
        SFILTER_connect(pbus->pfilterlist[SNDI_getb(pcon->node1ID, 4)], pbus->pfilterlist[SNDI_getb(pcon->node2ID, 4)],
                        pcon->node1output, pcon->node2input);
    }

    sndfx.timeout = kFxTimeout;
    memset(sndfx.inbuf[busId], 0, kFxSendBufferFrames * sizeof(float));

    pbus->indexToSrcModule = 0;
    for (pmod = modlist; pmod->type != kFxFilterSource;
         pmod = (MIXFXFILTERMOD *)((char *)pmod + filtermodsizetable[pmod->type]))
    {
        pbus->indexToSrcModule++;
    }

    for (int output = 0; output < kFxMaxOutputs; output++)
    {
        pbus->outputLevelcur[output] = 1.0f;
        pbus->outputLevelnew[output] = 1.0f;
    }
    pbus->outputLevelChanged = 0;
}

/**
  \brief Allocates the effect buses' send buffer pointers, the active flags and the stopped voices' wet levels
         (one block, cleared) and the instance lists.
*/
// 0x8316A288
void MIX_createFxglobals()
{
    int size = Snd9::gMaxFxBuses * 3 * sizeof(int);
    sndfx.inbuf = (float **)rw::audio::core::System::GetInstance()->Alloc(size, "Global FX mems");
    sndmix.wetbusactive = (int *)(sndfx.inbuf + Snd9::gMaxFxBuses);
    sndmix.stoppedvoiceaccwet = (float *)(sndmix.wetbusactive + Snd9::gMaxFxBuses);
    memset(sndfx.inbuf, 0, size);

    fxBusesLinkList = (CListStack *)rw::audio::core::System::GetInstance()->Alloc(
        Snd9::gMaxFxBuses * sizeof(CListStack), "Global FX mems");
    memset(fxBusesLinkList, 0, Snd9::gMaxFxBuses * sizeof(CListStack));
    sFxGlobalsCreated = 1;
}

/**
  \brief Frees what MIX_createFxglobals allocated and every effect instance left in the lists.
*/
// 0x8316A370
void MIX_destroyFxglobals()
{
    if (!sFxGlobalsCreated)
    {
        return;
    }

    rw::audio::core::System::GetInstance()->Free(sndfx.inbuf);
    for (int bus = 0; bus < Snd9::gMaxFxBuses; bus++)
    {
        if (fxBusesLinkList[bus].IsEmpty())
        {
            continue;
        }
        BUSNODE_INSTANCE *pbus = (BUSNODE_INSTANCE *)fxBusesLinkList[bus].GetHead();
        while (pbus)
        {
            BUSNODE_INSTANCE *pnext = (BUSNODE_INSTANCE *)pbus->ln.GetNext();
            rw::audio::core::System::GetInstance()->Free(pbus);
            pbus = pnext;
        }
    }
    rw::audio::core::System::GetInstance()->Free(fxBusesLinkList);
    sFxGlobalsCreated = 0;
}

/**
  \brief Adds an effect instance to a bus (Snd9::GlobalFxProcessor): allocates the bus's send buffer with its first
         instance, picks the largest configuration of the effect description up to the mixer's output count that
         has filters, finds its filter records and connections and builds the graph; the bus is then active and the
         mixer runs the effects each slice.
  \param sampleRate  The mixer's sample rate.
  \param busId       The bus.
  \param pCustom     The effect description: a MIXFXFILTHEADER, then per configuration its filter records and
                     connections.
  \return            The instance (MIX_restorereverb, MIX_setFxOutputLevel), NULL when out of memory.
*/
// 0x8316A460
void *MIX_initreverb(int sampleRate, int busId, void *pCustom)
{
    if (fxBusesLinkList[busId].IsEmpty())
    {
        sndfx.inbuf[busId] = (float *)rw::audio::core::System::GetInstance()->Alloc(
            kFxSendBufferFrames * sizeof(float), "Software Effect Send Buffer");
    }
    BUSNODE_INSTANCE *pbus =
        (BUSNODE_INSTANCE *)rw::audio::core::System::GetInstance()->Alloc(sizeof(BUSNODE_INSTANCE), "FX linklist node");
    if (!pbus)
    {
        return 0;
    }

    fxBusesLinkList[busId].Push(&pbus->ln);
    memcpy(&pbus->headerInfo, pCustom, sizeof(MIXFXFILTHEADER));
    MIXFXFILTERMOD *pmod = (MIXFXFILTERMOD *)((char *)pCustom + sizeof(MIXFXFILTHEADER));

    int config = sndmix.mc.outputchannels - 1;
    if (SNDI_getb(pbus->headerInfo.numfiltersstruct[config], 4))
    {
        pbus->validstructoutputs = sndmix.mc.outputchannels;
    }
    else
    {
        while (!SNDI_getb(pbus->headerInfo.numfiltersstruct[config], 4))
        {
            config--;
        }
        pbus->validstructoutputs = config + 1;
    }
    pbus->lastoutputchannels = pbus->validstructoutputs;

    // Skip the smaller configurations' records and connections.
    for (int i = 0; i < config; i++)
    {
        int numfilters = SNDI_getb(pbus->headerInfo.numfiltersstruct[i], 4);
        for (int j = 0; j < numfilters; j++)
        {
            pmod = (MIXFXFILTERMOD *)((char *)pmod + filtermodsizetable[pmod->type]);
        }
        pmod = (MIXFXFILTERMOD *)((char *)pmod +
                                  SNDI_getb(pbus->headerInfo.numconnectsstruct[i], 4) * sizeof(MIXFXCONNECTION));
    }
    modlist = pmod;
    int numfilters = SNDI_getb(pbus->headerInfo.numfiltersstruct[config], 4);
    for (int j = 0; j < numfilters; j++)
    {
        pmod = (MIXFXFILTERMOD *)((char *)pmod + filtermodsizetable[pmod->type]);
    }
    conlist = (MIXFXCONNECTION *)pmod;

    SNDMIXI_initfx(sampleRate, pCustom, busId, pbus);
    sndmix.fxadd = SNDMIXI_modlapifxadd;
    sndmix.wetbusactive[busId] = 1;
    return pbus;
}

/**
  \brief Removes an effect instance from its bus and frees it; the bus's send buffer goes with its last instance.
  \param busId      The bus.
  \param pInstance  The instance (MIX_initreverb).
*/
// 0x8316A708
void MIX_restorereverb(int busId, void *pInstance)
{
    BUSNODE_INSTANCE *pbus = (BUSNODE_INSTANCE *)pInstance;
    int found = 0;
    SNDMIXI_restorefx2(busId, pbus);

    BUSNODE_INSTANCE *pnode = (BUSNODE_INSTANCE *)fxBusesLinkList[busId].GetHead();
    BUSNODE_INSTANCE *pnext = (BUSNODE_INSTANCE *)pnode->ln.GetNext();
    if (!pnext)
    {
        if (pnode == pbus)
        {
            fxBusesLinkList[busId].Reset();
            found = 1;
        }
    }
    else
    {
        while (pnext && !found)
        {
            if (pnode == pbus)
            {
                fxBusesLinkList[busId].Pop();
                found = 1;
            }
            else if (pnext == pbus)
            {
                pnode->ln.SetNext(pnext->ln.GetNext());
                found = 1;
            }
            else
            {
                pnode = pnext;
                pnext = (BUSNODE_INSTANCE *)pnext->ln.GetNext();
            }
        }
    }
    if (found)
    {
        rw::audio::core::System::GetInstance()->Free(pbus);
    }

    if (fxBusesLinkList[busId].IsEmpty())
    {
        sndmix.wetbusactive[busId] = 0;
        if (sndfx.inbuf[busId])
        {
            rw::audio::core::System::GetInstance()->Free(sndfx.inbuf[busId]);
            sndfx.inbuf[busId] = 0;
        }
    }
}

/**
  \brief Sets the level of an effect instance's output; the next slice ramps to it.
  \param output     The output (0-based).
  \param level      The level.
  \param pInstance  The instance (MIX_initreverb).
*/
// 0x8313C190
void MIX_setFxOutputLevel(int output, float level, void *pInstance)
{
    BUSNODE_INSTANCE *pbus = (BUSNODE_INSTANCE *)pInstance;
    pbus->outputLevelnew[output] = level;
    pbus->outputLevelChanged = 1;
}
