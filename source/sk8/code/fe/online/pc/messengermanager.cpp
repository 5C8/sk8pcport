// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MessengerManager (PC twin of fe/online/xbox2/messengermanager.cpp). The Xbox 360 version opens the Xbox
/// Guide (gamer card, friend request, game invite, message compose); the PC has no Guide, so those actions only log (as
/// MessengerManagerBase's defaults do) and the gamer card item is not offered.
/// Joining keeps the online-privilege check (the PC's local user always has it).
/// The class is declared by fe/online/xbox2/messengermanager.h (the platform-neutral declaration fe.h includes).

#include "fe/online/xbox2/messengermanager.h"

#include "be/bestates/bestate_manager.h"
#include "be/bestates/sidekick/bestate_sidekick.h"
#include "net/net.h"
#include "net/xbox2/netutil.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton.
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

MessengerManager::MessengerManager()
{
}

MessengerManager::~MessengerManager()
{
}

/// No gamer cards on PC: the menu item is not added.
void MessengerManager::ShowMenuItem_GamerTag()
{
}

void MessengerManager::SendFriendRequest(Sk8::Net::PlatformData platData)
{
    XCORE_PRINT("FE", "[Messenger] SendFriendRequest(): no Xbox Guide on PC\n");
}

void MessengerManager::SendGameInvite(Sk8::Net::PlatformData *platData, const char *userName)
{
    XCORE_PRINT("FE", "[Messenger] SendGameInvite(): no Xbox Guide on PC\n");
}

void MessengerManager::SendTextMessage(Sk8::Net::PlatformData *platData)
{
    XCORE_PRINT("FE", "[Messenger] SendTextMessage(): no Xbox Guide on PC\n");
}

void MessengerManager::ViewGamerTag(Sk8::Net::PlatformData platData)
{
    XCORE_PRINT("FE", "[Messenger] ViewGamerTag(): no Xbox Guide on PC\n");
}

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
