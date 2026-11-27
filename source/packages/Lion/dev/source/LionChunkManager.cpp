// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionChunkManager: the chunk tree tools see Lion effect definitions and gropers through (navigation,
/// reordering, adding and removing parts, typed properties).
/// The Lion library shipped without debug information: this file was rebuilt from the binary (the
/// library-local types, names of statics, parameters and locals are reconstructions).

#include "lionchunkmanager.h"
#include "lioneffect.h"
#include "lioneffectmanager.h"
#include "liongeombehaviour.h"
#include "liongeomdescriptor.h"
#include "liongeomeffect.h"
#include "liongeomeffectmanager.h"
#include "liongeomparser.h"
#include "liongeomplugin.h"
#include "liongeompluginmanager.h"
#include "lionlightbehaviour.h"
#include "lionlightdescriptor.h"
#include "lionlighteffect.h"
#include "lionlighteffectmanager.h"
#include "lionlightparser.h"
#include "lionparticleeffect.h"
#include "lionparticleeffectmanager.h"
#include "lionparticleparser.h"
#include "lionpostprobehaviour.h"
#include "lionpostprodescriptor.h"
#include "lionpostproeffect.h"
#include "lionpostproeffectmanager.h"
#include "lionpostproparser.h"
#include "lionpostproplugin.h"
#include "lionpostpropluginmanager.h"
#include "lionsmallalloc.h"
#include "liontokeniser.h"
#include "particlebehaviour.h"
#include "particledescriptor.h"
#include "particlematerial.h"
#include "ext-include/common/keytable.h"
#include "ext-include/coreallocator/itaggedallocator.h"
#include "ext-include/gropers/gropers.h"

#include <stddef.h>
#include <string.h>

/// Chunk types (keys of sLionChunkTypeTable; the tools see them as the names).
enum eLionChunkType
{
    eLION_CHUNK_UNKNOWN = 0,
    eLION_CHUNK_EFFECT = 1,                     ///< cLionEffectDefinition.
    eLION_CHUNK_GEOM = 2,                       ///< cLionGeomEffect.
    eLION_CHUNK_FORCES = 3,
    eLION_CHUNK_PARTICLES = 4,                  ///< cLionParticleEffect.
    eLION_CHUNK_POSTPRO = 5,                    ///< cLionPostProEffect.
    eLION_CHUNK_LIGHTS = 6,                     ///< cLionLightEffect.
    eLION_CHUNK_TRAILS = 7,
    eLION_CHUNK_DESCRIPTOR = 8,                 ///< cParticleDescriptor.
    eLION_CHUNK_BEHAVIOUR = 9,                  ///< cParticleBehaviour.
    eLION_CHUNK_MATERIAL = 10,                  ///< cParticleMaterial.
    eLION_CHUNK_WAVEFORM_ALPHA = 11,            ///< cParticleWaveForm of a cParticleBehaviour (to _Z).
    eLION_CHUNK_WAVEFORM_RGB = 12,
    eLION_CHUNK_WAVEFORM_X = 13,
    eLION_CHUNK_WAVEFORM_Y = 14,
    eLION_CHUNK_WAVEFORM_Z = 15,
    eLION_CHUNK_EMITCURVE = 16,                 ///< cParticleEmitCurve.
    eLION_CHUNK_TRAJCURVE = 17,                 ///< cParticleTrajectoryCurve.
    eLION_CHUNK_POSTPRO_BEHAVIOUR = 18,         ///< cLionPostProBehaviour.
    eLION_CHUNK_POSTPRO_DESCRIPTOR = 19,        ///< cLionPostProDescriptor.
    eLION_CHUNK_LIGHT_BEHAVIOUR = 20,           ///< cLionLightBehaviour.
    eLION_CHUNK_LIGHT_DESCRIPTOR = 21,          ///< cLionLightDescriptor.
    eLION_CHUNK_GROPER = 22,                    ///< cGroper.
    eLION_CHUNK_GROPER_PASS = 23,               ///< cGroperPass.
    eLION_CHUNK_GROPER_UV = 24,                 ///< cGroperUV.
    eLION_CHUNK_GROPER_BINDGROUP = 25,          ///< cGroperBindGroup.
    eLION_CHUNK_GROPER_BINDING = 26,            ///< cGroperBinding.
    eLION_CHUNK_GROPER_STATE = 27,              ///< cGroperState.
    eLION_CHUNK_GROPER_WAVEFORM_ALPHA = 28,     ///< A cGroperPass waveform (by eGROPER_PASSWAVE_*, to _RGB).
    eLION_CHUNK_GROPER_WAVEFORM_ALPHATEST = 29,
    eLION_CHUNK_GROPER_WAVEFORM_MIPMAPBIAS = 30,
    eLION_CHUNK_GROPER_WAVEFORM_RGB = 31,
    eLION_CHUNK_GROPER_WAVEFORM_UV = 32,        ///< The cGroperUV waveform.
    eLION_CHUNK_GEOM_DESCRIPTOR = 33,           ///< cLionGeomDescriptor.
    eLION_CHUNK_GEOM_BEHAVIOUR = 34,            ///< cLionGeomBehaviour.
    eLION_CHUNK_COUNT = 35
};

/// Waveform slots of a cParticleBehaviour (cParticleBehaviour::WaveFormAdd / WaveFormRemove), in chunk
/// type order.
enum
{
    kBEHAVIOUR_WAVE_ALPHA = 0,
    kBEHAVIOUR_WAVE_RGB = 1,
    kBEHAVIOUR_WAVE_X = 2,
    kBEHAVIOUR_WAVE_Y = 3,
    kBEHAVIOUR_WAVE_Z = 4
};

/// One node of the chunk tree (20 bytes): a part of an effect or groper (mpData, by mType), its parent,
/// first child and next sibling.
class cLionChunk
{
public:
    unsigned int mType;                         ///< eLionChunkType.
    void *mpData;
    cLionChunk *mpParent;
    cLionChunk *mpChild;
    cLionChunk *mpNext;

    void Init(unsigned int aType, void *apData);
    void DeInit();
    void Link(cLionChunk *apParent);
    void UnLink();
};

/// Allocates and frees chunks from the manager's allocator.
class cLionChunkFactory
{
public:
    static cLionChunk *ChunkCreate(unsigned int aType, void *apData);
    static void ChunkDestroy(cLionChunk *apChunk);
};

// The map puts the singleton in LionChunkManager.obj.
cLionChunkManager cLionChunkManager::mSingleton;

/// What ChunkGetPropertyValue returns for an eLMT_FLAG property (0 or 1).
static unsigned int sFlagValue;

/// Names of the chunk types (0x8447F5B8; GEOM_BEHAVIOUR is listed before GEOM_DESCRIPTOR).
static sKeyString sLionChunkTypeStrings[eLION_CHUNK_COUNT] =
{
    { eLION_CHUNK_UNKNOWN, "unknown", 0 },
    { eLION_CHUNK_EFFECT, "LION_EFFECT", 0 },
    { eLION_CHUNK_GEOM, "LION_GEOM", 0 },
    { eLION_CHUNK_FORCES, "LION_FORCES", 0 },
    { eLION_CHUNK_PARTICLES, "LION_PARTICLES", 0 },
    { eLION_CHUNK_POSTPRO, "LION_POSTPRO", 0 },
    { eLION_CHUNK_LIGHTS, "LION_LIGHTS", 0 },
    { eLION_CHUNK_TRAILS, "LION_TRAILS", 0 },
    { eLION_CHUNK_DESCRIPTOR, "DESCRIPTOR", 0 },
    { eLION_CHUNK_BEHAVIOUR, "BEHAVIOUR", 0 },
    { eLION_CHUNK_MATERIAL, "MATERIAL", 0 },
    { eLION_CHUNK_WAVEFORM_ALPHA, "WAVEFORM_ALPHA", 0 },
    { eLION_CHUNK_WAVEFORM_RGB, "WAVEFORM_RGB", 0 },
    { eLION_CHUNK_WAVEFORM_X, "WAVEFORM_X", 0 },
    { eLION_CHUNK_WAVEFORM_Y, "WAVEFORM_Y", 0 },
    { eLION_CHUNK_WAVEFORM_Z, "WAVEFORM_Z", 0 },
    { eLION_CHUNK_EMITCURVE, "EMITCURVE", 0 },
    { eLION_CHUNK_TRAJCURVE, "TRAJCURVE", 0 },
    { eLION_CHUNK_POSTPRO_BEHAVIOUR, "POSTPRO_BEHAVIOUR", 0 },
    { eLION_CHUNK_POSTPRO_DESCRIPTOR, "POSTPRO_DESCRIPTOR", 0 },
    { eLION_CHUNK_LIGHT_BEHAVIOUR, "LIGHT_BEHAVIOUR", 0 },
    { eLION_CHUNK_LIGHT_DESCRIPTOR, "LIGHT_DESCRIPTOR", 0 },
    { eLION_CHUNK_GROPER, "GROPER", 0 },
    { eLION_CHUNK_GROPER_PASS, "GROPER_PASS", 0 },
    { eLION_CHUNK_GROPER_UV, "GROPER_UV", 0 },
    { eLION_CHUNK_GROPER_BINDGROUP, "GROPER_BINDGROUP", 0 },
    { eLION_CHUNK_GROPER_BINDING, "GROPER_BINDING", 0 },
    { eLION_CHUNK_GROPER_STATE, "GROPER_STATE", 0 },
    { eLION_CHUNK_GROPER_WAVEFORM_ALPHA, "GROPER_WAVEFORM_ALPHA", 0 },
    { eLION_CHUNK_GROPER_WAVEFORM_ALPHATEST, "GROPER_WAVEFORM_ALPHATEST", 0 },
    { eLION_CHUNK_GROPER_WAVEFORM_MIPMAPBIAS, "GROPER_WAVEFORM_MIPMAPBIAS", 0 },
    { eLION_CHUNK_GROPER_WAVEFORM_RGB, "GROPER_WAVEFORM_RGB", 0 },
    { eLION_CHUNK_GROPER_WAVEFORM_UV, "GROPER_WAVEFORM_UV", 0 },
    { eLION_CHUNK_GEOM_BEHAVIOUR, "GEOM_BEHAVIOUR", 0 },
    { eLION_CHUNK_GEOM_DESCRIPTOR, "GEOM_DESCRIPTOR", 0 }
};

