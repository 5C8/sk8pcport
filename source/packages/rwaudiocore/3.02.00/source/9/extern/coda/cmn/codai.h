// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Internals of CODA, the SND9 decoder library (namespace Snd): the 16-bit destination decoder interface, the
/// integer PCM decoders built on it (the generic players' AIFF and WAVE formats), and the EA-XA and MicroTalk float
/// block decoders the mixer's unpack filters use.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// the Skate 2 PDB module file lists (rwaudiocore 4.04.00, source\9\extern\coda\cmn\codai.h); the classes and their
/// layouts from the Skate 2 PDB's Snd types, checked against the 3.02.00 constructors, Feed/GetState/SetState and
/// vtables. Which classes this header declared is UNPROVEN: the inline destructors below are emitted in one header
/// block right before lbmpeg.h's (both first included by sdriver.cpp), and the integer decoders are shared by the
/// sig*decs16.cpp files.

#ifndef CODAI_H
#define CODAI_H

#if defined _MSC_VER
    #pragma once
#endif

#include "../include/coda.h"

namespace Snd {

/// Interface of a decoder that writes 16-bit samples: Feed hands it the source data, Decode converts up to a
/// number of frames into one buffer per channel, SetState restores the decoder's state.
class CShortDestDecoder
{
public:
    virtual int Feed(void *pSrc, int sampleDataSize, int numSamples) = 0;

    virtual int Decode(short *pDst[], int numFrames) = 0;

    virtual void SetState(short *pState) = 0;

protected:
    // 0x8312AA30
    CShortDestDecoder()
    {
    }

    // 0x8312AA40
    virtual ~CShortDestDecoder()
    {
    }
};

/// Decoder of signed 16-bit big-endian integer PCM to 16-bit samples (AIFF). The state is the channel count.
class CSign16BigIntDecS16 : public Snd::CShortDestDecoder
{
    unsigned char *mpSrc;
    short *mpDst;
    int mRemainingSamples;
    int mSampleDataSize;
    short mChannels;

public:
    CSign16BigIntDecS16();

    // 0x831395E0
    virtual ~CSign16BigIntDecS16()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    virtual int Feed(void *pSrc, int sampleDataSize, int numSamples);

    virtual int Decode(short *pDst[], int numFrames);

    int GetState();

    virtual void SetState(short *pState);
};

/// Decoder of signed 16-bit little-endian integer PCM to 16-bit samples (WAVE). The state is the channel count.
class CSign16IntDecS16 : public Snd::CShortDestDecoder
{
    unsigned char *mpSrc;
    short *mpDst;
    int mRemainingSamples;
    int mSampleDataSize;
    short mChannels;

public:
    CSign16IntDecS16();

    // 0x83139740
    virtual ~CSign16IntDecS16()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    virtual int Feed(void *pSrc, int sampleDataSize, int numSamples);

    virtual int Decode(short *pDst[], int numFrames);

    int GetState();

    virtual void SetState(short *pState);
};

/// Decoder of signed 24-bit big-endian integer PCM to 16-bit samples (AIFF). The state is the channel count.
class CSign24bIntDecS16 : public Snd::CShortDestDecoder
{
    unsigned char *mpSrc;
    short *mpDst;
    int mRemainingSamples;
    int mSampleDataSize;
    short mChannels;

public:
    CSign24bIntDecS16();

    // 0x831398B0
    virtual ~CSign24bIntDecS16()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    virtual int Feed(void *pSrc, int sampleDataSize, int numSamples);

    virtual int Decode(short *pDst[], int numFrames);

    int GetState();

    virtual void SetState(short *pState);
};

/// Decoder of signed 24-bit little-endian integer PCM to 16-bit samples (WAVE). The state is the channel count.
class CSign24IntDecS16 : public Snd::CShortDestDecoder
{
    unsigned char *mpSrc;
    short *mpDst;
    int mRemainingSamples;
    int mSampleDataSize;
    short mChannels;

public:
    CSign24IntDecS16();

    // 0x83139A18
    virtual ~CSign24IntDecS16()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    virtual int Feed(void *pSrc, int sampleDataSize, int numSamples);

    virtual int Decode(short *pDst[], int numFrames);

    int GetState();

