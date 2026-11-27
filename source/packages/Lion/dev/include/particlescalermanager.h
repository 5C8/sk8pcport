// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleScalerManager: block allocator of the Lion particle scalers.

#ifndef PARTICLESCALERMANAGER_H
#define PARTICLESCALERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "lionblockalloc.h"  // cLionBlockAlloc
#include "ext-include/gamestructs/ctime.h"

/// A named scale factor the game drives (cLionFX::ScalerUpdate). Not in the Skate 1 PDB (the Lion
/// library shipped without debug information): only the member the binary's code uses; its name is a
/// reconstruction. 16 bytes: the manager's pool items (AppInit 0x831D3700) and the stats manager's memory
/// counts (16 per scaler) are that size, so the rest is padding.
class cParticleScaler
{
public:
    float mScale;
    unsigned int mPad[3];

    // 0x831D36F0
    void Init()
    {
        mScale = 1.0f;
    }

    // 0x831D6360 (emitted in LionPostProEffectManager.obj)
    float GetScale() const
    {
        return mScale;
    }

    // 0x83A44300: the time is unused.
    void Update(const float aScale, const cTime &aTime)
    {
        mScale = aScale;
    }
};

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

/// Singleton that hands out the named particle scalers from a cLionBlockAlloc (AppInit 0x831D3700:
/// 16-byte items).
class cParticleScalerManager
{
    static cParticleScalerManager mSingleton;
    cLionBlockAlloc mAllocator;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *, const unsigned int);

    void AppDeInit();

    cParticleScaler *RegisterScaler(const char *);

    void UnRegisterScaler(cParticleScaler *);

    int GetScalerLimit() const;

    int GetScalerCount() const;

    // 0x82A3CAA8
    static cParticleScalerManager *GetMe()
    {
        return &cParticleScalerManager::mSingleton;
    }
};

#endif // PARTICLESCALERMANAGER_H
