// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HELPER_CMpegLayer3Base, the layer 3 stages of the EA Layer 3 (3.0) decoder plug-in's HELPER_ decoder copy
/// (requantization, joint stereo, short block reordering, alias reduction, the hybrid IMDCT filter bank and the
/// reorderings between them), with their tables.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the function order and the names
/// of the helpers from Skate It's copy (helper_mpegl3base.cpp: HELPER_ones32, HELPER_LeadingZeroesCount,
/// HELPER_MidSideStereoImplementation, HELPER_Imdct12X4Implementation/HELPER_Imdct12X4 ...), the names of the file
/// statics from Skate 2's module statics (HELPER_pretab, HELPER_sToPowerOf4over3CoefficientsTable, HELPER_TAN12,
/// HELPER_io, HELPER_win). The code is Snd::CMpegLayer3Base's (9\extern\coda\cmn\mpegl3base.cpp: ISO dist10
/// stereo, reorder and alias reduction, the maplay/JavaLayer fast IMDCT) with the newer changes: values from 32 up
/// are raised to the power 4/3 by a piecewise linear fit (SToPowerOf4over3) instead of an 8207-entry table,
/// Dequantize uses the shared rw::audio::core::ScaleSamples, sfBandIndex lists the LSF rates first and has no
/// MPEG-2.5 rows, the hybrid filter history comes from the System allocator. The table values are the binary's
/// (equal to Snd's); which file defines the class statics is UNPROVEN. The constructor and destructor sit in a
/// later emission run (0x83171648); their place here follows Skate It.

#include "rw/audio/core/private/mpeg_ealayer30.h"
#include "rw/audio/core/system.h"
#include "../../cmn/ibase.h"
#include "../../cmn/scalesamples.h"

