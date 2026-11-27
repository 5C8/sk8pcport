// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pcm16LittleDec, the decoder of little-endian 16-bit PCM data: registration record and instance set-up.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put GetDecoderDesc in decpcm16little.cpp (rwaudiocore 4.04.00); the code follows
/// EAAudioCore's decpcm16little.cpp. CreateInstanceEvent is here too (emitted right after GetDecoderDesc): Skate 2's
/// decpcmfloatnative.cpp line for it is an /OPT:ICF fold. This version does not construct the decoder in place, it
/// only resets it.

#include "rw/audio/core/decoders/decpcm16little.h"

namespace rw {
namespace audio {
namespace core {

/// Registration record of the decoder (DecoderRegistry).
DecoderDesc Pcm16LittleDec::sDecoderDesc =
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
// 0x8314B408
DecoderDesc *Pcm16LittleDec::GetDecoderDesc()
{
    return &sDecoderDesc;
}

/**
  \brief Sets up a decoder instance (DecoderDesc::pCreateInstanceEvent).
  \param pDecoder  The decoder instance (a Pcm16LittleDec).
  \return          true.
*/
// 0x8314B418
bool Pcm16LittleDec::CreateInstanceEvent(Decoder *pDecoder)
{
    Pcm16LittleDec *pThis = static_cast<Pcm16LittleDec *>(pDecoder);

    pThis->Reset();

    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
