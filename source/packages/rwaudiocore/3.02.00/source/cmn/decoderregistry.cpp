// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::DecoderRegistry: the registry of decoder types (a list of DecoderDesc keyed by GUID) and the
/// factories that build Decoder and DecoderExtended instances from a registered type.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj),
/// so the definition order follows the rwaudiocore 4.04.00 line numbers of the Skate 2 PDB (decoderregistry.cpp lines
/// 16 to 95; EAAudioCore's decoderregistry.cpp has the same functions in the same order) and the names of locals are
/// reconstructions. The functions sit in three emission runs of the unit (0x831418D0, 0x8316BF90, 0x8317E248).

#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/samplebuffer.h"
#include "rw/audio/core/system.h"
#include "ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Creates the decoder registry of a system.
  \param pSystem  The audio system.
  \return         The registry, or 0 when the allocation failed.
*/
// 0x8316BF90
DecoderRegistry *DecoderRegistry::CreateInstance(System *pSystem)
{
    DecoderRegistry *pThis;
    pSystem->New2(&pThis, 0);
    if (!pThis)
        return 0;

    pThis->mpSystem = pSystem;
    return pThis;
}

/**
  \brief Frees the registry. The registered descriptors are static data of the decoders and stay as they are.
*/
// 0x8316C018
void DecoderRegistry::Release()
{
    mpSystem->Delete(this);
}

/**
  \brief Finds a registered decoder type.
  \param guid  The decoder type's GUID.
  \return      Its descriptor (the handle DecoderFactory takes), or 0 when no type with that GUID is registered.
*/
// 0x831418D0
void *DecoderRegistry::GetDecoderHandle(unsigned int guid)
{
    ListNode *pNext = mDecoderDescList.GetHead();
    while (pNext)
    {
        DecoderDesc *pDecoderDesc = GetDecoderDescFromNode(pNext);
        pNext = pNext->GetNext();
        if (pDecoderDesc->guid == guid)
            return pDecoderDesc;
    }
    return 0;
}

/**
  \brief Registers a decoder type, unless one with the same GUID is registered already.
  \param pDecoderDesc  The decoder type's descriptor.
  \return              The registered descriptor with that GUID (pDecoderDesc, or the one registered before).
*/
// 0x83141900
void *DecoderRegistry::RegisterDecoder(DecoderDesc *pDecoderDesc)
{
    ListNode *pNext = mDecoderDescList.GetHead();
    while (pNext)
    {
        DecoderDesc *pNode = GetDecoderDescFromNode(pNext);
        pNext = pNext->GetNext();
        if (pNode->guid == pDecoderDesc->guid)
            return pNode;
    }

    mDecoderDescList.Push(reinterpret_cast<ListNode *>(&pDecoderDesc->listNode));
    return pDecoderDesc;
}

