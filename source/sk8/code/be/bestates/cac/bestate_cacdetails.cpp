// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::BackEndState_CaCDetails: the skater details screen of Create-a-Character (stance, style, gesture set).
#include "bestate_cacdetails.h"

#include "be/cac/be_cac.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"

namespace Sk8 {

const unsigned int BackEndState_CaCDetails::mGestureHALIDs[3] = { 0xe9568a8fu, 0xe9558cbeu, 0xe94e526du };
const unsigned int BackEndState_CaCDetails::mStyleHALIDs[3] = { 0x8fd712a9u, 0x13bb7dc2u, 0x80a675f0u };
const unsigned int BackEndState_CaCDetails::mStanceHALIDs[2] = { 0x94f9d6f1u, 0xf1afa43fu };

// 0x838AF748
BackEndState_CaCDetails::BackEndState_CaCDetails()
    : mState(eCaCDetailState_Stance),
      mUserCancelled(false),
      mUserAccepted(false),
      mName(""),
      mStance(BE::eCACCharacterStance_Goofy),
      mStyle(BE::eCACCharacterStyle_Normal),
      mGestureSet(BE::eCACCharacterGestures_Cool)
{
}

// 0x838AF7F8
BackEndState_CaCDetails::~BackEndState_CaCDetails()
{
}

/// Loads the player's current details and opens the screen.
// 0x838AF840
void BackEndState_CaCDetails::OnEnter()
{
    mUserCancelled = false;
    mUserAccepted = false;

    SetDefaults();

    OpenScreen(FE::eSk8FEScreenState_CaCDetails, NULL);
}

/// Selects a field (one of the eCaCDetailState fields) on the screen.
// 0x838AF8A0
void BackEndState_CaCDetails::SetState(int state)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    if (state > eCaCDetailState_NONE && state < eCaCDetailState_MAX)
    {
        mState = static_cast<eCaCDetailState>(state);
        fe.SetScreenState(mScreenId, mState);
    }
}

// 0x838AF910
void BackEndState_CaCDetails::OnLoaded()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.SetScreenState(mScreenId, mState);
}

// 0x838AF958
void BackEndState_CaCDetails::OnLeave()
{
    CloseScreen(false);
}

/// Up/down pick the field, left/right change its value, back cancels, accept stores the details.
// 0x838AF998
bool BackEndState_CaCDetails::ReceiveInput(int ScreenId, int keycode, int controller)
{
    switch (keycode)
    {
    case FE::eAptInput_AptUp:
        ChangeField(-1);
        break;
    case FE::eAptInput_AptDown:
        ChangeField(1);
        break;
    case FE::eAptInput_AptLeft:
        ChangeValue(-1);
        break;
    case FE::eAptInput_AptRight:
        ChangeValue(1);
        break;
    case FE::eAptInput_AptPrevious:
        UpdateScreen(kScreenUpdateEventCode_CancelSound);
        mUserCancelled = true;
        break;
    case FE::eAptInput_AptNext:
        UpdateScreen(kScreenUpdateEventCode_AcceptSound);
        Apply();
        mUserAccepted = true;
    }

    return true;
}

/// Moves the field selection; past the first or last field it plays the error sound.
// 0x838AFAB8
void BackEndState_CaCDetails::ChangeField(int direction)
{
    eCaCDetailState newState = static_cast<eCaCDetailState>(direction + mState);

    if (newState > eCaCDetailState_NONE && newState < eCaCDetailState_MAX)
    {
        mState = newState;
        SetState(mState);
    }
    else
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_CACDETAILS_SELECTIONERROR);
    }
}

/// Steps the selected field's value, wrapping around at both ends, and tells the screen which way.
// 0x838AFB40
void BackEndState_CaCDetails::ChangeValue(int direction)
{
    int newval = -1;

    switch (mState)
    {
    case eCaCDetailState_GestureSet:
        newval = mGestureSet + direction;
        if (newval < 0)
        {
            newval = BE::eCACCharacterGestures_MAX - 1;
        }
        else if (newval >= BE::eCACCharacterGestures_MAX)
        {
            newval = 0;
        }
        mGestureSet = static_cast<BE::eCACCharacterGestures>(newval);
        break;
    case eCaCDetailState_Stance:
        newval = mStance + direction;
        if (newval < 0)
        {
            newval = BE::eCACCharacterStance_MAX - 1;
        }
        else if (newval >= BE::eCACCharacterStance_MAX)
        {
            newval = 0;
        }
        mStance = static_cast<BE::eCACCharacterStance>(newval);
        break;
    case eCaCDetailState_Style:
        newval = mStyle + direction;
        if (newval < 0)
        {
            newval = BE::eCACCharacterStyle_MAX - 1;
        }
        else if (newval >= BE::eCACCharacterStyle_MAX)
        {
            newval = 0;
        }
        mStyle = static_cast<BE::eCACCharacterStyle>(newval);
    }

    // 499 / 501: the screen's value-changed events.
    UpdateScreen(direction + kScreenUpdateEventCode);
}

/// Stores the chosen stance, style and gesture set in the player's skater.
// 0x838AFCA0
void BackEndState_CaCDetails::Apply()
{
    BE::CACBackEnd *cacBE = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);

    cacBE->SetCharacterStance(mStance, BE::PLAYER1);
    cacBE->SetCharacterStyle(mStyle, BE::PLAYER1);
    cacBE->SetCharacterGestureSet(mGestureSet, BE::PLAYER1);
}

/// Sends an event code (kScreenUpdateEventCode...) to the screen as its state.
// 0x838AFD00
void BackEndState_CaCDetails::UpdateScreen(int eventID)
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
    fe.SetScreenState(mScreenId, eventID);
}

/// Reads the profile name and the player's stance, style and gesture set.
// 0x838AFD48
void BackEndState_CaCDetails::SetDefaults()
{
    BE::ProfileBackEnd *profileBE = (BE::ProfileBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE);
    mName = profileBE->GetProfileName();
    BE::CACBackEnd *cacbe = (BE::CACBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_CAC);

    mStance = cacbe->GetCharacterStance(BE::PLAYER1);
    mStyle = cacbe->GetCharacterStyle(BE::PLAYER1);
    mGestureSet = cacbe->GetCharacterGestureSet(BE::PLAYER1);
}

// 0x838AFDC8
void BackEndState_CaCDetails::GetCharacterStance(eastl::basic_string<char, eastl::allocator> &stanceLocalized) const
{
    char localizedString[128];

    EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", mStanceHALIDs[mStance]);
    stanceLocalized = localizedString;
}

// 0x838AFE20
void BackEndState_CaCDetails::GetCharacterStyle(eastl::basic_string<char, eastl::allocator> &styleLocalized) const
{
    char localizedString[128];

    EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", mStyleHALIDs[mStyle]);
    styleLocalized = localizedString;
}

// 0x838AFE78
void BackEndState_CaCDetails::GetCharacterGestureSet(eastl::basic_string<char, eastl::allocator> &gestureSetLocalized) const
{
    char localizedString[128];

    EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", mGestureHALIDs[mGestureSet]);
    gestureSetLocalized = localizedString;
}

} // namespace Sk8
