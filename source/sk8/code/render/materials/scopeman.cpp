// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ScopeMan and cEffectList: effect lists of instance scopes built from pegasus materials, attribulator
/// material_model collections and effect names, and the binding of a pegasus material's textures to a scope.

#include "scopeman.h"

#include "EASTL/list.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xcontainer_common.h"
#include "attribsys/runtime/attribsys.h"
#include "be/be_unlockables.h"
#include "presentation/visualdirector/vddata.h"
#include "render/jpeg.h"
#include "render/lighting/lightman.h"
#include "render/renderreflecttypes.h"
#include "rw/math/vpu/matrix44.h"
#include "xcore/containers/xhash_map.h"
#include "assets/gameassetmanager.h"
#include "generated/attribsys/classes/material_model.h"
#include "materialman/materialman.h"
#include "pegasus/rmaterialdata.h"
#include "receffects/effectman.h"
#include "render/renderman.h"
#include "renderengine/texture.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scope/scope.h"
#include "scope/scopetemplates.h"

/// Effect (and technique) name used where a material names none.
static const char defaultEffectName[8] = "default";
/// Pixel shader parameter of the lightmap channel selector (LightMapDot).
static Util::PooledString szmonoLightmap_Dot("monoLightmap_Dot");

// Attribute keys of the material_model classes.
static const unsigned __int64 nameKey = Attrib::StringToKey("name");
static const unsigned __int64 guidKey = Attrib::StringToKey("GUID");
static const unsigned __int64 techKey = Attrib::StringToKey("technique");
static const unsigned int shadowTexture_CSM0_hash = eastl::hash<const char *>()("shadowTexture_CSM0");

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;





/**
  \brief Finds the material_model collection of an attribute material name, falling back to the "default"
         collection when there is none of that name.
  \param attrMaterialName  Attribute material name: a 6-character prefix, then the material name.
  \param classKey          Receives the material_model class key.
  \param matKey            Receives the collection key.
*/
// 0x82EEA320
void ScopeMan::GetAttribulatorKeyFromAttrMaterialName(const char *attrMaterialName, unsigned __int64 &classKey, unsigned __int64 &matKey)
{
#line 31
    XCORE_ASSERT(attrMaterialName);

    // The collection is named by what follows the prefix.
    const char *materialName = attrMaterialName + 6;
#line 48
    XCORE_ASSERT(materialName);
    XCORE_ASSERT(strlen(materialName) > 1);

    classKey = Attrib::StringToKey("material_model");
    matKey = Attrib::StringToKey(materialName);

    Attrib::Instance MaterialInstance(Attrib::RefSpec(classKey, matKey), 0);
    if (!MaterialInstance.IsValid())
    {
        matKey = Attrib::StringToKey("default");

        Attrib::Instance DefaultMaterialInstance(Attrib::RefSpec(classKey, matKey), 0);
#line 61
        XCORE_ASSERT(DefaultMaterialInstance.IsValid());
    }
}

/**
  \brief Creates an instance scope of an effect.
  \param effectName  Effect name.
  \return            The new instance scope.
*/
// 0x82EEA500
cInstanceScope *ScopeMan::CreateScopeFromEffectName(const char *effectName)
{
    return mMaterialManager.Create(effectName);
}

/**
  \brief Creates the effect list of a pegasus material (named by its channel 1) and binds the material's
         textures to every effect of it.
  \param mat  The pegasus material.
  \return     The new effect list.
*/
// 0x82F44998
cEffectList *ScopeMan::CreateEffectListFromPegasusMaterial(pegasus::tRMaterial *mat)
{
#line 76
    PROFILE_FUNCTION();

    cEffectList *effectList = CreateEffectListFromMaterialName(static_cast<const char *>(mat->m_pChannels[1].m_StreamName.Pointer));
    effectList->AddPegasusMaterialToEffectList(mat);
    return effectList;
}

