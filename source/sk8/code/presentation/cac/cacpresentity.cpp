// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACPresEntity: the create-a-character skater entity: head and body morph blend jobs, CaC
/// animation pose, cloth effects and the snapshot (thumbnail) render encoded as a JPEG.

#include "cacpresentity.h"

#include "morph.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "generated/attribsys/classes/cac_snapshot.h"
#include "job/jobloader.h"
#include "job/jobmanager.h"
#include "job_manager/job.h"
#include "job_manager/job_scheduler.h"
#include "pegasus/rblendshapedata.h"
#include "presentation/presentation.h"
#include "presentation/presentationhelper.h"
#include "render/imageoperateman.h"
#include "render/jpeg.h"
#include "render/modelinstance.h"
#include "render/renderhelper.h"
#include "render/simpledraw.h"
#include "renderengine/meshhelper.h"
#include "renderengine/texturehelper.h"
#include "ropa/Effect.h"
#include "ropa/ROPAManager.h"
#include "scaffold/attrib/attribsysutils.h"

#include <d3d9.h>
#include <string.h>
#include <xtl.h>

// Most blend shapes (morph targets) a mesh can have: the size of BlendJobParams_t::vBlendOffsets.
#define MAX_BLENDTARGETS 10

typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > JobManagerHolder;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorHolder;
typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

namespace Sk8 {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

/// The blend jobs of each model instance (a CACPresEntity has one map for the head, one for the body).
typedef eastl::hash_map<pegasus::tInstance *,eastl::vector<BlendJob_t,eastl::allocator>,eastl::hash<pegasus::tInstance *>,eastl::equal_to<pegasus::tInstance *>,eastl::allocator,0> CACBlendJobsMap;

/// Vertex buffers already given a blend job (several meshes of a model can share one buffer).
typedef eastl::hash_map<renderengine::VertexBuffer *,renderengine::VertexBuffer *> CACVertexBufferMap;

enum
{
    // Entries of msBoneRemapTable: the most parts a model can have.
    kMaxBoneRemapTables = 64,
    // Body morphs: the first four torso morph weights drive the body blend shapes (and their cloth).
    kNumBodyMorphs = 4,
    // Head morphs: all eight head morph weights.
    kNumHeadMorphs = 8,
};

} // namespace Sk8

#line 47
static cVarBoolRef kUseCACNewMorph("Render", "kUseCACNewMorph", "Use new morph method", false, NULL);

