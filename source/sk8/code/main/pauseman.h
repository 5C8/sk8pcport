// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PauseMan: the stack of pause states (front end, replay, NIS, ...) and the pause flags its top state sets.

#ifndef MAIN_PAUSEMAN_H
#define MAIN_PAUSEMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"    // ePauseFlag, ePauseState
#include "EASTL/fixed_vector.h"
#include "eathread/eathread_spinlock.h"
#include "xcore/impl/assert.h"
#include "scaffold/util/singletonholder.h"
namespace Sk8 {

/// The game's pause manager: a stack of pause states whose top state owns the pause. The owner's
/// entry in a flag table sets mFlags, the kPAUSE_FLAG_* systems it pauses; mMask holds the flags
/// that are not ignored. Every access takes the spin lock.
class PauseMan
{
    typedef eastl::fixed_vector<enum ePauseState,44,0,eastl::allocator> PauseStateStack;
    mutable EA::Thread::SpinLock mMutex;
    eastl::fixed_vector<enum ePauseState,44,0,eastl::allocator> mStack;
    unsigned int mFlags;
    unsigned int mMask;

public:
    PauseMan();

    // 0x82C02D38
    ~PauseMan()
    {
    }

    void Push(ePauseState state);

    void Clear();

    void Pull(ePauseState state);

    /**
      \brief Ignores pause flags: IsPaused is false for them whatever the owner pauses.
      \param flag  The kPAUSE_FLAG_* bits to ignore.
    */
    // 0x82CCE120
    void SetIgnore(ePauseFlag flag)
    {
        EA::Thread::AutoSpinLock lock(mMutex);
        mMask &= ~flag;
    }

    /**
      \brief Stops ignoring pause flags (see SetIgnore).
      \param flag  The kPAUSE_FLAG_* bits.
    */
    // 0x82C333B8
    void ClearIgnore(ePauseFlag flag)
    {
        EA::Thread::AutoSpinLock lock(mMutex);
        mMask |= flag;
    }

    /// The pause state on top of the stack, which owns the pause.
    // 0x83836720
    ePauseState GetOwner() const
    {
        EA::Thread::AutoSpinLock lock(mMutex);
        XCORE_ASSERT(!mStack.empty());
        return mStack.back();
    }

    /// Whether the owner pauses one of the flag bits and it is not ignored.
    // 0x828CD8D8
    bool IsPaused(ePauseFlag flag) const
    {
        EA::Thread::AutoSpinLock lock(mMutex);
        return (mFlags & mMask & flag) != 0;
    }

    /// Whether none of the flag bits is paused (the opposite of IsPaused).
    // 0x82C33418
    bool IsActive(ePauseFlag flag) const
    {
        EA::Thread::AutoSpinLock lock(mMutex);
        return (mFlags & mMask & flag) == 0;
    }

    bool IsIgnored(ePauseFlag flag) const;

    void DebugRender();
};
typedef SingletonHolder<PauseMan, DynamicMemorySingletonTypeTraits<PauseMan> > ThePauseMan;    ///< The pause manager singleton (sName "Sk8::ThePauseMan").
extern const char *kPauseStateNames[kPAUSE_STATE_NUM];

} // namespace Sk8

#endif // MAIN_PAUSEMAN_H
