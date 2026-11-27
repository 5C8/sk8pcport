// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MessengerManager (Xbox 360): the messenger's platform actions through the Xbox Guide (gamer card, friend
/// request, game invite, message compose), each checked against the user's privileges.

#include "messengermanager.h"

#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "net/net.h"
#include "net/xbox2/netutil.h"

namespace Sk8 {
namespace FE {

/// The network singleton.
typedef SingletonHolder<Sk8::Net::Network, DynamicMemorySingletonTypeTraits<Sk8::Net::Network> > TheNetwork;
/// The back-end state manager singleton.
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

// 0x83822138



MessengerManager::MessengerManager()
{
}





// 0x83822178
MessengerManager::~MessengerManager()
{
}
// 0x838221B0
void MessengerManager::ShowMenuItem_GamerTag()
{
    mMenu.push_back(sMenuItem(eMENU_ITEM_GamerCard, gMenuItems[eMENU_ITEM_GamerCard]));
}
// 0x83822228
void MessengerManager::SendFriendRequest(Sk8::Net::PlatformData platData)
{
    TheNetwork::Get().PostEvent(Sk8::Net::InputEvent_ShowFriendsRequest(platData, ""));
}
// 0x838222A0
void MessengerManager::SendGameInvite(Sk8::Net::PlatformData *platData, const char *userName)
{
    TheNetwork::Get().PostEvent(Sk8::Net::InputEvent_ShowGameInvite(platData, 1));
}
// 0x838222F8
void MessengerManager::SendTextMessage(Sk8::Net::PlatformData *platData)
{
    unsigned __int64 userXUID = platData->xuid;
    if (Sk8::Net::CanUserSendMsgToUser(Sk8::Net::Xbox2_GetUserIndex(), &userXUID))
    {
        TheNetwork::Get().PostEvent(Sk8::Net::InputEvent_ShowMessageCompose(platData, 1));
    }
    else
    {
        Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
        Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
        be_sk->OpenCannotSendMessageToUserPopup();
    }
}
// 0x83822398
void MessengerManager::ViewGamerTag(Sk8::Net::PlatformData platData)
{
    if (Sk8::Net::CanUserViewGamercardForUser(Sk8::Net::Xbox2_GetUserIndex(), &platData.xuid))
    {
        TheNetwork::Get().PostEvent(Sk8::Net::InputEvent_ShowGamerCard(platData));
    }
    else
    {
        Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
        Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
        be_sk->OpenCannotViewGamerCardForUserPopup();
    }
}
// 0x83822440
void MessengerManager::JoinConfirm(const char *name)
{
    if (!Sk8::Net::CanUserPlayOnline(Sk8::Net::Xbox2_GetUserIndex()))
    {
        Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
        Sk8::BackEndState_Sidekick *be_sk = static_cast<Sk8::BackEndState_Sidekick *>(be.GetBackEndState(eSk8HUDState_Sidekick));
        be_sk->OpenUserCannotPlayOnlinePopup();
    }
    else
    {
        MessengerManagerBase::JoinConfirm(name);
    }

}

} // namespace FE
} // namespace Sk8
