// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CompareDescriptor: finds what differs between two image descriptors (private to converter\comparedescriptor.cpp).

#ifndef IMAGEOPERATE_BASE_CONVERTER_PRIVATE_COMPAREDESCRIPTOR_H
#define IMAGEOPERATE_BASE_CONVERTER_PRIVATE_COMPAREDESCRIPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/image.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/// Compares a source and a target image descriptor: Apply sets one flag per PossibleChange (alignment, endianness, format, size,
/// mipmap levels, palette, pitch, type...) where the two differ, QueryChange tests a flag. Both descriptors start empty (format
/// NA, alignment 128, 1 mipmap level). No code in the game calls it.
class CompareDescriptor
{
public:
    /// The properties of an image descriptor that can differ between source and target.
    enum PossibleChange
    {
        COMPARE_ALIGNMENT = 0,
        COMPARE_ENDIANNESS = 1,
        COMPARE_FORMAT = 2,
        COMPARE_HEIGHT = 3,
        COMPARE_NUMCUBEFACES = 4,
        COMPARE_NUMMIPMAPLEVELS = 5,
        COMPARE_NUMVOLUMESLICES = 6,
        COMPARE_PALETTE_FORMAT = 7,
        COMPARE_PALETTE_NUMENTRIES = 8,
        COMPARE_PITCH = 9,
        COMPARE_TYPE = 10,
        COMPARE_WIDTH = 11,
        COMPARE_NUMPOSSIBLECHANGES = 12,
        COMPARE_FORCEENUMSIZEINT = 2147483647,
    };

    typedef unsigned int PossibleChangeFlagUnit;
    enum
    {
        NumPossibleChangeBits = 12,
        PossibleChangeFlagUnitBits = 32,
        NumPossibleChangeUnits = 1,
        PossibleChangeFlagSize = 4,
        NumPossibleChange_ForceEnumSizeInt = 2147483647,
    };

private:
    Image::Descriptor mSourceDescriptor;
    Image::Descriptor mTargetDescriptor;
    unsigned int mPossibleChangeFlag[1];

public:
    CompareDescriptor(const CompareDescriptor &other);

    CompareDescriptor();

    ~CompareDescriptor();

    CompareDescriptor &operator=(const CompareDescriptor &other);

    void SetSourceImageDescriptor(const Image::Descriptor &srcDesc);

    void SetTargetImageDescriptor(const Image::Descriptor &targDesc);

    int Apply();

    bool QueryChange(CompareDescriptor::PossibleChange change);

private:
    void SetPossibleChangeFlag(CompareDescriptor::PossibleChange change, bool value);

    bool GetPossibleChangeFlag(CompareDescriptor::PossibleChange change);
};

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // IMAGEOPERATE_BASE_CONVERTER_PRIVATE_COMPAREDESCRIPTOR_H