namespace Sk8 {

/**
  \brief Builds an entity of type eEntTypCAC with no blend jobs, pose buffers or bone remap tables.
*/
// 0x82E3A9E0
CACPresEntity::CACPresEntity()
{
    m_EntityType = eEntTypCAC;
    poseBuffer = NULL;
    mInvBindPoseBuffer = NULL;
    m_pBlendJobCode = NULL;
    rw::core::stdc::MemClear(msBoneRemapTable, sizeof(msBoneRemapTable));
    mHeadMorphed = false;
    mBodyMorphed = false;
}

/**
  \brief Deletes the blend jobs, the inverse bind pose buffer and the bone remap tables.
*/
// 0x82E3A8C0
CACPresEntity::~CACPresEntity()
{
    ShutdownBlendJobs();
    delete[] mInvBindPoseBuffer;

    for (unsigned int i = 0; i < kMaxBoneRemapTables; ++i)
    {
        if (msBoneRemapTable[i] != NULL)
            delete[] msBoneRemapTable[i];
    }
}

/**
  \brief Sets the entity up from a recipe: loads the morph job code, creates the blend jobs and
         model instances of the recipe's first LOD, morphs them to the neutral weights (0.5) and
         sets up the animation.
  \param recipe  The character recipe (nothing is done for NULL).
*/
// 0x82E3A440
#line 81
void CACPresEntity::Init(Schema::CharacterSchema *recipe)
{
    if (recipe != NULL)
    {
        m_Recipe = recipe;
        m_uiCurrLODLvl = 0;

        // The morph job is a function linked into the game, not code loaded from a job file.
        m_pBlendJobCode = JobManagerHolder::Get().LoadJobCode(
            reinterpret_cast<void (*)(unsigned int, unsigned int, unsigned int, unsigned int)>(MorphJob),
            "morph");
#line 95
        XCORE_ASSERT(m_pBlendJobCode != NULL);

        m_Recipe->Lock(__FILE__, __LINE__);

        xcore::xmap<Util::PooledString,Schema::tComponent *,38,0,eastl::less<Util::PooledString> > recipeComponents = recipe->GetComponents();

        xcore::xvector<pegasus::tInstance *,38,0> tInstanceList;
        tInstanceList = m_Recipe->GetAllTInstancesOfLod(0);

        const unsigned int numInstances = tInstanceList.size();
        if (numInstances != 0)
        {
            InitInstanceListBlendJobs(tInstanceList);

            AddModelInstances(const_cast<const pegasus::tInstance **>(&tInstanceList[0]), numInstances);
        }

        // Every morph starts at its neutral weight.
        for (unsigned int i = 0; i < kNumHeadMorphs; ++i)
        {
            m_MorphInfo.m_HeadMorphInfo[i] = m_MorphInfo.m_TorsoMorphInfo[i] = 0.5f;
        }

        MorphParts(m_BodyBlendJobsMap, false);
        MorphParts(m_HeadBlendJobsMap, true);

        m_Recipe->Unlock();

        InitAnimation();
    }
}

/**
  \brief Builds the bone remap table of each model part against the CaC skeleton ("CACAnimationDB")
         and the inverse bind pose matrices of its bones.
*/
// 0x82E25DB8
#line 129
void CACPresEntity::InitAnimation()
{
    const Anim::DataBase *dataBase = TheDataBaseManager::Get().GetDataBase(Util::FastString<36>("CACAnimationDB"));
    if (dataBase != NULL)
    {
        unsigned int maxBone;

        const Anim::HierarchyData *hierarchy = dataBase->GetHierarchy();
        for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
        {
            if (msBoneRemapTable[i] != NULL)
                delete[] msBoneRemapTable[i];

            msBoneRemapTable[i] = RemapBones(m_vLODMdlInstances[m_uiCurrLODLvl][i].GetModel(), maxBone, hierarchy, "Hips");
        }

        mInvBindPoseBuffer = new (kMemCategory_CAC, "invBindPoseBuffer", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44[hierarchy->mNbBones];
        FillInvBPBuffer(m_vLODMdlInstances[m_uiCurrLODLvl], m_uiLODNumParts[m_uiCurrLODLvl], hierarchy, mInvBindPoseBuffer, "Hips");
    }
}

/**
  \brief Creates the head or body blend jobs of every morphed instance of a list.
  \param tInstanceList  The model instances.
*/
// 0x82E3A060
void CACPresEntity::InitInstanceListBlendJobs(xcore::xvector<pegasus::tInstance *,38,0> &tInstanceList)
{
    const unsigned int numInstances = tInstanceList.size();

    for (unsigned int i = 0; i < numInstances; ++i)
    {
        pegasus::tInstance *pInstance = tInstanceList[i];
        MorphType morphType = GetMorphType(pInstance);

        if (pInstance != NULL && pInstance->m_pRModel != NULL && morphType != MORPH_TYPE_NONE)
            InitBlendJob(pInstance, morphType == MORPH_TYPE_HEAD);
    }
}

/**
  \brief Deletes every head and body blend job and empties both maps.
*/
// 0x82E37FE8
void CACPresEntity::ShutdownBlendJobs()
{
    CACBlendJobsMap::iterator iterBlendJobs = m_HeadBlendJobsMap.begin();
    CACBlendJobsMap::iterator iterEnd = m_HeadBlendJobsMap.end();

    while (iterBlendJobs != iterEnd)
    {
        DeleteBlendJob(iterBlendJobs->second);
        ++iterBlendJobs;
    }

    m_HeadBlendJobsMap.clear();

    iterBlendJobs = m_BodyBlendJobsMap.begin();
    iterEnd = m_BodyBlendJobsMap.end();

    while (iterBlendJobs != iterEnd)
    {
        DeleteBlendJob(iterBlendJobs->second);
        ++iterBlendJobs;
    }

    m_BodyBlendJobsMap.clear();
}

} // namespace Sk8

/**
  \brief The number of blend shapes (morph targets) of a model's first mesh.
*/
// 0x82DF2528
#line 190
unsigned int GetNumMorphTargets(pegasus::tRModelData *pModel)
{
    return pModel->m_pMeshTable->m_pMesh->m_uiNumBlendShapes;
}

namespace Sk8 {

/**
  \brief Creates the blend jobs of an instance and adds them to the head or body blend job map.
  \param pInstance  The model instance (it must have a render model).
  \param bIsHead    Whether it is a head (morphed by the head weights) or a body part.
*/
// 0x82E39AA0
#line 197
void CACPresEntity::InitBlendJob(pegasus::tInstance *pInstance, bool bIsHead)
{
    XCORE_ASSERT(pInstance != NULL);
    XCORE_ASSERT(pInstance->m_pRModel != NULL);

    pegasus::tRModelData *pModel = pInstance->m_pRModel;
    eastl::vector<BlendJob_t,eastl::allocator> mdlJobParams;

    CreateBlendJob(mdlJobParams, pModel, bIsHead);

    if (bIsHead)
        m_HeadBlendJobsMap.insert(eastl::make_pair(pInstance, mdlJobParams));
    else
        m_BodyBlendJobsMap.insert(eastl::make_pair(pInstance, mdlJobParams));
}

/**
  \brief Deletes the blend jobs of an instance and removes it from the body or head blend job map.
  \param pInstance  The model instance.
*/
// 0x82E381B0
#line 218
void CACPresEntity::DestroyBlendJob(pegasus::tInstance *pInstance)
{
    CACBlendJobsMap *blendJobsMap = &m_BodyBlendJobsMap;
    CACBlendJobsMap::iterator blendJobsIter = blendJobsMap->find(pInstance);

    // Not a body part: look for it among the heads.
    if (blendJobsIter == blendJobsMap->end())
    {
        blendJobsMap = &m_HeadBlendJobsMap;
        blendJobsIter = blendJobsMap->find(pInstance);
    }

    if (blendJobsIter != blendJobsMap->end())
    {
        DeleteBlendJob(blendJobsIter->second);
        blendJobsMap->erase(blendJobsIter);
    }
}

} // namespace Sk8

/**
  \brief Reads the position and normal formats and offsets and the vertex stride of a vertex
         declaration.
  \param pvDescriptor  The vertex declaration.
  \param vDescData     Receives the layout.
*/
// 0x82DFA8C0
#line 241
void GetVertexDescData(renderengine::VertexDescriptor *pvDescriptor, Sk8::VertexDescData &vDescData)
{
    XCORE_ASSERT(pvDescriptor != NULL);

    renderengine::VertexDescriptor::Parameters vdParams;
    pvDescriptor->GetParameters(vdParams);

    const unsigned int numElements = pvDescriptor->GetNumElements();
    for (unsigned int i = 0; i < numElements; ++i)
    {
        Sk8::Render::VFormat format = Sk8::Render::GetVFormatfromREVormat(vdParams.GetElementFormat(i));
        int type = vdParams.GetElementType(i);
        unsigned int offset = vdParams.GetElementOffset(i);

        switch (type)
        {
        case renderengine::VertexDescriptor::ELEMENTTYPE_XYZ:
        case renderengine::VertexDescriptor::ELEMENTTYPE_XYZRHW:
            vDescData.uiPosOffset = offset;
            vDescData.posFormat = format;
            break;

        case renderengine::VertexDescriptor::ELEMENTTYPE_NORMAL:
            vDescData.uiNormOffset = offset;
            vDescData.normFormat = format;
            break;

        default:
            break;
        }
    }

    vDescData.uiStride = pvDescriptor->GetStride();
}

namespace Sk8 {

/**
  \brief Creates the blend job of each mesh of a model that has blend shapes: locks the blend shape
         vertex buffers (they stay locked while the job exists), allocates the source and
         destination work buffers (both filled with the mesh's vertices) and the EA::Jobs::Job.
         A vertex buffer shared by several meshes gets one job only.
  \param arrMdlBlendJobs  Receives the blend jobs.
  \param pModel           The render model.
  \param bIsHead          Whether the job blends with the head weights or the torso weights.
*/
// 0x82E39088
#line 282
void CACPresEntity::CreateBlendJob(eastl::vector<BlendJob_t,eastl::allocator> &arrMdlBlendJobs, pegasus::tRModelData *pModel, bool bIsHead)
{
    renderengine::MeshHelper::Parameters paramsMesh;
    renderengine::MeshHelper::Parameters paramsBlendOffsets;
    renderengine::VertexBuffer::BatchIterator vbBIBlendOffsets;
    CACVertexBufferMap dupVertexBufferMap;

    for (int iMeshCount = 0; iMeshCount < pModel->m_iNumMeshes; ++iMeshCount)
    {
        BlendJob_t meshBlendJob;
        pegasus::tRMeshData *pMesh = pModel->m_pMeshTable[iMeshCount].m_pMesh;

        if (pMesh->m_pBlendShapeTable == NULL)
            continue;

        pMesh->m_pMeshHelper->GetParameters(paramsMesh);
        renderengine::VertexBuffer *vbMesh = const_cast<renderengine::VertexBuffer *>(paramsMesh.GetVertexBuffer(0));
#line 319
        XCORE_ASSERT(vbMesh != NULL);

        CACVertexBufferMap::iterator dupVBFound = dupVertexBufferMap.find(vbMesh);
        if (dupVBFound != dupVertexBufferMap.end())
            continue;

        dupVertexBufferMap.insert(CACVertexBufferMap::value_type(vbMesh, vbMesh));

        renderengine::VertexBuffer::Parameters vertexBufferParams;
        meshBlendJob.blendVBParams.vbDstMesh = vbMesh;
        vbMesh->GetParameters(vertexBufferParams);

        VertexDescData srcData;
        GetVertexDescData(pMesh->m_pVertexDescriptor, srcData);

        // The blend shapes share one vertex layout: the first one's.
        VertexDescData btVtxData;
        unsigned int nNumVerts = vertexBufferParams.GetBufferSize() / srcData.uiStride;
        GetVertexDescData(pMesh->m_pBlendShapeTable[0].m_pBlendShapeItem->m_pVertexDescriptor, btVtxData);
#line 347
        XCORE_ASSERT(pMesh->m_uiNumBlendShapes <= MAX_BLENDTARGETS);

        // Lock the vertex buffer of each blend shape (the job reads the offsets from it).
        for (unsigned int i = 0; i < pMesh->m_uiNumBlendShapes; ++i)
        {
            pMesh->m_pBlendShapeTable[i].m_pBlendShapeItem->m_pMeshHelper->GetParameters(paramsBlendOffsets);
            renderengine::VertexBuffer *vbBlendOffsets = const_cast<renderengine::VertexBuffer *>(paramsBlendOffsets.GetVertexBuffer(0));
            vbBlendOffsets->Lock(renderengine::VertexBuffer::LOCK_WRITE, vbBIBlendOffsets, 0, 0);

            meshBlendJob.blendVBParams.arrVBBlendOffsets.push_back(vbBlendOffsets);
            meshBlendJob.blendVBParams.arrVBBIBlendOffsets.push_back(vbBIBlendOffsets);
            meshBlendJob.blendJobParams.vBlendOffsets[i] = static_cast<char *>(vbBIBlendOffsets.GetLockedBuffer());
        }

        meshBlendJob.blendVBParams.nNumTargets = pMesh->m_uiNumBlendShapes;
        meshBlendJob.blendVBParams.vbSrcWorkBuffer = new (kMemCategory_CAC, "MorphWorkBuffer", EA::Allocator::MEM_PERM) char[pModel->m_pMeshTable[iMeshCount].m_pMesh->m_pVertexDescriptor->GetStride() * nNumVerts];
        meshBlendJob.blendVBParams.vbDstWorkBuffer = new (kMemCategory_CAC, "MorphWorkBuffer", EA::Allocator::MEM_PERM) char[pModel->m_pMeshTable[iMeshCount].m_pMesh->m_pVertexDescriptor->GetStride() * nNumVerts];

        EA::Jobs::Job *blendJob = new EA::Jobs::Job;
#line 376
        XCORE_ASSERT(blendJob != NULL);

        meshBlendJob.pBlendJob = blendJob;
        if (!bIsHead)
            meshBlendJob.blendJobParams.vMorphMultipliers = m_MorphInfo.m_TorsoMorphInfo;
        else
            meshBlendJob.blendJobParams.vMorphMultipliers = m_MorphInfo.m_HeadMorphInfo;

        // The job blends from the source work buffer into the destination work buffer; the
        // blend shape vertices hold normal and weight next to each other.
        meshBlendJob.blendJobParams.vSourceVertex = meshBlendJob.blendVBParams.vbSrcWorkBuffer;
        meshBlendJob.blendJobParams.vDestVertex = meshBlendJob.blendVBParams.vbDstWorkBuffer;
        meshBlendJob.blendJobParams.uiVertexStride = srcData.uiStride;
        meshBlendJob.blendJobParams.nNumMorphTargets = pMesh->m_uiNumBlendShapes;
        meshBlendJob.blendJobParams.nNumVerts = nNumVerts;
        meshBlendJob.blendJobParams.uiVNormalOffset = srcData.uiNormOffset;
        meshBlendJob.blendJobParams.uiBlendStride = btVtxData.uiStride;
        meshBlendJob.blendJobParams.uiBNormalOffset = btVtxData.uiNormOffset;
        meshBlendJob.blendJobParams.uiBWeightOffset = btVtxData.uiNormOffset + 4;
        meshBlendJob.blendJobParams.posFormat = srcData.posFormat;
        meshBlendJob.blendJobParams.normFormat = srcData.normFormat;

        // Both work buffers start as a copy of the mesh's vertices.
        vbMesh->Lock(renderengine::VertexBuffer::LOCK_READWRITE, vbBIBlendOffsets, 0, 0);
        char *pvMesh = static_cast<char *>(vbBIBlendOffsets.GetLockedBuffer());
#line 410
        XCORE_ASSERT(pvMesh != NULL);

        memcpy(meshBlendJob.blendVBParams.vbSrcWorkBuffer, pvMesh, srcData.uiStride * nNumVerts);
        memcpy(meshBlendJob.blendVBParams.vbDstWorkBuffer, pvMesh, srcData.uiStride * nNumVerts);

        vbMesh->Unlock(vbBIBlendOffsets);

        arrMdlBlendJobs.push_back(meshBlendJob);
    }

    dupVertexBufferMap.clear();
}

/**
  \brief Deletes blend jobs: unlocks their blend shape vertex buffers and frees their work buffers
         and jobs, then empties the list.
  \param arrMdlBlendJobs  The blend jobs.
*/
// 0x82E26938
#line 428
void CACPresEntity::DeleteBlendJob(eastl::vector<BlendJob_t,eastl::allocator> &arrMdlBlendJobs)
{
    for (unsigned int i = 0; i < arrMdlBlendJobs.size(); ++i)
    {
        BlendVertexBuffers_t &blendVBParams = arrMdlBlendJobs[i].blendVBParams;

        for (unsigned int j = 0; j < blendVBParams.nNumTargets; ++j)
        {
            if (blendVBParams.arrVBBlendOffsets[j] != NULL)
                blendVBParams.arrVBBlendOffsets[j]->Unlock(blendVBParams.arrVBBIBlendOffsets[j]);
        }

        blendVBParams.arrVBBIBlendOffsets.clear();
        blendVBParams.arrVBBlendOffsets.clear();

        delete[] blendVBParams.vbDstWorkBuffer;
        delete[] blendVBParams.vbSrcWorkBuffer;

        if (arrMdlBlendJobs[i].pBlendJob != NULL)
            delete arrMdlBlendJobs[i].pBlendJob;
    }

    arrMdlBlendJobs.clear();
}

/**
  \brief Deletes the blend jobs of instances removed from the recipe.
  \param OldInstanceList  The removed instances.
*/
// 0x82E38288
#line 467
void CACPresEntity::RemoveInstanceList(xcore::xvector<pegasus::tInstance *,38,0> &OldInstanceList)
{
    for (unsigned int i = 0; i < OldInstanceList.size(); ++i)
        DestroyBlendJob(OldInstanceList[i]);
}

/**
  \brief Creates and starts the blend jobs of instances added to the recipe, and flags the head or
         body as morphed.
  \param NewInstanceList  The added instances.
*/
// 0x82E39CF0
#line 478
void CACPresEntity::AddInstanceList(xcore::xvector<pegasus::tInstance *,38,0> &NewInstanceList)
{
    for (unsigned int instanceIndex = 0; instanceIndex < NewInstanceList.size(); ++instanceIndex)
    {
        pegasus::tInstance *ptInstance = NewInstanceList[instanceIndex];
        MorphType morphType = GetMorphType(ptInstance);

        if (morphType != MORPH_TYPE_NONE)
        {
            InitBlendJob(ptInstance, morphType == MORPH_TYPE_HEAD);

            eastl::vector<BlendJob_t,eastl::allocator> *pArrMdlBlendJobs;
            if (morphType == MORPH_TYPE_BODY)
            {
                pArrMdlBlendJobs = &m_BodyBlendJobsMap[ptInstance];
                mBodyMorphed = true;
            }
            else
            {
                pArrMdlBlendJobs = &m_HeadBlendJobsMap[ptInstance];
                mHeadMorphed = true;
            }

            eastl::vector<BlendJob_t,eastl::allocator> &arrMdlBlendJobs = *pArrMdlBlendJobs;
            for (unsigned int i = 0; i < arrMdlBlendJobs.size(); ++i)
            {
#line 512
                XCORE_ASSERT(arrMdlBlendJobs[i].blendJobParams.nNumMorphTargets > 0);
                FireMorphJob(arrMdlBlendJobs[i].pBlendJob, arrMdlBlendJobs[i].blendJobParams);
            }
        }
    }
}

/**
  \brief Applies a change of the recipe's models: replaces the blend jobs of the removed and added
         instances, rebuilds the model instances and sets the animation and shader constants up again.
  \param OldInstanceList  The removed instances.
  \param NewInstanceList  The added instances.
*/
// 0x82E39F60
#line 522
void CACPresEntity::UpdateRecipe(xcore::xvector<pegasus::tInstance *,38,0> &OldInstanceList, xcore::xvector<pegasus::tInstance *,38,0> &NewInstanceList)
{
    RemoveInstanceList(OldInstanceList);
    AddInstanceList(NewInstanceList);

    PresentationEntity::Clear();

    xcore::xvector<pegasus::tInstance *,38,0> tInstanceList = m_Recipe->GetAllTInstancesOfLod(0);

    const unsigned int numInstances = tInstanceList.size();
    if (numInstances != 0)
    {
        AddModelInstances(const_cast<const pegasus::tInstance **>(&tInstanceList[0]), numInstances);
    }

    InitAnimation();
    BindConstants();
}

/**
  \brief Uploads the matrices of the current LOD's model instances and returns its material sort keys.
  \return The material sort keys of the current LOD.
*/
// 0x82DF2540
#line 542
const xcore::xvector<SORT_KEY_TYPE,37,0> &CACPresEntity::GetMtlSrtKeyList()
{
    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
        m_vLODMdlInstances[m_uiCurrLODLvl][i].PackAndMultiplyMatricesForUpload(m_MatLtoW);

    return m_vLODMtlSortKeys[m_uiCurrLODLvl];
}

/**
  \brief Per-frame update: copies the results of finished morph jobs into the meshes, then poses
         the model instances.
*/
// 0x82E2D920
#line 554
void CACPresEntity::Update()
{
    SimplePresEntity::Update();

    if (mHeadMorphed)
    {
        UpdateSourceModels(m_HeadBlendJobsMap);
        mHeadMorphed = false;
    }

    if (mBodyMorphed)
    {
        UpdateSourceModels(m_BodyBlendJobsMap);
        mBodyMorphed = false;
    }

    UpdateAnimation();
}

/**
  \brief Waits for the blend jobs of a map and copies their destination work buffers into the meshes'
         vertex buffers.
  \param blendJobsMap  The head or body blend job map.
*/
// 0x82E06170
#line 576
void CACPresEntity::UpdateSourceModels(eastl::hash_map<pegasus::tInstance *,eastl::vector<BlendJob_t,eastl::allocator>,eastl::hash<pegasus::tInstance *>,eastl::equal_to<pegasus::tInstance *>,eastl::allocator,0> &blendJobsMap)
{
    CACBlendJobsMap::iterator iterBlendJobs = blendJobsMap.begin();
    CACBlendJobsMap::iterator iterEnd = blendJobsMap.end();

    while (iterBlendJobs != iterEnd)
    {
        eastl::vector<BlendJob_t,eastl::allocator> &arrMdlBlendJobs = iterBlendJobs->second;

        for (unsigned int i = 0; i < arrMdlBlendJobs.size(); ++i)
        {
            if (arrMdlBlendJobs[i].pBlendJob != NULL)
                arrMdlBlendJobs[i].pBlendJob->WaitOn(NULL, NULL, -1);

            // Every job of the instance is copied again after each wait (the binary does the
            // copies in this inner loop).
            for (unsigned int j = 0; j < arrMdlBlendJobs.size(); ++j)
            {
                BlendJob_t &blendJob = arrMdlBlendJobs[j];
                renderengine::VertexBuffer *vbDstMesh = blendJob.blendVBParams.vbDstMesh;

                renderengine::VertexBuffer::BatchIterator batchIterator;
                vbDstMesh->Lock(renderengine::VertexBuffer::LOCK_WRITE, batchIterator, 0, 0);

                memcpy(batchIterator.GetLockedBuffer(), blendJob.blendVBParams.vbDstWorkBuffer, blendJob.blendJobParams.nNumVerts * blendJob.blendJobParams.uiVertexStride);

                vbDstMesh->Unlock(batchIterator);
            }
        }

        ++iterBlendJobs;
    }
}

/**
  \brief Builds the skinning matrices of the CaC skeleton: each pose matrix with its rows' w reset
         (0 for the axes, 1 for the position), times the inverse bind pose, then sets the bones
         of the model instances.
*/
// 0x82E26C08
#line 623
void CACPresEntity::UpdateAnimation()
{
    if (poseBuffer == NULL || mInvBindPoseBuffer == NULL)
        return;

    const Anim::DataBase *dataBase = TheDataBaseManager::Get().GetDataBase(Util::FastString<36>("CACAnimationDB"));
    if (dataBase != NULL)
    {
        const Anim::HierarchyData *hierarchy = dataBase->GetHierarchy();
        const unsigned int numBones = hierarchy->GetNbBones();

        for (unsigned int i = 0; i < numBones; ++i)
        {
            rw::math::vpu::Matrix44 &pose = poseBuffer[i];
            pose.xAxis = rw::math::vpu::Vector4(pose.xAxis.GetX().GetFloat(), pose.xAxis.GetY().GetFloat(), pose.xAxis.GetZ().GetFloat(), 0.0f);
            pose.yAxis = rw::math::vpu::Vector4(pose.yAxis.GetX().GetFloat(), pose.yAxis.GetY().GetFloat(), pose.yAxis.GetZ().GetFloat(), 0.0f);
            pose.zAxis = rw::math::vpu::Vector4(pose.zAxis.GetX().GetFloat(), pose.zAxis.GetY().GetFloat(), pose.zAxis.GetZ().GetFloat(), 0.0f);
            pose.wAxis = rw::math::vpu::Vector4(pose.wAxis.GetX().GetFloat(), pose.wAxis.GetY().GetFloat(), pose.wAxis.GetZ().GetFloat(), 1.0f);

            poseBuffer[i] = rw::math::vpu::Mult(mInvBindPoseBuffer[i], poseBuffer[i]);
        }

        UpdateBoneTransforms(m_vLODMdlInstances[m_uiCurrLODLvl], m_uiLODNumParts[m_uiCurrLODLvl], poseBuffer, msBoneRemapTable, m_MatLtoW);
    }
}

/**
  \brief Draws the CaC skeleton: a black line from each bone (other than the root) to its parent,
         half a unit along the entity's x axis.
*/
// 0x82E27840
#line 653
void CACPresEntity::DebugRender()
{
    const Anim::DataBase *dataBase = TheDataBaseManager::Get().GetDataBase(Util::FastString<36>("CACAnimationDB"));
    if (dataBase != NULL)
    {
        const Anim::HierarchyData *mHir = dataBase->GetHierarchy();
        if (mHir != NULL)
        {
            #define kMaxDrawVerts 400 // also skaterpresentity.cpp's (same value): one macro in the gamepresentation_lib unit
            rw::math::vpu::Vector4 DrawVerts[kMaxDrawVerts];
#line 663
            XCORE_ASSERT(( ( (int)mHir->GetNbBones() + 1 ) * 2 ) < kMaxDrawVerts);

            rw::math::vpu::Matrix44 LtoW = GetLocalToWorldMatrix();

            rw::math::vpu::Vector4 drawOffset(0.5f, 0.0f, 0.0f, 0.0f);
            drawOffset = drawOffset * LtoW;

            int vertCount = 0;
            for (unsigned int i = 0; i < mHir->GetNbBones(); ++i)
            {
                int parent = mHir->GetParent(i);
                if (parent != -1 && parent != 0)
                {
                    rw::math::vpu::Matrix44 boneWorld = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Inverse(mInvBindPoseBuffer[i]), poseBuffer[i]), LtoW);
                    boneWorld.wAxis = rw::math::vpu::Add(boneWorld.wAxis, drawOffset);
                    rw::math::vpu::Matrix44 parentWorld = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Inverse(mInvBindPoseBuffer[parent]), poseBuffer[parent]), LtoW);
                    parentWorld.wAxis = rw::math::vpu::Add(parentWorld.wAxis, drawOffset);

                    DrawVerts[vertCount++] = rw::math::vpu::Vector4(boneWorld.wAxis.mV.x, boneWorld.wAxis.mV.y, boneWorld.wAxis.mV.z, 1.0f);
                    DrawVerts[vertCount++] = rw::math::vpu::Vector4(parentWorld.wAxis.mV.x, parentWorld.wAxis.mV.y, parentWorld.wAxis.mV.z, 1.0f);
                }
            }

#line 687
            XCORE_ASSERT(( vertCount < kMaxDrawVerts ));
            XCORE_ASSERT(( vertCount % 2 ) == 0);
            if (vertCount > 0)
            {
                Render::SimpleDraw::LineList(vertCount, DrawVerts, xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f)).Draw();
            }
        }
    }
}

