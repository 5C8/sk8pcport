// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::DevNetwork: the development loopback network with an artificial command lag.

#include "netdevnetwork.h"

#include "rw/core/timer/stopwatch.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Net {

/**
  \brief Makes the loopback network.
  \param commandLag  How long sent commands are held back, in seconds.
*/
// 0x82CE9CD0
DevNetwork::DevNetwork(float commandLag)
: mMinTime(static_cast<__int64>(rw::core::timer::Stopwatch::GetCPUCyclesPerUnit(rw::core::timer::Stopwatch::UnitsSeconds) * commandLag))
, mDebugString("Dev Net: ")
{
    mDebugString.SetValue(commandLag * 1000.0f, 1, "ms");
}

/**
  \brief Queues a frame's commands with the current CPU cycle count.
  \param formal    The frame (unused: commands come back in the order they were sent).
  \param commands  The frame's commands.
  \return          Always true.
*/
// 0x82CFC828
bool DevNetwork::SendCommands(unsigned int formal, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands)
{
    mCommands.push_back(eastl::make_pair(commands, rw::core::timer::Stopwatch::GetCPUCycle()));
    return true;
}

/**
  \brief Hands back the oldest sent commands once their lag has passed.
  \param frame         The simulation frame (unused).
  \param commands      Receives the commands (replaced).
  \param visualUpdate  Unused.
  \return              True if commands were available.
*/
// 0x82CFB548
bool DevNetwork::GetCommands(unsigned int frame, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands, bool visualUpdate)
{
    if (HasUpdate())
    {
        commands = mCommands.front().first;
        return true;
    }

    return false;
}

/**
  \brief Drops the oldest sent commands after the simulation consumed them.
  \param frame  The simulated frame (unused).
*/
// 0x82CE9E30
void DevNetwork::OnSimulate(unsigned int frame)
{
#line 47
    XCORE_ASSERT(!mCommands.empty());
    mCommands.pop_front();
}

/**
  \brief Drops every queued command.
*/
// 0x82CE9EF8
void DevNetwork::OnReset()
{
    mCommands.clear();
}

/**
  \brief Whether the oldest sent commands have waited at least the command lag.
  \return  True if GetCommands has commands to hand back.
*/
// 0x82CD7F80
bool DevNetwork::HasUpdate() const
{
    if (!mCommands.empty())
    {
        const unsigned __int64 now = rw::core::timer::Stopwatch::GetCPUCycle();
        return (now - mCommands.front().second) >= mMinTime;
    }

    return false;
}

} // namespace Net
} // namespace Sk8
