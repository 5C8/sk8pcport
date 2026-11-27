// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The MPEG layer 3 decoder core (decoders\mpegcommon) that the MPEG layer 3 and EA Layer 3 (version 3.1) decoders
/// build on: result codes, decoder latency, the bit stream structures (granule side information, scale factors,
/// Huffman tables), the bit reservoir and the decoder classes CMpegBase, CMpegLayer3Base and EALayer3Core.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from the
/// Skate 1 and Skate 2 PDB module file lists (include\rw\audio\core\private\mpegcommon.h), its contents and their
/// order from rwaudiocore 2.11.00's mpegcommon.h (Burnout Headers) and the Skate 2 PDB (4.04.00: CMpegBase's
/// inlines in mpegcommon.h); the types themselves are the Skate 1 PDB's. The names of the result codes are
/// 2.11.00's (CODA's CODA_OK / CODAERR_NOT_READY, as in 9\extern\coda\cmn\lbmpeg.h).

#ifndef RW_AUDIO_CORE_PRIVATE_MPEGCOMMON_H
#define RW_AUDIO_CORE_PRIVATE_MPEGCOMMON_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {
namespace audio {
namespace core {

/// Piecewise linear fit of x^(4/3) per bit length of x (mpegl3baseprocess.cpp).
extern const float sToPowerOf4over3CoefficientsTable[9][2];

// Result codes of the MPEG decoder core.
const int CODA_OK = 0;
const int CODAERR_NOT_READY = -1;

/// Decoder delay in samples of MPEG audio layers 1 to 3 (index 0 unused), skipped at the start of a stream
/// (Skate 2 PDB: a module static of the decoders unit).
const int MPEG_AUDIO_LAYER_LATENCY[] = { 0, 481, 481, 1105 };

/// 2^((45 - i) / 4): the requantization gains in quarter steps (mpegl3baseprocess.cpp; CMpegLayer3Base points
/// mpTwoToNegativeQuarterPower at it).
extern const float gTwoToNegativeQuarterPower[256];

/// MPEG layer 3 window block type (only the short block is named).
enum BlockType
{
    BLOCKTYPE_SHORT = 2,
};

/// MPEG layer 2 bit allocation table entry.
struct al_table
{
    short bits;
    short d;
};

/// Entry of an MPEG layer 3 count1 Huffman table: value and code length.
struct HuffEntry
{
    unsigned char value;
    unsigned char length;
};

/// One MPEG layer 3 Huffman decoding table.
struct HuffTable
{
    unsigned short tableSize;
    short *pEntries;
};

/// MPEG layer 3 count1 Huffman table.
struct HuffCountTable
{
    const HuffEntry *pEntries;
    unsigned short maxCodeBits;
    unsigned short maxCodeShifter;
};

/// MPEG layer 3 scale factor band boundaries for one sample rate (long and short blocks).
struct SBI
{
    short l[23];
    unsigned char s[14];
};

/// Side information of one channel of an MPEG layer 3 granule.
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

/// MPEG layer 3 frame side information: main data offset and each channel's scale factor selection.
struct Layer3SideInfo
{
    unsigned int mainDataBegin;
    struct
    {
        unsigned char scfsi[4];
    } ch[2];
};

/// Scale factors of one channel of an MPEG layer 3 granule (long and short blocks).
struct Layer3ScaleFactors
{
    short longBlock[23];
    short shortBlock[3][13];
};

/// MPEG layer 3 decoder scratch data.
struct Layer3Temp
{
    Layer3SideInfo sideInfo;
};

/// MPEG layer 3 alias-reduction butterfly coefficients.
struct AntiAliasCoefficients
{
    float cs[8];
    float ca[8];
};

/// The two count1 Huffman tables (mpegl3base.cpp; EALayer3Core::Decode points sHuffCountTables at them).
extern const HuffEntry gHuffTableCount0[64];
extern const HuffEntry gHuffTableCount1[16];

/// MPEG layer 3 bit reservoir: main data carried over between frames, read bit by bit.
class Bit_Reserve
{
    unsigned int mInPtr;
    unsigned int mOutPtr;
    unsigned int mCached;
    unsigned int mCacheData;
    unsigned char mBuffer[2048];

public:
    // 0x83164DF8
    Bit_Reserve()
    {
        reset();
    }

    // 0x83128958
    ~Bit_Reserve()
    {
    }

    void reset();

    unsigned int hsstell() const;

    unsigned int hgetbits(unsigned int);

    unsigned int hget1bit();

    void hputbuf(int);

    void rewindNbits(int);

