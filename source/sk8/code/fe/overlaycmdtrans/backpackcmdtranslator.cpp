// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::BackpackCmdTranslator: Apt command translator of the backpack overlay, the in-game hub that opens the map,
/// log book, spot bible, trick tutorial, the sidekick phone pages and create-a-skater.

#include "backpackcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/bestates/bestate_manager.h"
#include "be/missions/be_missionmanager.h"
#include "fe/systemhud.hpp"
#include "livingworld/livingworldmanager.h"
#include "livingworld_ai/state/chasemanager.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "sim/sim.h"
#include "be/bestates/sidekick/bestate_sidekick.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD state stack).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *BackpackCmdTranslator::psMethod_GotoPrevious;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenMap;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenLogbook;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenBible;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenSidekickCalls;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenSidekickMusic;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenSidekickOnline;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenSidekickMedia;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenTrickTutorial;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenCACBoards;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenCACClothes;
AptNativeFunction *BackpackCmdTranslator::psMethod_OpenCACAccessories;
AptNativeFunction *BackpackCmdTranslator::psMethod_GetIsXboxAndNoProfileSignedIn;
AptNativeFunction *BackpackCmdTranslator::psMethod_GetIsInFilmChallenge;
AptNativeFunction *BackpackCmdTranslator::psMethod_GetIsInNoSkateZone;

// 0x837DFB30
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void BackpackCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GotoPrevious);
    APT_REGISTER_METHOD(OpenMap);
    APT_REGISTER_METHOD(OpenLogbook);
    APT_REGISTER_METHOD(OpenBible);
    APT_REGISTER_METHOD(OpenSidekickCalls);
    APT_REGISTER_METHOD(OpenSidekickMusic);
    APT_REGISTER_METHOD(OpenSidekickOnline);
    APT_REGISTER_METHOD(OpenSidekickMedia);
    APT_REGISTER_METHOD(OpenTrickTutorial);
    APT_REGISTER_METHOD(OpenCACBoards);
    APT_REGISTER_METHOD(OpenCACClothes);
    APT_REGISTER_METHOD(OpenCACAccessories);
    APT_REGISTER_METHOD(GetIsXboxAndNoProfileSignedIn);
    APT_REGISTER_METHOD(GetIsInFilmChallenge);
    APT_REGISTER_METHOD(GetIsInNoSkateZone);
}