/**
  \brief Starts the blend jobs of the head and the body, when their morph weights changed.
*/
// 0x82E0D7E0
#line 697
void CACPresEntity::StartMorphJobs()
{
    if (mHeadMorphed)
        MorphParts(m_HeadBlendJobsMap, true);

    if (mBodyMorphed)
        MorphParts(m_BodyBlendJobsMap, false);
}

/**
  \brief Takes the morph weights of a part slot: OUTER_TORSO sets the four body weights, ROSTRAL the
         eight head weights (every other value of the slot).
  \param vMorphInfo  The slot and its morph values.
*/
// 0x82DF25E8
#line 712
void CACPresEntity::Morph(const tMorphInfo &vMorphInfo)
{
    switch (vMorphInfo.eCACMorphSlot)
    {
    case BE::OUTER_TORSO:
        for (unsigned int i = 0; i < kNumBodyMorphs; ++i)
            m_MorphInfo.m_TorsoMorphInfo[i] = vMorphInfo.vMorphVals[i];
        mBodyMorphed = true;
        break;

    case BE::ROSTRAL:
        for (unsigned int i = 0; i < kNumHeadMorphs; ++i)
            m_MorphInfo.m_HeadMorphInfo[i] = vMorphInfo.vMorphVals[i * 2];
        mHeadMorphed = true;
        break;

    default:
        break;
    }
}

