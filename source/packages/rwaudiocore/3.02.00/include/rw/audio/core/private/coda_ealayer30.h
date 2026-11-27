// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The HELPER_ copy of the CODA MPEG layer 3 / EA Layer 3 decoder that the EA Layer 3 (version 3.0) decoder plug-in
/// uses (rw::audio::core::EaLayer3Dec, decoders\ealayer30): the same code as SND9's Snd::CMpegBase / CMpegLayer3Base /
/// CEALayer3 (9\extern\coda\cmn\lbmpeg.h) with every name prefixed HELPER_, but built on the newer layer 3 stages
/// of mpegcommon (batched requantization through SToPowerOf4over3, System memory), and the float sample decoder
/// HELPER_CEALayer3DecF that decodes interleaved channel pairs into a SampleBuffer.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name and the
/// LoadBitRegister/GetBits inlines come from the Skate 2 PDB (coda_ealayer30.h:268, 277; Skate It :267, 276), the
/// classes from the Skate 2 PDB's HELPER_ types, whose layouts match this binary's code (HELPER_CMpegBase 0x48,
/// HELPER_CMpegLayer3Base 0x1D0, HELPER_CEALayer3 0x1D4, EaLayer3DecoderInstance 0x1F4, HELPER_CEALayer3DecF 0x1C).
/// That EaLayer3DecoderInstance is declared here is UNPROVEN (its users are helper_ealayer3decf.cpp and
/// decealayer3.cpp).

#ifndef RW_AUDIO_CORE_PRIVATE_CODA_EALAYER30_H
#define RW_AUDIO_CORE_PRIVATE_CODA_EALAYER30_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

class SampleBuffer;

// Result codes of the decoders (Snd's CODA_OK / CODAERR_NOT_READY with the HELPER_ prefix; reconstructed names).
const int HELPER_CODA_OK = 0;
const int HELPER_CODAERR_NOT_READY = -1;

/// Decoder delay in samples of MPEG audio layers 1 to 3 (index 0 unused), skipped at the start of a stream
/// (Skate 2 PDB: a module static of the decoders unit).
const int HELPER_MPEG_AUDIO_LAYER_LATENCY[] = { 0, 481, 481, 1105 };

/// The layer 3 block type the decoders test by name (the Skate 2 PDB lists only this enumerator).
enum HELPER_BlockType
{
    HELPER_BLOCKTYPE_SHORT = 2
};

/// One entry of a Huffman "count1" table: decoded value and code length.
struct HELPER_HuffEntry
{
    unsigned char value;
    unsigned char length;
};

/// A big-values Huffman decoding table (HELPER_CMpegLayer3Base::sHuffTables).
struct HELPER_HuffTable
{
    const short *pEntries;
};

/// A count1 Huffman decoding table (HELPER_CMpegLayer3Base::sHuffCountTables).
struct HELPER_HuffCountTable
{
    const HELPER_HuffEntry *pEntries;
    unsigned short maxCodeBits;
    unsigned short maxCodeShifter;
};

/// Scale factor band boundaries of one sample rate: long blocks (l) and short blocks (s).
struct HELPER_SBI
{
    short l[23];
    unsigned char s[14];
};

/// The layer 3 alias reduction butterfly coefficients.
struct HELPER_AntiAliasCoefficients
{
    float cs[8];
    float ca[8];
};

/// Side information of one granule and channel.
struct HELPER_GranuleInfo
{
    unsigned short part2And3Length;
    unsigned short bigValues;
    unsigned short scaleFacCompress;
    unsigned char globalGain;
    unsigned char windowSwitchingFlag;
    unsigned char blockType;
    unsigned char mixedBlockFlag;
    unsigned char region0Count;
    unsigned char region1Count;
    unsigned char tableSelect[3];
    unsigned char count1TableSelect;
    unsigned char subBlockGain[3];
    unsigned char preFlag;
    unsigned int scaleFacScale;
};

/// Scale factors of one channel: long block bands and the three windows of short block bands.
struct HELPER_Layer3ScaleFactors
{
    short longBlock[23];
    short shortBlock[3][13];
};

/// Frame side information that is not per granule: main data offset and scale factor selection per channel.
struct HELPER_Layer3SideInfo
{
    unsigned int mainDataBegin;
    struct
    {
        unsigned char scfsi[4];
    } ch[2];
};