namespace rw {
namespace audio {
namespace core {

/// Scale factor bit lengths slen1 (row 0) and slen2 (row 1) by MPEG-1 scalefac_compress.
const char HELPER_CMpegLayer3Base::slen[2][16] = {
    { 0, 0, 0, 0, 3, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4 },
    { 0, 1, 2, 3, 0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 2, 3 }
};

/// MPEG-2 (LSF) number of scale factor bands per partition: [blocknumber][blocktypenumber][partition].
const unsigned char HELPER_CMpegBase::sNumSfbBlock[6][3][4] = {
    { {  6,  5,  5,  5 }, {  9,  9,  9,  9 }, {  6,  9,  9,  9 } },
    { {  6,  5,  7,  3 }, {  9,  9, 12,  6 }, {  6,  9, 12,  6 } },
    { { 11, 10,  0,  0 }, { 18, 18,  0,  0 }, { 15, 18,  0,  0 } },
    { {  7,  7,  7,  0 }, { 12, 12, 12,  0 }, {  6, 15, 12,  0 } },
    { {  6,  6,  6,  3 }, { 12,  9,  9,  6 }, {  6, 12,  9,  6 } },
    { {  8,  8,  5,  0 }, { 15, 12,  9,  0 }, {  6, 18,  9,  0 } }
};

/// Pre-emphasis added to the long block scale factors when preflag is set.
static const char HELPER_pretab[22] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 3, 3, 3, 2, 0
};

/// 2^((45 - i) / 4): requantization gains in quarter steps (index 45 is 1.0).
const float HELPER_CMpegLayer3Base::sTwoToNegativeQuarterPower[256] = {
    2435.496f, 2048.0f, 1722.1559f, 1448.1547f, 1217.748f, 1024.0f,
    861.07794f, 724.07733f, 608.874f, 512.0f, 430.53897f, 362.03867f,
    304.437f, 256.0f, 215.26949f, 181.01933f, 152.2185f, 128.0f,
    107.63474f, 90.50967f, 76.10925f, 64.0f, 53.81737f, 45.254833f,
    38.054626f, 32.0f, 26.908686f, 22.627417f, 19.027313f, 16.0f,
    13.454343f, 11.313708f, 9.513657f, 8.0f, 6.7271714f, 5.656854f,
    4.7568283f, 4.0f, 3.3635857f, 2.828427f, 2.3784142f, 2.0f,
    1.6817929f, 1.4142135f, 1.1892071f, 1.0f, 0.8408964f, 0.70710677f,
    0.59460354f, 0.5f, 0.4204482f, 0.35355338f, 0.29730177f, 0.25f,
    0.2102241f, 0.17677669f, 0.14865088f, 0.125f, 0.10511205f, 0.088388346f,
    0.07432544f, 0.0625f, 0.052556027f, 0.044194173f, 0.03716272f, 0.03125f,
    0.026278013f, 0.022097087f, 0.01858136f, 0.015625f, 0.013139007f, 0.011048543f,
    0.00929068f, 0.0078125f, 0.0065695033f, 0.0055242716f, 0.00464534f, 0.00390625f,
    0.0032847517f, 0.0027621358f, 0.00232267f, 0.001953125f, 0.0016423758f, 0.0013810679f,
    0.001161335f, 0.0009765625f, 0.0008211879f, 0.00069053395f, 0.0005806675f, 0.00048828125f,
    0.00041059396f, 0.00034526698f, 0.00029033376f, 0.00024414062f, 0.00020529698f, 0.00017263349f,
    0.00014516688f, 0.00012207031f, 0.00010264849f, 8.6316744e-5f, 7.258344e-5f, 6.1035156e-5f,
    5.1324245e-5f, 4.3158372e-5f, 3.629172e-5f, 3.0517578e-5f, 2.5662122e-5f, 2.1579186e-5f,
    1.814586e-5f, 1.5258789e-5f, 1.2831061e-5f, 1.0789593e-5f, 9.07293e-6f, 7.6293945e-6f,
    6.4155306e-6f, 5.3947965e-6f, 4.536465e-6f, 3.8146973e-6f, 3.2077653e-6f, 2.6973983e-6f,
    2.2682325e-6f, 1.9073486e-6f, 1.6038827e-6f, 1.3486991e-6f, 1.1341162e-6f, 9.536743e-7f,
    8.019413e-7f, 6.7434956e-7f, 5.670581e-7f, 4.7683716e-7f, 4.0097066e-7f, 3.3717478e-7f,
    2.8352906e-7f, 2.3841858e-7f, 2.0048533e-7f, 1.6858739e-7f, 1.4176453e-7f, 1.1920929e-7f,
    1.00242666e-7f, 8.4293696e-8f, 7.0882265e-8f, 5.9604645e-8f, 5.0121333e-8f, 4.2146848e-8f,
    3.5441133e-8f, 2.9802322e-8f, 2.5060666e-8f, 2.1073424e-8f, 1.7720566e-8f, 1.4901161e-8f,
    1.2530333e-8f, 1.0536712e-8f, 8.860283e-9f, 7.450581e-9f, 6.2651666e-9f, 5.268356e-9f,
    4.4301416e-9f, 3.7252903e-9f, 3.1325833e-9f, 2.634178e-9f, 2.2150708e-9f, 1.8626451e-9f,
    1.5662917e-9f, 1.317089e-9f, 1.1075354e-9f, 9.313226e-10f, 7.831458e-10f, 6.585445e-10f,
    5.537677e-10f, 4.656613e-10f, 3.915729e-10f, 3.2927225e-10f, 2.7688385e-10f, 2.3283064e-10f,
    1.9578646e-10f, 1.6463612e-10f, 1.3844192e-10f, 1.1641532e-10f, 9.789323e-11f, 8.231806e-11f,
    6.922096e-11f, 5.820766e-11f, 4.8946614e-11f, 4.115903e-11f, 3.461048e-11f, 2.910383e-11f,
    2.4473307e-11f, 2.0579516e-11f, 1.730524e-11f, 1.4551915e-11f, 1.22366535e-11f, 1.0289758e-11f,
    8.65262e-12f, 7.275958e-12f, 6.1183268e-12f, 5.144879e-12f, 4.32631e-12f, 3.637979e-12f,
    3.0591634e-12f, 2.5724394e-12f, 2.163155e-12f, 1.8189894e-12f, 1.5295817e-12f, 1.2862197e-12f,
    1.0815775e-12f, 9.094947e-13f, 7.6479085e-13f, 6.4310986e-13f, 5.4078877e-13f, 4.5474735e-13f,
    3.8239542e-13f, 3.2155493e-13f, 2.7039438e-13f, 2.2737368e-13f, 1.9119771e-13f, 1.6077747e-13f,
    1.3519719e-13f, 1.1368684e-13f, 9.5598856e-14f, 8.038873e-14f, 6.7598596e-14f, 5.684342e-14f,
    4.7799428e-14f, 4.0194366e-14f, 3.3799298e-14f, 2.842171e-14f, 2.3899714e-14f, 2.0097183e-14f,
    1.6899649e-14f, 1.4210855e-14f, 1.1949857e-14f, 1.00485916e-14f, 8.4498245e-15f, 7.1054274e-15f,
    5.9749285e-15f, 5.0242958e-15f, 4.2249122e-15f, 3.5527137e-15f, 2.9874642e-15f, 2.5121479e-15f,
    2.1124561e-15f, 1.7763568e-15f, 1.4937321e-15f, 1.2560739e-15f, 1.0562281e-15f, 8.881784e-16f,
    7.4686606e-16f, 6.2803697e-16f, 5.2811403e-16f, 4.440892e-16f, 3.7343303e-16f, 3.1401849e-16f,
    2.6405702e-16f, 2.220446e-16f, 1.8671652e-16f, 1.5700924e-16f
};

/// Piecewise linear fit of x^(4/3) for x from 32 to 16383, one (offset, slope) pair per bit length of x (14 down to 6;
/// the HELPER_CMpegLayer3Base constructor points sToPowerOf4over3Coefficients at the rows).
static const float HELPER_sToPowerOf4over3CoefficientsTable[9][2] = {
    { -71694.5f, 28.9105f }, { -28452.0f, 22.9463f }, { -11291.2f, 18.2125f }, { -4480.91f, 14.4553f },
    { -1778.25f, 11.4731f }, { -705.698f, 9.10624f }, { -334.532f, 7.65322f }, { -132.438f, 6.06935f },
    { -52.3025f, 4.80926f }
};

/// x^(4/3) for the quantized values 0 to 31.
const float HELPER_CMpegLayer3Base::sToPowerOf4over3Coefficients0To31[32] = {
    0.0f, 1.0f, 2.519842f, 4.326749f, 6.349604f, 8.54988f, 10.902724f, 13.390518f,
    16.0f, 18.720755f, 21.544348f, 24.463781f, 27.473143f, 30.56735f, 33.741993f, 36.99318f,
    40.317474f, 43.71179f, 47.173344f, 50.69963f, 54.288353f, 57.93741f, 61.644863f, 65.40894f,
    69.22798f, 73.10044f, 77.024895f, 81.0f, 85.02449f, 89.09719f, 93.21697f, 97.3828f
};

/// Scale factor band boundaries by sfreq: MPEG-2 (LSF) 22.05, 24, 16 kHz, then MPEG-1 44.1, 48, 32 kHz.
const HELPER_SBI HELPER_CMpegLayer3Base::sfBandIndex[6] = {
    {
        { 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
        { 0, 4, 8, 12, 18, 24, 32, 42, 56, 74, 100, 132, 174, 192 }
    },
    {
        { 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 114, 136, 162, 194, 232, 278, 330, 394, 464, 540, 576 },
        { 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 136, 180, 192 }
    },
    {
        { 0, 6, 12, 18, 24, 30, 36, 44, 54, 66, 80, 96, 116, 140, 168, 200, 238, 284, 336, 396, 464, 522, 576 },
        { 0, 4, 8, 12, 18, 26, 36, 48, 62, 80, 104, 134, 174, 192 }
    },
    {
        { 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 52, 62, 74, 90, 110, 134, 162, 196, 238, 288, 342, 418, 576 },
        { 0, 4, 8, 12, 16, 22, 30, 40, 52, 66, 84, 106, 136, 192 }
    },
    {
        { 0, 4, 8, 12, 16, 20, 24, 30, 36, 42, 50, 60, 72, 88, 106, 128, 156, 190, 230, 276, 330, 384, 576 },
        { 0, 4, 8, 12, 16, 22, 28, 38, 50, 64, 80, 100, 126, 192 }
    },
    {
        { 0, 4, 8, 12, 16, 20, 24, 30, 36, 44, 54, 66, 82, 102, 126, 156, 194, 240, 296, 364, 448, 550, 576 },
        { 0, 4, 8, 12, 16, 22, 30, 42, 58, 78, 104, 138, 180, 192 }
    }
};

/// tan(is_pos * PI / 12): intensity stereo ratios of MPEG-1 (is_pos 6 stands for infinity).
static const float HELPER_TAN12[16] = {
    0.0f, 0.2679492f, 0.57735026f, 1.0f,
    1.7320508f, 3.732051f, 1.0e11f, -3.732051f,
    -1.7320508f, -1.0f, -0.57735026f, -0.2679492f,
    0.0f, 0.2679492f, 0.57735026f, 1.0f
};

/// MPEG-2 intensity stereo factors: [intensity scale (scalefac_compress & 1)][is_pos / 2].
static const float HELPER_io[2][32] = {
    {
        1.0f, 0.8408964f, 0.70710677f, 0.59460354f,
        0.5f, 0.4204482f, 0.35355338f, 0.29730177f,
        0.25f, 0.2102241f, 0.17677669f, 0.14865088f,
        0.125f, 0.10511205f, 0.088388346f, 0.07432544f,
        0.0625f, 0.052556027f, 0.044194173f, 0.03716272f,
        0.03125f, 0.026278013f, 0.022097087f, 0.01858136f,
        0.015625f, 0.013139007f, 0.011048543f, 0.00929068f,
        0.0078125f, 0.0065695033f, 0.0055242716f, 0.00464534f
    },
    {
        1.0f, 0.70710677f, 0.5f, 0.35355338f,
        0.25f, 0.17677669f, 0.125f, 0.088388346f,
        0.0625f, 0.044194173f, 0.03125f, 0.022097087f,
        0.015625f, 0.011048543f, 0.0078125f, 0.0055242716f,
        0.00390625f, 0.0027621358f, 0.001953125f, 0.0013810679f,
        0.0009765625f, 0.00069053395f, 0.00048828125f, 0.00034526698f,
        0.00024414062f, 0.00017263349f, 0.00012207031f, 8.6316744e-5f,
        6.1035156e-5f, 4.3158372e-5f, 3.0517578e-5f, 2.1579186e-5f
    }
};

/// Butterfly coefficients cs[i] and ca[i] of the alias reduction.
const HELPER_AntiAliasCoefficients HELPER_CMpegLayer3Base::sAntiAliasCoefficients = {
    {
        0.8574929f, 0.881742f, 0.94962865f, 0.9833146f,
        0.9955178f, 0.9991606f, 0.9998992f, 0.99999315f
    },
    {
        -0.51449573f, -0.47173196f, -0.31337744f, -0.1819132f,
        -0.09457419f, -0.040965583f, -0.014198569f, -0.0036999746f
    }
};

/// IMDCT windows by block type (normal, start, short, stop), pre-scaled for HELPER_Imdct36X1 (the short window is applied
/// by HELPER_Imdct12X1 itself; row 2 is unused).
static const float HELPER_win[4][36] = {
    {
        0.016141215f, 0.05360318f, 0.100707136f, 0.16280818f, 0.5f, 0.38388735f,
        0.6206114f, 1.1659756f, 3.8720753f, -4.225629f, -1.519529f, -0.97416484f,
        -0.73744076f, -1.2071068f, -0.5163616f, -0.45426053f, -0.40715656f, -0.3696946f,
        -0.3387627f, -0.31242222f, -0.28939587f, -0.26880082f, -0.5f, -0.23251417f,
        -0.21596715f, -0.20004979f, -0.18449493f, -0.16905846f, -0.15350361f, -0.13758625f,
        -0.12103922f, -0.20710678f, -0.084752575f, -0.06415752f, -0.041131172f, -0.014790705f
    },
    {
        0.016141215f, 0.05360318f, 0.100707136f, 0.16280818f, 0.5f, 0.38388735f,
        0.6206114f, 1.1659756f, 3.8720753f, -4.225629f, -1.519529f, -0.97416484f,
        -0.73744076f, -1.2071068f, -0.5163616f, -0.45426053f, -0.40715656f, -0.3696946f,
        -0.33908543f, -0.3151181f, -0.29642227f, -0.28184548f, -0.5411961f, -0.2621323f,
        -0.25387916f, -0.2329629f, -0.19852729f, -0.15233535f, -0.0964964f, -0.03342383f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
    },
    {
        0.0483008f, 0.15715657f, 0.28325045f, 0.42953748f, 1.2071068f, 0.8242648f,
        1.1451749f, 1.769529f, 4.5470223f, -3.489053f, -0.7329629f, -0.15076515f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
    },
    {
        -0.0f, -0.0f, -0.0f, -0.0f, -0.0f, -0.0f,
        0.15076514f, 0.7329629f, 3.489053f, -4.5470223f, -1.769529f, -1.1451749f,
        -0.8313774f, -1.306563f, -0.54142016f, -0.46528974f, -0.4106699f, -0.3700468f,
        -0.3387627f, -0.31242222f, -0.28939587f, -0.26880082f, -0.5f, -0.23251417f,
        -0.21596715f, -0.20004979f, -0.18449493f, -0.16905846f, -0.15350361f, -0.13758625f,
        -0.12103922f, -0.20710678f, -0.084752575f, -0.06415752f, -0.041131172f, -0.014790705f
    }
};

/// The requantization gain table with 1.0 at index 0.
const float *HELPER_CMpegLayer3Base::spTwoToNegativeQuarterPower2 = sTwoToNegativeQuarterPower + 45;

/**
  \brief Counts the set bits of a word (population count, Hacker's Delight).
  \param x  The word.
  \return   Its number of 1 bits.
  (inline: the binary has no out-of-line copy)
*/
static inline int HELPER_ones32(int x)
{
    x -= (x >> 1) & 0x55555555;
    x = ((x >> 2) & 0x33333333) + (x & 0x33333333);
    x = ((x >> 4) + x) & 0x0F0F0F0F;
    x += x >> 8;
    x += x >> 16;
    return x & 0x3F;
}

/**
  \brief Counts the leading zero bits of a word: smears the highest set bit down, then counts the ones.
  \param x  The word.
  \return   32 minus its bit length.
  (inline: the binary has no out-of-line copy)
*/
static inline int HELPER_LeadingZeroesCount(int x)
{
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return 32 - HELPER_ones32(x);
}

/**
  \brief Raises quantized values to the power 4/3 with a piecewise linear fit chosen by their bit length.
  \param SToPowerOf4over3Count     Number of values.
  \param pSToPowerOf4over3Input   The values (32 to 8206 from DecodeHuffman; smaller ones use the last fit).
  \param pSToPowerOf4over3Results  Receives value^(4/3).
*/
// 0x8314E7F8
void HELPER_CMpegLayer3Base::SToPowerOf4over3(int SToPowerOf4over3Count, short *pSToPowerOf4over3Input, float *pSToPowerOf4over3Results)
{
    for (int i = 0; i < SToPowerOf4over3Count; ++i)
    {
        int value = *pSToPowerOf4over3Input++;

        // Row 0 for 14-bit values down to row 8 for values of 6 bits and less.
        int range = HELPER_LeadingZeroesCount(value) - 18;
        if (range > 8)
        {
            range = 8;
        }

        *pSToPowerOf4over3Results++ = sToPowerOf4over3Coefficients[range][0] + sToPowerOf4over3Coefficients[range][1] * (float)value;
    }
}

/**
  \brief Constructs a closed decoder with no hybrid filter history.
*/
// 0x83171648
HELPER_CMpegLayer3Base::HELPER_CMpegLayer3Base()
{
    mpPrevBlockX4 = 0;
    for (int i = 0; i < 9; ++i)
    {
        sToPowerOf4over3Coefficients[i] = (float *)HELPER_sToPowerOf4over3CoefficientsTable[i];
    }
}

/**
  \brief Frees the hybrid filter history.
*/
// 0x831716B8
HELPER_CMpegLayer3Base::~HELPER_CMpegLayer3Base()
{
    if (mpPrevBlockX4)
    {
        System::GetInstance()->Free(mpPrevBlockX4);
    }
}

/**
  \brief Applies the scale factors (and subblock gains) of one granule and channel to its Huffman values, which
         DecodeHuffman already scaled by the global gain.
  \param ch       Channel.
  \param gr       Granule.
  \param samples  The 576 values.
*/
// 0x8314EC68
void HELPER_CMpegLayer3Base::Dequantize(unsigned int ch, unsigned int gr, float samples[])
{
    HELPER_Layer3ScaleFactors *pScaleFactors = &mScaleFactors[ch];
    HELPER_GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
    const HELPER_SBI *pCriticalBandIndexes = &sfBandIndex[sfreq];
    int criticalBands;
    int i;

    // Number of long bands: all 22, the long part of a mixed block, or none.
    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == HELPER_BLOCKTYPE_SHORT)
    {
        if (pGranuleInfo->mixedBlockFlag)
        {
            criticalBands = (sfreq >= 3) ? 8 : 6;
        }
        else
        {
            criticalBands = 0;
        }
    }
    else
    {
        criticalBands = 22;
    }

    // Long bands: 2^(-(1 + scalefac_scale) / 2 * (scalefac + HELPER_pretab)).
    for (i = 0; i < criticalBands; ++i)
    {
        int idx = pScaleFactors->longBlock[i];
        if (pGranuleInfo->preFlag)
        {
            idx += HELPER_pretab[i];
        }

        float scale = spTwoToNegativeQuarterPower2[(idx << pGranuleInfo->scaleFacScale) * 2];
        if (scale != 1.0f)
        {
            int sampleIndex = pCriticalBandIndexes->l[i];
            ScaleSamples(&samples[sampleIndex], scale, pCriticalBandIndexes->l[i + 1] - sampleIndex);
        }
    }

    // Short bands, from 0 (short block), 3 (mixed block) or none (long block); each band holds three windows.
    if (criticalBands == 22)
    {
        i = 13;
    }
    else if (criticalBands != 0)
    {
        i = 3;
    }

    for (; i < 13; ++i)
    {
        int numSamples = pCriticalBandIndexes->s[i + 1] - pCriticalBandIndexes->s[i];
        int sampleIndex = pCriticalBandIndexes->s[i] * 3;
        float scale;

        // 2^(-2 * subblock_gain) * 2^(-(1 + scalefac_scale) / 2 * scalefac)
        scale = spTwoToNegativeQuarterPower2[(pGranuleInfo->subBlockGain[0] * 4
                                              + (pScaleFactors->shortBlock[0][i] << pGranuleInfo->scaleFacScale)) * 2];
        if (scale != 1.0f)
        {
            ScaleSamples(&samples[sampleIndex], scale, numSamples);
        }
        sampleIndex += numSamples;

        scale = spTwoToNegativeQuarterPower2[(pGranuleInfo->subBlockGain[1] * 4
                                              + (pScaleFactors->shortBlock[1][i] << pGranuleInfo->scaleFacScale)) * 2];
        if (scale != 1.0f)
        {
            ScaleSamples(&samples[sampleIndex], scale, numSamples);
        }
        sampleIndex += numSamples;

        scale = spTwoToNegativeQuarterPower2[(pGranuleInfo->subBlockGain[2] * 4
                                              + (pScaleFactors->shortBlock[2][i] << pGranuleInfo->scaleFacScale)) * 2];
        if (scale != 1.0f)
        {
            ScaleSamples(&samples[sampleIndex], scale, numSamples);
        }
    }
}

/**
  \brief Mid/side stereo: turns (M, S) into (L, R) = ((M + S) / sqrt(2), (M - S) / sqrt(2)) in place.
  \param samples  Both channels, 576 values each.
  (inline: unlike the file's other statics the binary has no out-of-line copy)
*/
static inline void HELPER_MidSideStereoImplementation(float samples[][576])
{
    float *pSamples = samples[0];
    float *pEnd = pSamples + 576;

    do
    {
        float l0 = pSamples[0];
        float r0 = pSamples[576];
        float l1 = pSamples[1];
        float r1 = pSamples[577];
        float l2 = pSamples[2];
        float r2 = pSamples[578];

        pSamples[0] = (l0 + r0) * 0.70710677f;
        pSamples[576] = (l0 - r0) * 0.70710677f;
        pSamples[1] = (l1 + r1) * 0.70710677f;
        pSamples[577] = (l1 - r1) * 0.70710677f;
        pSamples[2] = (l2 + r2) * 0.70710677f;
        pSamples[578] = (l2 - r2) * 0.70710677f;
        pSamples += 3;
    } while (pSamples != pEnd);
}

/**
  \brief Computes the MPEG-2 intensity stereo factors of one line.
  \param is_pos   Intensity position (not 7).
  \param io_type  Intensity scale.
  \param i        Line.
  \param k        Receives the left (k[0]) and right (k[1]) factors.
*/
// 0x8314F008
void HELPER_CMpegLayer3Base::i_stereo_k_values(unsigned int is_pos, unsigned int io_type, unsigned int i, float k[][576])
{
    if (is_pos == 0)
    {
        k[0][i] = 1.0f;
        k[1][i] = 1.0f;
    }
    else if (is_pos & 1)
    {
        k[0][i] = HELPER_io[io_type][(is_pos + 1) >> 1];
        k[1][i] = 1.0f;
    }
    else
    {
        k[0][i] = 1.0f;
        k[1][i] = HELPER_io[io_type][is_pos >> 1];
    }
}

/**
  \brief Joint stereo processing of one granule in place: intensity stereo (from the right channel's zero part and
         scale factors) and mid/side stereo.
  \param gr       Granule.
  \param samples  Both channels, 32 subbands x 18 lines each.
*/
// 0x8314F0A0
void HELPER_CMpegLayer3Base::Stereo(int gr, float samples[][32][18])
{
    unsigned char i_stereo = (mMode == 1 && (mModeExt & 1)) ? 1 : 0;
    unsigned char ms_stereo = (mMode == 1 && (mModeExt & 2)) ? 1 : 0;

    if (!i_stereo)
    {
        if (ms_stereo)
        {
            HELPER_MidSideStereoImplementation((float (*)[576])samples);
        }
        return;
    }

    HELPER_Layer3ScaleFactors *pScaleFactors = &mScaleFactors[1];
    HELPER_GranuleInfo *pGranuleInfo = &mGranuleInfo[0][gr];
    const HELPER_SBI *pSfBand = &sfBandIndex[sfreq];
    const float *pRight = samples[1][0];
    int is_pos[576];
    float is_ratio[576];
    float k[2][576];
    unsigned int io_type = pGranuleInfo->scaleFacCompress & 1;
    int sb;
    int ss;
    int sfb;
    int i;
    unsigned int j;

    for (i = 0; i < 576; ++i)
    {
        is_pos[i] = 7;
    }

    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == HELPER_BLOCKTYPE_SHORT)
    {
        if (pGranuleInfo->mixedBlockFlag)
        {
            int max_sfb = 0;

            for (j = 0; j < 3; ++j)
            {
                // Find the last nonzero band of the right channel in this window: intensity coding starts after it.
                int sfbcnt = 2;
                for (sfb = 12; sfb >= 3; --sfb)
                {
                    int lines = pSfBand->s[sfb + 1] - pSfBand->s[sfb];
                    i = 3 * pSfBand->s[sfb] + (j + 1) * lines - 1;
                    while (lines > 0)
                    {
                        if (pRight[i] != 0.0f)
                        {
                            sfbcnt = sfb;
                            sfb = -10;
                            lines = -10;
                        }
                        lines--;
                        i--;
                    }
                }

                sfb = sfbcnt + 1;
                if (sfb > max_sfb)
                {
                    max_sfb = sfb;
                }

                while (sfb < 12)
                {
                    sb = pSfBand->s[sfb + 1] - pSfBand->s[sfb];
                    i = 3 * pSfBand->s[sfb] + j * sb;
                    for (; sb > 0; --sb)
                    {
                        is_pos[i] = pScaleFactors->shortBlock[j][sfb];
                        if (is_pos[i] != 7)
                        {
                            if (mLSF)
                            {
                                i_stereo_k_values(is_pos[i], io_type, i, k);
                            }
                            else
                            {
                                is_ratio[i] = HELPER_TAN12[is_pos[i]];
                            }
                        }
                        i++;
                    }
                    sfb++;
                }

                // Band 12 has no scale factor of its own. The binary copies the first line of band 10 over band 11
                // (dist10 copies band 11 over band 12): kept.
                sb = pSfBand->s[11] - pSfBand->s[10];
                sfb = 3 * pSfBand->s[10] + j * sb;
                sb = pSfBand->s[12] - pSfBand->s[11];
                i = 3 * pSfBand->s[11] + j * sb;
                for (; sb > 0; --sb)
                {
                    is_pos[i] = is_pos[sfb];
                    if (mLSF)
                    {
                        k[0][i] = k[0][sfb];
                        k[1][i] = k[1][sfb];
                    }
                    else
                    {
                        is_ratio[i] = is_ratio[sfb];
                    }
                    i++;
                }
            }

            if (max_sfb <= 3)
            {
                // The long part: find the last nonzero line of the right channel in subbands 0-2.
                i = 2;
                ss = 17;
                sb = -1;
                while (i >= 0)
                {
                    if (samples[1][i][ss] != 0.0f)
                    {
                        sb = i * 18 + ss;
                        i = -1;
                    }
                    else
                    {
                        ss--;
                        if (ss < 0)
                        {
                            i--;
                            ss = 17;
                        }
                    }
                }

                i = 0;
                while (pSfBand->l[i] <= sb)
                {
                    i++;
                }
                sfb = i;
                i = pSfBand->l[i];

                for (; sfb < 8; ++sfb)
                {
                    sb = pSfBand->l[sfb + 1] - pSfBand->l[sfb];
                    for (; sb > 0; --sb)
                    {
                        is_pos[i] = pScaleFactors->longBlock[sfb];
                        if (is_pos[i] != 7)
                        {
                            if (mLSF)
                            {
                                i_stereo_k_values(is_pos[i], io_type, i, k);
                            }
                            else
                            {
                                is_ratio[i] = HELPER_TAN12[is_pos[i]];
                            }
                        }
                        i++;
                    }
                }
            }
        }
        else
        {
            for (j = 0; j < 3; ++j)
            {
                int sfbcnt = -1;
                for (sfb = 12; sfb >= 0; --sfb)
                {
                    int lines = pSfBand->s[sfb + 1] - pSfBand->s[sfb];
                    i = 3 * pSfBand->s[sfb] + (j + 1) * lines - 1;
                    while (lines > 0)
                    {
                        if (pRight[i] != 0.0f)
                        {
                            sfbcnt = sfb;
                            sfb = -10;
                            lines = -10;
                        }
                        lines--;
                        i--;
                    }
                }

                sfb = sfbcnt + 1;
                while (sfb < 12)
                {
                    sb = pSfBand->s[sfb + 1] - pSfBand->s[sfb];
                    i = 3 * pSfBand->s[sfb] + j * sb;
                    for (; sb > 0; --sb)
                    {
                        is_pos[i] = pScaleFactors->shortBlock[j][sfb];
                        if (is_pos[i] != 7)
                        {
                            if (mLSF)
                            {
                                i_stereo_k_values(is_pos[i], io_type, i, k);
                            }
                            else
                            {
                                is_ratio[i] = HELPER_TAN12[is_pos[i]];
                            }
                        }
                        i++;
                    }
                    sfb++;
                }

                // As above: the binary copies the first line of band 10 over band 11 (kept).
                sb = pSfBand->s[11] - pSfBand->s[10];
                sfb = 3 * pSfBand->s[10] + j * sb;
                sb = pSfBand->s[12] - pSfBand->s[11];
                i = 3 * pSfBand->s[11] + j * sb;
                for (; sb > 0; --sb)
                {
                    is_pos[i] = is_pos[sfb];
                    if (mLSF)
                    {
                        k[0][i] = k[0][sfb];
                        k[1][i] = k[1][sfb];
                    }
                    else
                    {
                        is_ratio[i] = is_ratio[sfb];
                    }
                    i++;
                }
            }
        }
    }
    else
    {
        // Long blocks: find the last nonzero line of the right channel.
        i = 31;
        ss = 17;
        sb = 0;
        while (i >= 0)
        {
            if (samples[1][i][ss] != 0.0f)
            {
                sb = i * 18 + ss;
                i = -1;
            }
            else
            {
                ss--;
                if (ss < 0)
                {
                    i--;
                    ss = 17;
                }
            }
        }

        i = 0;
        while (pSfBand->l[i] <= sb)
        {
            i++;
        }
        sfb = i;
        i = pSfBand->l[i];

        for (; sfb < 21; ++sfb)
        {
            sb = pSfBand->l[sfb + 1] - pSfBand->l[sfb];
            for (; sb > 0; --sb)
            {
                is_pos[i] = pScaleFactors->longBlock[sfb];
                if (is_pos[i] != 7)
                {
                    if (mLSF)
                    {
                        i_stereo_k_values(is_pos[i], io_type, i, k);
                    }
                    else
                    {
                        is_ratio[i] = HELPER_TAN12[is_pos[i]];
                    }
                }
                i++;
            }
        }

        // Band 21 has no scale factor: it repeats the first line of band 20 (bounded to the granule, unlike dist10).
        sfb = pSfBand->l[20];
        for (sb = 576 - pSfBand->l[21]; sb > 0; --sb)
        {
            if (i >= 576)
            {
                break;
            }

            is_pos[i] = is_pos[sfb];
            if (mLSF)
            {
                k[0][i] = k[0][sfb];
                k[1][i] = k[1][sfb];
            }
            else
            {
                is_ratio[i] = is_ratio[sfb];
            }
            i++;
        }
    }

