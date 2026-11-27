// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_UnlockCoverage: back-end state of the magazine coverage unlock overlay.

#ifndef BE_BESTATES_COMMON_BESTATE_UNLOCKCOVERAGE_H
#define BE_BESTATES_COMMON_BESTATE_UNLOCKCOVERAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state for the coverage unlock overlay (eSk8FEScreenState_UnlockCoverageOverlay): on entry it
/// takes the path (hero or anti-hero) of the last completed challenge and the profile's coverage index on
/// that path (hero coverage indices follow the 7 anti-hero ones); SetDebugMagazine (mDebug) picks one directly.
class BackEndState_UnlockCoverage : public BackEndState
{
    int mMomentIndex;
    int mCoverageIndex;
    BE::eMapProgCategory mPath;
    bool mDebug;

public:
    BackEndState_UnlockCoverage();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnIntroDone();

    virtual void OnOutroDone();

    virtual void OnLoaded();

    void SetDebugMagazine(int mag);

    BE::eMapProgCategory GetPath() const
    {
        return mPath;
    }

    int GetMomentIndex() const
    {
        return mMomentIndex;
    }

    int GetCoverageIndex() const;

    virtual bool ReceiveInput(int screenid, int keycode, int controller);
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_UNLOCKCOVERAGE_H
