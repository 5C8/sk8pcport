// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Extras: the Extras menu (the skaters' viral movies and the credits).

#include "bestate_extras.h"

#include "be/bestates/bestate_manager.h"
#include "fe/fe_audio.h"

namespace Sk8 {

/**
  \brief Opens the Extras menu screen and plays its intro sound.
*/
// 0x838D43A0
void BackEndState_Extras::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_ExtrasMenu, NULL);
    FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_INTRO);
}

/**
  \brief Closes the Extras menu screen.
*/
// 0x838D43E8
void BackEndState_Extras::OnLeave()
{
    CloseScreen(false);
}

/**
  \brief Goes back to the main menu on the back button.
  \return False: the input is never consumed.
*/
// 0x838D4428
bool BackEndState_Extras::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_OUTRO);
        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
        be.SetState(FE::eSk8HUDState_MainMenu, -1);
    }

    return false;
}

/**
  \brief Plays the chosen viral movie (pushes the movie player state with the movie as its sub-state) or
         shows the credits.
  \param index  The chosen entry (eExtras).
*/
// 0x838D4488
void BackEndState_Extras::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
    sBEStateInfo beInfo;

    switch (index)
    {
        case eExtra_Viral_Cole:
            FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_MOVIE);
            beInfo.mSubState = FE::eMovie_Viral_Cole;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;

        case eExtra_Viral_Hsu:
            FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_MOVIE);
            beInfo.mSubState = FE::eMovie_Viral_Hsu;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;

        case eExtra_Viral_PJ:
            FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_MOVIE);
            beInfo.mSubState = FE::eMovie_Viral_PJ;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;

        case eExtra_Viral_Dill:
            FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_MOVIE);
            beInfo.mSubState = FE::eMovie_Viral_Dill;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;

        case eExtra_Viral_Busenitz:
            FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_MOVIE);
            beInfo.mSubState = FE::eMovie_Viral_Busenitz;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;

        case eExtra_Viral_Gonz:
            FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_MOVIE);
            beInfo.mSubState = FE::eMovie_Viral_Gonz;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;

        case eExtra_Viral_Carroll:
            FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_MOVIE);
            beInfo.mSubState = FE::eMovie_Viral_Carroll;
            be.PushState(FE::eSk8HUDState_MoviePlayer, beInfo);
            break;

        case eExtra_Credits:
            FE::GlobalFEPlaySound(FE::FE_SOUND_EXTRAS_MENU_CREDITS);
            be.PushState(FE::eSk8HUDState_Credits);
            break;
    }
}

/**
  \brief The text label of an Extras menu entry.
  \param index  The entry (eExtras).
  \return       Its label ID, or "#MISSING" for an unknown entry.
*/
// 0x838D4660
const char *BackEndState_Extras::GetOptionText(int index) const
{
    switch (index)
    {
        case eExtra_Viral_Cole:     return "ID_EXTRA_MOVIE_COLE";
        case eExtra_Viral_Hsu:      return "ID_EXTRA_MOVIE_HSU";
        case eExtra_Viral_PJ:       return "ID_EXTRA_MOVIE_PJ";
        case eExtra_Viral_Dill:     return "ID_EXTRA_MOVIE_DILL";
        case eExtra_Viral_Busenitz: return "ID_EXTRA_MOVIE_BUSENITZ";
        case eExtra_Viral_Gonz:     return "ID_EXTRA_MOVIE_GONZ";
        case eExtra_Viral_Carroll:  return "ID_EXTRA_MOVIE_CARROLL";
        case eExtra_Credits:        return "ID_EXTRA_CREDITS";
        default:                    return "#MISSING";
    }
}

/**
  \brief The number of Extras menu entries.
*/
// 0x838D4728
int BackEndState_Extras::GetNumOptions() const
{
    return eExtra_Total;
}

} // namespace Sk8
