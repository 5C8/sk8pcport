// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The MPEG audio polyphase synthesis filter bank in C (float path) of the EA Layer 3 (3.0) decoder plug-in's HELPER_
/// decoder copy: the 32-point DCT (HELPER_dct64) and the windowing of HELPER_CMpegBase::PolySynth, after mpg123's
/// dct64_i386.c and synth_1to1 (the same code as Snd's 9\extern\coda\cmn\lbmpegpoly_c.cpp).
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj):
/// the file name comes from the Skate 2 PDB module file list (rwaudiocore 4.04.00), the names of HELPER_decwin and the
/// HELPER_cos* constants from Skate 2's module statics. HELPER_decwin is its own copy (.rdata 0x8227A4C0); the cos*
/// constants are literals the unit pools with Snd's copy (0x8226FBE0). HELPER_dct64's buffer is static: it lives in
/// .data (0x845A4D88), not on the stack.

#include "rw/audio/core/private/coda_ealayer30.h"

namespace rw {
namespace audio {
namespace core {

/// Synthesis window (mpg123's HELPER_decwin: 512 coefficients plus 32 for the wrap-around).
static const float HELPER_decwin[544] = {
    0.0f, 14.5f, -106.5f, 229.5f, -1018.5f, 2576.5f,
    -3287.0f, 18744.5f, -37519.0f, -18744.5f, -3287.0f, -2576.5f,
    -1018.5f, -229.5f, -106.5f, -14.5f, 0.0f, 14.5f,
    -106.5f, 229.5f, -1018.5f, 2576.5f, -3287.0f, 18744.5f,
    -37519.0f, -18744.5f, -3287.0f, -2576.5f, -1018.5f, -229.5f,
    -106.5f, -14.5f, 0.5f, 15.5f, -109.0f, 259.5f,
    -1.0e3f, 2758.5f, -2979.5f, 19668.0f, -37496.0f, -1.782e4f,
    -3567.0f, -2394.0f, -1031.5f, -200.5f, -104.0f, -13.0f,
    0.5f, 15.5f, -109.0f, 259.5f, -1.0e3f, 2758.5f,
    -2979.5f, 19668.0f, -37496.0f, -1.782e4f, -3567.0f, -2394.0f,
    -1031.5f, -200.5f, -104.0f, -13.0f, 0.5f, 17.5f,
    -111.0f, 290.5f, -976.0f, 2939.5f, -2644.0f, 20588.0f,
    -37428.0f, -16895.5f, -3.82e3f, -2212.5f, -1.04e3f, -173.5f,
    -101.0f, -12.0f, 0.5f, 17.5f, -111.0f, 290.5f,
    -976.0f, 2939.5f, -2644.0f, 20588.0f, -37428.0f, -16895.5f,
    -3.82e3f, -2212.5f, -1.04e3f, -173.5f, -101.0f, -12.0f,
    0.5f, 19.0f, -112.5f, 322.5f, -946.5f, 3118.5f,
    -2280.5f, 21503.0f, -37315.0f, -15973.5f, -4046.0f, -2031.5f,
    -1043.5f, -147.0f, -98.0f, -10.5f, 0.5f, 19.0f,
    -112.5f, 322.5f, -946.5f, 3118.5f, -2280.5f, 21503.0f,
    -37315.0f, -15973.5f, -4046.0f, -2031.5f, -1043.5f, -147.0f,
    -98.0f, -10.5f, 0.5f, 20.5f, -113.5f, 355.5f,
    -911.0f, 3294.5f, -1888.0f, 22410.5f, -37156.5f, -15056.0f,
    -4246.0f, -1852.5f, -1042.5f, -122.0f, -95.0f, -9.5f,
    0.5f, 20.5f, -113.5f, 355.5f, -911.0f, 3294.5f,
    -1888.0f, 22410.5f, -37156.5f, -15056.0f, -4246.0f, -1852.5f,
    -1042.5f, -122.0f, -95.0f, -9.5f, 0.5f, 22.5f,
    -114.0f, 389.5f, -869.5f, 3467.5f, -1467.5f, 23308.5f,
    -36954.0f, -14144.5f, -4.42e3f, -1675.5f, -1037.5f, -98.5f,
    -91.5f, -8.5f, 0.5f, 22.5f, -114.0f, 389.5f,
    -869.5f, 3467.5f, -1467.5f, 23308.5f, -36954.0f, -14144.5f,
    -4.42e3f, -1675.5f, -1037.5f, -98.5f, -91.5f, -8.5f,
    0.5f, 24.5f, -114.0f, 424.0f, -822.0f, 3635.5f,
    -1018.5f, 24195.0f, -36707.5f, -13241.0f, -4569.5f, -1502.0f,
    -1028.5f, -76.5f, -88.0f, -8.0f, 0.5f, 24.5f,
    -114.0f, 424.0f, -822.0f, 3635.5f, -1018.5f, 24195.0f,
    -36707.5f, -13241.0f, -4569.5f, -1502.0f, -1028.5f, -76.5f,
    -88.0f, -8.0f, 1.0f, 26.5f, -113.5f, 459.5f,
    -767.5f, 3798.5f, -541.0f, 25068.5f, -36417.5f, -12347.0f,
    -4694.5f, -1331.5f, -1016.0f, -55.5f, -84.5f, -7.0f,
    1.0f, 26.5f, -113.5f, 459.5f, -767.5f, 3798.5f,
    -541.0f, 25068.5f, -36417.5f, -12347.0f, -4694.5f, -1331.5f,
    -1016.0f, -55.5f, -84.5f, -7.0f, 1.0f, 29.0f,
    -112.0f, 495.5f, -707.0f, 3955.0f, -35.0f, 25926.5f,
    -36084.5f, -11464.5f, -4796.0f, -1165.0f, -1000.5f, -36.0f,
    -80.5f, -6.5f, 1.0f, 29.0f, -112.0f, 495.5f,
    -707.0f, 3955.0f, -35.0f, 25926.5f, -36084.5f, -11464.5f,
    -4796.0f, -1165.0f, -1000.5f, -36.0f, -80.5f, -6.5f,
    1.0f, 31.5f, -110.5f, 532.0f, -6.4e2f, 4104.5f,
    499.0f, 26767.0f, -3.571e4f, -10594.5f, -4875.0f, -1003.0f,
    -981.0f, -18.0f, -77.0f, -5.5f, 1.0f, 31.5f,
    -110.5f, 532.0f, -6.4e2f, 4104.5f, 499.0f, 26767.0f,
    -3.571e4f, -10594.5f, -4875.0f, -1003.0f, -981.0f, -18.0f,
    -77.0f, -5.5f, 1.0f, 34.0f, -107.5f, 568.5f,
    -565.5f, 4245.5f, 1061.0f, 27589.0f, -35295.0f, -9739.0f,
    -4931.5f, -846.0f, -959.5f, -1.0f, -73.5f, -5.0f,
    1.0f, 34.0f, -107.5f, 568.5f, -565.5f, 4245.5f,
    1061.0f, 27589.0f, -35295.0f, -9739.0f, -4931.5f, -846.0f,
    -959.5f, -1.0f, -73.5f, -5.0f, 1.5f, 36.5f,
    -104.0f, 605.0f, -485.0f, 4377.5f, 1.65e3f, 28389.0f,
    -34839.5f, -8899.5f, -4967.5f, -694.0f, -935.0f, 14.5f,
    -69.5f, -4.5f, 1.5f, 36.5f, -104.0f, 605.0f,
    -485.0f, 4377.5f, 1.65e3f, 28389.0f, -34839.5f, -8899.5f,
    -4967.5f, -694.0f, -935.0f, 14.5f, -69.5f, -4.5f,
    1.5f, 39.5f, -1.0e2f, 641.5f, -397.0f, 4499.0f,
    2266.5f, 29166.5f, -34346.0f, -8077.5f, -4983.0f, -547.5f,
    -908.5f, 28.5f, -66.0f, -4.0f, 1.5f, 39.5f,
    -1.0e2f, 641.5f, -397.0f, 4499.0f, 2266.5f, 29166.5f,
    -34346.0f, -8077.5f, -4983.0f, -547.5f, -908.5f, 28.5f,
    -66.0f, -4.0f, 2.0f, 42.5f, -94.5f, 678.0f,
    -302.5f, 4609.5f, 2909.0f, 29919.0f, -33814.5f, -7274.0f,
    -4979.5f, -407.0f, -879.5f, 41.5f, -62.5f, -3.5f,
    2.0f, 42.5f, -94.5f, 678.0f, -302.5f, 4609.5f,
    2909.0f, 29919.0f, -33814.5f, -7274.0f, -4979.5f, -407.0f,
    -879.5f, 41.5f, -62.5f, -3.5f, 2.0f, 45.5f,
    -88.5f, 714.0f, -201.0f, 4708.0f, 3577.0f, 30644.5f,
    -33247.0f, -6.49e3f, -4958.0f, -272.5f, -849.0f, 53.0f,
    -58.5f, -3.5f, 2.0f, 45.5f, -88.5f, 714.0f,
    -201.0f, 4708.0f, 3577.0f, 30644.5f, -33247.0f, -6.49e3f,
    -4958.0f, -272.5f, -849.0f, 53.0f, -58.5f, -3.5f,
    2.5f, 48.5f, -81.5f, 749.0f, -92.5f, 4792.5f,
    4.27e3f, 31342.0f, -32645.0f, -5727.5f, -4919.0f, -144.0f,
    -817.0f, 63.5f, -55.5f, -3.0f, 2.5f, 48.5f,
    -81.5f, 749.0f, -92.5f, 4792.5f, 4.27e3f, 31342.0f,
    -32645.0f, -5727.5f, -4919.0f, -144.0f, -817.0f, 63.5f,
    -55.5f, -3.0f, 2.5f, 52.0f, -73.0f, 783.5f,
    22.5f, 4863.5f, 4987.5f, 32009.5f, -32009.5f, -4987.5f,
    -4863.5f, -22.5f, -783.5f, 73.0f, -52.0f, -2.5f,
    2.5f, 52.0f, -73.0f, 783.5f, 22.5f, 4863.5f,
    4987.5f, 32009.5f, -32009.5f, -4987.5f, -4863.5f, -22.5f,
    -783.5f, 73.0f, -52.0f, -2.5f
};

// DCT butterfly factors 1 / (2 cos((2k + 1) pi / 2N)) of the five stages (mpg123's pnts[0..4]).
static const float HELPER_cos64_0 = 0.500603f, HELPER_cos64_1 = 0.50547093f, HELPER_cos64_2 = 0.5154473f, HELPER_cos64_3 = 0.5310426f;
static const float HELPER_cos64_4 = 0.5531039f, HELPER_cos64_5 = 0.582935f, HELPER_cos64_6 = 0.6225041f, HELPER_cos64_7 = 0.6748083f;
static const float HELPER_cos64_8 = 0.7445363f, HELPER_cos64_9 = 0.8393496f, HELPER_cos64_10 = 0.9725682f, HELPER_cos64_11 = 1.1694399f;
static const float HELPER_cos64_12 = 1.4841646f, HELPER_cos64_13 = 2.057781f, HELPER_cos64_14 = 3.4076085f, HELPER_cos64_15 = 10.190008f;
static const float HELPER_cos32_0 = 0.5024193f, HELPER_cos32_1 = 0.5224986f, HELPER_cos32_2 = 0.56694406f, HELPER_cos32_3 = 0.6468218f;
static const float HELPER_cos32_4 = 0.7881546f, HELPER_cos32_5 = 1.0606776f, HELPER_cos32_6 = 1.7224472f, HELPER_cos32_7 = 5.1011486f;
static const float HELPER_cos16_0 = 0.5097956f, HELPER_cos16_1 = 0.6013449f, HELPER_cos16_2 = 0.8999762f, HELPER_cos16_3 = 2.5629156f;
static const float HELPER_cos8_0 = 0.5411961f, HELPER_cos8_1 = 1.306563f;
static const float HELPER_cos4_0 = 0.70710677f;

/**
  \brief 32-point DCT of one block of subband samples into the two halves of the synthesis history.
  \param out0     First output (every 16th entry is written, 17 values).
  \param out1     Second output (16 values).
  \param samples  The 32 subband samples.
*/
// 0x8314C138
static void HELPER_dct64(float *out0, float *out1, float *samples)
{
    static float bufs[0x40];
    float *b1 = bufs;
    float *b2 = bufs + 0x20;

    b1[0x00] = samples[0x00] + samples[0x1F];
    b1[0x1F] = (samples[0x00] - samples[0x1F]) * HELPER_cos64_0;
    b1[0x01] = samples[0x01] + samples[0x1E];
    b1[0x1E] = (samples[0x01] - samples[0x1E]) * HELPER_cos64_1;
    b1[0x02] = samples[0x02] + samples[0x1D];
    b1[0x1D] = (samples[0x02] - samples[0x1D]) * HELPER_cos64_2;
    b1[0x03] = samples[0x03] + samples[0x1C];
    b1[0x1C] = (samples[0x03] - samples[0x1C]) * HELPER_cos64_3;
    b1[0x04] = samples[0x04] + samples[0x1B];
    b1[0x1B] = (samples[0x04] - samples[0x1B]) * HELPER_cos64_4;
    b1[0x05] = samples[0x05] + samples[0x1A];
    b1[0x1A] = (samples[0x05] - samples[0x1A]) * HELPER_cos64_5;
    b1[0x06] = samples[0x06] + samples[0x19];
    b1[0x19] = (samples[0x06] - samples[0x19]) * HELPER_cos64_6;
    b1[0x07] = samples[0x07] + samples[0x18];
    b1[0x18] = (samples[0x07] - samples[0x18]) * HELPER_cos64_7;
    b1[0x08] = samples[0x08] + samples[0x17];
    b1[0x17] = (samples[0x08] - samples[0x17]) * HELPER_cos64_8;
    b1[0x09] = samples[0x09] + samples[0x16];
    b1[0x16] = (samples[0x09] - samples[0x16]) * HELPER_cos64_9;
    b1[0x0A] = samples[0x0A] + samples[0x15];
    b1[0x15] = (samples[0x0A] - samples[0x15]) * HELPER_cos64_10;
    b1[0x0B] = samples[0x0B] + samples[0x14];
    b1[0x14] = (samples[0x0B] - samples[0x14]) * HELPER_cos64_11;
    b1[0x0C] = samples[0x0C] + samples[0x13];
    b1[0x13] = (samples[0x0C] - samples[0x13]) * HELPER_cos64_12;
    b1[0x0D] = samples[0x0D] + samples[0x12];
    b1[0x12] = (samples[0x0D] - samples[0x12]) * HELPER_cos64_13;
    b1[0x0E] = samples[0x0E] + samples[0x11];
    b1[0x11] = (samples[0x0E] - samples[0x11]) * HELPER_cos64_14;
    b1[0x0F] = samples[0x0F] + samples[0x10];
    b1[0x10] = (samples[0x0F] - samples[0x10]) * HELPER_cos64_15;

    b2[0x00] = b1[0x00] + b1[0x0F];
    b2[0x0F] = (b1[0x00] - b1[0x0F]) * HELPER_cos32_0;
    b2[0x01] = b1[0x01] + b1[0x0E];
    b2[0x0E] = (b1[0x01] - b1[0x0E]) * HELPER_cos32_1;
    b2[0x02] = b1[0x02] + b1[0x0D];
    b2[0x0D] = (b1[0x02] - b1[0x0D]) * HELPER_cos32_2;
    b2[0x03] = b1[0x03] + b1[0x0C];
    b2[0x0C] = (b1[0x03] - b1[0x0C]) * HELPER_cos32_3;
    b2[0x04] = b1[0x04] + b1[0x0B];
    b2[0x0B] = (b1[0x04] - b1[0x0B]) * HELPER_cos32_4;
    b2[0x05] = b1[0x05] + b1[0x0A];
    b2[0x0A] = (b1[0x05] - b1[0x0A]) * HELPER_cos32_5;
    b2[0x06] = b1[0x06] + b1[0x09];
    b2[0x09] = (b1[0x06] - b1[0x09]) * HELPER_cos32_6;
    b2[0x07] = b1[0x07] + b1[0x08];
    b2[0x08] = (b1[0x07] - b1[0x08]) * HELPER_cos32_7;

    b2[0x10] = b1[0x10] + b1[0x1F];
    b2[0x1F] = (b1[0x1F] - b1[0x10]) * HELPER_cos32_0;
    b2[0x11] = b1[0x11] + b1[0x1E];
    b2[0x1E] = (b1[0x1E] - b1[0x11]) * HELPER_cos32_1;
    b2[0x12] = b1[0x12] + b1[0x1D];
    b2[0x1D] = (b1[0x1D] - b1[0x12]) * HELPER_cos32_2;
    b2[0x13] = b1[0x13] + b1[0x1C];
    b2[0x1C] = (b1[0x1C] - b1[0x13]) * HELPER_cos32_3;
    b2[0x14] = b1[0x14] + b1[0x1B];
    b2[0x1B] = (b1[0x1B] - b1[0x14]) * HELPER_cos32_4;
    b2[0x15] = b1[0x15] + b1[0x1A];
    b2[0x1A] = (b1[0x1A] - b1[0x15]) * HELPER_cos32_5;
    b2[0x16] = b1[0x16] + b1[0x19];
    b2[0x19] = (b1[0x19] - b1[0x16]) * HELPER_cos32_6;
    b2[0x17] = b1[0x17] + b1[0x18];
    b2[0x18] = (b1[0x18] - b1[0x17]) * HELPER_cos32_7;

    b1[0x00] = b2[0x00] + b2[0x07];
    b1[0x07] = (b2[0x00] - b2[0x07]) * HELPER_cos16_0;
    b1[0x01] = b2[0x01] + b2[0x06];
    b1[0x06] = (b2[0x01] - b2[0x06]) * HELPER_cos16_1;
    b1[0x02] = b2[0x02] + b2[0x05];
    b1[0x05] = (b2[0x02] - b2[0x05]) * HELPER_cos16_2;
    b1[0x03] = b2[0x03] + b2[0x04];
    b1[0x04] = (b2[0x03] - b2[0x04]) * HELPER_cos16_3;

    b1[0x08] = b2[0x08] + b2[0x0F];
    b1[0x0F] = (b2[0x0F] - b2[0x08]) * HELPER_cos16_0;
    b1[0x09] = b2[0x09] + b2[0x0E];
    b1[0x0E] = (b2[0x0E] - b2[0x09]) * HELPER_cos16_1;
    b1[0x0A] = b2[0x0A] + b2[0x0D];
    b1[0x0D] = (b2[0x0D] - b2[0x0A]) * HELPER_cos16_2;
    b1[0x0B] = b2[0x0B] + b2[0x0C];
    b1[0x0C] = (b2[0x0C] - b2[0x0B]) * HELPER_cos16_3;

    b1[0x10] = b2[0x10] + b2[0x17];
    b1[0x17] = (b2[0x10] - b2[0x17]) * HELPER_cos16_0;
    b1[0x11] = b2[0x11] + b2[0x16];
    b1[0x16] = (b2[0x11] - b2[0x16]) * HELPER_cos16_1;
    b1[0x12] = b2[0x12] + b2[0x15];
    b1[0x15] = (b2[0x12] - b2[0x15]) * HELPER_cos16_2;
    b1[0x13] = b2[0x13] + b2[0x14];
    b1[0x14] = (b2[0x13] - b2[0x14]) * HELPER_cos16_3;

    b1[0x18] = b2[0x18] + b2[0x1F];
    b1[0x1F] = (b2[0x1F] - b2[0x18]) * HELPER_cos16_0;
    b1[0x19] = b2[0x19] + b2[0x1E];
    b1[0x1E] = (b2[0x1E] - b2[0x19]) * HELPER_cos16_1;
    b1[0x1A] = b2[0x1A] + b2[0x1D];
    b1[0x1D] = (b2[0x1D] - b2[0x1A]) * HELPER_cos16_2;
    b1[0x1B] = b2[0x1B] + b2[0x1C];
    b1[0x1C] = (b2[0x1C] - b2[0x1B]) * HELPER_cos16_3;

    b2[0x00] = b1[0x00] + b1[0x03];
    b2[0x03] = (b1[0x00] - b1[0x03]) * HELPER_cos8_0;
    b2[0x01] = b1[0x01] + b1[0x02];
    b2[0x02] = (b1[0x01] - b1[0x02]) * HELPER_cos8_1;
    b2[0x04] = b1[0x04] + b1[0x07];
    b2[0x07] = (b1[0x07] - b1[0x04]) * HELPER_cos8_0;
    b2[0x05] = b1[0x05] + b1[0x06];
    b2[0x06] = (b1[0x06] - b1[0x05]) * HELPER_cos8_1;

    b2[0x08] = b1[0x08] + b1[0x0B];
    b2[0x0B] = (b1[0x08] - b1[0x0B]) * HELPER_cos8_0;
    b2[0x09] = b1[0x09] + b1[0x0A];
    b2[0x0A] = (b1[0x09] - b1[0x0A]) * HELPER_cos8_1;
    b2[0x0C] = b1[0x0C] + b1[0x0F];
    b2[0x0F] = (b1[0x0F] - b1[0x0C]) * HELPER_cos8_0;
    b2[0x0D] = b1[0x0D] + b1[0x0E];
    b2[0x0E] = (b1[0x0E] - b1[0x0D]) * HELPER_cos8_1;

    b2[0x10] = b1[0x10] + b1[0x13];
    b2[0x13] = (b1[0x10] - b1[0x13]) * HELPER_cos8_0;
    b2[0x11] = b1[0x11] + b1[0x12];
    b2[0x12] = (b1[0x11] - b1[0x12]) * HELPER_cos8_1;
    b2[0x14] = b1[0x14] + b1[0x17];
    b2[0x17] = (b1[0x17] - b1[0x14]) * HELPER_cos8_0;
    b2[0x15] = b1[0x15] + b1[0x16];
    b2[0x16] = (b1[0x16] - b1[0x15]) * HELPER_cos8_1;

    b2[0x18] = b1[0x18] + b1[0x1B];
    b2[0x1B] = (b1[0x18] - b1[0x1B]) * HELPER_cos8_0;
    b2[0x19] = b1[0x19] + b1[0x1A];
    b2[0x1A] = (b1[0x19] - b1[0x1A]) * HELPER_cos8_1;
    b2[0x1C] = b1[0x1C] + b1[0x1F];
    b2[0x1F] = (b1[0x1F] - b1[0x1C]) * HELPER_cos8_0;
    b2[0x1D] = b1[0x1D] + b1[0x1E];
    b2[0x1E] = (b1[0x1E] - b1[0x1D]) * HELPER_cos8_1;

    b1[0x00] = b2[0x00] + b2[0x01];
    b1[0x01] = (b2[0x00] - b2[0x01]) * HELPER_cos4_0;
    b1[0x02] = b2[0x02] + b2[0x03];
    b1[0x03] = (b2[0x03] - b2[0x02]) * HELPER_cos4_0;
    b1[0x02] += b1[0x03];

    b1[0x04] = b2[0x04] + b2[0x05];
    b1[0x05] = (b2[0x04] - b2[0x05]) * HELPER_cos4_0;
    b1[0x06] = b2[0x06] + b2[0x07];
    b1[0x07] = (b2[0x07] - b2[0x06]) * HELPER_cos4_0;
    b1[0x06] += b1[0x07];
    b1[0x04] += b1[0x06];
    b1[0x06] += b1[0x05];
    b1[0x05] += b1[0x07];

    b1[0x08] = b2[0x08] + b2[0x09];
    b1[0x09] = (b2[0x08] - b2[0x09]) * HELPER_cos4_0;
    b1[0x0A] = b2[0x0A] + b2[0x0B];
    b1[0x0B] = (b2[0x0B] - b2[0x0A]) * HELPER_cos4_0;
    b1[0x0A] += b1[0x0B];

    b1[0x0C] = b2[0x0C] + b2[0x0D];
    b1[0x0D] = (b2[0x0C] - b2[0x0D]) * HELPER_cos4_0;
    b1[0x0E] = b2[0x0E] + b2[0x0F];
    b1[0x0F] = (b2[0x0F] - b2[0x0E]) * HELPER_cos4_0;
    b1[0x0E] += b1[0x0F];
    b1[0x0C] += b1[0x0E];
    b1[0x0E] += b1[0x0D];
    b1[0x0D] += b1[0x0F];

    b1[0x10] = b2[0x10] + b2[0x11];
    b1[0x11] = (b2[0x10] - b2[0x11]) * HELPER_cos4_0;
    b1[0x12] = b2[0x12] + b2[0x13];
    b1[0x13] = (b2[0x13] - b2[0x12]) * HELPER_cos4_0;
    b1[0x12] += b1[0x13];

    b1[0x14] = b2[0x14] + b2[0x15];
    b1[0x15] = (b2[0x14] - b2[0x15]) * HELPER_cos4_0;
    b1[0x16] = b2[0x16] + b2[0x17];
    b1[0x17] = (b2[0x17] - b2[0x16]) * HELPER_cos4_0;
    b1[0x16] += b1[0x17];
    b1[0x14] += b1[0x16];
    b1[0x16] += b1[0x15];
    b1[0x15] += b1[0x17];

    b1[0x18] = b2[0x18] + b2[0x19];
    b1[0x19] = (b2[0x18] - b2[0x19]) * HELPER_cos4_0;
    b1[0x1A] = b2[0x1A] + b2[0x1B];
    b1[0x1B] = (b2[0x1B] - b2[0x1A]) * HELPER_cos4_0;
    b1[0x1A] += b1[0x1B];

    b1[0x1C] = b2[0x1C] + b2[0x1D];
    b1[0x1D] = (b2[0x1C] - b2[0x1D]) * HELPER_cos4_0;
    b1[0x1E] = b2[0x1E] + b2[0x1F];
    b1[0x1F] = (b2[0x1F] - b2[0x1E]) * HELPER_cos4_0;
    b1[0x1E] += b1[0x1F];
    b1[0x1C] += b1[0x1E];
    b1[0x1E] += b1[0x1D];
    b1[0x1D] += b1[0x1F];

    out0[0x10 * 16] = b1[0x00];
    out0[0x10 * 12] = b1[0x04];
    out0[0x10 * 8] = b1[0x02];
    out0[0x10 * 4] = b1[0x06];
    out0[0x10 * 0] = b1[0x01];
    out1[0x10 * 0] = b1[0x01];
    out1[0x10 * 4] = b1[0x05];
    out1[0x10 * 8] = b1[0x03];
    out1[0x10 * 12] = b1[0x07];

    b1[0x08] += b1[0x0C];
    out0[0x10 * 14] = b1[0x08];
    b1[0x0C] += b1[0x0A];
    out0[0x10 * 10] = b1[0x0C];
    b1[0x0A] += b1[0x0E];
    out0[0x10 * 6] = b1[0x0A];
    b1[0x0E] += b1[0x09];
    out0[0x10 * 2] = b1[0x0E];
    b1[0x09] += b1[0x0D];
    out1[0x10 * 2] = b1[0x09];
    b1[0x0D] += b1[0x0B];
    out1[0x10 * 6] = b1[0x0D];
    b1[0x0B] += b1[0x0F];
    out1[0x10 * 10] = b1[0x0B];
    out1[0x10 * 14] = b1[0x0F];

    b1[0x18] += b1[0x1C];
    out0[0x10 * 15] = b1[0x10] + b1[0x18];
    out0[0x10 * 13] = b1[0x18] + b1[0x14];
    b1[0x1C] += b1[0x1A];
    out0[0x10 * 11] = b1[0x14] + b1[0x1C];
    out0[0x10 * 9] = b1[0x1C] + b1[0x12];
    b1[0x1A] += b1[0x1E];
    out0[0x10 * 7] = b1[0x12] + b1[0x1A];
    out0[0x10 * 5] = b1[0x1A] + b1[0x16];
    b1[0x1E] += b1[0x19];
    out0[0x10 * 3] = b1[0x16] + b1[0x1E];
    out0[0x10 * 1] = b1[0x1E] + b1[0x11];
    b1[0x19] += b1[0x1D];
    out1[0x10 * 1] = b1[0x11] + b1[0x19];
    out1[0x10 * 3] = b1[0x19] + b1[0x15];
    b1[0x1D] += b1[0x1B];
    out1[0x10 * 5] = b1[0x15] + b1[0x1D];
    out1[0x10 * 7] = b1[0x1D] + b1[0x13];
    b1[0x1B] += b1[0x1F];
    out1[0x10 * 9] = b1[0x13] + b1[0x1B];
    out1[0x10 * 11] = b1[0x1B] + b1[0x17];
    out1[0x10 * 13] = b1[0x17] + b1[0x1F];
    out1[0x10 * 15] = b1[0x1F];
}

/**
  \brief Synthesizes 32 output samples of one channel from 32 subband samples.
  \param channel   Channel (selects the history and buffer offset).
  \param pSamples  Receives the 32 samples.
  \param pBand     The 32 subband samples.
*/
// 0x8314CD30
void HELPER_CMpegBase::PolySynth(int channel, float *pSamples, float *pBand)
{
    // The history is a pair of 16 x 16-entry rings; the DCT output alternates between them.
    int bo = (mBandOffset[channel] - 1) & 0xF;
    int bob1 = bo & 1;
    int bob2 = bob1 ^ 1;
    float (*buf)[288] = mpPolySynthHistoryF[channel];

    mBandOffset[channel] = bo;
    HELPER_dct64(buf[bob1] + ((bo + bob1) & 0xF), buf[bob2] + bo + bob2, pBand);

    float *b0 = buf[bob2];
    int bo1 = bo + bob2;
    const float *window = HELPER_decwin + 16 - bo1;
    int j;

    for (j = 16; j; j--, b0 += 0x10, window += 0x20)
    {
        float sum;
        sum = window[0x0] * b0[0x0];
        sum -= window[0x1] * b0[0x1];
        sum += window[0x2] * b0[0x2];
        sum -= window[0x3] * b0[0x3];
        sum += window[0x4] * b0[0x4];
        sum -= window[0x5] * b0[0x5];
        sum += window[0x6] * b0[0x6];
        sum -= window[0x7] * b0[0x7];
        sum += window[0x8] * b0[0x8];
        sum -= window[0x9] * b0[0x9];
        sum += window[0xA] * b0[0xA];
        sum -= window[0xB] * b0[0xB];
        sum += window[0xC] * b0[0xC];
        sum -= window[0xD] * b0[0xD];
        sum += window[0xE] * b0[0xE];
        sum -= window[0xF] * b0[0xF];
        *pSamples++ = sum;
    }

    {
        float sum;
        sum = window[0x0] * b0[0x0];
        sum += window[0x2] * b0[0x2];
        sum += window[0x4] * b0[0x4];
        sum += window[0x6] * b0[0x6];
        sum += window[0x8] * b0[0x8];
        sum += window[0xA] * b0[0xA];
        sum += window[0xC] * b0[0xC];
        sum += window[0xE] * b0[0xE];
        *pSamples++ = sum;
        b0 -= 0x10;
        window -= 0x20;
    }

    window += bo1 << 1;

    for (j = 15; j; j--, b0 -= 0x10, window -= 0x20)
    {
        float sum;
        sum = -window[-0x1] * b0[0x0];
        sum -= window[-0x2] * b0[0x1];
        sum -= window[-0x3] * b0[0x2];
        sum -= window[-0x4] * b0[0x3];
        sum -= window[-0x5] * b0[0x4];
        sum -= window[-0x6] * b0[0x5];
        sum -= window[-0x7] * b0[0x6];
        sum -= window[-0x8] * b0[0x7];
        sum -= window[-0x9] * b0[0x8];
        sum -= window[-0xA] * b0[0x9];
        sum -= window[-0xB] * b0[0xA];
        sum -= window[-0xC] * b0[0xB];
        sum -= window[-0xD] * b0[0xC];
        sum -= window[-0xE] * b0[0xD];
        sum -= window[-0xF] * b0[0xE];
        sum -= window[-0x0] * b0[0xF];
        *pSamples++ = sum;
    }
}

} // namespace core
} // namespace audio
} // namespace rw
