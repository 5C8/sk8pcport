// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 CODA MPEG audio decoder (namespace Snd): the MPEG layer 3 and EA Layer 3 bitstream decoders, their
/// bit reservoir, and the float sample decoders the CODA layer wraps around them (CMpegL3DecF, CEALayer3DecF).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// the Skate 2 PDB module file list of rwaudiocore 4.04.00 (BB_runtime.rwaudiocore_9), the classes from the Skate 2
/// PDB's Snd types, whose layouts match this binary's code except where noted (CMpegL3DecF). Which of the SND9
/// headers declared these classes is UNPROVEN: Skate It's copy of the same code (rwmovie 3.01.01, namespace
/// rw::movie::Snd) has them, CEALayer3DecF included, in decoders\coda\coda.h.

#ifndef LBMPEG_H
#define LBMPEG_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Snd {

// Result codes of the CODA decoders (names as in rwaudiocore 2.11.00's private/mpegcommon.h).
const int CODA_OK = 0;
const int CODAERR_NOT_READY = -1;
const int CODAERR_UNSUPPORTED = -2;

/// Decoder delay in samples of MPEG audio layers 1 to 3 (index 0 unused), skipped at the start of a stream.
/// (Skate 2 PDB: a module static of rwaudiocore; the binary's copy is .rdata 0x8226F038.)
const int MPEG_AUDIO_LAYER_LATENCY[] = { 0, 481, 481, 1105 };

/// The layer 3 block type the decoders test by name (the Skate 2 PDB lists only this enumerator).
enum BlockType
{
    BLOCKTYPE_SHORT = 2
};

/// Nonzero selects the 16-bit (MMX) synthesis path; the CMpegBase_DecodeMethod initializer clears it.
extern int MPEGuse_MMX;

/// One entry of a Huffman "count1" table: decoded value and code length.
struct HuffEntry
{
    unsigned char value;
    unsigned char length;
};

/// A big-values Huffman decoding table (CMpegLayer3Base::sHuffTables).
struct HuffTable
{
    const short *pEntries;
};

/// A count1 Huffman decoding table (CMpegLayer3Base::sHuffCountTables).
struct HuffCountTable
{
    const HuffEntry *pEntries;
    unsigned short maxCodeBits;
    unsigned short maxCodeShifter;
};

/// Scale factor band boundaries of one sample rate: long blocks (l) and short blocks (s).
struct SBI
{
    short l[23];
    unsigned char s[14];
};

/// The layer 3 alias reduction butterfly coefficients.
struct AntiAliasCoefficients
{
    float cs[8];
    float ca[8];
};

/// Layer 2 allocation table entry (bits and step); used only by the layer 2 decoder, which this build never emits.
struct al_table
{
    short bits;
    short d;
};

/// Side information of one granule and channel (MPEG layer 3 / EA Layer 3).
struct GranuleInfo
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
struct Layer3ScaleFactors
{
    short longBlock[23];
    short shortBlock[3][13];
};

/// Frame side information that is not per granule: main data offset and scale factor selection per channel.
struct Layer3SideInfo
{
    unsigned int mainDataBegin;
    struct
    {
        unsigned char scfsi[4];
    } ch[2];
};

/// Per-frame scratch data of the layer 3 decoders (lives on the stack of the decode functions: mpTemp).
struct Layer3Temp
{
    Layer3SideInfo sideInfo;
};

/// Bit reservoir of the MPEG layer 3 decoder: a 2048-byte ring buffer of main data bytes read back bit by bit.
class Bit_Reserve
{
public:
    /// Constructs an empty reservoir.
    // 0x83165FF8
    Bit_Reserve()
    {
        reset();
    }

    // 0x8312AAA0
    ~Bit_Reserve()
    {
    }

    void reset();

    unsigned int hsstell() const;

    unsigned int hgetbits(unsigned int N);

    unsigned int hget1bit();

    void hputbuf(int value);

    void rewindNbits(int numBits);

    void rewindNbytes(int numBytes);

private:
    unsigned int mInPtr;
    unsigned int mOutPtr;
    unsigned int mCached;
    unsigned int mCacheData;
    unsigned char mBuffer[2048];
};

/// Base of the MPEG audio frame decoders: frame header parsing, the big-endian bit reader over the frame data and
/// the polyphase synthesis filter bank.
class CMpegBase
{
    typedef float PolySynthHistoryF[2][288];
    typedef short PolySynthHistoryS[2][288];

public:
    CMpegBase();

    virtual ~CMpegBase();

    virtual int ProcessHeader(unsigned int hdr);

    virtual int Open(void *mybuf, int fileSize);

    virtual int Close();

    virtual void Seek(void *buf);

    int Real_mSampFreq;
    int mSampFreq;
    int mFrameSize;
    int mBitRate;
    int cFrameSize;
    unsigned char mLayer;

protected:
    void Reset();

    int DecodeHeader();

    int Decode_Layer1(float *pOutputSamples);

    int Decode_Layer2(float *pOutputSamples);

    void OpenSynth();

    void CloseSynth();

    void PolySynth(int channel, float *pSamples, float *pBand);

    void PolySynthSSE(int channel, float *pSamples, float *pBand);

    void PolySynthMMX(int channel, float *pSamples, short *pBand);

    int mSBlimit;
    int mJointSBlimit;

    void II_step_two(char *bitAlloc, float (*fraction)[2][32], char *scale, int x1, const al_table *allocTable);

    void II_step_twoMMX(const int *x, char *bitAlloc, short (*fraction)[2][32], char *scale,
                        const al_table *allocTable);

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
    /**
      \brief Refills the bit register from the frame data until it holds at least 24 bits.
    */
    // 0x8312AAA8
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
    // 0x8312AAF8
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

