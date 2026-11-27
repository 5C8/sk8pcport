// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cTime: time value counted in fixed-rate ticks.

#ifndef EXT_INCLUDE_GAMESTRUCTS_CTIME_H
#define EXT_INCLUDE_GAMESTRUCTS_CTIME_H

#if defined _MSC_VER
    #pragma once
#endif

/// Time value (point or duration) stored as an integer tick count, eTICKS_PER_S ticks per second.
class cTime
{
public:
    enum
    {
        eTICKS_PER_S = 3000,
    };

private:
    unsigned int mTicks;

public:
    // 0x831D7E88
    cTime(const unsigned int aTicks)
    {
        mTicks = aTicks;
    }

    // 0x831D3650: leaves the tick count unset.
    cTime()
    {
    }

    // 0x831D3658
    ~cTime()
    {
    }

    void SetTicks(const __int64, const __int64);

    // 0x831D43C0
    void BuildZero()
    {
        mTicks = 0;
    }

    // 0x831D7E90
    void SetTimeMilliSeconds(const unsigned int aMilliSeconds)
    {
        mTicks = aMilliSeconds * (eTICKS_PER_S / 1000);
    }

    // 0x831D7EA0
    void SetTimeSeconds(const float aSeconds)
    {
        mTicks = (int)(aSeconds * eTICKS_PER_S);
    }

    // 0x831EDFB8
    float GetTimeSeconds() const
    {
        return mTicks * (1.0f / eTICKS_PER_S);
    }

    // 0x831EA248
    int GetTimeMilliSeconds() const
    {
        return mTicks / (eTICKS_PER_S / 1000);
    }

    // 0x831D7EB8: this - aTime, in seconds.
    float GetTimeDiffSeconds(const cTime &aTime) const
    {
        return (int)(mTicks - aTime.mTicks) * (1.0f / eTICKS_PER_S);
    }

    int GetTimeDiff(const cTime &) const;

    // 0x831D0E48: this - aTime, in milliseconds.
    int GetTimeDiffMilliSeconds(const cTime &aTime) const
    {
        return (int)(mTicks - aTime.mTicks) / (eTICKS_PER_S / 1000);
    }

    float GetWeight(const cTime &, const cTime &) const;

    void Lerp(const cTime &, const cTime &, const float);

    // 0x831D7EE8: non-NULL when the time is not zero.
    operator void *() const
    {
        return (void *)mTicks;
    }

    cTime operator+(const cTime &) const;

    cTime &operator+=(const cTime &);

    // 0x831D7EF0
    cTime operator-(const cTime &aTime) const
    {
        return cTime(mTicks - aTime.mTicks);
    }

    cTime &operator-=(const cTime &);

    cTime operator*(const float) const;

    cTime operator*(const cTime &) const;

    cTime &operator*=(const float);

    cTime &operator*=(const cTime &);

    // 0x82A3C938
    cTime &operator=(const cTime &aTime)
    {
        mTicks = aTime.mTicks;
        return *this;
    }

    bool operator==(const cTime &) const;

    // 0x831F2FB0
    bool operator!=(const cTime &aTime) const
    {
        return mTicks != aTime.mTicks;
    }

    bool operator>(const cTime &) const;

    bool operator>=(const cTime &) const;

    // 0x83A442E8
    bool operator<(const cTime &aTime) const
    {
        return mTicks < aTime.mTicks;
    }

    bool operator<=(const cTime &) const;
};

#endif // EXT_INCLUDE_GAMESTRUCTS_CTIME_H
