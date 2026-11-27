// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::SkaterPresentation: the skaters of the presentation (their render models, poses, recipes).
#ifndef PRESENTATION_SKATER_SKATERPRESENTATION_H
#define PRESENTATION_SKATER_SKATERPRESENTATION_H
#if defined _MSC_VER
    #pragma once
#endif
#include "presentation/PresentationObjects.h"
#include "presentation/renderpresentation.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "anim/posebufferext.h"
namespace Anim { namespace AnimTree { class BlendPoseBuffer; } struct HierarchyData; class PlaybackData; class PlaybackDataManager; }
namespace AnimCmdSys { class AnimCommandSystem; struct SQTExt; }
namespace DataSystem { class DataProvider; } namespace Schema { class CharacterSchema; }
namespace Sk8 { namespace Physics { struct IPhysical; } namespace Skater { class SkaterAnim; } } namespace rw { namespace math { namespace vpu { class VecFloat; } } }
namespace Sk8 {
/// The skaters' presentation: per skater the blended pose, root and hips transforms (DataPostBlend), the
/// render model built from its recipe, and the animation data submitted to the data system.
class SkaterPresentation : public RenderPresentation, public ISkaterPresentationEntityCallbacks
{
    friend class PresentationObj<SkaterPresentation>;
    typedef SkaterManager SourceObject;

    unsigned int GetMaxBufferSize() const { return 14336; }    // 0x82E48140
    void DoSubmit(DataSystem::DataProvider *provider, const SkaterManager *obj_) const;
    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);
public:
    SkaterPresentation();
    virtual ~SkaterPresentation();
    void Init();
    void DeInit();
    void DebugDraw();

    /// The world position of a skater's hips (the hips transform in the skater's root space, then the root).
    // 0x82E0B110
    virtual rw::math::vpu::Vector3 GetHipsPos(unsigned int idx) const {
        XCORE_ASSERT(idx<mCount);
        const rw::math::vpu::Matrix44 temp = rw::math::vpu::Mult(mInterpolatedData[idx].mHipsTransform, mInterpolatedData[idx].root);
        return rw::math::vpu::GetXYZ(temp.GetW());
    }
    // 0x82A6A5B0
    rw::math::vpu::Matrix44 GetHipsMatrix(unsigned int idx) const {
        XCORE_ASSERT(idx<mCount);
        return rw::math::vpu::Mult(mInterpolatedData[idx].mHipsTransform, mInterpolatedData[idx].root);
    }

    virtual const rw::math::vpu::Matrix44 *GetSkaterBoneBuffer(unsigned int idx) const { return mInterpolatedData[idx].mPoseBuffer.GetBuffer(); }    // 0x82E0B1D0
    virtual void RemoveSkater(SkaterPresEntity *pSkaterPresEnt) { RmvEntityFrmRenderViews(reinterpret_cast<PresentationEntity *>(pSkaterPresEnt), Render::eRenderViewAll); }    // 0x82E0B1A0 (see below)
    void RemoveSkater(__int64 peerId, bool, assman::cAssetID assetID);
    void RegRecipe(assman::cAssetID recipeID, __int64 remoteId);
    void DRegRecipe(assman::cAssetID recipeID, __int64 remoteId);
    unsigned int GetIndexFromPlayerIndex(int playerIndex) const;
    unsigned int GetLocalPlayerIndex() const;


    const unsigned int GetSkaterCount() const { return mCount; }    // 0x82CAD508

    rw::math::vpu::Matrix44 GetSkaterBone(unsigned int, unsigned int) const;




    const Anim::PoseBufferExt<rw::math::vpu::Matrix44> &GetSkaterPoseBuffer(unsigned int idx) const { return mInterpolatedData[idx].mPoseBuffer; }    // 0x82F54670

    // 0x82A6A630

    rw::math::vpu::Matrix44 GetSkaterRoot(unsigned int idx) const { XCORE_ASSERT(idx<mCount); return mInterpolatedData[idx].root; }
    /// The world position of a skater's deck: the skateboard bone's pose, in the hips space, then the root.
    rw::math::vpu::Vector3 GetDeckPos(unsigned int idx) const {    // 0x82CAF4D8
        XCORE_ASSERT(idx<mCount);
        const rw::math::vpu::Matrix44 skate = rw::math::vpu::Mult(mInterpolatedData[idx].mPoseBuffer[mSkateboardBone], mInterpolatedData[idx].mHipsTransform);
        const rw::math::vpu::Matrix44 world = rw::math::vpu::Mult(skate, GetSkaterRoot(idx));
        return rw::math::vpu::GetXYZ(world.GetW());
    }
    rw::math::vpu::Matrix44 GetDeckMatrix(unsigned int idx) const {    // 0x82EF4FE0
        XCORE_ASSERT(idx<mCount);
        const rw::math::vpu::Matrix44 deck = rw::math::vpu::Mult(mInterpolatedData[idx].mPoseBuffer[mSkateboardBone], mInterpolatedData[idx].mHipsTransform);
        return rw::math::vpu::Mult(deck, GetSkaterRoot(idx));
    }

