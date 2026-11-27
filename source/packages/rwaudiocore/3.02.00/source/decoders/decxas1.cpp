// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Xas1Dec, the decoder of EA XAS version 1 ADPCM data: registration record and instance set-up.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// Skate 2 and Skate It put GetDecoderDesc in decxas1.cpp (rwaudiocore 4.04.00); the code follows EAAudioCore's
/// decxas1.cpp. This version does not construct the decoder in place, it only resets it.

#include "rw/audio/core/decoders/decxas1.h"

namespace rw {
namespace audio {
namespace core {

/// Registration record of the decoder (DecoderRegistry).
DecoderDesc Xas1Dec::sDecoderDesc =
{
    GetSize,
    CreateInstanceEvent,
    // ReleaseEvent
    0,
    DecodeEvent,
    // Link node
    0,
    GUID,
    // SampleBuffer max block size
    SAMPLES_PER_GROUP
};

/**
  \brief Returns the decoder's registration record.
*/
// 0x8314B450
DecoderDesc *Xas1Dec::GetDecoderDesc()
{
    return &sDecoderDesc;
}

/**
  \brief Sets up a decoder instance (DecoderDesc::pCreateInstanceEvent).
  \param pDecoder  The decoder instance (an Xas1Dec).
  \return          true.
*/
// 0x8314B460
bool Xas1Dec::CreateInstanceEvent(Decoder *pDecoder)
{
    Xas1Dec *pThis = static_cast<Xas1Dec *>(pDecoder);

    pThis->Reset();

    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