// 0x837DFE60
/**
  \brief Closes the backpack: pops the HUD state.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_GotoPrevious(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PopState();
    return AptValueFactory::CreateUndefined();
}

// 0x837DFE90
/**
  \brief Opens the map on top of the backpack.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenMap(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_MapScreenMain);
    return AptValueFactory::CreateUndefined();
}

// 0x837DFEC8
/**
  \brief Opens the log book on top of the backpack.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenLogbook(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_LogBookFront);
    return AptValueFactory::CreateUndefined();
}

// 0x837DFF00
/**
  \brief Opens the spot bible on top of the backpack.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenBible(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_SpotBibleFront);
    return AptValueFactory::CreateUndefined();
}

// 0x837DFF38
/**
  \brief Asks the flow manager to open the sidekick (smart phone) on its calls page.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenSidekickCalls(AptValue *pThis, int nParams)
{
    Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_OpenSmartPhone *phone = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_OpenSmartPhone;

    phone->mSmartPhoneState = Sk8::BackEndState_Sidekick::eSidekick_IncomingCall;

    manager.SendMessage(phone);

    return AptValueFactory::CreateUndefined();
}

// 0x837DFFF0
/**
  \brief Asks the flow manager to open the sidekick (smart phone) on its music page.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenSidekickMusic(AptValue *pThis, int nParams)
{
    Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_OpenSmartPhone *phone = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_OpenSmartPhone;

    phone->mSmartPhoneState = Sk8::BackEndState_Sidekick::eSidekick_Music;

    manager.SendMessage(phone);

    return AptValueFactory::CreateUndefined();
}

// 0x837E00A8
/**
  \brief Asks the flow manager to open the sidekick (smart phone) on its online page.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenSidekickOnline(AptValue *pThis, int nParams)
{
    Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_OpenSmartPhone *phone = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_OpenSmartPhone;

    phone->mSmartPhoneState = Sk8::BackEndState_Sidekick::eSidekick_Online;

    manager.SendMessage(phone);

    return AptValueFactory::CreateUndefined();
}

// 0x837E0160
/**
  \brief Asks the flow manager to open the sidekick (smart phone) on its media page.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenSidekickMedia(AptValue *pThis, int nParams)
{
    Sk8::Flow::Manager &manager = Sk8::SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_OpenSmartPhone *phone = new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_OpenSmartPhone;

    phone->mSmartPhoneState = Sk8::BackEndState_Sidekick::eSidekick_Media;

    manager.SendMessage(phone);

    return AptValueFactory::CreateUndefined();
}

// 0x837E0218
/**
  \brief Opens the trick tutorial on top of the backpack.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenTrickTutorial(AptValue *pThis, int nParams)
{
    TheStateManagerBackEnd::Instance().PushState(eSk8HUDState_TrickTutorial);
    return AptValueFactory::CreateUndefined();
}

// 0x837E0250
/**
  \brief Asks the flow manager to open create-a-skater on its board section.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenCACBoards(AptValue *pThis, int nParams)
{
    Sk8::Flow::StateMessage_OpenCAC *msg = new (kMemCategory_CAC, "OpenCAC_FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_OpenCAC(4);  // CAC command: board
    Sk8::SK8App->GetFlowMan().SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
    return AptValueFactory::CreateUndefined();
}

// 0x837E0308
/**
  \brief Asks the flow manager to open create-a-skater on its clothing section.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenCACClothes(AptValue *pThis, int nParams)
{
    Sk8::Flow::StateMessage_OpenCAC *msg = new (kMemCategory_CAC, "OpenCAC_FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_OpenCAC(3);  // CAC command: clothing
    Sk8::SK8App->GetFlowMan().SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
    return AptValueFactory::CreateUndefined();
}

// 0x837E03C0
/**
  \brief Asks the flow manager to open create-a-skater on its accessories section.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *BackpackCmdTranslator::sMethod_OpenCACAccessories(AptValue *pThis, int nParams)
{
    Sk8::Flow::StateMessage_OpenCAC *msg = new (kMemCategory_CAC, "OpenCAC_FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_OpenCAC(2);  // CAC command: accessories
    Sk8::SK8App->GetFlowMan().SendMessage(Sk8::Net::Ptr<Sk8::Flow::StateMessage>(msg));
    return AptValueFactory::CreateUndefined();
}

// 0x837E0478
/**
  \brief Whether no profile is signed in on the console (the backpack then hides profile-only options).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *BackpackCmdTranslator::sMethod_GetIsXboxAndNoProfileSignedIn(AptValue *pThis, int nParams)
{
    bool isXboxAndNoProfileSignedIn = false;

    if (!XenonSystemHudMonitor::IsCurrentUserSignedIn(false))
    {
        isXboxAndNoProfileSignedIn = true;
    }

    return AptValueFactory::CreateBoolean(isXboxAndNoProfileSignedIn);
}

// 0x837E04C8
/**
  \brief Whether a film challenge is running.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *BackpackCmdTranslator::sMethod_GetIsInFilmChallenge(AptValue *pThis, int nParams)
{
    bool isInFilmChallenge = false;
    if (Sk8::BE::MissionBackEndManager::GetActiveMissionType() == Sk8::Challenge::eChallengeTypes_Film)
    {
        isInFilmChallenge = true;
    }
    return AptValueFactory::CreateBoolean(isInFilmChallenge);
}

// 0x837E0510
/**
  \brief Whether the player is being chased (by security) in a no-skate zone.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean; false while there is no simulation.
*/
AptValue *BackpackCmdTranslator::sMethod_GetIsInNoSkateZone(AptValue *pThis, int nParams)
{

    if (TheSimulation::IsValid())
    {
        const bool inChase = TheSimulation::Get().GetLivingWorldManager().GetChaseManager().ChaseIsOn();

        return AptValueFactory::CreateBoolean(inChase);
    }
    else
    {
        return AptValueFactory::CreateBoolean(false);
    }
}

} // namespace FE
} // namespace Sk8
