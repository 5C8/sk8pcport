// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACHairSelectorInfo: the create-a-character head hair selector grid (style, colour and on-screen slot).

#ifndef BE_BESTATES_CAC_CACHAIRSELECTORINFO_H
#define BE_BESTATES_CAC_CACHAIRSELECTORINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"

namespace Sk8 {

/// Selection state of the create-a-character head hair screen: the chosen style, its colour and its slot in the
/// Flash selector grid (columns x rows); eState says whether the style or the colour is being picked.
class CACHairSelectorInfo
{
public:
    enum eState
    {
        eState_None = 0,
        eState_SelectingStyle = 1,
        eState_SelectingColour = 2,
    };

private:
    static const int kHairSelectorColumns = 6;
    static const int kHairSelectorRows = 2;
    static const unsigned int mHeadHairHALIDs[];
    static const char *mHeadHairFlashClipNames[];
    static const int mHeadHairScreenIndex[];
    BE::eCACHeadHair mStyleSelected;
    int mColourIndex;
    int mScreenIndex;
    CACHairSelectorInfo::eState mState;

public:
    CACHairSelectorInfo()
    {
        Default();
    }

    ~CACHairSelectorInfo()
    {
    }

    void Default();

    bool IsValid() const;

    bool IncColumn();

    bool DecColumn();

    bool IncRow();

    bool DecRow();

    int GetScreenIndex() const
    {
        return mScreenIndex;
    }

    bool IncColour();

    bool DecColour();

    void SetColour(int colour)
    {
        mColourIndex = colour;
    }

    int GetColour() const
    {
        return mColourIndex;
    }

    void SetStyle(BE::eCACHeadHair style);

    BE::eCACHeadHair GetStyle() const
    {
        return mStyleSelected;
    }

    unsigned int GetStyleHALDesc(BE::eCACHeadHair style) const;

    void GetFlashClipAtScreenIndex(eastl::basic_string<char,eastl::allocator> &clipnm, int ind) const;

    void SetStatus(CACHairSelectorInfo::eState status)
    {
        mState = status;
    }

    CACHairSelectorInfo::eState GetStatus() const
    {
        return mState;
    }

private:
    void UpdateHairStyleForScreenIndex();

    void UpdateScreenIndex();

    BE::eCACHeadHair GetStyleForScreenIndex(int scrIdx) const;
};

} // namespace Sk8

#endif // BE_BESTATES_CAC_CACHAIRSELECTORINFO_H
