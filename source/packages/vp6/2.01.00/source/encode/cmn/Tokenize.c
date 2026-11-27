// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 encoder's tokenizer: turns a block's quantized coefficients into DCT tokens (with the frame's token, zero
/// run and nonzero statistics), and estimates what a block's tokens would cost for the rate-distortion mode decision.
/// The vp6encode library shipped without debug info, so this file was rebuilt from the binary (parameter names and
/// DctValueTokens are Skate 2's; local names and constants are reconstructions).

#include <stdlib.h>

#include "../../decode/cmn/compdll.h"
#include "../../decode/cmn/TokenEntropy.h"

/// The largest coefficient magnitude DctValueTokens covers (it holds the values -DCT_MAX_VALUE to DCT_MAX_VALUE - 1).
#define DCT_MAX_VALUE           2048

/// The longest run of zero DC tokens (or of blocks ending at the first AC position) one token can carry: the Huffman
/// run code covers lengths 1 to 74.
#define MAX_TOKEN_RUN           74

/// Zero runs that start at this coefficient position or later use the second set of zero-run statistics.
#define ZRL_BAND2_START         6

/// The estimated cost of a DC token with its extra bits, in 1/64 bits (EstDcTokenCosts is in 1/64 bits).
#define DC_TOKEN_COST(cpi, Token, Plane) \
    ((cpi)->EstDcTokenCosts[Plane][Token] + (ExtraBitLengths_VP6[Token] << 6))

/// The estimated cost of an AC token with its extra bits, in 1/64 bits.
#define AC_TOKEN_COST(cpi, Token, Band, Plane, Prec) \
    ((cpi)->EstAcTokenCosts[Prec][Plane][Band][Token] + (ExtraBitLengths_VP6[Token] << 6))

/// Token (and extra bits: sign in bit 0, the offset within the value category above it) of each coefficient value,
/// indexed by value + DCT_MAX_VALUE; filled by FillValueTokens.
static _TOKENEXTRA DctValueTokens[2 * DCT_MAX_VALUE];

/**
  \brief Fills DctValueTokens: the token of each coefficient value and its extra bits.
*/
// 0x83CE6B18
void FillValueTokens(void)
{
    int i;
    UINT32 AbsValue;
    UINT32 Offset;
    _TOKENEXTRA *ValueToken;

    // The last value (DCT_MAX_VALUE - 1) is never filled and keeps an all-zero entry.
    for (i = -DCT_MAX_VALUE; i < DCT_MAX_VALUE - 1; i++)
    {
        AbsValue = abs(i);
        ValueToken = &DctValueTokens[i + DCT_MAX_VALUE];

        if (i == 0)
        {
            ValueToken->Token = ZERO_TOKEN;
        }
        else if (AbsValue < VP6_DctRangeMinVals[DCT_VAL_CATEGORY1])
        {
            // ONE_TOKEN to FOUR_TOKEN: the token is the magnitude, the only extra bit the sign
            ValueToken->Token = AbsValue;
            ValueToken->Extra = (i < 0);
        }
        else
        {
            // A value category: the extra bits hold the offset from the category's smallest magnitude
            if (AbsValue < VP6_DctRangeMinVals[DCT_VAL_CATEGORY2])
            {
                ValueToken->Token = DCT_VAL_CATEGORY1;
                Offset = AbsValue - VP6_DctRangeMinVals[DCT_VAL_CATEGORY1];
            }
            else if (AbsValue < VP6_DctRangeMinVals[DCT_VAL_CATEGORY3])
            {
                ValueToken->Token = DCT_VAL_CATEGORY2;
                Offset = AbsValue - VP6_DctRangeMinVals[DCT_VAL_CATEGORY2];
            }
            else if (AbsValue < VP6_DctRangeMinVals[DCT_VAL_CATEGORY4])
            {
                ValueToken->Token = DCT_VAL_CATEGORY3;
                Offset = AbsValue - VP6_DctRangeMinVals[DCT_VAL_CATEGORY3];
            }
            else if (AbsValue < VP6_DctRangeMinVals[DCT_VAL_CATEGORY5])
            {
                ValueToken->Token = DCT_VAL_CATEGORY4;
                Offset = AbsValue - VP6_DctRangeMinVals[DCT_VAL_CATEGORY4];
            }
            else if (AbsValue < VP6_DctRangeMinVals[DCT_VAL_CATEGORY6])
            {
                ValueToken->Token = DCT_VAL_CATEGORY5;
                Offset = AbsValue - VP6_DctRangeMinVals[DCT_VAL_CATEGORY5];
            }
            else
            {
                ValueToken->Token = DCT_VAL_CATEGORY6;
                Offset = AbsValue - VP6_DctRangeMinVals[DCT_VAL_CATEGORY6];
            }
            ValueToken->Extra = (Offset << 1) | (i < 0);
        }
    }
}

