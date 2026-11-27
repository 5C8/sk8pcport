// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::TrickDisplayManager: the HUD trick display (trick name, spins, flips, stance), and the
/// kbAllowTrickDisplay console variable (one copy per including unit, as in the binary).

#ifndef FE_HUD_TRICKDISPLAYMANAGER_H
#define FE_HUD_TRICKDISPLAYMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "command/commanddata.h"
#include "scaffold/core/confman/consolevar.h"

namespace {

/// Console switch for the whole trick display.
cVarBoolRef kbAllowTrickDisplay("FE", "kbAllowTrickDisplay", "AllowTrickDisplay", true, NULL);

}

namespace Sk8 {
namespace FE {

/// Follows the current trick through the tricks back end (start, spins, flips, landing, bail), builds its display
/// name (with cab, spin degree and flip parts) and drives the Apt trick display and stance indicator.
class TrickDisplayManager
{
    Sk8::eCurrentTrickUpdateStatus mStatus;
    Sk8::eTrickDisplayMode mDisplayMode;
    int mCurrentTrickIndex;
    int mCurrentNumberSpins;
    int mCurrentNumberFlips;
    Sk8::BE::eTrickStance mCurrentStance;
    unsigned int mCurrentTrickScore;
    char mCurrentTrickName[128];
    bool mbWipeout;
    bool mbIsNewTrick;
    bool mbIsFakie;
    bool mbRefreshHUD;
    bool mbRefreshStance;
    int mLastTrickIndex;
    bool mbCanUpdateStance;
    bool mbSpecialNollieTrick;
    int mCanUpdateStanceCounter;
    bool mbRequestFakieCancel;
    unsigned int mRefreshCount;

public:
    TrickDisplayManager();

    ~TrickDisplayManager();

    static void SetShowMedicalBillConfVar(bool newValue);

    static bool GetShowMedicalBillConfVar();

    static void SetShowJackedOverlayConfVar(bool newValue);

    static bool GetShowJackedOverlayConfVar();

    void Update(unsigned int msecDelta);

    const char *GetCurrentTrickName();

    int GetCurrentNumberSpins();

    int GetCurrentNumberFlips();

    unsigned int GetCurrentTrickIndex();

    int GetCurrentTrickScore();

    Sk8::BE::eTrickStance GetCurrentStance();

    bool GetWipeout();

    bool GetIsNewTrick();

    bool GetIsFakie();

    void SetState(Sk8::eCurrentTrickUpdateStatus status);

    void StartSequence();

    void EndSequence();

    void ClearTrickDisplay();

    void SetTrickDisplayMode(Sk8::eTrickDisplayMode mode);

    Sk8::eTrickDisplayMode GetTrickDisplayMode();

    void AirFinished();

    bool CanUpdateStance();

    void Reset();

private:
    bool IsNollieTrick(Sk8::Score::EScorableID scorableID);

    void RefreshTrickDisplay();

    void RefreshStance();

    void ProcessStance();

    void ProcessSpins();

    void ProcessFlips();

    void WipeOut();
};

} // namespace FE
} // namespace Sk8

#endif // FE_HUD_TRICKDISPLAYMANAGER_H