/**
  \brief Starts the blend jobs of a map that have morph targets.
  \param blendJobsMap  The head or body blend job map.
  \param bIsHead       Whether it is the head map (unused).
*/
// 0x82E06468
#line 747
void CACPresEntity::MorphParts(eastl::hash_map<pegasus::tInstance *,eastl::vector<BlendJob_t,eastl::allocator>,eastl::hash<pegasus::tInstance *>,eastl::equal_to<pegasus::tInstance *>,eastl::allocator,0> &blendJobsMap, bool bIsHead)
{
    CACBlendJobsMap::iterator iterBlendJobs = blendJobsMap.begin();
    CACBlendJobsMap::iterator iterEnd = blendJobsMap.end();

    while (iterBlendJobs != iterEnd)
    {
        eastl::vector<BlendJob_t,eastl::allocator> &arrMdlBlendJobs = iterBlendJobs->second;

        for (unsigned int i = 0; i < arrMdlBlendJobs.size(); ++i)
        {
            if (arrMdlBlendJobs[i].blendJobParams.nNumMorphTargets > 0)
                FireMorphJob(arrMdlBlendJobs[i].pBlendJob, arrMdlBlendJobs[i].blendJobParams);
        }

        ++iterBlendJobs;
    }
}

/**
  \brief Gives a blend job the morph job code and its parameters and adds it to the job scheduler.
  \param pBlendJob       The job.
  \param blendJobParams  Its parameters (copied into the job).
*/
// 0x82E01A38
#line 772
void CACPresEntity::FireMorphJob(EA::Jobs::Job *pBlendJob, BlendJobParams_t &blendJobParams)
{
    XCORE_ASSERT(pBlendJob != NULL);

    pBlendJob->SetEntryPoint(m_pBlendJobCode->GetJobEntryPoint());
    pBlendJob->SetData(&blendJobParams, sizeof(BlendJobParams_t));
    pBlendJob->SetAffinity(EA::Jobs::JOB_AFFINITY_ANY);
    JobManagerHolder::Get().GetJobScheduler().AddJobs(pBlendJob, 1);
}