/**
  \brief Tokenizes one block's coefficients into the token list (cpi->CoeffTokenPtr) and counts them in the frame's
         statistics: the nonzero count per position, the DC and AC token distributions, the zero runs, and the plane's
         runs of zero DC tokens and of blocks that end at the first AC position (each run's length is stored in the
         Extra of the token that started it).
  \param cpi      The encoder instance.
  \param RawData  The block's quantized coefficients (in natural order).
  \param Plane    0 for luma, 1 for chroma.
  \param Above    Context of the block above (its Token becomes whether this block's DC is nonzero).
  \param Left     Context of the block to the left (likewise).
  \return         The EobOffsetTable entry of the position of the block's last token.
*/
// 0x83CE6C50
UINT32 TokenizeFrag(CP_INSTANCE *cpi, INT16 *RawData, UINT32 Plane, BLOCK_CONTEXT *Above, BLOCK_CONTEXT *Left)
{
    int CoeffIndex;
    UINT32 Pos;
    int Value;
    UINT32 TokenPos;
    int LastNonZero = 0;
    int Run;
    UINT32 Token;
    UINT32 Prec;
    UINT32 Band;

    // Count the zero and nonzero AC coefficients per position and find the last nonzero one in scan order.
    for (CoeffIndex = 1; CoeffIndex < BLOCK_SIZE; CoeffIndex++)
    {
        Pos = cpi->pb.ModifiedScanOrder[CoeffIndex];
        if (RawData[Pos])
        {
            LastNonZero = CoeffIndex;
            cpi->FrameNzCount[Pos][1]++;
        }
        else
        {
            cpi->FrameNzCount[Pos][0]++;
        }
    }

    // The DC token. Zero DCs of a plane are counted as runs: the first token of a run is counted in the run
    // statistics and carries its length.
    if (RawData[0])
    {
        if (cpi->CurrentDcZeroRun[Plane] > 0)
        {
            cpi->DcZeroRunStartPtr[Plane]->Extra = cpi->CurrentDcZeroRun[Plane];
            cpi->CurrentDcZeroRun[Plane] = 0;
        }
        Value = RawData[0] + DCT_MAX_VALUE;
        Token = DctValueTokens[Value].Token;
        cpi->CoeffTokenPtr->Token = Token;
        cpi->CoeffTokenPtr->Extra = DctValueTokens[Value].Extra;
        cpi->FrameDcTokenDist2[Plane][Token]++;
    }
    else
    {
        Token = ZERO_TOKEN;
        cpi->CoeffTokenPtr->Token = ZERO_TOKEN;
        cpi->CoeffTokenPtr->Extra = 0;
        if (cpi->CurrentDcZeroRun[Plane] == 0)
        {
            cpi->DcZeroRunStartPtr[Plane] = cpi->CoeffTokenPtr;
            cpi->FrameDcTokenDist2[Plane][ZERO_TOKEN]++;
        }
        cpi->CurrentDcZeroRun[Plane]++;
        if (cpi->CurrentDcZeroRun[Plane] >= MAX_TOKEN_RUN)
        {
            cpi->DcZeroRunStartPtr[Plane]->Extra = cpi->CurrentDcZeroRun[Plane];
            cpi->CurrentDcZeroRun[Plane] = 0;
        }
    }
    cpi->CoeffTokenPtr->LastTokenL = Left->Token;
    cpi->CoeffTokenPtr->LastTokenA = Above->Token;
    cpi->FrameDcTokenDist[Plane][Token]++;
    Prec = VP6_PrevTokenIndex[Token];
    cpi->CoeffTokenPtr++;

    Left->Token = (Token != ZERO_TOKEN);
    Above->Token = (Token != ZERO_TOKEN);

    // The AC tokens up to the last nonzero coefficient: a ZERO_TOKEN for each run of zeros (Extra = run length - 1),
    // then the value's token.
    CoeffIndex = 1;
    TokenPos = 1;
    while (CoeffIndex <= LastNonZero)
    {
        Run = 0;
        while (RawData[cpi->pb.ModifiedScanOrder[CoeffIndex]] == 0)
        {
            CoeffIndex++;
            Run++;
        }

        // A coded AC coefficient ends the plane's run of blocks that ended at the first AC position.
        if (cpi->CurrentAc1EobRun[Plane] > 0)
        {
            cpi->Ac1EobRunStartPtr[Plane]->Extra = cpi->CurrentAc1EobRun[Plane];
            cpi->CurrentAc1EobRun[Plane] = 0;
        }

        if (Run > 0)
        {
            cpi->CoeffTokenPtr->Token = ZERO_TOKEN;
            cpi->CoeffTokenPtr->Extra = Run - 1;
            Band = VP6_CoeffToBand[TokenPos];
            cpi->FrameAcTokenDist[Prec][Plane][Band][ZERO_TOKEN]++;
            cpi->FrameAcTokenDist2[Prec][Plane][Band][ZERO_TOKEN]++;
            Prec = VP6_PrevTokenIndex[ZERO_TOKEN];
            cpi->FrameZrlDist[TokenPos >= ZRL_BAND2_START][Run]++;
            cpi->FrameZeroCount[TokenPos >= ZRL_BAND2_START]++;
            TokenPos += Run;
            cpi->CoeffTokenPtr++;
        }

        Value = RawData[cpi->pb.ModifiedScanOrder[CoeffIndex++]] + DCT_MAX_VALUE;
        cpi->CoeffTokenPtr->Token = DctValueTokens[Value].Token;
        cpi->CoeffTokenPtr->Extra = DctValueTokens[Value].Extra;
        Band = VP6_CoeffToBand[TokenPos];
        TokenPos++;
        cpi->FrameAcTokenDist[Prec][Plane][Band][cpi->CoeffTokenPtr->Token]++;
        cpi->FrameAcTokenDist2[Prec][Plane][Band][cpi->CoeffTokenPtr->Token]++;
        Prec = VP6_PrevTokenIndex[cpi->CoeffTokenPtr->Token];
        cpi->CoeffTokenPtr++;
    }

    // End of block, unless the last coefficient was coded. Blocks of a plane that end at the first AC position are
    // counted as runs, like the zero DCs.
    if (CoeffIndex < BLOCK_SIZE)
    {
        cpi->CoeffTokenPtr->Token = DCT_EOB_TOKEN;
        cpi->CoeffTokenPtr->Extra = 0;
        Band = VP6_CoeffToBand[TokenPos];
        if (TokenPos == 1)
        {
            if (cpi->CurrentAc1EobRun[Plane] == 0)
            {
                cpi->Ac1EobRunStartPtr[Plane] = cpi->CoeffTokenPtr;
                cpi->FrameAcTokenDist2[Prec][Plane][Band][DCT_EOB_TOKEN]++;
            }
            cpi->CurrentAc1EobRun[Plane]++;
            if (cpi->CurrentAc1EobRun[Plane] >= MAX_TOKEN_RUN)
            {
                cpi->Ac1EobRunStartPtr[Plane]->Extra = cpi->CurrentAc1EobRun[Plane];
                cpi->CurrentAc1EobRun[Plane] = 0;
            }
        }
        else
        {
            cpi->FrameAcTokenDist2[Prec][Plane][Band][DCT_EOB_TOKEN]++;
        }
        cpi->FrameAcTokenDist[Prec][Plane][Band][DCT_EOB_TOKEN]++;
        cpi->CoeffTokenPtr++;
        TokenPos++;
    }

    return cpi->pb.EobOffsetTable[TokenPos - 1];
}

