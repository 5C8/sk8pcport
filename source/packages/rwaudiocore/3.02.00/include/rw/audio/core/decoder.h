// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Decoder, the base of the audio decoders: queued decode requests (feed slots) decoded into a SampleBuffer.

#ifndef RW_AUDIO_CORE_DECODER_H
#define RW_AUDIO_CORE_DECODER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class SampleBuffer;
class System;

/// Base of the decoders. Feed queues a request (source data, sample count, seek data) in a ring of request
/// slots and returns its slot as a RequestHandle; Decode decodes from the current slot into a SampleBuffer
/// through the decoder type's event functions (DecoderDesc). The request array and the sample buffer live in
/// the same instance block, at mRequestDescOffset and mSampleBufferOffset.
class Decoder
{
    typedef unsigned char RequestHandle;
public:
    /// Whether a request starts a new stream or continues the previous one.
    enum FeedType
    {
        FEEDTYPE_NEW = 0,
        FEEDTYPE_CONTINUE = 1,
    };

    /// One queued decode request.
    struct RequestDesc
    {
        void *pSrc;
        void *pSeekData;
        int decoderSkip;
        int numSamples;
        unsigned char feedType;
        unsigned char seekDataVersion;
    };

private:
    System *mpSystemUseGetSystemAccessor;
    void *mpDecoder;
    void (*mpReleaseEvent)(Decoder *);
    void *mSampleBufferStorage;
    int (*mpDecodeEvent)(Decoder *, SampleBuffer *, int);
    unsigned int mGuid;
    int mDecodeSlotSamplesDecoded;
    unsigned int mInstanceSize;
    unsigned int mRequestDescOffset;
    unsigned int mSampleBufferOffset;
    unsigned short mDecodedSamplesAvailable;
    unsigned char mNumChannels;
    unsigned char mFeedSlot;
    unsigned char mPrepareSlot;
    unsigned char mDecodeSlot;
    unsigned char mMaxSlots;
    unsigned char mIsBlockBased;

public:
    /**
      \brief Returns a decoder saved in place: the decoder memory needs no conversion on this platform.
      \param pDecoder      The decoder's memory.
      \param pMemLs        Local store copy of the decoder (unused).
      \param instanceSize  Size of the decoder instance (unused).
      \param pSystem       The audio core system (unused).
      \return              pDecoder.
    */
    // 0x83128048
    static Decoder *LoadDecoder(void *pDecoder, void *pMemLs, int instanceSize, System *pSystem)
    {
        (void)pMemLs;
        (void)instanceSize;
        (void)pSystem;
        return static_cast<Decoder *>(pDecoder);
    }

    // 0x83128050
    void SaveDecoder()
    {
    }

    unsigned char Feed(void *, int, Decoder::FeedType, int, void *, int);

    int Decode(SampleBuffer *, int);

    /**
      \brief Gives the samples a request still has to decode.
      \param requestHandle  The request (Feed's handle).
      \return               0 for a free request; for the request being decoded its samples less those decoded so far,
                            for a queued one its samples less its decoder skip.
    */
    // 0x83164BA8
    int GetSamplesRemaining(unsigned char requestHandle)
    {
        RequestDesc *pRequestDesc = GetRequestDesc(requestHandle);
        if (pRequestDesc->numSamples == 0)
            return 0;

        if (requestHandle == mDecodeSlot)
            return pRequestDesc->numSamples - mDecodeSlotSamplesDecoded;

        return pRequestDesc->numSamples - pRequestDesc->decoderSkip;
    }

    void Release();

    // 0x83128058
    unsigned int GetInstanceSize()
    {
        return mInstanceSize;
    }

protected:
    // 0x83128080
    virtual void FeedEvent(unsigned char requestHandle)
    {
        (void)requestHandle;
    }

    // 0x83128060
    System *GetSystem()
    {
        return mpSystemUseGetSystemAccessor;
    }

    // 0x83128068
    unsigned int GetChannels()
    {
        return mNumChannels;
    }

    /**
      \brief Takes the request in the prepare slot and steps the slot on.
      \return  The request, or NULL if that slot holds none (numSamples 0).
    */
    // 0x83164C90
    Decoder::RequestDesc *GetCurrentRequestDesc()
    {
        RequestDesc *pRequestDesc = GetRequestDesc(mPrepareSlot);
        if (pRequestDesc->numSamples == 0)
        {
            return 0;
        }

        AdvanceSlot(&mPrepareSlot);
        return pRequestDesc;
    }

    /// Restarts preparing at the request after the one being decoded (EaXmaDec's recovery from a stalled context).
    // 0x83164CF0
    void ResetPrepareSlot()
    {
        mPrepareSlot = mDecodeSlot;
        AdvanceSlot(&mPrepareSlot);
    }

    /**
      \brief Returns the request in the decode slot.
      \return  The request, or NULL if that slot holds none (numSamples 0).
    */
    // 0x83164D28
    const Decoder::RequestDesc *GetDecodingRequestDesc()
    {
        const RequestDesc *pRequestDesc = GetRequestDesc(mDecodeSlot);
        if (pRequestDesc->numSamples == 0)
        {
            return 0;
        }

        return pRequestDesc;
    }

    void AdvanceDecodeState(int);

    // 0x83128070
    Decoder()
    {
    }

    // 0x83128088 (deleting destructor 0x83128130)
    virtual ~Decoder()
    {
    }

private:
    friend class System;
    friend class DecoderExtended;
    friend class DecoderRegistry;

    // 0x83128098
    void SetSystem(System *system)
    {
        mpSystemUseGetSystemAccessor = system;
    }

    /// The request slots, at mRequestDescOffset in the decoder's instance block.
    // 0x831280A0
    Decoder::RequestDesc *GetRequestDescArray()
    {
        return reinterpret_cast<RequestDesc *>(reinterpret_cast<char *>(this) + mRequestDescOffset);
    }

    // 0x831280B0
    Decoder::RequestDesc *GetRequestDesc(unsigned int slot)
    {
        RequestDesc *pRequestDescArray = GetRequestDescArray();
        return &pRequestDescArray[slot];
    }

    // 0x831280D0
    void SetChannels(unsigned int numChannels)
    {
        mNumChannels = static_cast<unsigned char>(numChannels);
    }

    /// The sample buffer, at mSampleBufferOffset in the decoder's instance block.
    // 0x831280D8
    SampleBuffer *GetSampleBuffer()
    {
        return reinterpret_cast<SampleBuffer *>(reinterpret_cast<char *>(this) + mSampleBufferOffset);
    }

    /**
      \brief Steps a slot index to the next request slot, wrapping at mMaxSlots.
      \param pSlot  The slot index (mFeedSlot, mPrepareSlot or mDecodeSlot), advanced in place.
      \return       The request in the new slot.
    */
    // 0x831280E8
    Decoder::RequestDesc *AdvanceSlot(unsigned char *pSlot)
    {
        (*pSlot)++;
        if (*pSlot >= mMaxSlots)
            *pSlot = 0;
        RequestDesc *pRequestDescArray = GetRequestDescArray();
        return &pRequestDescArray[*pSlot];
    }
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_DECODER_H
