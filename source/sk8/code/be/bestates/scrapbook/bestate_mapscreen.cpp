// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MapScreen: back end state of the city map screen.

#include "bestate_mapscreen.h"

#include "be/be_game.h"
#include "be/bestates/bestate_manager.h"
#include "be/map/be_map.h"
#include "entity/actor.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "rw/audio/core/private/pbase.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"

/// Left stick dead zone of the map cursor (OnUpdate).
#define MAPSCREEN_STICK_DEAD_ZONE 0.15f

namespace Sk8 {

#line 20
// 0x838D2900
void BackEndState_MapScreen::OnEnter()
{

    BE::MapBackend::LoadMapIcons();
    BE::MapBackend::ClearChallengeIds();

    // Start on the district the skater is in.
    SetInitialDistrict();


    OpenScreen(FE::eSk8FEScreenState_Map_Main, NULL);
    SetInternalState(BE::eMapScreenState_HiLevel);
}


// 0x838D2960
void BackEndState_MapScreen::OnLeave()
{
    CloseScreen(false);
}


/// Map input: back leaves, A zooms in and opens the hilighted icon's popup, B steps back out, Y toggles the
/// legend, the shoulder buttons switch to the spot bible or log book (not in free skate).
/// \return  false: the input is never consumed.
// 0x838D29A0
bool BackEndState_MapScreen::ReceiveInput(int ScreenId, int keycode, int controller)
{
    StateManagerBackEnd &beState = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();

    switch (keycode)
    {
    case FE::eAptInput_AptStart:

        XCORE_PRINT("FE", "[ HUDState:Mapscreen ] User hit START (Xbox2:Start)\n");
        XCORE_PRINT("FE", ">>>>>>>>>>>>>>>>>>>  GO TO THE OPTIONS SCREEN HERE <<<<<<<<<<<<<<<<<<<<<<<<<");
        break;

    case FE::eAptInput_AptSelect:


        XCORE_PRINT("FE", "[ HUDState:Mapscreen ] User hit Select (Xbox2:Back)\n");
        beState.PopState();
        break;

    case FE::eAptInput_AptOption:


        XCORE_PRINT("FE", "[ HUDState:Mapscreen ] User hit Option (Xbox2:Y)\n");
        SetInternalState(BE::eMapScreenState_ToggleLegend);
        break;

    case FE::eAptInput_AptNext:


        XCORE_PRINT("FE", "[ HUDState:Mapscreen ] User hit Next (Xbox2:A)\n");
        XCORE_PRINT("FE", "[ HUDState:Mapscreen ] Current state is %d\n", BE::MapBackend::GetScreenState());

        switch (BE::MapBackend::GetScreenState())
        {
        case BE::eMapScreenState_HiLevel:
            SetInternalState(BE::eMapScreenState_Detail);
            break;
        case BE::eMapScreenState_Detail:
            if (BE::MapBackend::GetIconHilighted())
            {
                FE::GlobalFEPlaySound(FE::FE_SOUND_MAP_POPUPOPEN);
                SetInternalState(BE::eMapScreenState_Popup);

                // No cursor movement while the popup is up.
                AllowInput(false);
            }
            break;

        case BE::eMapScreenState_Popup:
            SetInternalState(BE::eMapScreenState_SetMarker);
            SetInternalState(BE::eMapScreenState_Detail);
            break;
        }
        break;

    case FE::eAptInput_AptPrevious:









        XCORE_PRINT("FE", "[ HUDState:Mapscreen ] User hit Previous (Xbox2:B)\n");
        switch (BE::MapBackend::GetScreenState())
        {
        case BE::eMapScreenState_HiLevel:
            FE::GlobalFEPlaySound(FE::FE_SOUND_MAP_BACK);
            beState.PopState();
            break;
        case BE::eMapScreenState_Detail:
            SetInternalState(BE::eMapScreenState_HiLevel);
            break;
        case BE::eMapScreenState_Popup:
            SetInternalState(BE::eMapScreenState_Detail);
            FE::GlobalFEPlaySound(FE::FE_SOUND_MAP_POPUPCLOSE);
            break;
        }
        break;

    case FE::eAptInput_AptRShift1:  // UNPROVEN enumerator: an empty case group the binary keeps
        break;

    case FE::eAptInput_AptRShift2:
        switch (BE::MapBackend::GetScreenState())
        {
        case BE::eMapScreenState_HiLevel:
        case BE::eMapScreenState_Detail:
            {
                // Free skate has no spot bible.
                BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
                BE::CommonBackEnd::GameMode gameMode = gameBackEnd->GetGameMode();
                if (gameMode != BE::CommonBackEnd::GM_NoProfileFreeSkate && gameMode != BE::CommonBackEnd::GM_ProfileFreeSkate)
                {









                    XCORE_PRINT("FE", "[ HUDState:Mapscreen ] User hit Right shoulder/trigger\n");
                    beState.SetState(FE::eSk8HUDState_SpotBibleFront, -1);
                }
            }
            break;
        }
        break;

    case FE::eAptInput_AptLShift2:
        switch (BE::MapBackend::GetScreenState())
        {
        case BE::eMapScreenState_HiLevel:
        case BE::eMapScreenState_Detail:
            {
                // Free skate has no log book.
                BE::GameBackEnd *gameBackEnd = (BE::GameBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME);
                BE::CommonBackEnd::GameMode gameMode = gameBackEnd->GetGameMode();
                if (gameMode != BE::CommonBackEnd::GM_NoProfileFreeSkate && gameMode != BE::CommonBackEnd::GM_ProfileFreeSkate)
                {













                    XCORE_PRINT("FE", "[ HUDState:Mapscreen ] User hit Left shoulder/trigger\n");
                    beState.SetState(FE::eSk8HUDState_LogBookFront, -1);
                }
            }
            break;
        }
        break;
    }














    return false;
}


/// Sets the map back end's screen state (the legend toggle is not kept) and shows it on the screen.
/// \param intState  The new state.
// 0x838D2DC8
void BackEndState_MapScreen::SetInternalState(BE::eMapScreenState intState)
{
    if (BE::MapBackend::GetScreenState() != intState)
    {
        if (intState != BE::eMapScreenState_ToggleLegend)
        {
            BE::MapBackend::SetScreenState(intState);
        }

        if (mScreenId >= 0)
        {
            SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance().SetScreenState(mScreenId, intState);
        }
    }
}
// 0x838D2E50
void BackEndState_MapScreen::OnUpdate(unsigned int dT)
{


    if (BE::MapBackend::GetScreenState() == BE::eMapScreenState_Detail && mbAllowInput)
    {
        int port = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get().GetControllerManager().GetActivePlayerPort();
        if (port < 0)
        {
            port = 0;
        }

        Input::InputSK8 *pInput = SK8App->GetSimInput(port);

        mInputX = pInput->getManualLStickXValue();
        mInputY = pInput->getManualLStickYValue();

        if (mInputX < MAPSCREEN_STICK_DEAD_ZONE && mInputX > -MAPSCREEN_STICK_DEAD_ZONE)
        {
            mInputX = 0.0f;
        }
        if (mInputY < MAPSCREEN_STICK_DEAD_ZONE && mInputY > -MAPSCREEN_STICK_DEAD_ZONE)
        {
            mInputY = 0.0f;
        }

        XCORE_PRINT("FE", "Left Stick X Value = %f\n", mInputX);
        XCORE_PRINT("FE", "Left Stick Y Value = %f\n", mInputY);
    }
}
// 0x838D3018
void BackEndState_MapScreen::SetInitialDistrict()
{
    SkaterManager &skaterManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager();
    const Actor *actor = skaterManager.FindByIndex(skaterManager.GetLocalIndex());
    XCORE_ASSERT(actor);

    const Net::PresenceDistrict dist = BE::MapBackend::WorldCoordToDistrict(actor->GetPosition());
    switch (dist)
    {
    case Net::PD_Financial: BE::MapBackend::SetHighlightedDistrict(BE::eMapDistrict_Financial); break;
    case Net::PD_OldTown:   BE::MapBackend::SetHighlightedDistrict(BE::eMapDistrict_OldTown); break;
    case Net::PD_Suburbs:   BE::MapBackend::SetHighlightedDistrict(BE::eMapDistrict_Suburbs); break;
    case Net::PD_Urban:     BE::MapBackend::SetHighlightedDistrict(BE::eMapDistrict_UrbanResidential); break;
    default:                BE::MapBackend::SetHighlightedDistrict(BE::eMapDistrict_UrbanResidential); break;
    }
}
// 0x838D3138
float BackEndState_MapScreen::GetSkaterOrientation()
{
    const SkaterManager &skaterManager = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get().GetSkaterManager();
    const Actor *actor = skaterManager.FindByIndex(skaterManager.GetLocalIndex());
    XCORE_ASSERT(actor);

    static const float kDegreesPerPI = 180.0f;



    rw::math::vpu::Vector3 heading(actor->GetPhysOut()->GetSystemReckoning()->GetHeadingVector());
    heading.SetY(0.0f);
    heading = Math::NormalizeXZ(heading);

    float scalar = actor->GetPhysOut()->GetSkateboardReckoning()->GetIsTransformFlipped() ? -1.0f : 1.0f;
    heading *= scalar;

    float rotation = Math::Angle::GetHeading(rw::math::vpu::Vector3(heading.GetX(), heading.GetY(), heading.GetZ())).Radians();
    return rotation * kDegreesPerPI / PI;
}











/// Enables or disables input; disabling also stops the map cursor.
/// \param bEnable  true to take input.
// 0x838D32E8
void BackEndState_MapScreen::AllowInput(bool bEnable)
{
    BackEndState::AllowInput(bEnable);
    if (!bEnable)
    {
        mInputX = 0.0f;
        mInputY = 0.0f;
    }
}

} // namespace Sk8
