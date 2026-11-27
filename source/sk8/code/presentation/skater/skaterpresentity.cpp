// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::SkaterPresEntity: a skater's render model (bone remapping and skinning on jobs, ROPA cloth on
/// the CPU-skinned parts, shader constants, debug skeleton and the online skater's name label).
#include "skaterpresentity.h"

#include "be/be_players.h"
#include "job/jobmanager.h"
#include "job_manager/job_scheduler.h"
#include "net/NetUtil.h"
#include "presentation/interfaces/itimecontroller.h"
#include "presentation/presentationhelper.h"
#include "render/font/font.h"
#include "render/meshdebug.h"
#include "render/modelinstance.h"
#include "render/renderconversions.h"
#include "render/renderhelper.h"
#include "render/simpledraw.h"
#include "render/skinning/skinning.h"
#include "render/worldshadowman.h"
#include "renderengine/indexbuffer.h"
#include "renderengine/meshhelper.h"
#include "ropa/Effect.h"
#include "scene/isceneplayer.h"
#include "scene/scenemanager.h"

#include <d3d9.h>
#include <string.h>
#include <xtl.h>

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > TheSceneManager;
typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > TheJobManager;
typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

/// The "default" collection key of an attribute class.
#define kDefaultCollectionKey 0xD7EDBD362D7D2152ull

/// mCPUSkinnedModelIndexes of a slot with no cloth effect (InitCloth stores the part index of a
/// loading effect as -1 - part, decoded once the effect is loaded).
#define BadShirtModelID (-1000)

/// Size of DebugRender's line vertex buffer.
#define kMaxDrawVerts 400

#line 48
static cVarBoolRef cv_ROPAOnAllSkaters("ROPA_Core", "cv_ROPAOnAllSkaters", "Enable cloth on All skaters", false, NULL);

static cVarBoolRef cv_DrawParticlesNormals("ROPA_Debug", "cv_DrawParticlesNormals", "Draw Particles Normals", false, NULL);
static cVarBoolRef cv_DrawConstraintsNormals("ROPA_Debug", "cv_DrawConstraintsNormals", "Draw Drivers Normals", false, NULL);
static cVarFloatRef cv_NormalScale("ROPA_Debug", "cv_NormalScale", "Normals Size Scale ", 1.0f, 0.01f, 10.0f, NULL);
static cVarFloatRef cv_EffectScale("ROPA_Debug", "cv_EffectScale", "Effect Scale", 1.0f, 0.0f, 1.0f, NULL);
static cVarBoolRef cv_UseEffectScale("ROPA_Debug", "cv_UseEffectScale", "Use Effect Scale", false, NULL);


static cVarBoolRef kbAlwaysRenderName("Render_OnlineSkaterName", "kbAlwaysRenderName", "Debug Always Render Name", false, NULL);
static cVarFloatRef kfSkaterLabelXAdjust("Render_OnlineSkaterName", "kfSkaterLabelXAdjust", "X Position Adjust", 0.0f, -20.0f, 20.0f, NULL);
static cVarFloatRef kfSkaterLabelYAdjust("Render_OnlineSkaterName", "kfSkaterLabelYAdjust", "Y Position Adjust", 1.9f, -20.0f, 20.0f, NULL);
static cVarFloatRef kfSkaterLabelFontSize("Render_OnlineSkaterName", "kfSkaterLabelFontSize", "Text Size", 20.0f, 0.0f, 50.0f, NULL);
static cVarFloatRef kfSkaterLabelFontScale("Render_OnlineSkaterName", "kfSkaterLabelFontScale", "Text Distance Scale", 0.82f, 0.0f, 1.0f, NULL);
static cVarFloatRef kfSkaterLabelFontFade("Render_OnlineSkaterName", "kfSkaterLabelFontFade", "Text Distance Fade", 0.7f, 0.0f, 1.0f, NULL);

/// Largest frame step (either way) the cloth simulation follows; a bigger one resets the cloth.
static const float CLOTH_MAX_FRAME_DELTA = 15.0f;