/**
  \brief Creates a decoder of a registered type in one allocation: the decoder (base and type), its request slots
         and, for a block-based type (maxBlockSize set), a sample buffer, whose storage is allocated separately.
  \param decoderHandle  The decoder type (GetDecoderHandle, RegisterDecoder).
  \param numChannels    Number of channels.
  \param maxRequests    Number of request slots.
  \param pSystem        The audio system.
  \return               The decoder, or 0 when an allocation or the type's CreateInstanceEvent failed.
*/
// 0x8316C038
Decoder *DecoderRegistry::DecoderFactory(void *decoderHandle, unsigned int numChannels, unsigned int maxRequests, System *pSystem)
{
    DecoderDesc *pDecoderDesc = static_cast<DecoderDesc *>(decoderHandle);

    // The decoder (base and type), then the request slots, then the sample buffer.
    unsigned int decoderAlignment;
    unsigned int decoderMemRequired = pDecoderDesc->pGetSize(numChannels, &decoderAlignment);
    unsigned int memRequired = decoderMemRequired;

    const unsigned int requestDescMemRequired = maxRequests * sizeof(Decoder::RequestDesc);
    LinearAllocAddSize(memRequired, requestDescMemRequired, 8);

    unsigned char isBlockBased = pDecoderDesc->maxBlockSize != 0;
    unsigned int minAlignment = decoderAlignment;
    unsigned int sampleBufferAlignment = 0;
    unsigned int sampleBufferInstanceSize = 0;

    if (isBlockBased)
    {
        sampleBufferInstanceSize = SampleBuffer::GetSize(numChannels, DEFAULT_SAMPLEBUFFER_MAXLOCKS, pDecoderDesc->maxBlockSize,
                                                         &sampleBufferAlignment, pSystem);
        LinearAllocAddSize(memRequired, sampleBufferInstanceSize, sampleBufferAlignment);
        minAlignment = decoderAlignment > sampleBufferAlignment ? decoderAlignment : sampleBufferAlignment;
    }

    Decoder *pDecoder;
    System::GetInstance()->New2(&pDecoder, 0, memRequired, minAlignment);
    if (!pDecoder)
        goto abort;

    // Set up what the type's CreateInstanceEvent may use, and the release event so a failure is cleaned up.
    pDecoder->mpReleaseEvent = pDecoderDesc->pReleaseEvent;
    pDecoder->mSampleBufferStorage = 0;
    pDecoder->SetChannels(numChannels);
    pDecoder->SetSystem(pSystem);

    if (!pDecoderDesc->pCreateInstanceEvent(pDecoder))
        goto abort;

    pDecoder->mpDecoder = pDecoder;
    pDecoder->mpDecodeEvent = pDecoderDesc->pDecodeEvent;
    pDecoder->mGuid = pDecoderDesc->guid;
    pDecoder->mInstanceSize = memRequired;
    pDecoder->mDecodedSamplesAvailable = 0;
    pDecoder->mDecodeSlotSamplesDecoded = 0;
    pDecoder->mFeedSlot = 0;
    pDecoder->mPrepareSlot = 0;
    pDecoder->mDecodeSlot = 0;
    pDecoder->mMaxSlots = static_cast<unsigned char>(maxRequests);
    pDecoder->mIsBlockBased = isBlockBased;

    unsigned int pMemBlock = reinterpret_cast<unsigned int>(pDecoder) + decoderMemRequired;
    unsigned int pRequestDescAddr;
    LinearAlloc(pRequestDescAddr, pMemBlock, requestDescMemRequired, 8);
    pDecoder->mRequestDescOffset = pRequestDescAddr - reinterpret_cast<unsigned int>(pDecoder);

    if (isBlockBased)
    {
        unsigned int pSampleBuffer;
        LinearAlloc(pSampleBuffer, pMemBlock, sampleBufferInstanceSize, sampleBufferAlignment);
        // The binary truncates the offset to 16 bits.
        pDecoder->mSampleBufferOffset = static_cast<unsigned short>(pSampleBuffer - reinterpret_cast<unsigned int>(pDecoder));

        pDecoder->mSampleBufferStorage = pSystem->Alloc(SampleBuffer::CalculateStorageSize(numChannels, pDecoderDesc->maxBlockSize),
                                                        "Decoder block storage", 128);
        if (!pDecoder->mSampleBufferStorage)
            goto abort;

        SampleBuffer::CreateInstance(numChannels, DEFAULT_SAMPLEBUFFER_MAXLOCKS, pDecoderDesc->maxBlockSize,
                                     reinterpret_cast<void *>(pSampleBuffer), pDecoder->mSampleBufferStorage, pSystem);
    }

    // Empty request slots.
    Decoder::RequestDesc *pRequestDescArray = pDecoder->GetRequestDescArray();
    for (int i = 0; i < pDecoder->mMaxSlots; ++i)
    {
        pRequestDescArray[i].pSrc = 0;
        pRequestDescArray[i].numSamples = 0;
    }

    return pDecoder;

abort:
    // Fail gracefully (mSampleBufferStorage is freed by Release).
    if (pDecoder)
        pDecoder->Release();
    return 0;
}

/**
  \brief Creates a DecoderExtended over a new decoder of a registered type, through the system's registry.
  \param decoderHandle  The decoder type (GetDecoderHandle, RegisterDecoder).
  \param numChannels    Number of channels.
  \param maxRequests    Number of request slots.
  \param pSystem        The audio system.
  \return               The DecoderExtended, or 0 when it or the decoder could not be created.
*/
// 0x8317E248
DecoderExtended *DecoderRegistry::DecoderExtendedFactory(void *decoderHandle, unsigned int numChannels, unsigned int maxRequests, System *pSystem)
{
    DecoderExtended *pDecoderExtended = DecoderExtended::CreateInstance(pSystem, numChannels);
    if (!pDecoderExtended)
        return 0;

    DecoderRegistry *pDecoderRegistry = pSystem->GetDecoderRegistry();
    Decoder *pDecoder = pDecoderRegistry ? pDecoderRegistry->DecoderFactory(decoderHandle, numChannels, maxRequests, pSystem) : 0;
    if (!pDecoder)
    {
        // DecoderExtended::Release spelled out (the binary has it in place). As in the binary, it goes through
        // mpDecoder, which is not set yet.
        System *pDecoderSystem = pDecoderExtended->mpDecoder->GetSystem();
        pDecoderExtended->mpDecoder->Release();
        pDecoderSystem->Free(pDecoderExtended);
        return 0;
    }

    pDecoderExtended->mpDecoder = pDecoder;
    return pDecoderExtended;
}

} // namespace core
} // namespace audio
} // namespace rw