    for (sb = 0; sb < 32; ++sb)
    {
        for (ss = 0; ss < 18; ++ss)
        {
            i = sb * 18 + ss;
            float l = samples[0][sb][ss];

            if (is_pos[i] == 7)
            {
                if (ms_stereo)
                {
                    float r = samples[1][sb][ss];
                    samples[1][sb][ss] = (l - r) * 0.70710677f;
                    samples[0][sb][ss] = (l + r) * 0.70710677f;
                }
            }
            else if (mLSF)
            {
                samples[1][sb][ss] = l * k[1][i];
                samples[0][sb][ss] = l * k[0][i];
            }
            else
            {
                float r = l / (is_ratio[i] + 1.0f);
                samples[1][sb][ss] = r;
                samples[0][sb][ss] = r * is_ratio[i];
            }
        }
    }
}

/**
  \brief Reorders the lines of a short block granule from window order into frequency order (window interleaved).
  \param ch             Channel.
  \param gr             Granule.
  \param inputSamples   The 576 dequantized values.
  \param outputSamples  Receives the reordered values (unchanged for long blocks).
*/
// 0x83150C30
void HELPER_CMpegLayer3Base::Reorder(unsigned int ch, unsigned int gr, float inputSamples[], float outputSamples[])
{
    /// Line counts of short bands 3 to 12 by sfreq (LSF rates first, as sfBandIndex; .rdata 0x8229FF34).
    static const unsigned char HELPER_reorderMap[6][10] = {
        {  6,  6,  8, 10, 14, 18, 26, 32, 42, 18 },
        {  6,  8, 10, 12, 14, 18, 24, 32, 44, 12 },
        {  6,  8, 10, 12, 14, 18, 24, 30, 40, 18 },
        {  4,  6,  8, 10, 12, 14, 18, 22, 30, 56 },
        {  4,  6,  6, 10, 12, 14, 16, 20, 26, 66 },
        {  4,  6,  8, 12, 16, 20, 26, 34, 42, 12 }
    };

    HELPER_GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];

