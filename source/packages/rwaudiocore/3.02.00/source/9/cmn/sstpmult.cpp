// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSTRM_pitchmult: sets the pitch multiplier of a stream.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sstpmult.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order.

#include "snd/sndo.h"
#include "sndcmn.h"
#include "sistream.h"

// Highest stream pitch multiplier: four times the original pitch (0x1000 is unity, SNDPLAYOPTS::pitchmult).
enum
{
    kMaxStreamPitchMult = 0x4000
};

/**
  \brief Sets the pitch multiplier of a stream: keeps it in the stream's play options and applies it to the
         stream's sound.
  \param strmHandle  The stream (index into sndss).
  \param pitchMult   Pitch multiplier, 0x1000 = unity; values above 0x4000 are clamped.
  \return            0, or kSndErrorParam for a stream that does not exist.
*/
// 0x8317B3C0
int SNDSTRM_pitchmult(int strmHandle, int pitchMult)
{
    SNDSTREAMCHANNEL *pStream = SNDSTRMI_getstreamptr(strmHandle);
    if (!pStream)
        return kSndErrorParam;

    if (pitchMult > kMaxStreamPitchMult)
        pitchMult = kMaxStreamPitchMult;
    pStream->po.pitchmult = static_cast<unsigned short>(pitchMult);
    SNDpitchmult(pStream->shandle, pitchMult);
    return kSndErrorNone;
}
