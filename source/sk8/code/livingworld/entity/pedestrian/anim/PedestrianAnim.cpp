// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cPedestrianAnim: a pedestrian's animation (bind pose, mirroring, full skeleton and sim LOD evaluation).
#include "PedestrianAnim.h"

#include "anim/animcmd/animsys.h"
#include "anim/animdebugdumper.h"
#include "anim/animtree/addsqt.h"
#include "anim/animtree/animationevalparams.h"
#include "anim/animtree/mirror.h"
#include "anim/animtree/setsqtbyid.h"
#include "debug/debugoverlay.h"
#include "livingworld/datatypes.h"
#include "livingworld/livingworldanimdebugdumper.h"
#include "livingworld/livingworldconstants.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"

namespace Anim {

/**
  \brief Sets up the animatable on the pedestrian playback data, with the pose named after its skeleton.
  \param owner       The pedestrian.
  \param bindposeId  The ID of the bind pose SQTs (SetSQTById).
  \param hir         The skeleton, used for mirroring.
*/
// 0x82B4AA38
cPedestrianAnim::cPedestrianAnim(Sk8::Entity *owner, unsigned int bindposeId, const HierarchyData *hir)
    : ChannelAnimatable(owner, TRANSIENT),
      Hierarchy(hir),
      BindPoseSQTId(bindposeId),
      mBlendPoseBuffer(AnimTree::BlendPoseBuffer::E_MAINBUFFER),
      Mirrored(false)
{
    const PlaybackData *playbackData =
        Sk8::TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(Sk8::LivingWorld::kPedestrianPlaybackName, 0);
    Animatable::Init(playbackData, playbackData->GetPose(playbackData->GetSkeleton()->GetName()), 1024, 3, 2);
    InitChannelAnimatable(256, 3);
}

// 0x82B4AD20
cPedestrianAnim::~cPedestrianAnim()
{
}

/**
  \brief Builds the animation tree of an animation on the bind pose, mirrored when the pedestrian is.
  \param tree      The tree pool.
  \param animName  The animation.
  \return          The tree's root, NULL when the animation is unknown.
*/
// 0x82B35668
AnimTree::Animation *cPedestrianAnim::GetAnimTree(PoolStack<AnimTree::Animation> *tree, const Util::FastString<36> &animName)
{
    AnimTree::Animation *anim = AddBindPose(tree, Animatable::GetAnimTree(tree, animName));
    if (Mirrored)
    {
        AnimTree::Mirror *mirror = tree->Push<AnimTree::Mirror>();
        mirror->Init(anim, Hierarchy, AnimCmdSys::UseTrajectoryWithAdjtoChildren);
        anim = mirror;
    }
    return anim;
}

/**
  \brief Adds the bind pose SQTs (BindPoseSQTId) to an animation.
  \param tree  The tree pool.
  \param anim  The animation (may be NULL).
  \return      The AddSQT node, NULL when anim is NULL.
*/
// 0x82B35740
AnimTree::Animation *cPedestrianAnim::AddBindPose(PoolStack<AnimTree::Animation> *tree, AnimTree::Animation *anim)
{
#line 84
    XCORE_ASSERT(tree != 0);
    AnimTree::Animation *result = anim;
    if (anim != NULL)
    {
        AnimTree::SetSQTById *bindPose = tree->Push<AnimTree::SetSQTById>();
        bindPose->Init(BindPoseSQTId);
        AnimTree::AddSQT *add = tree->Push<AnimTree::AddSQT>();
        add->Init(anim, bindPose, AnimTree::AddSQT::OperandA);
        result = add;
    }
    return result;
}

static cVarFloatRef kPedBlendCullThresh("Animation_BlendCullThresh", "kPedBlendCullThresh", "Ped BlendCullThresh", 0.1f, 0.0, 0.5, NULL);

/**
  \brief The blend weight below which the pedestrians' blend trees cull a branch (kPedBlendCullThresh).
*/
// 0x82B23EE0
float cPedestrianAnim::GetBlendCullThresh() const
{
    return kPedBlendCullThresh;
}

/**
  \brief Evaluates the current animation at sim LOD: the pose times the inverse bind pose, extracted to the
         entity's pose buffer (both through the command system's callbacks).
  \param pbd               The playback data (command system, fetch system).
  \param id                The callback user data.
  \param poseBuffer        Unused.
  \param updateOldTime     Whether the clips update their previous time.
  \param blendFrames       Which fetches blend.
  \param uniformScaleSize  Unused.
*/
// 0x82B23F00
void cPedestrianAnim::EvalCurrAnimForSimLOD(const PlaybackData *pbd, unsigned int id, rw::math::vpu::Matrix44Affine *poseBuffer, bool updateOldTime, AnimCmdSys::ACSFetchMode blendFrames, float uniformScaleSize)
{
    AnimCmdSys::AnimCommandSystem *acs = pbd->GetAnimCommandSystem();
    const AnimTree::tAnimationEvalParams evalParams(acs, pbd->GetFetchSys(), updateOldTime, blendFrames, GetBlendCullThresh());

    acs->BeginCommands();
    AnimTree::Animation *anim = GetCurrAnim();
    if (anim == NULL)
        anim = &mBindPoseNode;
    anim->Eval(evalParams, true);
    acs->SetMatrixByIdViaCallback(reinterpret_cast<const void *>(id), Sk8::LivingWorld::eSetMatrixCallbackID_InverseBindPose);
    acs->PoseWithMatMult();
    acs->ExtractMatrixViaCallback(reinterpret_cast<void *>(id), Sk8::LivingWorld::eExtraxtMatrixCallbackID_PoseBuffer);
    acs->EndCommands();
}

/**
  \brief Evaluates the current animation on the full skeleton: head tracking SQTs added to it, then the pose times
         the inverse bind pose, extracted to the pose buffer.
  \param pbd               The playback data (command system, fetch system).
  \param id                The callback user data.
  \param updateOldTime     Whether the clips update their previous time.
  \param blendFrames       Which fetches blend.
  \param uniformScaleSize  Unused.
*/
// 0x82B23FF0
void cPedestrianAnim::EvalCurrAnimFullSkelRegular(const PlaybackData *pbd, unsigned int id, bool updateOldTime, AnimCmdSys::ACSFetchMode blendFrames, float uniformScaleSize)
{
    AnimCmdSys::AnimCommandSystem *acs = pbd->GetAnimCommandSystem();
    const AnimTree::tAnimationEvalParams evalParams(acs, pbd->GetFetchSys(), updateOldTime, blendFrames, GetBlendCullThresh());

    acs->BeginCommands();
    acs->SetSQTViaCallback(reinterpret_cast<const void *>(id), Sk8::LivingWorld::eSetSQTCallbackID_HeadTracking);
    AnimTree::Animation *anim = GetCurrAnim();
    if (anim == NULL)
        anim = &mBindPoseNode;
    anim->Eval(evalParams, true);
    acs->AddSQT(true);
    acs->SetMatrixByIdViaCallback(reinterpret_cast<const void *>(id), Sk8::LivingWorld::eSetMatrixCallbackID_InverseBindPose);
    acs->PoseWithMatMult();
    acs->ExtractMatrixViaCallback(reinterpret_cast<void *>(id), Sk8::LivingWorld::eExtraxtMatrixCallbackID_PoseBuffer);
    acs->EndCommands();
}

/**
  \brief Evaluates the current animation of a marquee pedestrian on the full skeleton: as the regular evaluation,
         plus a uniform scale and the local pose extracted before the matrices.
  \param pbd               The playback data (command system, fetch system).
  \param id                The callback user data.
  \param updateOldTime     Whether the clips update their previous time.
  \param blendFrames       Which fetches blend.
  \param uniformScaleSize  The uniform scale (trajectory included).
*/
// 0x82B3D9F8
void cPedestrianAnim::EvalCurrAnimFullSkelMarquee(const PlaybackData *pbd, unsigned int id, bool updateOldTime, AnimCmdSys::ACSFetchMode blendFrames, float uniformScaleSize)
{
#line 203
    PROFILE_FUNCTION();
    AnimCmdSys::AnimCommandSystem *acs = pbd->GetAnimCommandSystem();
    const AnimTree::tAnimationEvalParams evalParams(acs, pbd->GetFetchSys(), updateOldTime, blendFrames, GetBlendCullThresh());

    acs->BeginCommands();
    acs->SetSQTViaCallback(reinterpret_cast<const void *>(id), Sk8::LivingWorld::eSetSQTCallbackID_HeadTracking);
    AnimTree::Animation *anim = GetCurrAnim();
    if (anim == NULL)
        anim = &mBindPoseNode;
    anim->Eval(evalParams, true);
    acs->AddSQT(true);
    acs->UniformScale(uniformScaleSize, true, 0);
    acs->ExtractSQTViaCallback(reinterpret_cast<void *>(id), Sk8::LivingWorld::eExtraxtSQTCallbackID_LocalPose);
    acs->SetMatrixByIdViaCallback(reinterpret_cast<const void *>(id), Sk8::LivingWorld::eSetMatrixCallbackID_InverseBindPose);
    acs->PoseWithMatMult();
    acs->ExtractMatrixViaCallback(reinterpret_cast<void *>(id), Sk8::LivingWorld::eExtraxtMatrixCallbackID_PoseBuffer);
    acs->EndCommands();
}

/**
  \brief Clears the blend pose buffer and evaluates the blend pose into it again.
*/
// 0x82B2B610
void cPedestrianAnim::RegenerateBlendPoseBuffer()
{
    AnimTree::BlendPoseBuffer &buffer = GetBlendPoseBuffer();
    buffer.Init();
    EvalBlendPose(buffer);
}

/**
  \brief Draws the current animation tree as 3D text at a position.
  \param pos  Where the first line goes.
*/
// 0x82B357E0
void cPedestrianAnim::DebugDump(const rw::math::vpu::Vector3 &pos)
{
    Sk8::LivingWorld::cLivingWorldDebugOverlayRender overlayDumper(
        SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get());
    Sk8::LivingWorld::cLivingWorldAnimDebugDumper dumper(pos, overlayDumper);
    dumper.DrawText(0, "Anim Tree:");
    AnimTree::Animation *anim = GetCurrAnim();
    if (anim == NULL)
        anim = &mBindPoseNode;
    anim->DebugDump(1, dumper);
}

} // namespace Anim
