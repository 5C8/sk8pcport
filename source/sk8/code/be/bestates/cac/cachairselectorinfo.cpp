// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::CACHairSelectorInfo: create-a-character head hair selector (style table, grid navigation, colour).
#include "cachairselectorinfo.h"

namespace Sk8 {

/// Number of head hair colours the colour picker steps through.
enum { kHairColourCount = 4 };

const unsigned int CACHairSelectorInfo::mHeadHairHALIDs[BE::eCACHeadHair_Count] = { 0x30fd7253u, 0x8ed8f735u, 0xd659f1bfu, 0x43dcaa5fu, 0x51751bd1u, 0x038db173u, 0x23274cdfu, 0xf127f2a6u, 0x30fdc94bu, 0x98a3a12au, 0x30fcfc08u };
const int CACHairSelectorInfo::mHeadHairScreenIndex[BE::eCACHeadHair_Count] = { 10, 8, 7, 3, 6, 1, 5, 4, 9, 2, 0 };
const char *CACHairSelectorInfo::mHeadHairFlashClipNames[BE::eCACHeadHair_Count] = { "hair_Bald", "hair_ShortSpikey", "hair_ShortCurly", "hair_FauxHawk", "hair_ShaggyMessy", "hair_CleanShort", "hair_LongCurly", "hair_ShortStraight", "hair_BuzzCut", "hair_CornRows", "hair_Afro" };

/// True when a style is selected.
// 0x838AFED0
bool CACHairSelectorInfo::IsValid() const
{
    return mStyleSelected != BE::eCACHeadHair_Count;
}

/// Clears the selection: no style, no grid slot, no colour, not selecting.
// 0x838AFEF8
void CACHairSelectorInfo::Default()
{
    mStyleSelected = BE::eCACHeadHair_Count;
    mScreenIndex = -1;
    mColourIndex = -1;
    mState = eState_None;
}

/// Moves one slot right in the grid; fails (slot unchanged) at a row's end or past the last style.
// 0x838AFF30
bool CACHairSelectorInfo::IncColumn()
{
    ++mScreenIndex;
    if (mScreenIndex % kHairSelectorColumns == 0 || mScreenIndex >= BE::eCACHeadHair_Count)
    {
        --mScreenIndex;
        return false;
    }

    UpdateHairStyleForScreenIndex();
    return true;
}

/// Moves one slot left in the grid; fails at a row's start.
// 0x838AFFB8
bool CACHairSelectorInfo::DecColumn()
{
    if (mScreenIndex % kHairSelectorColumns != 0)
    {
        --mScreenIndex;
        UpdateHairStyleForScreenIndex();
        return true;
    }

    return false;
}

/// Moves one row down in the grid; fails (slot unchanged) past the grid or the last style.
// 0x838B0020
bool CACHairSelectorInfo::IncRow()
{
    mScreenIndex += kHairSelectorColumns;
    if (mScreenIndex >= kHairSelectorColumns * kHairSelectorRows || mScreenIndex >= BE::eCACHeadHair_Count)
    {
        mScreenIndex -= kHairSelectorColumns;
        return false;
    }

    UpdateHairStyleForScreenIndex();
    return true;
}

/// Moves one row up in the grid; fails (slot unchanged) above the first row.
// 0x838B00A0
bool CACHairSelectorInfo::DecRow()
{
    mScreenIndex -= kHairSelectorColumns;
    if (mScreenIndex < 0)
    {
        mScreenIndex += kHairSelectorColumns;
        return false;
    }

    UpdateHairStyleForScreenIndex();
    return true;
}

/// Selects the style shown in the current grid slot.
// 0x838B0110
void CACHairSelectorInfo::UpdateHairStyleForScreenIndex()
{
    mStyleSelected = GetStyleForScreenIndex(mScreenIndex);
    XCORE_ASSERT_MSG(mStyleSelected != BE::eCACHeadHair_Count, "Head hair screen index %d does not correspond to any head-hair enum.", mScreenIndex);
}

/// The style shown in grid slot scrIdx, or eCACHeadHair_Count when no style is there.
// 0x838B0190
BE::eCACHeadHair CACHairSelectorInfo::GetStyleForScreenIndex(int scrIdx) const
{
    for (int i = 0; i < BE::eCACHeadHair_Count; ++i)
    {
        if (mHeadHairScreenIndex[i] == scrIdx)
        {
            return static_cast<BE::eCACHeadHair>(i);
        }
    }
    return BE::eCACHeadHair_Count;
}

/// Selects a style and moves to its grid slot.
// 0x838B01F0
void CACHairSelectorInfo::SetStyle(BE::eCACHeadHair style)
{
    mStyleSelected = style;
    UpdateScreenIndex();
}

/// Moves to the grid slot of the selected style (-1 when none is selected).
// 0x838B0228
void CACHairSelectorInfo::UpdateScreenIndex()
{
    if (mStyleSelected < BE::eCACHeadHair_Count)
    {
        mScreenIndex = mHeadHairScreenIndex[mStyleSelected];
    }
    else
    {
        mScreenIndex = -1;
    }
}

/// HAL hash of a style's part, 0 for an invalid style.
// 0x838B0270
unsigned int CACHairSelectorInfo::GetStyleHALDesc(BE::eCACHeadHair style) const
{
    if (style < BE::eCACHeadHair_Count)
    {
        return mHeadHairHALIDs[style];
    }
    return 0;
}

/// Sets clipnm to the Flash clip of the style in grid slot ind (empty when there is none).
// 0x838B02A8
void CACHairSelectorInfo::GetFlashClipAtScreenIndex(eastl::basic_string<char,eastl::allocator> &clipnm, int ind) const
{
    clipnm.clear();
    BE::eCACHeadHair style = GetStyleForScreenIndex(ind);
    if (style != BE::eCACHeadHair_Count)
    {
        clipnm = mHeadHairFlashClipNames[style];
    }
}

/// Steps to the next colour; fails (colour unchanged) after the last one.
// 0x838B0310
bool CACHairSelectorInfo::IncColour()
{
    ++mColourIndex;
    if (mColourIndex >= kHairColourCount)
    {
        --mColourIndex;
        return false;
    }
    return true;
}

/// Steps to the previous colour; fails (colour unchanged) before the first one.
// 0x838B0360
bool CACHairSelectorInfo::DecColour()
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
