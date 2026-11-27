// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::Stats: reads the game connection's traffic counters and ping and turns them into
/// per-second rates once a second.

#include "netstats.h"

#include "net/NetUtil.h"
#include "rw/core/timer/detail/inlines.h"
#include "rw/math/fpu/scalar.h"

#include <winnt.h>
#include <xtl.h>

/// The shortest interval the rates are divided by, in seconds (avoids a division by zero).
#define NET_STATS_MIN_ELAPSED_TIME 0.0001f
/// Bytes to kilobits (8 / 1024).
#define NET_STATS_BYTES_TO_KBITS 0.0078125f

namespace Sk8 {
namespace Net {

/**
  \brief Reads the current totals and ping from the game's connection (all zero when there is no
         game or no connection).
*/
// 0x82CC1AF8
Stats::Info::Info()
    : bytesOut(0),
      bytesIn(0),
      packetsOut(0),
      packetsIn(0),
      ping(0)
{
    Fesl::GameManagerGame *game = GetGame();
    if (game != NULL)
    {
        const Fesl::GameManagerConnectionInfo *connectionInfo = game->GetConnectionInfo();
        if (connectionInfo != NULL)
        {
            bytesOut = connectionInfo->GetBytesSent();
            bytesIn = connectionInfo->GetBytesReceived();
            // As in the binary: the packet counters are crossed (packets in from the sent count).
            packetsIn = connectionInfo->GetNumPacketsSent();
            packetsOut = connectionInfo->GetNumPacketsReceived();
            ping = connectionInfo->GetPing();
        }
    }
}

/**
  \brief Takes the current totals as the base and starts the one-second timer.
*/
// 0x82CCE958
Stats::Stats()
    : mInfo(),
      mBPSOut(0.0f),
      mBPSIn(0.0f),
      mPPSOut(0.0f),
      mPPSIn(0.0f),
      mTimer(rw::core::timer::Stopwatch::UnitsSeconds),
      mDebugStringPing("Ping:"),
      mDebugStringBPSOut("Bandwidth Out:"),
      mDebugStringBPSIn("Bandwidth In:")
{
    mTimer.Start();
}

/**
  \brief Recalculates the rates once a second.
*/
// 0x82CCEA58
void Stats::Update()
{
    if (mTimer.GetElapsedTimeFloat() >= 1.0f)
    {
        Calculate();
        mTimer.Restart();
    }
}

/**
  \brief Computes the rates since the last calculation from the change in the totals, takes the
         current totals as the new base and updates the debug strings.
*/
// 0x82CC1C38
void Stats::Calculate()
{
    const float elapsedTime = mTimer.GetElapsedTimeFloat();
    const float rateScale = 1.0f / rw::math::Max(elapsedTime, NET_STATS_MIN_ELAPSED_TIME);

    Stats::Info info;
    info -= mInfo;
    // The connection is read a second time for the new base.
    mInfo = Stats::Info();

    mBPSOut = (float)info.bytesOut * rateScale;
    mBPSIn = (float)info.bytesIn * rateScale;
    mPPSOut = (float)info.packetsOut * rateScale;
    mPPSIn = (float)info.packetsIn * rateScale;

    mDebugStringPing.SetValue(info.ping, "ms");
    mDebugStringBPSOut.SetValue(mBPSOut * NET_STATS_BYTES_TO_KBITS, 2, "kbps");
    mDebugStringBPSIn.SetValue(mBPSIn * NET_STATS_BYTES_TO_KBITS, 2, "kbps");
}

} // namespace Net
} // namespace Sk8
