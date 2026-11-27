// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Decoding of the VP6 macroblock mode probabilities: the frame header picks a codebook entry per mode context and
/// sends corrections, from which the probabilities of every node of the mode tree are derived.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's; the tables are the binary's data).

#include "vp6/type_aliases.h"

#include "pbdll.h"
#include "decodemode.h"

/// Mode probability codebook (0x82540650): for each context and entry, the (same as last, otherwise) pair of each
/// mode, as transmitted counts.
const unsigned char VP6_ModeVq[MODETYPES][MODEVECTORS][MAX_MODES * 2] =
{
    {
        { 9,  15,  32,  25,   7,  19,   9,  21,   1,  12,  14,  12,   3,  18,  14,  23,   3,  10,   0,   4 },
        { 48,  39,   1,   2,  11,  27,  29,  44,   7,  27,   1,   4,   0,   3,   1,   6,   1,   2,   0,   0 },
        { 21,  32,   1,   2,   4,  10,  32,  43,   6,  23,   2,   3,   1,  19,   1,   6,  12,  21,   0,   7 },
        { 69,  83,   0,   0,   0,   2,  10,  29,   3,  12,   0,   1,   0,   3,   0,   3,   2,   2,   0,   0 },
        { 11,  20,   1,   4,  18,  36,  43,  48,  13,  35,   0,   2,   0,   5,   3,  12,   1,   2,   0,   0 },
        { 70,  44,   0,   1,   2,  10,  37,  46,   8,  26,   0,   2,   0,   2,   0,   2,   0,   1,   0,   0 },
        { 8,  15,   0,   1,   8,  21,  74,  53,  22,  42,   0,   1,   0,   2,   0,   3,   1,   2,   0,   0 },
        { 141,  42,   0,   0,   1,   4,  11,  24,   1,  11,   0,   1,   0,   1,   0,   2,   0,   0,   0,   0 },
        { 8,  19,   4,  10,  24,  45,  21,  37,   9,  29,   0,   3,   1,   7,  11,  25,   0,   2,   0,   1 },
        { 46,  42,   0,   1,   2,  10,  54,  51,  10,  30,   0,   2,   0,   2,   0,   1,   0,   1,   0,   0 },
        { 28,  32,   0,   0,   3,  10,  75,  51,  14,  33,   0,   1,   0,   2,   0,   1,   1,   2,   0,   0 },
        { 100,  46,   0,   1,   3,   9,  21,  37,   5,  20,   0,   1,   0,   2,   1,   2,   0,   1,   0,   0 },
        { 27,  29,   0,   1,   9,  25,  53,  51,  12,  34,   0,   1,   0,   3,   1,   5,   0,   2,   0,   0 },
        { 80,  38,   0,   0,   1,   4,  69,  33,   5,  16,   0,   1,   0,   1,   0,   0,   0,   1,   0,   0 },
        { 16,  20,   0,   0,   2,   8, 104,  49,  15,  33,   0,   1,   0,   1,   0,   1,   1,   1,   0,   0 },
        { 194,  16,   0,   0,   1,   1,   1,   9,   1,   3,   0,   0,   0,   1,   0,   1,   0,   0,   0,   0 },
    },
    {
        { 41,  22,   1,   0,   1,  31,   0,   0,   0,   0,   0,   1,   1,   7,   0,   1,  98,  25,   4,  10 },
        { 123,  37,   6,   4,   1,  27,   0,   0,   0,   0,   5,   8,   1,   7,   0,   1,  12,  10,   0,   2 },
        { 26,  14,  14,  12,   0,  24,   0,   0,   0,   0,  55,  17,   1,   9,   0,  36,   5,   7,   1,   3 },
        { 209,   5,   0,   0,   0,  27,   0,   0,   0,   0,   0,   1,   0,   1,   0,   1,   0,   0,   0,   0 },
        { 2,   5,   4,   5,   0, 121,   0,   0,   0,   0,   0,   3,   2,   4,   1,   4,   2,   2,   0,   1 },
        { 175,   5,   0,   1,   0,  48,   0,   0,   0,   0,   0,   2,   0,   1,   0,   2,   0,   1,   0,   0 },
        { 83,   5,   2,   3,   0, 102,   0,   0,   0,   0,   1,   3,   0,   2,   0,   1,   0,   0,   0,   0 },
        { 233,   6,   0,   0,   0,   8,   0,   0,   0,   0,   0,   1,   0,   1,   0,   0,   0,   1,   0,   0 },
        { 34,  16, 112,  21,   1,  28,   0,   0,   0,   0,   6,   8,   1,   7,   0,   3,   2,   5,   0,   2 },
        { 159,  35,   2,   2,   0,  25,   0,   0,   0,   0,   3,   6,   0,   5,   0,   1,   4,   4,   0,   1 },
        { 75,  39,   5,   7,   2,  48,   0,   0,   0,   0,   3,  11,   2,  16,   1,   4,   7,  10,   0,   2 },
        { 212,  21,   0,   1,   0,   9,   0,   0,   0,   0,   1,   2,   0,   2,   0,   0,   2,   2,   0,   0 },
        { 4,   2,   0,   0,   0, 172,   0,   0,   0,   0,   0,   1,   0,   2,   0,   0,   2,   0,   0,   0 },
        { 187,  22,   1,   1,   0,  17,   0,   0,   0,   0,   3,   6,   0,   4,   0,   1,   4,   4,   0,   1 },
        { 133,   6,   1,   2,   1,  70,   0,   0,   0,   0,   0,   2,   0,   4,   0,   3,   1,   1,   0,   0 },
        { 251,   1,   0,   0,   0,   2,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0 },
    },
    {
        { 2,   3,   2,   3,   0,   2,   0,   2,   0,   0,  11,   4,   1,   4,   0,   2,   3,   2,   0,   4 },
        { 49,  46,   3,   4,   7,  31,  42,  41,   0,   0,   2,   6,   1,   7,   1,   4,   2,   4,   0,   1 },
        { 26,  25,   1,   1,   2,  10,  67,  39,   0,   0,   1,   1,   0,  14,   0,   2,  31,  26,   1,   6 },
        { 103,  46,   1,   2,   2,  10,  33,  42,   0,   0,   1,   4,   0,   3,   0,   1,   1,   3,   0,   0 },
        { 14,  31,   9,  13,  14,  54,  22,  29,   0,   0,   2,   6,   4,  18,   6,  13,   1,   5,   0,   1 },
        { 85,  39,   0,   0,   1,   9,  69,  40,   0,   0,   0,   1,   0,   3,   0,   1,   2,   3,   0,   0 },
        { 31,  28,   0,   0,   3,  14, 130,  34,   0,   0,   0,   1,   0,   3,   0,   1,   3,   3,   0,   1 },
        { 171,  25,   0,   0,   1,   5,  25,  21,   0,   0,   0,   1,   0,   1,   0,   0,   0,   0,   0,   0 },
        { 17,  21,  68,  29,   6,  15,  13,  22,   0,   0,   6,  12,   3,  14,   4,  10,   1,   7,   0,   3 },
        { 51,  39,   0,   1,   2,  12,  91,  44,   0,   0,   0,   2,   0,   3,   0,   1,   2,   3,   0,   1 },
        { 81,  25,   0,   0,   2,   9, 106,  26,   0,   0,   0,   1,   0,   1,   0,   1,   1,   1,   0,   0 },
        { 140,  37,   0,   1,   1,   8,  24,  33,   0,   0,   1,   2,   0,   2,   0,   1,   1,   2,   0,   0 },
        { 14,  23,   1,   3,  11,  53,  90,  31,   0,   0,   0,   3,   1,   5,   2,   6,   1,   2,   0,   0 },
        { 123,  29,   0,   0,   1,   7,  57,  30,   0,   0,   0,   1,   0,   1,   0,   1,   0,   1,   0,   0 },
        { 13,  14,   0,   0,   4,  20, 175,  20,   0,   0,   0,   1,   0,   1,   0,   1,   1,   1,   0,   0 },
        { 202,  23,   0,   0,   1,   3,   2,   9,   0,   0,   0,   1,   0,   1,   0,   1,   0,   0,   0,   0 },
    },
};

