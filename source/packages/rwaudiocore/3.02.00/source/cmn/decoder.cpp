// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Decoder::Feed: queues a decode request in the decoder's next feed slot.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj)
/// along EAAudioCore's decoder.cpp (a later version of the same code: buffer handles and offsets in place of the
/// source and seek data pointers, and a data size), whose names and comments it follows.

#include "rw/audio/core/system.h"
#include "rw/audio/core/decoder.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Queues a decode request in the next feed slot and tells the decoder (FeedEvent).
  \param pSrc             The encoded data.
  \param numSamples       Samples the request holds.
  \param feedType         Whether the request starts a new stream or continues the previous one.
  \param decoderSkip      Samples to skip at the start of the request.
  \param pSeekData        The decoder's seek data, or NULL.
  \param seekDataVersion  Version of the seek data.
  \return                 The request's handle (its slot), or 0 when the feed slot is not free.
*/
// 0x83141388
unsigned char Decoder::Feed(void *pSrc, int numSamples, Decoder::FeedType feedType, int decoderSkip, void *pSeekData,
    int seekDataVersion)
{
    // Get RequestDesc from the next feed slot.
    RequestDesc *pRequestDesc = GetRequestDesc(mFeedSlot);

    // If the slot has a sample, it is not free, return an error (0).
    if (pRequestDesc->numSamples)
    {
        return 0;
    }

    // Create the RequestHandle.
    RequestHandle requestHandle = mFeedSlot;

    pRequestDesc->pSrc = pSrc;
    pRequestDesc->pSeekData = pSeekData;
    pRequestDesc->numSamples = numSamples;
    pRequestDesc->seekDataVersion = static_cast<unsigned char>(seekDataVersion);
    pRequestDesc->feedType = static_cast<unsigned char>(feedType);
    pRequestDesc->decoderSkip = decoderSkip;

    // Inform the decoder of the feed event in the rare case it needs to begin the process of decoding the data
    // asynchronously or similar.
    FeedEvent(requestHandle);

    // If we are feeding into the actively decoding request, then we need to update the visible sample counts
    // immediately; else we are feeding ahead and the count will be updated by AdvanceDecodeState().
    if (mFeedSlot == mDecodeSlot)
    {
        mDecodeSlotSamplesDecoded = pRequestDesc->decoderSkip;
    }

    AdvanceSlot(&mFeedSlot);

    return requestHandle;
}

/**
  \brief Releases the decoder: the type's release event, the block-based sample buffer storage, then the instance.
         Not in the reconstruction (the PC port needs its definition to link): the steps follow DecoderFactory's
         abort path ("mSampleBufferStorage is freed by Release") and the binary's Delete<Decoder *> (0x83163710);
         UNPROVEN.
*/
void Decoder::Release()
{
    System *pSystem = GetSystem();
    if (mpReleaseEvent)
        mpReleaseEvent(this);
    if (mSampleBufferStorage)
        pSystem->Free(mSampleBufferStorage);
    pSystem->Delete(this);
}

} // namespace core
} // namespace audio
} // namespace rw
