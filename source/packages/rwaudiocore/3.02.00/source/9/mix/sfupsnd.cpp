// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 mixer's generic unpack filter setup: creates the unpack (decoder) filter of a sample representation
/// outside a mixer voice (the binary has no caller of it).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// SNDI_unpackallinit sits between sfupmpgp.cpp's and sfxrevc.cpp's code in the bulk unit's later filter run, and
/// sfupsnd.cpp is the only Skate 2 rwaudiocore file list name between them in ALPHA order (Skate 2 dropped the code;
/// UNPROVEN). Parameter and local names are reconstructions (MIX_playinit's).

#include "../cmn/sndcmn.h"
#include "smixer.h"
#include "sfupsnd.h"

/**
  \brief Creates the unpack filter of a sample: picks the init function by sample representation (row, as
         MIX_playinit) and play type (column: one shot, looped with a sustain end, or streamed when there is no
         sample data), allocates its state and runs the init.
  \param psample           The sample data, or NULL for a streamed sample.
  \param samplerep         Sample representation of the data.
  \param sustainstart      Sustain loop start frame.
  \param sustainend        Sustain loop end frame (> 0: looped).
  \param numchan           Channels of the data.
  \param totalframes       Frames of the sample.
  \param voice             The voice the unpacker reads for.
  \param platformver       Platform version of the data.
  \param ppunpackgetframe  Receives the unpacker's get-frame function (set only when a filter was made).
  \return                  The unpack filter's state (its node's requester and restore function cleared), or NULL
                           when the representation has no unpacker for that play type.
*/
// 0x83169418
void *SNDI_unpackallinit(void *psample, int samplerep, int sustainstart, int sustainend, int numchan, int totalframes,
                         int voice, int platformver, int (**ppunpackgetframe)(void *))
{
    UNPACKINITPARAMS params;
    params.unpackgetframe = 0;
    void *pstate = 0;

    // Unpack filter row per sample representation (unknown ones use row 0; the binary has the explicit row 0 case).
    int row = 0;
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

    int column = 0;
    if (psample)
    {
        if (sustainend > 0)
            column = 1;
    }
    else
    {
        column = 2;
    }

    if (sndmix.filterunpackinit[row][column])
    {
        pstate = rw::audio::core::System::GetInstance()->Alloc(sndmix.filterunpacksize[row][column], "Unpack");
        static_cast<SFILTERNODE *>(pstate)->requester = 0;
        static_cast<SFILTERNODE *>(pstate)->restorefn = 0;
        // ploopstart is left unset (as in the binary).
        params.psample = psample;
        params.numchan = numchan;
        params.totalframes = totalframes;
        params.sustainstart = sustainstart;
        params.sustainend = sustainend;
        params.voice = voice;
        params.cpu = sndgs.cputypes;
        params.platformver = platformver;
        sndmix.filterunpackinit[row][column](pstate, &params);
        *ppunpackgetframe = params.unpackgetframe;
    }
    return pstate;
}
