// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::PresenceStack: the stack of rich presence requests of the game.

#ifndef NET_NETPRESENCESTACK_H
#define NET_NETPRESENCESTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "net/xbox2/netpresence.h"
#include "EASTL/fixed_string.h"
#include "EASTL/fixed_vector.h"

namespace Sk8 {
namespace Net {

/// One entry of the PresenceStack (an IPresenceHandle with a reference count): SetPresence stores a NetPresence and
/// marks the handle valid, Commit sends it with the current district to the PresenceManager when it is valid and
/// reports whether it did; mName is the debug name.
class PresenceHandleImpl : public IPresenceHandle
{
    bool mValid;
    eastl::fixed_string<char,128,1,eastl::allocator> mName;
    NetPresence mPresence;

public:
    PresenceHandleImpl(const char *debugName);

private:
    virtual void SetPresence(NetPresence presence);

    virtual bool Commit(PresenceManager &manager);

    virtual const char *GetName() const;
};

/// Stack of the rich presence requests of the game (a PresenceManager and an update rate in seconds): Push adds a
/// PresenceHandleImpl, Update (every mUpdateRate seconds, or at once when the stack is dirty) drops the handles nobody
/// else holds, lists the stack when kbDebugPresenceStack is set and commits the topmost handle that has a valid
/// presence.
class PresenceStack
{
    typedef eastl::fixed_vector<Ptr<IPresenceHandle>,32,1,eastl::allocator> PresenceHandles;
    PresenceManager &mManager;
    float mUpdateRate;
    float mAccumTime;
    bool mDirty;
    eastl::fixed_vector<Ptr<IPresenceHandle>,32,1,eastl::allocator> mHandles;

public:
    PresenceStack(PresenceManager &manager, float updateRate);

    ~PresenceStack();

    void Update(float dT);

    Ptr<IPresenceHandle> Push(const char *debugName);
};

} // namespace Net
} // namespace Sk8

#endif // NET_NETPRESENCESTACK_H