    if (!(pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == HELPER_BLOCKTYPE_SHORT))
    {
        return;
    }

    int i;
    int freq;

    if (pGranuleInfo->mixedBlockFlag)
    {
        // The two long subbands stay as they are.
        for (i = 0; i < 36; ++i)
        {
            outputSamples[i] = inputSamples[i];
        }

        int sfb;
        int sfb_start;
        int sfb_lines;
        for (sfb = 3, sfb_start = sfBandIndex[sfreq].s[3], sfb_lines = sfBandIndex[sfreq].s[4] - sfb_start; sfb < 13;
             sfb++, sfb_start = sfBandIndex[sfreq].s[sfb], sfb_lines = sfBandIndex[sfreq].s[sfb + 1] - sfb_start)
        {
            int sfb_start3 = sfb_start * 3;
            for (freq = 0; freq < sfb_lines; ++freq)
            {
                int src_line = sfb_start3 + freq;
                outputSamples[sfb_start3 + freq * 3] = inputSamples[src_line];
                outputSamples[sfb_start3 + freq * 3 + 1] = inputSamples[src_line + sfb_lines];
                outputSamples[sfb_start3 + freq * 3 + 2] = inputSamples[src_line + 2 * sfb_lines];
            }
        }
        return;
    }

    // Bands 0-2 are taken as 4 lines each (true at every rate but 8 kHz).
    for (i = 0; i < 3; ++i)
    {
        for (freq = 0; freq < 4; ++freq)
        {
            outputSamples[i * 12 + freq * 3] = inputSamples[i * 12 + freq];
            outputSamples[i * 12 + freq * 3 + 1] = inputSamples[i * 12 + 4 + freq];
            outputSamples[i * 12 + freq * 3 + 2] = inputSamples[i * 12 + 8 + freq];
        }
    }

