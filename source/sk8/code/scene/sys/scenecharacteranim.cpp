// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneCharacterAnim: plays a scene's animation on one of its characters, with the
/// arm and leg twist bones driven from their parents.

#include "scenecharacteranim.h"

#include "scenecharacter.h"
#include "scenemanagerimpl.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "animcmd/animcommandsystem.h"
#line 11
#include "anim/animcmd/animsys.h"
#include "anim/animtree/addsqt.h"
#include "anim/animtree/animationevalparams.h"
#include "anim/animtree/setsqt.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "presentation/presentation.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scene/scenemanager.h"
#include "util/globalattributecollection.h"
static cVarBoolRef kNISDebugPrint("NIS", "kNISDebugPrint", "NIS debug print", false, NULL);
static cVarBoolRef kNISCharacterAnimsOn("NIS", "kNISCharacterAnimsOn", "NIS CharacterAnimsOn", true, NULL);

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;
typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > DataBaseManagerSingleton;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > GlobalAttributeCollectionSingleton;

namespace Sk8 {
namespace Scene {

// 0x82F7CDF0
SceneCharacterAnim::SceneCharacterAnim(UCOM::Object *owner, const char *animDBName, const char *animPlayName)
: Anim::Animatable(owner, Anim::TRANSIENT), mAnimValid(false), mAnimDBName(animDBName), mAnimPlayName(animPlayName), mSceneCharacter(static_cast<SceneCharacter *>(owner)),
  mTrajBoneIndex(-1), mHipsBoneIndex(-1), mSkateboardBoneIndex(-1)
{
    mHipsPos = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
    Init();
}

// 0x82F7CF00
SceneCharacterAnim::~SceneCharacterAnim()
{
    Purge();
}

/// Plays another animation: the animation database animDBName (loaded with the scene) and its animation animPlayName.
// 0x82F7CFE0
void SceneCharacterAnim::SwapAnimation(const char *animDBName, const char *animPlayName)
{
    Purge();
    mAnimDBName = animDBName;
    mAnimPlayName = animPlayName;
    Init();
}

/// Sets up the animation: the database the scene loader loaded, the twist bones, an anim command system, playback data and the bind pose.
// 0x82F6F478
void SceneCharacterAnim::Init()
{
    // The scene loader loaded the animation database with the scene; NIS character animations can be
    // switched off (kNISCharacterAnimsOn).
    void *animData = SceneManagerSingleton::Get().GetImpl()->Loader()->GetAnimLoaderData(mAnimDBName.c_str());
    if (animData != NULL && kNISCharacterAnimsOn)
        mAnimValid = true;
    else
        mAnimValid = false;
    if (!mAnimValid)
        return;

    // A database over the loaded buffer (the loader keeps the buffer).
    Anim::DataBase *db = new Anim::DataBase(DataBaseManagerSingleton::Get());
    db->SetDBContent(animData, Anim::DataBase::E_DONT_DELETE);

    // The database's skeleton; the bind pose has the skeleton's name.
    const Anim::HierarchyData *hir = db->GetHierarchy();
    const Util::FastString<36> &hirName = hir->GetName();
    XCORE_ASSERT(hir->GetNbBones() > 0);

    XCORE_PRINT("Scene", "[Scene] Number of bones %d\n", hir->GetNbBones());

    // The bones ComputeExpressions twists: each twist bone follows part of its parent's twist.

    // Left arm: the upper arm twist bone and the two forearm twist bones.
    mLeftArm = hir->GetBone(Util::FastString<30>("LeftArm"));
    mLeftArmTwist = hir->GetBone(Util::FastString<30>("LeftArmTwist"));
    mLeftForeArm = hir->GetBone(Util::FastString<30>("LeftForeArm"));
    mLeftForeArmTwist = hir->GetBone(Util::FastString<30>("LeftForeArmTwist"));
    mLeftForeArmTwist1 = hir->GetBone(Util::FastString<30>("LeftForeArmTwist1"));

    // Left leg: the thigh twist bone.
    mLeftUpLeg = hir->GetBone(Util::FastString<30>("LeftUpLeg"));
    mLeftUpLegTwist = hir->GetBone(Util::FastString<30>("LeftUpLegTwist"));

    // Right arm.
    mRightArm = hir->GetBone(Util::FastString<30>("RightArm"));
    mRightArmTwist = hir->GetBone(Util::FastString<30>("RightArmTwist"));
    mRightForeArm = hir->GetBone(Util::FastString<30>("RightForeArm"));
    mRightForeArmTwist = hir->GetBone(Util::FastString<30>("RightForeArmTwist"));
    mRightForeArmTwist1 = hir->GetBone(Util::FastString<30>("RightForeArmTwist1"));

    // Right leg.
    mRightUpLeg = hir->GetBone(Util::FastString<30>("RightUpLeg"));
    mRightUpLegTwist = hir->GetBone(Util::FastString<30>("RightUpLegTwist"));

    // The bind pose and the animated pose as SQTs (EvalCurrAnim twists the animated one).
    mBPSQTBuffer.Init(hir, EA::Allocator::MEM_PERM);
    mTwistSQTBuffer.Init(hir, EA::Allocator::MEM_PERM);

    // An anim command system of its own, named after the animation (the playback data finds it by
    // that name): immediate mode, fetch and blend, at most 6 fetches, 3 set-replace SQT commands,
    // 13 SQT commands, 1 set-matrix command and 2 matrix commands per entity, averages half of
    // those, no n-blends.
    AnimCmdSys::ACSParams params;
    params.SetSQTMatrixMaximums(6, 3, 13, 1, 2);
    params.SetSQTMatrixDefaultAverages();
    params.MaxNBlendCommandsPerAnimEntity = 0;
    params.mode = AnimCmdSys::IMMEDIATE;
    params.fetchmode = AnimCmdSys::FETCHBLEND;
    params.category = AnimCmdSys::JOB_CATEGORY_1;

    Anim::AnimCmd::FetchSys *fSys;
    AnimCmdSys::AnimCommandSystem *acs = Presentation::Get()->GetACSManager().NewACS(DataBaseManagerSingleton::Get(), Util::FastString<36>(mAnimPlayName.c_str()), hir, fSys, 8, params, 0.5f, false, 0);

    // The playback data of the animation: the command system, the skeleton and the database.
    Anim::PlaybackData *playbackData = new Anim::PlaybackData(Presentation::Get()->GetPlaybackDataManager(), Util::FastString<36>(mAnimPlayName.c_str()), 0);
    playbackData->SetAnimCommandSystem(acs);
    playbackData->SetFetchSys(fSys);
    playbackData->SetSkeleton(hir);
    playbackData->GetDBList().push_back(db);

    // The bones EvalCurrAnim and the scene camera need: the trajectory (the character's root in the
    // scene), the hips (followed by the camera; the hand on the hand-over scene) and the skateboard.
    // (Blank lines: the asserts and prints below are on the lines the binary reports.)






















    // EvalCurrAnim moves the hips transform to the trajectory bone.
    mTrajBoneIndex = playbackData->GetSkeleton()->GetBone(Util::FastString<30>("Trajectory"));
    XCORE_PRINT("Scene", "[Scene] mTrajBoneIndex %d\n", mTrajBoneIndex);
    XCORE_ASSERT_MSG(mTrajBoneIndex != -1, "the bone named Trajectory is not in the skeleton");

    // The hand-over camera scene follows the right hand instead of the hips.
    mHipsBoneIndex = playbackData->GetSkeleton()->GetBone(
        rw::core::stdc::StringCompare(mAnimDBName.c_str(), "scene/anim/Hand_Over_Cam1.abin") != 0
            ? Util::FastString<30>("Hips")
            : Util::FastString<30>("RightHand"));



    XCORE_PRINT("Scene", "[Scene] mHipsBoneIndex %d\n", mHipsBoneIndex);
    XCORE_ASSERT_MSG(mHipsBoneIndex != -1, "the bone named Hips is not in the skeleton");

    mSkateboardBoneIndex = playbackData->GetSkeleton()->GetBone(Util::FastString<30>("Skateboard_Root"));
    XCORE_PRINT("Scene", "[Scene] mSkateboardBoneIndex %d\n", mSkateboardBoneIndex);
    XCORE_ASSERT_MSG(mSkateboardBoneIndex != -1, "the bone named Skateboard_Root is not in the skeleton");

    // Evaluate the bind pose once into mBPSQTBuffer (GetAnimTree adds it to every animation).
    const Anim::DataHeaderSt *bindPose = playbackData->GetPose(hirName);
    Anim::AnimTree::Pose bindposeNode;
    bindposeNode.Init(bindPose);
    Anim::AnimTree::tAnimationEvalParams evalParams(acs, fSys, true, 0.0f);

    acs->BeginCommandSet();
    acs->BeginCommands();
    bindposeNode.Eval(evalParams, true);
    acs->ExtractSQT(mBPSQTBuffer.GetBuffer());
    acs->EndCommands();
    acs->EndCommandSet();
    acs->Sync();

    Animatable::Init(playbackData, bindPose, 1024, 2, 1);
}

/**
  \brief Releases what Init set up: the anim command system, the playback data and its databases.
*/
// 0x82F79318
void SceneCharacterAnim::Purge()
{
    if (!mAnimValid)
        return;

    Presentation::Get()->GetACSManager().DeleteACS(Util::FastString<36>(mAnimPlayName.c_str()));

    Anim::PlaybackData *playbackData = Presentation::Get()->GetPlaybackDataManager().GetPlaybackData(Util::FastString<36>(mAnimPlayName.c_str()), 0);
    if (playbackData != NULL)
    {
        eastl::list<const Anim::DataBase *, eastl::allocator> &dbList = playbackData->GetDBList();
        for (eastl::list<const Anim::DataBase *, eastl::allocator>::iterator it = dbList.begin(); it != dbList.end(); ++it)
        {
            delete *it;
        }
        dbList.erase(dbList.begin(), dbList.end());

        delete playbackData;
    }
}


/// Restarts the animation from its start.
// 0x82F7A8B0
void SceneCharacterAnim::ResetAnim()
{
    if (mAnimValid)
        PlayAnim(Util::FastString<36>(mAnimPlayName.c_str()), 1.0f, 0.0f);
}

/// Restarts the animation at time (seconds).
// 0x82F7B378
void SceneCharacterAnim::SetAnimToTime(float time)
{
    if (mAnimValid)
        PlayAnim(Util::FastString<36>(mAnimPlayName.c_str()), 1.0f, time);
}

/**
  \brief The animation tree of animName (Animatable's) with the bind pose added (AddSQT of the bind pose SQTs, the motion of the animation).
  \return  The tree, or NULL when there is no animation or no such animation.
*/
// 0x82F5F908
Anim::AnimTree::Animation *SceneCharacterAnim::GetAnimTree(PoolStack<Anim::AnimTree::Animation> *tree, const Util::FastString<36> &animName)
{
    Anim::AnimTree::Animation *anim = NULL;
    if (mAnimValid)
    {
        anim = Animatable::GetAnimTree(tree, animName);
        if (anim != NULL)
        {
            Anim::AnimTree::SetSQT *bindPose = tree->Push<Anim::AnimTree::SetSQT>();
            bindPose->Init(mBPSQTBuffer.GetBuffer());
            Anim::AnimTree::AddSQT *addSQT = tree->Push<Anim::AnimTree::AddSQT>();
            addSQT->Init(anim, bindPose, Anim::AnimTree::AddSQT::OperandA);
            anim = addSQT;
        }
    }
    return anim;
}

/**
  \brief Gives a twist bone part of its parent bone's twist (the rotation about the bone's x axis, its length).
  \param qBPSrc  The parent's bind pose rotation.
  \param qSrc    The parent's rotation.
  \param qBPDst  The twist bone's bind pose rotation.
  \param qDst    Receives the twist bone's rotation: its bind pose turned by ratio of the parent's twist.
  \param ratio   The share of the twist.
*/
// 0x82F59E90
void SceneCharacterAnim::TwistThatBone(const rw::math::vpu::Quaternion &qBPSrc, const rw::math::vpu::Quaternion &qSrc, const rw::math::vpu::Quaternion &qBPDst, rw::math::vpu::Quaternion &qDst, float ratio)
{
    // The parent's rotation relative to its bind pose.
    const rw::math::vpu::Quaternion q = rw::math::vpu::Inverse(qBPSrc) * qSrc;

    // Where the rotation takes the bone's x axis, and the swing that takes it there.
    rw::math::vpu::Vector3 v(1.0f, 0.0f, 0.0f);
    v = rw::math::vpu::TransformVector(v, q);
    const float x = v.GetX();
    const float y = v.GetY();
    const float z = v.GetZ();
    const float s = rw::math::vpu::Sqrt(rw::math::vpu::VecFloat(y * y + z * z));
    const float angle = rw::math::vpu::ATan2(rw::math::vpu::VecFloat(s), rw::math::vpu::VecFloat(x)) * 0.5f;
    const float cosa = rw::math::vpu::Cos(rw::math::vpu::VecFloat(angle));
    const float sina = rw::math::vpu::Sin(rw::math::vpu::VecFloat(angle));
    const rw::math::vpu::Quaternion qx(0.0f, sina * (1.0f / s) * z, -(sina * (1.0f / s) * y), cosa);

    // What is left once the swing is undone is the twist about x (as the shorter rotation).
    const rw::math::vpu::Quaternion twist = qx * q;
    float twistX = twist.GetX();
    float twistW = twist.GetW();
    if (twistW < 0.0f)
    {
        twistX = -twistX;
        twistW = -twistW;
    }
    const float twistAngle = rw::math::vpu::ATan2(rw::math::vpu::VecFloat(twistX), rw::math::vpu::VecFloat(twistW)) * ratio;

    qDst = rw::math::vpu::Quaternion((float)rw::math::vpu::Sin(rw::math::vpu::VecFloat(twistAngle)), 0.0f, 0.0f, (float)rw::math::vpu::Cos(rw::math::vpu::VecFloat(twistAngle)));
    qDst = qBPDst * qDst;
}

/**
  \brief Twists the arm, forearm and upper leg twist bones of the animated pose (the animation attributes' twist ratios).
*/
// 0x82F5F9F0
void SceneCharacterAnim::ComputeExpressions()
{
    AnimCmdSys::SQTExt *twistSQTs = mTwistSQTBuffer.GetBuffer();
    AnimCmdSys::SQTExt *bindPoseSQTs = mBPSQTBuffer.GetBuffer();

    TwistThatBone(bindPoseSQTs[mLeftArm].mQuat, twistSQTs[mLeftArm].mQuat, bindPoseSQTs[mLeftForeArmTwist].mQuat, twistSQTs[mLeftForeArmTwist].mQuat, GlobalAttributeCollectionSingleton::Get().animation_twistbones->ArmTwistRatio());
    TwistThatBone(bindPoseSQTs[mLeftForeArm].mQuat, twistSQTs[mLeftForeArm].mQuat, bindPoseSQTs[mLeftForeArmTwist].mQuat, twistSQTs[mLeftForeArmTwist].mQuat, GlobalAttributeCollectionSingleton::Get().animation_twistbones->ForeArmTwistRatio());
    TwistThatBone(bindPoseSQTs[mLeftForeArm].mQuat, twistSQTs[mLeftForeArm].mQuat, bindPoseSQTs[mLeftForeArmTwist1].mQuat, twistSQTs[mLeftForeArmTwist1].mQuat, GlobalAttributeCollectionSingleton::Get().animation_twistbones->ForeArmTwist1Ratio());
    TwistThatBone(bindPoseSQTs[mLeftUpLeg].mQuat, twistSQTs[mLeftUpLeg].mQuat, bindPoseSQTs[mLeftUpLegTwist].mQuat, twistSQTs[mLeftUpLegTwist].mQuat, GlobalAttributeCollectionSingleton::Get().animation_twistbones->UpLegTwistRatio());
    TwistThatBone(bindPoseSQTs[mRightArm].mQuat, twistSQTs[mRightArm].mQuat, bindPoseSQTs[mRightForeArmTwist].mQuat, twistSQTs[mRightForeArmTwist].mQuat, GlobalAttributeCollectionSingleton::Get().animation_twistbones->ArmTwistRatio());
    TwistThatBone(bindPoseSQTs[mRightForeArm].mQuat, twistSQTs[mRightForeArm].mQuat, bindPoseSQTs[mRightForeArmTwist].mQuat, twistSQTs[mRightForeArmTwist].mQuat, GlobalAttributeCollectionSingleton::Get().animation_twistbones->ForeArmTwistRatio());
    TwistThatBone(bindPoseSQTs[mRightForeArm].mQuat, twistSQTs[mRightForeArm].mQuat, bindPoseSQTs[mRightForeArmTwist1].mQuat, twistSQTs[mRightForeArmTwist1].mQuat, GlobalAttributeCollectionSingleton::Get().animation_twistbones->ForeArmTwist1Ratio());
    TwistThatBone(bindPoseSQTs[mRightUpLeg].mQuat, twistSQTs[mRightUpLeg].mQuat, bindPoseSQTs[mRightUpLegTwist].mQuat, twistSQTs[mRightUpLegTwist].mQuat, GlobalAttributeCollectionSingleton::Get().animation_twistbones->UpLegTwistRatio());
}

/**
  \brief Evaluates the animation into the pose buffer: the twist bones are recomputed, and the hips
         transform moves to the trajectory bone, so the character object follows the hips.
*/
// 0x82F685C0
void SceneCharacterAnim::EvalCurrAnim()
{
    PROFILE_FUNCTION();
    if (mAnimValid)
    {
        AnimCmdSys::AnimCommandSystem *acs = GetPlaybackData()->GetAnimCommandSystem();
        Anim::AnimTree::tAnimationEvalParams evalParams(acs, GetPlaybackData()->GetFetchSys(), true, 0.0f);

        // The animation (or the bind pose without one) as SQTs.
        acs->BeginCommandSet();
        acs->BeginCommands();
        Anim::AnimTree::Animation *anim = GetCurrAnim();
        if (anim == NULL)
            anim = &mBindPoseNode;
        anim->Eval(evalParams, true);
        acs->ExtractSQT(mTwistSQTBuffer.GetBuffer());
        acs->EndCommands();
        acs->EndCommandSet();
        acs->Sync();

        // The hips transform comes out of the pose (the hips bone becomes the identity).
        AnimCmdSys::SQTExt &hips = mTwistSQTBuffer.GetBuffer()[mHipsBoneIndex];
        const rw::math::vpu::Matrix44Affine hipsTransform = rw::math::vpu::Matrix44AffineFromQuaternionTranslation(hips.mQuat, reinterpret_cast<const rw::math::vpu::Vector3 &>(hips.mTrans));
        const rw::math::vpu::Vector4 unitScale(1.0f, 1.0f, 1.0f, 1.0f);
        const rw::math::vpu::Quaternion identityQuat(0.0f, 0.0f, 0.0f, 1.0f);
        const rw::math::vpu::Vector4 origin(0.0f, 0.0f, 0.0f, 1.0f);
        hips.mQuat = identityQuat;
        hips.mScale = unitScale;
        hips.mTrans = origin;

        ComputeExpressions();

        // The pose: the twisted SQTs times the inverse bind pose.
        acs->BeginCommandSet();
        acs->BeginCommands();
        rw::math::vpu::Matrix44 *invBindPose = mSceneCharacter->GetInvBindPoseBuffer();
        acs->SetSQT(mTwistSQTBuffer.GetBuffer());
        acs->SetMatrix(reinterpret_cast<const rw::math::vpu::Matrix44Affine *>(invBindPose));
        acs->PoseWithMatMult();
        rw::math::vpu::Matrix44Affine *poseBuffer = GetPoseBuffer().GetBuffer();
        acs->ExtractMatrix(poseBuffer);
        acs->EndCommands();
        acs->EndCommandSet();
        acs->Sync();

        // The character object goes where the animation's trajectory puts it in the scene, moved
        // by the hips; the trajectory bone takes the hips transform.
        rw::math::vpu::Matrix44 animLtoW(poseBuffer[mTrajBoneIndex]);
        rw::math::vpu::Matrix44 sceneTransform = mSceneCharacter->GetSceneTransform();
        rw::math::vpu::Matrix44 objectTransform = rw::math::vpu::Mult(animLtoW, sceneTransform);
        mHipsPos = rw::math::vpu::TransformPoint(hipsTransform.wAxis, objectTransform);
        mSceneCharacter->SetObjectTransform(rw::math::vpu::Mult(rw::math::vpu::Matrix44(hipsTransform), objectTransform));
        poseBuffer[mTrajBoneIndex] = hipsTransform;
        // (Blank lines: the asserts and prints below are on the lines the binary reports.)


















        if (kNISDebugPrint)
        {
            XCORE_PRINT("Scene", "[Scene] Character %s matrix info:\n", mSceneCharacter->GetSchemaName());
            XCORE_PRINT("Scene", "[Scene] animLtoW\n");
            PrintMatrix44(animLtoW);
            XCORE_PRINT("Scene", "[Scene] sceneTransform\n");
            PrintMatrix44(sceneTransform);
            XCORE_PRINT("Scene", "[Scene] objectTransform\n");
            PrintMatrix44(objectTransform);
        }
    }
}
// 0x82F57618
rw::math::vpu::Vector3 SceneCharacterAnim::GetHipsPosition()
{
    return mHipsPos;
}
// 0x82F5A3A8
void SceneCharacterAnim::PrintVector3(rw::math::vpu::Vector3 &vec)
{
    XCORE_PRINT("Scene", "    %+1.16e %+1.16e %+1.16e\n", (float)vec.GetX(), (float)vec.GetY(), (float)vec.GetZ());
}
// 0x82F5A450
void SceneCharacterAnim::PrintVector4(rw::math::vpu::Vector4 &vec)
{
    XCORE_PRINT("Scene", "    %+1.16e %+1.16e %+1.16e %+1.16e\n", (float)vec.GetX(), (float)vec.GetY(), (float)vec.GetZ(), (float)vec.GetW());
}
// 0x82F5A510
void SceneCharacterAnim::PrintMatrix44(rw::math::vpu::Matrix44 &matrix)
{
    XCORE_PRINT("Scene", "    %+1.16e %+1.16e %+1.16e %+1.16e\n", (float)matrix.xAxis.GetX(), (float)matrix.xAxis.GetY(), (float)matrix.xAxis.GetZ(), (float)matrix.xAxis.GetW());
    XCORE_PRINT("Scene", "    %+1.16e %+1.16e %+1.16e %+1.16e\n", (float)matrix.yAxis.GetX(), (float)matrix.yAxis.GetY(), (float)matrix.yAxis.GetZ(), (float)matrix.yAxis.GetW());
    XCORE_PRINT("Scene", "    %+1.16e %+1.16e %+1.16e %+1.16e\n", (float)matrix.zAxis.GetX(), (float)matrix.zAxis.GetY(), (float)matrix.zAxis.GetZ(), (float)matrix.zAxis.GetW());
    XCORE_PRINT("Scene", "    %+1.16e %+1.16e %+1.16e %+1.16e\n", (float)matrix.wAxis.GetX(), (float)matrix.wAxis.GetY(), (float)matrix.wAxis.GetZ(), (float)matrix.wAxis.GetW());
}

} // namespace Scene
} // namespace Sk8
