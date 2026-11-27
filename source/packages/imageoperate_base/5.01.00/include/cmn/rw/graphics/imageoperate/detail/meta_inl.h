// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Inline members of rw::graphics::imageoperate::Meta::Element: the element flag accessors.

#ifndef RW_GRAPHICS_IMAGEOPERATE_DETAIL_META_INL_H
#define RW_GRAPHICS_IMAGEOPERATE_DETAIL_META_INL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/graphics/imageoperate/meta.h"

namespace rw {
namespace graphics {
namespace imageoperate {

/**
  \brief Clears a flag of the element.
  \param flag  The flag to clear.
*/
// 0x83445148
inline void Meta::Element::TurnFlagOff(Meta::Element::Flags flag)
{
    mFlags &= ~flag;
}

/**
  \brief Sets a flag of the element.
  \param flag  The flag to set.
*/
// 0x83445158
inline void Meta::Element::TurnFlagOn(Meta::Element::Flags flag)
{
    mFlags |= flag;
}

/**
  \brief Whether a flag of the element is set.
  \param flag  The flag to test (all of its bits must be set).
  \return      True if every bit of flag is set.
*/
// 0x83445168
inline bool Meta::Element::IsFlagOn(Meta::Element::Flags flag) const
{
    return (mFlags & flag) == flag;
}

} // namespace imageoperate
} // namespace graphics
} // namespace rw

#endif // RW_GRAPHICS_IMAGEOPERATE_DETAIL_META_INL_H