    const unsigned char *pReorderMap = HELPER_reorderMap[sfreq];
    int inputIndex = 36;
    int outputIndex = 36;

    for (int mapIndex = 0; mapIndex < 10; ++mapIndex)
    {
        int reorderStep = pReorderMap[mapIndex];
        int reorderStepx2 = reorderStep * 2;
        float *pInput = &inputSamples[inputIndex];
        float *pOutput = &outputSamples[outputIndex];

        // Two lines per step (all band sizes are even).
        for (int j = 0; j < reorderStep; j += 2)
        {
            pOutput[0] = pInput[0];
            pOutput[1] = pInput[reorderStep];
            pOutput[2] = pInput[reorderStepx2];
            pOutput[3] = pInput[1];
            pOutput[4] = pInput[reorderStep + 1];
            pOutput[5] = pInput[reorderStepx2 + 1];
            pInput += 2;
            pOutput += 6;
            inputIndex += 2;
            outputIndex += 6;
        }

        inputIndex += reorderStepx2;
    }
}

/**
  \brief Alias reduction butterflies across the subband boundaries of one granule (none for pure short blocks, the
         first boundary only for mixed blocks).
  \param ch       Channel.
  \param gr       Granule.
  \param samples  The 576 values, 32 subbands x 18 lines.
*/
// 0x83151108
void HELPER_CMpegLayer3Base::AntiAlias(unsigned int ch, unsigned int gr, float samples[])
{
    HELPER_GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
    float *pSubBandLimit;

    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->blockType == HELPER_BLOCKTYPE_SHORT && !pGranuleInfo->mixedBlockFlag)
    {
        return;
    }

    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->mixedBlockFlag && pGranuleInfo->blockType == HELPER_BLOCKTYPE_SHORT)
    {
        pSubBandLimit = samples + 18;
    }
    else
    {
        pSubBandLimit = samples + 558;
    }

    for (float *pSrc = samples; pSrc < pSubBandLimit; pSrc += 18)
    {
        for (int i = 0; i < 8; ++i)
        {
            float temp = pSrc[17 - i];
            pSrc[17 - i] = temp * sAntiAliasCoefficients.cs[i] - pSrc[18 + i] * sAntiAliasCoefficients.ca[i];
            pSrc[18 + i] = pSrc[18 + i] * sAntiAliasCoefficients.cs[i] + temp * sAntiAliasCoefficients.ca[i];
        }
    }
}

/**
  \brief Regroups a granule from 32 subbands x 18 lines into 8 blocks of 4 subbands, interleaved per line, for the
         four-lane hybrid filter bank.
  \param source   The 576 values, subband major.
  \param dest  Receives [block][line][subband in block].
*/
// 0x83151398
void HELPER_ReorderForVectoring(float source[], float dest[][18][4])
{
    float *pSrc = source;
    float *pEnd = source + 18;
    float *pDst = dest[0][0];

    while (pSrc < pEnd)
    {
        for (int block = 0; block < 8; ++block)
        {
            float temp0 = pSrc[block * 72];
            float temp1 = pSrc[block * 72 + 18];
            float temp2 = pSrc[block * 72 + 36];
            float temp3 = pSrc[block * 72 + 54];
            pDst[block * 72] = temp0;
            pDst[block * 72 + 1] = temp1;
            pDst[block * 72 + 2] = temp2;
            pDst[block * 72 + 3] = temp3;
        }
        pSrc++;
        pDst += 4;
    }
}

/**
  \brief 12 point IMDCT of the three short windows of one subband, windowed and overlapped into 36 outputs.
  \param input   The subband's 18 lines (stride 4 floats: one lane of a vectored block).
  \param output  Receives 36 values (same stride).
*/
// 0x831514D8
static void HELPER_Imdct12X1(float input[][4], float output[][4])
{
    float tmp[12];
    int i;

    for (i = 0; i < 36; ++i)
    {
        output[i][0] = 0.0f;
    }

    int six_i = 0;
    for (i = 0; i < 3; ++i)
    {
        // Input aliasing for the 12 point IDCT, then on the odd indices for the 6 point IDCT.
        input[15 + i][0] += input[12 + i][0];
        input[12 + i][0] += input[9 + i][0];
        input[9 + i][0] += input[6 + i][0];
        input[6 + i][0] += input[3 + i][0];
        input[3 + i][0] += input[0 + i][0];
        input[15 + i][0] += input[9 + i][0];
        input[9 + i][0] += input[3 + i][0];

        // 3 point IDCT on the even indices.
        float pp1;
        float pp2;
        float sum;
        pp2 = input[12 + i][0] * 0.5f;
        pp1 = input[6 + i][0] * 0.8660254f;
        sum = input[0 + i][0] + pp2;
        tmp[1] = input[0 + i][0] - input[12 + i][0];
        tmp[0] = sum + pp1;
        tmp[2] = sum - pp1;

        // 3 point IDCT on the odd indices (for the 6 point IDCT).
        pp2 = input[15 + i][0] * 0.5f;
        pp1 = input[9 + i][0] * 0.8660254f;
        sum = input[3 + i][0] + pp2;
        tmp[4] = input[3 + i][0] - input[15 + i][0];
        tmp[5] = sum + pp1;
        tmp[3] = sum - pp1;

        // Twiddle factors on the odd indices, then the 6 point IDCT output butterflies.
        tmp[3] *= 1.9318516f;
        tmp[4] *= 0.70710677f;
        tmp[5] *= 0.5176381f;

        float save = tmp[0];
        tmp[0] += tmp[5];
        tmp[5] = save - tmp[5];
        save = tmp[1];
        tmp[1] += tmp[4];
        tmp[4] = save - tmp[4];
        save = tmp[2];
        tmp[2] += tmp[3];
        tmp[3] = save - tmp[3];

        // Twiddle factors for the 12 point IDCT.
        tmp[0] *= 0.5043145f;
        tmp[1] *= 0.5411961f;
        tmp[2] *= 0.6302362f;
        tmp[3] *= 0.8213398f;
        tmp[4] *= 1.306563f;
        tmp[5] *= 3.830649f;

        // Shift to the 12 point modified IDCT and apply the short window.
        tmp[8] = -tmp[0] * 0.7933533f;
        tmp[9] = -tmp[0] * 0.6087614f;
        tmp[7] = -tmp[1] * 0.9238795f;
        tmp[10] = -tmp[1] * 0.38268343f;
        tmp[6] = -tmp[2] * 0.9914449f;
        tmp[11] = -tmp[2] * 0.13052619f;

        tmp[0] = tmp[3];
        tmp[1] = tmp[4] * 0.38268343f;
        tmp[2] = tmp[5] * 0.6087614f;

        tmp[3] = -tmp[5] * 0.7933533f;
        tmp[4] = -tmp[4] * 0.9238795f;
        tmp[5] = -tmp[0] * 0.9914449f;

        tmp[0] *= 0.13052619f;

        output[six_i + 6][0] += tmp[0];
        output[six_i + 7][0] += tmp[1];
        output[six_i + 8][0] += tmp[2];
        output[six_i + 9][0] += tmp[3];
        output[six_i + 10][0] += tmp[4];
        output[six_i + 11][0] += tmp[5];
        output[six_i + 12][0] += tmp[6];
        output[six_i + 13][0] += tmp[7];
        output[six_i + 14][0] += tmp[8];
        output[six_i + 15][0] += tmp[9];
        output[six_i + 16][0] += tmp[10];
        output[six_i + 17][0] += tmp[11];

        six_i += 6;
    }
}

/**
  \brief 12 point IMDCTs of the four subbands of a vectored short block.
  \param input   The block's 18 lines x 4 subbands.
  \param output  Receives 36 x 4 values.
  (__forceinline: the wrapper below inlines it in the binary, which still keeps this out-of-line copy.)
*/
// 0x831518B8
static __forceinline void HELPER_Imdct12X4Implementation(float input[][4], float output[][4])
{
    for (int i = 0; i < 4; ++i)
    {
        HELPER_Imdct12X1((float (*)[4])&input[0][i], (float (*)[4])&output[0][i]);
    }
}

/**
  \brief 12 point IMDCTs of the four subbands of a vectored short block (HELPER_Imdct12X4Implementation).
*/
// 0x831518F8
static void HELPER_Imdct12X4(float input[][4], float output[][4])
{
    HELPER_Imdct12X4Implementation(input, output);
}

