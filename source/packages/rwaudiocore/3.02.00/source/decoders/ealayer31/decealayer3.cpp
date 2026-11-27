// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EaLayer31Dec set-up: the decoder description of the EA Layer 3 (3.1) decoder, its instance size, creation (one
/// EALayer3Core per channel pair) and release.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the function order from Skate
/// It's copy (decealayer3.cpp: GetDecoderDesc, CreateInstanceEvent, GetSize, ReleaseEvent). The four functions sit
/// in three emission runs of the unit (0x83152C28, 0x83171738, 0x8318B478). EaLayer3DecoderInstance's implicit
/// constructor and destructor (0x8318B370, 0x8318B308), which stripped.tsv also puts here, have no source.

#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/system.h"
#include "../../cmn/ibase.h"

#include <new>
#include <string.h>

namespace rw {
namespace audio {
namespace core {

/// Registration record of the decoder (DecoderRegistry).
DecoderDesc EaLayer31Dec::sDecoderDesc = {
    GetSize,
    CreateInstanceEvent,
    ReleaseEvent,
    DecodeEvent,
    0,
    GUID,
    EALAYER3_BLOCKSAMPLES
};

/**
  \brief Returns the decoder's registration record.
*/
// 0x83152C28
DecoderDesc *EaLayer31Dec::GetDecoderDesc()
{
    return &sDecoderDesc;
}

/**
  \brief Sets up a decoder instance (DecoderDesc::pCreateInstanceEvent): one EALayer3Core per channel pair (the
         last one decodes one channel of an odd channel count), constructed in one allocation from the system.
  \param pDecoder  The decoder instance (an EaLayer31Dec).
  \return          true (the allocation is not checked).
*/
// 0x8318B478
bool EaLayer31Dec::CreateInstanceEvent(Decoder *pDecoder)
{
    EaLayer31Dec *pThis = static_cast<EaLayer31Dec *>(pDecoder);
    unsigned int size = 0;
    int i;

    pThis->mRemainingSamples = 0;
    pThis->mpEncodedSample = 0;
    pThis->mTotalChannels = pThis->GetChannels();
    pThis->mNumEaLayer3CoreInstances = (pThis->mTotalChannels + 1) / 2;
    // The core pointers follow the decoder in its instance block (GetSize). Set through a reference: the binary
    // reloads mNumEaLayer3CoreInstances after this store.
    EALayer3Core **&ppCores = pThis->mppEaLayer3Core;
    ppCores = reinterpret_cast<EALayer3Core **>(pThis + 1);

    for (i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i)
    {
        LinearAllocAddSize(size, sizeof(EALayer3Core), 16);
    }

    EALayer3Core *pMemory = static_cast<EALayer3Core *>(pThis->GetSystem()->Alloc(size, "EALayer3Core Instances"));

    for (i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i)
    {
        LinearAlloc(pThis->mppEaLayer3Core[i], pMemory, sizeof(EALayer3Core), 16);

        int numChannels = (i == pThis->mTotalChannels / 2) ? 1 : 2;
        memset(pThis->mppEaLayer3Core[i], 0, sizeof(EALayer3Core));
        pThis->mppEaLayer3Core[i] = new (pThis->mppEaLayer3Core[i]) EALayer3Core(numChannels);
    }

    pThis->mNewFeed = false;
    pThis->Reset();
    return true;
}

/**
  \brief Instance size and alignment of the decoder (DecoderDesc::pGetSize): the decoder and its core pointers.
  \param numChannels  Number of channels.
  \param pAlignment   Receives the alignment of the instance.
  \return             The instance size.
*/
// 0x83171738
unsigned int EaLayer31Dec::GetSize(unsigned int numChannels, unsigned int *pAlignment)
{
    *pAlignment = 16;
    return sizeof(EaLayer31Dec) + ((numChannels + 1) >> 1) * sizeof(EALayer3Core *);
}

/**
  \brief Releases a decoder instance (DecoderDesc::pReleaseEvent): destroys the cores and frees their allocation,
         which starts at the first core.
  \param pDecoder  The decoder instance (an EaLayer31Dec).
*/
// 0x83152C38
void EaLayer31Dec::ReleaseEvent(Decoder *pDecoder)
{
    EaLayer31Dec *pThis = static_cast<EaLayer31Dec *>(pDecoder);

    if (pThis->mppEaLayer3Core[0])
    {
        for (int i = 0; i < pThis->mNumEaLayer3CoreInstances; ++i)
        {
            pThis->mppEaLayer3Core[i]->~EALayer3Core();
        }

        pThis->GetSystem()->Free(pThis->mppEaLayer3Core[0]);
    }
}

} // namespace core
} // namespace audio
} // namespace rw