    int GetBitsSafely(int n);

    unsigned int GetBitPos();

    void RewindBits(int numBits);

    int GetHeader();

    virtual int OpenLayer();

    int CloseLayer();

    void get_sb_stereo(int numBands, char (*bitAlloc)[2], unsigned int (*scaleIndex)[32], short *samples,
                       const int *allocTable);

    void get_sb_mono(int numBands, char *bitAlloc, unsigned int *scaleIndex, short *samples, const int *allocTable);

    /// Synthesis filter history (allocated by OpenSynth): float, or 16-bit for the MMX path.
    union
    {
        float (*mpPolySynthHistoryF)[2][288];
        short (*mpPolySynthHistoryS)[2][288];
    };
};

/// Layer 3 part shared by the MPEG and EA Layer 3 decoders: Huffman tables, requantization, stereo processing,
/// reordering, alias reduction and the hybrid filter bank.
class CMpegLayer3Base : public CMpegBase
{
    typedef float PrevBlockX4[8][18][4];

public:
    CMpegLayer3Base();

    virtual ~CMpegLayer3Base();

protected:
    static const HuffTable sHuffTables[];
    static const unsigned char sHuffTableLinearBits[];
    static const HuffCountTable sHuffCountTables[];
    static const char slen[2][16];
    static const SBI sfBandIndex[9];
    static const float sToPowerOf4over3[];
    static const float sTwoToNegativeQuarterPower[256];
    static const float *spTwoToNegativeQuarterPower2;
    static const AntiAliasCoefficients sAntiAliasCoefficients;
    Layer3Temp *mpTemp;
    GranuleInfo mGranuleInfo[2][2];
    Layer3ScaleFactors mScaleFactors[2];
    float (*mpPrevBlockX4)[8][18][4];
    int mFrameStart;

    void i_stereo_k_values(unsigned int is_pos, unsigned int io_type, unsigned int i, float k[][576]);

    void Dequantize(unsigned int ch, unsigned int gr, float samples[]);

    void Reorder(unsigned int ch, unsigned int gr, float inputSamples[], float outputSamples[]);

    void Stereo(int gr, float samples[][32][18]);

    void AntiAlias(unsigned int ch, unsigned int gr, float samples[]);

    void Hybrid(int ch, int gr, float outputSamples[][18][4]);

    void FrequencyInversion(float *samples);
};

// Data reordering between the layer 3 stages (mpegl3base.cpp): 32 subbands x 18 lines into blocks of 4 subbands for
// the hybrid filter bank, frequency inversion of the odd subbands, and back into 18 time slots x 32 subbands.
void ReorderForVectoring(float pInput[], float pOutput[][18][4]);

void FrequencyInversionX4(float samples[][18][4]);

void ReorderForFPolySynth(float pInput[][18][4], float pOutput[][32]);

/// MPEG-1/2/2.5 layer 3 decoder: decodes one frame into mFrameBuf (both channels, 1152 samples each).
/// Its constructor and destructor are implicit (0x83179588 and 0x831795B8 in the binary).
class CMpegLayer3 : public CMpegLayer3Base
{
public:
    float mFrameBuf[2304];

    virtual int Decode(float *pOutputSamples);

    int Decode123(float *pOutputSamples);

protected:
    Bit_Reserve br;

    virtual int OpenLayer();

    int Decode_Layer3(float *pOutputSamples);

    bool GetSideInfo();

    void GetScaleFactors(unsigned int ch, unsigned int gr);

    void GetLsfScaleData(int ch, int gr, unsigned char scaleFacBuf[]);

    void GetLsfScaleFactors(int ch, int gr);

    void DecodeHuffman(int ch, int gr, float output[], int part2_start);
};

/// EA Layer 3 decoder: layer 3 granules in EA's own framing (no MPEG frame headers or bit reservoir); decodes
/// into mpDecodedFrame.
class CEALayer3 : public CMpegLayer3Base
{
public:
    CEALayer3();

    virtual ~CEALayer3();

    float *mpDecodedFrame;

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

/// CODA float sample decoder for MPEG layer 3 data: Feed hands it a buffer of frames, Decode returns up to the
/// requested number of samples per channel, skipping the decoder latency at the start.
/// (Skate 2's version adds mSkippedSamples and GetNumSkippedSamples; this one has neither: mReset is at 0x2DE0.)
class CMpegL3DecF
{
public:
    /// Constructs a decoder with no input, ready to open the first frame.
    // 0x831862C8
    CMpegL3DecF()
    {
        Reset();
    }

    // 0x83186308
    ~CMpegL3DecF()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    int Feed(void *pSampleData, int numBytes, int maxSamples);

    int Decode(float *pDstBuf[], int numSamples);

    void Reset();

private:
    CMpegLayer3 mDecoder;
    unsigned char *mInputData;
    int mInputSize;
    int mMaxSamples;
    int mDecodedCount;
    int mDecodedStart;
    int mLatency;
    bool mReset;
};

/// CODA float sample decoder for EA Layer 3 data (Feed/Decode like CMpegL3DecF).
class CEALayer3DecF
{
public:
    /// Constructs a decoder with no input, ready to open the first block.
    // 0x83186310
    CEALayer3DecF()
    {
        Reset();
    }

    // 0x83186348
    ~CEALayer3DecF()
    {
    }

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

    int Feed(void *pSampleData, int numBytes, int maxSamples);

    int Decode(float *pDstBuf[], int numSamples);

    void Reset();

    int GetNumChannels();

private:
    CEALayer3 mDecoder;
    unsigned char *mInputData;
    int mInputSize;
    int mMaxSamples;
    int mDecodedCount;
    int mDecodedStart;
    int mLatency;
    bool mReset;
};

} // namespace Snd

#endif // LBMPEG_H
