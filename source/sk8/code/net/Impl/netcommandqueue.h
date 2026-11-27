// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::CommandQueue: one remote player's queue of received commands, one entry per
/// simulation frame, stamped with its arrival time.

#ifndef NET_IMPL_NETCOMMANDQUEUE_H
#define NET_IMPL_NETCOMMANDQUEUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "NetPtr.h"
#include "Command/Command.h"
#include "EASTL/deque.h"
#include "EASTL/fixed_vector.h"

namespace Sk8 {
namespace Net {

/// The commands received for one player, frame by frame, until the simulation consumes them.
class CommandQueue : public PtrBase
{
public:
    /// One frame's commands and the CPU cycle count when they were added.
    struct CommandInfo
    {
        unsigned int frame;
        unsigned __int64 timeStamp;
        eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> commands;
    };

    typedef eastl::deque<CommandQueue::CommandInfo,eastl::allocator,4> CommandInfoQueue;
private:
    eastl::deque<CommandQueue::CommandInfo,eastl::allocator,4> mQueue;
    bool mRemove;

public:
    // 0x82CE9AD0
    CommandQueue()
    : mRemove(false)
    {
    }

    // 0x82CD7CF0
    unsigned int GetSize() const
    {
        return mQueue.size();
    }

    bool GetCommands(unsigned int frame, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands) const;

    void ClearCommands(unsigned int frame);

    void AddCommands(unsigned int frame, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands);

    float GetCommandLatency() const;

    void OnRemove(unsigned int frame);

    // 0x82CCE818
    bool CanBeRemoved() const
    {
        return mQueue.empty() && mRemove;
    }

    // 0x82CC1848
    bool IsQueuedForRemoval() const
    {
        return mRemove;
    }
};

} // namespace Net
} // namespace Sk8

#endif // NET_IMPL_NETCOMMANDQUEUE_H