/**
  \brief 36 point IMDCT of one subband (long block), windowed.
  \param input   The subband's 18 lines (stride 4 floats: one lane of a vectored block).
  \param output  Receives 36 values (same stride).
  \param window  The block type's window (pre-scaled).
*/
// 0x83151938
static void HELPER_Imdct36X1(float input[][4], float output[][4], const float *window)
{
    float tmp[18];

    // Input aliasing for the 36 point IDCT, then on the odd indices for the 18 point IDCT.
    input[17][0] += input[16][0];
    input[16][0] += input[15][0];
    input[15][0] += input[14][0];
    input[14][0] += input[13][0];
    input[13][0] += input[12][0];
    input[12][0] += input[11][0];
    input[11][0] += input[10][0];
    input[10][0] += input[9][0];
    input[9][0] += input[8][0];
    input[8][0] += input[7][0];
    input[7][0] += input[6][0];
    input[6][0] += input[5][0];
    input[5][0] += input[4][0];
    input[4][0] += input[3][0];
    input[3][0] += input[2][0];
    input[2][0] += input[1][0];
    input[1][0] += input[0][0];

    input[17][0] += input[15][0];
    input[15][0] += input[13][0];
    input[13][0] += input[11][0];
    input[11][0] += input[9][0];
    input[9][0] += input[7][0];
    input[7][0] += input[5][0];
    input[5][0] += input[3][0];
    input[3][0] += input[1][0];

    float tmp0;
    float tmp1;
    float tmp2;
    float tmp3;
    float tmp4;
    float tmp0_;
    float tmp1_;
    float tmp2_;
    float tmp3_;
    float tmp0o;
    float tmp1o;
    float tmp2o;
    float tmp3o;
    float tmp4o;
    float tmp0_o;
    float tmp1_o;
    float tmp2_o;
    float tmp3_o;

    // 9 point IDCT on the even indices: 5 points on the odd ones of these, 4 on the even ones.
    {
        float i0x2 = input[0][0] * 2.0f;
        float i0x2pi12 = i0x2 + input[12][0];

        tmp0 = i0x2pi12 + input[4][0] * 1.8793852f + input[8][0] * 1.5320889f + input[16][0] * 0.34729636f;
        tmp1 = i0x2 + input[4][0] - input[8][0] - input[12][0] - input[12][0] - input[16][0];
        tmp2 = i0x2pi12 - input[4][0] * 0.34729636f - input[8][0] * 1.8793852f + input[16][0] * 1.5320889f;
        tmp3 = i0x2pi12 - input[4][0] * 1.5320889f + input[8][0] * 0.34729636f - input[16][0] * 1.8793852f;
        tmp4 = input[0][0] - input[4][0] + input[8][0] - input[12][0] + input[16][0];

        float i6_ = input[6][0] * 1.7320508f;

        tmp0_ = input[2][0] * 1.9696155f + i6_ + input[10][0] * 1.2855753f + input[14][0] * 0.6840403f;
        tmp1_ = (input[2][0] - input[10][0] - input[14][0]) * 1.7320508f;
        tmp2_ = input[2][0] * 1.2855753f - i6_ - input[10][0] * 0.6840403f + input[14][0] * 1.9696155f;
        tmp3_ = input[2][0] * 0.6840403f - i6_ + input[10][0] * 1.9696155f - input[14][0] * 1.2855753f;
    }

    // 9 point IDCT on the odd indices.
    {
        float i0x2 = input[1][0] * 2.0f;
        float i0x2pi12 = i0x2 + input[13][0];

        tmp0o = i0x2pi12 + input[5][0] * 1.8793852f + input[9][0] * 1.5320889f + input[17][0] * 0.34729636f;
        tmp1o = i0x2 + input[5][0] - input[9][0] - input[13][0] - input[13][0] - input[17][0];
        tmp2o = i0x2pi12 - input[5][0] * 0.34729636f - input[9][0] * 1.8793852f + input[17][0] * 1.5320889f;
        tmp3o = i0x2pi12 - input[5][0] * 1.5320889f + input[9][0] * 0.34729636f - input[17][0] * 1.8793852f;
        tmp4o = (input[1][0] - input[5][0] + input[9][0] - input[13][0] + input[17][0]) * 0.70710677f;

        float i6_ = input[7][0] * 1.7320508f;

        tmp0_o = input[3][0] * 1.9696155f + i6_ + input[11][0] * 1.2855753f + input[15][0] * 0.6840403f;
        tmp1_o = (input[3][0] - input[11][0] - input[15][0]) * 1.7320508f;
        tmp2_o = input[3][0] * 1.2855753f - i6_ - input[11][0] * 0.6840403f + input[15][0] * 1.9696155f;
        tmp3_o = input[3][0] * 0.6840403f - i6_ + input[11][0] * 1.9696155f - input[15][0] * 1.2855753f;
    }

    // Twiddle factors on the odd indices, butterflies on the two 9 point IDCTs and the 36 point IDCT twiddles.
    float e;
    float o;
    e = tmp0 + tmp0_;
    o = (tmp0o + tmp0_o) * 0.5019099f;
    tmp[0] = e + o;
    tmp[17] = e - o;
    e = tmp1 + tmp1_;
    o = (tmp1o + tmp1_o) * 0.5176381f;
    tmp[1] = e + o;
    tmp[16] = e - o;
    e = tmp2 + tmp2_;
    o = (tmp2o + tmp2_o) * 0.55168897f;
    tmp[2] = e + o;
    tmp[15] = e - o;
    e = tmp3 + tmp3_;
    o = (tmp3o + tmp3_o) * 0.61038727f;
    tmp[3] = e + o;
    tmp[14] = e - o;
    tmp[4] = tmp4 + tmp4o;
    tmp[13] = tmp4 - tmp4o;
    e = tmp3 - tmp3_;
    o = (tmp3o - tmp3_o) * 0.8717234f;
    tmp[5] = e + o;
    tmp[12] = e - o;
    e = tmp2 - tmp2_;
    o = (tmp2o - tmp2_o) * 1.1831008f;
    tmp[6] = e + o;
    tmp[11] = e - o;
    e = tmp1 - tmp1_;
    o = (tmp1o - tmp1_o) * 1.9318516f;
    tmp[7] = e + o;
    tmp[10] = e - o;
    e = tmp0 - tmp0_;
    o = (tmp0o - tmp0_o) * 5.7368565f;
    tmp[8] = e + o;
    tmp[9] = e - o;

    // Shift to the modified IDCT and window (the window's first 9 entries carry the sign maplay applies here).
    output[0][0] = tmp[9] * window[0];
    output[1][0] = tmp[10] * window[1];
    output[2][0] = tmp[11] * window[2];
    output[3][0] = tmp[12] * window[3];
    output[4][0] = tmp[13] * window[4];
    output[5][0] = tmp[14] * window[5];
    output[6][0] = tmp[15] * window[6];
    output[7][0] = tmp[16] * window[7];
    output[8][0] = tmp[17] * window[8];
    output[9][0] = tmp[17] * window[9];
    output[10][0] = tmp[16] * window[10];
    output[11][0] = tmp[15] * window[11];
    output[12][0] = tmp[14] * window[12];
    output[13][0] = tmp[13] * window[13];
    output[14][0] = tmp[12] * window[14];
    output[15][0] = tmp[11] * window[15];
    output[16][0] = tmp[10] * window[16];
    output[17][0] = tmp[9] * window[17];
    output[18][0] = tmp[8] * window[18];
    output[19][0] = tmp[7] * window[19];
    output[20][0] = tmp[6] * window[20];
    output[21][0] = tmp[5] * window[21];
    output[22][0] = tmp[4] * window[22];
    output[23][0] = tmp[3] * window[23];
    output[24][0] = tmp[2] * window[24];
    output[25][0] = tmp[1] * window[25];
    output[26][0] = tmp[0] * window[26];
    output[27][0] = tmp[0] * window[27];
    output[28][0] = tmp[1] * window[28];
    output[29][0] = tmp[2] * window[29];
    output[30][0] = tmp[3] * window[30];
    output[31][0] = tmp[4] * window[31];
    output[32][0] = tmp[5] * window[32];
    output[33][0] = tmp[6] * window[33];
    output[34][0] = tmp[7] * window[34];
    output[35][0] = tmp[8] * window[35];
}

/**
  \brief 36 point IMDCT of the four subbands of a vectored block.
  \param input   The block's 18 lines x 4 subbands.
  \param output  Receives 36 x 4 values.
  \param window  The block type's window.
  (__forceinline: the wrapper below inlines it in the binary, which still keeps this out-of-line copy.)
*/
// 0x83151EB8
__forceinline void HELPER_Imdct36X4Implementation(float input[][4], float output[][4], const float window[])
{
    for (int i = 0; i < 4; ++i)
    {
        HELPER_Imdct36X1((float (*)[4])&input[0][i], (float (*)[4])&output[0][i], window);
    }
}

/**
  \brief 36 point IMDCT of the four subbands of a vectored block (HELPER_Imdct36X4Implementation).
*/
// 0x83151EF8
static void HELPER_Imdct36X4(float input[][4], float output[][4], const float *window)
{
    HELPER_Imdct36X4Implementation(input, output, window);
}

