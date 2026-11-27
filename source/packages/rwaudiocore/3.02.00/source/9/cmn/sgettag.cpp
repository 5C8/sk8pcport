// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 tagged data: SNDI_gettag, which reads the next tag of a patch's timbres or a stream header.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sgettag.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order; Skate It (rwmovie's copy of
/// SND9) has SNDI_gettag in sgettag.cpp too. Names of locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Tag size byte meaning that a 4-byte big-endian size follows.
enum
{
    kSndTagSizeLong = 0xFF
};

/**
  \brief Reads the next tag: skips padding, then reads the tag's type and, unless the tag has no data, its size
         (one byte, or 0xFF and four bytes), its data pointer and, for data of at most 4 bytes, its value.
  \param pInfo  The read position (ptag) and the tag read (tagtype, tagval, tagptr, tagsize).
  \return       1 when a tag was read, 0 at the end of the data (kSndTagEndOfData).
*/
// 0x8312ADD0
int SNDI_gettag(SNDTAGINFO *pInfo)
{
    while (*pInfo->ptag == kSndTagPad)
    {
        ++pInfo->ptag;
    }

    pInfo->tagtype = *pInfo->ptag;
    if (pInfo->tagtype == kSndTagEndOfData)
    {
        return 0;
    }

    ++pInfo->ptag;
    if (pInfo->tagtype != kSndTagMarker && pInfo->tagtype != kSndTagEndOfTimbre)
    {
        pInfo->tagsize = *pInfo->ptag;
        if (pInfo->tagsize == kSndTagSizeLong)
        {
            pInfo->tagsize = SNDI_getb(pInfo->ptag + 1, 4);
            pInfo->ptag += 4;
        }
        ++pInfo->ptag;
        pInfo->tagptr = pInfo->ptag;
        if (pInfo->tagsize <= 4)
        {
            pInfo->tagval = SNDI_getb(pInfo->ptag, pInfo->tagsize);
        }
        pInfo->ptag += pInfo->tagsize;
    }
    return 1;
}
