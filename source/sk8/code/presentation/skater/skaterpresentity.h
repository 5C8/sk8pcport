// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SkaterPresEntity: the render entity of a skater (skinning, cloth, opacity, wipe-out state).

#ifndef PRESENTATION_SKATER_SKATERPRESENTITY_H
#define PRESENTATION_SKATER_SKATERPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "command/commanddata.h"
#include "EASTL/bitset.h"
#include "render/RenderView.h"
#line 14
#include "presentation/presentation.h"
#include "render/skinning/skinning.h"
namespace Anim { struct HierarchyData; }
namespace EA { namespace Jobs { class Job; } }
namespace ROPA { class Effect; }
namespace Schema { class CharacterSchema; }
namespace Sk8 { class ISkaterPresentationEntityCallbacks; namespace Render { struct MeshContext; } }
namespace renderengine { class VertexBuffer; }
namespace xcore { class ASyncLoadOp; }


static cVarBoolRef kRenderSkaters("Render_Settings", "kRenderSkaters", "Render Skaters", true, NULL);

namespace Sk8 {

/// A skater's render model: skinned on jobs (CPU-skinned models double-buffered), with ROPA cloth
/// effects, its position at the skater's hips, its opacity (ghosted below 1) and wipe-out frames.
class SkaterPresEntity : public PresentationEntity
{
    typedef eastl::vector<unsigned int *,eastl::allocator> arrUint32P_t;
    typedef eastl::vector<unsigned int,eastl::allocator> arrUint32_t;
public:
    /// What the cloth was last updated for.
    enum LastClothState_t
    {
        LAST_CLOTH_STATE_INVALID = 0,
        LAST_CLOTH_STATE_GAME = 1,
        LAST_CLOTH_STATE_NIS = 2,
        LAST_CLOTH_STATE_COUNT = 3,
    };

    SkaterPresEntity(eEntityType entityType, unsigned int index, ISkaterPresentationEntityCallbacks &presentationCallbackHandler, const Anim::HierarchyData *hir, Schema::CharacterSchema *recipe, bool isClothDisabled, __int64);

    virtual ~SkaterPresEntity();

    void DebugDraw();



    unsigned int GetIndex() { return mIndex; }                // 0x82DF1738
    void SetIndex(unsigned int index) { mIndex = index; }     // 0x82DF1748

    rw::math::vpu::Matrix44 *GetInvBindPoseMatrixBuffer() { return InvBindPoseBuffer; }    // 0x82DF1758

    virtual void UpdateConstants();

    virtual void Update();

    virtual void DebugRender();

    const rw::math::vpu::Matrix44 *GetBoneTransforms() const;

    virtual const xcore::xvector<Render::MeshContext *,37,0> &GetCulledMeshList();

    virtual void BindConstants();






    virtual bool IsEnabled() { return kRenderSkaters; }    // 0x82DFF8A0

    // 0x82DFF8C0
    virtual const rw::math::vpu::Vector4 &GetBoundsCenter() { return GetPosition(); }

    /// The skater's hips position (from the presentation callbacks), as a point.
    // 0x82DFF8D8

    virtual const rw::math::vpu::Vector4 &GetPosition()
    {
        mSkaterPosition = rw::math::vpu::Vector4(mPresentationCallbackHandler->GetHipsPos(mIndex).mV);
        mSkaterPosition.SetW(1.0f);
        return mSkaterPosition;
    }

    void SetOpacity(float level, bool mainCameraOnly)    // 0x82DF7E20
    {
        // Ghosted while not fully opaque; a main-camera-only opacity is not shown from the other cameras.
        mIsGhosted = !(mainCameraOnly && Presentation::Get()->GetCameraPresentation().GetCurrentCamera() != 0) && level < 1.0f;
        mTransparency.SetX(level);
    }

    float GetOpacity();

    /// The wipe-out frames, limited to [0, cv_NbWipeOutFrames].




    void SetWipeoutFrames(int framesInWipeout) {    // 0x82DF1768
        mFramesInWipeOut = eastl::min_alt((float)(int)cv_NbWipeOutFrames, eastl::max_alt(0.0f, (float)framesInWipeout));
    }
    bool IsWipingOut() const { return mFramesInWipeOut > 0.0f; }    // 0x82DF17D8

    __int64 GetPeerID() { return m_PeerID; }    // 0x82DF1808

    virtual const xcore::xvector<SORT_KEY_TYPE,37,0> &GetMtlSrtKeyList();

    // 0x82F54688
    void SetPresentationCallbacksHandler(ISkaterPresentationEntityCallbacks *pPresentationCallbackHandler) {
        XCORE_ASSERT(pPresentationCallbackHandler != NULL);
        mPresentationCallbackHandler = pPresentationCallbackHandler;
    }

    ISkaterPresentationEntityCallbacks *GetPresentationCallbacksHandler() { return mPresentationCallbackHandler; }    // 0x82F54700

    virtual void DrawName();

    void SetWasRestored() { mWasRestoredThisFrame = true; }    // 0x82DF1818

protected:
    virtual void InitSkinning();

    virtual void InitCloth();

    virtual void SwitchLOD(unsigned int uiNewLOD);

private:
    void InitSkinParams(int idx);

    void BeginSkinJob(int idx);

    void EndSkinJob(int idx);

    void RestoreVB(int idx);

    renderengine::VertexBuffer *CreateVB(unsigned int);

    bool ClothInit(int idx);

    void PreClothUpdate(int idx);

    EA::Jobs::Job *ClothUpdate(int idx);

    unsigned int mIndex;
    ISkaterPresentationEntityCallbacks *mPresentationCallbackHandler;
    rw::math::vpu::Vector4 mSkaterPosition;
    const Anim::HierarchyData *mHir;
    Attrib::Gen::rendering mRenderAttribs;
    rw::math::vpu::Matrix44 *InvBindPoseBuffer;
    eastl::vector<unsigned int *,eastl::allocator> msBoneRemapTable;
    eastl::vector<unsigned int,eastl::allocator> m_uiMaxBones;
    rw::math::vpu::Matrix44 mHipsTransform;
    SkaterPresEntity::LastClothState_t mLastClothState;
    static const int MAX_ROPA_EFFECTS;
    ROPA::Effect *mEffect[4];
    xcore::ASyncLoadOp *mEffectLoadStatus[4];
    float mPrevFrame[4];
    float mPrevDelta[4];
    float mFramesInWipeOut;
    bool mbROPAInitDone[4];
    int mCPUSkinnedModelIndexes[4];
    int mNbCPUSkinnedModel;
    int mNbClothEffectStillLoading;
    int m_numClothModels;
    int mHipsBone;
    Render::SkinParams m_SkinParams[4];
    bool mBindConstantsDone;
    EA::Jobs::Job *m_SkinJobHandle[4];
    bool m_bSkinningEnabled;
    bool mIsClothDisabled;
    bool m_bJobEnded[4];
    rw::math::vpu::Vector4 mTransparency;
    bool mIsGhosted;
    bool mWasRestoredThisFrame;
    __int64 m_PeerID;
    renderengine::VertexBuffer *m_pVBSkinDblBfr[4];
    rw::Resource m_pVBSkinDblBfrResource[4];
    renderengine::VertexBuffer *m_pActualVB[4];
    Attrib::Gen::material_model mCharMaterialModel;
};

} // namespace Sk8

void ConvertGUIDtoHexROPAfilename(unsigned __int64 guid, char *str);

#endif // PRESENTATION_SKATER_SKATERPRESENTITY_H