/// Key frame mode probabilities (0x82540A10), as transmitted counts.
const unsigned char VP6_BaselineXmittedProbs[4][2][MAX_MODES] =
{
    { { 42,   2,   7,  42,  22,   3,   2,   5,   1,   0 },
      { 69,   1,   1,  44,   6,   1,   0,   1,   0,   0 } },
    { { 8,   1,   8,   0,   0,   2,   1,   0,   1,   0 },
      { 229,   1,   0,   0,   0,   1,   0,   0,   1,   0 } },
    { { 35,   1,   6,  34,   0,   2,   1,   1,   1,   0 },
      { 122,   1,   1,  46,   0,   1,   0,   0,   1,   0 } },
    { { 64,   0,  64,  64,  64,   0,   0,   0,   0,   0 },
      { 64,   0,  64,  64,  64,   0,   0,   0,   0,   0 } },
};

/**
  \brief Derives the mode tree probabilities from the transmitted counts: for every context and every last mode, the
         probability that the mode repeats, and the probabilities of the nine tree nodes that pick among the other
         modes (the last mode's count is left out).
  \param pbi  The decoder instance.
*/
// 0x83CDF210
void VP6_BuildModeTree(PB_INSTANCE *pbi)
{
    int i;
    int j;
    int k;
    unsigned int Counts[MAX_MODES];
    unsigned int total;

    // For each mode seen last ...
    for (i = 0; i < MAX_MODES; i++)
    {
        // ... and each mode context (no candidate vector, a nearest one, nearest and near)
        for (j = 0; j < MODETYPES; j++)
        {
            // The counts of the other modes; the last mode is coded by probModeSame instead.
            total = 0;
            for (k = 0; k < MAX_MODES; k++)
            {
                if (i == k)
                    Counts[k] = 0;
                else
                    Counts[k] = 100 * pbi->probXmitted[j][0][k];
                total += Counts[k];
            }

            pbi->probModeSame[j][i] = 255 - 255 * pbi->probXmitted[j][1][i] /
                                                (1 + pbi->probXmitted[j][1][i] + pbi->probXmitted[j][0][i]);

            // Last-frame modes without four vectors against the rest.
            pbi->probMode[j][i][0] = 1 + 255 * (Counts[CODE_INTER_NO_MV] + Counts[CODE_INTER_PLUS_MV] +
                                                Counts[CODE_INTER_NEAREST_MV] + Counts[CODE_INTER_NEAR_MV]) /
                                               (1 + total);
            // No or a coded vector against the candidates.
            pbi->probMode[j][i][1] = 1 + 255 * (Counts[CODE_INTER_NO_MV] + Counts[CODE_INTER_PLUS_MV]) /
                                               (1 + Counts[CODE_INTER_NO_MV] + Counts[CODE_INTER_PLUS_MV] +
                                                Counts[CODE_INTER_NEAREST_MV] + Counts[CODE_INTER_NEAR_MV]);
            // Intra and four vectors against the golden frame modes.
            pbi->probMode[j][i][2] = 1 + 255 * (Counts[CODE_INTRA] + Counts[CODE_INTER_FOURMV]) /
                                               (1 + Counts[CODE_INTRA] + Counts[CODE_INTER_FOURMV] +
                                                Counts[CODE_USING_GOLDEN] + Counts[CODE_GOLDEN_MV] +
                                                Counts[CODE_GOLD_NEAREST_MV] + Counts[CODE_GOLD_NEAR_MV]);
            pbi->probMode[j][i][3] = 1 + 255 * Counts[CODE_INTER_NO_MV] /
                                               (1 + Counts[CODE_INTER_NO_MV] + Counts[CODE_INTER_PLUS_MV]);
            pbi->probMode[j][i][4] = 1 + 255 * Counts[CODE_INTER_NEAREST_MV] /
                                               (1 + Counts[CODE_INTER_NEAREST_MV] + Counts[CODE_INTER_NEAR_MV]);
            pbi->probMode[j][i][5] = 1 + 255 * Counts[CODE_INTRA] /
                                               (1 + Counts[CODE_INTRA] + Counts[CODE_INTER_FOURMV]);
            // Golden frame without or with a coded vector against the golden candidates.
            pbi->probMode[j][i][6] = 1 + 255 * (Counts[CODE_USING_GOLDEN] + Counts[CODE_GOLDEN_MV]) /
                                               (1 + Counts[CODE_USING_GOLDEN] + Counts[CODE_GOLDEN_MV] +
                                                Counts[CODE_GOLD_NEAREST_MV] + Counts[CODE_GOLD_NEAR_MV]);
            pbi->probMode[j][i][7] = 1 + 255 * Counts[CODE_USING_GOLDEN] /
                                               (1 + Counts[CODE_USING_GOLDEN] + Counts[CODE_GOLDEN_MV]);
            pbi->probMode[j][i][8] = 1 + 255 * Counts[CODE_GOLD_NEAREST_MV] /
                                               (1 + Counts[CODE_GOLD_NEAREST_MV] + Counts[CODE_GOLD_NEAR_MV]);
        }
    }
}

