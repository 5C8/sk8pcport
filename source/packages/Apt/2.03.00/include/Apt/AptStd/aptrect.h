// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptRect: an axis-aligned rectangle in movie coordinates (text field bounds, scissor rectangles).
/// Apt.lib shipped without debug info and the Skate 1 PDB has no type record for it: rebuilt from the
/// Apt 3.02.02 AptRect.h and the Skate 2 PDB (16 bytes, same members); AptRenderItemDynamicText::SetBounds
/// (0x839E3930) copies its four words.

#ifndef APT_APTSTD_APTRECT_H
#define APT_APTSTD_APTRECT_H

#if defined _MSC_VER
    #pragma once
#endif

/// A rectangle given by its edges (16 bytes).
struct AptRect
{
    float fLeft, fTop, fRight, fBottom;
};

#endif // APT_APTSTD_APTRECT_H
