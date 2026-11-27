// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_JackedOverlay: the overlay shown when the skater gets jacked (robbed of cash).

#include "bestate_jackedoverlay.h"

#include "audio/audiosystem.h"
#include "be/bestates/bestate_manager.h"

enum
{
    kJackedCashLost = 50,           ///< Cash taken from the profile when the skater is jacked.
    kJackedSpeech_CameraMan = 609   ///< Camera man line played when the overlay closes.
};

namespace Sk8 {

// 0x838A7A18
BackEndState_JackedOverlay::BackEndState_JackedOverlay()
{
}

// 0x838A7A58
/**
  \brief Takes the jacked cash from the profile and opens the jacked overlay.
*/
void BackEndState_JackedOverlay::OnEnter()
{
    BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
    profileBackEnd->RemoveFromCash(kJackedCashLost);

    OpenScreen(FE::eSk8FEScreenState_JackedOverlay, NULL);
}

// 0x838A7AB0
void BackEndState_JackedOverlay::OnLeave()
{
    CloseScreen(false);

    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PlayMissionSpeech(Audio::eSk8Character_CameraMan, kJackedSpeech_CameraMan, 4);
}

// 0x838A7B08
void BackEndState_JackedOverlay::OnUpdate(unsigned int dT)
{
}

// 0x838A7B18
/**
  \brief Accept closes the overlay.
  \param ScreenId    Screen that received the input (unused).
  \param keycode     The Apt input (FE::eAptInput).
  \param controller  Controller port (unused).
  \return            false: the input is never consumed.
*/
bool BackEndState_JackedOverlay::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptNext)
    {
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
    }

    return false;
}

// 0x838A7B60
void BackEndState_JackedOverlay::SetJackedType(BackEndState_JackedOverlay::eJackedType type)
{
    mJackedType = type;
}

} // namespace Sk8
