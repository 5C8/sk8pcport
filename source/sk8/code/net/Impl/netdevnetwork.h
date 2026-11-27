// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::DevNetwork: the local development INetwork, which hands sent commands back after a
/// fixed artificial lag.

#ifndef NET_IMPL_NETDEVNETWORK_H
#define NET_IMPL_NETDEVNETWORK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/deque.h"
#include "interfaces/inetwork.h"
#include "util/debugstringref.h"

namespace Sk8 {
namespace Net {

/// A loopback network for development: each frame's sent commands become available again once
/// the configured command lag has passed.
class DevNetwork : public Sk8::INetwork
{
    typedef eastl::pair<eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator>,unsigned __int64> Data;
    typedef eastl::deque<eastl::pair<eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator>,unsigned __int64>,eastl::allocator,4> CommandQueue;
    eastl::deque<eastl::pair<eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator>,unsigned __int64>,eastl::allocator,4> mCommands;
    unsigned __int64 mMinTime;
    Sk8::DebugStringRef mDebugString;

public:
    DevNetwork(float commandLag);

private:
    // 0x82CE9DC0
    virtual void Update()
    {
    }

    virtual bool SendCommands(unsigned int formal, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands);

    virtual bool GetCommands(unsigned int frame, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands, bool visualUpdate);

    virtual void OnSimulate(unsigned int frame);

    virtual bool HasUpdate() const;

    // 0x82CE9DC8
    virtual bool IsInSync() const
    {
        return true;
    }

    virtual void OnReset();
};

} // namespace Net
} // namespace Sk8

#endif // NET_IMPL_NETDEVNETWORK_H
