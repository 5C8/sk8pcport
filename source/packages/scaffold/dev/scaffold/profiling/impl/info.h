// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Profile::Info, the per-channel profile counts of a scope (differences of Counter samples).

#ifndef SCAFFOLD_PROFILING_IMPL_INFO_H
#define SCAFFOLD_PROFILING_IMPL_INFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "profileimpl.h"
#if defined(EA_PLATFORM_XENON)
#include "scaffold/profiling/impl/Xenon/counter.h"
#else
#include "scaffold/profiling/impl/PC/counter.h"
#endif

#include <string.h>

namespace D3DXShader {

/// A function-local type of D3DXShader::CParse::GetComponentType (the XDK's D3DX shader compiler);
/// the generator put it here for its name. Unused.
struct INFO
{
    unsigned int Bits;
    unsigned long Flags;
};

} // namespace D3DXShader

namespace Profile {

/**
  \brief The difference of two samples of a counter channel.
  \param start  The earlier sample.
  \param end    The later sample.
  \return       end - start; unsigned, so a counter that wrapped around still gives the right count.
*/
// 0x82BE9870
inline unsigned int CalcDiff(unsigned int start, unsigned int end)
{
    // Both branches compute the same value; the binary keeps the unused compare of end with start.
    if (end >= start)
    {
        return end - start;
    }

    return (0xFFFFFFFF - start) + end + 1;
}

/// The profile counts of a scope, per Channel: the difference of the Counter samples taken on
/// entering and leaving it, or a sum of such differences.
class Info
{
public:
    // 0x82BE9880
    Info()
    {
        memset(mChannels, 0, sizeof(mChannels));
    }

    /**
      \brief The counts between two samples.
      \param start  The sample taken on entering the scope.
      \param end    The sample taken on leaving it.
    */
    // 0x82BE98A8
    Info(const Counter &start, const Counter &end)
    {
        for (int channel = 0; channel < Channel_Count; ++channel)
        {
            mChannels[channel] = CalcDiff(start.GetChannel(Channel(channel)), end.GetChannel(Channel(channel)));
        }
    }

    // 0x82BF2E90
    Info(const Info &src)
    {
        *this = src;
    }

    unsigned int GetChannel(Channel channel) const { return mChannels[channel]; }  // 0x82BE9948

    /// The ticks as seconds (the time base frequency is the ticks per second).
    // 0x82BE9958
    float GetTime() const
    {
        return static_cast<float>(mChannels[Channel_Ticks]) / static_cast<float>(Counter::GetFrequency());
    }

    // 0x82BE99A0
    Info &operator+=(const Info &rhs)
    {
        for (int channel = 0; channel < Channel_Count; ++channel)
        {
            mChannels[channel] += rhs.mChannels[channel];
        }

        return *this;
    }

    Info &operator-=(const Info &);

    // 0x82BE9A20
    Info &operator=(const Info &rhs)
    {
        if (&rhs != this)
        {
            memcpy(mChannels, rhs.mChannels, sizeof(mChannels));
        }

        return *this;
    }

private:
    unsigned int mChannels[6];
};

} // namespace Profile

#endif // SCAFFOLD_PROFILING_IMPL_INFO_H
