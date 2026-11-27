// (c) Electronic Arts. All Rights Reserved.
/// \file
/// LiveDev: GameTalk messages between the living world and the live development tool (pedestrian events, requests).
#include "livedev.h"

#include "entity/aigraph.h"
#include "generated/attribsys/classes/livingworld_models.h"
#include "gametalk/gametalk.h"
#include "livingworld/entity/pedestrian/Pedestrian.h"
#include "livingworld/livingworldmanager.h"
#include "sim/sim.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"

#include <stdio.h>
#include <stdlib.h>

// Adds a string under a key to a GameTalk message (content length without the terminator).
#define LIVEDEV_ADD_STRING(message, key, string) \
    (message).AddKeyContent((key), EA::GameTalk::StringFormat, (string), rw::core::stdc::StringLength(string))

// The SendMsg_ functions keep their message keys in function-local statics (PDB names); each is declared where
// the binary's literal order puts it. The message object's PDB name is GetLatestMsg.

namespace Sk8 {
namespace LivingWorld {

// 10/10 link only: absent from sk8_na_zd 10/11. None of the GameTalk names below (MSGTYPE, ReqPedRefresh,
// PedCreated, livedev, SKATE2_LivingWorld, LiveDevClient_LivingWorld, ...) is in the 10/11 image, and its
// living world Manager::Init (0x82C787A8) registers no GameTalk handler. The callers (CensusMan, ILivingEntity,
// Pedestrian) keep their calls; in 10/11 the messages are not sent (the 10/10 bodies only sent while GameTalk
// was connected).
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 */
/**
  \brief Sends the tool every pedestrian of the living world: a PedCreated, a LoSimUpdate and a PedAIStateUpdate
         message (the name of its AI graph's current state) for each.
*/
// 0x82AE4AD0
void SendFullPedList()
{
    eastl::fixed_list<Sk8::Pedestrian *, 60, false, eastl::allocator> &pedestrians =
        TheSimulation::Get().GetLivingWorldManager().GetAllPedestrianList();

    for (eastl::fixed_list<Sk8::Pedestrian *, 60, false, eastl::allocator>::iterator it = pedestrians.begin();
         it != pedestrians.end(); ++it)
    {
        Sk8::Pedestrian *pPed = *it;
        TheSimulation::Get().GetLivingWorldManager().GetLiveDev().SendMsg_PedestrianCreated(pPed);
        TheSimulation::Get().GetLivingWorldManager().GetLiveDev().SendMsg_LOSimLevelUpdate(pPed);
        const char *pStateName = pPed->GetAIGraph()->GetHierarchicalController()->GetCurrentState()->GetName();
        TheSimulation::Get().GetLivingWorldManager().GetLiveDev().SendMsg_PedestrianStateChanged(pPed, pStateName);
    }
}

/**
  \brief Handles a cull request of the tool: the message's "PedId" names the pedestrian, which gets an explicit cull
         request.
  \param message  The tool's message.
*/
// 0x82AFA468
void HandleCullRequest(EA::GameTalk::GameTalkMessage *message)
{
    const char *pPedId = static_cast<const char *>(message->GetContent("PedId"));
    if (pPedId != NULL)
    {
        const unsigned int pedIndex = atoi(pPedId);
        Sk8::Pedestrian *pPed = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(pedIndex);
        if (pPed != NULL)
            pPed->RequestExplicitCull();
    }
}

/**
  \brief Toggles the display of the pedestrian entity IDs.
*/
// 0x82ACB308
void TogglePedIdDisplay()
{
    Sk8::ToggleDisplayPedestrianEntityIds();
}

/**
  \brief GameTalk handler of the living world: acts on the message's "MSGTYPE".
  \param message  The tool's message.
*/
// 0x82AFA530
void LivingWorldGameTalkHandler(EA::GameTalk::GameTalkMessage *message)
{
    const char *pMsgType = static_cast<const char *>(message->GetContent("MSGTYPE"));
    if (pMsgType == NULL)
        return;

    if (rw::core::stdc::StringCompare(pMsgType, "ReqPedRefresh") == 0)
        SendFullPedList();
    else if (rw::core::stdc::StringCompare(pMsgType, "ReqCull") == 0)
        HandleCullRequest(message);
    else if (rw::core::stdc::StringCompare(pMsgType, "ReqPedIdDisplay") == 0)
        Sk8::ToggleDisplayPedestrianEntityIds();
    else if (rw::core::stdc::StringCompare(pMsgType, "ToggleAdaptiveCensus") == 0)
        kEnableAdaptiveLivingWorldCensus.Set(!kEnableAdaptiveLivingWorldCensus);   // confmanvars.cpp
}

/**
  \brief Registers LivingWorldGameTalkHandler with GameTalk as "LiveDevClient_LivingWorld".
*/
// 0x82AFA628
void LiveDev::Init()
{
    EA::GameTalk::GameTalkManager::GetInstance()->RegisterMessageHandler(LivingWorldGameTalkHandler, "LiveDevClient_LivingWorld");
}

/**
  \brief Does nothing.
*/
// 0x82ACB310
void LiveDev::DeInit()
{
}

/**
  \brief Sends a PedCreated message: the pedestrian's ID, the file name of its model and its visible ID.
  \param pPed  The new pedestrian.
*/
// 0x82AD7980
void LiveDev::SendMsg_PedestrianCreated(Sk8::Pedestrian *pPed)
{
    const unsigned int id = pPed->GetID();
    if (EA::GameTalk::GameTalkManager::GetInstance()->IsConnected())
    {
        EA::GameTalk::GameTalkMessage GetLatestMsg("SKATE2_LivingWorld");
        static const char *MessageKey = "PedCreated";
        static const char *MessageKey1 = "ID";
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey, MessageKey);

        char buffer[128];
        sprintf(buffer, "%d", id);
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey1, buffer);