/**
  \brief Creates the effect list of an attribute material: one instance scope per technique of its
         material_model collection, created for the technique's effect with the collection as material key,
         stored under the technique's name. The effect's draw order comes from the technique's draw order GUID.
  \param attrMaterialName  Attribute material name, or NULL for an empty list.
  \return                  The new effect list.
*/
// 0x82F432D0
cEffectList *ScopeMan::CreateEffectListFromMaterialName(const char *attrMaterialName)
{
    unsigned __int64 matKey;
    unsigned __int64 classKey;
    cAttribMaterialKey attrMatKey;
    cEffectList *effectList = new cEffectList;

    if (attrMaterialName != NULL)
    {
#line 125
        XCORE_PRINT("Materials", "Looking for attrib Material name: %s\n", attrMaterialName);
        GetAttribulatorKeyFromAttrMaterialName(attrMaterialName, classKey, matKey);
        attrMatKey = cAttribMaterialKey(classKey, matKey);

        Attrib::Instance instance(Attrib::RefSpec(classKey, matKey), 0);
        if (instance.IsValid())
        {
            Attrib::Attribute techniqueAttrib = instance.Get(techKey);
            const int techniqueCount = techniqueAttrib.GetLength();

            for (int techniqueIndex = 0; techniqueIndex < techniqueCount; ++techniqueIndex)
            {
                const char *effectName = defaultEffectName;
                const char *techniqueName = defaultEffectName;
                const Sk8::Render::tTechniqueData data = techniqueAttrib.Get<Sk8::Render::tTechniqueData>(techniqueIndex);

                if (data.effectName != NULL)
                    effectName = data.effectName;

                Attrib::RefSpec TechRefSpec = data.technique;
                Attrib::Instance TechInstance(TechRefSpec, 0);
                Attrib::Attribute techNameAttrib = TechInstance.Get(nameKey);
                const char *techName = techNameAttrib.Get<const char *>(0);
                if (techName != NULL)
                    techniqueName = techName;

#line 155
                XCORE_PRINT("Materials", "Binding technique : %s to effect name: %s\n", techniqueName, effectName);

                Attrib::RefSpec MaterialRefSpec = data.drawOrder;
                Attrib::Instance PassInstance(MaterialRefSpec, 0);
                Attrib::Attribute drawOrderGUIDAttrib = PassInstance.Get(guidKey);
                const int drawOrderGUID = drawOrderGUIDAttrib.Get<int>(0);

                cInstanceScope *scope = mMaterialManager.Create(effectName, attrMatKey);

                // The first material of an effect sets its draw order: the effect's own sort key plus
                // 1000 per draw order GUID.
                if (scope->GetEffectScope()->GetDrawOrderGUID() == -1)
                {
                    const int effectSortKey = scope->GetEffectScope()->GetEffectResolver()->GetSortKey();
                    scope->GetEffectScope()->SetDrawOrderGUID(effectSortKey + 1000 * drawOrderGUID);
                }

                const int effectSortKey = scope->GetEffectScope()->GetEffectSortKey();
                const int passCount = scope->GetEffectScope()->GetCurrentTechnique().GetPassCount();
                scope->PackInstanceSortKey(drawOrderGUID, effectSortKey, passCount, scope->GetMaterialScope()->GetMaterialSortKey());
                effectList->SetEffectPair(techniqueName, scope);
            }
        }
    }

    return effectList;
}

/**
  \brief Creates the material scopes of every material_model collection: one per technique, for the
         technique's effect.
*/
// 0x82F0F440
void ScopeMan::CreateAllMaterialsFromAttribulator()
{
    eastl::vector<unsigned __int64> materialKeys;

    AttribSysUtils::GetCollections(Attrib::Gen::material_model::ClassKey(), materialKeys);

    const unsigned int materialCount = materialKeys.size();
    for (unsigned int materialIndex = 0; materialIndex < materialCount; ++materialIndex)
    {
        const unsigned __int64 materialKey = materialKeys[materialIndex];
        cAttribMaterialKey attrMatKey(Attrib::Gen::material_model::ClassKey(), materialKey);
        Attrib::Instance instance(Attrib::RefSpec(Attrib::Gen::material_model::ClassKey(), materialKey), 0);

        if (instance.IsValid())
        {
            Attrib::Attribute techniqueAttrib = instance.Get(techKey);
            const int techniqueCount = techniqueAttrib.GetLength();

            for (int techniqueIndex = 0; techniqueIndex < techniqueCount; ++techniqueIndex)
            {
                const char *effectName = defaultEffectName;
                const Sk8::Render::tTechniqueData data = techniqueAttrib.Get<Sk8::Render::tTechniqueData>(techniqueIndex);

                if (data.effectName != NULL)
                    effectName = data.effectName;

                mMaterialManager.CreateMaterialScope(effectName, attrMatKey);
            }
        }
    }
}

/**
  \brief Creates an effect list with one instance scope per effect name, stored under that name.
  \param effectName  The effect names.
  \param nCount      Number of effect names.
  \return            The new effect list.
*/
// 0x82F437F8
cEffectList *ScopeMan::CreateEffectListFromEffectName(const char **effectName, int nCount)
{
    cEffectList *effectList = new cEffectList;

    for (int i = 0; i < nCount; ++i)
        effectList->SetEffectPair(effectName[i], mMaterialManager.Create(effectName[i]));

    return effectList;
}

/**
  \brief Adds an effect's instance scope under its name; the first one added becomes the current effect.
  \param name   Effect (technique) name.
  \param scope  The effect's instance scope.
*/
// 0x82F42600
void cEffectList::SetEffectPair(const char *name, cInstanceScope *scope)
{
    tEffectPair effectPair;

    effectPair.scope = scope;
    effectPair.vpstate = NULL;
    mEffects.insert(eastl::pair<Util::PooledString, tEffectPair>(Util::PooledString(name), effectPair));

    if (mCurrentEffect.scope == NULL)
        mCurrentEffect = effectPair;
}

/**
  \brief Selects the effect of a name, or the default effect when the list has none of that name.
  \param effect_hash  Pooled effect name.
*/
// 0x82F35EF0
void cEffectList::SetCurrentEffect(const Util::PooledString &effect_hash)
{
    tEffectIterator effect_iter = mEffects.find(effect_hash);

    if (effect_iter == mEffects.end())
        effect_iter = mEffects.find(Sk8::Render::RenderMan::GetDefaultEffectHash());

    mCurrentEffect = effect_iter->second;
}

/**
  \brief Binds a pegasus material's channels (from channel 2 on) to a scope's pixel shader parameters: a
         lightmap channel ("li...") selects its colour channel through monoLightmap_Dot, and every channel's
         texture goes to the parameter of its shader input name (the missing texture where it has none).
  \param mat    The pegasus material.
  \param scope  The instance scope.
*/
// 0x82F1F2E0
void cEffectList::AddPegasusMaterialToScope(pegasus::tRMaterial *mat, cInstanceScope *scope)
{
    // Channels 0 and 1 are not textures (channel 1 names the material).
    pegasus::tRMaterial::tChannel *channel = &mat->m_pChannels[2];

    for (unsigned int channelIndex = 2; channelIndex < mat->m_uiNumChannels; ++channelIndex, ++channel)
    {
        const char *shaderInput = reinterpret_cast<const char *>(channel->m_ShaderInput.Pointer);

        if (shaderInput[0] == 'l' && shaderInput[1] == 'i')
        {
            const unsigned int imageChannel = channel->m_uiImageChannel & 3;

            // Dot product weights that pick the lightmap's R, G or B channel, or a grey average.
            static rw::math::vpu::Vector4 LightMapDot[4] =
            {
                rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, 0.0f),
                rw::math::vpu::Vector4(0.0f, 1.0f, 0.0f, 0.0f),
                rw::math::vpu::Vector4(0.0f, 0.0f, 1.0f, 0.0f),
                rw::math::vpu::Vector4(0.33f, 0.34f, 0.33f, 0.0f),
            };

            scope->SetParamPointer<rw::math::vpu::Vector4>(gPixelParam, szmonoLightmap_Dot, &LightMapDot[imageChannel], 1);
        }

        if (channel->m_pStream == NULL)
        {
            // The asset data of a texture asset starts with the texture pointer.
            renderengine::Texture *missingTexture = *TheGameAssetManager::Get().GetRegistryAsset(Sk8::Render::GfxMan->GetMissingTexture())->AssetObject<renderengine::Texture *>();
            scope->SetParamPointer<renderengine::Texture *>(gPixelParam, shaderInput, reinterpret_cast<renderengine::Texture *const *>(missingTexture), 1);
        }
        else
        {
            scope->SetParamPointer<renderengine::Texture *>(gPixelParam, shaderInput, reinterpret_cast<renderengine::Texture *const *>(channel->m_pStream), 1);
        }
    }
}

/**
  \brief Binds a pegasus material's textures to the instance scope of every effect of the list.
  \param mat  The pegasus material.
*/
// 0x82F1F788
void cEffectList::AddPegasusMaterialToEffectList(pegasus::tRMaterial *mat)
{
    for (tEffectIterator it = mEffects.begin(), itEnd = mEffects.end(); it != itEnd; ++it)
        AddPegasusMaterialToScope(mat, it->second.scope);
}