/**
  \brief Whether an instance is morphed, and as a head or a body part: heads have more than four
         blend shapes (or a single one), body parts two to four.
  \param pInstance  The model instance (it must have a render model).
  \return           MORPH_TYPE_NONE without blend shapes, else MORPH_TYPE_HEAD or MORPH_TYPE_BODY.
*/
// 0x82DF2698
#line 889
MorphType CACPresEntity::GetMorphType(pegasus::tInstance *pInstance)
{
    XCORE_ASSERT(pInstance != NULL);
    XCORE_ASSERT(pInstance->m_pRModel != NULL);

    MorphType morphType;
    unsigned int numMorphTargets = GetNumMorphTargets(pInstance->m_pRModel);

    if (numMorphTargets == 0)
        morphType = MORPH_TYPE_NONE;
    else if (numMorphTargets > 4 || numMorphTargets < 2)
        morphType = MORPH_TYPE_HEAD;
    else
        morphType = MORPH_TYPE_BODY;

    return morphType;
}

/**
  \brief Binds the shader constants of the current LOD's model instances: the local to world matrix
         and fDoGPUSkin (x = 1: skin on the GPU).
*/
// 0x82E0D858
#line 912
void CACPresEntity::BindConstants()
{
    SimplePresEntity::BindConstants();

    static rw::math::vpu::Vector4 fDoGPUSkin;
    fDoGPUSkin.SetX(1.0f);

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "matWorld", &m_MatLtoW.xAxis, Render::cModelInstance::instanceLevelParam, 4);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "fDoGPUSkin", &fDoGPUSkin, Render::cModelInstance::instanceLevelParam, 1);
    }
}