    bool IsWipingOut(unsigned int idx) const { XCORE_ASSERT(idx<mCount); return mInterpolatedData[idx].wipingOut != 0; }    // 0x82A6A6D8

    bool IsGhosted(unsigned int) const;

    float GetBoardSpeed(unsigned int) const;

    unsigned int GetNumParts() const;

    void Flush(bool flushRecipes);

    void FlushDefault();

    void InitAnimation();

    void UnInitAnimation();

    assman::cAssetID GetPlayerRecipeID();

    SkaterPresEntity *GetSkaterPresEntity(assman::cAssetID RecipeID);

    SkaterPresEntity *GetSkaterPresEntityFromPlayerIndex(int playerIndex);

    // RemoveSkater casts: SkaterPresEntity is incomplete here (skaterpresentity.h includes presentation.h,
    // which includes this header) and its PresentationEntity base is at offset 0, as the binary passes it.

    /// The data submitted per skater and frame: hips and skateboard transforms, root, peer, board
    /// speed, where its pose is in the buffer, and its state bits.
    struct Data
    {
        rw::math::vpu::Matrix44Affine localHipsT;
        rw::math::vpu::Matrix44Affine localSkateboardT;
        rw::math::vpu::QuatPos root;
        __int64 peerId;
        float boardSpeed;
        unsigned int poseBufferOffset : 16;
        unsigned int playerIndex : 4;
        unsigned int ghosted : 1;
        unsigned int local : 1;
        unsigned int collideable : 1;
        unsigned int opacityMainCameraOnly : 1;
        unsigned int wasteleported : 1;
        unsigned int opacity : 8;
        int wipingOut;
    };

    /// A skater after the blend between two recorded frames: its pose, root and hips transforms
    /// and state.
    struct DataPostBlend
    {
        Anim::PoseBufferExt<rw::math::vpu::Matrix44> mPoseBuffer;
        rw::math::vpu::Matrix44 root;
        rw::math::vpu::Matrix44 mHipsTransform;
        __int64 peerId;
        float boardSpeed;
        unsigned int playerIndex : 4;
        unsigned int ghosted : 1;
        unsigned int local : 1;
        unsigned int collideable : 1;
        unsigned int opacityMainCameraOnly : 1;
        unsigned int opacity : 8;
        unsigned int wasteleported : 1;
        int wipingOut;
    };

    typedef eastl::intrusive_ptr<SkaterPresEntity> SkaterRMIPtr;
    typedef eastl::array<eastl::intrusive_ptr<SkaterPresEntity>,7> RenderModels;
    typedef eastl::fixed_vector<eastl::intrusive_ptr<SkaterPresEntity>,7,1,eastl::allocator> RenderModelsCont;
    typedef eastl::hash_map<__int64,Schema::CharacterSchema *,eastl::hash<__int64>,eastl::equal_to<__int64>,eastl::allocator,0> SkaterPIDToRMap;
    /// The parameters of one body update (UpdateBody).
    struct BodyUpdateParams_t
    {
        rw::math::vpu::Quaternion *qPtr;
        rw::math::vpu::Vector3 *tPtr;
        const SkaterPresentation::Data *dataPrev;
        const SkaterPresentation::Data *dataNext;
        const int *frameDataMap;
        float percent;
        AnimCmdSys::AnimCommandSystem *acs;
        const Anim::HierarchyData *hir;
        unsigned int facepartIdx;
        bool hasFacePart;
        int facepartOffset;
        int facenbBones;
    };

private:
    SkaterPresentation::DataPostBlend mInterpolatedData[7];
    unsigned int mCount;
    unsigned int m_uiNumParts;
    eastl::hash_map<__int64,Schema::CharacterSchema *,eastl::hash<__int64>,eastl::equal_to<__int64>,eastl::allocator,0> m_SkaterPIDtoRMap;
    Anim::PoseBufferExt<AnimCmdSys::SQTExt> mBPSQTBuffer;
    int mHipsBone;
    int mSkateboardBone;
    bool mFaceInit;
    bool mIsAnimInit;
    int mLeftArm;
    int mLeftArmTwist;
    int mLeftForeArm;
    int mLeftForeArmTwist;
    int mLeftForeArmTwist1;
    int mLeftUpLeg;
    int mLeftUpLegTwist;
    int mRightArm;
    int mRightArmTwist;
    int mRightForeArm;
    int mRightForeArmTwist;
    int mRightForeArmTwist1;
    int mRightUpLeg;
    int mRightUpLegTwist;
    unsigned char mOffsetsQ[95];
    unsigned char mOffsetsT[95];
    int mNbBonesQFromMat;
    int mNbBonesTFromMat;
    int mNbBonesLeftHand;
    int mNbBonesRightHand;
    int mOffFace0;
    int mOffFace1;
    int mOffFace2;
    int mNbBonesFace0;
    int mNbBonesFace1;
    int mNbBonesFace2;
    int mNbBonesQ3;
    int mNbBonesQ4;
    int mNbBonesT;
    int mWipeoutFrames;
    Anim::PoseBufferExt<AnimCmdSys::SQTExt> mReplaySQTBuffer[14];
    eastl::array<eastl::intrusive_ptr<SkaterPresEntity>,7> mModels;
    DebugStringRef mDebugStringSpeedkmh;
    DebugStringRef mDebugStringSpeedms;
    DebugStringRef mDebugStringDeckPosition;
    Anim::PoseBufferExt<rw::math::vpu::Matrix44> mPoseBufferForSave;