    virtual void SetState(short *pState);
};

/// Decoder of signed 8-bit integer PCM to 16-bit samples (AIFF). The state is the channel count.
class CSign8IntDecS16 : public Snd::CShortDestDecoder
{
    unsigned char *mpSrc;
    short *mpDst;
    int mRemainingSamples;
    int mSampleDataSize;
    short mChannels;

public:
    CSign8IntDecS16();

    // 0x83139B80
    virtual ~CSign8IntDecS16()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    virtual int Feed(void *pSrc, int sampleDataSize, int numSamples);

    virtual int Decode(short *pDst[], int numFrames);

    int GetState();

    virtual void SetState(short *pState);
};

/// Decoder of unsigned 8-bit integer PCM to 16-bit samples (WAVE). The state is the channel count.
class CUnSign8IntDecS16 : public Snd::CShortDestDecoder
{
    unsigned char *mpSrc;
    short *mpDst;
    int mRemainingSamples;
    int mSampleDataSize;
    short mChannels;

public:
    CUnSign8IntDecS16();

    // 0x83139CE0
    virtual ~CUnSign8IntDecS16()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    virtual int Feed(void *pSrc, int sampleDataSize, int numSamples);

    virtual int Decode(short *pDst[], int numFrames);

    int GetState();

    virtual void SetState(short *pState);
};

/// EA-XA decoder state carried across blocks: the last two decoded samples.
struct XAFSTATE
{
    float sample1;
    float sample2;
};

/// Working variables of the EA-XA float decoder: the samples left over from the last block (residual, presidue)
/// and the current block's decoded samples.
struct EAXAVARSF
{
    int residual;
    int numsamples;
    int sampledatasize;
    float *presidue;
    float xablockprev[2];
    float xablock[30];
};

/// One EA-XA decode request: frame count, the two history samples, source and float destination.
struct MXAPACKETF
{
    int numframes;
    float sample1;
    float sample2;
    unsigned char *psrc;
    float *pdst;
};

/// Decoder of EA-XA ADPCM blocks to float samples (the mixer's xa unpack filters).
class CEAXABLKDecf
{
    void (*decodexa)(Snd::MXAPACKETF *);
    Snd::EAXAVARSF xav;
    Snd::MXAPACKETF xap;

public:
    CEAXABLKDecf();

    // 0x8312AA28
    ~CEAXABLKDecf()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    int Feed(void *pSrc, int sampleDataSize, int numSamples);

    int Decode(float *pDst[], int numFrames);

    Snd::XAFSTATE GetState();

    void SetState(Snd::XAFSTATE *pState);
};

/// MicroTalk decoder state: the bit reader, mode, quantizer steps, filter coefficients and the sample history.
struct UTALKSTATE_CODA
{
    unsigned char *dataptr;
    unsigned int shiftreg;
    int bitcount;
    int mode;
    int voicing_threshold;
    float stepval[64];
    float coeff[12];
    float output[12];
    float history[324];
    float data[432];
};

/// MicroTalk decoder state saved and restored by GetState/SetState.
struct MTFSTATE
{
    unsigned int shiftreg;
    unsigned int bufframes;
    int doWholeInit;
};

/// Decoder of MicroTalk (EA speech codec) blocks to float samples (the mixer's mt unpack filters).
class CMTBLKDecf
{
    Snd::UTALKSTATE_CODA mutstate;
    unsigned int mbufframes;
    unsigned char *mpSrc;
    float *mpDst;
    short mRawframes;
    short mOffset;
    int mRemainingSamples;
    int mSampleDataSize;
    int mdoWholeInit;
    int mHasPCMData;
    int mCodecVersion;

public:
    CMTBLKDecf();

    // 0x8312AA98
    ~CMTBLKDecf()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    int Feed(void *pSrc, int sampleDataSize, int numSamples);

    int Decode(float *pDst[], int numFrames);

    Snd::MTFSTATE GetState();

    void SetState(Snd::MTFSTATE *pState, int unused);

    void SetCodecVersion(int codecVersion);

private:
    void initmut(unsigned char *pSrc, Snd::UTALKSTATE_CODA *pState, int doWholeInit);
};

} // namespace Snd

#endif // CODAI_H