namespace Sk8 {

const int SkaterPresEntity::MAX_ROPA_EFFECTS = 4;

/**
  \brief Builds the skater's render model from its recipe: the inverse bind pose buffer, the bone
         remap tables, the cloth effects of the CPU-skinned parts, and the hips bone. The bounding
         box is lowered by 1.5 (the model's origin is at the hips).
  \param entityType                   The entity type.
  \param index                        The skater's index in the skater presentation.
  \param presentationCallbackHandler  Gives the skater's bone buffer and hips position.
  \param hir                          The skater's skeleton.
  \param recipe                       The skater's character recipe.
  \param isClothDisabled              No cloth effects for this skater.
  \param peerID                       The skater's online peer (-1 for the local skater).
*/
// 0x82E33A40
SkaterPresEntity::SkaterPresEntity(eEntityType entityType, unsigned int index, ISkaterPresentationEntityCallbacks &presentationCallbackHandler, const Anim::HierarchyData *hir, Schema::CharacterSchema *recipe, bool isClothDisabled, __int64 peerID)
#line 85
    : PresentationEntity(recipe, entityType)
    , mIndex(index)
    , mPresentationCallbackHandler(&presentationCallbackHandler)
    , mHir(hir)
    , mRenderAttribs(kDefaultCollectionKey, 0)
    , mLastClothState(LAST_CLOTH_STATE_INVALID)
    , m_numClothModels(0)
    , m_bSkinningEnabled(false)
    , mIsClothDisabled(isClothDisabled)
    , m_PeerID(peerID)
    , mCharMaterialModel(Attrib::StringToKey("character"), 0)
{
    InvBindPoseBuffer = new (kMemCategory_LivingWorld, "invBindPoseBuffer", EA::Allocator::MEM_PERM) rw::math::vpu::Matrix44[mHir->GetNbBones()];

    InitSkinning();

    mNbCPUSkinnedModel = 0;
    m_numClothModels = 0;
    mNbClothEffectStillLoading = 0;
    mBindConstantsDone = false;


    if (!mIsClothDisabled && cv_EnableRopa)
        InitCloth();



    mTransparency = rw::math::vpu::Vector4(1.0f, 0.0f, 0.0f, 0.0f);
    mIsGhosted = false;
    mWasRestoredThisFrame = false;
    mFramesInWipeOut = 0.0f;
    mSkaterPosition.SetW(1.0f);
    mHipsBone = mHir->GetBone(Util::FastString<30>("Hips"));


    // The model's origin is at the hips: its bounding box reaches 1.5 below them.
    m_BB.m_Min.SetY(m_BB.m_Min.GetY() - 1.5f);
}

/**
  \brief Frees the bone remap tables and the inverse bind pose buffer, takes the skater out of the
         render views, and frees the cloth effects, skinning buffers, double buffers and jobs.
*/
// 0x82DFF630
SkaterPresEntity::~SkaterPresEntity()
#line 117
{
    for (unsigned int i = 0; i < m_uiLODNumParts[0]; ++i)
    {
        delete[] msBoneRemapTable[i];
    }



    msBoneRemapTable.clear();
    m_uiMaxBones.clear();

    delete[] InvBindPoseBuffer;


    mPresentationCallbackHandler->RemoveSkater(this);


    if (!mIsClothDisabled)
    {
        for (int i = 0; i < m_numClothModels; ++i)
        {



            RestoreVB(i);

            delete[] m_SkinParams[i].pSourceVertex;
            delete[] m_SkinParams[i].pDestVertex;
            delete[] m_SkinParams[i].puiMatIndexOffset;


            if (mEffect[i] != NULL)
            {
                delete mEffect[i];
                mEffect[i] = NULL;
            }

            if (mEffectLoadStatus[i] != NULL)
            {
                mEffectLoadStatus[i]->Release(NULL, NULL);
                mEffectLoadStatus[i] = NULL;
            }
        }

        for (int i = 0; i < m_numClothModels; ++i)
        {
            if (m_pVBSkinDblBfr[i] != NULL)
            {
                Render::DestroyVB(&m_pVBSkinDblBfr[i], m_pVBSkinDblBfrResource[i]);
                m_pVBSkinDblBfr[i] = NULL;
            }

            if (m_SkinJobHandle[i] != NULL)
            {
                Render::DeleteSkinJob(m_SkinJobHandle[i]);
                m_SkinJobHandle[i] = NULL;
            }
        }
    }
}

/**
  \brief Nothing to update: the skater's constants are bound once (BindConstants).
*/
// 0x82DF1860
void SkaterPresEntity::UpdateConstants()
#line 181
{
}

} // namespace Sk8

/**
  \brief Writes a part's ROPA cloth file name: "0x", the GUID's hexadecimal digits (lower case, no
         leading zeros) and ".r2b".
  \param guid  The part's GUID.
  \param str   Receives the name.
*/
// 0x82DF1868
void ConvertGUIDtoHexROPAfilename(unsigned __int64 guid, char *str)
#line 186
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

    str[len++] = '.';
    str[len++] = 'r';
    str[len++] = '2';
    str[len] = 'b';

    str[len + 1] = '\0';
}

namespace Sk8 {

/**
  \brief Starts loading the cloth (ROPA) effect of each CPU-skinned part of the current level of
         detail (data\ropa2\<guid>.r2b), for the local skater only unless cv_ROPAOnAllSkaters.
         A loading effect's slot keeps -1 - part index until the effect is loaded (Update).
*/
// 0x82DF1958
void SkaterPresEntity::InitCloth()
#line 220
{
    mNbCPUSkinnedModel = 0;
    for (int i = 0; i < MAX_ROPA_EFFECTS; ++i)
    {









        mCPUSkinnedModelIndexes[i] = BadShirtModelID;
        m_SkinJobHandle[i] = NULL;

        m_pVBSkinDblBfr[i] = NULL;

        mEffect[i] = NULL;
        mEffectLoadStatus[i] = NULL;
        m_bJobEnded[i] = true;
        mbROPAInitDone[i] = false;
        m_SkinParams[i].pSourceVertex = NULL;
        m_SkinParams[i].pDestVertex = NULL;
        m_SkinParams[i].puiMatIndexOffset = NULL;
    }

    const pegasus::tInstance **tInstances = m_Recipe->GetTInstances(0);

    for (int i = 0; i < (int)m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        if ((m_PeerID == -1 || cv_ROPAOnAllSkaters)
            && mNbCPUSkinnedModel < MAX_ROPA_EFFECTS
            && (tInstances[i]->m_pRModel->m_pMeshTable->m_pMaterial->m_uiFlags & pegasus::tRMaterial::kCPUSkinning) != 0)
        {






            char szBuffer[300];
            char *pszFileName = rw::core::stdc::StringCopy(szBuffer, "data\\ropa2\\");
            char *pszGUID = pszFileName + rw::core::stdc::StringLength(pszFileName);

            ConvertGUIDtoHexROPAfilename(tInstances[i]->m_uiGuid, pszGUID);

            mEffect[mNbCPUSkinnedModel] = new (kMemCategory_Anim, "ROPA::Effect", EA::Allocator::MEM_PERM) ROPA::Effect;
            mEffectLoadStatus[mNbCPUSkinnedModel] = mEffect[mNbCPUSkinnedModel]->Load(szBuffer);
            if (mEffectLoadStatus[mNbCPUSkinnedModel] != NULL)
            {

                mCPUSkinnedModelIndexes[mNbCPUSkinnedModel] = -1 - i;
                ++mNbCPUSkinnedModel;
                ++mNbClothEffectStillLoading;
            }
            else
            {
                delete mEffect[mNbCPUSkinnedModel];
                mEffect[mNbCPUSkinnedModel] = NULL;
            }
        }
    }








    m_numClothModels = mNbCPUSkinnedModel;
}

/**
  \brief Rebuilds the bone remap tables (one per part, sized for the level of detail with the most
         parts), remaps the current level of detail's parts onto the skeleton, and fills the inverse
         bind pose buffer.
*/
// 0x82E31288
void SkaterPresEntity::InitSkinning()
#line 284
{
    const unsigned int numRemapTables = msBoneRemapTable.size();
    for (unsigned int i = 0; i < numRemapTables; ++i)
    {

        if (msBoneRemapTable[i] != NULL)
            delete[] msBoneRemapTable[i];
    }


    msBoneRemapTable.clear();
    unsigned int maxNumParts = m_uiLODNumParts[0];


    for (unsigned int lod = 1; lod < 3; ++lod)
    {

        if (maxNumParts < m_uiLODNumParts[lod])
        {
            maxNumParts = m_uiLODNumParts[lod];
        }
    }

    msBoneRemapTable.resize(maxNumParts);
    m_uiMaxBones.resize(maxNumParts);

    for (int i = 0; i < (int)m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {


        msBoneRemapTable[i] = RemapBones(m_vLODMdlInstances[m_uiCurrLODLvl][i].GetModel(), m_uiMaxBones[i], mHir, "Hips");


        // The model's bone name list stands in for its debug name.
        Render::GetModelVB(m_vLODMdlInstances[m_uiCurrLODLvl][i].GetModel(), (const char *)m_vLODMdlInstances[m_uiCurrLODLvl][i].GetModel()->m_pBoneNameList);
    }


    FillInvBPBuffer(m_vLODMdlInstances[m_uiCurrLODLvl], m_uiLODNumParts[m_uiCurrLODLvl], mHir, InvBindPoseBuffer, "Hips");
}

/**
  \brief Ends the finished skinning jobs of the cloth parts (once no effect is loading any more)
         and packs each part's matrices for upload.
  \return  The material sort keys of the current level of detail.
*/
// 0x82E127C8
const xcore::xvector<SORT_KEY_TYPE,37,0> &SkaterPresEntity::GetMtlSrtKeyList()
#line 319
{

    for (int i = 0; i < mNbCPUSkinnedModel; ++i)
    {


        if (!m_bJobEnded[i] && !mIsClothDisabled && mNbClothEffectStillLoading == 0 && mCPUSkinnedModelIndexes[i] > -1)
        {
            EndSkinJob(i);

            m_bJobEnded[i] = true;
        }
    }



    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].PackAndMultiplyMatricesForUpload(m_MatLtoW);
    }


