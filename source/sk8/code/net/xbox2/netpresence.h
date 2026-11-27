// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::PresenceManager, the Xbox 360 rich presence of the local users (Xbox Live contexts set
/// from a presence thread).

#ifndef NET_XBOX2_NETPRESENCE_H
#define NET_XBOX2_NETPRESENCE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_list.h"
#include "eathread/eathread_spinlock.h"
#include "net/netinterfaces.h"  // NetPresence
#include "net/netlisteners.h"
#include "netmessages.h"        // PresenceDistrict
#include "eathread/eathread_thread.h"

namespace Sk8 {
namespace Net {

class IEventBroadcaster;
struct NetUserData;

/// The Xbox 360 rich presence of the local users: SetPresence queues each user's presence, game
/// mode and district context ids (under a spin lock); the presence thread, woken by mEvent, sets
/// them with XUserSetContext.
class PresenceManager : public DefMessengerListener
{
public:
    /// One queued presence update: the user index and its presence, game mode and district contexts.
    struct Update
    {
        int userIndex;
        int presence;
        int gameMode;
        int district;
    };

    typedef eastl::fixed_list<PresenceManager::Update,16,1,eastl::allocator> UpdateList;
private:
    EA::Thread::Thread mPresenceThread;
    EA::Thread::SpinLock mSpinLock;
    void *mEvent;
    eastl::fixed_list<PresenceManager::Update,16,1,eastl::allocator> mUpdates;

public:
    PresenceManager(IEventBroadcaster *broadcaster);

    void SetPresence(const NetPresence presence, const PresenceDistrict district);

    virtual void GetPresence(Fesl::PlasmaUser *user, NetUserData &data);

private:
    int GetGameModeContextId();

    int GetDistriceContextId(const PresenceDistrict district);

    int GetPresenceContextId(const NetPresence presence);

    static int PresenceThreadFn(void *);

    void UpdatePresence();

    void Push(const PresenceManager::Update &update);

    bool Pop(PresenceManager::Update &update);
};

bool IsUserActive(int userIndex);

} // namespace Net
} // namespace Sk8

#endif // NET_XBOX2_NETPRESENCE_H
