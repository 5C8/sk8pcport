// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MessengerManager: the Xbox 360 part of the messenger manager.

#ifndef FE_ONLINE_XBOX2_MESSENGERMANAGER_H
#define FE_ONLINE_XBOX2_MESSENGERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/online/common/messengermanager.h"

namespace Sk8 {
namespace FE {

/// Xbox 360 messenger manager: the platform part of MessengerManagerBase (join confirmation, friend request,
/// game invite, text message, view gamer tag and the gamer tag menu item).
class MessengerManager : public MessengerManagerBase
{
public:
    MessengerManager();

    virtual ~MessengerManager();

private:
    virtual void JoinConfirm(const char *name);

    virtual void SendFriendRequest(Sk8::Net::PlatformData platData);

    virtual void SendGameInvite(Sk8::Net::PlatformData *platData, const char *userName);

    virtual void SendTextMessage(Sk8::Net::PlatformData *platData);

    virtual void ViewGamerTag(Sk8::Net::PlatformData platData);

    virtual void ShowMenuItem_GamerTag();
};

} // namespace FE
} // namespace Sk8

#endif // FE_ONLINE_XBOX2_MESSENGERMANAGER_H
