// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACPresEntity: the create-a-character skater entity (morph blend jobs, animation, snapshot).

#ifndef PRESENTATION_CAC_CACPRESENTITY_H
#define PRESENTATION_CAC_CACPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/simplepresentity.h"
#include "command/commanddata.h"
#include "EASTL/bitset.h"
#include "render/RenderView.h"
#include "recipes/characterschema.h"                    // Schema::tModel, xcore::xmap

namespace Sk8 {

/// The vertex buffers of one blend-shape (morph) job: the blend target offset buffers with their
/// batch iterators, the mesh written to and the source and destination work buffers.
struct BlendVertexBuffers_t
{
    eastl::vector<renderengine::VertexBuffer *,eastl::allocator> arrVBBlendOffsets;
    eastl::vector<renderengine::VertexBuffer::BatchIterator,eastl::allocator> arrVBBIBlendOffsets;
    unsigned int nNumTargets;
    renderengine::VertexBuffer *vbDstMesh;
    char *vbSrcWorkBuffer;
    char *vbDstWorkBuffer;
};

/// One CAC blend-shape job (CACPresEntity head and body blend job maps): its job parameters,
/// vertex buffers and the EA::Jobs job that runs it.
struct BlendJob_t
{
    BlendJobParams_t blendJobParams;
    BlendVertexBuffers_t blendVBParams;
    EA::Jobs::Job *pBlendJob;
};

} // namespace Sk8

namespace EA {
namespace Jobs {

class Job;

} // namespace Jobs
} // namespace EA

namespace Schema {

class CharacterSchema;

} // namespace Schema

namespace Sk8 {
namespace Job {

class cJobCodeHandle;

} // namespace Job
} // namespace Sk8

namespace renderengine {

class VertexDescriptor;

} // namespace renderengine

namespace Sk8 {

/// The create-a-character skater: its recipe's models with per-instance head and body morph blend jobs, the
/// CaC skater animation and cloth, and the snapshot (thumbnail) render encoded as a JPEG.
class CACPresEntity : public SimplePresEntity
{
    unsigned int *msBoneRemapTable[64];
    eastl::vector<pegasus::tRModelData *,eastl::allocator> m_arrpSrcModelData;
    rw::math::vpu::Matrix44 *mInvBindPoseBuffer;
    bool mHeadMorphed;
    bool mBodyMorphed;
    Job::cJobCodeHandle *m_pBlendJobCode;
    MorphInfo m_MorphInfo;
    xcore::xmap<assman::cAssetID,Schema::tModel,38,0,eastl::less<assman::cAssetID> > m_Models;
    eastl::hash_map<pegasus::tInstance *,eastl::vector<BlendJob_t,eastl::allocator>,eastl::hash<pegasus::tInstance *>,eastl::equal_to<pegasus::tInstance *>,eastl::allocator,0> m_HeadBlendJobsMap;
    eastl::hash_map<pegasus::tInstance *,eastl::vector<BlendJob_t,eastl::allocator>,eastl::hash<pegasus::tInstance *>,eastl::equal_to<pegasus::tInstance *>,eastl::allocator,0> m_BodyBlendJobsMap;

public:
    CACPresEntity();

    virtual ~CACPresEntity();

    void Morph(const tMorphInfo &vMorphInfo);

    virtual void Init(Schema::CharacterSchema *recipe);

    virtual void Update();

    void RemoveInstanceList(xcore::xvector<pegasus::tInstance *,38,0> &OldInstanceList);

    void AddInstanceList(xcore::xvector<pegasus::tInstance *,38,0> &NewInstanceList);

    void UpdateRecipe(xcore::xvector<pegasus::tInstance *,38,0> &OldInstanceList, xcore::xvector<pegasus::tInstance *,38,0> &NewInstanceList);

    // 0x82E3A9D0
    virtual bool IsCACPresEntity()
    {
        return true;
    }

    void TakeSnapShot();

    assman::cAssetID GenerateSnapShotJPEG();

    void DebugRenderSnapShot();

    virtual const xcore::xvector<SORT_KEY_TYPE,37,0> &GetMtlSrtKeyList();

    virtual void BindConstants();

    void Finalize();

    void StartMorphJobs();

    // 0x82DF2480
    rw::math::vpu::Matrix44 *GetInvBPBuffer()
    {
        return mInvBindPoseBuffer;
    }

private:
    void InitInstanceListBlendJobs(xcore::xvector<pegasus::tInstance *,38,0> &tInstanceList);

    void ShutdownBlendJobs();

    void InitBlendJob(pegasus::tInstance *pInstance, bool bIsHead);

    void DestroyBlendJob(pegasus::tInstance *pInstance);

    void CreateBlendJob(eastl::vector<BlendJob_t,eastl::allocator> &arrMdlBlendJobs, pegasus::tRModelData *pModel, bool bIsHead);

    void DeleteBlendJob(eastl::vector<BlendJob_t,eastl::allocator> &arrMdlBlendJobs);

    void FireMorphJob(EA::Jobs::Job *pBlendJob, BlendJobParams_t &blendJobParams);

    void UpdateSourceModels(eastl::hash_map<pegasus::tInstance *,eastl::vector<BlendJob_t,eastl::allocator>,eastl::hash<pegasus::tInstance *>,eastl::equal_to<pegasus::tInstance *>,eastl::allocator,0> &blendJobsMap);

    xcore::tRGBA GetSnapShotBGColour();

    void CreateModelList(xcore::xmap<Util::PooledString,Schema::tComponent *,38,0,eastl::less<Util::PooledString> > &);

    MorphType GetMorphType(pegasus::tInstance *pInstance);

    void MorphParts(eastl::hash_map<pegasus::tInstance *,eastl::vector<BlendJob_t,eastl::allocator>,eastl::hash<pegasus::tInstance *>,eastl::equal_to<pegasus::tInstance *>,eastl::allocator,0> &blendJobsMap, bool bIsHead);

    virtual void DebugRender();

    void SetupSnapshotCamera();

    void InitAnimation();

    void UpdateAnimation();

    void FinalizeCloth();
};

} // namespace Sk8

unsigned int GetNumMorphTargets(pegasus::tRModelData *pModel);

void GetVertexDescData(renderengine::VertexDescriptor *pvDescriptor, Sk8::VertexDescData &vDescData);

int ConvertGUIDtoHex(unsigned __int64 guid, char *str);

#endif // PRESENTATION_CAC_CACPRESENTITY_H