/**
  \brief Decodes one correction of a transmitted mode count: 0, +-4 or +-8, +-12 .. +-24, or +-4 times a 7-bit value.
  \param pbi  The decoder instance (its first partition).
  \return     The correction.
*/
// 0x83CDF478
int VP6_decodeModeDiff(PB_INSTANCE *pbi)
{
    int sign;
    int diff;

    if (!VP6_DecodeBool(&pbi->br, 205))
        return 0;

    sign = 1 - 2 * VP6_DecodeBool128(&pbi->br);

    if (!VP6_DecodeBool(&pbi->br, 171))
        return sign << (3 - VP6_DecodeBool(&pbi->br, 83));

    if (!VP6_DecodeBool(&pbi->br, 199))
    {
        if (VP6_DecodeBool(&pbi->br, 140))
            return sign * 12;
        if (VP6_DecodeBool(&pbi->br, 125))
            return sign * 16;
        if (VP6_DecodeBool(&pbi->br, 104))
            return sign * 20;
        return sign * 24;
    }

    diff = VP6_bitread(&pbi->br, 7);
    return sign * diff * 4;
}

/**
  \brief Reads the mode probabilities of an inter frame: per mode context an optional codebook entry and optional
         corrections of every count, then derives the mode tree probabilities.
  \param pbi  The decoder instance.
*/
// 0x83CDF5B0
void VP6_DecodeModeProbs(PB_INSTANCE *pbi)
{
    int i;
    int j;
    int whichVector;
    int diff;

    for (i = 0; i < MODETYPES; i++)
    {
        // A new codebook entry for this context.
        if (VP6_DecodeBool(&pbi->br, 174))
        {
            whichVector = VP6_bitread(&pbi->br, 4);
            for (j = 0; j < MAX_MODES; j++)
            {
                pbi->probXmitted[i][1][j] = VP6_ModeVq[i][whichVector][j * 2];
                pbi->probXmitted[i][0][j] = VP6_ModeVq[i][whichVector][j * 2 + 1];
            }
        }

        // Corrections of the counts, clamped to 0 .. 255.
        if (VP6_DecodeBool(&pbi->br, 254))
        {
            for (j = 0; j < MAX_MODES; j++)
            {
                diff = VP6_decodeModeDiff(pbi);
                diff += pbi->probXmitted[i][1][j];
                pbi->probXmitted[i][1][j] = (UINT8)((diff < 0) ? 0 : ((diff > 255) ? 255 : diff));

                diff = VP6_decodeModeDiff(pbi);
                diff += pbi->probXmitted[i][0][j];
                pbi->probXmitted[i][0][j] = (UINT8)((diff < 0) ? 0 : ((diff > 255) ? 255 : diff));
            }
        }
    }

    VP6_BuildModeTree(pbi);
}
