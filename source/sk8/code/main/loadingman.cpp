// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LoadingMan: pushing, pulling and clearing the loading state stack (functions on their PDB lines).

#include "loadingman.h"

namespace Sk8 {

/// \brief Constructs the manager with an empty stack: nothing is loading.
// 0x82C03D10
LoadingMan::LoadingMan() : mLoading(false)
{
}

/// \brief Pushes a loading state on top of the stack, making it the owner; loading is now pending.
// 0x82C107D8
void LoadingMan::Push(eLoadingState state)
{
    EA::Thread::AutoSpinLock lock(mMutex);
    XCORE_ASSERT(mStack.size() < mStack.capacity() - 1);
    mStack.push_back(state);
    mLoading = (mStack.size() > 0);
}

/// \brief Empties the stack down to kLOADING_STATE_INIT (pushed again under the held lock).
// 0x82C108D8
void LoadingMan::Clear()
{
    EA::Thread::AutoSpinLock lock(mMutex);
    mStack.clear();
    Push(kLOADING_STATE_INIT);
}

/// \brief Removes every entry of a loading state from the stack; loading stays pending while any is left.
// 0x82C09110
void LoadingMan::Pull(eLoadingState state)
{
    EA::Thread::AutoSpinLock lock(mMutex);
    mStack.erase(eastl::remove(mStack.begin(), mStack.end(), state), mStack.end());
    mLoading = (mStack.size() > 0);
}

} // namespace Sk8
