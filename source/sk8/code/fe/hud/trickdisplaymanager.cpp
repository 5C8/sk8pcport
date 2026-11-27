// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::TrickDisplayManager: builds the HUD's trick name (trick, spin, cab and flip parts) from the tricks back
/// end while the skater is in the air, and drives the Apt trick display and stance indicator.

#include "trickdisplaymanager.h"

#include "be/be_tricks.h"
#include "fe/apt/aptintegration.h"
#include "Localizer/localizer.hpp"
#include "score/score2/types/publictypes.h"
#include "score/trickscoringsettings.h"

#include <stdlib.h>

namespace {

cVarBoolRef kbShowMedicalBill("FE", "kbShowMedicalBill", "Show Medical Bill", true, NULL);
cVarBoolRef kbShowJackedOverlay("FE", "kbShowJackedOverlay", "Show Jacked Overlay", true, NULL);
cVarIntRef kTrickDisplayNollieTime("FE", "kTrickDisplayNollieTime", "Trick Display Nollie Delay", 140, 0, 300, NULL);

}

namespace Sk8 {
namespace FE {

/// The Apt integration singleton (ActionScript calls of the trick display).
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;

/// mLastTrickIndex when no trick has been shown since the last eTrickUpdate_None.
enum { kNoLastTrickIndex = 999 };

// 0x83806BE8
/**
  \brief Creates the manager: default display mode, no trick, regular stance.
*/
TrickDisplayManager::TrickDisplayManager()
: mDisplayMode(eTrickDisplayMode_Default),
  mCurrentTrickIndex(0),
  mCurrentNumberSpins(0),
  mCurrentNumberFlips(0),
  mCurrentStance(Sk8::BE::eTrickStance_Regular)
{
    mCurrentTrickName[0] = 0;
    mbWipeout = false;
    mbIsNewTrick = false;
    mbIsFakie = false;
    mStatus = eTrickUpdate_None;
    mbRefreshHUD = false;
    mCurrentTrickScore = 0;
    mLastTrickIndex = kNoLastTrickIndex;
    mbCanUpdateStance = true;
    mCanUpdateStanceCounter = 0;
    mbSpecialNollieTrick = false;
    mbRequestFakieCancel = false;
    mRefreshCount = 0;
}

// 0x83806CD0
TrickDisplayManager::~TrickDisplayManager()
{
}

// 0x83806CD8
/**
  \brief Sets the kbShowMedicalBill console variable.
*/
void TrickDisplayManager::SetShowMedicalBillConfVar(bool newValue)
{
    kbShowMedicalBill.Set(newValue);
}

// 0x83806D08
bool TrickDisplayManager::GetShowMedicalBillConfVar()
{
    return kbShowMedicalBill;
}

// 0x83806D30
/**
  \brief Sets the kbShowJackedOverlay console variable.
*/
void TrickDisplayManager::SetShowJackedOverlayConfVar(bool newValue)
{
    kbShowJackedOverlay.Set(newValue);
}

// 0x83806D60
bool TrickDisplayManager::GetShowJackedOverlayConfVar()
{
    return kbShowJackedOverlay;
}

// 0x83806D88
const char *TrickDisplayManager::GetCurrentTrickName()
{
    return mCurrentTrickName;
}

// 0x83806D98
int TrickDisplayManager::GetCurrentNumberSpins()
{
    return mCurrentNumberSpins;
}

// 0x83806DA8
int TrickDisplayManager::GetCurrentNumberFlips()
{
    return mCurrentNumberFlips;
}

// 0x83806DB8
unsigned int TrickDisplayManager::GetCurrentTrickIndex()
{
    return mCurrentTrickIndex;
}

// 0x83806DC8
Sk8::BE::eTrickStance TrickDisplayManager::GetCurrentStance()
{
    return mCurrentStance;
}

// 0x83806DD8
int TrickDisplayManager::GetCurrentTrickScore()
{
    return mCurrentTrickScore;
}

// 0x83806DE8
bool TrickDisplayManager::GetWipeout()
{
    return mbWipeout;
}

// 0x83806DF8
bool TrickDisplayManager::GetIsNewTrick()
{
    return mbIsNewTrick;
}

// 0x83806E08
bool TrickDisplayManager::GetIsFakie()
{
    return mbIsFakie;
}

// 0x83806E18
void TrickDisplayManager::SetState(Sk8::eCurrentTrickUpdateStatus status)
{
    mStatus = status;
}

// 0x83806E30
void TrickDisplayManager::StartSequence()
{
}

// 0x83806E38
/**
  \brief End of a trick sequence: clears the spin and flip counts and turns trick scoring back on in Apt.
*/
void TrickDisplayManager::EndSequence()
{
    if (kbAllowTrickDisplay)
    {
        mCurrentNumberSpins = 0;
        mCurrentNumberFlips = 0;
        SetState(eTrickUpdate_None);

        AptIntegration &aptInt = TheAptIntegration::Get();
        aptInt.CallFunction(eASCall_ActivateTrickScoring, true, NULL, NULL, 0);
    }
}

// 0x83806EC0
/**
  \brief The skater bailed: shows the wipeout in the trick display and clears the back end's trick data.
*/
void TrickDisplayManager::WipeOut()
{
    if (kbAllowTrickDisplay)
    {
        mbWipeout = true;
        Sk8::BE::TricksBackEnd *pTrickBE = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));
        AptIntegration &aptInt = TheAptIntegration::Get();
        aptInt.CallFunction(eASCall_RefreshTrickDisplay, true, NULL, NULL, 0);
        pTrickBE->ClearData();
    }
}

