// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::Threads: threading services of the Plasma SDK (critical section, sleep, millisecond clock).

#ifndef FESL_THREADS_H
#define FESL_THREADS_H

#if defined _MSC_VER
    #pragma once
#endif

struct NetCritT;

namespace Fesl {

/// Threading services of the Plasma SDK: a critical section (Enter, TryEnter and Leave over a NetCrit)
/// and the Sleep and GetCurMillis a platform class supplies; Instance returns the one in use.
class Threads
{
    NetCritT *mCrit;

public:
    Threads();

    virtual ~Threads();

    static Threads *Instance();

    virtual void Sleep(long) = 0;

    virtual unsigned long GetCurMillis() = 0;

    virtual void Enter();

    virtual bool TryEnter();

    virtual void Leave();
};

} // namespace Fesl

#endif // FESL_THREADS_H
