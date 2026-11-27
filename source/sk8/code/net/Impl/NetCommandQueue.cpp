// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::CommandQueue: the per-player queue of received frame commands.

#include "netcommandqueue.h"

#include "rw/core/timer/stopwatch.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"
#include "EASTL/algorithm.h"
#include "EASTL/iterator.h"

namespace Sk8 {
namespace Net {

/**
  \brief Appends the commands queued for a frame, if the oldest queued entry is that frame.
  \param frame     The simulation frame.
  \param commands  Receives the frame's commands (appended).
  \return          True if the front of the queue held the frame's commands.
*/
// 0x82D00B00
bool CommandQueue::GetCommands(unsigned int frame, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands) const
{
    if (mQueue.empty())
    {
        return false;
    }

    const CommandInfo &info = mQueue.front();
    if (info.frame != frame)
    {
        return false;
    }

    eastl::copy(info.commands.begin(), info.commands.end(), eastl::back_inserter(commands));
    return true;
}

/**
  \brief Queues the player for removal. If the last queued entry is the given frame the queue is
         kept (and dumped to the log) so it can drain first; otherwise it is emptied.
  \param frame  The frame of the player's last commands.
*/
// 0x82CEA788
void CommandQueue::OnRemove(unsigned int frame)
{
    if (!mQueue.empty() && mQueue.back().frame == frame)
    {
#line 39
        XCORE_SPAM("Removing player for frame %d\n", frame);
        XCORE_SPAM("START QueueDump\n", frame);
        for (CommandInfoQueue::const_iterator it = mQueue.begin(), itEnd = mQueue.end(); it != itEnd; ++it)
        {
#line 44
            XCORE_SPAM("       frame %d\n", it->frame);
        }
        XCORE_SPAM("END QueueDump\n", frame);
    }
    else
    {
        mQueue.clear();
    }

    mRemove = true;
}

/**
  \brief Drops the oldest queued entry, which must be the given frame.
  \param frame  The frame just consumed.
*/
// 0x82CEA928
void CommandQueue::ClearCommands(unsigned int frame)
{
#line 61
    XCORE_ASSERT(!mQueue.empty() && mQueue.front().frame == frame);
    mQueue.pop_front();
}

/**
  \brief Queues a frame's commands, stamped with the current CPU cycle count. Frames must arrive
         in order, one after the other.
  \param frame     The simulation frame.
  \param commands  The frame's commands.
*/
// 0x82CFCAD0
void CommandQueue::AddCommands(unsigned int frame, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands)
{
#line 69
    XCORE_ASSERT(!mRemove);
    if (!mQueue.empty())
    {
#line 72
        XCORE_ASSERT_MSG(frame == mQueue.back().frame + 1, "Added bad frame %d, last frame was %d\n", frame, mQueue.back().frame);
    }

    CommandInfo info = { frame, rw::core::timer::Stopwatch::GetCPUCycle(), commands };
    mQueue.push_back(info);
}

/**
  \brief How long the oldest queued commands have been waiting.
  \return  The age of the front entry, in seconds.
*/
// 0x82CD8468
float CommandQueue::GetCommandLatency() const
{
#line 83
    XCORE_ASSERT(!mQueue.empty());
    static const float mulitplier = 1.0f / rw::core::timer::Stopwatch::GetCPUCyclesPerUnit(rw::core::timer::Stopwatch::UnitsSeconds);
    return (rw::core::timer::Stopwatch::GetCPUCycle() - mQueue.front().timeStamp) * mulitplier;
}

} // namespace Net
} // namespace Sk8
