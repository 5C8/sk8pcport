// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Anim::cCACAnim: the animation of a create-a-character skater model, posed on top of its bind pose.

#include "cacanim.h"

#include "anim/animdebugdumper.h"
#include "anim/animtree/addsqt.h"
#include "anim/animtree/animationevalparams.h"
#include "anim/animtree/pose.h"
#include "anim/animtree/setsqt.h"
#include "anim/playbackdata.h"
#include "debug/debugoverlay.h"
#include "livingworld/livingworldanimdebugdumper.h"
#include "presentation/presentation.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "sim/sim.h"
#include "xcore/impl/assert.h"

namespace Anim {

/**
  \brief Finds the playback data (the presentation's or the simulation's) and the rig's pose and
         sets the animatable up with them.
*/
// 0x82A52B60
cCACAnim::cCACAnim(Sk8::Entity *owner, AnimCmdSys::SQTExt *bindpose, bool presentationSide, const char *rigName, const char *playbackDataName)
#line 27
    : Animatable(owner, TRANSIENT), BindPoseSQTs(bindpose), BindPoseHdr(NULL)
{
    // Animation trees of up to 1024 bytes, two trees, one transition blend.
    enum
    {
        kMaxTreeSize = 1024,
        kMaxNumTrees = 2,
        kMaxNumTransitionBlends = 1,
    };

    const PlaybackData *playbackData;
#line 29
    if (presentationSide)
        playbackData = Sk8::Presentation::Get()->GetPlaybackDataManager().GetPlaybackData(playbackDataName, 0);
    else
        playbackData = Sk8::TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(playbackDataName, 0);


    const DataHeaderSt *pose = playbackData->GetPose(rigName);


    Init(playbackData, pose, kMaxTreeSize, kMaxNumTrees, kMaxNumTransitionBlends);

    mUseBindPoseOnly = false;
}

// 0x82A3C9A8
cCACAnim::~cCACAnim()
#line 43
{
}

/**
  \brief Not supported: asserts.
*/
// 0x82A3C9C0
void cCACAnim::Reload()
#line 47
{
    XCORE_ASSERT(0);

}

/**
  \brief Builds an animation's tree and adds it to the bind pose (the pose header when one is set,
         else the bind pose SQTs).
  \param tree      The pool the tree is built in.
  \param animName  The animation.
  \return          The AddSQT node on top, or NULL when the animation has no tree.
*/
// 0x82A44928
AnimTree::Animation *cCACAnim::GetAnimTree(PoolStack<AnimTree::Animation> *tree, const Util::FastString<36> &animName)
#line 53
{
    AnimTree::Animation *anim = Animatable::GetAnimTree(tree, animName);

    if (anim != NULL)
    {
        if (BindPoseHdr == NULL)
        {
            AnimTree::SetSQT *setsqt = tree->Push<AnimTree::SetSQT>();
            setsqt->Init(BindPoseSQTs);
            AnimTree::AddSQT *addsqt = tree->Push<AnimTree::AddSQT>();
            addsqt->Init(anim, setsqt, AnimTree::AddSQT::OperandA);
            anim = addsqt;
        }
        else
        {
            AnimTree::Pose *pose = tree->Push<AnimTree::Pose>();
            pose->Init(BindPoseHdr);
            AnimTree::AddSQT *addsqt = tree->Push<AnimTree::AddSQT>();
            addsqt->Init(anim, pose, AnimTree::AddSQT::OperandA);
            anim = addsqt;
        }
    }

    return anim;
}

/**
  \brief Evaluates the current animation (the bind pose alone when there is none or mUseBindPoseOnly
         is set) into a pose buffer.
  \param pbd            The playback data whose command system and fetch system evaluate it.
  \param poseBuffer     Receives one matrix per bone.
  \param updateOldTime  Passed on in the evaluation parameters.
*/
// 0x82A4ACD8
void cCACAnim::EvalCurrAnimWithPoseBuffer(const PlaybackData *pbd, rw::math::vpu::Matrix44Affine *poseBuffer, bool updateOldTime)
#line 80
{

    PROFILE_FUNCTION();




    AnimCmdSys::AnimCommandSystem *acs = pbd->GetAnimCommandSystem();
    AnimTree::tAnimationEvalParams evalParams(acs, pbd->GetFetchSys(), updateOldTime, 0.0f);

#line 89
    acs->BeginCommands();

    AnimTree::Animation *currAnim = GetCurrAnim();
    if (currAnim != NULL && !mUseBindPoseOnly)
    {
        currAnim->Eval(evalParams, true);
    }
    else
    {
        mBindPoseNode.Eval(evalParams, true);
    }




    acs->Pose();
    acs->ExtractMatrix(poseBuffer);

    acs->EndCommands();
}

/**
  \brief Draws the current animation tree (or the bind pose) as debug text at a position.
  \param pos  Where the text starts.
*/
// 0x82A44A50
void cCACAnim::DebugDump(const rw::math::vpu::Vector3 &pos)
#line 114
{
    Sk8::LivingWorld::cLivingWorldDebugOverlayRender overlayDumper(SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get());

    Sk8::LivingWorld::cLivingWorldAnimDebugDumper dumper(pos, overlayDumper);

    dumper.DrawText(0, "Anim Tree:");
    AnimTree::Animation *currAnim = GetCurrAnim();
    if (currAnim != NULL)
    {
        currAnim->DebugDump(1, dumper);
    }
    else
    {
        mBindPoseNode.DebugDump(1, dumper);
    }
}

} // namespace Anim