    return m_vLODMtlSortKeys[m_uiCurrLODLvl];
}

/**
  \brief Updates the parts' bones from the skater's pose; with ROPA on, follows the cloth effects
         still loading (a loaded one sets its part's skinning parameters up, a failed one is
         dropped), starts the skinning jobs of the cloth parts and binds the constants once all
         effects are loaded. Then picks the ghost or the default technique and updates the world
         shadow and lighting texture.
*/
// 0x82E12900
void SkaterPresEntity::Update()
#line 344
{


    const rw::math::vpu::Matrix44 *boneBuffer = mPresentationCallbackHandler->GetSkaterBoneBuffer(mIndex);

    if (m_uiLODNumParts[m_uiCurrLODLvl] != 0)
    {

        UpdateBoneTransforms(m_vLODMdlInstances[m_uiCurrLODLvl], m_uiLODNumParts[m_uiCurrLODLvl], boneBuffer, &msBoneRemapTable[0], m_MatLtoW);
    }

    if (cv_EnableRopa)
    {
        mHipsTransform = boneBuffer[0];

        mHipsTransform.xAxis.SetW(0.0f);
        mHipsTransform.yAxis.SetW(0.0f);
        mHipsTransform.zAxis.SetW(0.0f);
        for (int idx = 0; idx < mNbCPUSkinnedModel; ++idx)
        {
            if (mEffect[idx] != NULL)
            {
                if (mEffectLoadStatus[idx] != NULL)
                {
                    switch (mEffectLoadStatus[idx]->GetStatus())
                    {
                        case xcore::kASyncLoadStatus_Failed:
                        case xcore::kASyncLoadStatus_Cancelled:



                            delete mEffect[idx];

                            mEffect[idx] = NULL;
                            mEffectLoadStatus[idx]->Release(NULL, NULL);

                            mEffectLoadStatus[idx] = NULL;
                            --mNbClothEffectStillLoading;
                            mCPUSkinnedModelIndexes[idx] = BadShirtModelID;
                            break;
                        case xcore::kASyncLoadStatus_Complete:
                            if (mEffect[idx]->ParseLoadedFile(mEffectLoadStatus[idx]))
                            {
                                XCORE_ASSERT(mCPUSkinnedModelIndexes[idx] != BadShirtModelID);

                                // Decode the part index InitCloth stored.
                                mCPUSkinnedModelIndexes[idx] = -1 - mCPUSkinnedModelIndexes[idx];
                                InitSkinParams(idx);
                                if (ClothInit(idx))
                                {
                                    mbROPAInitDone[idx] = true;
                                    mEffectLoadStatus[idx] = NULL;
                                    --mNbClothEffectStillLoading;
                                    break;
                                }

                                delete[] m_SkinParams[idx].pSourceVertex;
                                delete[] m_SkinParams[idx].pDestVertex;
                                delete[] m_SkinParams[idx].puiMatIndexOffset;


                                m_SkinParams[idx].pSourceVertex = NULL;
                                m_SkinParams[idx].pDestVertex = NULL;
                                m_SkinParams[idx].puiMatIndexOffset = NULL;
                            }

                            // Not parsed, or not matching the mesh: no cloth for this part.




                            delete mEffect[idx];


                            mCPUSkinnedModelIndexes[idx] = BadShirtModelID;
                            mEffect[idx] = NULL;

                            mEffectLoadStatus[idx] = NULL;
                            --mNbClothEffectStillLoading;
                            break;
                        default:
                            break;
                    }
                }
            }

            if (mNbClothEffectStillLoading == 0)
            {


                if (!mIsClothDisabled && mCPUSkinnedModelIndexes[idx] > -1)
                {

                    BeginSkinJob(idx);


                    m_bSkinningEnabled = true;
                    m_bJobEnded[idx] = false;

                }

                else if (m_bSkinningEnabled)
                {

                    RestoreVB(idx);


                    m_bSkinningEnabled = false;
                    if (m_SkinJobHandle[idx] != NULL)
                    {
                        Render::DeleteSkinJob(m_SkinJobHandle[idx]);
                        m_SkinJobHandle[idx] = NULL;
                    }
                }
            }
        }




        if (mNbClothEffectStillLoading == 0 && !mBindConstantsDone)
        {


            BindConstants();
            mBindConstantsDone = true;
        }
    }





    if (mIsGhosted)
    {
        SetTechnique(Render::RenderMan::GetGhostEffectHash());
    }
    else
    {
        SetTechnique(Render::RenderMan::GetDefaultEffectHash());
    }













    Render::RenderMan::Get()->GetWorldShadowMan()->FillShadow(mSkaterPosition, m_SunMatX, m_SunMatZ);



    // The texture itself goes where the parameter value's address is expected, as in every
    // lightingTexture binding of the binary.
    const renderengine::Texture *lightingTexture = Render::RenderMan::Get()->GetWorldShadowMan()->GetTexture();
    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "lightingTexture", (renderengine::Texture *const *)lightingTexture, Render::cModelInstance::effectLevelParam, 1);
    }
}

