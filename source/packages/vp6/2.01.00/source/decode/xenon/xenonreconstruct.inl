// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The VP6 decoder's block reconstruction on Xenon (VMX): a predicted or intra block plus its inverse-transformed
/// residual, saturated to pixels and stored into the frame, optionally into a second ("Ext") buffer too. Included by
/// criticalpath.c.
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (the binary's __FILE__
/// names it; the asserts sit on the lines the binary passes; parameter names are Skate 2's and the asserts'). Map
/// flags: ScalarReconInter_Xenon, ReconBlock_Xenon and the Inter/Block Ext variants are inline (`f i`; called but not
/// inlined: plain inline), ScalarReconIntra_Xenon and ScalarReconIntraExt_Xenon out of line (`f`). The Ext variants
/// have no caller in this binary; SameAlignment is a reconstructed name.
///
/// A block row is 8 pixels, half of a 16-byte line. Rows are computed as 8 halfwords, two rows packed into one vector,
/// and stored with stvewx, which writes the word of the vector at the address's position in its line: a row at the
/// start of a line must be in the first half of the packed vector, a row at the middle (address & 15 is 8) in the
/// second half. The next row (LineStep, a multiple of 16, further on) has the same position, so it is stored from the
/// vector with its halves swapped (vsldoi by 8 bytes).

#ifndef VP6_XENONRECONSTRUCT_INL
#define VP6_XENONRECONSTRUCT_INL

#include <assert.h>
#include <ppcintrinsics.h>
#include <vectorintrinsics.h>

#include "vp6/type_aliases.h"

/// A row of an inter block: the 8 reference pixels at Offset zero-extended to halfwords, plus the residual
/// (saturated).
#define INTER_ROW(RefPtr, Offset, Change) \
    __vaddshs(__vperm(vZero.mVec, __lvlx(RefPtr, Offset), vPerm_UI8UI16.mVec), Change)

/// A row of an intra block: the residual plus 128.
#define INTRA_ROW(Change) \
    __vaddshs(Change, v128.mVec)

/// Stores two packed rows: the row at Dest's position, Dest advanced by Step, the next row from the swapped halves,
/// Dest advanced again.
#define STORE_ROW_PAIR(Pair, Dest, Step)                                        \
    {                                                                           \
        __vector4 Next = __vsldoi(Pair, Pair, 8);                               \
                                                                                \
        __stvewx(Pair, Dest, 0);                                                \
        __stvewx(Pair, Dest, 4);                                                \
        Dest += Step;                                                           \
        __stvewx(Next, Dest, 0);                                                \
        __stvewx(Next, Dest, 4);                                                \
        Dest += Step;                                                           \
    }

/// STORE_ROW_PAIR into Dest and into Ext (at the same position in its lines), row by row.
#define STORE_ROW_PAIR_EXT(Pair, Dest, Step, Ext, ExtStep)                      \
    {                                                                           \
        __vector4 Next = __vsldoi(Pair, Pair, 8);                               \
                                                                                \
        __stvewx(Pair, Dest, 0);                                                \
        __stvewx(Pair, Dest, 4);                                                \
        Dest += Step;                                                           \
        __stvewx(Pair, Ext, 0);                                                 \
        __stvewx(Pair, Ext, 4);                                                 \
        Ext += ExtStep;                                                         \
        __stvewx(Next, Dest, 0);                                                \
        __stvewx(Next, Dest, 4);                                                \
        Dest += Step;                                                           \
        __stvewx(Next, Ext, 0);                                                 \
        __stvewx(Next, Ext, 4);                                                 \
        Ext += ExtStep;                                                         \
    }

/// Stores two rows into a buffer whose rows are at the middle of their lines (Mid) and one whose rows start their
/// lines (Start).
#define STORE_ROWS_BOTH(Row0, Row1, Mid, MidStep, Start, StartStep)             \
    {                                                                           \
        __vector4 FirstRow = (Row0);                                            \
        __vector4 SecondRow = (Row1);                                           \
        __vector4 PairMid = __vpkshus(SecondRow, FirstRow);                     \
        __vector4 PairStart = __vpkshus(FirstRow, SecondRow);                   \
                                                                                \
        STORE_ROW_PAIR(PairMid, Mid, MidStep);                                  \
        STORE_ROW_PAIR(PairStart, Start, StartStep);                            \
    }









































































































































/**
  \brief Reconstructs an inter block whose prediction is the reference frame unmoved: reference pixels plus
         residual, saturated, into the frame.
  \param ReconPtr   The block in the frame being decoded (8-byte aligned).
  \param RefPtr     The block in the reference frame (8-byte aligned).
  \param ChangePtr  The residual: 8 rows of 8 INT16 (16-byte aligned).
  \param LineStep   The frames' stride (a multiple of 16).
*/
// 0x83CD6BB8
inline void ScalarReconInter_Xenon(UINT8 *__restrict ReconPtr, UINT8 *__restrict RefPtr, INT16 *__restrict ChangePtr,
                                   UINT32 LineStep)
{
    __vector4 *Change = (__vector4 *)ChangePtr;
    __vector4 Pair;

    assert(((long)ChangePtr & (16-1)) == 0);

    // A block row is half of a 16-byte line.
    assert(((long)ReconPtr & (8-1)) == 0);
    assert(((long)RefPtr & (8-1)) == 0);

    // Every row has the same position in its line.
    assert(((long)LineStep & (16-1)) == 0);

    if ((long)ReconPtr & (16-1))
    {
        // At the middle of the line: the first row of each pair goes into the second half.
        Pair = __vpkshus(INTER_ROW(RefPtr, LineStep, Change[1]), INTER_ROW(RefPtr, 0, Change[0]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTER_ROW(RefPtr, 3 * LineStep, Change[3]), INTER_ROW(RefPtr, 2 * LineStep, Change[2]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTER_ROW(RefPtr, 5 * LineStep, Change[5]), INTER_ROW(RefPtr, 4 * LineStep, Change[4]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTER_ROW(RefPtr, 7 * LineStep, Change[7]), INTER_ROW(RefPtr, 6 * LineStep, Change[6]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
    }
    else
    {
        Pair = __vpkshus(INTER_ROW(RefPtr, 0, Change[0]), INTER_ROW(RefPtr, LineStep, Change[1]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTER_ROW(RefPtr, 2 * LineStep, Change[2]), INTER_ROW(RefPtr, 3 * LineStep, Change[3]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTER_ROW(RefPtr, 4 * LineStep, Change[4]), INTER_ROW(RefPtr, 5 * LineStep, Change[5]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTER_ROW(RefPtr, 6 * LineStep, Change[6]), INTER_ROW(RefPtr, 7 * LineStep, Change[7]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
    }
}








































































































































































































/**
  \brief ScalarReconInter_Xenon that also stores the block into a second buffer.
  \param ReconPtr       The block in the frame being decoded (8-byte aligned).
  \param RefPtr         The block in the reference frame (8-byte aligned).
  \param ChangePtr      The residual: 8 rows of 8 INT16 (16-byte aligned).
  \param LineStep       The frames' stride (a multiple of 16).
  \param ExtPtr         The block in the second buffer (8-byte aligned).
  \param ExtLineStep    The second buffer's stride (a multiple of 16).
  \param SameAlignment  Nonzero when ExtPtr has the same position in its 16-byte line as ReconPtr.
*/
// 0x83CD6F30
inline void ScalarReconInterExt_Xenon(UINT8 *__restrict ReconPtr, UINT8 *__restrict RefPtr,
                                      INT16 *__restrict ChangePtr, UINT32 LineStep, UINT8 *__restrict ExtPtr,
                                      UINT32 ExtLineStep, int SameAlignment)
{
    __vector4 *Change = (__vector4 *)ChangePtr;
    __vector4 Pair;
    UINT8 *__restrict MidPtr;
    UINT32 MidStep;
    UINT8 *__restrict StartPtr;
    UINT32 StartStep;

    assert(((long)ChangePtr & (16-1)) == 0);

    // A block row is half of a 16-byte line.
    assert(((long)ReconPtr & (8-1)) == 0);
    assert(((long)RefPtr & (8-1)) == 0);
    assert(((long)ExtPtr & (8-1)) == 0);

    // Every row has the same position in its line.
    assert(((long)LineStep & (16-1)) == 0);
    assert(((long)ExtLineStep & (16-1)) == 0);

    if (SameAlignment)
    {
        if ((long)ReconPtr & (16-1))
        {
            // Both at the middle of their lines.







            assert((long)ExtPtr & (16-1));

            Pair = __vpkshus(INTER_ROW(RefPtr, LineStep, Change[1]), INTER_ROW(RefPtr, 0, Change[0]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTER_ROW(RefPtr, 3 * LineStep, Change[3]), INTER_ROW(RefPtr, 2 * LineStep, Change[2]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTER_ROW(RefPtr, 5 * LineStep, Change[5]), INTER_ROW(RefPtr, 4 * LineStep, Change[4]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTER_ROW(RefPtr, 7 * LineStep, Change[7]), INTER_ROW(RefPtr, 6 * LineStep, Change[6]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
        }
        else
        {
            // Both at the start of their lines.

















































































































            assert(((long)ExtPtr & (16-1)) == 0);

            Pair = __vpkshus(INTER_ROW(RefPtr, 0, Change[0]), INTER_ROW(RefPtr, LineStep, Change[1]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTER_ROW(RefPtr, 2 * LineStep, Change[2]), INTER_ROW(RefPtr, 3 * LineStep, Change[3]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTER_ROW(RefPtr, 4 * LineStep, Change[4]), INTER_ROW(RefPtr, 5 * LineStep, Change[5]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTER_ROW(RefPtr, 6 * LineStep, Change[6]), INTER_ROW(RefPtr, 7 * LineStep, Change[7]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
        }
    }
    else
    {
        // One buffer at the middle of its lines, the other at the start: each pair of rows is packed both ways.
        if ((long)ReconPtr & (16-1))
        {
























































































































            assert(((long)ExtPtr & (16-1)) == 0);
            MidPtr = ReconPtr;
            MidStep = LineStep;
            StartPtr = ExtPtr;
            StartStep = ExtLineStep;
        }
        else
        {
            assert((long)ExtPtr & (16-1));
            MidPtr = ExtPtr;
            MidStep = ExtLineStep;
            StartPtr = ReconPtr;
            StartStep = LineStep;
        }

        STORE_ROWS_BOTH(INTER_ROW(RefPtr, 0, Change[0]), INTER_ROW(RefPtr, LineStep, Change[1]),
                        MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(INTER_ROW(RefPtr, 2 * LineStep, Change[2]), INTER_ROW(RefPtr, 3 * LineStep, Change[3]),
                        MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(INTER_ROW(RefPtr, 4 * LineStep, Change[4]), INTER_ROW(RefPtr, 5 * LineStep, Change[5]),
                        MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(INTER_ROW(RefPtr, 6 * LineStep, Change[6]), INTER_ROW(RefPtr, 7 * LineStep, Change[7]),
                        MidPtr, MidStep, StartPtr, StartStep);
    }
}






































































































































































/**
  \brief Reconstructs an intra block: residual plus 128, saturated, into the frame.
  \param ReconPtr   The block in the frame being decoded (8-byte aligned).
  \param ChangePtr  The residual: 8 rows of 8 INT16 (128-byte aligned).
  \param LineStep   The frame's stride (a multiple of 16).
*/
// 0x83CD7710
void ScalarReconIntra_Xenon(UINT8 *__restrict ReconPtr, UINT16 *__restrict ChangePtr, UINT32 LineStep)
{
    __vector4 *Change = (__vector4 *)ChangePtr;
    __vector4 Pair;

    assert(((long)ChangePtr & (128-1)) == 0);

    // A block row is half of a 16-byte line.
    assert(((long)ReconPtr & (8-1)) == 0);

    // (The binary asserts the same expression again here.)
    assert(((long)ReconPtr & (8-1)) == 0);

    if ((long)ReconPtr & (16-1))
    {
        // At the middle of the line: the first row of each pair goes into the second half.
        Pair = __vpkshus(INTRA_ROW(Change[1]), INTRA_ROW(Change[0]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTRA_ROW(Change[3]), INTRA_ROW(Change[2]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTRA_ROW(Change[5]), INTRA_ROW(Change[4]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTRA_ROW(Change[7]), INTRA_ROW(Change[6]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
    }
    else
    {
        Pair = __vpkshus(INTRA_ROW(Change[0]), INTRA_ROW(Change[1]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTRA_ROW(Change[2]), INTRA_ROW(Change[3]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTRA_ROW(Change[4]), INTRA_ROW(Change[5]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
        Pair = __vpkshus(INTRA_ROW(Change[6]), INTRA_ROW(Change[7]));
        STORE_ROW_PAIR(Pair, ReconPtr, LineStep);
    }
}














































































































































/**
  \brief ScalarReconIntra_Xenon that also stores the block into a second buffer.
  \param ReconPtr       The block in the frame being decoded (8-byte aligned).
  \param ChangePtr      The residual: 8 rows of 8 INT16 (128-byte aligned).
  \param LineStep       The frame's stride (a multiple of 16).
  \param ExtPtr         The block in the second buffer (8-byte aligned).
  \param ExtLineStep    The second buffer's stride (a multiple of 16).
  \param SameAlignment  Nonzero when ExtPtr has the same position in its 16-byte line as ReconPtr.
*/
// 0x83CD7958
void ScalarReconIntraExt_Xenon(UINT8 *__restrict ReconPtr, UINT16 *__restrict ChangePtr, UINT32 LineStep,
                               UINT8 *__restrict ExtPtr, UINT32 ExtLineStep, int SameAlignment)
{
    __vector4 *Change = (__vector4 *)ChangePtr;
    __vector4 Pair;
    UINT8 *__restrict MidPtr;
    UINT32 MidStep;
    UINT8 *__restrict StartPtr;
    UINT32 StartStep;

    assert(((long)ChangePtr & (128-1)) == 0);

    // A block row is half of a 16-byte line.
    assert(((long)ReconPtr & (8-1)) == 0);
    assert(((long)ExtPtr & (8-1)) == 0);

    // Every row has the same position in its line.
    assert(((long)LineStep & (16-1)) == 0);
    assert(((long)ExtLineStep & (16-1)) == 0);

    if (SameAlignment)
    {
        if ((long)ReconPtr & (16-1))
        {
            // Both at the middle of their lines.


            assert((long)ExtPtr & (16-1));

            Pair = __vpkshus(INTRA_ROW(Change[1]), INTRA_ROW(Change[0]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTRA_ROW(Change[3]), INTRA_ROW(Change[2]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTRA_ROW(Change[5]), INTRA_ROW(Change[4]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTRA_ROW(Change[7]), INTRA_ROW(Change[6]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
        }
        else
        {
            // Both at the start of their lines.

























































































            assert(((long)ExtPtr & (16-1)) == 0);

            Pair = __vpkshus(INTRA_ROW(Change[0]), INTRA_ROW(Change[1]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTRA_ROW(Change[2]), INTRA_ROW(Change[3]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTRA_ROW(Change[4]), INTRA_ROW(Change[5]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(INTRA_ROW(Change[6]), INTRA_ROW(Change[7]));
            STORE_ROW_PAIR_EXT(Pair, ReconPtr, LineStep, ExtPtr, ExtLineStep);
        }
    }
    else
    {
        // One buffer at the middle of its lines, the other at the start: each pair of rows is packed both ways.
        if ((long)ReconPtr & (16-1))
        {
































































































            assert(((long)ExtPtr & (16-1)) == 0);
            MidPtr = ReconPtr;
            MidStep = LineStep;
            StartPtr = ExtPtr;
            StartStep = ExtLineStep;
        }
        else
        {
            assert((long)ExtPtr & (16-1));
            MidPtr = ExtPtr;
            MidStep = ExtLineStep;
            StartPtr = ReconPtr;
            StartStep = LineStep;
        }

        STORE_ROWS_BOTH(INTRA_ROW(Change[0]), INTRA_ROW(Change[1]), MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(INTRA_ROW(Change[2]), INTRA_ROW(Change[3]), MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(INTRA_ROW(Change[4]), INTRA_ROW(Change[5]), MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(INTRA_ROW(Change[6]), INTRA_ROW(Change[7]), MidPtr, MidStep, StartPtr, StartStep);
    }
}

























































































































































/**
  \brief Reconstructs a motion-compensated block: the filtered prediction plus the residual, saturated, into the
         frame.
  \param SrcBlock     The prediction: 8 rows of 8 INT16 (16-byte aligned).
  \param ReconRefPtr  The residual: 8 rows of 8 INT16 (16-byte aligned).
  \param DestBlock    The block in the frame being decoded (8-byte aligned).
  \param LineStep     The frame's stride (a multiple of 16).
*/
// 0x83CD7F80
inline void ReconBlock_Xenon(INT16 *__restrict SrcBlock, INT16 *__restrict ReconRefPtr, UINT8 *__restrict DestBlock,
                             UINT32 LineStep)
{
    __vector4 *Src = (__vector4 *)SrcBlock;
    __vector4 *Residual = (__vector4 *)ReconRefPtr;
    __vector4 Row0;
    __vector4 Row1;
    __vector4 Pair;

    assert(((long)SrcBlock & (16-1)) == 0);
    assert(((long)ReconRefPtr & (16-1)) == 0);

    if ((long)DestBlock & (16-1))
    {
        // At the middle of the line: the first row of each pair goes into the second half.
        Row0 = __vaddshs(*Src++, *Residual++);
        Row1 = __vaddshs(*Src++, *Residual++);
        Pair = __vpkshus(Row1, Row0);
        STORE_ROW_PAIR(Pair, DestBlock, LineStep);
        Row0 = __vaddshs(*Src++, *Residual++);
        Row1 = __vaddshs(*Src++, *Residual++);
        Pair = __vpkshus(Row1, Row0);
        STORE_ROW_PAIR(Pair, DestBlock, LineStep);
        Row0 = __vaddshs(*Src++, *Residual++);
        Row1 = __vaddshs(*Src++, *Residual++);
        Pair = __vpkshus(Row1, Row0);
        STORE_ROW_PAIR(Pair, DestBlock, LineStep);
        Row0 = __vaddshs(*Src++, *Residual++);
        Row1 = __vaddshs(*Src++, *Residual++);
        Pair = __vpkshus(Row1, Row0);
        STORE_ROW_PAIR(Pair, DestBlock, LineStep);
    }
    else
    {
        Row0 = __vaddshs(*Src++, *Residual++);
        Row1 = __vaddshs(*Src++, *Residual++);
        Pair = __vpkshus(Row0, Row1);
        STORE_ROW_PAIR(Pair, DestBlock, LineStep);
        Row0 = __vaddshs(*Src++, *Residual++);
        Row1 = __vaddshs(*Src++, *Residual++);
        Pair = __vpkshus(Row0, Row1);
        STORE_ROW_PAIR(Pair, DestBlock, LineStep);
        Row0 = __vaddshs(*Src++, *Residual++);
        Row1 = __vaddshs(*Src++, *Residual++);
        Pair = __vpkshus(Row0, Row1);
        STORE_ROW_PAIR(Pair, DestBlock, LineStep);
        Row0 = __vaddshs(*Src++, *Residual++);
        Row1 = __vaddshs(*Src++, *Residual++);
        Pair = __vpkshus(Row0, Row1);
        STORE_ROW_PAIR(Pair, DestBlock, LineStep);
    }
}













































































































































































/**
  \brief ReconBlock_Xenon that also stores the block into a second buffer.
  \param SrcBlock       The prediction: 8 rows of 8 INT16 (16-byte aligned).
  \param ReconRefPtr    The residual: 8 rows of 8 INT16 (16-byte aligned).
  \param DestBlock      The block in the frame being decoded (8-byte aligned).
  \param LineStep       The frame's stride (a multiple of 16).
  \param ExtPtr         The block in the second buffer (8-byte aligned).
  \param ExtLineStep    The second buffer's stride (a multiple of 16).
  \param SameAlignment  Nonzero when ExtPtr has the same position in its 16-byte line as DestBlock.
*/
// 0x83CD8220
inline void ReconBlockExt_Xenon(INT16 *__restrict SrcBlock, INT16 *__restrict ReconRefPtr,
                                UINT8 *__restrict DestBlock, UINT32 LineStep, UINT8 *__restrict ExtPtr,
                                UINT32 ExtLineStep, int SameAlignment)
{
    __vector4 *Src = (__vector4 *)SrcBlock;
    __vector4 *Residual = (__vector4 *)ReconRefPtr;
    __vector4 Row0;
    __vector4 Row1;
    __vector4 Pair;
    UINT8 *__restrict MidPtr;
    UINT32 MidStep;
    UINT8 *__restrict StartPtr;
    UINT32 StartStep;

    assert(((long)SrcBlock & (16-1)) == 0);
    assert(((long)ReconRefPtr & (16-1)) == 0);

    // A block row is half of a 16-byte line.
    assert(((long)ExtPtr & (8-1)) == 0);
    assert(((long)DestBlock & (8-1)) == 0);

    Row0 = __vaddshs(Src[0], Residual[0]);
    Row1 = __vaddshs(Src[1], Residual[1]);

    if (SameAlignment)
    {
        if ((long)DestBlock & (16-1))
        {
            // Both at the middle of their lines.






















            assert((long)ExtPtr & (16-1));

            Pair = __vpkshus(Row1, Row0);
            STORE_ROW_PAIR_EXT(Pair, DestBlock, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(__vaddshs(Src[3], Residual[3]), __vaddshs(Src[2], Residual[2]));
            STORE_ROW_PAIR_EXT(Pair, DestBlock, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(__vaddshs(Src[5], Residual[5]), __vaddshs(Src[4], Residual[4]));
            STORE_ROW_PAIR_EXT(Pair, DestBlock, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(__vaddshs(Src[7], Residual[7]), __vaddshs(Src[6], Residual[6]));
            STORE_ROW_PAIR_EXT(Pair, DestBlock, LineStep, ExtPtr, ExtLineStep);
        }
        else
        {
            // Both at the start of their lines.


































































            assert(((long)ExtPtr & (16-1)) == 0);

            Pair = __vpkshus(Row0, Row1);
            STORE_ROW_PAIR_EXT(Pair, DestBlock, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(__vaddshs(Src[2], Residual[2]), __vaddshs(Src[3], Residual[3]));
            STORE_ROW_PAIR_EXT(Pair, DestBlock, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(__vaddshs(Src[4], Residual[4]), __vaddshs(Src[5], Residual[5]));
            STORE_ROW_PAIR_EXT(Pair, DestBlock, LineStep, ExtPtr, ExtLineStep);
            Pair = __vpkshus(__vaddshs(Src[6], Residual[6]), __vaddshs(Src[7], Residual[7]));
            STORE_ROW_PAIR_EXT(Pair, DestBlock, LineStep, ExtPtr, ExtLineStep);
        }
    }
    else
    {
        // One buffer at the middle of its lines, the other at the start: each pair of rows is packed both ways.
        if ((long)DestBlock & (16-1))
        {









































































            assert(((long)ExtPtr & (16-1)) == 0);
            MidPtr = DestBlock;
            MidStep = LineStep;
            StartPtr = ExtPtr;
            StartStep = ExtLineStep;
        }
        else
        {
            assert((long)ExtPtr & (16-1));
            MidPtr = ExtPtr;
            MidStep = ExtLineStep;
            StartPtr = DestBlock;
            StartStep = LineStep;
        }

        STORE_ROWS_BOTH(Row0, Row1,
                        MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(__vaddshs(Src[2], Residual[2]), __vaddshs(Src[3], Residual[3]),
                        MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(__vaddshs(Src[4], Residual[4]), __vaddshs(Src[5], Residual[5]),
                        MidPtr, MidStep, StartPtr, StartStep);
        STORE_ROWS_BOTH(__vaddshs(Src[6], Residual[6]), __vaddshs(Src[7], Residual[7]),
                        MidPtr, MidStep, StartPtr, StartStep);
    }
}

#endif // VP6_XENONRECONSTRUCT_INL