/**
  \brief Bakes the morphs into the recipe's models: runs the pending blend jobs of the first LOD, then
         creates, runs and deletes the blend jobs of each further LOD with every weight applied,
         and unloads the geometry arenas.
*/
// 0x82E3A150
#line 926
void CACPresEntity::Finalize()
{
    m_Recipe->Lock(__FILE__, __LINE__);

    StartMorphJobs();

    Update();

    ShutdownBlendJobs();

    for (unsigned int lod = 1; lod < 5; ++lod)
    {
#line 941
        XCORE_ASSERT(m_BodyBlendJobsMap.size() == 0 && m_HeadBlendJobsMap.size() == 0);

        if (m_Recipe->GetNumParts(lod) != 0)
        {
            xcore::xvector<pegasus::tInstance *,38,0> tInstanceList;
            tInstanceList = m_Recipe->GetAllTInstancesOfLod(lod);

            InitInstanceListBlendJobs(tInstanceList);

            mHeadMorphed = true;
            mBodyMorphed = true;
            StartMorphJobs();
            Update();
            ShutdownBlendJobs();
        }
    }

    m_Recipe->UnloadGeoArenas();

    m_Recipe->Unlock();
}

} // namespace Sk8

/**
  \brief Writes a GUID as "0x" and its hexadecimal digits (lower case, no leading zeros).
  \param guid  The GUID.
  \param str   Receives the text (at most 19 characters with the terminator).
  \return      The length of the text.
*/
// 0x82DF2770
#line 972
int ConvertGUIDtoHex(unsigned __int64 guid, char *str)
{
    str[0] = '0';
    str[1] = 'x';
    int len = 2;

    // The digits from the lowest, reversed below.
    do
    {
        unsigned __int64 digit = guid & 0xF;
        if (digit < 10)
            digit += '0';
        else
            digit += 'a' - 10;
        str[len++] = (char)digit;
        guid >>= 4;
    }
    while (guid != 0);

    for (int i = 2, j = len - 1; i < len / 2 + 1; ++i, --j)
    {
        char c = str[i];
        str[i] = str[j];
        str[j] = c;
    }

    str[len] = '\0';

    return len;
}