    void rewindNbytes(int);
};

/// Base of the MPEG audio decoders: frame header parsing, the bit register and the polyphase synthesis filter bank.
class CMpegBase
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
    unsigned char mOpened;
    unsigned char mChannels;
    unsigned int mHeader;
protected:
    unsigned char *mBufPtr;
    unsigned char *mBufPtrBase;
    unsigned char *mBufPtrNext;
    unsigned int mShiftReg;
    int mShiftRegBits;
    int mResetSynthRequired;
    static const unsigned short sSampleRateTable[];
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
    static const unsigned char sNumSfbBlock[6][3][4];
    union
    {
        float (*mpPolySynthHistoryF)[2][288];
        short (*mpPolySynthHistoryS)[2][288];
    };
    union
    {
        float (*mpLoadedPolySynthHistoryF)[2][288];
        short (*mpLoadedPolySynthHistoryS)[2][288];
    };

public:
    CMpegBase();

    virtual ~CMpegBase();

    int ProcessHeader(unsigned int);

    int Close();

    void Seek(void *);

protected:
    void Reset();

    int DecodeHeader();

    int AllocateSynth(int);

    void FreeSynth();

    void ResetSynth();

    void PolySynth(int, float *, float *);

    void PolySynthMMX(int, float *, short *);

    void PolySynthSSE(int, float *, float *);

    /// Refills the bit register (mShiftReg, bits left-aligned) a byte at a time until it holds more than 24 bits.
    // 0x83128960
    void LoadBitRegister()
    {
        while (mShiftRegBits <= 24)
        {
            mShiftReg |= *mBufPtr++ << (24 - mShiftRegBits);
            mShiftRegBits += 8;
        }
    }

    /**
      \brief Reads the next bits of the stream through the bit register, refilling it a byte at a time.
      \param n  Number of bits.
      \return   The bits, most significant first.
    */
    // 0x831289B0
    unsigned int GetBits(int n)
    {
        while (mShiftRegBits < n)
        {
            mShiftReg |= *mBufPtr++ << (24 - mShiftRegBits);
            mShiftRegBits += 8;
        }

        const unsigned int bits = mShiftReg >> (32 - n);
        mShiftReg <<= n;
        mShiftRegBits -= n;
        return bits;
    }

    int GetHeader();

    void get_sb_stereo(int, char (*)[2], unsigned int (*)[32], short *, const int *);

    void get_sb_mono(int, char *, unsigned int *, short *, const int *);
};

/// MPEG layer 3 decoding stages shared by the layer 3 and EA layer 3 decoders: Huffman tables, dequantisation,
/// stereo processing, reordering, alias reduction and the hybrid filter bank.
class CMpegLayer3Base : public CMpegBase
{
    typedef float PrevBlockX4[8][18][4];
    typedef float K[2][576];
public:
    static const unsigned short SAMPLES_PER_GRANULE;
protected:
    HuffTable mHuffTables[32];
    static const unsigned char sHuffTableLinearBits[];
    static HuffCountTable sHuffCountTables[];
    static const char slen[2][16];
    static const SBI sfBandIndex[6];
    static const AntiAliasCoefficients sAntiAliasCoefficients;
    static const float sToPowerOf4over3Coefficients0To31[32];
    Layer3Temp *mpTemp;
    GranuleInfo mGranuleInfo[2][2];
    Layer3ScaleFactors mScaleFactors[2];
    const float *mpTwoToNegativeQuarterPower;
    const float *mpLoadedTwoToNegativeQuarterPower;
    short *mpLoadedTableSelect[3];
    float (*mpPrevBlockX4)[8][18][4];
    float (*mpLoadedPrevBlockX4)[8][18][4];
    unsigned int *mpIs_pos;
    float *mpIs_rat_io;
    float (*mpK)[2][576];
    int mFrameStart;
    unsigned short mTwoToNegativeQuarterPowerTableSize;

public:
    CMpegLayer3Base();

    virtual ~CMpegLayer3Base();

protected:
    void SToPowerOf4over3(int, short *, float *);

    void I_Stereo_K_Values(unsigned int, unsigned int, unsigned int, float [][576]);

    void Dequantize(unsigned int, unsigned int, float []);

    void Reorder(unsigned int, unsigned int, float [], float []);

    void Stereo(int, float [][32][18]);

    void AntiAlias(unsigned int, unsigned int, float []);

    void Hybrid(int, int, float [][18][4]);

    int AllocateHybrid(int);

private:
    void HuffmanTableSetup();
};

/// EA layer 3 frame decoder: the MPEG layer 3 core with EA's framing.
class EALayer3Core : public CMpegLayer3Base
{
protected:
    static char sEALayer3SharedMemory[];

public:
    EALayer3Core(int);

    EALayer3Core();

    virtual ~EALayer3Core();

    int ProcessEALayer3Header(unsigned int);

    int Open(void *, int);

    int Decode(float **);

protected:
    bool GetSideInfo(unsigned int);

    void GetScaleFactors(int, int);

    void GetLsfScaleData(int, int, unsigned char []);

    void GetLsfScaleFactors(int, int);

    void DecodeHuffman(int, int, float [], int);

    short GetBitsSafely(int);

    unsigned int GetBitPos();

    void RewindBits(int);

    void SaveBuffer(void *, void *, int);
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_PRIVATE_MPEGCOMMON_H
