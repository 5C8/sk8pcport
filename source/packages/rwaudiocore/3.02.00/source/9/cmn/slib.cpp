// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 volume calculation: a channel's final volume from its envelope, built-in and programmed volumes, volume LFO
/// and volume scaling table.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file and function names are the Skate 2 PDB's (rwaudiocore 4.04.00 source\9\cmn\slib.cpp:9); names of locals
/// are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Full scale of the 0..127 volumes (envelope, built-in volume, LFO and scaling table entries).
#define SND_VOLUME_MAX 127.0f

/**
  \brief Computes a channel's final volume (CHANPUB::finalvol, 0..1): envelope volume times built-in volume times
         programmed volume, scaled by the current volume LFO entry, then mapped through the volume scaling table (which leaves it in 0..127).
  \param voice  The channel (a voice handle, Skate 2 PDB name).
*/
// 0x8312C480
void iSNDcalcvol(int voice)
{
    CHANPUB *pchan = &sndgs.chan[voice];

    // envvol has 16 fraction bits; its integer part is 0..127 like the built-in volume.
    pchan->finalvol = (float)(short)(pchan->envvol >> 16) * (float)pchan->builtinvol * pchan->programmedVol *
                      (1.0f / (SND_VOLUME_MAX * SND_VOLUME_MAX));
    if (pchan->pvollfo)
    {
        pchan->finalvol = (float)pchan->pvollfo->xlate[pchan->curvollfoentry] * pchan->finalvol *
                          (1.0f / SND_VOLUME_MAX);
    }
    if (pchan->pvoltable)
    {
        float scaled = pchan->finalvol * SND_VOLUME_MAX;
        // Round to the nearest entry.
        if (scaled >= 0.0f)
        {
            scaled += 0.5f;
        }
        else
        {
            scaled -= 0.5f;
        }
        int index = (int)scaled;

        // The table entry is stored as it is (0..127), not scaled back to 0..1 (binary).
        pchan->finalvol = (float)pchan->pvoltable->xlate[index];
    }
}
