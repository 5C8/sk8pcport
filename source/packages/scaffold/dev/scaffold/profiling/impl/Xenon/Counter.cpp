// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Profile::Counter for Xenon: the channel names and the per-thread performance counter setup.

#include "counter.h"

#include "scaffold/profiling/impl/profileimpl.h"

#include <pmcpb.h>
#include <pmcpbsetup.h>
#include <winnt.h>
#include <xtl.h>

namespace Profile {

unsigned int Counter::msFrequency;

} // namespace Profile

namespace {

/// Kinds of user performance counters: L1 miss cycles, load-hit-stores (what the user channel counts).
enum UserCounterType
{
    Type_L1MissCycles = 0,
    Type_LHS = 1,
    Type_Count = 2,
};

/**
  \brief The performance counter the user channel reads (counter 11 on every hardware thread).
  \param hwThread  The hardware thread.
  \return          The counter number.
*/
// 0x83733D98
int GetUserCounter(int hwThread)
{
    return 11;
}

}

namespace Profile {

/**
  \brief The display name of a profiling channel.
  \param ch  The channel.
  \return    Its name ("Unknown" for no channel).
*/
// 0x83733DA0
const char *GetChannelName(Channel ch)
{
    const char *name;
    switch (ch)
    {
        case Channel_Ticks:
            name = "Ticks";
            break;
        case Channel_Instructions:
            name = "Instructions";
            break;
        case Channel_L2Misses:
            name = "L2 Misses";
            break;
        case Channel_User:
            // The binary keeps the unused names "User" and "L1 Miss Cycles" around this one (in
            // .rdata: Ticks, L1 Miss Cycles, Load-Hit-Stores, User, L2 Misses): the original chose
            // the user channel's name by what it counts in code that compiled away.
            name = "Load-Hit-Stores";
            break;
        case Channel_Allocations:
            name = "Allocations";
            break;
        case Channel_BytesAllocated:
            name = "Bytes Allocated";
            break;
        default:
            name = "Unknown";
            break;
    }
    return name;
}

/**
  \brief Sets up the calling thread's performance counters: reads the time base frequency once,
         then routes the PB0-PB2, PMW events the channels count to the 16 counters and starts them.
*/
// 0x83733E48
void Counter::InitThread()
{
    if (Counter::msFrequency == 0)
    {
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        Counter::msFrequency = (unsigned int)frequency.QuadPart;
    }

    PMCEnable();

    PMCSetup setup;
    // The per-core event muxing: instructions committed (lanes 0, 2, 4, 6) and load-hit-stores
    // (lanes 1, 3, 5, 7) of both hardware threads.
    setup.hid7.lane01Enable = PB_PFM_BUS_LANE_0_1_XU_THREAD_1;
    setup.hid7.lane0Select = PB_DEFAULT_PFM_EVENT_T1_PPC_COMMIT;
    setup.hid7.lane1Select = PB_XU_PFM_EVENT_LOAD_MISS_LHS;
    setup.hid7.lane23Enable = PB_PFM_BUS_LANE_2_3_XU_THREAD_1;
    setup.hid7.lane2Select = PB_DEFAULT_PFM_EVENT_T1_PPC_COMMIT;
    setup.hid7.lane3Select = PB_XU_PFM_EVENT_LOAD_MISS_LHS;
    setup.hid7.lane45Enable = PB_PFM_BUS_LANE_4_5_XU_THREAD_0;
    setup.hid7.lane4Select = PB_DEFAULT_PFM_EVENT_T0_PPC_COMMIT;
    setup.hid7.lane5Select = PB_XU_PFM_EVENT_LOAD_MISS_LHS;
    setup.hid7.lane67Enable = PB_PFM_BUS_LANE_6_7_XU_THREAD_0;
    setup.hid7.lane6Select = PB_DEFAULT_PFM_EVENT_T0_PPC_COMMIT;
    setup.hid7.lane7Select = PB_XU_PFM_EVENT_LOAD_MISS_LHS;
    setup.l2control310.asQW = 0x1000000002000000ULL;
    setup.countMode = 3;
    // The bus lane each counter counts.
    setup.source[0].unit = PMCSourcePMW;
    setup.source[0].lane = 12;
    setup.source[1].unit = PMCSourcePMW;
    setup.source[1].lane = 2;
    setup.source[2].unit = PMCSourcePMW;
    setup.source[2].lane = 3;
    setup.source[3].unit = PMCSourcePMW;
    setup.source[3].lane = 4;
    setup.source[4].unit = PMCSourcePB2;
    setup.source[4].lane = 4;
    setup.source[5].unit = PMCSourcePB2;
    setup.source[5].lane = 5;
    setup.source[6].unit = PMCSourcePB2;
    setup.source[6].lane = 0;
    setup.source[7].unit = PMCSourcePB2;
    setup.source[7].lane = 1;
    setup.source[8].unit = PMCSourcePB1;
    setup.source[8].lane = 4;
    setup.source[9].unit = PMCSourcePB1;
    setup.source[9].lane = 5;
    setup.source[10].unit = PMCSourcePB1;
    setup.source[10].lane = 0;
    setup.source[11].unit = PMCSourcePB1;
    setup.source[11].lane = 1;
    setup.source[12].unit = PMCSourcePB0;
    setup.source[12].lane = 4;
    setup.source[13].unit = PMCSourcePB0;
    setup.source[13].lane = 5;
    setup.source[14].unit = PMCSourcePB0;
    setup.source[14].lane = 0;
    setup.source[15].unit = PMCSourcePB0;
    setup.source[15].lane = 1;
    PMCInstallSetup(&setup);

    PMCResetCounters();
    PMCStart();
}

} // namespace Profile
