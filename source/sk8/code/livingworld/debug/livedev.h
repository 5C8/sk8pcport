// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::LiveDev: the living world's link to the live development tool (GameTalk messages).

#ifndef LIVINGWORLD_DEBUG_LIVEDEV_H
#define LIVINGWORLD_DEBUG_LIVEDEV_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace GameTalk {

class GameTalkMessage;

} // namespace GameTalk
} // namespace EA

namespace Sk8 {

class ILivingEntity;
class Pedestrian;

namespace LivingWorld {

/// Sends the pedestrian events of the living world to the live development tool: each SendMsg_ function posts a GameTalk
/// message on the "livedev" channel of the "SKATE2_LivingWorld" client (PedCreated, PedDestroyed, PedAIStateUpdate,
/// LoSimUpdate, PedAnimStateUpdate, all carrying the pedestrian's ID). Init registers LivingWorldGameTalkHandler as the
/// message handler "LiveDevClient_LivingWorld"; DeInit does nothing.
class LiveDev
{
public:
    void Init();

    void DeInit();

    void SendMsg_PedestrianCreated(Sk8::Pedestrian *pPed);

    void SendMsg_PedestrianDestroyed(Sk8::Pedestrian *pPed);

    void SendMsg_PedestrianStateChanged(Sk8::ILivingEntity *pEntity, const char *pStateName);

    void SendMsg_LOSimLevelUpdate(Sk8::ILivingEntity *pEntity);

    void SendMsg_AnimStateUpdate(Sk8::Pedestrian *pPed);
};

// Sends the tool every pedestrian of the living world: a PedCreated, a LoSimUpdate and a PedAIStateUpdate message for each.
void SendFullPedList();

// Handles a cull request of the tool: the message's "PedId" names the pedestrian, which gets an explicit cull request.
void HandleCullRequest(EA::GameTalk::GameTalkMessage *message);

// Toggles the display of the pedestrian entity IDs (forwards to Sk8::ToggleDisplayPedestrianEntityIds).
void TogglePedIdDisplay();

// GameTalk handler of the living world: acts on the message's "MSGTYPE" ("ReqPedRefresh" sends the full pedestrian list,
// "ReqCull" culls a pedestrian, "ReqPedIdDisplay" toggles the pedestrian ID display, "ToggleAdaptiveCensus" flips
// kEnableAdaptiveLivingWorldCensus).
void LivingWorldGameTalkHandler(EA::GameTalk::GameTalkMessage *message);

} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_DEBUG_LIVEDEV_H