/**
  \brief Draws the skeleton: a black line from each bone (other than the root) to its parent, half a
         unit along the entity's x axis.
*/
// 0x82E09170
void SkaterPresEntity::DebugRender()
#line 497
{
    rw::math::vpu::Vector4 DrawVerts[kMaxDrawVerts];

    XCORE_ASSERT(( ( (int)mHir->GetNbBones() + 1 ) * 2 ) < kMaxDrawVerts);

    const rw::math::vpu::Matrix44 *poseBuffer = mPresentationCallbackHandler->GetSkaterBoneBuffer(mIndex);
    rw::math::vpu::Matrix44 LtoW = GetLocalToWorldMatrix();

    rw::math::vpu::Vector4 drawOffset(0.5f, 0.0f, 0.0f, 0.0f);
    rw::math::vpu::Matrix44 boneWorld;
    rw::math::vpu::Matrix44 parentWorld;
    drawOffset = drawOffset * LtoW;
    int vertCount = 0;
    for (unsigned int i = 0; i < mHir->GetNbBones(); ++i)
    {
        int parent = mHir->GetParent(i);
        if (parent != -1 && parent != 0)
        {
            boneWorld = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Inverse(InvBindPoseBuffer[i]), poseBuffer[i]), LtoW);
            boneWorld.wAxis = rw::math::vpu::Add(boneWorld.wAxis, drawOffset);
            parentWorld = rw::math::vpu::Mult(rw::math::vpu::Mult(rw::math::vpu::Inverse(InvBindPoseBuffer[parent]), poseBuffer[parent]), LtoW);
            parentWorld.wAxis = rw::math::vpu::Add(parentWorld.wAxis, drawOffset);

            DrawVerts[vertCount++] = rw::math::vpu::Vector4(boneWorld.wAxis.mV.x, boneWorld.wAxis.mV.y, boneWorld.wAxis.mV.z, 1.0f);
            DrawVerts[vertCount++] = rw::math::vpu::Vector4(parentWorld.wAxis.mV.x, parentWorld.wAxis.mV.y, parentWorld.wAxis.mV.z, 1.0f);
        }
    }
    XCORE_ASSERT(( vertCount < kMaxDrawVerts ));
    XCORE_ASSERT(( vertCount % 2 ) == 0);
    if (vertCount > 0)
    {
        Render::SimpleDraw::LineList(vertCount, DrawVerts, xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f)).Draw();
    }
}

/**
  \brief The skater's bone buffer (from the presentation callbacks).
  \return  The bone buffer.
*/
// 0x82DF1C18
const rw::math::vpu::Matrix44 *SkaterPresEntity::GetBoneTransforms() const
#line 535
{
    return mPresentationCallbackHandler->GetSkaterBoneBuffer(mIndex);
}

/**
  \brief The culled meshes, as PresentationEntity culls them.
  \return  The culled mesh list.
*/
// 0x82DF1C40
const xcore::xvector<Render::MeshContext *,37,0> &SkaterPresEntity::GetCulledMeshList()
#line 545
{
    return PresentationEntity::GetCulledMeshList();
}

/**
  \brief Starts the skinning job of a cloth part, with the cloth placed at the hips.
  \param idx  The cloth part.
*/
// 0x82E09628
void SkaterPresEntity::BeginSkinJob(int idx)
#line 552
{
    PROFILE_SCOPE(BeginSkinJob);



    m_SkinParams[idx].pClothWorldMatrix = mHipsTransform;
    m_SkinJobHandle[idx] = Render::SkinModel(&m_SkinParams[idx], m_SkinJobHandle[idx]);
}

/**
  \brief Maps a cloth part's vertices onto its effect's particles: each vertex position's w holds
         its particle index. Every particle must have a vertex, and every vertex a particle.
         Then the cloth starts from rest at frame -15.
  \param idx  The cloth part.
  \return     Whether the effect matches the mesh.
*/
// 0x82DF7EC0
bool SkaterPresEntity::ClothInit(int idx)
#line 564
{





    const int nbParticles = mEffect[idx]->GetNbParticles();
    mEffect[idx]->SetNbVertices(m_SkinParams[idx].nNumVerts);
    for (unsigned int i = 0; i < m_SkinParams[idx].nNumVerts; ++i)
    {
        rw::math::vpu::Vector4 vCoordIndex;
        Render::GetUncompressedVector(m_SkinParams[idx].posFormat, m_SkinParams[idx].pSourceVertex + m_SkinParams[idx].uiPositionOffset + i * m_SkinParams[idx].uiVertexStride, vCoordIndex);
        int mIdx = (int)vCoordIndex.GetW();
        XCORE_ASSERT(mIdx >= 0);
        if (mIdx >= nbParticles)
        {
            XCORE_SPAM("[Cloth Error] Cloth effect is not matching the mesh, redo the cloth effect\n");

            return false;
        }

        mEffect[idx]->SetVertexMapping(mIdx, i);
    }

    const short *vertexMapping = mEffect[idx]->GetVertexMappingArray();
    for (int i = 0; i < nbParticles; ++i)
    {
        if (vertexMapping[i] < 0)
        {
            XCORE_SPAM("[Cloth Error] Cloth effect is not matching the mesh, redo the cloth effect\n");

            return false;
        }
    }



    mPrevFrame[idx] = -CLOTH_MAX_FRAME_DELTA;
    mPrevDelta[idx] = 0.0f;













    mEffect[idx]->SetNbIntegrationIteration(1);
    return true;
}

