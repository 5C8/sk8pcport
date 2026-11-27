// (c) Electronic Arts. All Rights Reserved.
/// \file ParticleDefManager.cpp
/// Sk8::Particle::cParticleDefManager: loads the preloaded Lion particle effects named by the
/// "particleeffects" attribute collections and maps each eParticleDef to its effect.

#include "particledefmanager.h"

#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "assman/asset.h"
#include "generated/attribsys/classes/particleeffects.h"
#include "lionrec/lionrecmanager.h"
#include "lionrec/lionrecmaterial.h"
#include "lioneffect.h"
#include "lionparticleeffect.h"  // cLionParticleEffect
#include "particledescriptor.h"
#include "particlematerial.h"
#include "render/renderman.h"
#include "renderengine/texture2d.h"
#include "scaffold/attrib/attribsysutils.h"

namespace Sk8 {
namespace Particle {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

/// Empty maps; the effects are loaded later by InitPreloadedParticleEffects.
// 0x82E44D18
#line 23
cParticleDefManager::cParticleDefManager()
    : mbInitialized(false)
{
}

/// The preloaded effects must have been purged (PurgePreloadedParticleEffects) before this runs.
// 0x82E43CD0
#line 30
cParticleDefManager::~cParticleDefManager()
{
    // Effects still loaded would stay in the Lion manager.
    XCORE_ASSERT_MSG(mParticleKeyMap.size() == 0, "Trying to delete ParticleDEfManager before Preloaded Effects are purged");
}

/// Creates the material scope the Lion particle effects draw with.
// 0x82E3C050
#line 37
void cParticleDefManager::Init()
{
    mpScope = Sk8::Render::GfxMan->CreateScopeFromEffectName("LionREC");
}

/**
  \brief Loads every particle effect of the "particleeffects" attribute class once: for each leaf
         collection it loads "<EffectName>.lef" into the Lion manager, binds the effect's material to
         its texture asset (the missing texture when that asset is not registered) and records the
         collection key and life time under the collection's effect index.
  \param lionManager  The Lion particle manager the effects are loaded into.
*/
// 0x82E43DA8
#line 43
void cParticleDefManager::InitPreloadedParticleEffects(LionRECManager &lionManager)
{
    if (!mbInitialized)
    {
        mbInitialized = true;

        // Collection keys of every leaf "particleeffects" collection.
        eastl::vector<unsigned __int64> particleEffectKeys;
        AttribSysUtils::GetLeafCollections(Attrib::Gen::particleeffects::ClassKey(), particleEffectKeys);

        unsigned int numModels = particleEffectKeys.size();
        for (unsigned int i = 0; i < numModels; ++i)
        {
            Attrib::Gen::particleeffects particleEffectAttribs(particleEffectKeys[i], 0);

            char tempEffectName[256];
            _snprintf(tempEffectName, sizeof(tempEffectName), "%s.lef", particleEffectAttribs.EffectName());
            int lionEffectIndex = lionManager.LoadEffect(tempEffectName);

            // The material of the effect's first particle descriptor: point it at the texture asset
            // it names, or at the missing texture when that asset is not registered. The Lion
            // material handle is the LionRECMaterial the renderer created for it.
            LionRECMaterial *pMaterial = reinterpret_cast<LionRECMaterial *>(
                lionManager.GetLionEffectDefinition(lionEffectIndex)->mpParticles->mpDescriptors->mpMaterial->mMaterialHandle);

            assman::cAsset *pAsset = TheGameAssetManager::Get().GetRegistryAsset(pMaterial->mTextureAssetID);
            tGameTextureAsset *pTextureAsset;
            if (pAsset != NULL)
            {
                pTextureAsset = pAsset->AssetObject<tGameTextureAsset>();
            }
            else
            {
                pAsset = TheGameAssetManager::Get().GetRegistryAsset(Sk8::Render::GfxMan->GetMissingTexture());
                XCORE_ASSERT_MSG(pAsset != NULL, "Missing Texture is Really Missing....");
                pTextureAsset = pAsset->AssetObject<tGameTextureAsset>();
            }
            pMaterial->mpTexture2D = static_cast<renderengine::Texture2D *>(pTextureAsset->mTexture);

            eParticleDef effectDefIndex = particleEffectAttribs.effectindex();

            if (mParticleDefMap.find(particleEffectKeys[i]) != mParticleDefMap.end())
            {
                XCORE_SPAM("WARNING -- %s -- Particle effect index already defined in another attribulator page", tempEffectName);
            }

            mParticleKeyMap[effectDefIndex].mKey = particleEffectKeys[i];
            mParticleKeyMap[effectDefIndex].mLifeTime = particleEffectAttribs.life_time();
            mParticleDefMap[particleEffectKeys[i]] = lionEffectIndex;
        }
    }
}

/**
  \brief Unloads every preloaded effect from the Lion manager and empties both maps.
  \param lionManager  The Lion particle manager the effects were loaded into.
*/
// 0x82E40230
#line 96
void cParticleDefManager::PurgePreloadedParticleEffects(LionRECManager &lionManager)
{
    for (tParticleDefMap::iterator it = mParticleDefMap.begin(), itEnd = mParticleDefMap.end(); it != itEnd; ++it)
        lionManager.UnLoadEffect(it->second);

    mbInitialized = false;
    mParticleDefMap.clear();
    mParticleKeyMap.clear();
}

/// Destroys the material scope Init created.
// 0x82E3C0A8
#line 111
void cParticleDefManager::Purge()
{
    Sk8::Render::GfxMan->GetMaterialMan().Destroy(mpScope);
}

/**
  \brief Attribute collection key of a particle effect.
  \param particleDef  The effect.
  \return             Its "particleeffects" collection key, or 0 if it was not loaded.
*/
// 0x82E41A10
#line 116
unsigned __int64 cParticleDefManager::GetParticleDefKey(eParticleDef particleDef) const
{
    tParticleKeyMap::const_iterator particleKeyIter = mParticleKeyMap.find(particleDef);
    unsigned __int64 particleKey = 0;
    if (particleKeyIter != mParticleKeyMap.end())
        particleKey = particleKeyIter->second.mKey;
    return particleKey;
}

/**
  \brief Life time of a particle effect.
  \param particleDef  The effect.
  \return             Its life_time attribute, or 0 if it was not loaded.
*/
// 0x82E41A88
#line 128
float cParticleDefManager::GetParticleLifeTime(eParticleDef particleDef) const
{
    tParticleKeyMap::const_iterator particleKeyIter = mParticleKeyMap.find(particleDef);
    float lifeTime = 0.0f;
    if (particleKeyIter != mParticleKeyMap.end())
        lifeTime = particleKeyIter->second.mLifeTime;
    return lifeTime;
}

/**
  \brief Lion effect definition index of a particle effect.
  \param particleDef  The effect.
  \return             The index LionRECManager::LoadEffect returned for it, or -1 if it was not loaded.
*/
// 0x82E41B08
#line 141
int cParticleDefManager::GetEffectDefinition(eParticleDef particleDef) const
{
    unsigned __int64 effectKeyIndex = GetParticleDefKey(particleDef);
    tParticleDefMap::const_iterator particleDefIter = mParticleDefMap.find(effectKeyIndex);
    int effectDefinition = -1;
    if (particleDefIter != mParticleDefMap.end())
        effectDefinition = particleDefIter->second;
    return effectDefinition;
}

} // namespace Particle
} // namespace Sk8