namespace Sk8 {

/**
  \brief Registers the cloth (ROPA) effect of each CPU-skinned part with the presentation's ROPA
         manager: the part's effect (data\ropa2\<guid>.r2b) with the body blend shapes' effects
         (<guid>_bm<n>.r2b) added in by their morph weights.
*/
// 0x82E32EB0
#line 1003
void CACPresEntity::FinalizeCloth()
{
    const pegasus::tInstance **tInstances = m_Recipe->GetTInstances(0);

    Presentation::Get()->GetROPAManager().DeleteAll();

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        if ((tInstances[i]->m_pRModel->m_pMeshTable->m_pMaterial->m_uiFlags & pegasus::tRMaterial::kCPUSkinning) == 0)
            continue;

        char szBuffer[300];
        char *pszFileName = rw::core::stdc::StringCopy(szBuffer, "data\\ropa2\\");
        char *pszGUID = szBuffer + rw::core::stdc::StringLength(pszFileName);
        char *pszExtension = pszGUID + ConvertGUIDtoHex(tInstances[i]->m_uiGuid, pszGUID);
        rw::core::stdc::StringCopy(pszExtension, ".r2b");

        ROPA::Effect *effect = new (kMemCategory_Anim, "ROPA::Effect", EA::Allocator::MEM_PERM) ROPA::Effect;
        if (effect->Load(pszFileName) == NULL)
        {
            delete effect;
            continue;
        }

        // The body blend shapes' effects, scaled by their morph weights relative to the base effect.
        ROPA::Effect *blendShapeEffect[kNumBodyMorphs];
        bool bFailed = false;

        for (unsigned int j = 0; j < kNumBodyMorphs && !bFailed; ++j)
        {
            blendShapeEffect[j] = NULL;
            if (m_MorphInfo.m_TorsoMorphInfo[j] > 0.0f)
            {
                // The file name: <guid> and the "_bm<n>" ending of the blend shape's name.
#line 1041
                XCORE_ASSERT_MSG(tInstances[i]->m_pRModel->m_pMeshTable->m_pMesh->m_uiNumBlendShapes > j, "CACPresEntity:ClothUpdate: inconsistency in blendshape indexation\n");

                *pszExtension = '\0';
                const char *pszBlendShape = rw::core::stdc::FindLastCharInString((const char *)tInstances[i]->m_pRModel->m_pMeshTable->m_pMesh->m_pBlendShapeTable[j].m_szBlendShapeName.Pointer, '_');
                XCORE_ASSERT_MSG(pszBlendShape != NULL, "CAC Blendshape bad namimg of the asset, can't find _bm (Shape#) in %s", (const char *)tInstances[i]->m_pRModel->m_pMeshTable->m_pMesh->m_pBlendShapeTable[j].m_szBlendShapeName.Pointer);
                rw::core::stdc::StringCat(pszGUID, pszBlendShape);
                rw::core::stdc::StringCat(pszGUID, ".r2b");

                blendShapeEffect[j] = new (kMemCategory_Anim, "ROPA::Effect", EA::Allocator::MEM_PERM) ROPA::Effect;
                if (blendShapeEffect[j]->Load(pszFileName) == NULL)
                {
                    delete blendShapeEffect[j];
                    blendShapeEffect[j] = NULL;
                    bFailed = true;
                }
                else if (!blendShapeEffect[j]->SubAndMult(*effect, m_MorphInfo.m_TorsoMorphInfo[j]))
                {
                    bFailed = true;
                }
            }
        }

        if (bFailed)
        {
            delete effect;
            continue;
        }

        for (unsigned int j = 0; j < kNumBodyMorphs && !bFailed; ++j)
        {
            if (blendShapeEffect[j] != NULL && m_MorphInfo.m_TorsoMorphInfo[j] > 0.0f)
                bFailed = !effect->Add(*blendShapeEffect[j]);
        }

        if (!bFailed)
            Presentation::Get()->GetROPAManager().RegisterEffect(effect, tInstances[i]->m_uiGuid);
        else
            delete effect;

        // The blend shape effects are only freed when nothing failed (as in the binary).
        for (unsigned int j = 0; j < kNumBodyMorphs && !bFailed; ++j)
        {
            if (blendShapeEffect[j] != NULL)
                delete blendShapeEffect[j];
            blendShapeEffect[j] = NULL;
        }
    }
}

} // namespace Sk8

/// Depth of the standard quad's vertices (.rdata 0x82169C54; moved here from the generator's unit file).
static const float STANDARD_QUAD_VERTS_DEPTH = 1.0f;

/// The snapshot background quad: the whole 0..1 orthographic view.
#line 1111
static const rw::math::vpu::Vector4 STANDARD_QUAD_VERTS[4] =
{
    rw::math::vpu::Vector4(0.0f, 0.0f, STANDARD_QUAD_VERTS_DEPTH, 1.0f),
    rw::math::vpu::Vector4(1.0f, 0.0f, STANDARD_QUAD_VERTS_DEPTH, 1.0f),
    rw::math::vpu::Vector4(1.0f, 1.0f, STANDARD_QUAD_VERTS_DEPTH, 1.0f),
    rw::math::vpu::Vector4(0.0f, 1.0f, STANDARD_QUAD_VERTS_DEPTH, 1.0f)
};

namespace Sk8 {

/**
  \brief Renders the front end scene into the post effects' CaC snapshot texture: clears it to the
         snapshot background colour and renders the scene through the snapshot camera.
*/
// 0x82E17560
#line 1118
void CACPresEntity::TakeSnapShot()
{
    PIXBeginNamedEvent(0xFFFFFFFF, "SnapShot\n");

    Render::eCAMERAIDX currentCamera = Render::GfxMan->GetCurrentCameraIndex();

    Render::RenderMan::Get()->GetPostFX().BeginCACSnapShot();

    {
        // Background.
        AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
        AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_01);

        xcore::tRGBA bgColour = GetSnapShotBGColour();
        Render::SimpleDraw::QuadList quads(4, STANDARD_QUAD_VERTS, bgColour);
        quads.Draw();
    }

    SetupSnapshotCamera();
    Render::RenderMan::Get()->GetRenderView(Render::eFESceneView).Render();

    Render::RenderMan::Get()->GetPostFX().EndCACSnapShot();

    Render::GfxMan->SetCurrentCameraIndex(currentCamera);

    PIXEndNamedEvent();
}

/**
  \brief Encodes the snapshot texture as a 150x150 JPEG and registers it as a JPEG asset named
         CACSnapShot<n>.
  \return The asset ID of the JPEG.
*/
// 0x82E01B60
#line 1156
assman::cAssetID CACPresEntity::GenerateSnapShotJPEG()
{
    renderengine::TextureHelper *postFXTex = static_cast<renderengine::TextureHelper *>(Render::RenderMan::Get()->GetPostFX().GetCACSnapShotTexture());

    renderengine::Texture::Parameters postFXTexParams;
    postFXTex->GetParameters(postFXTexParams);

    xcore::Allocator &allocator = XAllocatorHolder::Get().GetCoreAllocator(kMemCategory_CAC);
    JPEG::tImageData fullSizeJPEG;
    unsigned int postFXTexBufferSize = postFXTex->GetLinearBufferSize(0);

    // The texture as a 32-bit image.
    fullSizeJPEG.width = postFXTexParams.width;
    fullSizeJPEG.height = postFXTexParams.height;
    fullSizeJPEG.rowpitch = postFXTexParams.width * 4;
    fullSizeJPEG.bpp = 32;
    fullSizeJPEG.data = allocator.Alloc(postFXTexBufferSize, "fullSizeJPEG", 0);

#line 1179
    XCORE_ASSERT(postFXTex->Extract( fullSizeJPEG.data, postFXTexBufferSize, 0, 0 ));

    // The thumbnail: 150x150, 32 bits.
    JPEG::tImageData *snapShotJPEG = new (kMemCategory_CAC, "snapShotJPEG", 0) JPEG::tImageData;
    snapShotJPEG->bpp = 32;
    snapShotJPEG->width = 150;
    snapShotJPEG->height = 150;
    snapShotJPEG->rowpitch = 150 * 4;
    snapShotJPEG->data = allocator.Alloc(150 * 150 * 4, "snapShotJPEG", 0);

#line 1190
    XCORE_ASSERT(Sk8::Render::RenderMan::Get()->GetImageOperateMan()->ResizeJPEG( fullSizeJPEG, *snapShotJPEG ));

    allocator.Free(fullSizeJPEG.data, 0);

    static int snapshotID;
    char name[256];
#line 1197
    rw::core::stdc::Sprintf(name, "CACSnapShot%d", snapshotID++);
    assman::cAssetID snapshotAssetID(name);
    XCORE_ASSERT(!Sk8::TheGameAssetManager::Get().GetRegistryAsset(snapshotAssetID));
    TheGameAssetManager::Get().AddRegistryAsset(snapshotAssetID, kAssetType_JPEG, snapShotJPEG);

    return snapshotAssetID;
}

