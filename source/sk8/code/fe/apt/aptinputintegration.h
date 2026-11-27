// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::AptInputIntegration: feeds the controllers' input to the Apt front end.

#ifndef FE_APT_APTINPUTINTEGRATION_H
#define FE_APT_APTINPUTINTEGRATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"

namespace Sk8 {
namespace FE {

/// Depth of AptInputIntegration's stack of input states (a PDB constant; the asserts name it).
const int kInputStackDepth = 4;

/// Input of the Apt (Flash) front end, 956 bytes: Update turns the button states of the active controllers (4) into Apt
/// input events through mPlatformButtonMap (56 game input states, each with an Apt button, state and exclusivity group)
/// and records the moved right stick (mLastRStickX/Y); buttons of one exclusivity group (eExclusivityGroups_Buttons or
/// _Directions) block each other for the delay of mExclusivityGroupsDelay while mEnforceMutualExclusiveParam is set;
/// the active flags of the controllers form a stack of up to 4 input states (PushInputState, PopInputState,
/// SetActiveStatus; Reset activates the controllers of depth 0).
class AptInputIntegration
{
public:
    static tAptInputMap mPlatformButtonMap[56];
private:
    static const tExclusivityInfo mExclusivityGroupsDelay[2];
    float mLastRStickX[4];
    float mLastRStickY[4];
    bool mActiveController[4][4];
    int mCurDepth;
    int mPopInputDelay;
    int mUpdatesSinceIssue[56][4];
    static bool mEnforceMutualExclusiveParam;

public:
    AptInputIntegration();

    virtual ~AptInputIntegration();

    void Update();

    void Reset();

    void SetActiveStatus(int controller, bool status);

    int PushInputState();

    void PopInputState(int handle);

    static bool IsEnforcingMutualExclusive();

    static void EnforceMutualExclusive(bool);
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTINPUTINTEGRATION_H