/// Per-frame scratch data of the layer 3 decoder (lives on the stack of the decode functions: mpTemp).
struct HELPER_Layer3Temp
{
    HELPER_Layer3SideInfo sideInfo;
};

/// Base of the MPEG audio frame decoders: frame header parsing, the big-endian bit reader over the frame data and
/// the polyphase synthesis filter bank.
class HELPER_CMpegBase
{
    typedef float PolySynthHistoryF[2][288];
    typedef short PolySynthHistoryS[2][288];

public:
    int Real_mSampFreq;
    int mSampFreq;
    int mBitRate;
    int cFrameSize;
    unsigned short mFrameSamples;
    unsigned char mLayer;

protected:
    unsigned char *mBufPtr;
    unsigned char *mBufPtrBase;
    unsigned char *mBufPtrNext;
    unsigned int mShiftReg;
    int mShiftRegBits;
    unsigned char mBandOffset[2];
    unsigned char mMPEG25;
    unsigned char mLSF;
    unsigned char sfreq;
    unsigned char max_gr;
    unsigned char mVersion;
    unsigned char mErrorProt;
    unsigned char mBitRateIdx;
    unsigned char mSampFreqIdx;
    unsigned char mPadding;
    unsigned char mMode;
    unsigned char mModeExt;
    unsigned char mCopyright;
    unsigned char mOriginal;
    static const unsigned short sSampleRateTable[];
    static const unsigned char sNumSfbBlock[6][3][4];

public:
    unsigned char mOpened;
    unsigned char mChannels;
    unsigned int mHeader;

protected:
    /// Synthesis filter history (allocated by OpenSynth): float, or 16-bit for the MMX path.
    union
    {
        float (*mpPolySynthHistoryF)[2][288];
        short (*mpPolySynthHistoryS)[2][288];
    };

public:
    HELPER_CMpegBase();

    virtual ~HELPER_CMpegBase();

    virtual int ProcessHeader(unsigned int hdr);

    virtual int Open(void *mybuf, int fileSize);

    int Close();

    virtual void Seek(void *buf);

protected:
    void Reset();

    int DecodeHeader();

    int OpenSynth();

    void CloseSynth();

    void PolySynth(int channel, float *pSamples, float *pBand);

    void PolySynthSSE(int channel, float *pSamples, float *pBand);

    void PolySynthMMX(int channel, float *pSamples, short *pBand);

    /**
      \brief Refills the bit register from the frame data until it holds at least 24 bits.
    */
    // 0x8314BA88
    void LoadBitRegister()
    {
        while (mShiftRegBits < 24)
        {
            mShiftReg |= *mBufPtr++ << (24 - mShiftRegBits);
            mShiftRegBits += 8;
        }
    }

    /**
      \brief Reads the next bits of the frame data (most significant bit first).
      \param n  Number of bits, 1 to 24.
      \return   The bits, right-aligned.
    */
    // 0x8314BAD8
    unsigned int GetBits(int n)
    {
        while (mShiftRegBits < n)
        {
            mShiftReg |= *mBufPtr++ << (24 - mShiftRegBits);
            mShiftRegBits += 8;
        }
        mShiftRegBits -= n;
        unsigned int bits = mShiftReg;
        mShiftReg <<= n;
        return bits >> (32 - n);
    }

    short GetBitsSafely(int n);

    unsigned int GetBitPos();

    void RewindBits(int numBits);

    int GetHeader();

    virtual int OpenLayer();

    int CloseLayer();

    void get_sb_stereo(int numBands, char (*bitAlloc)[2], unsigned int (*scaleIndex)[32], short *samples,
                       const int *allocTable);

    void get_sb_mono(int numBands, char *bitAlloc, unsigned int *scaleIndex, short *samples, const int *allocTable);
};