// 0x83806F40
/**
  \brief Clears the trick state (here and in the tricks back end) and closes the trick display.
*/
void TrickDisplayManager::ClearTrickDisplay()
{
    if (kbAllowTrickDisplay)
    {
        mCurrentNumberSpins = 0;
        mCurrentNumberFlips = 0;
        mStatus = eTrickUpdate_None;
        mCurrentStance = Sk8::BE::eTrickStance_Regular;
        mbIsFakie = false;
        mbWipeout = false;
        Sk8::BE::TricksBackEnd *pTrickBE = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));
        pTrickBE->SetWipedOut(false);
        pTrickBE->SetIsWipeoutOver(false);
        pTrickBE->SetManualLength(0.0f);
        pTrickBE->ClearData();
        AptIntegration &aptInt = TheAptIntegration::Get();
        aptInt.CallFunction(eASCall_CloseTrickDisplay, true, NULL, NULL, 0);
    }
}

// 0x83807028
/**
  \brief Takes the back end's half-turn count; a change refreshes the display.
*/
void TrickDisplayManager::ProcessSpins()
{
    Sk8::BE::TricksBackEnd *pTrickBE = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));
    int spincount = pTrickBE->GetSkater180Count();

    if (spincount != mCurrentNumberSpins)
    {
        mbRefreshHUD = true;
    }

    mCurrentNumberSpins = spincount;
}

// 0x83807090
/**
  \brief Takes the back end's flip count; a change refreshes the display.
*/
void TrickDisplayManager::ProcessFlips()
{
    Sk8::BE::TricksBackEnd *pTrickBE = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));
    int flipCount = pTrickBE->GetSkaterFlipCount();

    if (flipCount != mCurrentNumberFlips)
    {
        mbRefreshHUD = true;
    }

    mCurrentNumberFlips = flipCount;
}

// 0x838070F8
/**
  \brief Takes the back end's stance and fakie flag; a change refreshes the stance indicator.
*/
void TrickDisplayManager::ProcessStance()
{
    Sk8::BE::TricksBackEnd *pTrickBE = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));

    Sk8::BE::eTrickStance stance = pTrickBE->GetCurrentStance();

    if (stance != mCurrentStance)
    {
        mCurrentStance = stance;
        mbRefreshStance = true;
    }


    bool fakie = pTrickBE->GetIsFakie();
    if (fakie != mbIsFakie)
    {
        mbIsFakie = fakie;
        mbRefreshStance = true;
    }
}

// 0x83807198
bool TrickDisplayManager::CanUpdateStance()
{
    return mbCanUpdateStance;
}

// 0x838071A8
void TrickDisplayManager::AirFinished()
{
}

// 0x838071B0
/**
  \brief Resets the trick state (here and in the tricks back end), resets the Apt trick display and takes the
         back end's current stance.
*/
void TrickDisplayManager::Reset()
{
    if (kbAllowTrickDisplay)
    {
        Sk8::BE::TricksBackEnd *pTrickBE = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));

        mCurrentNumberSpins = 0;
        mCurrentNumberFlips = 0;
        mStatus = eTrickUpdate_None;
        mbWipeout = false;
        pTrickBE->SetWipedOut(false);
        pTrickBE->SetIsWipeoutOver(false);
        pTrickBE->SetManualLength(0.0f);
        pTrickBE->ClearData();
        AptIntegration &aptInt = TheAptIntegration::Get();
        aptInt.CallFunction(eASCall_ResetTrickDisplay, true, NULL, NULL, 0);

        mCanUpdateStanceCounter = 0;
        mbSpecialNollieTrick = false;
        mCurrentStance = pTrickBE->GetCurrentStance();
        mbIsFakie = pTrickBE->GetIsFakie();
        pTrickBE->SetWipedOut(false);
    }
}