/**
  \brief Prepares a cloth part's effect for an update: the vertex format and buffer it writes to,
         the material's vertex offset, and its scale (the effect shrinks back while the skater
         wipes out).
  \param idx  The cloth part.
*/
// 0x82E09700
void SkaterPresEntity::PreClothUpdate(int idx)
#line 618
{
    PROFILE_SCOPE(PreClothUpdate);





















    if (cv_UseEffectScale)
        mEffect[idx]->SetScale(cv_EffectScale);  // overwritten below (as in the binary)




    ROPA::EOutputVertexFormat vFormat;
    switch (m_SkinParams[idx].posFormat)
    {
        case Render::VF_FLOAT16_4: vFormat = ROPA::kOutputVertex_Half4; break;
        case Render::VF_11_11_10: vFormat = ROPA::kOutputVertex_11_11_10N; break;
        default: vFormat = m_SkinParams[idx].posFormat == Render::VF_SHORT4N ? ROPA::kOutputVertex_Short4N : ROPA::kOutputVertex_Float4; break;
    }


    if (IsWipingOut())

        mEffect[idx]->SetScale(1.0f - mFramesInWipeOut / (float)(int)cv_NbWipeOutFrames);

    else
        mEffect[idx]->SetScale(1.0f);
    mEffect[idx]->SetDestinationVertices(m_SkinParams[idx].pDestVertex, m_SkinParams[idx].uiVertexStride, vFormat, mCharMaterialModel.vtx_offset());

}

