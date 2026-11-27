// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Animatable: plays animation trees built from a PlaybackData (base animation, sequences and blended
/// transitions), collects their attributes and evaluates them into the pose buffers.

#include "Animatable.h"

#include "anim/animcmd/animsys.h"
#include "anim/animtree/addsqt.h"
#include "anim/animtree/animationevalparams.h"
#include "debug/debugoverlay.h"
#include "physics/physdata.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"

static cVarBoolRef cvUseChannelBlendTransition("Animation", "cvUseChannelBlendTransition", "Use Channel Blend Transition", true, NULL);

namespace Anim {

namespace {

enum
{
    /// Attribute flags GetAttributes collects for the tree attributes: all of them.
    kAllAttributeFlags = 15
};

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

} // namespace

/**
  \brief Creates an animatable with no playback data and empty tree stores.
  \param owner  The COM object the interface belongs to.
  \param life   Whether its allocations are transient or permanent.
*/
// 0x82867A30
Animatable::Animatable(UCOM::Object *owner, eAnimLifeTime life)
: IAnimatable(owner),
  mPlaybackData(NULL),
  mBindPose(NULL),
  mNbBones(0),
  mLife(life),
  mBaseAnim(NULL)
{
}

/**
  \brief Releases the trees, the pose buffers and the interface.
*/
// 0x82868938
Animatable::~Animatable()
{
    Clear();
}

/**
  \brief Stops all animation: drops the attributes, resets the trajectory and the animation
         properties, and empties the tree and transition stores and the construction attributes.
*/
// 0x828647A8
void Animatable::Clear()
{
    mSettableAtts.clear();
    mTreeAttrs.clear();
    mTrajectory.mScale = rw::math::vpu::GetVector3_One();
    mTrajectory.mQuat = rw::math::vpu::GetQuaternion_Identity();
    mTrajectory.mTrans = rw::math::vpu::GetVector3_Zero();
    mAnimProp.Reset();
    mTreeStore.Clear();
    mTransitionStore.Clear();
    ClearConstructionAttrs();
}

/**
  \brief Sizes the tree stores and binds the animatable to its playback data and bind pose.
  \param playbackData            The animations, skeleton and command system to play with.
  \param pose                    The bind pose.
  \param maxTreeSize             The node capacity of each tree.
  \param maxNumTrees             How many trees can exist at once (one more than transitions).
  \param maxNumTransitionBlends  How many of the transitions can be blends.
*/
// 0x8286AF28
void Animatable::Init(const PlaybackData *playbackData, const DataHeaderSt *pose, int maxTreeSize, int maxNumTrees, int maxNumTransitionBlends)
{
    mTreeStore.Resize(maxTreeSize, maxNumTrees, GetXCoreMemFlags());
    mTransitionStore.Resize(maxNumTrees, maxNumTransitionBlends);
    Clear();
    SetPlaybackData(playbackData);
    mBindPoseNode.Init(pose);
    mBindPose = pose;
}

/**
  \brief Prints the base animation's name, and whether it is being transitioned to.
  \param x  Screen x of the text.
  \param y  Screen y of the text.
*/
// 0x82859D08
void Animatable::DebugDraw(int x, int y) const
{
    char animName[37];
    mBaseAnimName.ToUpperString(animName);

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    if (Transitioning())
        overlay.DrawText2DOutlined(x, y, xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, "Transitioning To: %s", animName);
    else
        overlay.DrawText2DOutlined(x, y, xcore::tRGBA::kGreen, xcore::tRGBA::kBlack, "Playing: %s", animName);
}

/**
  \brief Uses new playback data: reallocates the world and local pose buffers for its skeleton.
  \param playbackData  The playback data.
*/
// 0x8284B318
void Animatable::SetPlaybackData(const PlaybackData *playbackData)
{
    mPlaybackData = playbackData;
    const HierarchyData *hierarchy = GetHierarchy();
    mNbBones = hierarchy->mNbBones;

    mPoseBuffer.Clear();
    mLocalPoseBuffer.Clear();
    mPoseBuffer.Init(hierarchy, GetXCoreMemFlags());
    mLocalPoseBuffer.Init(hierarchy, GetXCoreMemFlags());
}

/**
  \brief Drops every tree and transition and plays an animation from scratch.
  \param animName       The animation (tree) to play.
  \param playBackSpeed  Its speed.
  \param timeOffset     Where to start it (ignored unless positive).
  \return               Whether the animation was found (otherwise nothing plays).
*/
// 0x82864880 (#line: the assert reports line 111, as in the binary)
bool Animatable::PlayAnim(const Util::FastString<36> &animName, float playBackSpeed, float timeOffset)
{
    mTransitionStore.Clear();
    mTreeStore.Clear();
#line 111
    XCORE_ASSERT(!mTreeStore.Full());
    AnimTree::Animation *anim = GetAnimTree(mTreeStore.NewTree(), animName);

    if (anim != NULL)
    {
        mBaseAnimName = animName;
        anim->SetSpeed(playBackSpeed);
        if (timeOffset > 0.0f)
            anim->SetTime(timeOffset);
        SetBaseAnim(anim);
    }
    else
    {
        mTransitionStore.Clear();
        mTreeStore.Clear();
    }

    return anim != NULL;
}

/**
  \brief Releases a subtree: a transition with both its children (recursively), or a tree.
  \param anim  A transition in use or the root of a tree of the tree store.
*/
// 0x82864A48
void Animatable::ReleaseAllTransitions(AnimTree::Animation *anim)
{
    if (mTransitionStore.IsTransition(anim))
    {
        AnimTree::Transition *transition = static_cast<AnimTree::Transition *>(anim);
        ReleaseAllTransitions(transition->GetFromAnim());
        ReleaseAllTransitions(transition->GetToAnim());
        mTransitionStore.Release(transition);
    }
    else
    {
        mTreeStore.Release(anim);
    }
}

/**
  \brief Ends a transition early: its target takes its place in the parent transition (or as the
         base animation) and everything it transitioned from is released.
  \param trans  A transition in use.
*/
// 0x82864AF8 (#line: the assert reports line 156, as in the binary)
void Animatable::ForceTransitionRelease(AnimTree::Transition *trans)
{
#line 156
    XCORE_ASSERT(mTransitionStore.IsTransition(trans));

    TransitionStore::eTransChild transChild = TransitionStore::FROM_ANIM;
    AnimTree::Transition *parent = mTransitionStore.GetParentTransition(trans, transChild);
    if (parent == NULL)
        SetBaseAnim(trans->GetToAnim());
    else if (transChild == TransitionStore::FROM_ANIM)
        parent->SetFromAnim(trans->GetToAnim());
    else
        parent->SetToAnim(trans->GetToAnim());

    ReleaseAllTransitions(trans->GetFromAnim());
    mTransitionStore.Release(trans);
}

/**
  \brief Starts a transition to a new animation (plays it directly when nothing plays yet). When the
         stores are full the oldest transitions are forced to complete first.
  \param animName               The animation (tree) to transition to.
  \param playBackSpeed          Its speed.
  \param transType              Sequence, blend or channel blend.
  \param transitionLength       The length of a blend.
  \param timeOffset             Where to start the new animation (ignored unless positive).
  \param blendFromCurrentFrame  A blend holds the old animation on its current frame.
  \param place                  OVER transitions from the whole current tree; otherwise the
                                youngest transition's target is replaced, when there is one.
  \param useChannelFromWeights  A channel blend takes its channel weights from the old animation.
  \return                       Whether the animation was found (otherwise all trees are dropped).
*/
// 0x82864C08 (#line: the asserts report lines 184 and 189, as in the binary)
bool Animatable::TransitionAnim(const Util::FastString<36> &animName, float playBackSpeed, Animatable::eTransType transType, float transitionLength, float timeOffset, bool blendFromCurrentFrame, eTransitionPlacement place, bool useChannelFromWeights)
{
    if (GetBaseAnim() == NULL)
        return PlayAnim(animName, playBackSpeed, 0.0f);

    if (transType != SEQUENCE)
    {
        if (mTransitionStore.TransitionBlendsFull())
            ForceTransitionRelease(mTransitionStore.TransitionBlendsOldest());
#line 184
        XCORE_ASSERT(!mTransitionStore.TransitionBlendsFull());
    }

    if (mTransitionStore.TransitionsFull())
        ForceTransitionRelease(mTransitionStore.TransitionsOldest());
#line 189
    XCORE_ASSERT(!mTransitionStore.TransitionsFull());

    AnimTree::Animation *anim = GetAnimTree(mTreeStore.NewTree(), animName);
    if (anim != NULL)
    {
        mBaseAnimName = animName;
        anim->SetSpeed(playBackSpeed);
        if (timeOffset > 0.0f)
            anim->SetTime(timeOffset);

        // Unless placed OVER, a new transition replaces the target of the youngest one.
        if (transType == SEQUENCE)
        {
            if (!mTransitionStore.TransitionsEmpty() && place != OVER)
            {
                AnimTree::Transition *youngest = mTransitionStore.TransitionsYoungest();
                AnimTree::Sequence *sequence = mTransitionStore.NewSequence();
                sequence->Init(anim, youngest->GetToAnim());
                youngest->SetToAnim(sequence);
            }
            else
            {
                AnimTree::Sequence *sequence = mTransitionStore.NewSequence();
                sequence->Init(anim, GetBaseAnim());
                SetBaseAnim(sequence);
            }
        }
        else if (!mTransitionStore.TransitionsEmpty() && place != OVER)
        {
            AnimTree::Transition *youngest = mTransitionStore.TransitionsYoungest();
            AnimTree::TransitionBlend *blend = mTransitionStore.NewTransitionBlend();
            blend->Init(anim, youngest->GetToAnim(), transitionLength, blendFromCurrentFrame);
            blend->SetUseChannelBlend(transType == CHANNELBLEND && cvUseChannelBlendTransition, useChannelFromWeights);
            youngest->SetToAnim(blend);
        }
        else
        {
            AnimTree::TransitionBlend *blend = mTransitionStore.NewTransitionBlend();
            blend->Init(anim, GetBaseAnim(), transitionLength, blendFromCurrentFrame);
            blend->SetUseChannelBlend(transType == CHANNELBLEND && cvUseChannelBlendTransition, useChannelFromWeights);
            SetBaseAnim(blend);
        }
    }
    else
    {
        mTransitionStore.Clear();
        mTreeStore.Clear();
    }

    return anim != NULL;
}

/**
  \brief Plays an animation after the current one (a Sequence transition).
  \return Whether the animation was found.
*/
// 0x82865118
bool Animatable::SequenceAnim(const Util::FastString<36> &animName, float playBackSpeed, float timeOffset, eTransitionPlacement place)
{
    return TransitionAnim(animName, playBackSpeed, SEQUENCE, 0.0f, timeOffset, false, place, false);
}

/**
  \brief Blends from the current animation to a new one over transitionLength.
  \return Whether the animation was found.
*/
// 0x82865168
bool Animatable::TransitionBlendAnim(const Util::FastString<36> &animName, float transitionLength, float playBackSpeed, float timeOffset, bool blendFromCurrentFrame, eTransitionPlacement place)
{
    return TransitionAnim(animName, playBackSpeed, BLEND, transitionLength, timeOffset, blendFromCurrentFrame, place, false);
}

/**
  \brief Blends per channel from the current animation to a new one over transitionLength (a plain
         blend unless cvUseChannelBlendTransition is set).
  \return Whether the animation was found.
*/
// 0x828651B8
bool Animatable::TransitionChannelBlendAnim(const Util::FastString<36> &animName, float transitionLength, float playBackSpeed, float timeOffset, bool blendFromCurrentFrame, eTransitionPlacement place, bool useChannelFromWeights)
{
    return TransitionAnim(animName, playBackSpeed, CHANNELBLEND, transitionLength, timeOffset, blendFromCurrentFrame, place, useChannelFromWeights);
}

/**
  \brief Ends every transition that has completed.
*/
// 0x82865208
void Animatable::UpdateTransitions()
{
    if (!mTransitionStore.TransitionsEmpty())
    {
        for (AnimTree::Transition *expired = mTransitionStore.GetAnExpiredTransition(); expired != NULL; expired = mTransitionStore.GetAnExpiredTransition())
            ForceTransitionRelease(expired);
    }
}

/**
  \brief Whether a transition is in progress (the base animation is then a transition).
*/
// 0x8284B450 (#line: the assert reports line 279, as in the binary)
bool Animatable::Transitioning() const
{
    if (!mTransitionStore.TransitionsEmpty())
    {
#line 279
        XCORE_ASSERT(mTransitionStore.IsTransition(GetBaseAnim()));
        return true;
    }
    return false;
}

/**
  \brief Copies a bone matrix with its three axes scaled to unit length.
  \param daBase    The bone matrix.
  \param normBase  Receives the normalized matrix (same translation).
*/
// 0x82844538
void NormalizeBase(const rw::math::vpu::Matrix44Affine &daBase, rw::math::vpu::Matrix44Affine &normBase)
{
    normBase.XAxis() = rw::math::vpu::Normalize(daBase.XAxis());
    normBase.YAxis() = rw::math::vpu::Normalize(daBase.YAxis());
    normBase.ZAxis() = rw::math::vpu::Normalize(daBase.ZAxis());
    normBase.WAxis() = daBase.WAxis();
}

/**
  \brief Normalizes the axes of every bone matrix of a pose (NormalizeBase).
  \param nbBones   The number of bones.
  \param daPose    The pose.
  \param normPose  Receives the normalized pose.
*/
// 0x82844650
void NormalizePose(int nbBones, rw::math::vpu::Matrix44Affine *daPose, rw::math::vpu::Matrix44Affine *normPose)
{
    for (int bone = 0; bone < nbBones; ++bone)
        NormalizeBase(daPose[bone], normPose[bone]);
}

/**
  \brief Fills the data the physics is set up from: the skeleton, the "phys_Tpose" physics
         parameters and a new pose buffer holding the bind pose.
  \param data  Receives the data (the pose buffer is allocated here).
*/
// 0x82870DC8
void Animatable::GetPhysInitData(Sk8::Physics::Init_AnimPhysicsData &data)
{
    data.hierarchyHandle = GetHierarchy();
    if (mPlaybackData == NULL)
        return;

    data.physicsParamHandle = mPlaybackData->GetPhysicsParam("phys_Tpose");

    AnimCmdSys::AnimCommandSystem *acs = mPlaybackData->GetAnimCommandSystem();
    AnimTree::tAnimationEvalParams evalParams(acs, mPlaybackData->GetFetchSys(), true, 0.0f);
    data.pose.Init(data.hierarchyHandle, GetXCoreMemFlags());

    // Evaluate the bind pose alone into the new buffer, synchronously.
    acs->BeginCommandSet();
    acs->BeginCommands();
    mBindPoseNode.Eval(evalParams, true);
    acs->Pose();
    acs->ExtractMatrix(data.pose.GetBuffer());
    acs->EndCommands();
    acs->EndCommandSet();
    acs->Sync();
}

/**
  \brief Copies the current world and local poses into the physics input.
  \param data       The physics input (its mSize must be the bone count).
  \param timeDelta  The frame time.
*/
// 0x828446B0 (#line: the assert reports line 338, as in the binary)
void Animatable::GetPhysUpdateData(Sk8::Physics::AnimOutPhysIn &data, const float timeDelta)
{
#line 338
    XCORE_ASSERT(data.mSize == mNbBones);
    rw::core::stdc::MemCopy(data.poseBuffer, mPoseBuffer.GetBuffer(), data.mSize * sizeof(rw::math::vpu::Matrix44Affine));
    rw::core::stdc::MemCopy(data.localPoseBuffer, mLocalPoseBuffer.GetBuffer(), data.mSize * sizeof(rw::math::vpu::Matrix44Affine));
    data.mTimeDelta = timeDelta;
}

/**
  \brief The playback data's skeleton.
*/
// 0x8283D638 (#line: the assert reports line 349, as in the binary)
const HierarchyData *Animatable::GetHierarchy() const
{
#line 349
    XCORE_ASSERT(mPlaybackData);
    return mPlaybackData->GetSkeleton();
}

/**
  \brief The number of bones of the playback data's skeleton.
*/
// 0x8283D6A8 (#line: the assert reports line 357, as in the binary)
unsigned int Animatable::GetNbBones() const
{
#line 357
    XCORE_ASSERT(mPlaybackData);
    return mPlaybackData->GetSkeleton()->mNbBones;
}

/**
  \brief Adds an animation onto the bind pose (an AddSQT node whose motion comes from the animation).
  \param tree  The tree to take the nodes from.
  \param anim  The animation, or NULL.
  \return      The AddSQT node, or NULL when anim is NULL.
*/
// 0x8284B528 (#line: the assert reports line 364, as in the binary)
AnimTree::Animation *Animatable::AddBindPose(PoolStack<AnimTree::Animation> *tree, AnimTree::Animation *anim)
{
#line 364
    XCORE_ASSERT(tree != 0);
    if (anim != NULL)
    {
        AnimTree::Pose *bindPose = tree->Push<AnimTree::Pose>();
        bindPose->Init(mBindPose);
        AnimTree::AddSQT *addSQT = tree->Push<AnimTree::AddSQT>();
        addSQT->Init(anim, bindPose, AnimTree::AddSQT::OperandA);
        return addSQT;
    }
    return NULL;
}

/**
  \brief Evaluates the current animation (the bind pose when none plays) into the local and world
         pose buffers.
*/
// 0x82844770
void Animatable::EvalCurrAnim()
{
    AnimCmdSys::AnimCommandSystem *acs = mPlaybackData->GetAnimCommandSystem();
    AnimTree::tAnimationEvalParams evalParams(acs, mPlaybackData->GetFetchSys(), true, GetBlendCullThresh());

    acs->BeginCommands();
    AnimTree::Animation *anim = GetCurrAnim();
    if (anim == NULL)
        anim = &mBindPoseNode;
    anim->Eval(evalParams, true);

    rw::math::vpu::Matrix44Affine *localPose = mLocalPoseBuffer.GetBuffer();
    rw::math::vpu::Matrix44Affine *worldPose = mPoseBuffer.GetBuffer();
    acs->SQTtoLocal();
    acs->ExtractMatrix(localPose);
    acs->LocaltoGlobal();
    acs->ExtractMatrix(worldPose);
    acs->EndCommands();
}

/**
  \brief Evaluates the current animation (the bind pose when none plays) into a blend pose buffer.
*/
// 0x8283D718
void Animatable::EvalBlendPose(AnimTree::BlendPoseBuffer &buffer)
{
    AnimTree::Animation *anim = GetCurrAnim();
    if (anim == NULL)
        anim = &mBindPoseNode;
    anim->EvalBlendPose(buffer);
}

/**
  \brief Collects the current animation's attributes into the tree attributes.
*/
// 0x8284B5F0
void Animatable::ProcessTreeAttrs()
{
    mTreeAttrs.clear();
    AnimTree::Animation *anim = GetCurrAnim();
    if (anim != NULL)
        anim->GetAttributes(mTreeAttrs, kAllAttributeFlags);
}

/**
  \brief Hands the attributes set since the last call to the current animation.
*/
// 0x8284B668
void Animatable::SetAttributes()
{
    if (!mSettableAtts.empty())
    {
        GetCurrAnim()->SetAttributes(mSettableAtts);
        mSettableAtts.clear();
    }
}

/**
  \brief Finds a tree attribute by name.
  \param attName    The attribute name.
  \param attribute  Receives the attribute when it is found.
  \return           Whether it was found.
*/
// 0x8285A1B8
bool Animatable::GetTreeAttr(const Util::FastString<30> &attName, AnimTree::Attribute &attribute) const
{
    for (AnimTree::Attributes::const_iterator it = mTreeAttrs.begin(); it != mTreeAttrs.end(); ++it)
    {
        if (it->GetName() == attName)
        {
            attribute = *it;
            return true;
        }
    }
    return false;
}

/**
  \brief Sets an attribute for the current animation (handed over by SetAttributes); a second value
         for the same name replaces the first.
  \param AttrName   The attribute name.
  \param AttrValue  Its value (not NaN).
  \param isNorm     Whether the value is normalized.
*/
// 0x82878810 (#line: the assert reports line 473, as in the binary)
void Animatable::AddSettableAtt(const Util::FastString<30> &AttrName, float AttrValue, bool isNorm)
{
#line 473
    XCORE_ASSERT(!Math::IsNaN( AttrValue ));

    for (AnimTree::SettableAtts::iterator it = mSettableAtts.begin(); it != mSettableAtts.end(); ++it)
    {
        if (it->mAttr.GetName() == AttrName)
        {
            it->mAttr.AsReal() = AttrValue;
            it->mIsNorm = isNorm;
            return;
        }
    }
    mSettableAtts.push_back(AnimTree::SettableAtt(AttrName, AttrValue, isNorm));
}

/**
  \brief Updates the trajectory node; the base animatable has none.
*/
// 0x8283D798
void Animatable::UpdateTrajectoryNode()
{
}

} // namespace Anim