// 0x838072C8
/**
  \brief Per-frame update: a bail shows the wipeout once; otherwise starts, follows and ends the current trick
         (spins, flips), holds the stance indicator for kTrickDisplayNollieTime frames after a nollie trick and
         refreshes the display and stance when they changed.
  \param msecDelta  Unused.
*/
void TrickDisplayManager::Update(unsigned int msecDelta)
{
    Sk8::BE::TricksBackEnd *pTrickBE = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));

    if (mStatus != eTrickUpdate_RestartFromBail && pTrickBE->GetWipedOut())
    {
        mStatus = eTrickUpdate_RestartFromBail;
        WipeOut();
        return;
    }

    switch (mStatus)
    {
    case eTrickUpdate_RestartFromBail:
        // Nothing until the next trick starts.
        return;
        break;

    case eTrickUpdate_None:
        mLastTrickIndex = kNoLastTrickIndex;
        break;

    case eTrickUpdate_Start:
        if (!mbCanUpdateStance)
        {
            mbRefreshStance = true;
        }
        mbCanUpdateStance = true;
        mCanUpdateStanceCounter = 0;
        mbSpecialNollieTrick = false;

        // First trick of a sequence: the back end's counts start over.
        if (mLastTrickIndex == kNoLastTrickIndex)
        {
            pTrickBE->SetBoardRollCount(0);
            pTrickBE->SetSkater180Count(0);
            pTrickBE->SetSkaterFlipCount(0);
            pTrickBE->SetManualLength(0.0f);
        }

        mCurrentTrickIndex = pTrickBE->GetCurrentTrick();

        if (mCurrentTrickIndex != mLastTrickIndex && !pTrickBE->IsConvertedTrick())
        {
            mbIsNewTrick = true;
        }
        else
        {
            mbIsNewTrick = false;
        }

        mLastTrickIndex = mCurrentTrickIndex;
        mbRefreshHUD = true;
        mStatus = eTrickUpdate_Active;
        break;

    case eTrickUpdate_Active:
        ProcessSpins();
        ProcessFlips();
        break;

    case eTrickUpdate_Landed:
        mStatus = eTrickUpdate_None;
        break;
    }

    ProcessStance();

    // After a nollie trick (RefreshStance) the stance indicator is held for a while.
    if (!mbCanUpdateStance)
    {
        mCanUpdateStanceCounter++;
        if (mCanUpdateStanceCounter >= kTrickDisplayNollieTime)
        {
            mCanUpdateStanceCounter = 0;
            mbCanUpdateStance = true;
            mbRefreshStance = true;
        }
    }

    if (mbRefreshHUD)
    {
        RefreshTrickDisplay();
    }

    if (mbRefreshStance)
    {
        RefreshStance();
    }
}

// 0x83807568
/**
  \brief Updates the Apt stance indicator, at most every third call unless a nollie trick was just shown (which
         then holds the indicator, see Update).
*/
void TrickDisplayManager::RefreshStance()
{
    if (kbAllowTrickDisplay)
    {
        mRefreshCount++;

        if (mRefreshCount > 2 || mbSpecialNollieTrick)
        {
            mbRefreshStance = false;
            mRefreshCount = 0;
            if (mbCanUpdateStance)
            {
                AptIntegration &aptInt = TheAptIntegration::Get();
                aptInt.CallFunction(eASCall_UpdateStance, true, NULL, NULL, 0);
            }

            if (mbSpecialNollieTrick)
            {
                mbSpecialNollieTrick = false;
                mbCanUpdateStance = false;
            }
        }
    }
}

// 0x83807650
/**
  \brief Whether a scorable is a nollie air or flip trick (its ID string starts with N).
  \param scorableID  The scorable.
*/
bool TrickDisplayManager::IsNollieTrick(Sk8::Score::EScorableID scorableID)
{
    if (Sk8::Score::IsValidScorableID(scorableID))
    {
        Sk8::Score::ETrickType trickType = Sk8::Score::GetTrickType(scorableID);

        if (trickType == Sk8::Score::eTrickTypeAir || trickType == Sk8::Score::eTrickTypeFlip)
        {
            const char *scorableName = Sk8::Score::GetScorableIDString(scorableID);

            if (scorableName[0] == 'N' || scorableName[0] == 'n')
            {
                return true;
            }
        }
    }


    return false;
}