/// Layer 3 part of the EA Layer 3 decoder: Huffman tables, requantization, stereo processing, reordering, alias
/// reduction and the hybrid filter bank.
class HELPER_CMpegLayer3Base : public HELPER_CMpegBase
{
    typedef float PrevBlockX4[8][18][4];

protected:
    static const HELPER_HuffTable sHuffTables[];
    static const unsigned char sHuffTableLinearBits[];
    static const HELPER_HuffCountTable sHuffCountTables[];
    static const char slen[2][16];
    static const HELPER_SBI sfBandIndex[6];
    static const float sTwoToNegativeQuarterPower[256];
    static const float *spTwoToNegativeQuarterPower2;
    static const HELPER_AntiAliasCoefficients sAntiAliasCoefficients;
    static const float sToPowerOf4over3Coefficients0To31[32];
    /// Per range of quantized values, the coefficients SToPowerOf4over3 approximates x^(4/3) with.
    float *sToPowerOf4over3Coefficients[9];
    HELPER_Layer3Temp *mpTemp;
    HELPER_GranuleInfo mGranuleInfo[2][2];
    HELPER_Layer3ScaleFactors mScaleFactors[2];
    float (*mpPrevBlockX4)[8][18][4];
    int mFrameStart;

public:
    HELPER_CMpegLayer3Base();

    virtual ~HELPER_CMpegLayer3Base();

protected:
    void SToPowerOf4over3(int SToPowerOf4over3Count, short *pSToPowerOf4over3Input, float *pSToPowerOf4over3Results);

    void i_stereo_k_values(unsigned int is_pos, unsigned int io_type, unsigned int i, float k[][576]);

    void Dequantize(unsigned int ch, unsigned int gr, float samples[]);

    void Reorder(unsigned int ch, unsigned int gr, float inputSamples[], float outputSamples[]);

    void Stereo(int gr, float samples[][32][18]);

    void AntiAlias(unsigned int ch, unsigned int gr, float samples[]);

    void Hybrid(int ch, int gr, float outputSamples[][18][4]);

    void HELPER_FrequencyInversion(float *samples);
};

/// EA Layer 3 decoder: layer 3 granules in EA's own framing (no MPEG frame headers or bit reservoir); decodes
/// into mpDecodedFrame.
class HELPER_CEALayer3 : public HELPER_CMpegLayer3Base
{
public:
    float *mpDecodedFrame;

    HELPER_CEALayer3();

    virtual ~HELPER_CEALayer3();

    virtual int ProcessHeader(unsigned int hdr);

    virtual int Open(void *mybuf, int fileSize);

    virtual int Decode();

protected:
    int DecodeMono(float *pOutputSamples);

    int DecodeStereo(float *pOutputSamples);

    bool GetSideInfo(unsigned int gr);

    void GetScaleFactors(int ch, int gr);

    void GetLsfScaleData(int ch, int gr, unsigned char scaleFacBuf[]);

    void GetLsfScaleFactors(int ch, int gr);

    void DecodeHuffman(int ch, int gr, float output[], int part2_start);
};

/// One HELPER_CEALayer3 decoder with its output state: the granule decoded last (mDecodedCount samples from
/// mDecodedStart), the latency still to skip, and an optional block of uncompressed samples that replaces part of
/// the granule (mpRawIntData: mRawSamples per channel written at mRawOffset). Its constructor and destructor are
/// implicit (0x8318B370, 0x8318B308).
class EaLayer3DecoderInstance
{
public:
    HELPER_CEALayer3 mDecoder;
    int mDecodedCount;
    int mDecodedStart;
    int mLatency;
    bool mReset;
    float *mpRawIntData;
    int mRawSamples;
    int mRawOffset;
    int mRawSamplesConsumed;
};

/// Float sample decoder for EA Layer 3 data with any number of channels: each pair of channels has its own
/// decoder instance; Feed hands it a block of data, Decode decodes it into a SampleBuffer.
class HELPER_CEALayer3DecF
{
    static const int EALAYER3_BLOCKSAMPLES;
    unsigned char *mInputData;
    int mMaxSamples;
    int mNumChannels;
    float **mppResidueArrays;
    int mResidueArrayInstances;
    EaLayer3DecoderInstance *pDecoderInstanceArray;
    int decoderInstanceCount;

public:
    HELPER_CEALayer3DecF();

    ~HELPER_CEALayer3DecF();

    int Feed(void *pSampleData, int numSamples, int numChannels);

    int Decode(SampleBuffer *pSampleBuffer, int *pSamplesDecoded);

    void Reset();

    int GetNumChannels();

private:
    int DecodeGranules(float *dstArray1, float *dstArray2, int decoderIndex, int granuleCount, int *framesDecoded);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_CODA_EALAYER30_H
