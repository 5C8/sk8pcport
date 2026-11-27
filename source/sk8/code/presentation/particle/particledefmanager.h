// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Particle::cParticleDefManager: the preloaded Lion particle effects by eParticleDef.

#ifndef PRESENTATION_PARTICLE_PARTICLEDEFMANAGER_H
#define PRESENTATION_PARTICLE_PARTICLEDEFMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_hash_map.h"
#include "EASTL/fixed_hash_map.h"
#include "xcore/containers/xcontainer_common.h"
#include "EASTL/list.h"
#include "rw/core/resource/resourcetarget.h"
#include "attribsys/runtime/attribsys.h"
#include "be/be_unlockables.h"
#include "presentation/visualdirector/vddata.h"
#include "render/jpeg.h"
#include "render/lighting/lightman.h"
#include "render/renderreflecttypes.h"
#include "rw/math/vpu/matrix44.h"
#include "xcore/containers/xhash_map.h"
#include "presentation/particle/particleenums.h"

class LionRECManager;
class cInstanceScope;

namespace Sk8 {
namespace Particle {

/// Loads the "particleeffects" attribute collections' Lion effects and maps each eParticleDef to
/// its collection key, life time and Lion effect definition index.
class cParticleDefManager
{
    typedef xcore::xfixed_hash_map<enum eParticleDef,tParticleDef,33,0,38,39,0,eParticleDef_hash,eastl::equal_to<enum eParticleDef>,0> tParticleKeyMap;
    typedef xcore::xhash_map<unsigned __int64,int,33,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0> tParticleDefMap;
    xcore::xfixed_hash_map<enum eParticleDef,tParticleDef,33,0,38,39,0,eParticleDef_hash,eastl::equal_to<enum eParticleDef>,0> mParticleKeyMap;
    xcore::xhash_map<unsigned __int64,int,33,0,eastl::hash<unsigned __int64>,eastl::equal_to<unsigned __int64>,0> mParticleDefMap;
    cInstanceScope *mpScope;
    bool mbInitialized;

public:
    cParticleDefManager();

    virtual ~cParticleDefManager();

    void Init();

    void Purge();

    void InitPreloadedParticleEffects(LionRECManager &lionManager);

    void PurgePreloadedParticleEffects(LionRECManager &lionManager);

    unsigned __int64 GetParticleDefKey(eParticleDef particleDef) const;

    float GetParticleLifeTime(eParticleDef particleDef) const;

    int GetEffectDefinition(eParticleDef particleDef) const;

    const cInstanceScope *GetEffectScope() const
    {
        return mpScope;
    }
};

} // namespace Particle
} // namespace Sk8

#endif // PRESENTATION_PARTICLE_PARTICLEDEFMANAGER_H
