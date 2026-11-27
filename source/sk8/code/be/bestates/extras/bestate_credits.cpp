// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Credits: the credits screen (credits manager and credits movie).

#include "bestate_credits.h"

#include "audio/audiosystem.h"
#include "be/bestates/bestate_manager.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "fe/fe_creditsman.h"

namespace Sk8 {

// 0x838D47B8
/**
  \brief Creates the credits manager, opens the credits screen and pauses the game audio for the
         credits movie.
*/
void BackEndState_Credits::OnEnter()
{
    mCreditsManager = new (kMemCategory_BE, "cCreditsManager", EA::Allocator::MEM_TEMP) FE::cCreditsManager();
    OpenScreen(FE::eSk8FEScreenState_Credits, NULL);
    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().PauseForMovie();
}

// 0x838D4858
/**
  \brief Resumes the game audio, stops the credits movie and closes the screen.
*/
void BackEndState_Credits::OnLeave()
{
    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get().ResumeAfterMovie();
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetMoviePlayer().Stop();
    CloseScreen(false);
}

// 0x838D48B8
void BackEndState_Credits::OnIntroDone()
{
    PlayMovie();
}

// 0x838D48E0
void BackEndState_Credits::PlayMovie()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.GetMoviePlayer().Play(FE::eMovie_Credits);
}

// 0x838D4918
/**
  \brief Deletes the credits manager (the pointer is not cleared; the next OnEnter replaces it).
*/
void BackEndState_Credits::OnOutroDone()
{
    if (mCreditsManager != NULL)
    {
        delete mCreditsManager;
    }
}

// 0x838D4998
/**
  \brief Back returns to the extras menu.
  \return  false: the input is never consumed.
*/
bool BackEndState_Credits::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_CREDITS_TO_EXTRAS);
        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
        be.PopState();
    }

    return false;
}

} // namespace Sk8
