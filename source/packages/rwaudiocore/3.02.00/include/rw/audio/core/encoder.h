// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::Encoder, the base of the audio encoders (VBR or CBR bit rate management), and EncoderDesc,
/// the registration record of an encoder type.

#ifndef RW_AUDIO_CORE_ENCODER_H
#define RW_AUDIO_CORE_ENCODER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class Encoder;
class System;

/// Registration record of an encoder type (here as in the 2.11.00 reference; Encoder::IsSeekable reads it).
struct EncoderDesc
{
    unsigned int guid;
    Encoder *(*CreateInstance)(int, int, System *);
    void *listNode;
    unsigned short maxLatency;
    unsigned char seekDataVersion;
    bool isSeekable;
};

/// Base of the audio encoders: Encode/Flush turn float samples into the codec's data, with the bit rate set
/// as a VBR quality or a CBR rate; the system, encoder description, channel count and sample rate are set by
/// the EncoderRegistry that creates it.
class Encoder
{
public:
    /// Variable or constant bit rate.
    enum BitRateManagement
    {
        BITRATEMANAGEMENT_USINGVBR = 0,
        BITRATEMANAGEMENT_USINGCBR = 1,
    };

protected:
    float mAverageDataRate;
    float mVbrQuality;
    int mCbrRate;
private:
    System *mpSystem;
    EncoderDesc *mpEncoderDesc;
    int mSampleRate;
    unsigned char mNumChannels;
    unsigned char mBitRateManagement;

public:
    virtual int Encode(float *, unsigned char *, int, int *, void *, int *) = 0;

    virtual int Flush(unsigned char *, int *, void *, int *) = 0;

    virtual int GetDataRateOverhead();

    float GetAverageDataRate();

    int GetEncodeMemoryRequired(int);

    virtual int GetSeekMemoryRequired(int);

    // 0x831281A0
    bool IsSeekable()
    {
        return mpEncoderDesc->isSeekable;
    }

    int GetSeekDataVersion();

    unsigned short GetMaxLatency();

    void SetVbrQuality(float);

    /**
      \brief Selects constant bit rate encoding at a given rate.
      \param bitsPerSecond  The bit rate.
    */
    // 0x831281B0
    void SetCbrRate(int bitsPerSecond)
    {
        mCbrRate = bitsPerSecond;
        mBitRateManagement = BITRATEMANAGEMENT_USINGCBR;
    }

    virtual void Release();

protected:
    // 0x831281C0
    void SetSystem(System *system)
    {
        mpSystem = system;
    }

    // 0x831281C8
    System *GetSystem()
    {
        return mpSystem;
    }

    // 0x831281D0
    int GetChannels()
    {
        return mNumChannels;
    }

    int GetSampleRate();

    Encoder::BitRateManagement GetBitRateManagement();

    // 0x831281D8
    Encoder()
    {
    }

    // 0x831281E8 (deleting destructor 0x83128210)
    virtual ~Encoder()
    {
    }

private:
    friend class EncoderRegistry;
    friend class EncoderExtended;

    // 0x831281F8
    void SetChannels(int numChannels)
    {
        mNumChannels = static_cast<unsigned char>(numChannels);
    }

    // 0x83128200
    void SetSampleRate(int sampleRate)
    {
        mSampleRate = sampleRate;
    }

    // 0x83128208
    void SetEncoderDesc(EncoderDesc *pEncoderDesc)
    {
        mpEncoderDesc = pEncoderDesc;
    }
};

/// Standalone encoder for application code: wraps an Encoder and also takes 16-bit samples (one buffer per channel),
/// which it converts to interleaved floats in blocks. Created by EncoderRegistry::EncoderExtendedFactory.
class EncoderExtended
{
    Encoder *mpEncoder;

public:
    // Array parameter (mangled Q); overloads in the 2.11.00 reference's order (the PDB lists them reversed).
    int Encode(float *pSampleData, unsigned char *pEncodedData, int numSamplesIn, int *pBytesEncoded, void *pSeekData,
               int *pSeekDataBytes);

    int Encode(short *pSampleData[], unsigned char *pEncodedData, int numSamplesIn, int *pBytesEncoded, void *pSeekData,
               int *pSeekDataBytes);

    int Flush(unsigned char *pEncodedData, int *pBytesEncoded, void *pSeekData, int *pSeekDataBytes);

    int GetDataRateOverhead();

    float GetAverageDataRate();

    int GetEncodeMemoryRequired(int);

    int GetSeekMemoryRequired(int);

    bool IsSeekable();

    int GetSeekDataVersion();

    unsigned short GetMaxLatency();

    void SetVbrQuality(float);

    void SetCbrRate(int);

    void Release();

protected:
    static void TranslateS16ToF32(short *pSrc[], float *pDst, int channels, int numSamples);

    // 0x83128258
    void SetEncoder(Encoder *encoder)
    {
        mpEncoder = encoder;
    }

    // 0x83128260
    Encoder *GetEncoder()
    {
        return mpEncoder;
    }

private:
    friend class EncoderRegistry;

    static EncoderExtended *CreateInstance(System *);

    ~EncoderExtended();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_ENCODER_H
