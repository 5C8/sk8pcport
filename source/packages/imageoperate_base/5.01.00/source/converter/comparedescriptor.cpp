// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CompareDescriptor: finds the properties in which a source and a target image descriptor differ.

#include "private_comparedescriptor.h"

#include "eabase/eabase.h"
#include "rw/core/string.h"
#include "rw/graphics/imageoperate/detail/imagedescriptor_inl.h"
#include "rw/graphics/imageoperate/imageformatinfo.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Constructs a comparison of two empty descriptors (the change flags are set by Apply).
*/
// 0x8345DD40
CompareDescriptor::CompareDescriptor()
{
}

/**
  \brief Copies another comparison: both descriptors (reserved fields included) and the change flags.
  \param other  The comparison to copy.
*/
// 0x83449478
CompareDescriptor::CompareDescriptor(const CompareDescriptor &other)
: mSourceDescriptor(other.mSourceDescriptor),
  mTargetDescriptor(other.mTargetDescriptor)
{
#line 51
    RwMemcpy(mPossibleChangeFlag, other.mPossibleChangeFlag, PossibleChangeFlagSize);
}

// 0x834495F0
CompareDescriptor::~CompareDescriptor()
{
}

/**
  \brief Assigns another comparison: both descriptors (Image::Descriptor::operator=, which keeps the
         reserved fields) and the change flags.
  \param other  The comparison to copy.
  \return       This comparison.
*/
// 0x834495F8
CompareDescriptor &CompareDescriptor::operator=(const CompareDescriptor &other)
{
    if (this != &other)
    {
        mSourceDescriptor = other.mSourceDescriptor;
        mTargetDescriptor = other.mTargetDescriptor;
#line 79
        RwMemcpy(mPossibleChangeFlag, other.mPossibleChangeFlag, PossibleChangeFlagSize);
    }

    return *this;
}

/**
  \brief Sets the source descriptor.
  \param srcDesc  The descriptor of the source image.
*/
// 0x83449698
void CompareDescriptor::SetSourceImageDescriptor(const Image::Descriptor &srcDesc)
{
    mSourceDescriptor = srcDesc;
}

/**
  \brief Sets the target descriptor.
  \param targDesc  The descriptor of the target image.
*/
// 0x83449708
void CompareDescriptor::SetTargetImageDescriptor(const Image::Descriptor &targDesc)
{
    mTargetDescriptor = targDesc;
}

/**
  \brief Compares the source and the target descriptor: sets the flag of each PossibleChange whose
         property differs, clears the others.
  \return 0.
*/
// 0x8345DDC0
int CompareDescriptor::Apply()
{
    SetPossibleChangeFlag(COMPARE_ALIGNMENT, mSourceDescriptor.GetAlignment() != mTargetDescriptor.GetAlignment());
    SetPossibleChangeFlag(COMPARE_ENDIANNESS, mSourceDescriptor.GetEndianness() != mTargetDescriptor.GetEndianness());
    SetPossibleChangeFlag(COMPARE_FORMAT, mSourceDescriptor.GetFormat() != mTargetDescriptor.GetFormat());
    SetPossibleChangeFlag(COMPARE_HEIGHT, mSourceDescriptor.GetHeight() != mTargetDescriptor.GetHeight());
    SetPossibleChangeFlag(COMPARE_NUMCUBEFACES, mSourceDescriptor.GetNumCubeFaces() != mTargetDescriptor.GetNumCubeFaces());
    SetPossibleChangeFlag(COMPARE_NUMMIPMAPLEVELS, mSourceDescriptor.GetNumMipmapLevels() != mTargetDescriptor.GetNumMipmapLevels());
    SetPossibleChangeFlag(COMPARE_NUMVOLUMESLICES, mSourceDescriptor.GetNumVolumeSlices() != mTargetDescriptor.GetNumVolumeSlices());
    SetPossibleChangeFlag(COMPARE_PALETTE_FORMAT, mSourceDescriptor.GetPaletteFormat() != mTargetDescriptor.GetPaletteFormat());
    SetPossibleChangeFlag(COMPARE_PALETTE_NUMENTRIES, mSourceDescriptor.GetNumPaletteEntries() != mTargetDescriptor.GetNumPaletteEntries());
    SetPossibleChangeFlag(COMPARE_PITCH, mSourceDescriptor.GetPitch(0) != mTargetDescriptor.GetPitch(0));
    SetPossibleChangeFlag(COMPARE_TYPE, mSourceDescriptor.GetType() != mTargetDescriptor.GetType());
    SetPossibleChangeFlag(COMPARE_WIDTH, mSourceDescriptor.GetWidth() != mTargetDescriptor.GetWidth());
    return 0;
}

/**
  \brief Whether a property differed in the last Apply.
  \param change  The property.
  \return        True when it differed.
*/
// 0x8345E000
bool CompareDescriptor::QueryChange(CompareDescriptor::PossibleChange change)
{
    return GetPossibleChangeFlag(change);
}

/**
  \brief Sets or clears the flag of a property.
  \param change  The property.
  \param value   True to set the flag.
*/
// 0x83449778
void CompareDescriptor::SetPossibleChangeFlag(CompareDescriptor::PossibleChange change, bool value)
{
    int unit = change / PossibleChangeFlagUnitBits;
    int bit = change % PossibleChangeFlagUnitBits;

    if (value)
        mPossibleChangeFlag[unit] |= (1 << bit);
    else
        mPossibleChangeFlag[unit] &= ~(1 << bit);
}

/**
  \brief The flag of a property.
  \param change  The property.
  \return        True when it is set.
*/
// 0x834497C8
bool CompareDescriptor::GetPossibleChangeFlag(CompareDescriptor::PossibleChange change)
{
    return (mPossibleChangeFlag[change / PossibleChangeFlagUnitBits] >> (change % PossibleChangeFlagUnitBits)) & 1;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw
