// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACBeardSelectorInfo: the create-a-character facial hair selector grid (style, colour and on-screen slot).

#ifndef BE_BESTATES_CAC_CACBEARDSELECTORINFO_H
#define BE_BESTATES_CAC_CACBEARDSELECTORINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"

namespace Sk8 {

/// Selection state of the create-a-character facial hair screen: the chosen style, its colour and its slot in the
/// Flash selector grid (columns x rows); eState says whether the style or the colour is being picked.
class CACBeardSelectorInfo
{
public:
    enum eState
    {
        eState_None = 0,
        eState_SelectingStyle = 1,
        eState_SelectingColour = 2,
    };

private:
    static const int kBeardSelectorColumns = 4;
    static const int kBeardSelectorRows = 2;
    static const unsigned int mBeardHALIDs[];
    static const char *mBeardFlashClipNames[];
    static const int mBeardScreenIndex[];
    BE::eCACBeard mStyleSelected;
    int mColourIndex;
    int mScreenIndex;
    CACBeardSelectorInfo::eState mState;

public:
    CACBeardSelectorInfo()
    {
        Default();
    }

    ~CACBeardSelectorInfo()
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

    void SetStyle(BE::eCACBeard style);

    BE::eCACBeard GetStyle() const
    {
        return mStyleSelected;
    }

    unsigned int GetStyleHALDesc(BE::eCACBeard style) const;

    void GetFlashClipAtScreenIndex(eastl::basic_string<char,eastl::allocator> &clipnm, int ind) const;

    void SetStatus(CACBeardSelectorInfo::eState status)
    {
        mState = status;
    }

    CACBeardSelectorInfo::eState GetStatus() const
    {
        return mState;
    }

private:
    void UpdateBeardStyleForScreenIndex();

    void UpdateScreenIndex();

    BE::eCACBeard GetStyleForScreenIndex(int scrIdx) const;
};

} // namespace Sk8

#endif // BE_BESTATES_CAC_CACBEARDSELECTORINFO_H
