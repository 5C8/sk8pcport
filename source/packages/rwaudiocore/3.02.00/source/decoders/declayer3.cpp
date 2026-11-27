// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Layer3Dec set-up: the decoder description of the MPEG layer 3 decoder, its constructor (synthesis and hybrid
/// filter histories), creation and release.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the function order from Skate
/// It's copy (declayer3.cpp: constructor, GetDecoderDesc, CreateInstanceEvent, ReleaseEvent). The four functions sit
/// in two emission runs of the unit (0x83149A68, 0x8317FA10). The inline GetSize (0x83128A20) and destructor
/// (0x8317FA80) are in decoders/declayer3.h.

#include "rw/audio/core/decoders/declayer3.h"
#include "../cmn/ibase.h"

#include <new>

namespace rw {
namespace audio {
namespace core {

/// Registration record of the decoder (DecoderRegistry).
DecoderDesc Layer3Dec::sDecoderDesc = {
    GetSize,
    CreateInstanceEvent,
    ReleaseEvent,
    DecodeEvent,
    0,
    GUID,
    LAYER3_BLOCKSAMPLES
};

/**
  \brief Constructs the decoder and allocates the synthesis and hybrid filter histories of its channels.
  \param numChannels  Number of channels.
*/
// 0x8317FA10
Layer3Dec::Layer3Dec(int numChannels)
{
    AllocateSynth(numChannels);
    AllocateHybrid(numChannels);
}

/**
  \brief Returns the decoder's registration record.
*/
// 0x83149A68
DecoderDesc *Layer3Dec::GetDecoderDesc()
{
    return &sDecoderDesc;
}

/**
  \brief Sets up a decoder instance (DecoderDesc::pCreateInstanceEvent): constructs the decoder in place.
  \param pDecoder  The decoder instance (a Layer3Dec).
  \return          true (the allocations are not checked).
*/
// 0x8317FB50
bool Layer3Dec::CreateInstanceEvent(Decoder *pDecoder)
{
    Layer3Dec *pThis = static_cast<Layer3Dec *>(pDecoder);

    pThis->mRemainingSamples = 0;
    pThis->mpEncodedSample = 0;
    new (pThis) Layer3Dec(pThis->GetChannels());
    return true;
}

/**
  \brief Releases a decoder instance (DecoderDesc::pReleaseEvent): destroys it, which frees the filter histories.
  \param pDecoder  The decoder instance (a Layer3Dec).
*/
// 0x83149A78
void Layer3Dec::ReleaseEvent(Decoder *pDecoder)
{
    static_cast<Layer3Dec *>(pDecoder)->~Layer3Dec();
}

} // namespace core
} // namespace audio
} // namespace rw
