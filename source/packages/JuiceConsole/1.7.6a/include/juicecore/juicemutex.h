// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMutex: the lock Juice uses around its shared buffers.

#ifndef JUICECORE_JUICEMUTEX_H
#define JUICECORE_JUICEMUTEX_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Juice {

/// A critical section kept in mBuf behind a word that is nonzero until Create (and again after
/// Destroy), so that using the lock outside that window breaks into the debugger.
class JuiceMutex
{
    char mBuf[32];
    bool mIsLocked;

public:
    JuiceMutex();

    void Create();

    void Destroy();

    void Lock();

    void Unlock();
};

} // namespace Juice

#endif // JUICECORE_JUICEMUTEX_H
