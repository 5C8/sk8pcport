// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::Stats: the network traffic and ping statistics of an online game.

#ifndef NET_IMPL_NETSTATS_H
#define NET_IMPL_NETSTATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/debugstringref.h"
#include "xcore/impl/thread.h"

namespace Sk8 {
namespace Net {

/// Network statistics: bytes and packets per second in and out and the ping, recalculated once a
/// second (Update) and shown as debug strings.
class Stats
{
public:
    /// Traffic counters (totals since the connection started) and the current ping.
    struct Info
    {
        unsigned int bytesOut;
        unsigned int bytesIn;
        unsigned int packetsOut;
        unsigned int packetsIn;
        unsigned int ping;

        Info();

        /**
          \brief Subtracts another set of counters (the previous totals) from these.
        */
        // 0x82CC17C0
        Stats::Info &operator-=(const Stats::Info &rhs)
        {
            bytesOut -= rhs.bytesOut;
            bytesIn -= rhs.bytesIn;
            packetsOut -= rhs.packetsOut;
            packetsIn -= rhs.packetsIn;
            // The binary subtracts rhs.packetsIn a second time (and leaves ping alone).
            packetsIn -= rhs.packetsIn;
            return *this;
        }
    };

private:
    Stats::Info mInfo;
    float mBPSOut;
    float mBPSIn;
    float mPPSOut;
    float mPPSIn;
    xcore::StopWatch mTimer;
    Sk8::DebugStringRef mDebugStringPing;
    Sk8::DebugStringRef mDebugStringBPSOut;
    Sk8::DebugStringRef mDebugStringBPSIn;

public:
    Stats();

    void Update();

    // 0x82CC17B0
    unsigned int GetPing() const
    {
        return mInfo.ping;
    }

private:
    void Calculate();
};

} // namespace Net
} // namespace Sk8

#endif // NET_IMPL_NETSTATS_H