    bool UpdatePresEntity(const SkaterPresentation::Data &data, eastl::intrusive_ptr<SkaterPresEntity> &rmi, int i, const Anim::HierarchyData *hir);

    Schema::CharacterSchema *AdjustRecipeForAiSkater(const SkaterPresentation::Data &data);

    Schema::CharacterSchema *AdjustRecipeForOnlineSkater(const SkaterPresentation::Data &data);

    Schema::CharacterSchema *RecipeNotFound(const SkaterPresentation::Data &data);

    bool CheckRecipeTable();

    void UpdateSkater(SkaterPresEntity *pSkaterPresEnt, const Anim::PlaybackData *pbd, const SkaterPresentation::Data *dataPrev, const SkaterPresentation::Data *dataNext, SkaterPresentation::DataPostBlend *result, float percent);

    void UpdateBody(unsigned int i, rw::math::vpu::Matrix44 *poseBuffer, SkaterPresentation::BodyUpdateParams_t &bup);

    void UpdateBodies(const Anim::PlaybackDataManager &pbdm, const SkaterPresentation::Data *dataPrev, const SkaterPresentation::Data *dataNext, const int *frameDataMap, const float percent);

    void WriteSkater(DataSystem::DataProvider *provider, const Skater::SkaterAnim *skaterAnim, const Physics::IPhysical *physical, char *ptrQ, char *ptrT, const rw::math::vpu::VecFloat &vRatio, const rw::math::vpu::VecFloat &vZero, const rw::math::vpu::VecFloat &vOne, const rw::math::vpu::VecFloat &vMinusOne) const;

    void ReadSkater(AnimCmdSys::AnimCommandSystem *acs, const Anim::HierarchyData *hir, rw::math::vpu::Quaternion *qPtr, rw::math::vpu::Vector3 *tPtr, const SkaterPresentation::Data *data, AnimCmdSys::SQTExt *srcSQT, AnimCmdSys::SQTExt *destSQT);

    void MoveRootToHips();

    void TwistThatBone(const rw::math::vpu::Quaternion &qBPSrc, const rw::math::vpu::Quaternion &qSrc, const rw::math::vpu::Quaternion &qBPDst, rw::math::vpu::Quaternion &qDst, float ratio);

    void ComputeExpressions();

    void SetDebugStrings(const SkaterPresentation::DataPostBlend *local);

    void FillBlendPoseStream(const Anim::AnimTree::BlendPoseBuffer &, unsigned int *, unsigned int &, const Util::FastString<36> &) const;

    void InitOffsets(const Anim::HierarchyData *hirBody, const Anim::HierarchyData *hirLeftHand, const Anim::HierarchyData *hirRightHand, const Anim::HierarchyData *hirFace);
};

} // namespace Sk8

void AddSQT(AnimCmdSys::SQTExt &src, AnimCmdSys::SQTExt &dst, const rw::math::vpu::Quaternion &q, const rw::math::vpu::Vector3 &t);

#endif // PRESENTATION_SKATER_SKATERPRESENTATION_H
