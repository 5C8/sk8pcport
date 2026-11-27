// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptTextFormat: the ActionScript TextFormat object (an object holding a TextFormat).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary, the Skate 2 PDB
/// and the Apt 3.02.02 AptTextFormat.h (this version has no tracking argument); the member
/// lookup and set handlers are in AptTextFormat.cpp.

#ifndef APTOBJECT_APTTEXTFORMAT_H
#define APTOBJECT_APTTEXTFORMAT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptObject/AptObject.h"
#include "TextFormat.h"

/// TextFormat object (64 bytes, AptVFT_TextFormat): the object members (font, size, color,
/// bold, ...) read and write its TextFormat.
class AptTextFormat : public AptObject
{
public:
    /**
      \brief Allocates a text format object from the garbage-collected pool.
      \param size  Size of the object in bytes.
      \return      The memory for the new object.
    */
    // 0x83A030D8
    static void *operator new(unsigned int size)
    {
        return gpGCPoolManager->AllocateAptValueGC(size);
    }

    /**
      \brief Returns a text format object to the garbage-collected pool (asserting the size).
      \param p     The object's memory.
      \param size  Size of the object in bytes.
    */
    // 0x83A177A8
    static void operator delete(void *p, unsigned int size)
    {
        gpGCPoolManager->DeallocateAptValueGC((AptValueGC *)p, size);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *);

    /// Makes a copy of a text format.
    // 0x83A176E0
    AptTextFormat(const TextFormat *pNewTextObj)
        : AptObject(AptVFT_TextFormat),
          mTextFormat(pNewTextObj)
    {
    }

    /// new TextFormat(font, size, color, bold, italic, underline, url, target, align, leftMargin,
    /// rightMargin, indent, leading).
    // 0x83A24918
    AptTextFormat(AptValue *pFName, float fFonstSize, unsigned int nFontColor, int isBold, int isItalic, int isUnderline, int nUrl, int nTarget,
                  AptValue *pStringAlignment, int nLMargin, int nRMargin, int nIndentation, int nLeading)
        : AptObject(AptVFT_TextFormat),
          mTextFormat(pFName, fFonstSize, nFontColor, isBold, isItalic, isUnderline, nUrl, nTarget, pStringAlignment, nLMargin, nRMargin, nIndentation, nLeading)
    {
    }

    virtual AptValue *objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const;

    virtual bool objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue);

    /// \return  The text format.
    // 0x839E62D8
    TextFormat *GetTextFormat()
    {
        return &mTextFormat;
    }

protected:
    // 0x83A17810
    virtual ~AptTextFormat()
    {
    }

    TextFormat mTextFormat;
};

#endif // APTOBJECT_APTTEXTFORMAT_H