/**
  \brief Debug display of the cloth: with cv_DrawConstraintsNormals, a line along the normal of each
         driver constraint's collision volume, from the volume, in the particle's debug colour.
*/
// 0x82E09908
void SkaterPresEntity::DebugDraw()
#line 667
{





    for (int idx = 0; idx < mNbCPUSkinnedModel; ++idx)
    {
        if (mEffect[idx] != NULL)
        {

            if (cv_DrawParticlesNormals)
            {
                AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
                AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

                Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);









            }

            if (cv_DrawConstraintsNormals)
            {
                AutoDepthState depthState(States::ZTestEnable_ZWriteDisable);
                AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

                Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_GAMEVIEWPORT1);

                ROPA::Effect *effect = mEffect[idx];




                const ROPA::ParticleDebug *particlesDebug = effect->GetParticlesDebug();
                const ROPA::ConstraintsSet *driverConstraints = effect->GetDriverConstraints();
                const ROPA::ConstraintOctet *octets = driverConstraints->GetConstraintsArray();
                const ROPA::VolumeTransform *volumes = effect->GetVolumesTransform(0);
                const int nbParticles = effect->GetNbParticles();
                const int nbVolumes = effect->GetNbVolumes();
                const int nbOctets = driverConstraints->GetNbConstraintOctets();
                for (int i = 0; i < nbOctets; ++i)
                {
                    for (int j = 0; j < 8; ++j)
                    {
                        if (octets[i].mRefObjIdx[j] >= 0 && octets[i].mRefObjIdx[j] < nbVolumes
                            && octets[i].mParticleIdx[j] >= 0 && octets[i].mParticleIdx[j] < nbParticles)
                        {



                            const ROPA::ParticleDebug &particleDebug = particlesDebug[octets[i].mParticleIdx[j]];
                            const xcore::tRGBA colour = particleDebug.mColor;
                            const float normalLength = particleDebug.mLength * cv_NormalScale;
                            const rw::math::vpu::Matrix44 &volume = volumes[octets[i].mRefObjIdx[j]].mTransform;
                            rw::math::vpu::Vector4 pos = volume.wAxis;
                            rw::math::vpu::Vector4 normal = rw::math::vpu::MultAdd(volume.zAxis, rw::math::vpu::Vector4(rw::math::vpu::VecFloat(normalLength)), volume.wAxis);
                            Render::SimpleDraw::Line(pos, normal, colour, GetLocalToWorldMatrix()).Draw();
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Steps a cloth part's simulation to the current frame (the NIS player's time in a character
         NIS, else the presentation's tick), following its skinning job. A jump of a whole frame
         window, a change between game and NIS, or (in game) a frame not following a restore
         resets the cloth onto its drivers instead.
  \param idx  The cloth part.
  \return     The cloth job, or NULL when the cloth was reset.
*/
// 0x82E09C70
EA::Jobs::Job *SkaterPresEntity::ClothUpdate(int idx)
#line 734
{
    EA::Jobs::Job *job = NULL;

    XCORE_ASSERT(mbROPAInitDone[idx]);

    float currentFrame;
    float delta;
    LastClothState_t state;
    if (TheSceneManager::Get().IsInCharacterNIS())
    {

        Scene::IScenePlayer *player = TheSceneManager::Get().Player();
        const float frame = player->GetTimeElapsed(player->GetActiveSceneHandle(0)) * 60.0f;


        const int frameInteger = (int)rw::math::vpu::Floor(frame);
        currentFrame = (float)frameInteger;
        delta = frame - currentFrame;
        state = LAST_CLOTH_STATE_NIS;
    }
    else
    {
        ITimeController::TimeInfo timeInfoFrame = Presentation::Get()->GetDataSys().GetTimeController()->GetTickCount();
        currentFrame = (float)timeInfoFrame._frame;
        delta = timeInfoFrame._delta;
        state = LAST_CLOTH_STATE_GAME;
    }


    const float frameDelta = currentFrame - mPrevFrame[idx];

    PreClothUpdate(idx);

    if (mLastClothState == state
        && frameDelta < CLOTH_MAX_FRAME_DELTA && frameDelta > -CLOTH_MAX_FRAME_DELTA
        && (mWasRestoredThisFrame || state == LAST_CLOTH_STATE_NIS))
    {
        const float dt = ((delta - mPrevDelta[idx]) + frameDelta) * kUpdateTime;



        job = mEffect[idx]->Update(m_SkinJobHandle[idx], dt >= 0.0f ? dt : -dt, mHipsTransform);

    }
    else
    {
        // Start again from rest: every particle on its driver.







        mLastClothState = state;



        mEffect[idx]->Reset();
        mEffect[idx]->SetSystemPosition(mHipsTransform);
        const int nbParticles = mEffect[idx]->GetNbParticles();
        ROPA::Particle *particles = mEffect[idx]->GetParticles();
        for (int i = 0; i < nbParticles; ++i)
        {
            rw::math::vpu::Vector4 vPosition = *(const rw::math::vpu::Vector4 *)(m_SkinParams[idx].pClothVertex + i * m_SkinParams[idx].uiClothStride);
            particles[i].Init(vPosition);
        }
    }



    mPrevFrame[idx] = currentFrame;

    mPrevDelta[idx] = delta;
    return job;
}

/**
  \brief Ends a cloth part's skinning: runs its cloth job (or the skinning job alone when the cloth
         was reset or there is no effect) to completion, copies the skinned vertices into the double
         buffer, and swaps that buffer into the part's meshes.
  \param idx  The cloth part.
*/
// 0x82E0A0A8
void SkaterPresEntity::EndSkinJob(int idx)
#line 805
{



    PROFILE_SCOPE(EndSkinJob);

    EA::Jobs::Job *job = NULL;

    if (cv_EnableRopa && !mIsClothDisabled)
    {
        PROFILE_SCOPE(ROPA);
        if (mEffect[idx] != NULL)
            job = ClothUpdate(idx);

        if (job == NULL)
        {
            if (mEffect[idx] != NULL)
                mEffect[idx]->WriteDestination();
            else
                job = m_SkinJobHandle[idx];
        }
    }


    if (job != NULL)
    {
        TheJobManager::Get().GetJobScheduler().AddTree(*job);
        job->WaitOn(NULL, NULL, -1);
    }









    renderengine::VertexBuffer::BatchIterator lockedVB;
    m_pVBSkinDblBfr[idx]->Lock(renderengine::VertexBuffer::LOCK_WRITE, lockedVB, 0, 0);



    memcpy(lockedVB.GetLockedBuffer(), m_SkinParams[idx].pDestVertex, m_SkinParams[idx].nNumVerts * m_SkinParams[idx].uiVertexStride);

    m_pVBSkinDblBfr[idx]->Unlock(lockedVB);


    const pegasus::tRModelData *pCPUSkinnedModel = m_vLODMdlInstances[m_uiCurrLODLvl][mCPUSkinnedModelIndexes[idx]].GetModel();

    XCORE_ASSERT(pCPUSkinnedModel != NULL);

    // Swap the double buffer into the meshes.
    renderengine::VertexBuffer *pVB = NULL;
    for (unsigned int i = 0; i < pCPUSkinnedModel->m_iNumMeshes; ++i)
    {


        pVB = pCPUSkinnedModel->m_pMeshTable[i].m_pMesh->m_pVertexBuffer;
        pCPUSkinnedModel->m_pMeshTable[i].m_pMesh->m_pVertexBuffer = m_pVBSkinDblBfr[idx];
    }



    m_pVBSkinDblBfr[idx] = pVB;

    mWasRestoredThisFrame = false;
}

/**
  \brief Sets up a cloth part's skinning: copies the first mesh's vertices (a work buffer and a
         source copy), builds each vertex's bone matrix offset from the meshes' bone matrix counts,
         reads the vertex element offsets and formats, and creates the double buffer.
  \param idx  The cloth part.
*/
// 0x82DF8150
void SkaterPresEntity::InitSkinParams(int idx)
#line 874
{



    XCORE_ASSERT(idx < MAX_ROPA_EFFECTS);

    XCORE_ASSERT(mCPUSkinnedModelIndexes[idx] > -1);

    const pegasus::tRModelData *pCPUSkinnedModel = m_vLODMdlInstances[m_uiCurrLODLvl][mCPUSkinnedModelIndexes[idx]].GetModel();
    XCORE_ASSERT(pCPUSkinnedModel != NULL);

    pegasus::tRMeshData *pSrcMesh = pCPUSkinnedModel->m_pMeshTable[0].m_pMesh;
    XCORE_ASSERT(pSrcMesh != NULL);



    unsigned int nNumBoneMats = 0;
    m_pActualVB[idx] = pSrcMesh->m_pVertexBuffer;
    for (unsigned int i = 0; i < pCPUSkinnedModel->m_iNumMeshes; ++i)
    {
        nNumBoneMats += pCPUSkinnedModel->m_pMeshTable[i].m_pMesh->m_uiNumBoneMats;
    }

    renderengine::MeshHelper::Parameters paramsSrcMesh;
    pSrcMesh->m_pMeshHelper->GetParameters(paramsSrcMesh);

    renderengine::VertexBuffer *vbSrcMesh = const_cast<renderengine::VertexBuffer *>(paramsSrcMesh.GetVertexBuffer(0));
    XCORE_ASSERT(vbSrcMesh != NULL);

    const unsigned int uiVertexStride = pSrcMesh->m_pVertexDescriptor->GetStride();
    const unsigned int nNumVerts = vbSrcMesh->GetBufferSize() / uiVertexStride;

    char *pSkinWorkBuffer = new (kMemCategory_Render, "SKINNED_VERTEX", EA::Allocator::MEM_PERM) char[nNumVerts * uiVertexStride];
    char *pSkinSrcVBCopy = new (kMemCategory_Render, "SKINNED_VERTEX", EA::Allocator::MEM_PERM) char[nNumVerts * uiVertexStride];

    XCORE_ASSERT(pSkinWorkBuffer != NULL);
    XCORE_ASSERT(pSkinSrcVBCopy != NULL);




    renderengine::VertexBuffer::BatchIterator lockedVB;
    vbSrcMesh->Lock(renderengine::VertexBuffer::LOCK_READ, lockedVB, 0, 0);
    char *pvbSrcMesh = (char *)lockedVB.GetLockedBuffer();

    XCORE_ASSERT(pvbSrcMesh != NULL);

    memcpy(pSkinWorkBuffer, pvbSrcMesh, nNumVerts * uiVertexStride);
    memcpy(pSkinSrcVBCopy, pvbSrcMesh, nNumVerts * uiVertexStride);

    vbSrcMesh->Unlock(lockedVB);

    unsigned short *auiMatIndexOffset = new (kMemCategory_Render, "SkaterPresEntity::InitSkinParams", EA::Allocator::MEM_PERM) unsigned short[nNumVerts];
    XCORE_ASSERT(auiMatIndexOffset != NULL);
    memset(auiMatIndexOffset, 0, nNumVerts * sizeof(unsigned short));

    // Each vertex of a later mesh indexes its mesh's bone matrices after those of the meshes before.
    for (int i = 1; i < pCPUSkinnedModel->m_iNumMeshes; ++i)
    {
        pSrcMesh = pCPUSkinnedModel->m_pMeshTable[i].m_pMesh;
        pSrcMesh->m_pMeshHelper->GetParameters(paramsSrcMesh);

        renderengine::IndexBuffer *ibSrcMesh = const_cast<renderengine::IndexBuffer *>(paramsSrcMesh.GetIndexBuffer(0));
        XCORE_ASSERT(ibSrcMesh != NULL);

        renderengine::IndexBuffer::Locked ibSrcMeshLock;

        XCORE_ASSERT_MSG(ibSrcMesh->Lock(renderengine::IndexBuffer::LOCK_READ, ibSrcMeshLock), "Skinning IBLock failed");

        const unsigned short *pibSrcMesh = (const unsigned short *)ibSrcMeshLock.indices;

        XCORE_ASSERT(pibSrcMesh != NULL);


        for (unsigned short j = 0; j < ibSrcMesh->GetNumIndices(); ++j)
        {


            auiMatIndexOffset[pibSrcMesh[j]] = 0;
            for (int k = 0; k < i; ++k)
                auiMatIndexOffset[pibSrcMesh[j]] += pCPUSkinnedModel->m_pMeshTable[k].m_pMesh->m_uiNumBoneMats;
        }


        ibSrcMesh->Unlock(ibSrcMeshLock);
    }

    // The element offsets and formats, from the last mesh's vertex descriptor.

    renderengine::VertexDescriptor::Parameters vdParams;
    pSrcMesh->m_pVertexDescriptor->GetParameters(vdParams);



    m_SkinParams[idx].uiPositionOffset = -1;
    m_SkinParams[idx].posFormat = Render::VF_UNKNOWN;
    m_SkinParams[idx].uiNormalOffset = -1;
    m_SkinParams[idx].normFormat = Render::VF_UNKNOWN;
    m_SkinParams[idx].uiTangentOffset = -1;
    m_SkinParams[idx].tanFormat = Render::VF_UNKNOWN;
    m_SkinParams[idx].uiBinormalOffset = -1;
    m_SkinParams[idx].binormFormat = Render::VF_UNKNOWN;
    m_SkinParams[idx].uiCoordIndexOffset = -1;
    m_SkinParams[idx].coordIndexFormat = Render::VF_UNKNOWN;
    const unsigned int numElements = pSrcMesh->m_pVertexDescriptor->GetNumElements();
    for (unsigned int i = 0; i < numElements; ++i)
    {
        const Render::VFormat format = Render::GetVFormatfromREVormat(vdParams.GetElementFormat(i));
        const renderengine::VertexDescriptor::ElementType type = vdParams.GetElementType(i);
        const int offset = vdParams.GetElementOffset(i);

        switch (type)
        {
            case renderengine::VertexDescriptor::ELEMENTTYPE_XYZ:
            case renderengine::VertexDescriptor::ELEMENTTYPE_XYZRHW:


                m_SkinParams[idx].uiPositionOffset = offset;
                m_SkinParams[idx].posFormat = format;
                break;

            case renderengine::VertexDescriptor::ELEMENTTYPE_NORMAL:
                m_SkinParams[idx].uiNormalOffset = offset;
                m_SkinParams[idx].normFormat = format;
                break;

            case renderengine::VertexDescriptor::ELEMENTTYPE_TANGENT:
                m_SkinParams[idx].uiTangentOffset = offset;
                m_SkinParams[idx].tanFormat = format;
                break;

            case renderengine::VertexDescriptor::ELEMENTTYPE_BINORMAL:
                m_SkinParams[idx].uiBinormalOffset = offset;
                m_SkinParams[idx].binormFormat = format;
                break;

            case renderengine::VertexDescriptor::ELEMENTTYPE_INDICES:
                m_SkinParams[idx].uiIndicesOffset = offset;
                m_SkinParams[idx].indicesFormat = format;
                break;

            case renderengine::VertexDescriptor::ELEMENTTYPE_WEIGHTS:
                m_SkinParams[idx].uiWeightsOffset = offset;
                m_SkinParams[idx].weightsFormat = format;
                break;

            case renderengine::VertexDescriptor::ELEMENTTYPE_INDICES2:
                // The cloth particle index stream.



                m_SkinParams[idx].uiCoordIndexOffset = offset;
                m_SkinParams[idx].coordIndexFormat = format;
                break;
        }
    }





    rw::math::vpu::Matrix44 *matrices = m_vLODMdlInstances[m_uiCurrLODLvl][mCPUSkinnedModelIndexes[idx]].GetMatrices();



    m_SkinParams[idx].m = matrices;
    m_SkinParams[idx].nNumVerts = nNumVerts;
    m_SkinParams[idx].pDestVertex = pSkinWorkBuffer;
    m_SkinParams[idx].pSourceVertex = pSkinSrcVBCopy;
    m_SkinParams[idx].puiMatIndexOffset = auiMatIndexOffset;
    m_SkinParams[idx].uiVertexStride = uiVertexStride;
    m_SkinParams[idx].nNumBoneMats = nNumBoneMats;
    m_SkinParams[idx].fOffset = mCharMaterialModel.vtx_offset();
    m_SkinParams[idx].pClothWorldMatrix = mHipsTransform;
    XCORE_ASSERT(mEffect[idx]);





    m_SkinParams[idx].uiClothStride = sizeof(ROPA::PosNormPair);
    m_SkinParams[idx].pClothVertex = (char *)mEffect[idx]->GetDrivers();
    m_SkinParams[idx].nNumCloth = mEffect[idx]->GetNbParticles();
    m_pVBSkinDblBfr[idx] = Render::CreateVB(m_SkinParams[idx].uiVertexStride * nNumVerts, m_pVBSkinDblBfrResource[idx]);

    XCORE_ASSERT_MSG(m_pVBSkinDblBfr[idx] != NULL, "ERROR creating Vertex Buffer for skin double buffering\n");
}

/**
  \brief Puts a cloth part's own vertex buffer back into its first mesh (keeping the double buffer)
         and refills it with the unskinned source vertices.
  \param idx  The cloth part.
*/
// 0x82DF8B70
void SkaterPresEntity::RestoreVB(int idx)
#line 1063
{



    if (mCPUSkinnedModelIndexes[idx] >= 0)
    {

        pegasus::tRMeshData *pMesh = m_vLODMdlInstances[m_uiCurrLODLvl][mCPUSkinnedModelIndexes[idx]].GetModel()->m_pMeshTable[0].m_pMesh;

        if (pMesh->m_pVertexBuffer != m_pActualVB[idx])
        {



            renderengine::VertexBuffer *pSkinnedVB = pMesh->m_pVertexBuffer;
            pMesh->m_pVertexBuffer = m_pActualVB[idx];
            m_pVBSkinDblBfr[idx] = pSkinnedVB;
        }

        renderengine::VertexBuffer *vb = pMesh->m_pVertexBuffer;



        renderengine::VertexBuffer::BatchIterator lockedVB;
        vb->Lock(renderengine::VertexBuffer::LOCK_WRITE, lockedVB, 0, 0);



        memcpy(lockedVB.GetLockedBuffer(), m_SkinParams[idx].pSourceVertex, m_SkinParams[idx].nNumVerts * m_SkinParams[idx].uiVertexStride);

        vb->Unlock(lockedVB);
    }
}

/**
  \brief Binds the skater's shader constants per part of the current level of detail: the ghost
         factor (transparency), the world shadow lighting texture and sun matrix rows, and GPU
         skinning on; the cloth parts (CPU-skinned) get GPU skinning off.
*/
// 0x82E0A3E8
void SkaterPresEntity::BindConstants()
#line 1094
{


    PresentationEntity::BindConstants();

    Render::RenderParams &renderParams = Render::RenderMan::Get()->GetRenderParams();
    const renderengine::Texture *lightingTexture = Render::RenderMan::Get()->GetWorldShadowMan()->GetTexture();

    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "ghostfactor", &mTransparency, Render::cModelInstance::instanceLevelParam, 1);

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "lightingTexture", (renderengine::Texture *const *)lightingTexture, Render::cModelInstance::effectLevelParam, 1);


        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sunmatx", &m_SunMatX, Render::cModelInstance::instanceLevelParam, 1);
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gPixelParam, "sunmatz", &m_SunMatZ, Render::cModelInstance::instanceLevelParam, 1);

        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetParamPointer(gVertexParam, "fDoGPUSkin", &renderParams.fDoGPUSkinOn, Render::cModelInstance::instanceLevelParam, 1);
    }


    if (!mIsClothDisabled)
    {
        for (int i = 0; i < mNbCPUSkinnedModel; ++i)
        {
            if (mCPUSkinnedModelIndexes[i] > -1)
                m_vLODMdlInstances[m_uiCurrLODLvl][mCPUSkinnedModelIndexes[i]].SetParamPointer(gVertexParam, "fDoGPUSkin", &renderParams.fDoGPUSkinOff, Render::cModelInstance::instanceLevelParam, 1);
        }
    }
}

/**
  \brief Switches to another level of detail: only the highest has cloth parts; then sets the
         skinning up again.
  \param uiNewLOD  The new level of detail.
*/
// 0x82DF1C48
void SkaterPresEntity::SwitchLOD(unsigned int uiNewLOD)
#line 1128
{

    if (uiNewLOD == 0)
    {
        mNbCPUSkinnedModel = m_numClothModels;
    }
    else
    {

        mNbCPUSkinnedModel = 0;
    }




    PresentationEntity::SwitchLOD(uiNewLOD);
    InitSkinning();
}

/**
  \brief Draws an online skater's name (or "Player Name" with kbAlwaysRenderName) above the
         skater, in the player's colour, smaller and fainter with distance, unless in a replay or
         behind the camera.
*/
// 0x82E0AA28
void SkaterPresEntity::DrawName()
#line 1147
{

    if ((m_PeerID != Net::GetLocalPeerID() || kbAlwaysRenderName)

        && !Presentation::Get()->IsInReplay())
    {




        const char *peerName = Net::GetPeerName(m_PeerID);
        if (peerName != NULL || kbAlwaysRenderName)
        {


            Render::cFont *font = Render::GfxMan->fontMan->GetFont(Render::eFont_Trade);

            // The label's place: above the skater's root.
            rw::math::vpu::Vector4 skaterPos = m_MatLtoW.wAxis;
            skaterPos.SetX(skaterPos.GetX() + kfSkaterLabelXAdjust);
            skaterPos.SetY(skaterPos.GetY() + kfSkaterLabelYAdjust);
            rw::math::vpu::Vector4 textLoc = skaterPos;
            textLoc.SetW(1.0f);

            const rw::math::vpu::Vector4 screenPos = textLoc * Render::GfxMan->GetCamera(Render::CAMERAIDX_GAMEVIEWPORT1).GetViewProjectionMatrix();
            if (!(screenPos.GetZ() < 0.0f))
            {
                // Smaller and fainter with the distance from the camera (full size and opacity at it).
                const rw::math::vpu::Matrix44Affine camera = Presentation::Get()->GetCameraPresentation().GetMatrix();
                const float distanceScale = rw::math::vpu::Magnitude(rw::math::vpu::Vector3(textLoc - rw::math::vpu::Vector4(camera.GetW()))) * 0.1f;
                const float fade = (kfSkaterLabelFontFade - 1.0f) * distanceScale + 1.0f;
                const float size = ((kfSkaterLabelFontScale - 1.0f) * distanceScale + 1.0f) * kfSkaterLabelFontSize;

                const xcore::tRGBA playerColour = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS))->GetPlayerColour(m_PeerID);
                const xcore::tRGBA outColour(playerColour.mV.x, playerColour.mV.y, playerColour.mV.z, fade);

                const float x = (screenPos.mV.x / screenPos.mV.w + 1.0f) * 0.5f * (float)Render::GfxMan->GetScreenWidth();
                const float y = (1.0f - (screenPos.mV.y / screenPos.mV.w + 1.0f) * 0.5f) * (float)Render::GfxMan->GetScreenHeight();
                const float z = screenPos.mV.z / screenPos.mV.w;

                const Render::eCAMERAIDX currentCam = Render::GfxMan->GetCurrentCameraIndex();
                Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE_01DEPTH);
                font->SetColor(outColour);
                font->SetScale(size, size);
#line 1200
                font->SetTestDepth(true);
                font->SetWriteDepth(true);

                font->CenterText(x, y, z, kbAlwaysRenderName ? "Player Name" : peerName);







                font->SetTestDepth(false);
                font->SetWriteDepth(false);
                Render::GfxMan->SetCurrentCameraIndex(currentCam);
            }
        }
    }
}

} // namespace Sk8