/**
  \brief Overlap-add of a vectored block: the first half of the IMDCT output plus the previous granule's second half
         gives the 18 output lines; the second half is kept for the next granule.
  \param output  Receives 18 x 4 values.
  \param input   The 36 x 4 IMDCT values.
  \param prev    The 18 x 4 overlap values (updated).
  (__forceinline: the wrapper below inlines it in the binary, which still keeps this out-of-line copy.)
*/
// 0x83151F38
__forceinline void HELPER_OverlapAddX4Implementation(float output[][4], float input[][4], float prev[][4])
{
    for (int i = 0; i < 4; ++i)
    {
        output[0][i] = input[0][i] + prev[0][i];
        output[1][i] = input[1][i] + prev[1][i];
        output[2][i] = input[2][i] + prev[2][i];
        output[3][i] = input[3][i] + prev[3][i];
        output[4][i] = input[4][i] + prev[4][i];
        output[5][i] = input[5][i] + prev[5][i];
        output[6][i] = input[6][i] + prev[6][i];
        output[7][i] = input[7][i] + prev[7][i];
        output[8][i] = input[8][i] + prev[8][i];
        output[9][i] = input[9][i] + prev[9][i];
        output[10][i] = input[10][i] + prev[10][i];
        output[11][i] = input[11][i] + prev[11][i];
        output[12][i] = input[12][i] + prev[12][i];
        output[13][i] = input[13][i] + prev[13][i];
        output[14][i] = input[14][i] + prev[14][i];
        output[15][i] = input[15][i] + prev[15][i];
        output[16][i] = input[16][i] + prev[16][i];
        output[17][i] = input[17][i] + prev[17][i];

        prev[0][i] = input[18][i];
        prev[1][i] = input[19][i];
        prev[2][i] = input[20][i];
        prev[3][i] = input[21][i];
        prev[4][i] = input[22][i];
        prev[5][i] = input[23][i];
        prev[6][i] = input[24][i];
        prev[7][i] = input[25][i];
        prev[8][i] = input[26][i];
        prev[9][i] = input[27][i];
        prev[10][i] = input[28][i];
        prev[11][i] = input[29][i];
        prev[12][i] = input[30][i];
        prev[13][i] = input[31][i];
        prev[14][i] = input[32][i];
        prev[15][i] = input[33][i];
        prev[16][i] = input[34][i];
        prev[17][i] = input[35][i];
    }
}

/**
  \brief Overlap-add of a vectored block (HELPER_OverlapAddX4Implementation).
*/
// 0x83152160
static void HELPER_OverlapAddX4(float output[][4], float input[][4], float prev[][4])
{
    HELPER_OverlapAddX4Implementation(output, input, prev);
}

/**
  \brief Hybrid filter bank of one granule and channel: IMDCT (long, short or mixed) and overlap-add, four subbands
         at a time.
  \param ch             Channel.
  \param gr             Granule.
  \param outputSamples  The vectored lines; receives the time samples.
*/
// 0x83152388
void HELPER_CMpegLayer3Base::Hybrid(int ch, int gr, float outputSamples[][18][4])
{
    if (mpPrevBlockX4 == 0)
    {
        mpPrevBlockX4 = static_cast<PrevBlockX4 *>(
            System::GetInstance()->Alloc(mChannels * sizeof(PrevBlockX4), "MP3HybridHistory"));
        if (mpPrevBlockX4 == 0)
        {
            // Out of memory: output silence. sizeof of the parameter is that of a pointer, so only the first sample
            // is cleared (binary bug, kept).
            MemSet(outputSamples, 0, sizeof(outputSamples));
            return;
        }
        MemSet(mpPrevBlockX4, 0, mChannels * sizeof(PrevBlockX4));
    }

    HELPER_GranuleInfo *pGranuleInfo = &mGranuleInfo[ch][gr];
    float (*pPrevChannelBlockX4)[18][4] = mpPrevBlockX4[ch];
    float imdctOutputX4[36][4];
    int bands;
    int i;

    if (pGranuleInfo->windowSwitchingFlag && pGranuleInfo->mixedBlockFlag)
    {
        // Mixed block: subbands 0 and 1 are long (normal window), 2 and 3 short.
        HELPER_Imdct36X1((float (*)[4])&outputSamples[0][0][0], (float (*)[4])&imdctOutputX4[0][0], HELPER_win[0]);
        HELPER_Imdct36X1((float (*)[4])&outputSamples[0][0][1], (float (*)[4])&imdctOutputX4[0][1], HELPER_win[0]);
        HELPER_Imdct12X1((float (*)[4])&outputSamples[0][0][2], (float (*)[4])&imdctOutputX4[0][2]);
        HELPER_Imdct12X1((float (*)[4])&outputSamples[0][0][3], (float (*)[4])&imdctOutputX4[0][3]);
        HELPER_OverlapAddX4(outputSamples[0], imdctOutputX4, pPrevChannelBlockX4[0]);
        bands = 1;
    }
    else
    {
        bands = 0;
    }

    if (pGranuleInfo->blockType == HELPER_BLOCKTYPE_SHORT)
    {
        for (i = bands; i < 8; ++i)
        {
            HELPER_Imdct12X4(outputSamples[i], imdctOutputX4);
            HELPER_OverlapAddX4(outputSamples[i], imdctOutputX4, pPrevChannelBlockX4[i]);
        }
    }
    else
    {
        for (i = bands; i < 8; ++i)
        {
            HELPER_Imdct36X4(outputSamples[i], imdctOutputX4, HELPER_win[pGranuleInfo->blockType]);
            HELPER_OverlapAddX4(outputSamples[i], imdctOutputX4, pPrevChannelBlockX4[i]);
        }
    }
}

/**
  \brief Frequency inversion: negates the odd time samples of the odd subbands (lanes 1 and 3 of each block).
  \param samples  The 8 vectored blocks.
*/
// 0x831525C0
void HELPER_FrequencyInversionX4(float samples[][18][4])
{
    float (*pSamples)[4] = samples[0];
    float (*pEnd)[4] = pSamples + 8 * 18;

    while (pSamples < pEnd)
    {
        pSamples[1][1] *= -1.0f;
        pSamples[1][3] *= -1.0f;
        pSamples[3][1] *= -1.0f;
        pSamples[3][3] *= -1.0f;
        pSamples[5][1] *= -1.0f;
        pSamples[5][3] *= -1.0f;
        pSamples[7][1] *= -1.0f;
        pSamples[7][3] *= -1.0f;
        pSamples[9][1] *= -1.0f;
        pSamples[9][3] *= -1.0f;
        pSamples[11][1] *= -1.0f;
        pSamples[11][3] *= -1.0f;
        pSamples[13][1] *= -1.0f;
        pSamples[13][3] *= -1.0f;
        pSamples[15][1] *= -1.0f;
        pSamples[15][3] *= -1.0f;
        pSamples[17][1] *= -1.0f;
        pSamples[17][3] *= -1.0f;
        pSamples += 18;
    }
}

/**
  \brief Regroups the vectored blocks into 18 time slots x 32 subbands for the polyphase synthesis.
  \param source   The 8 vectored blocks.
  \param dest  Receives [time slot][subband].
*/
// 0x83152AE8
void HELPER_ReorderForFPolySynth(float source[][18][4], float dest[][32])
{
    float *pSrc = source[0][0];
    float *pEnd = pSrc + 72;
    float *pDst = dest[0];

    while (pSrc < pEnd)
    {
        for (int block = 0; block < 8; ++block)
        {
            float temp0 = pSrc[block * 72];
            float temp1 = pSrc[block * 72 + 1];
            float temp2 = pSrc[block * 72 + 2];
            float temp3 = pSrc[block * 72 + 3];
            pDst[block * 4] = temp0;
            pDst[block * 4 + 1] = temp1;
            pDst[block * 4 + 2] = temp2;
            pDst[block * 4 + 3] = temp3;
        }
        pSrc += 4;
        pDst += 32;
    }
}

} // namespace core
} // namespace audio
} // namespace rw
