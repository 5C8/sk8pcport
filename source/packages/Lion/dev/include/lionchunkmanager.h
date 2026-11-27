// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionChunkManager: Lion effect chunk hierarchy manager.

#ifndef LIONCHUNKMANAGER_H
#define LIONCHUNKMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cGroper;
class cGroperBindGroup;
class cKeyStringTable;
class cLionChunk;
class cLionEffectDefinition;
class cLionGeomDescriptor;
class cLionGeomEffect;
class cLionGeomPlugin;
class cLionLightDescriptor;
class cLionLightEffect;
class cLionParticleEffect;
class cLionPostProDescriptor;
class cLionPostProEffect;
class cLionPostProPlugin;
class cParticleDescriptor;
struct sLionMemberToken;

/// Singleton (GetMe) that builds Lion's chunk hierarchy for effect definitions and gropers and answers
/// queries on it: chunk tree navigation, typed and key-framed properties, key string tables, and the
/// geometry and post-processing plugins.
class cLionChunkManager
{
    static cLionChunkManager mSingleton;
    EA::Allocator::ITaggedAllocator *mpAllocator;
    cLionChunk *mpChunks;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    void ChunkHierarchyCreate(cGroperBindGroup *);

    void ChunkHierarchyCreate(cGroper *);

    void ChunkHierarchyCreate(cLionEffectDefinition *);

    void ChunkHierarchyDestroy(cGroperBindGroup *);

    void ChunkHierarchyDestroy(cGroper *);

    void ChunkHierarchyDestroy(cLionEffectDefinition *);

    cLionChunk *ChunkGetRoot(cGroperBindGroup *);

    cLionChunk *ChunkGetRoot(cGroper *);

    cLionChunk *ChunkGetRoot(cLionEffectDefinition *);

    cLionChunk *ChunkGetNext(const cLionChunk *);

    cLionChunk *ChunkGetChild(const cLionChunk *);

    const char *ChunkGetType(const cLionChunk *);

    void ChunkDec(cLionChunk *);

    void ChunkInc(cLionChunk *);

    cLionChunk *ChunkAdd(cLionChunk *, const char *, const char *);

    void ChunkRemove(cLionChunk *);

    float ChunkGetDuration(const cLionChunk *);

    void *ChunkGetPropertyValue(const cLionChunk *, const char *);

    void ChunkSetPropertyValue(const cLionChunk *, const char *, const void *);

    bool ChunkIsPropertyKeyFramable(const cLionChunk *, const char *);

    unsigned int ChunkGetPropertyKeyFrameCount(const cLionChunk *, const char *);

    float *ChunkGetPropertyKeyFrameTimes(const cLionChunk *, const char *);

    void *ChunkGetPropertyKeyFrameValue(const cLionChunk *, const char *, const unsigned int);

    void ChunkSetPropertyKeyFrames(const cLionChunk *, const char *, const float *, const void *, const unsigned int);

    cLionPostProPlugin *ChunkGetpPostProPlugin(const cLionChunk *);

    cLionPostProPlugin *PostProPluginGetFirst();

    cLionPostProPlugin *PostProPluginGetNext(const cLionPostProPlugin *);

    const char *PostProPluginGetName(const cLionPostProPlugin *);

    cLionGeomPlugin *ChunkGetpGeomPlugin(const cLionChunk *);

    cLionGeomPlugin *GeomPluginGetFirst();

    cLionGeomPlugin *GeomPluginGetNext(const cLionGeomPlugin *);

    const char *GeomPluginGetName(const cLionGeomPlugin *);

    sLionMemberToken *PropertyGetFirst(const char *);

    sLionMemberToken *PropertyGetFirst(const cLionChunk *);

    sLionMemberToken *PropertyGetNext(const sLionMemberToken *);

    const char *PropertyGetType(const sLionMemberToken *);

    const char *PropertyGetName(const sLionMemberToken *);

    cKeyStringTable *PropertyGetKeyStringTable(sLionMemberToken *);

    unsigned int KeyStringTableGetCount(cKeyStringTable *);

    const char *KeyStringTableGetString(cKeyStringTable *, const unsigned int);

    unsigned int KeyStringTableGetKey(cKeyStringTable *, const unsigned int);

    // 0x831CA4A0
    EA::Allocator::ITaggedAllocator *GetpAllocator()
    {
        return mpAllocator;
    }

    // 0x82A3CA08
    static cLionChunkManager *GetMe()
    {
        return &cLionChunkManager::mSingleton;
    }

private:
    void EffectStop(const cLionChunk *);

    void EffectStart(const cLionChunk *);

    cLionChunk *ChunkFindUp(const cLionChunk *, const unsigned int);

    void ChunkGroupDeAlloc(cLionChunk *);

    void ParticleHierarchyCreate(cLionParticleEffect *, cLionChunk *);

    void ParticleDescriptorHierarchyCreate(cParticleDescriptor *, cLionChunk *);

    void GeomHierarchyCreate(cLionGeomEffect *, cLionChunk *);

    void GeomDescriptorHierarchyCreate(cLionGeomDescriptor *, cLionChunk *);

    void PostProHierarchyCreate(cLionPostProEffect *, cLionChunk *);

    void PostProDescriptorHierarchyCreate(cLionPostProDescriptor *, cLionChunk *);

    void LightsHierarchyCreate(cLionLightEffect *, cLionChunk *);

    void LightsDescriptorHierarchyCreate(cLionLightDescriptor *, cLionChunk *);

    unsigned int ChunkGetLevelCount(const cLionChunk *, const unsigned int);

    unsigned int ChunkGetTotalCount(const cLionChunk *, const unsigned int);
};

#endif // LIONCHUNKMANAGER_H