        static const char *pedTypeKey = "PedType";
        Attrib::Gen::livingworld_models modelattribs(pPed->GetModelKey(), 0);
        LIVEDEV_ADD_STRING(GetLatestMsg, pedTypeKey, modelattribs.Model_File_Name());

        // The visible ID: the ID without the entity type byte.
        char buffer1[128];
        sprintf(buffer1, "%d", pPed->GetID().ID);
        LIVEDEV_ADD_STRING(GetLatestMsg, "VisID", buffer1);

        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("livedev", &GetLatestMsg);
    }
}

/**
  \brief Sends a PedDestroyed message with the pedestrian's ID.
  \param pPed  The pedestrian going away.
*/
// 0x82ACB318
void LiveDev::SendMsg_PedestrianDestroyed(Sk8::Pedestrian *pPed)
{
    const unsigned int id = pPed->GetID();
    if (EA::GameTalk::GameTalkManager::GetInstance()->IsConnected())
    {
        EA::GameTalk::GameTalkMessage GetLatestMsg("SKATE2_LivingWorld");
        static const char *MessageKey = "PedDestroyed";
        static const char *MessageKey1 = "ID";
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey, MessageKey);

        char buffer[128];
        sprintf(buffer, "%u", id);
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey1, buffer);

        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("livedev", &GetLatestMsg);
    }
}

/**
  \brief Sends a LoSimUpdate message: the entity's ID and its LOSim level.
  \param pEntity  The entity whose LOSim level changed.
*/
// 0x82ACB3F8
void LiveDev::SendMsg_LOSimLevelUpdate(Sk8::ILivingEntity *pEntity)
{
    if (EA::GameTalk::GameTalkManager::GetInstance()->IsConnected())
    {
        EA::GameTalk::GameTalkMessage GetLatestMsg("SKATE2_LivingWorld");
        static const char *MessageKey = "LoSimUpdate";
        static const char *MessageKey1 = "ID";
        const unsigned int id = pEntity->GetID();
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey, MessageKey);

        char buffer[128];
        sprintf(buffer, "%d", id);
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey1, buffer);

        // Shipped bug, kept: the cases have no breaks, so a HiFi entity sends "HiFi", "LoFi" and "NoFi", a LoFi one
        // "LoFi" and "NoFi".
        switch (pEntity->GetLOSimType())
        {
        case eLOSimType_HiFI:
            LIVEDEV_ADD_STRING(GetLatestMsg, "LOSim", "HiFi");
        case eLOSimType_LoFI:
            LIVEDEV_ADD_STRING(GetLatestMsg, "LOSim", "LoFi");
        case eLOSimType_NoFI:
            LIVEDEV_ADD_STRING(GetLatestMsg, "LOSim", "NoFi");
        }

        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("livedev", &GetLatestMsg);
    }
}

/**
  \brief Sends a PedAIStateUpdate message: the entity's ID and the name of its new AI state.
  \param pEntity     The entity.
  \param pStateName  The name of its AI graph's current state.
*/
// 0x82ACB580
void LiveDev::SendMsg_PedestrianStateChanged(Sk8::ILivingEntity *pEntity, const char *pStateName)
{
    if (EA::GameTalk::GameTalkManager::GetInstance()->IsConnected())
    {
        EA::GameTalk::GameTalkMessage GetLatestMsg("SKATE2_LivingWorld");
        static const char *MessageKey = "PedAIStateUpdate";
        static const char *MessageKey1 = "ID";
        const unsigned int id = pEntity->GetID();
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey, MessageKey);

        char buffer[128];
        sprintf(buffer, "%d", id);
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey1, buffer);

        static const char *MessageKey2 = "State";
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey2, pStateName);

        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("livedev", &GetLatestMsg);
    }
}

/**
  \brief Sends a PedAnimStateUpdate message: the pedestrian's ID and the name of the animation it plays.
  \param pPed  The pedestrian.
*/
// 0x82ACB698
void LiveDev::SendMsg_AnimStateUpdate(Sk8::Pedestrian *pPed)
{
    if (EA::GameTalk::GameTalkManager::GetInstance()->IsConnected())
    {
        EA::GameTalk::GameTalkMessage GetLatestMsg("SKATE2_LivingWorld");
        static const char *MessageKey = "PedAnimStateUpdate";
        static const char *MessageKey1 = "ID";
        const unsigned int id = pPed->GetID();
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey, MessageKey);

        char buffer[128];
        sprintf(buffer, "%d", id);
        LIVEDEV_ADD_STRING(GetLatestMsg, MessageKey1, buffer);

        LIVEDEV_ADD_STRING(GetLatestMsg, "name", pPed->mLiveDevData.mCurrentAnimationName);

        EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("livedev", &GetLatestMsg);
    }
}
#else
void LiveDev::Init() {}
void LiveDev::DeInit() {}
void LiveDev::SendMsg_PedestrianCreated(Sk8::Pedestrian *) {}
void LiveDev::SendMsg_PedestrianDestroyed(Sk8::Pedestrian *) {}
void LiveDev::SendMsg_PedestrianStateChanged(Sk8::ILivingEntity *, const char *) {}
void LiveDev::SendMsg_LOSimLevelUpdate(Sk8::ILivingEntity *) {}
void LiveDev::SendMsg_AnimStateUpdate(Sk8::Pedestrian *) {}
#endif

} // namespace LivingWorld
} // namespace Sk8
