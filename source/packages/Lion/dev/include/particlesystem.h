// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleSystem: top-level init, shutdown and update of the Lion particle system.
/// The PDB module file list of entity_lib (which compiles particlesystem.cpp) names include/particlesystem.h;
/// the generator had put it in source/ (that copy now forwards here).

#ifndef PARTICLESYSTEM_H
#define PARTICLESYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cParticleEmitter;
class cTime;

/// Singleton that sets up and tears down the Lion particle managers (AppInit/GameInit) and updates the
/// emitters and the profiling stats each frame (Update).
class cParticleSystem
{
    static cParticleSystem mSingleton;
    unsigned int mEmitterCount;
    cParticleEmitter *mpEmitters;
    EA::Allocator::ITaggedAllocator *mpAllocator;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *apAllocator, const unsigned int aGroupCount, const unsigned int *const aEmitterCount, const unsigned int *const aStaticBucketCount, const unsigned int *const aDynBucketCount);

    void AppDeInit();

    void GameInit();

    void GameDeInit();

    void Update(const cTime &aTime, const unsigned int aWorldIndex);

    // 0x831F3BA0
    static cParticleSystem *GetMe()
    {
        return &mSingleton;
    }
};

#endif // PARTICLESYSTEM_H
