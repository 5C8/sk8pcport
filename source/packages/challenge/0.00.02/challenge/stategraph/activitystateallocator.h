// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::IActivityStateAllocator: storage of the activities' saved state blocks.

#ifndef CHALLENGE_STATEGRAPH_ACTIVITYSTATEALLOCATOR_H
#define CHALLENGE_STATEGRAPH_ACTIVITYSTATEALLOCATOR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace ChallengeRuntime {

/// Per-activity state block storage, keyed by activity key (implemented by cActivityStateManager).
class IActivityStateAllocator
{
public:
    IActivityStateAllocator()
    {
    }

    virtual ~IActivityStateAllocator()
    {
    }

    virtual unsigned char *AllocActivityStateBlock(unsigned __int64 activityKey, unsigned int size, bool persistent) = 0;

    virtual unsigned char *GetActivityStateBlock(unsigned __int64 activityKey) = 0;

    virtual void ClearActivityStateBlock(unsigned __int64 activityKey) = 0;
};

} // namespace ChallengeRuntime

#endif // CHALLENGE_STATEGRAPH_ACTIVITYSTATEALLOCATOR_H
