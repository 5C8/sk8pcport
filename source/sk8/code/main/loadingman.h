// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LoadingMan: the stack of loading states (game load, replay, NIS, ...) whose top state owns the loading screen.

#ifndef MAIN_LOADINGMAN_H
#define MAIN_LOADINGMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"    // eLoadingState
#include "EASTL/fixed_vector.h"
#include "eathread/eathread_spinlock.h"
#include "xcore/impl/assert.h"

namespace Sk8 {

/// The game's loading manager: systems push a loading state while they load and pull it when done;
/// the state on top of the stack owns the loading, and mLoading says whether any is pending. Every
/// access takes the spin lock.
class LoadingMan
{
    typedef eastl::fixed_vector<enum eLoadingState,8,0,eastl::allocator> LoadingStateStack;
    mutable EA::Thread::SpinLock mMutex;
    eastl::fixed_vector<enum eLoadingState,8,0,eastl::allocator> mStack;
    bool mLoading;

public:
    LoadingMan();

    // The members below sit on the lines of the original header (GetOwner's assert passes
    // line 47), hence the compact one-line form.
    //
    // GetOwner: the loading state on top of the stack, which owns the loading.
    // IsLoading: whether a loading state is pending.
    // Both take the spin lock, so they can be called from any thread.

    // 0x82C02D40
    ~LoadingMan() {}
    void Push(eLoadingState state);
    void Clear();
    void Pull(eLoadingState state);

    // 0x82C357E8, 0x82C358A8
    eLoadingState GetOwner() const { EA::Thread::AutoSpinLock lock(mMutex); XCORE_ASSERT(!mStack.empty()); return mStack.back(); }
    bool IsLoading() const { EA::Thread::AutoSpinLock lock(mMutex); return mLoading; }
};

} // namespace Sk8

#endif // MAIN_LOADINGMAN_H
