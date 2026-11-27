// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_NewSkater: the new skater flow (intro movie, player details, create-a-skater, outro movie).

#include "bestate_newskater.h"

#include "be/be_game.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/cac/bestate_cac.h"
#include "be/bestates/cac/bestate_cacdetails.h"
#include "fe/fe.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {

/// Runs on entry and again each time the state pushed for the current step pops: finishes that step and
/// pushes the state of the next one. A cancelled player details screen ends the flow; a committable skater
/// starts the memory card flow that saves the new profile; the outro movie ends by starting the game module.
// 0x838B2338
void BackEndState_NewSkater::OnEnter()
{
    StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Get();

    sBEStateInfo stateInfo;

    switch (mCurrentStep)
    {
    case eNewSkaterStep_None:
        // Start: play the intro movie.
        mCurrentStep = eNewSkaterStep_IntroMovie;
        be.PushState(FE::eSk8HUDState_MoviePlayer, stateInfo);
        break;

    case eNewSkaterStep_IntroMovie:
        mCurrentStep = eNewSkaterStep_PlayerDetails;
        stateInfo.mSubState = 0;
        be.PushState(FE::eSk8HUDState_CaCDetails, stateInfo);
        break;

    case eNewSkaterStep_PlayerDetails:
    {
        // Back from the player details screen.
        const BackEndState_CaCDetails *cac_details = static_cast<const BackEndState_CaCDetails *>(be.GetBackEndState(FE::eSk8HUDState_CaCDetails));
        if (cac_details->UserCancelled())
        {
            mCurrentStep = eNewSkaterStep_None;
            be.PopState();
        }
        else
        {
            mCurrentStep = eNewSkaterStep_CAC;
            stateInfo.mSubState = 1;
            be.PushState(FE::eSk8HUDState_CaC, stateInfo);
        }

        break;
    }

    case eNewSkaterStep_CAC:
    {
        // Back from create-a-skater: save the new skater, or go back to the details when it cannot be committed.
        BackEndState_CaC *cac = static_cast<BackEndState_CaC *>(be.GetBackEndState(FE::eSk8HUDState_CaC));
        if (cac->IsCommitable())
        {
            BE::ProfileBackEnd *profileBackEnd = static_cast<BE::ProfileBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PROFILE));
            profileBackEnd->ClearNewProfileFlag();

            Flow::Manager &manager = SK8App->GetFlowMan();
            Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_Memcard_Start_Flow();
            msg->mEntryState = EA::Memcard::MEMCARD_SAVE;
            msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();
            manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));

            mCurrentStep = eNewSkaterStep_OutroMovie;
        }
        else
        {
            mCurrentStep = eNewSkaterStep_PlayerDetails;
            be.PushState(FE::eSk8HUDState_CaCDetails);
        }
        break;
    }

    case eNewSkaterStep_OutroMovie:
    {
        // The outro movie is over: start the game.
        mCurrentStep = eNewSkaterStep_None;
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Get();
        BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));

        gameBackEnd->SetInitialLocation();
        fe.StartGameModule();
        break;
    }
    }
}

} // namespace Sk8
