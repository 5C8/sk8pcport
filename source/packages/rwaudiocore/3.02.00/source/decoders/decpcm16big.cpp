// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pcm16BigDec, the decoder of big-endian 16-bit PCM data: registration record, instance set-up and reset.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put GetDecoderDesc in decpcm16big.cpp (rwaudiocore 4.04.00); the code follows EAAudioCore's
/// decpcm16big.cpp. CreateInstanceEvent is here too: Skate 2's decpcmfloatnative.cpp line for it is an /OPT:ICF fold
/// (3.02 has no PcmFloatNativeDec). This version does not construct the decoder in place, it only resets it.

#include "rw/audio/core/decoders/decpcm16big.h"

namespace rw {
namespace audio {
namespace core {

/// Registration record of the decoder (DecoderRegistry).
DecoderDesc Pcm16BigDec::sDecoderDesc =
{
    GetSize,
    CreateInstanceEvent,
    // ReleaseEvent
    0,
    DecodeEvent,
    // Link Node
    0,
    GUID,
    // Max block size.
    0
};

/**
  \brief Returns the decoder's registration record.
*/
// 0x8314B3E8
DecoderDesc *Pcm16BigDec::GetDecoderDesc()
{
    return &sDecoderDesc;
}

/**
  \brief Forgets the current request: no source data, no samples left.
*/
// 0x8314B3F8
void Pcm16BigDec::Reset()
{
    mpSrc = 0;
    mRemainingSamples = 0;
}

/**
  \brief Sets up a decoder instance (DecoderDesc::pCreateInstanceEvent).
  \param pDecoder  The decoder instance (a Pcm16BigDec).
  \return          true.
*/
// 0x83170170
bool Pcm16BigDec::CreateInstanceEvent(Decoder *pDecoder)
{
    Pcm16BigDec *pThis = static_cast<Pcm16BigDec *>(pDecoder);

    pThis->Reset();

    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