// 0x838076E8
/**
  \brief Builds mCurrentTrickName ("#" + localized trick name, then the spin degrees, cab and flip parts) and
         refreshes the Apt trick display. A nollie trick done from switch (or fakie) is shown as its fakie (or
         nollie) variant and flips the shown stance.
*/
void TrickDisplayManager::RefreshTrickDisplay()
{
    if (kbAllowTrickDisplay)
    {
        bool bCabOverride = false;
        const char *pTrickHAL = "N/A";
        bool currentTrickCanBeAssociatedWithSpin = false;
        char scratchBuff[128];
        scratchBuff[0] = '\0';

        if (mCurrentTrickIndex > -1)
        {
            Sk8::Score::TrickScoringSettings trickScoringSettings(mCurrentTrickIndex);

            pTrickHAL = trickScoringSettings.GetTrickNameHal();
            Sk8::Score::ETrickType currentTrickType = trickScoringSettings.GetTrickType();

            // A spin can only be part of an air, a flip or a grab (other than the coffin).
            const bool isAerialGrab = currentTrickType == Sk8::Score::eTrickTypeGrab && trickScoringSettings.GetScorableID() != Sk8::Score::eScorableID_coffin;
            const bool isAerialTrick = isAerialGrab || currentTrickType == Sk8::Score::eTrickTypeAir || currentTrickType == Sk8::Score::eTrickTypeFlip;

            currentTrickCanBeAssociatedWithSpin = isAerialTrick;

            unsigned int hash = EA::Localizer::LocalizerManager::StringHash(pTrickHAL);
            EA::Localizer::LocalizerManager::GetPackedString(scratchBuff, sizeof(scratchBuff), hash, true);
        }
        else
        {
            // No trick: a plain air, with its spin direction.
            unsigned int hash = 0;
            if (mCurrentNumberSpins != 0)
            {
                currentTrickCanBeAssociatedWithSpin = true;

                const char *pSpinHAL = "ID_TRICK_AIR_FS_SPIN";

                // Frontside or backside depends on the spin direction and the stance.
                if (mCurrentStance == Sk8::BE::eTrickStance_Regular)
                {
                    if (mCurrentNumberSpins < 0)
                    {
                        pSpinHAL = "ID_TRICK_AIR_FS_SPIN";
                    }
                    else
                    {
                        pSpinHAL = "ID_TRICK_AIR_BS_SPIN";
                    }
                }
                else
                {
                    if (mCurrentNumberSpins < 0)
                    {
                        pSpinHAL = "ID_TRICK_AIR_BS_SPIN";
                    }
                    else
                    {
                        pSpinHAL = "ID_TRICK_AIR_FS_SPIN";
                    }
                }

                hash = EA::Localizer::LocalizerManager::StringHash(pSpinHAL);
            }
            else
            {
                hash = EA::Localizer::LocalizerManager::StringHash("ID_TRICK_AIR");
            }

            EA::Localizer::LocalizerManager::GetPackedString(scratchBuff, sizeof(scratchBuff), hash, true);
        }

        Sk8::Score::TrickScoringSettings trickScoringSettings(mCurrentTrickIndex);

        if (trickScoringSettings.IsValid())
        {
            Sk8::Score::EScorableID trickScorable = trickScoringSettings.GetScorableID();
            Sk8::Score::EScorableID ollieVariant = trickScoringSettings.GetFakieVariantID();

            // A nollie trick done from switch is shown as its fakie variant and the reverse (fakie from regular).
            if (IsNollieTrick(trickScorable))
            {
                const char *scorableName = Sk8::Score::GetScorableIDString(ollieVariant);
                const char *pOllieTrickHAL = NULL;

                if (ollieVariant != Sk8::Score::eScorableID_INVALID)
                {
                    Sk8::Score::TrickScoringSettings ollieSettings(scorableName);

                    if (mCurrentStance == Sk8::BE::eTrickStance_Switch && !mbIsFakie)
                    {
                        mbSpecialNollieTrick = true;
                        mbRefreshStance = true;
                        mbIsFakie = true;
                        mCurrentStance = Sk8::BE::eTrickStance_Regular;
                        pOllieTrickHAL = ollieSettings.GetTrickNameHal();
                        unsigned int hash = EA::Localizer::LocalizerManager::StringHash(pOllieTrickHAL);
                        EA::Localizer::LocalizerManager::GetPackedString(scratchBuff, sizeof(scratchBuff), hash, true);
                    }
                    else if (mbIsFakie == true && mCurrentStance == Sk8::BE::eTrickStance_Regular)
                    {
                        mbSpecialNollieTrick = true;
                        mbRefreshStance = true;
                        mbIsFakie = false;
                        mCurrentStance = Sk8::BE::eTrickStance_Switch;
                        pOllieTrickHAL = ollieSettings.GetTrickNameHal();
                        unsigned int hash = EA::Localizer::LocalizerManager::StringHash(pOllieTrickHAL);
                        EA::Localizer::LocalizerManager::GetPackedString(scratchBuff, sizeof(scratchBuff), hash, true);
                    }
                }
            }

            // A fakie spin of a (non-nollie) aerial trick is a cab (half-cab for a 180).
            if (currentTrickCanBeAssociatedWithSpin)
            {
                if (mbIsFakie)
                {
                    Sk8::Score::EScorableID trickScorable;
                    if (mbSpecialNollieTrick)
                    {
                        trickScorable = ollieVariant;
                    }
                    else
                    {
                        trickScorable = trickScoringSettings.GetScorableID();
                    }

                    if (!IsNollieTrick(trickScorable))
                    {
                        if (abs(mCurrentNumberSpins) == 1)
                        {
                            bCabOverride = true;

                            if (mCurrentNumberSpins > 0)
                            {
                                rw::core::stdc::StringCat(scratchBuff, " FS HALF-CAB");
                            }
                            else
                            {
                                rw::core::stdc::StringCat(scratchBuff, " BS HALF-CAB");
                            }
                        }
                        else if (abs(mCurrentNumberSpins) >= 2)
                        {
                            bCabOverride = true;

                            if (mCurrentNumberSpins > 0)
                            {
                                rw::core::stdc::StringCat(scratchBuff, " FS CAB");
                            }
                            else
                            {
                                rw::core::stdc::StringCat(scratchBuff, " BS CAB");
                            }
                        }
                    }
                }
            }
        }

        if (mCurrentNumberSpins != 0 && currentTrickCanBeAssociatedWithSpin)
        {
            // Degrees of the spin (180 per half turn); a half-cab already says 180.
            bool bAddSpin = true;
            if (bCabOverride)
            {
                mbIsFakie = false;
                if (abs(mCurrentNumberSpins) < 2)
                {
                    bAddSpin = false;
                }
            }

            if (bAddSpin)
            {
                rw::core::stdc::Snprintf(mCurrentTrickName, sizeof(mCurrentTrickName), "#%s %d", scratchBuff, abs(mCurrentNumberSpins) * 180);
            }
            else
            {
                rw::core::stdc::Snprintf(mCurrentTrickName, sizeof(mCurrentTrickName), "#%s", scratchBuff);
            }
        }
        else
        {
            rw::core::stdc::Snprintf(mCurrentTrickName, sizeof(mCurrentTrickName), "#%s", scratchBuff);
        }

        if (mCurrentNumberFlips < 0)
        {
            rw::core::stdc::StringCat(mCurrentTrickName, " BACKFLIP");
        }
        else if (mCurrentNumberFlips > 0)
        {
            rw::core::stdc::StringCat(mCurrentTrickName, " FRONTFLIP");
        }

#line 640
        XCORE_PRINT("FE", "Name: %s,  TrickIdnex: %d, Spins: %d, Stance: %d, Fakie: %d\n", pTrickHAL, mCurrentTrickIndex, mCurrentNumberSpins, mCurrentStance, mbIsFakie);

        mbRefreshHUD = false;
        AptIntegration &aptInt = TheAptIntegration::Get();
        aptInt.CallFunction(eASCall_RefreshTrickDisplay, true, NULL, NULL, 0);
        mbIsNewTrick = false;
    }
}

// 0x83807D40
/**
  \brief Switches the Apt trick display between its default and sequence modes.
  \param mode  The new mode.
*/
void TrickDisplayManager::SetTrickDisplayMode(Sk8::eTrickDisplayMode mode)
{
    if (kbAllowTrickDisplay &&
        mDisplayMode != mode)
    {
        AptIntegration &aptInt = TheAptIntegration::Get();

        if (mode == eTrickDisplayMode_Sequence)
        {
            aptInt.CallFunction(eASCall_SetTrickDisplayMode, true, NULL, NULL, 1, "1");
        }
        else
        {
            aptInt.CallFunction(eASCall_SetTrickDisplayMode, true, NULL, NULL, 1, "0");
        }

        mDisplayMode = mode;
    }
}

// 0x83807E00
Sk8::eTrickDisplayMode TrickDisplayManager::GetTrickDisplayMode()
{
    return mDisplayMode;
}

} // namespace FE
} // namespace Sk8