/// Table of sLionChunkTypeStrings (0x8447F75C; dynamic initializer 0x841F73A0).
static cKeyStringTable sLionChunkTypeTable(sLionChunkTypeStrings, eLION_CHUNK_COUNT);

// 0x831CA5C0
void cLionChunkManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpChunks = NULL;
}

// 0x831CA5D0
cLionChunk *cLionChunkManager::ChunkGetNext(const cLionChunk *apChunk)
{
    return apChunk->mpNext;
}

// 0x831CA5D8
cLionChunk *cLionChunkManager::ChunkGetChild(const cLionChunk *apChunk)
{
    return apChunk->mpChild;
}

// 0x831CA5E0
const char *cLionChunkManager::ChunkGetType(const cLionChunk *apChunk)
{
    return sLionChunkTypeTable.GetpString(apChunk->mType);
}

/**
  \brief Moves a chunk one place up among its siblings, and its data one place up in its owner's list.
  \param apChunk  The chunk (nothing happens for the first child).
*/
// 0x831CA5F0
void cLionChunkManager::ChunkDec(cLionChunk *apChunk)
{
    cLionChunk *pParent = apChunk->mpParent;

    if (pParent == NULL || pParent->mpChild == apChunk)
    {
        return;
    }

    switch (apChunk->mType)
    {
    case eLION_CHUNK_DESCRIPTOR:
        if (pParent->mType == eLION_CHUNK_PARTICLES)
        {
            static_cast<cLionParticleEffect *>(pParent->mpData)->DescriptorMoveUp(static_cast<cParticleDescriptor *>(apChunk->mpData));
        }
        else if (pParent->mType == eLION_CHUNK_DESCRIPTOR)
        {
            static_cast<cParticleDescriptor *>(pParent->mpData)->DescriptorMoveUp(static_cast<cParticleDescriptor *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_BEHAVIOUR:
        if (pParent->mType == eLION_CHUNK_DESCRIPTOR)
        {
            static_cast<cParticleDescriptor *>(pParent->mpData)->BehaviourMoveUp(static_cast<cParticleBehaviour *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_PASS:
        if (pParent->mType == eLION_CHUNK_GROPER)
        {
            static_cast<cGroper *>(pParent->mpData)->PassMoveUp(static_cast<cGroperPass *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_UV:
        if (pParent->mType == eLION_CHUNK_GROPER_PASS)
        {
            static_cast<cGroperPass *>(pParent->mpData)->UVMoveUp(static_cast<cGroperUV *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_BINDING:
        if (pParent->mType == eLION_CHUNK_GROPER_BINDGROUP)
        {
            static_cast<cGroperBindGroup *>(pParent->mpData)->BindMoveUp(static_cast<cGroperBinding *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_STATE:
        if (pParent->mType == eLION_CHUNK_GROPER_BINDING)
        {
            static_cast<cGroperBinding *>(pParent->mpData)->StateMoveUp(static_cast<cGroperState *>(apChunk->mpData));
        }
        break;

    default:
        break;
    }

    // Swap the chunk with the sibling before it.
    cLionChunk **ppLink = &apChunk->mpParent->mpChild;
    cLionChunk *pPrevious = *ppLink;

    while (pPrevious != NULL)
    {
        if (pPrevious->mpNext == apChunk)
        {
            *ppLink = apChunk;
            pPrevious->mpNext = apChunk->mpNext;
            apChunk->mpNext = pPrevious;
            return;
        }

        ppLink = &pPrevious->mpNext;
        pPrevious = *ppLink;
    }
}

/**
  \brief Moves a chunk one place down among its siblings, and its data one place down in its owner's list.
  \param apChunk  The chunk (nothing happens for the last child).
*/
// 0x831CA7C0
void cLionChunkManager::ChunkInc(cLionChunk *apChunk)
{
    cLionChunk *pParent = apChunk->mpParent;

    if (pParent == NULL || apChunk->mpNext == NULL)
    {
        return;
    }

    switch (apChunk->mType)
    {
    case eLION_CHUNK_DESCRIPTOR:
        if (pParent->mType == eLION_CHUNK_PARTICLES)
        {
            static_cast<cLionParticleEffect *>(pParent->mpData)->DescriptorMoveDown(static_cast<cParticleDescriptor *>(apChunk->mpData));
        }
        else if (pParent->mType == eLION_CHUNK_DESCRIPTOR)
        {
            static_cast<cParticleDescriptor *>(pParent->mpData)->DescriptorMoveDown(static_cast<cParticleDescriptor *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_BEHAVIOUR:
        if (pParent->mType == eLION_CHUNK_DESCRIPTOR)
        {
            static_cast<cParticleDescriptor *>(pParent->mpData)->BehaviourMoveDown(static_cast<cParticleBehaviour *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_PASS:
        if (pParent->mType == eLION_CHUNK_GROPER)
        {
            static_cast<cGroper *>(pParent->mpData)->PassMoveDown(static_cast<cGroperPass *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_UV:
        if (pParent->mType == eLION_CHUNK_GROPER_PASS)
        {
            static_cast<cGroperPass *>(pParent->mpData)->UVMoveDown(static_cast<cGroperUV *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_BINDING:
        if (pParent->mType == eLION_CHUNK_GROPER_BINDGROUP)
        {
            static_cast<cGroperBindGroup *>(pParent->mpData)->BindMoveDown(static_cast<cGroperBinding *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_STATE:
        if (pParent->mType == eLION_CHUNK_GROPER_BINDING)
        {
            static_cast<cGroperBinding *>(pParent->mpData)->StateMoveDown(static_cast<cGroperState *>(apChunk->mpData));
        }
        break;

    default:
        break;
    }

    // Swap the chunk with the sibling after it.
    cLionChunk *pNext = apChunk->mpNext;

    if (pNext != NULL)
    {
        cLionChunk **ppLink = &apChunk->mpParent->mpChild;
        cLionChunk *pLinked = *ppLink;

        if (pLinked != NULL)
        {
            while (pLinked != apChunk)
            {
                ppLink = &pLinked->mpNext;
                pLinked = *ppLink;

                if (pLinked == NULL)
                {
                    return;
                }
            }

            if (pLinked != NULL)
            {
                *ppLink = pNext;
                apChunk->mpNext = pNext->mpNext;
                pNext->mpNext = apChunk;
            }
        }
    }
}

/**
  \brief Gets where a chunk's property is.
  \param apChunk  The chunk.
  \param apName   The property's name.
  \return         The member (a string property: the string; a flag: 0 or 1 in a static), or NULL.
*/
// 0x831CA998
void *cLionChunkManager::ChunkGetPropertyValue(const cLionChunk *apChunk, const char *apName)
{
    sLionMemberToken *pToken = NULL;

    switch (apChunk->mType)
    {
    case eLION_CHUNK_DESCRIPTOR:
        pToken = cLionParticleParser::GetMe()->GetpDescriptorTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_BEHAVIOUR:
        pToken = cLionParticleParser::GetMe()->GetpBehaviourTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_MATERIAL:
        pToken = cLionParticleParser::GetMe()->GetpMaterialTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_WAVEFORM_ALPHA:
    case eLION_CHUNK_WAVEFORM_RGB:
    case eLION_CHUNK_WAVEFORM_X:
    case eLION_CHUNK_WAVEFORM_Y:
    case eLION_CHUNK_WAVEFORM_Z:
    case eLION_CHUNK_GROPER_WAVEFORM_ALPHA:
    case eLION_CHUNK_GROPER_WAVEFORM_ALPHATEST:
    case eLION_CHUNK_GROPER_WAVEFORM_MIPMAPBIAS:
    case eLION_CHUNK_GROPER_WAVEFORM_RGB:
    case eLION_CHUNK_GROPER_WAVEFORM_UV:
        pToken = cLionParticleParser::GetMe()->GetpWaveFormTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_EMITCURVE:
        pToken = cLionParticleParser::GetMe()->GetpEmitCurveTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_TRAJCURVE:
        pToken = cLionParticleParser::GetMe()->GetpTrajCurveTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_POSTPRO_BEHAVIOUR:
        if (apChunk->mpData != NULL)
        {
            pToken = static_cast<cLionPostProBehaviour *>(apChunk->mpData)->GetpTokenTable()->GetpToken(apName);
        }
        break;

    case eLION_CHUNK_GEOM_BEHAVIOUR:
        if (apChunk->mpData != NULL)
        {
            pToken = static_cast<cLionGeomBehaviour *>(apChunk->mpData)->GetpTokenTable()->GetpToken(apName);
        }
        break;

    case eLION_CHUNK_POSTPRO_DESCRIPTOR:
        pToken = cLionPostProParser::GetMe()->GetpDescriptorTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_LIGHT_BEHAVIOUR:
        pToken = cLionLightBehaviour::GetpTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_LIGHT_DESCRIPTOR:
        pToken = cLionLightParser::GetMe()->GetpDescriptorTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER:
        pToken = GROPERS::GetpGroperTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_PASS:
        pToken = GROPERS::GetpGroperPassTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_UV:
        pToken = GROPERS::GetpGroperUVTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_BINDGROUP:
        pToken = GROPERS::GetpGroperBindGroupTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_BINDING:
        pToken = GROPERS::GetpGroperBindingTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_STATE:
        pToken = GROPERS::GetpGroperStateTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GEOM_DESCRIPTOR:
        pToken = cLionGeomParser::GetMe()->GetpDescriptorTokenTable()->GetpToken(apName);
        break;

    default:
        break;
    }

    char *pBase = static_cast<char *>(apChunk->mpData);

    if (pToken == NULL || pBase == NULL)
    {
        return NULL;
    }

    if (pToken->mType == eLMT_FLAG)
    {
        sFlagValue = *reinterpret_cast<unsigned int *>(pBase + pToken->mOffset);
        sFlagValue = (sFlagValue & pToken->mFlagMask) != 0;
        return &sFlagValue;
    }

    if (pToken->mType == eLMT_STRING)
    {
        return *reinterpret_cast<char **>(pBase + pToken->mOffset);
    }

    return pBase + pToken->mOffset;
}

// 0x831CABC0: no property is key framed.
bool cLionChunkManager::ChunkIsPropertyKeyFramable(const cLionChunk *apChunk, const char *apName)
{
    return false;
}

// 0x831CABC8
unsigned int cLionChunkManager::ChunkGetPropertyKeyFrameCount(const cLionChunk *apChunk, const char *apName)
{
    return 0;
}

// 0x831CABD0
float *cLionChunkManager::ChunkGetPropertyKeyFrameTimes(const cLionChunk *apChunk, const char *apName)
{
    return NULL;
}

// 0x831CABD8
void *cLionChunkManager::ChunkGetPropertyKeyFrameValue(const cLionChunk *apChunk, const char *apName, const unsigned int aIndex)
{
    return NULL;
}

// 0x831CABE0
void cLionChunkManager::ChunkSetPropertyKeyFrames(const cLionChunk *apChunk, const char *apName, const float *apTimes,
                                                  const void *apValues, const unsigned int aCount)
{
}

/**
  \brief Gets the first property of a chunk.
  \param apChunk  The chunk.
  \return         Its first token (PropertyGetNext gives the others), or NULL.
*/
// 0x831CABE8
sLionMemberToken *cLionChunkManager::PropertyGetFirst(const cLionChunk *apChunk)
{
    sLionMemberToken *pTokens = NULL;

    switch (apChunk->mType)
    {
    case eLION_CHUNK_DESCRIPTOR:
        pTokens = cLionParticleParser::GetMe()->GetpDescriptorTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_BEHAVIOUR:
        pTokens = cLionParticleParser::GetMe()->GetpBehaviourTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_MATERIAL:
        pTokens = cLionParticleParser::GetMe()->GetpMaterialTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_WAVEFORM_ALPHA:
    case eLION_CHUNK_WAVEFORM_RGB:
    case eLION_CHUNK_WAVEFORM_X:
    case eLION_CHUNK_WAVEFORM_Y:
    case eLION_CHUNK_WAVEFORM_Z:
    case eLION_CHUNK_GROPER_WAVEFORM_ALPHA:
    case eLION_CHUNK_GROPER_WAVEFORM_ALPHATEST:
    case eLION_CHUNK_GROPER_WAVEFORM_MIPMAPBIAS:
    case eLION_CHUNK_GROPER_WAVEFORM_RGB:
    case eLION_CHUNK_GROPER_WAVEFORM_UV:
        pTokens = cLionParticleParser::GetMe()->GetpWaveFormTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_EMITCURVE:
        pTokens = cLionParticleParser::GetMe()->GetpEmitCurveTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_TRAJCURVE:
        pTokens = cLionParticleParser::GetMe()->GetpTrajCurveTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_POSTPRO_BEHAVIOUR:
        if (apChunk->mpData != NULL)
        {
            pTokens = static_cast<cLionPostProBehaviour *>(apChunk->mpData)->GetpTokenTable()->GetpTokens();
        }
        break;

    case eLION_CHUNK_GEOM_BEHAVIOUR:
        if (apChunk->mpData != NULL)
        {
            pTokens = static_cast<cLionGeomBehaviour *>(apChunk->mpData)->GetpTokenTable()->GetpTokens();
        }
        break;

    case eLION_CHUNK_POSTPRO_DESCRIPTOR:
        pTokens = cLionPostProParser::GetMe()->GetpDescriptorTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_LIGHT_BEHAVIOUR:
        pTokens = cLionLightBehaviour::GetpTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_LIGHT_DESCRIPTOR:
        pTokens = cLionLightParser::GetMe()->GetpDescriptorTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER:
        pTokens = GROPERS::GetpGroperTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_PASS:
        pTokens = GROPERS::GetpGroperPassTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_UV:
        pTokens = GROPERS::GetpGroperUVTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_BINDGROUP:
        pTokens = GROPERS::GetpGroperBindGroupTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_BINDING:
        pTokens = GROPERS::GetpGroperBindingTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_STATE:
        pTokens = GROPERS::GetpGroperStateTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GEOM_DESCRIPTOR:
        pTokens = cLionGeomParser::GetMe()->GetpDescriptorTokenTable()->GetpTokens();
        break;

    default:
        break;
    }

    return pTokens;
}

/**
  \brief Gets the first property of a chunk type.
  \param apType  The type's name (ChunkGetType).
  \return        Its first token, or NULL (also for the plugin behaviours, whose properties depend on the plugin).
*/
// 0x831CAD88
sLionMemberToken *cLionChunkManager::PropertyGetFirst(const char *apType)
{
    sLionMemberToken *pTokens = NULL;

    switch (sLionChunkTypeTable.GetKey(apType))
    {
    case eLION_CHUNK_DESCRIPTOR:
        pTokens = cLionParticleParser::GetMe()->GetpDescriptorTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_BEHAVIOUR:
        pTokens = cLionParticleParser::GetMe()->GetpBehaviourTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_MATERIAL:
        pTokens = cLionParticleParser::GetMe()->GetpMaterialTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_WAVEFORM_ALPHA:
    case eLION_CHUNK_WAVEFORM_RGB:
    case eLION_CHUNK_WAVEFORM_X:
    case eLION_CHUNK_WAVEFORM_Y:
    case eLION_CHUNK_WAVEFORM_Z:
    case eLION_CHUNK_GROPER_WAVEFORM_ALPHA:
    case eLION_CHUNK_GROPER_WAVEFORM_ALPHATEST:
    case eLION_CHUNK_GROPER_WAVEFORM_MIPMAPBIAS:
    case eLION_CHUNK_GROPER_WAVEFORM_RGB:
    case eLION_CHUNK_GROPER_WAVEFORM_UV:
        pTokens = cLionParticleParser::GetMe()->GetpWaveFormTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_EMITCURVE:
        pTokens = cLionParticleParser::GetMe()->GetpEmitCurveTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_TRAJCURVE:
        pTokens = cLionParticleParser::GetMe()->GetpTrajCurveTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_POSTPRO_DESCRIPTOR:
        pTokens = cLionPostProParser::GetMe()->GetpDescriptorTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_LIGHT_BEHAVIOUR:
        pTokens = cLionLightBehaviour::GetpTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_LIGHT_DESCRIPTOR:
        pTokens = cLionLightParser::GetMe()->GetpDescriptorTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER:
        pTokens = GROPERS::GetpGroperTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_PASS:
        pTokens = GROPERS::GetpGroperPassTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_UV:
        pTokens = GROPERS::GetpGroperUVTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_BINDGROUP:
        pTokens = GROPERS::GetpGroperBindGroupTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_BINDING:
        pTokens = GROPERS::GetpGroperBindingTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GROPER_STATE:
        pTokens = GROPERS::GetpGroperStateTokenTable()->GetpTokens();
        break;

    case eLION_CHUNK_GEOM_DESCRIPTOR:
        pTokens = cLionGeomParser::GetMe()->GetpDescriptorTokenTable()->GetpTokens();
        break;

    default:
        break;
    }

    return pTokens;
}

// 0x831CAF18
sLionMemberToken *cLionChunkManager::PropertyGetNext(const sLionMemberToken *apToken)
{
    sLionMemberToken *pNext = const_cast<sLionMemberToken *>(apToken);

    if (pNext != NULL)
    {
        pNext++;

        // The table ends with an eLMT_NONE token.
        if (pNext->mType == eLMT_NONE)
        {
            pNext = NULL;
        }
    }

    return pNext;
}

// 0x831CAF40
const char *cLionChunkManager::PropertyGetType(const sLionMemberToken *apToken)
{
    return apToken->GetTypeName();
}

// 0x831CAF48
const char *cLionChunkManager::PropertyGetName(const sLionMemberToken *apToken)
{
    if (apToken != NULL)
    {
        return apToken->mpName;
    }

    return NULL;
}

// 0x831CAF60
void cLionChunk::Init(unsigned int aType, void *apData)
{
    mType = aType;
    mpData = apData;
    mpParent = NULL;
    mpChild = NULL;
    mpNext = NULL;
}

// 0x831CAF80
void cLionChunk::DeInit()
{
    mType = eLION_CHUNK_UNKNOWN;
    mpData = NULL;
    mpParent = NULL;
    mpChild = NULL;
    mpNext = NULL;
}

/**
  \brief Makes the chunk the last child of a parent.
  \param apParent  The parent (NULL: the chunk only loses its parent pointer).
*/
// 0x831CAFA0
void cLionChunk::Link(cLionChunk *apParent)
{
    if (apParent != NULL)
    {
        cLionChunk **ppLink = &apParent->mpChild;

        for (cLionChunk *pLast = apParent->mpChild; pLast != NULL; pLast = pLast->mpNext)
        {
            ppLink = &pLast->mpNext;
        }

        *ppLink = this;
    }

    mpParent = apParent;
}

/// Unlinks the chunk from its parent's children.
// 0x831CAFD8
void cLionChunk::UnLink()
{
    if (mpParent == NULL)
    {
        return;
    }

    // The search also stops at a chunk linked to itself (Lion's list removal).
    if (mpParent->mpChild != NULL)
    {
        cLionChunk **ppLink = &mpParent->mpChild;
        cLionChunk *pLinked = *ppLink;

        while (pLinked != NULL && pLinked != this && pLinked->mpNext != pLinked)
        {
            ppLink = &pLinked->mpNext;
            pLinked = *ppLink;
        }

        if (pLinked != NULL)
        {
            *ppLink = pLinked->mpNext;
            pLinked->mpNext = NULL;
        }
    }

    mpParent = NULL;
}

/**
  \brief Allocates an unlinked chunk.
  \param aType   The chunk's type (eLionChunkType).
  \param apData  What it stands for.
  \return        The chunk, or NULL.
*/
// 0x831CB050
cLionChunk *cLionChunkFactory::ChunkCreate(unsigned int aType, void *apData)
{
#line 1914 // the binary's allocation line (1915)
    cLionChunk *pChunk = static_cast<cLionChunk *>(
        cLionChunkManager::GetMe()->GetpAllocator()->Alloc(sizeof(cLionChunk), __FILE__, __LINE__));

    if (pChunk != NULL)
    {
        pChunk->Init(aType, apData);
    }

    return pChunk;
}

/**
  \brief Unlinks and frees a chunk (not its children).
  \param apChunk  The chunk (may be NULL).
*/
// 0x831CB0D0
void cLionChunkFactory::ChunkDestroy(cLionChunk *apChunk)
{
    if (apChunk != NULL)
    {
        apChunk->UnLink();
        apChunk->DeInit();
        cLionChunkManager::GetMe()->GetpAllocator()->Free(apChunk, 0);
    }
}

/**
  \brief Counts the children of a chunk that have a type.
  \param apChunk  The chunk (may be NULL).
  \param aType    The type.
  \return         The count.
*/
// 0x831CB130
unsigned int cLionChunkManager::ChunkGetLevelCount(const cLionChunk *apChunk, const unsigned int aType)
{
    unsigned int count = 0;

    if (apChunk != NULL)
    {
        for (const cLionChunk *pChild = apChunk->mpChild; pChild != NULL; pChild = pChild->mpNext)
        {
            if (pChild->mType == aType)
            {
                count++;
            }
        }
    }

    return count;
}

/**
  \brief Counts the descendants of a chunk that have a type.
  \param apChunk  The chunk (may be NULL).
  \param aType    The type.
  \return         The count.
*/
// 0x831CB168
unsigned int cLionChunkManager::ChunkGetTotalCount(const cLionChunk *apChunk, const unsigned int aType)
{
    unsigned int count = 0;

    if (apChunk != NULL)
    {
        for (const cLionChunk *pChild = apChunk->mpChild; pChild != NULL; pChild = pChild->mpNext)
        {
            count += ChunkGetTotalCount(pChild, aType);

            if (pChild->mType == aType)
            {
                count++;
            }
        }
    }

    return count;
}

/**
  \brief Gets how long the part a chunk stands for plays.
  \param apChunk  The chunk.
  \return         The duration in seconds (0 for types without one).
*/
// 0x831CB1D0
float cLionChunkManager::ChunkGetDuration(const cLionChunk *apChunk)
{
    float duration = 0.0f;
    const cLionChunk *pParent = apChunk->mpParent;

    switch (apChunk->mType)
    {
    case eLION_CHUNK_EFFECT:
        duration = static_cast<cLionEffectDefinition *>(apChunk->mpData)->GetDurationMax();
        break;

    case eLION_CHUNK_GEOM:
        duration = static_cast<cLionGeomEffect *>(apChunk->mpData)->GetDurationMax();
        break;

    case eLION_CHUNK_PARTICLES:
        duration = static_cast<cLionParticleEffect *>(apChunk->mpData)->GetDurationMax();
        break;

    case eLION_CHUNK_POSTPRO:
        duration = static_cast<cLionPostProEffect *>(apChunk->mpData)->GetDurationMax();
        break;

    case eLION_CHUNK_LIGHTS:
        duration = static_cast<cLionLightEffect *>(apChunk->mpData)->GetDurationMax();
        break;

    case eLION_CHUNK_DESCRIPTOR:
        duration = static_cast<cParticleDescriptor *>(apChunk->mpData)->GetDurationMax();
        break;

    case eLION_CHUNK_BEHAVIOUR:
        duration = static_cast<cParticleBehaviour *>(apChunk->mpData)->GetDurationMax();
        break;

    // A plugin behaviour or light key frame: its descriptor's.
    case eLION_CHUNK_POSTPRO_BEHAVIOUR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_POSTPRO_DESCRIPTOR)
        {
            duration = static_cast<cLionPostProDescriptor *>(pParent->mpData)->mDuration;
        }
        break;

    case eLION_CHUNK_POSTPRO_DESCRIPTOR:
        duration = static_cast<cLionPostProDescriptor *>(apChunk->mpData)->mDuration;
        break;

    case eLION_CHUNK_LIGHT_BEHAVIOUR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_LIGHT_DESCRIPTOR)
        {
            duration = static_cast<cLionLightDescriptor *>(pParent->mpData)->mDuration;
        }
        break;

    case eLION_CHUNK_LIGHT_DESCRIPTOR:
        duration = static_cast<cLionLightDescriptor *>(apChunk->mpData)->mDuration;
        break;

    case eLION_CHUNK_GEOM_DESCRIPTOR:
        duration = static_cast<cLionGeomDescriptor *>(apChunk->mpData)->mDuration;
        break;

    case eLION_CHUNK_GEOM_BEHAVIOUR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GEOM_DESCRIPTOR)
        {
            duration = static_cast<cLionGeomDescriptor *>(pParent->mpData)->mDuration;
        }
        break;

    default:
        break;
    }

    return duration;
}

/**
  \brief Gets the names of an enumerated property's values.
  \param apToken  The property.
  \return         Its key string table, or NULL (numbers, flags, callbacks).
*/
// 0x831CB340
cKeyStringTable *cLionChunkManager::PropertyGetKeyStringTable(sLionMemberToken *apToken)
{
    cKeyStringTable *pTable = NULL;

    if (apToken != NULL && apToken->mpKeyStringTable != NULL && apToken->mType != eLMT_FLAG &&
        apToken->mType != eLMT_CALLBACK)
    {
        pTable = apToken->mpKeyStringTable;
    }

    return pTable;
}

// 0x831CB378
unsigned int cLionChunkManager::KeyStringTableGetCount(cKeyStringTable *apTable)
{
    unsigned int count = 0;

    if (apTable != NULL)
    {
        count = apTable->GetCount();
    }

    return count;
}

// 0x831CB390
const char *cLionChunkManager::KeyStringTableGetString(cKeyStringTable *apTable, const unsigned int aIndex)
{
    const char *pString = NULL;

    if (apTable != NULL && aIndex < apTable->GetCount())
    {
        pString = apTable->GetpStringFromIndex(aIndex);
    }

    return pString;
}

// 0x831CB3C8
unsigned int cLionChunkManager::KeyStringTableGetKey(cKeyStringTable *apTable, const unsigned int aIndex)
{
    unsigned int key = 0;

    if (apTable != NULL && aIndex < apTable->GetCount())
    {
        key = apTable->GetKeyFromIndex(aIndex);
    }

    return key;
}

/**
  \brief Finds a chunk of a type among a chunk, its later siblings and their ancestors.

         Each sibling's ancestors are searched first (a match there is overwritten when the sibling itself
         has the type); the walk stops at the first sibling that gave a result.

  \param apChunk  The chunk.
  \param aType    The type.
  \return         The chunk found, or NULL.
*/
// 0x831CB3F8
cLionChunk *cLionChunkManager::ChunkFindUp(const cLionChunk *apChunk, const unsigned int aType)
{
    cLionChunk *pFound = NULL;

    if (apChunk != NULL)
    {
        for (const cLionChunk *pChunk = apChunk; pChunk != NULL && pFound == NULL; pChunk = pChunk->mpNext)
        {
            pFound = ChunkFindUp(pChunk->mpParent, aType);

            if (aType == pChunk->mType)
            {
                pFound = const_cast<cLionChunk *>(pChunk);
            }
        }
    }

    return pFound;
}

// 0x831CB458
cLionPostProPlugin *cLionChunkManager::PostProPluginGetFirst()
{
    return cLionPostProPluginManager::GetMe()->GetpPluginFirst();
}

// 0x831CB468
cLionPostProPlugin *cLionChunkManager::PostProPluginGetNext(const cLionPostProPlugin *apPlugin)
{
    return cLionPostProPluginManager::GetMe()->GetpPluginNext(apPlugin);
}

// 0x831CB478
const char *cLionChunkManager::PostProPluginGetName(const cLionPostProPlugin *apPlugin)
{
    const char *pName = NULL;

    if (apPlugin != NULL)
    {
        pName = apPlugin->GetpName();
    }

    return pName;
}

/**
  \brief Gets the plugin of a post-processing descriptor chunk, or of its behaviour chunk.
  \param apChunk  The chunk.
  \return         The plugin, or NULL.
*/
// 0x831CB4A0
cLionPostProPlugin *cLionChunkManager::ChunkGetpPostProPlugin(const cLionChunk *apChunk)
{
    cLionPostProPlugin *pPlugin = NULL;

    if (apChunk != NULL)
    {
        if (apChunk->mType == eLION_CHUNK_POSTPRO_DESCRIPTOR)
        {
            pPlugin = static_cast<cLionPostProDescriptor *>(apChunk->mpData)->mpPlugin;
        }
        else if (apChunk->mType == eLION_CHUNK_POSTPRO_BEHAVIOUR)
        {
            const cLionChunk *pParent = apChunk->mpParent;

            if (pParent != NULL && pParent->mType == eLION_CHUNK_POSTPRO_DESCRIPTOR)
            {
                pPlugin = static_cast<cLionPostProDescriptor *>(pParent->mpData)->mpPlugin;
            }
        }
    }

    return pPlugin;
}

/**
  \brief Gets the plugin of a geometry descriptor chunk, or of its behaviour chunk.
  \param apChunk  The chunk.
  \return         The plugin, or NULL.
*/
// 0x831CB4F0
cLionGeomPlugin *cLionChunkManager::ChunkGetpGeomPlugin(const cLionChunk *apChunk)
{
    cLionGeomPlugin *pPlugin = NULL;

    if (apChunk != NULL)
    {
        if (apChunk->mType == eLION_CHUNK_GEOM_DESCRIPTOR)
        {
            pPlugin = static_cast<cLionGeomDescriptor *>(apChunk->mpData)->mpPlugin;
        }
        else if (apChunk->mType == eLION_CHUNK_GEOM_BEHAVIOUR)
        {
            const cLionChunk *pParent = apChunk->mpParent;

            if (pParent != NULL && pParent->mType == eLION_CHUNK_GEOM_DESCRIPTOR)
            {
                pPlugin = static_cast<cLionGeomDescriptor *>(pParent->mpData)->mpPlugin;
            }
        }
    }

    return pPlugin;
}

// 0x831CB540
cLionGeomPlugin *cLionChunkManager::GeomPluginGetFirst()
{
    return cLionGeomPluginManager::GetMe()->GetpPluginFirst();
}

// 0x831CB550
cLionGeomPlugin *cLionChunkManager::GeomPluginGetNext(const cLionGeomPlugin *apPlugin)
{
    return cLionGeomPluginManager::GetMe()->GetpPluginNext(apPlugin);
}

// 0x831CB560
const char *cLionChunkManager::GeomPluginGetName(const cLionGeomPlugin *apPlugin)
{
    const char *pName = NULL;

    if (apPlugin != NULL)
    {
        pName = apPlugin->GetpName();
    }

    return pName;
}

/**
  \brief Builds the chunk tree of a groper (passes with their waveforms and UVs) unless it has one.
  \param apGroper  The groper (may be NULL).
*/
// 0x831CB588
void cLionChunkManager::ChunkHierarchyCreate(cGroper *apGroper)
{
    if (apGroper == NULL)
    {
        return;
    }

    for (cLionChunk *pRoot = mpChunks; pRoot != NULL; pRoot = pRoot->mpNext)
    {
        if (pRoot->mpData == apGroper)
        {
            return;
        }
    }

    cLionChunk *pRoot = cLionChunkFactory::ChunkCreate(eLION_CHUNK_GROPER, apGroper);

    pRoot->mpNext = mpChunks;
    mpChunks = pRoot;

    if (apGroper->mpPasses == NULL)
    {
        return;
    }

    for (unsigned int passIndex = 0; passIndex < apGroper->mPassCount; passIndex++)
    {
        cGroperPass *pPass = &apGroper->mpPasses[passIndex];
        cLionChunk *pPassChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_GROPER_PASS, pPass);

        pPassChunk->Link(pRoot);

        for (unsigned int wave = 0; wave < eGROPER_PASSWAVE_COUNT; wave++)
        {
            if (apGroper->mpPasses[passIndex].mpWaveForms[wave] != NULL)
            {
                cParticleWaveForm *pWaveForm = apGroper->mpPasses[passIndex].mpWaveForms[wave];

                cLionChunkFactory::ChunkCreate(eLION_CHUNK_GROPER_WAVEFORM_ALPHA + wave, pWaveForm)->Link(pPassChunk);
            }
        }

        for (unsigned int uvIndex = 0; uvIndex < apGroper->mpPasses[passIndex].mUVCount; uvIndex++)
        {
            cGroperUV *pUV = &apGroper->mpPasses[passIndex].mpUVs[uvIndex];
            cLionChunk *pUVChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_GROPER_UV, pUV);

            pUVChunk->Link(pPassChunk);

            cParticleWaveForm *pWaveForm = apGroper->mpPasses[passIndex].mpUVs[uvIndex].mpWaveForm;

            if (pWaveForm != NULL)
            {
                cLionChunkFactory::ChunkCreate(eLION_CHUNK_GROPER_WAVEFORM_UV, pWaveForm)->Link(pUVChunk);
            }
        }
    }
}

/**
  \brief Builds the chunk tree of a groper bind group (bindings with their states) unless it has one.
  \param apBindGroup  The bind group (may be NULL).
*/
// 0x831CB838
void cLionChunkManager::ChunkHierarchyCreate(cGroperBindGroup *apBindGroup)
{
    if (apBindGroup == NULL)
    {
        return;
    }

    for (cLionChunk *pRoot = mpChunks; pRoot != NULL; pRoot = pRoot->mpNext)
    {
        if (pRoot->mpData == apBindGroup)
        {
            return;
        }
    }

    cLionChunk *pRoot = cLionChunkFactory::ChunkCreate(eLION_CHUNK_GROPER_BINDGROUP, apBindGroup);

    pRoot->mpNext = mpChunks;
    mpChunks = pRoot;

    for (unsigned int bindingIndex = 0; bindingIndex < apBindGroup->mBindingCount; bindingIndex++)
    {
        cLionChunk *pBindingChunk =
            cLionChunkFactory::ChunkCreate(eLION_CHUNK_GROPER_BINDING, &apBindGroup->mpBindings[bindingIndex]);

        pBindingChunk->Link(pRoot);

        for (unsigned int stateIndex = 0; stateIndex < apBindGroup->mpBindings[bindingIndex].mStateCount; stateIndex++)
        {
            cGroperState *pState = &apBindGroup->mpBindings[bindingIndex].mpStates[stateIndex];

            cLionChunkFactory::ChunkCreate(eLION_CHUNK_GROPER_STATE, pState)->Link(pBindingChunk);
        }
    }
}

/**
  \brief Adds chunks for a particle descriptor (its behaviours with their waveforms and curves, its
         material, its children) under a parent; a root descriptor's later siblings are left to the caller.
  \param apDes     The descriptor (may be NULL).
  \param apParent  The parent chunk (nothing is added when NULL).
*/
// 0x831CB9C8
void cLionChunkManager::ParticleDescriptorHierarchyCreate(cParticleDescriptor *apDes, cLionChunk *apParent)
{
    for (cParticleDescriptor *pDes = apDes; pDes != NULL && apParent != NULL; pDes = pDes->mpNext)
    {
        cLionChunk *pDesChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_DESCRIPTOR, pDes);

        pDesChunk->Link(apParent);

        for (cParticleBehaviour *pBehaviour = pDes->mpBehaviours; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
        {
            cLionChunk *pBehaviourChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_BEHAVIOUR, pBehaviour);

            pBehaviourChunk->Link(pDesChunk);

            if (pBehaviour->mpWaveFormAlpha != NULL)
            {
                cLionChunkFactory::ChunkCreate(eLION_CHUNK_WAVEFORM_ALPHA, pBehaviour->mpWaveFormAlpha)->Link(pBehaviourChunk);
            }

            if (pBehaviour->mpWaveFormRGB != NULL)
            {
                cLionChunkFactory::ChunkCreate(eLION_CHUNK_WAVEFORM_RGB, pBehaviour->mpWaveFormRGB)->Link(pBehaviourChunk);
            }

            if (pBehaviour->mpWaveFormX != NULL)
            {
                cLionChunkFactory::ChunkCreate(eLION_CHUNK_WAVEFORM_X, pBehaviour->mpWaveFormX)->Link(pBehaviourChunk);
            }

            if (pBehaviour->mpWaveFormY != NULL)
            {
                cLionChunkFactory::ChunkCreate(eLION_CHUNK_WAVEFORM_Y, pBehaviour->mpWaveFormY)->Link(pBehaviourChunk);
            }

            if (pBehaviour->mpWaveFormZ != NULL)
            {
                cLionChunkFactory::ChunkCreate(eLION_CHUNK_WAVEFORM_Z, pBehaviour->mpWaveFormZ)->Link(pBehaviourChunk);
            }

            if (pBehaviour->mpEmitCurve != NULL)
            {
                cLionChunkFactory::ChunkCreate(eLION_CHUNK_EMITCURVE, pBehaviour->mpEmitCurve)->Link(pBehaviourChunk);
            }

            if (pBehaviour->mpTrajectoryCurve != NULL)
            {
                cLionChunkFactory::ChunkCreate(eLION_CHUNK_TRAJCURVE, pBehaviour->mpTrajectoryCurve)->Link(pBehaviourChunk);
            }
        }

        if (pDes->mpMaterial != NULL)
        {
            cLionChunkFactory::ChunkCreate(eLION_CHUNK_MATERIAL, pDes->mpMaterial)->Link(pDesChunk);
        }

        ParticleDescriptorHierarchyCreate(pDes->mpChild, pDesChunk);

        if (pDes->mpParent == NULL)
        {
            break;
        }
    }
}

/**
  \brief Adds chunks for a geometry descriptor and its behaviours under a parent.
  \param apDes     The descriptor (may be NULL).
  \param apParent  The parent chunk (may be NULL).
*/
// 0x831CBCD0
void cLionChunkManager::GeomDescriptorHierarchyCreate(cLionGeomDescriptor *apDes, cLionChunk *apParent)
{
    if (apDes != NULL && apParent != NULL)
    {
        cLionChunk *pDesChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_GEOM_DESCRIPTOR, apDes);

        pDesChunk->Link(apParent);

        for (cLionGeomBehaviour *pBehaviour = apDes->mpBehaviours; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
        {
            cLionChunkFactory::ChunkCreate(eLION_CHUNK_GEOM_BEHAVIOUR, pBehaviour)->Link(pDesChunk);
        }
    }
}

/**
  \brief Adds chunks for a post-processing descriptor and its behaviours under a parent.
  \param apDes     The descriptor (may be NULL).
  \param apParent  The parent chunk (may be NULL).
*/
// 0x831CBDC8
void cLionChunkManager::PostProDescriptorHierarchyCreate(cLionPostProDescriptor *apDes, cLionChunk *apParent)
{
    if (apDes != NULL && apParent != NULL)
    {
        cLionChunk *pDesChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_POSTPRO_DESCRIPTOR, apDes);

        pDesChunk->Link(apParent);

        for (cLionPostProBehaviour *pBehaviour = apDes->mpBehaviours; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
        {
            cLionChunkFactory::ChunkCreate(eLION_CHUNK_POSTPRO_BEHAVIOUR, pBehaviour)->Link(pDesChunk);
        }
    }
}

/**
  \brief Adds chunks for a light descriptor and its behaviours under a parent.
  \param apDes     The descriptor (may be NULL).
  \param apParent  The parent chunk (may be NULL).
*/
// 0x831CBEC0
void cLionChunkManager::LightsDescriptorHierarchyCreate(cLionLightDescriptor *apDes, cLionChunk *apParent)
{
    if (apDes != NULL && apParent != NULL)
    {
        cLionChunk *pDesChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_LIGHT_DESCRIPTOR, apDes);

        pDesChunk->Link(apParent);

        for (cLionLightBehaviour *pBehaviour = apDes->mpBehaviours; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
        {
            cLionChunkFactory::ChunkCreate(eLION_CHUNK_LIGHT_BEHAVIOUR, pBehaviour)->Link(pDesChunk);
        }
    }
}

/**
  \brief Builds a groper's chunk tree if needed.
  \param apGroper  The groper.
  \return          The first root chunk of the manager (the groper's only when it was just built).
*/
// 0x831CBFB8
cLionChunk *cLionChunkManager::ChunkGetRoot(cGroper *apGroper)
{
    ChunkHierarchyCreate(apGroper);
    return mpChunks;
}

/**
  \brief Builds a bind group's chunk tree if needed.
  \param apBindGroup  The bind group.
  \return             The first root chunk of the manager (see the cGroper overload).
*/
// 0x831CBFE8
cLionChunk *cLionChunkManager::ChunkGetRoot(cGroperBindGroup *apBindGroup)
{
    ChunkHierarchyCreate(apBindGroup);
    return mpChunks;
}

/**
  \brief Frees a chunk, its later siblings and all their descendants.
  \param apChunk  The first chunk (may be NULL).
*/
// 0x831CC018
void cLionChunkManager::ChunkGroupDeAlloc(cLionChunk *apChunk)
{
    cLionChunk *pChunk = apChunk;

    while (pChunk != NULL)
    {
        cLionChunk *pNext = pChunk->mpNext;

        ChunkGroupDeAlloc(pChunk->mpChild);
        cLionChunkFactory::ChunkDestroy(pChunk);
        pChunk = pNext;
    }
}

/// Stops the effect definition a chunk belongs to (before its data changes).
// 0x831CC098
void cLionChunkManager::EffectStop(const cLionChunk *apChunk)
{
    cLionChunk *pEffect = ChunkFindUp(apChunk, eLION_CHUNK_EFFECT);

    if (pEffect != NULL && pEffect->mpData != NULL)
    {
        cLionEffectManager::GetMe()->EffectDefinitionStop(static_cast<cLionEffectDefinition *>(pEffect->mpData));
    }
}

/// Restarts the effect definition a chunk belongs to (after its data changed).
// 0x831CC0E0
void cLionChunkManager::EffectStart(const cLionChunk *apChunk)
{
    cLionChunk *pEffect = ChunkFindUp(apChunk, eLION_CHUNK_EFFECT);

    if (pEffect != NULL && pEffect->mpData != NULL)
    {
        cLionEffectManager::GetMe()->EffectDefinitionStart(static_cast<cLionEffectDefinition *>(pEffect->mpData));
    }
}

/// Frees every chunk tree (mpChunks is left as it was, as the binary does).
// 0x831CC128
void cLionChunkManager::AppDeInit()
{
    cLionChunk *pRoot = mpChunks;

    while (pRoot != NULL)
    {
        cLionChunk *pNext = pRoot->mpNext;

        ChunkGroupDeAlloc(pRoot->mpChild);
        cLionChunkFactory::ChunkDestroy(pRoot);
        pRoot = pNext;
    }
}

/**
  \brief Frees a groper's chunk tree.
  \param apGroper  The groper.
*/
// 0x831CC1A8
void cLionChunkManager::ChunkHierarchyDestroy(cGroper *apGroper)
{
    cLionChunk **ppLink = &mpChunks;
    cLionChunk *pRoot = mpChunks;

    while (pRoot != NULL)
    {
        cLionChunk *pNext = pRoot->mpNext;

        if (pRoot->mpData == apGroper)
        {
            *ppLink = pNext;
            ChunkGroupDeAlloc(pRoot->mpChild);
            cLionChunkFactory::ChunkDestroy(pRoot);
        }
        else
        {
            ppLink = &pRoot->mpNext;
        }

        pRoot = pNext;
    }
}

/**
  \brief Frees a bind group's chunk tree.
  \param apBindGroup  The bind group.
*/
// 0x831CC250
void cLionChunkManager::ChunkHierarchyDestroy(cGroperBindGroup *apBindGroup)
{
    cLionChunk **ppLink = &mpChunks;
    cLionChunk *pRoot = mpChunks;

    while (pRoot != NULL)
    {
        cLionChunk *pNext = pRoot->mpNext;

        if (pRoot->mpData == apBindGroup)
        {
            *ppLink = pNext;
            ChunkGroupDeAlloc(pRoot->mpChild);
            cLionChunkFactory::ChunkDestroy(pRoot);
        }
        else
        {
            ppLink = &pRoot->mpNext;
        }

        pRoot = pNext;
    }
}

/**
  \brief Frees an effect definition's chunk tree.
  \param apDefinition  The definition.
*/
// 0x831CC2F8
void cLionChunkManager::ChunkHierarchyDestroy(cLionEffectDefinition *apDefinition)
{
    cLionChunk **ppLink = &mpChunks;
    cLionChunk *pRoot = mpChunks;

    while (pRoot != NULL)
    {
        cLionChunk *pNext = pRoot->mpNext;

        if (pRoot->mpData == apDefinition)
        {
            *ppLink = pNext;
            ChunkGroupDeAlloc(pRoot->mpChild);
            cLionChunkFactory::ChunkDestroy(pRoot);
        }
        else
        {
            ppLink = &pRoot->mpNext;
        }

        pRoot = pNext;
    }
}

/**
  \brief Adds chunks for a particle effect and its root descriptors under a parent.
  \param apEffect  The effect (may be NULL).
  \param apParent  The parent chunk (may be NULL).
*/
// 0x831CC3A0
void cLionChunkManager::ParticleHierarchyCreate(cLionParticleEffect *apEffect, cLionChunk *apParent)
{
    if (apEffect != NULL && apParent != NULL)
    {
        cLionChunk *pEffectChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_PARTICLES, apEffect);

        pEffectChunk->Link(apParent);

        for (cParticleDescriptor *pDes = apEffect->mpDescriptors; pDes != NULL; pDes = pDes->mpNext)
        {
            if (pDes->mpParent == NULL)
            {
                ParticleDescriptorHierarchyCreate(pDes, pEffectChunk);
            }
        }
    }
}

/**
  \brief Adds chunks for a geometry effect and its descriptors under a parent.
  \param apEffect  The effect (may be NULL).
  \param apParent  The parent chunk (may be NULL).
*/
// 0x831CC438
void cLionChunkManager::GeomHierarchyCreate(cLionGeomEffect *apEffect, cLionChunk *apParent)
{
    if (apEffect != NULL && apParent != NULL)
    {
        cLionChunk *pEffectChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_GEOM, apEffect);

        pEffectChunk->Link(apParent);

        for (cLionGeomDescriptor *pDes = apEffect->mpDescriptors; pDes != NULL; pDes = pDes->mpNext)
        {
            GeomDescriptorHierarchyCreate(pDes, pEffectChunk);
        }
    }
}

/**
  \brief Adds chunks for a post-processing effect and its descriptors under a parent.
  \param apEffect  The effect (may be NULL).
  \param apParent  The parent chunk (may be NULL).
*/
// 0x831CC4C8
void cLionChunkManager::PostProHierarchyCreate(cLionPostProEffect *apEffect, cLionChunk *apParent)
{
    if (apEffect != NULL && apParent != NULL)
    {
        cLionChunk *pEffectChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_POSTPRO, apEffect);

        pEffectChunk->Link(apParent);

        for (cLionPostProDescriptor *pDes = apEffect->mpDescriptors; pDes != NULL; pDes = pDes->mpNext)
        {
            PostProDescriptorHierarchyCreate(pDes, pEffectChunk);
        }
    }
}

/**
  \brief Adds chunks for a light effect and its descriptors under a parent.
  \param apEffect  The effect (may be NULL).
  \param apParent  The parent chunk (may be NULL).
*/
// 0x831CC558
void cLionChunkManager::LightsHierarchyCreate(cLionLightEffect *apEffect, cLionChunk *apParent)
{
    if (apEffect != NULL && apParent != NULL)
    {
        cLionChunk *pEffectChunk = cLionChunkFactory::ChunkCreate(eLION_CHUNK_LIGHTS, apEffect);

        pEffectChunk->Link(apParent);

        for (cLionLightDescriptor *pDes = apEffect->mpDescriptors; pDes != NULL; pDes = pDes->mpNext)
        {
            LightsDescriptorHierarchyCreate(pDes, pEffectChunk);
        }
    }
}

/**
  \brief Sets a chunk's property, then rebuilds what depends on it (particle descriptors, behaviours and
         materials).
  \param apChunk  The chunk.
  \param apName   The property's name.
  \param apValue  The value (a flag: an unsigned int, set when non-zero; a string: the text, copied).
*/
// 0x831CC5E8
void cLionChunkManager::ChunkSetPropertyValue(const cLionChunk *apChunk, const char *apName, const void *apValue)
{
    sLionMemberToken *pToken = NULL;

    switch (apChunk->mType)
    {
    case eLION_CHUNK_DESCRIPTOR:
        pToken = cLionParticleParser::GetMe()->GetpDescriptorTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_BEHAVIOUR:
        pToken = cLionParticleParser::GetMe()->GetpBehaviourTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_MATERIAL:
        pToken = cLionParticleParser::GetMe()->GetpMaterialTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_WAVEFORM_ALPHA:
    case eLION_CHUNK_WAVEFORM_RGB:
    case eLION_CHUNK_WAVEFORM_X:
    case eLION_CHUNK_WAVEFORM_Y:
    case eLION_CHUNK_WAVEFORM_Z:
    case eLION_CHUNK_GROPER_WAVEFORM_ALPHA:
    case eLION_CHUNK_GROPER_WAVEFORM_ALPHATEST:
    case eLION_CHUNK_GROPER_WAVEFORM_MIPMAPBIAS:
    case eLION_CHUNK_GROPER_WAVEFORM_RGB:
    case eLION_CHUNK_GROPER_WAVEFORM_UV:
        pToken = cLionParticleParser::GetMe()->GetpWaveFormTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_EMITCURVE:
        pToken = cLionParticleParser::GetMe()->GetpEmitCurveTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_TRAJCURVE:
        pToken = cLionParticleParser::GetMe()->GetpTrajCurveTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_POSTPRO_BEHAVIOUR:
        if (apChunk->mpData != NULL)
        {
            pToken = static_cast<cLionPostProBehaviour *>(apChunk->mpData)->GetpTokenTable()->GetpToken(apName);
        }
        break;

    case eLION_CHUNK_GEOM_BEHAVIOUR:
        if (apChunk->mpData != NULL)
        {
            pToken = static_cast<cLionGeomBehaviour *>(apChunk->mpData)->GetpTokenTable()->GetpToken(apName);
        }
        break;

    case eLION_CHUNK_POSTPRO_DESCRIPTOR:
        pToken = cLionPostProParser::GetMe()->GetpDescriptorTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_LIGHT_BEHAVIOUR:
        pToken = cLionLightBehaviour::GetpTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_LIGHT_DESCRIPTOR:
        pToken = cLionLightParser::GetMe()->GetpDescriptorTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER:
        pToken = GROPERS::GetpGroperTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_PASS:
        pToken = GROPERS::GetpGroperPassTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_UV:
        pToken = GROPERS::GetpGroperUVTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_BINDGROUP:
        pToken = GROPERS::GetpGroperBindGroupTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_BINDING:
        pToken = GROPERS::GetpGroperBindingTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GROPER_STATE:
        pToken = GROPERS::GetpGroperStateTokenTable()->GetpToken(apName);
        break;

    case eLION_CHUNK_GEOM_DESCRIPTOR:
        pToken = cLionGeomParser::GetMe()->GetpDescriptorTokenTable()->GetpToken(apName);
        break;

    default:
        break;
    }

    char *pBase = static_cast<char *>(apChunk->mpData);

    if (pToken != NULL && pBase != NULL)
    {
        if (pToken->mType == eLMT_FLAG)
        {
            unsigned int *pFlags = reinterpret_cast<unsigned int *>(pBase + pToken->mOffset);

            if (*static_cast<const unsigned int *>(apValue) != 0)
            {
                *pFlags = pToken->mFlagMask | *pFlags;
            }
            else
            {
                *pFlags = *pFlags & ~pToken->mFlagMask;
            }
        }
        else if (pToken->mType == eLMT_STRING)
        {
            char **ppString = reinterpret_cast<char **>(pBase + pToken->mOffset);
            const char *pText = static_cast<const char *>(apValue);

            LionSmallAlloc::DeAlloc(*ppString);

            char *pCopy = static_cast<char *>(LionSmallAlloc::Alloc(strlen(pText) + 1));

            strcpy(pCopy, pText);
            *reinterpret_cast<char **>(pBase + pToken->mOffset) = pCopy;
        }
        else
        {
            memcpy(pBase + pToken->mOffset, apValue, pToken->GetSize());
        }
    }

    switch (apChunk->mType)
    {
    case eLION_CHUNK_DESCRIPTOR:
        EffectStop(apChunk);
        static_cast<cParticleDescriptor *>(apChunk->mpData)->Build();
        EffectStart(apChunk);
        break;

    case eLION_CHUNK_BEHAVIOUR:
    {
        const cLionChunk *pParent = apChunk->mpParent;

        if (pParent != NULL && pParent->mType == eLION_CHUNK_DESCRIPTOR && pParent->mpData != NULL)
        {
            static_cast<cParticleDescriptor *>(pParent->mpData)->mBlendLast = 0.0f;
        }

        static_cast<cParticleBehaviour *>(apChunk->mpData)->Build();
        break;
    }

    case eLION_CHUNK_MATERIAL:
        static_cast<cParticleMaterial *>(apChunk->mpData)->Build();
        break;

    default:
        break;
    }
}

/**
  \brief Adds a new part (by its chunk type name) to the part a chunk stands for, and a chunk for it as the
         chunk's last child. The effect definition is stopped meanwhile.
  \param apParent  The parent chunk.
  \param apType    The new chunk's type name (ChunkGetType); it must fit the parent's type.
  \param apName    Name of a new effect or plugin descriptor.
  \return          The new chunk, or NULL.
*/
// 0x831CC940
cLionChunk *cLionChunkManager::ChunkAdd(cLionChunk *apParent, const char *apType, const char *apName)
{
    EffectStop(apParent);

    cLionChunk *pChunk = NULL;

    if (apParent != NULL)
    {
        const unsigned int type = sLionChunkTypeTable.GetKey(apType);
        void *pParentData = apParent->mpData;

        switch (type)
        {
        case eLION_CHUNK_PARTICLES:
            if (apParent->mType == eLION_CHUNK_EFFECT)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                cLionParticleEffect *pEffect = cLionParticleEffectManager::GetMe()->EffectCreate(apName);
                pChunk->mpData = pEffect;
                static_cast<cLionEffectDefinition *>(apParent->mpData)->mpParticles = pEffect;
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_POSTPRO:
            if (apParent->mType == eLION_CHUNK_EFFECT)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                cLionPostProEffect *pEffect = cLionPostProEffectManager::GetMe()->EffectCreate(apName);
                pChunk->mpData = pEffect;
                static_cast<cLionEffectDefinition *>(apParent->mpData)->mpPostPro = pEffect;
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_LIGHTS:
            if (apParent->mType == eLION_CHUNK_EFFECT)
            {
                cLionEffectDefinition *pDefinition = static_cast<cLionEffectDefinition *>(pParentData);

                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                cLionLightEffect *pEffect = cLionLightEffectManager::GetMe()->EffectCreate(apName, pDefinition);
                pChunk->mpData = pEffect;
                pDefinition->mpLights = pEffect;
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_DESCRIPTOR:
            if (apParent->mType == eLION_CHUNK_PARTICLES)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cLionParticleEffect *>(pParentData)->DescriptorAdd();
                pChunk->Link(apParent);
            }
            else if (apParent->mType == eLION_CHUNK_DESCRIPTOR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleDescriptor *>(pParentData)->DescriptorAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_BEHAVIOUR:
            if (apParent->mType == eLION_CHUNK_DESCRIPTOR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleDescriptor *>(pParentData)->BehaviourAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_MATERIAL:
            if (apParent->mType == eLION_CHUNK_DESCRIPTOR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleDescriptor *>(pParentData)->MaterialAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_WAVEFORM_ALPHA:
            if (apParent->mType == eLION_CHUNK_BEHAVIOUR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleBehaviour *>(pParentData)->WaveFormAdd(kBEHAVIOUR_WAVE_ALPHA);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_WAVEFORM_RGB:
            if (apParent->mType == eLION_CHUNK_BEHAVIOUR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleBehaviour *>(pParentData)->WaveFormAdd(kBEHAVIOUR_WAVE_RGB);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_WAVEFORM_X:
            if (apParent->mType == eLION_CHUNK_BEHAVIOUR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleBehaviour *>(pParentData)->WaveFormAdd(kBEHAVIOUR_WAVE_X);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_WAVEFORM_Y:
            if (apParent->mType == eLION_CHUNK_BEHAVIOUR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleBehaviour *>(pParentData)->WaveFormAdd(kBEHAVIOUR_WAVE_Y);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_WAVEFORM_Z:
            if (apParent->mType == eLION_CHUNK_BEHAVIOUR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleBehaviour *>(pParentData)->WaveFormAdd(kBEHAVIOUR_WAVE_Z);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_EMITCURVE:
            if (apParent->mType == eLION_CHUNK_BEHAVIOUR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleBehaviour *>(pParentData)->EmitCurveAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_TRAJCURVE:
            if (apParent->mType == eLION_CHUNK_BEHAVIOUR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cParticleBehaviour *>(pParentData)->TrajectoryCurveAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_POSTPRO_BEHAVIOUR:
            if (apParent->mType == eLION_CHUNK_POSTPRO_DESCRIPTOR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cLionPostProDescriptor *>(pParentData)->BehaviourAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_POSTPRO_DESCRIPTOR:
            if (apParent->mType == eLION_CHUNK_POSTPRO)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cLionPostProEffect *>(pParentData)->DescriptorAdd(apName);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_LIGHT_BEHAVIOUR:
            if (apParent->mType == eLION_CHUNK_LIGHT_DESCRIPTOR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cLionLightDescriptor *>(pParentData)->BehaviourAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_LIGHT_DESCRIPTOR:
            if (apParent->mType == eLION_CHUNK_LIGHTS)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cLionLightEffect *>(pParentData)->DescriptorAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_PASS:
            if (apParent->mType == eLION_CHUNK_GROPER)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroper *>(pParentData)->PassAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_UV:
            if (apParent->mType == eLION_CHUNK_GROPER_PASS)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroperPass *>(pParentData)->UVAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_BINDING:
            if (apParent->mType == eLION_CHUNK_GROPER_BINDGROUP)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroperBindGroup *>(pParentData)->BindAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_STATE:
            if (apParent->mType == eLION_CHUNK_GROPER_BINDING)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroperBinding *>(pParentData)->StateAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_WAVEFORM_ALPHA:
            if (apParent->mType == eLION_CHUNK_GROPER_PASS)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroperPass *>(pParentData)->WaveFormAdd(eGROPER_PASSWAVE_ALPHA);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_WAVEFORM_ALPHATEST:
            if (apParent->mType == eLION_CHUNK_GROPER_PASS)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroperPass *>(pParentData)->WaveFormAdd(eGROPER_PASSWAVE_ALPHATEST);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_WAVEFORM_MIPMAPBIAS:
            if (apParent->mType == eLION_CHUNK_GROPER_PASS)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroperPass *>(pParentData)->WaveFormAdd(eGROPER_PASSWAVE_MIPMAPBIAS);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_WAVEFORM_RGB:
            if (apParent->mType == eLION_CHUNK_GROPER_PASS)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroperPass *>(pParentData)->WaveFormAdd(eGROPER_PASSWAVE_RGB);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GROPER_WAVEFORM_UV:
            if (apParent->mType == eLION_CHUNK_GROPER_UV)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cGroperUV *>(pParentData)->WaveFormAdd();
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GEOM_DESCRIPTOR:
            if (apParent->mType == eLION_CHUNK_GEOM)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cLionGeomEffect *>(pParentData)->DescriptorAdd(apName);
                pChunk->Link(apParent);
            }
            break;

        case eLION_CHUNK_GEOM_BEHAVIOUR:
            if (apParent->mType == eLION_CHUNK_GEOM_DESCRIPTOR)
            {
                pChunk = cLionChunkFactory::ChunkCreate(type, NULL);
                pChunk->mpData = static_cast<cLionGeomDescriptor *>(pParentData)->BehaviourAdd();
                pChunk->Link(apParent);
            }
            break;

        default:
            break;
        }
    }

    EffectStart(apParent);

    return pChunk;
}

/**
  \brief Removes the part a chunk stands for from its owner and frees the chunk (not its children). The
         effect definition is stopped meanwhile.
  \param apChunk  The chunk (may be NULL).
*/
// 0x831CCF98
void cLionChunkManager::ChunkRemove(cLionChunk *apChunk)
{
    if (apChunk == NULL)
    {
        return;
    }

    cLionChunk *pParent = apChunk->mpParent;

    EffectStop(pParent);

    // The particle parts below a descriptor or behaviour do not check for a parent (the binary reads it).
    switch (apChunk->mType)
    {
    case eLION_CHUNK_GEOM:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_EFFECT && pParent->mpData != NULL)
        {
            static_cast<cLionEffectDefinition *>(pParent->mpData)->mpGeom = NULL;
        }

        cLionGeomEffectManager::GetMe()->EffectDestroy(static_cast<cLionGeomEffect *>(apChunk->mpData));
        break;

    case eLION_CHUNK_PARTICLES:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_EFFECT && pParent->mpData != NULL)
        {
            static_cast<cLionEffectDefinition *>(pParent->mpData)->mpParticles = NULL;
        }

        cLionParticleEffectManager::GetMe()->EffectDestroy(static_cast<cLionParticleEffect *>(apChunk->mpData));
        break;

    case eLION_CHUNK_POSTPRO:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_EFFECT && pParent->mpData != NULL)
        {
            static_cast<cLionEffectDefinition *>(pParent->mpData)->mpPostPro = NULL;
        }

        cLionPostProEffectManager::GetMe()->EffectDestroy(static_cast<cLionPostProEffect *>(apChunk->mpData));
        break;

    case eLION_CHUNK_LIGHTS:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_EFFECT && pParent->mpData != NULL)
        {
            static_cast<cLionEffectDefinition *>(pParent->mpData)->mpLights = NULL;
        }

        cLionLightEffectManager::GetMe()->EffectDestroy(static_cast<cLionLightEffect *>(apChunk->mpData));
        break;

    case eLION_CHUNK_DESCRIPTOR:
        if (pParent != NULL)
        {
            if (pParent->mType == eLION_CHUNK_PARTICLES)
            {
                static_cast<cLionParticleEffect *>(pParent->mpData)->DescriptorRemove(static_cast<cParticleDescriptor *>(apChunk->mpData));
            }
            else if (pParent->mType == eLION_CHUNK_DESCRIPTOR)
            {
                static_cast<cParticleDescriptor *>(pParent->mpData)->DescriptorRemove(static_cast<cParticleDescriptor *>(apChunk->mpData));
            }
        }
        break;

    case eLION_CHUNK_BEHAVIOUR:
        if (pParent->mType == eLION_CHUNK_DESCRIPTOR)
        {
            static_cast<cParticleDescriptor *>(pParent->mpData)->BehaviourRemove(static_cast<cParticleBehaviour *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_MATERIAL:
        if (pParent->mType == eLION_CHUNK_DESCRIPTOR)
        {
            static_cast<cParticleDescriptor *>(pParent->mpData)->MaterialRemove(static_cast<cParticleMaterial *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_WAVEFORM_ALPHA:
        if (pParent->mType == eLION_CHUNK_BEHAVIOUR)
        {
            static_cast<cParticleBehaviour *>(pParent->mpData)->WaveFormRemove(kBEHAVIOUR_WAVE_ALPHA);
        }
        break;

    case eLION_CHUNK_WAVEFORM_RGB:
        if (pParent->mType == eLION_CHUNK_BEHAVIOUR)
        {
            static_cast<cParticleBehaviour *>(pParent->mpData)->WaveFormRemove(kBEHAVIOUR_WAVE_RGB);
        }
        break;

    case eLION_CHUNK_WAVEFORM_X:
        if (pParent->mType == eLION_CHUNK_BEHAVIOUR)
        {
            static_cast<cParticleBehaviour *>(pParent->mpData)->WaveFormRemove(kBEHAVIOUR_WAVE_X);
        }
        break;

    case eLION_CHUNK_WAVEFORM_Y:
        if (pParent->mType == eLION_CHUNK_BEHAVIOUR)
        {
            static_cast<cParticleBehaviour *>(pParent->mpData)->WaveFormRemove(kBEHAVIOUR_WAVE_Y);
        }
        break;

    case eLION_CHUNK_WAVEFORM_Z:
        if (pParent->mType == eLION_CHUNK_BEHAVIOUR)
        {
            static_cast<cParticleBehaviour *>(pParent->mpData)->WaveFormRemove(kBEHAVIOUR_WAVE_Z);
        }
        break;

    case eLION_CHUNK_EMITCURVE:
        if (pParent->mType == eLION_CHUNK_BEHAVIOUR)
        {
            static_cast<cParticleBehaviour *>(pParent->mpData)->EmitCurveRemove();
        }
        break;

    case eLION_CHUNK_TRAJCURVE:
        if (pParent->mType == eLION_CHUNK_BEHAVIOUR)
        {
            static_cast<cParticleBehaviour *>(pParent->mpData)->TrajectoryCurveRemove();
        }
        break;

    case eLION_CHUNK_POSTPRO_BEHAVIOUR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_POSTPRO_DESCRIPTOR)
        {
            static_cast<cLionPostProDescriptor *>(pParent->mpData)->BehaviourRemove(static_cast<cLionPostProBehaviour *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_POSTPRO_DESCRIPTOR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_POSTPRO)
        {
            static_cast<cLionPostProEffect *>(pParent->mpData)->DescriptorRemove(static_cast<cLionPostProDescriptor *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_LIGHT_BEHAVIOUR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_LIGHT_DESCRIPTOR)
        {
            static_cast<cLionLightDescriptor *>(pParent->mpData)->BehaviourRemove(static_cast<cLionLightBehaviour *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_LIGHT_DESCRIPTOR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_LIGHTS)
        {
            static_cast<cLionLightEffect *>(pParent->mpData)->DescriptorRemove(static_cast<cLionLightDescriptor *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_PASS:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER)
        {
            static_cast<cGroper *>(pParent->mpData)->PassRemove(static_cast<cGroperPass *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_UV:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER_PASS)
        {
            static_cast<cGroperPass *>(pParent->mpData)->UVRemove(static_cast<cGroperUV *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_BINDING:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER_BINDGROUP)
        {
            static_cast<cGroperBindGroup *>(pParent->mpData)->BindRemove(static_cast<cGroperBinding *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_STATE:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER_BINDING)
        {
            static_cast<cGroperBinding *>(pParent->mpData)->StateRemove(static_cast<cGroperState *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GROPER_WAVEFORM_ALPHA:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER_PASS)
        {
            static_cast<cGroperPass *>(pParent->mpData)->WaveFormRemove(eGROPER_PASSWAVE_ALPHA);
        }
        break;

    case eLION_CHUNK_GROPER_WAVEFORM_ALPHATEST:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER_PASS)
        {
            static_cast<cGroperPass *>(pParent->mpData)->WaveFormRemove(eGROPER_PASSWAVE_ALPHATEST);
        }
        break;

    case eLION_CHUNK_GROPER_WAVEFORM_MIPMAPBIAS:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER_PASS)
        {
            static_cast<cGroperPass *>(pParent->mpData)->WaveFormRemove(eGROPER_PASSWAVE_MIPMAPBIAS);
        }
        break;

    case eLION_CHUNK_GROPER_WAVEFORM_RGB:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER_PASS)
        {
            static_cast<cGroperPass *>(pParent->mpData)->WaveFormRemove(eGROPER_PASSWAVE_RGB);
        }
        break;

    case eLION_CHUNK_GROPER_WAVEFORM_UV:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GROPER_UV)
        {
            static_cast<cGroperUV *>(pParent->mpData)->WaveFormRemove();
        }
        break;

    case eLION_CHUNK_GEOM_DESCRIPTOR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GEOM)
        {
            static_cast<cLionGeomEffect *>(pParent->mpData)->DescriptorRemove(static_cast<cLionGeomDescriptor *>(apChunk->mpData));
        }
        break;

    case eLION_CHUNK_GEOM_BEHAVIOUR:
        if (pParent != NULL && pParent->mType == eLION_CHUNK_GEOM_DESCRIPTOR)
        {
            static_cast<cLionGeomDescriptor *>(pParent->mpData)->BehaviourRemove(static_cast<cLionGeomBehaviour *>(apChunk->mpData));
        }
        break;

    default:
        break;
    }

    cLionChunkFactory::ChunkDestroy(apChunk);

    EffectStart(pParent);
}

/**
  \brief Builds the chunk tree of an effect definition (particles, geometry, post-processing and lights)
         unless it has one.
  \param apDefinition  The definition (may be NULL).
*/
// 0x831CD508
void cLionChunkManager::ChunkHierarchyCreate(cLionEffectDefinition *apDefinition)
{
    if (apDefinition == NULL)
    {
        return;
    }

    for (cLionChunk *pRoot = mpChunks; pRoot != NULL; pRoot = pRoot->mpNext)
    {
        if (pRoot->mpData == apDefinition)
        {
            return;
        }
    }

    cLionChunk *pRoot = cLionChunkFactory::ChunkCreate(eLION_CHUNK_EFFECT, apDefinition);

    pRoot->mpNext = mpChunks;
    mpChunks = pRoot;

    ParticleHierarchyCreate(apDefinition->mpParticles, pRoot);
    GeomHierarchyCreate(apDefinition->mpGeom, pRoot);
    PostProHierarchyCreate(apDefinition->mpPostPro, pRoot);
    LightsHierarchyCreate(apDefinition->mpLights, pRoot);
}

/**
  \brief Builds an effect definition's chunk tree if needed.
  \param apDefinition  The definition.
  \return              The first root chunk of the manager (see the cGroper overload).
*/
// 0x831CD5B0
cLionChunk *cLionChunkManager::ChunkGetRoot(cLionEffectDefinition *apDefinition)
{
    ChunkHierarchyCreate(apDefinition);
    return mpChunks;
}
