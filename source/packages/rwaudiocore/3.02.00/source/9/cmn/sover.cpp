// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sound status: SNDover, whether a sound is over.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sover.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order. Names of parameters and
/// locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Whether a sound is over: its handle no longer names a playing sound.
  \param handle  The sound handle.
  \return        1 when the sound is over, 0 while it plays.
*/
// 0x8312CA30
int SNDover(int handle)
{
    return SNDVOICEI_get(handle) < 0;
}