/**
  \brief The estimated cost of one token (EstDcTokenCosts / EstAcTokenCosts plus its extra bits), in 1/64 bits.
  \param cpi    The encoder instance.
  \param Token  The token.
  \param Band   The coefficient band of its position, or -1 for the DC token.
  \param Plane  0 for luma, 1 for chroma.
  \param Prec   The class of the preceding token (VP6_PrevTokenIndex; not used for the DC).
  \return       The cost.
*/
// 0x83CE71F8
UINT32 TokenCost_RD(CP_INSTANCE *cpi, UINT8 Token, int Band, UINT8 Plane, UINT8 Prec)
{
    if (Band == -1)
        return cpi->EstDcTokenCosts[Plane][Token] + (ExtraBitLengths_VP6[Token] << 6);
    else
        return cpi->EstAcTokenCosts[Prec][Plane][Band][Token] + (ExtraBitLengths_VP6[Token] << 6);
}

/**
  \brief Adds the estimated cost of one block's tokens to a macroblock's cost (rate-distortion mode decision); the
         token list and statistics are not touched.
  \param cpi      The encoder instance.
  \param RawData  The block's quantized coefficients (in natural order).
  \param Plane    0 for luma, 1 for chroma.
  \param MbCost   The cost the block's tokens are added to (1/64 bits).
  \return         The position of the block's last token.
*/
// 0x83CE7290
UINT8 TokenizeFrag_RD(CP_INSTANCE *cpi, INT16 *RawData, UINT32 Plane, UINT32 *MbCost)
{
    UINT32 CoeffIndex = 1;
    UINT8 TokenPos = 1;
    UINT8 Token;
    UINT32 Prec;
    int Run;
    int Value;

    // The costs are TokenCost_RD's, written out (the binary indexes them with the full Plane).
    Token = (UINT8)DctValueTokens[RawData[0] + DCT_MAX_VALUE].Token;
    *MbCost += DC_TOKEN_COST(cpi, Token, Plane);
    Prec = VP6_PrevTokenIndex[Token];

    do
    {
        // Binary quirk, kept: at the end of the block the zero test reads ModifiedScanOrder[64] (the first byte of
        // EobOffsetTable) before the position test stops the run.
        Run = 0;
        while (RawData[cpi->pb.ModifiedScanOrder[CoeffIndex]] == 0 && CoeffIndex < BLOCK_SIZE)
        {
            CoeffIndex++;
            Run++;
        }

        if (CoeffIndex == BLOCK_SIZE)
        {
            // Only zeros left: end of block where the run started.
            *MbCost += AC_TOKEN_COST(cpi, DCT_EOB_TOKEN, VP6_CoeffToBand[TokenPos], Plane, Prec);
            Prec = VP6_PrevTokenIndex[DCT_EOB_TOKEN];
        }
        else
        {
            Value = RawData[cpi->pb.ModifiedScanOrder[CoeffIndex]];
            if (Run > 0)
            {
                *MbCost += AC_TOKEN_COST(cpi, ZERO_TOKEN, VP6_CoeffToBand[TokenPos], Plane, Prec);
                Prec = VP6_PrevTokenIndex[ZERO_TOKEN];
                *MbCost += cpi->EstZrlCosts[TokenPos >= ZRL_BAND2_START][Run];
                TokenPos += Run;
            }
            Token = (UINT8)DctValueTokens[Value + DCT_MAX_VALUE].Token;
            *MbCost += AC_TOKEN_COST(cpi, Token, VP6_CoeffToBand[TokenPos], Plane, Prec);
            Prec = VP6_PrevTokenIndex[Token];
        }

        CoeffIndex++;
        TokenPos++;
    }
    while (CoeffIndex < BLOCK_SIZE);

    return TokenPos - 1;
}
