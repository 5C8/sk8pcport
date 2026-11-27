// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::EncoderRegistry::EncoderExtendedFactory: creates an EncoderExtended over a new encoder of a
/// registered type.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name is the Skate 2 PDB's (rwaudiocore 4.04.00 source\cmn\encoderextendedfactory.cpp; EAAudioCore has it
/// too); the function sits between encoder.cpp's and encoderregistry.cpp's in the unit's alphabetical emission order.

#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/system.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Creates an EncoderExtended over a new encoder of a registered type.
  \param encoderHandle  The encoder type (GetEncoderHandle, RegisterEncoder).
  \param numChannels    Number of channels.
  \param sampleRate     Sample rate in Hz.
  \param pSystem        The audio system.
  \return               The EncoderExtended, or 0 when it could not be allocated.
*/
// 0x8316CBC8
EncoderExtended *EncoderRegistry::EncoderExtendedFactory(EncoderHandle encoderHandle, int numChannels, int sampleRate,
                                                         System *pSystem)
{
    EncoderExtended *pEncoderEx = EncoderExtended::CreateInstance(pSystem);

    if (!pEncoderEx)
        return pEncoderEx;

    EncoderDesc *pEncoderDesc = static_cast<EncoderDesc *>(encoderHandle);

    // The encoder's creation is not checked (as in the binary).
    pEncoderEx->SetEncoder(pEncoderDesc->CreateInstance(numChannels, sampleRate, pSystem));
    pEncoderEx->GetEncoder()->SetSystem(pSystem);
    pEncoderEx->GetEncoder()->SetChannels(numChannels);
    pEncoderEx->GetEncoder()->SetSampleRate(sampleRate);
    pEncoderEx->GetEncoder()->SetEncoderDesc(pEncoderDesc);

    return pEncoderEx;
}

} // namespace core
} // namespace audio
} // namespace rw
