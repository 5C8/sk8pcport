// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::CACBeardSelectorInfo: create-a-character facial hair selector (style table, grid navigation, colour).
#include "cacbeardselectorinfo.h"

namespace Sk8 {

/// Number of facial hair colours the colour picker steps through.
enum { kBeardColourCount = 4 };

const unsigned int CACBeardSelectorInfo::mBeardHALIDs[BE::eCACBeard_Count] = { 0x70d81779u, 0x823ddf3bu, 0xa679c38du, 0x6783f449u, 0x9974f3fdu, 0x6baf8839u, 0x88494f6fu, 0x9f89f258u };
const int CACBeardSelectorInfo::mBeardScreenIndex[BE::eCACBeard_Count] = { 0, 1, 2, 3, 5, 6, 4, 7 };
const char *CACBeardSelectorInfo::mBeardFlashClipNames[BE::eCACBeard_Count] = { "facial_Stubble", "facial_SoulPatch", "facial_Magnum", "facial_Handlebar", "facial_Goatee", "facial_Full", "facial_BillyGoat", "facial_None" };

/// True when a style is selected.
// 0x838B03B0
bool CACBeardSelectorInfo::IsValid() const
{
    return mStyleSelected != BE::eCACBeard_Count;
}

/// Clears the selection: no style, no grid slot, no colour, not selecting.
// 0x838B03D8
void CACBeardSelectorInfo::Default()
{
    mStyleSelected = BE::eCACBeard_Count;
    mScreenIndex = -1;
    mColourIndex = -1;
    mState = eState_None;
}

/// Moves one slot right in the grid; fails (slot unchanged) at a row's end or past the last style.
// 0x838B0410
bool CACBeardSelectorInfo::IncColumn()
{
    ++mScreenIndex;
    if (mScreenIndex % kBeardSelectorColumns == 0 || mScreenIndex >= BE::eCACBeard_Count)
    {
        --mScreenIndex;
        return false;
    }

    UpdateBeardStyleForScreenIndex();
    return true;
}

/// Moves one slot left in the grid; fails at a row's start.
// 0x838B0498
bool CACBeardSelectorInfo::DecColumn()
{
    if (mScreenIndex % kBeardSelectorColumns != 0)
    {
        --mScreenIndex;
        UpdateBeardStyleForScreenIndex();
        return true;
    }

    return false;
}

/// Moves one row down in the grid; fails (slot unchanged) past the grid or the last style.
// 0x838B0500
bool CACBeardSelectorInfo::IncRow()
{
    mScreenIndex += kBeardSelectorColumns;
    if (mScreenIndex >= kBeardSelectorColumns * kBeardSelectorRows || mScreenIndex >= BE::eCACBeard_Count)
    {
        mScreenIndex -= kBeardSelectorColumns;
        return false;
    }

    UpdateBeardStyleForScreenIndex();
    return true;
}

/// Moves one row up in the grid; fails (slot unchanged) above the first row.
// 0x838B0580
bool CACBeardSelectorInfo::DecRow()
{
    mScreenIndex -= kBeardSelectorColumns;
    if (mScreenIndex < 0)
    {
        mScreenIndex += kBeardSelectorColumns;
        return false;
    }

    UpdateBeardStyleForScreenIndex();
    return true;
}

/// Selects the style shown in the current grid slot.
// 0x838B05F0
void CACBeardSelectorInfo::UpdateBeardStyleForScreenIndex()
{
    mStyleSelected = GetStyleForScreenIndex(mScreenIndex);
    XCORE_ASSERT_MSG(mStyleSelected != BE::eCACBeard_Count, "Beard style screen index %d does not correspond to any beard-style enum.", mScreenIndex);
}

/// The style shown in grid slot scrIdx, or eCACBeard_Count when no style is there.
// 0x838B0670
BE::eCACBeard CACBeardSelectorInfo::GetStyleForScreenIndex(int scrIdx) const
{
    for (int i = 0; i < BE::eCACBeard_Count; ++i)
    {
        if (mBeardScreenIndex[i] == scrIdx)
        {
            return static_cast<BE::eCACBeard>(i);
        }
    }
    return BE::eCACBeard_Count;
}

/// Selects a style and moves to its grid slot.
// 0x838B06D0
void CACBeardSelectorInfo::SetStyle(BE::eCACBeard style)
{
    mStyleSelected = style;
    UpdateScreenIndex();
}

/// Moves to the grid slot of the selected style (-1 when none is selected).
// 0x838B0708
void CACBeardSelectorInfo::UpdateScreenIndex()
{
    if (mStyleSelected < BE::eCACBeard_Count)
    {
        mScreenIndex = mBeardScreenIndex[mStyleSelected];
    }
    else
    {
        mScreenIndex = -1;
    }
}

/// HAL hash of a style's part, 0 for an invalid style.
// 0x838B0750
unsigned int CACBeardSelectorInfo::GetStyleHALDesc(BE::eCACBeard style) const
{
    if (style < BE::eCACBeard_Count)
    {
        return mBeardHALIDs[style];
    }
    return 0;
}

/// Sets clipnm to the Flash clip of the style in grid slot ind (empty when there is none).
// 0x838B0788
void CACBeardSelectorInfo::GetFlashClipAtScreenIndex(eastl::basic_string<char,eastl::allocator> &clipnm, int ind) const
{
    clipnm.clear();
    BE::eCACBeard style = GetStyleForScreenIndex(ind);
    if (style != BE::eCACBeard_Count)
    {
        clipnm = mBeardFlashClipNames[style];
    }
}

/// Steps to the next colour; fails (colour unchanged) after the last one.
// 0x838B07F0
bool CACBeardSelectorInfo::IncColour()
{
    ++mColourIndex;
    if (mColourIndex >= kBeardColourCount)
    {
        --mColourIndex;
        return false;
    }
    return true;
}

/// Steps to the previous colour; fails (colour unchanged) before the first one.
// 0x838B0840
bool CACBeardSelectorInfo::DecColour()
{
    --mColourIndex;
    if (mColourIndex < 0)
    {
        ++mColourIndex;
        return false;
    }
    return true;
}

} // namespace Sk8
