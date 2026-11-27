// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Border extension of a reconstructed VP6 frame: copies each plane's edge pixels into the border around it, so
/// motion vectors may point outside the picture (unrestricted motion vectors).
/// The vp6decode library shipped without debug info, so this file was rebuilt from the binary (local names are
/// Skate It's).

#include "vp6/type_aliases.h"

#include <string.h>

#include "postp.h"

/**
  \brief Fills the borders of the three planes of a reconstructed frame from their edge pixels: each row's first and
         last pixel are repeated to the left and right, then the first and last rows (borders included) are repeated
         above and below.
  \param pbi           Geometry of the frame buffer.
  \param DestReconPtr  The frame buffer.
*/
// 0x83CD20F8
void UpdateUMVBorder(FRAMEINFO_INSTANCE *pbi, unsigned char *DestReconPtr)
{
    INT32 i;
    INT32 PlaneHeight;
    UINT8 *SrcPtr1;
    UINT8 *SrcPtr2;
    UINT8 *DestPtr1;
    UINT8 *DestPtr2;
    UINT32 Border = pbi->MVBorder;
    INT32 PlaneStride = pbi->YStride;

    // Y plane: left and right borders.
    PlaneHeight = pbi->VFragments * 8;
    SrcPtr1 = DestReconPtr + pbi->ReconYDataOffset;
    SrcPtr2 = SrcPtr1 + 8 * pbi->HFragments - 1;
    DestPtr1 = SrcPtr1 - Border;
    DestPtr2 = SrcPtr2 + 1;
    for (i = 0; i < PlaneHeight; i++)
    {
        memset(DestPtr1, SrcPtr1[0], Border);
        memset(DestPtr2, SrcPtr2[0], Border);
        SrcPtr1 += PlaneStride;
        SrcPtr2 += PlaneStride;
        DestPtr1 += PlaneStride;
        DestPtr2 += PlaneStride;
    }

    // Y plane: top and bottom borders (the Y plane starts the buffer, so its top border is the buffer's start).
    SrcPtr1 = DestReconPtr + Border * PlaneStride;
    SrcPtr2 = SrcPtr1 + (pbi->VFragments * 8 - 1) * PlaneStride;
    DestPtr1 = DestReconPtr;
    DestPtr2 = SrcPtr2 + PlaneStride;
    for (i = 0; i < (INT32)Border; i++)
    {
        memcpy(DestPtr1, SrcPtr1, PlaneStride);
        memcpy(DestPtr2, SrcPtr2, PlaneStride);
        DestPtr1 += PlaneStride;
        DestPtr2 += PlaneStride;
    }

    // U plane: left and right borders, half the luma border.
    Border /= 2;
    PlaneStride = pbi->UVStride;
    PlaneHeight = pbi->VFragments * 4;
    SrcPtr1 = DestReconPtr + pbi->ReconUDataOffset;
    SrcPtr2 = SrcPtr1 + 4 * pbi->HFragments - 1;
    DestPtr1 = SrcPtr1 - Border;
    DestPtr2 = SrcPtr2 + 1;
    for (i = 0; i < PlaneHeight; i++)
    {
        memset(DestPtr1, SrcPtr1[0], Border);
        memset(DestPtr2, SrcPtr2[0], Border);
        SrcPtr1 += PlaneStride;
        SrcPtr2 += PlaneStride;
        DestPtr1 += PlaneStride;
        DestPtr2 += PlaneStride;
    }

    // U plane: top and bottom borders.
    SrcPtr1 = DestReconPtr + pbi->ReconUDataOffset - Border;
    SrcPtr2 = SrcPtr1 + (pbi->VFragments * 4 - 1) * PlaneStride;
    DestPtr1 = SrcPtr1 - Border * PlaneStride;
    DestPtr2 = SrcPtr2 + PlaneStride;
    for (i = 0; i < (INT32)Border; i++)
    {
        memcpy(DestPtr1, SrcPtr1, PlaneStride);
        memcpy(DestPtr2, SrcPtr2, PlaneStride);
        DestPtr1 += PlaneStride;
        DestPtr2 += PlaneStride;
    }

    // V plane: left and right borders.
    SrcPtr1 = DestReconPtr + pbi->ReconVDataOffset;
    SrcPtr2 = SrcPtr1 + 4 * pbi->HFragments - 1;
    DestPtr1 = SrcPtr1 - Border;
    DestPtr2 = SrcPtr2 + 1;
    for (i = 0; i < PlaneHeight; i++)
    {
        memset(DestPtr1, SrcPtr1[0], Border);
        memset(DestPtr2, SrcPtr2[0], Border);
        SrcPtr1 += PlaneStride;
        SrcPtr2 += PlaneStride;
        DestPtr1 += PlaneStride;
        DestPtr2 += PlaneStride;
    }

    // V plane: top and bottom borders.
    SrcPtr1 = DestReconPtr + pbi->ReconVDataOffset - Border;
    SrcPtr2 = SrcPtr1 + (pbi->VFragments * 4 - 1) * PlaneStride;
    DestPtr1 = SrcPtr1 - Border * PlaneStride;
    DestPtr2 = SrcPtr2 + PlaneStride;
    for (i = 0; i < (INT32)Border; i++)
    {
        memcpy(DestPtr1, SrcPtr1, PlaneStride);
        memcpy(DestPtr2, SrcPtr2, PlaneStride);
        DestPtr1 += PlaneStride;
        DestPtr2 += PlaneStride;
    }
}
