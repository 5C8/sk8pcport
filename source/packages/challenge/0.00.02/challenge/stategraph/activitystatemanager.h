// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ChallengeRuntime::cActivityStateManager: owns the state blocks of the running challenge activities.

#ifndef CHALLENGE_STATEGRAPH_ACTIVITYSTATEMANAGER_H
#define CHALLENGE_STATEGRAPH_ACTIVITYSTATEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "activitystateallocator.h"
#include "EASTL/fixed_map.h"

namespace ChallengeRuntime {

struct tActivityStateBlockHeader;

/// IActivityStateAllocator that keeps up to 256 activity state blocks in a map by activity key: Alloc returns the
/// block of the key when it is large enough, otherwise frees it and allocates a new 16-byte-aligned block (memory
/// category cActivityStateManager::ActivityStateBlock) behind a tActivityStateBlockHeader; Get finds a block and
/// Clear frees it.
class cActivityStateManager : public IActivityStateAllocator
{
    typedef eastl::fixed_map<unsigned __int64,tActivityStateBlockHeader *,256,1,eastl::less<unsigned __int64>,eastl::allocator> tActivityBufferMap;
    eastl::fixed_map<unsigned __int64,tActivityStateBlockHeader *,256,1,eastl::less<unsigned __int64>,eastl::allocator> ActivityBufferMapping;

public:
    virtual unsigned char *AllocActivityStateBlock(unsigned __int64 activityKey, unsigned int size, bool persistent);

    virtual unsigned char *GetActivityStateBlock(unsigned __int64 activityKey);

    virtual void ClearActivityStateBlock(unsigned __int64 activityKey);

private:
    // Only cChallengeSystem creates and deletes the activity state manager.
    friend class cChallengeSystem;

    cActivityStateManager();

    virtual ~cActivityStateManager();
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_STATEGRAPH_ACTIVITYSTATEMANAGER_H
