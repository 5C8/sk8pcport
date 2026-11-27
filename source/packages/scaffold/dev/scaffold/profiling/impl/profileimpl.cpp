// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Profile::Manager's frame handling: starting and ending a frame of the calling thread's event
/// queue and handing the finished frame to an analyzer.

#include "profileimpl.h"

#include "queue.h"
#if defined(EA_PLATFORM_XENON)
#include "scaffold/profiling/impl/Xenon/counter.h"
#else
#include "scaffold/profiling/impl/PC/counter.h"
#endif
#include "xcore/impl/memory.h"

namespace Profile {

/**
  \brief Starts a frame of the calling thread: empties its current event buffer.
*/
// 0x83742CF0
void Manager::BeginFrame()
{
    GetCurrentQueue().BeginFrame();
}

/**
  \brief Ends the calling thread's frame (swaps its event buffers) and hands the frame's events
         to the analyzer.
  \param analyzer  Receives the queue (Analyze); NULL: none.
*/
// 0x83742DA0
void Manager::EndFrame(Analyzer *analyzer)
{
    GetCurrentQueue().EndFrame();
    if (analyzer != NULL)
        analyzer->Analyze(GetCurrentQueue());
}

} // namespace Profile
