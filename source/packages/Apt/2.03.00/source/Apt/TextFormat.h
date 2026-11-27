// (c) Electronic Arts. All Rights Reserved.

/// \file
/// TextFormat: the text format of dynamic text fields and TextFormat objects.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// (TextFormat, 32 bytes) and the Apt 3.02.02 TextFormat.h (which adds nLeading and nTracking);
/// the constructors and copyTextFormatObj are in TextFormat.cpp.

#ifndef APT_TEXTFORMAT_H
#define APT_TEXTFORMAT_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // InterlockedDecrement, InterlockedIncrement, LONG
#include "apt.h"  // AptStringAlignment
#include "aptstring/eastring.h"
#include "DogmaAllocator.h"

class AptValue;

/// A text format (32 bytes, from the non-GC pool): font, size, colour, alignment, style
/// flags, indent and margins.
struct TextFormat
{
    /**
      \brief Allocates a text format from the non-GC pool (the pool stores the size in front of it).
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A03060
    static void *operator new(unsigned int size)
    {
        return gpNonGCPoolManager->SizeVerifyAllocate(size);
    }

    /**
      \brief Returns a text format to the non-GC pool, asserting it was allocated with \a size bytes.
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A03070
    static void operator delete(void *p, unsigned int size)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    EAStringC pFontName;
    float fSize;
    int nColor;
    AptStringAlignment eAlignment;
    unsigned int nFontStyle;
    int nIndent;
    int nLeftMargin;
    int nRightMargin;

    TextFormat(const TextFormat *pNewTextObj);

    TextFormat(AptValue *pFName, float fFonstSize, unsigned int nFontColor, int isBold, int isItalic, int isUnderline, int nUrl, int nTarget,
               AptValue *pStringAlignment, int nLMargin, int nRMargin, int nIndentation, int nLeadingArgument);

    void copyTextFormatObj(const TextFormat *pNewTextObj);
};

#endif // APT_TEXTFORMAT_H