/**
  \brief The snapshot background colour (the cac_snapshot attributes).
  \return The colour.
*/
// 0x82E01F00
#line 1205
xcore::tRGBA CACPresEntity::GetSnapShotBGColour()
{
    eastl::vector<unsigned __int64,eastl::allocator> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_snapshot::ClassKey(), keyVector);
#line 1210
    XCORE_ASSERT(keyVector.size() == 1);

    Attrib::Gen::cac_snapshot snapshotAttributes(*keyVector.begin(), 0);
    Attrib::Types::FloatColour colour = snapshotAttributes.snapshotBGColour();

    return xcore::tRGBA(colour.r, colour.g, colour.b, colour.a);
}

/**
  \brief Sets the game viewport 2 camera up as the snapshot camera (the cac_snapshot attributes:
         position, rotation and pitch, field of view and clip planes, 16:9) and makes it current.
*/
// 0x82E0DAF8
#line 1219
void CACPresEntity::SetupSnapshotCamera()
{
    eastl::vector<unsigned __int64,eastl::allocator> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_snapshot::ClassKey(), keyVector);
#line 1224
    XCORE_ASSERT(keyVector.size() == 1);

    Attrib::Gen::cac_snapshot snapshotAttributes(*keyVector.begin(), 0);
    Render::ViewCamera &camera = Render::GfxMan->GetCamera(Render::CAMERAIDX_GAMEVIEWPORT2);

    rw::math::vpu::Matrix44 mat(rw::math::vpu::GetMatrix44_Identity());
    mat = rw::math::vpu::RotateAroundYAxis(mat, rw::math::vpu::VecFloat(rw::math::fpu::DegToRad(snapshotAttributes.cameraRotation())));
    mat = rw::math::vpu::RotateAroundXAxis(mat, rw::math::vpu::VecFloat(rw::math::fpu::DegToRad(snapshotAttributes.cameraPitch())));
    mat = rw::math::vpu::Matrix44Translate(mat, snapshotAttributes.cameraPosition());

    rw::math::vpu::Matrix44 viewMatInverse = rw::math::vpu::Inverse(mat);
    camera.SetViewMatrix(viewMatInverse);
#if !defined(EA_PLATFORM_XENON)
    // PC: the snapshot is square whatever the screen: built from the 16:9 projection as on the console.
    camera.SetPerspectiveMatrixRadiansAspect(rw::math::fpu::DegToRad(snapshotAttributes.cameraFieldOfView()), snapshotAttributes.cameraNearPlane(), snapshotAttributes.cameraFarPlane(), 16.0f / 9.0f);
#else
    camera.SetPerspectiveMatrixRadians(rw::math::fpu::DegToRad(snapshotAttributes.cameraFieldOfView()), snapshotAttributes.cameraNearPlane(), snapshotAttributes.cameraFarPlane());
#endif
    camera.ComputeFrustum(reinterpret_cast<const rw::math::vpu::Vector3 &>(mat.wAxis));

    // Widen the projection to 16:9.
    rw::math::vpu::Matrix44 projMatrix = camera.GetProjectionMatrix();
    float newXScale = projMatrix.xAxis.GetX().GetFloat() * (16.0f / 9.0f);
    projMatrix.xAxis.SetX(newXScale);
    camera.SetProjectionMatrix(projMatrix);

    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT2);
}

/**
  \brief Draws the snapshot texture twice in screen space (450x450 at 100,100 and 150x150 at
         100,650).
*/
// 0x82E0DEF0
#line 1259
void CACPresEntity::DebugRenderSnapShot()
{
    Render::eCAMERAIDX currentCamera = Render::GfxMan->GetCurrentCameraIndex();
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);

    renderengine::Texture *snapShotTexture = Render::RenderMan::Get()->GetPostFX().GetCACSnapShotTexture();

    AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
    AutoBlendState blendState(States::AlphaBlendDisabled_AlphaTestDisabled);

    rw::math::vpu::Vector4 debugVerts[4];
    debugVerts[0] = rw::math::vpu::Vector4(100.0f, 100.0f, 1.0f, 1.0f);
    debugVerts[1] = rw::math::vpu::Vector4(550.0f, 100.0f, 1.0f, 1.0f);
    debugVerts[2] = rw::math::vpu::Vector4(550.0f, 550.0f, 1.0f, 1.0f);
    debugVerts[3] = rw::math::vpu::Vector4(100.0f, 550.0f, 1.0f, 1.0f);

    rw::math::vpu::Vector2 debugUV[4];
    debugUV[0] = rw::math::vpu::Vector2(0.0f, 0.0f);
    debugUV[1] = rw::math::vpu::Vector2(1.0f, 0.0f);
    debugUV[2] = rw::math::vpu::Vector2(1.0f, 1.0f);
    debugUV[3] = rw::math::vpu::Vector2(0.0f, 1.0f);

    Render::SimpleDraw::QuadListTextured quad(4, debugVerts, debugUV, snapShotTexture, xcore::tRGBA::kWhite);
    quad.SetCustomScope(NULL, false, false, false);
    quad.Draw();

    // The same at thumbnail size.
    rw::math::vpu::Vector4 debugVerts2[4];
    debugVerts2[0] = rw::math::vpu::Vector4(100.0f, 650.0f, 1.0f, 1.0f);
    debugVerts2[1] = rw::math::vpu::Vector4(250.0f, 650.0f, 1.0f, 1.0f);
    debugVerts2[2] = rw::math::vpu::Vector4(250.0f, 800.0f, 1.0f, 1.0f);
    debugVerts2[3] = rw::math::vpu::Vector4(100.0f, 800.0f, 1.0f, 1.0f);

    Render::SimpleDraw::QuadListTextured quad2(4, debugVerts2, debugUV, snapShotTexture, xcore::tRGBA::kWhite);
    quad2.SetCustomScope(NULL, false, false, false);
    quad2.Draw();

    Render::GfxMan->SetCurrentCameraIndex(currentCamera);
}

} // namespace Sk8
