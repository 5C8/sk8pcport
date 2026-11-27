// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SkaterAnim: the skater's animation (board pose nodes, stance, pro skater style, hands and face
/// pose trees, physics and debug output) and the skater animation debug variables.

#include "skateranim.h"

#include "skaterdebugdumper.h"
#include "presentation/livingworld/livingworldpresentationtypes.h"
#include "animcmd/animcommandsystem.h"
#include "anim/animtree/addsqt.h"
#include "anim/animtree/clip.h"
#include "anim/animtree/mirror.h"
#include "anim/animtree/pose.h"
#include "be/be.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "EASTL/string.h"
#include "physics/physdata.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/content/skaterattributenames.h"
#include "util/synclog.h"

namespace Sk8 {
namespace Skater {

namespace {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/// The blend tree summary's averages restart after this many frames.
enum
{
    kMaxAvgSummaryCount = 1800
};

} // namespace

namespace AnimProSkater {

/// Pro skater animation sets (nine pros), then the loose, aggressive and default styles.
enum eAnimProSkater
{
    eAnimProSkater_MarkGonzales = 0,
    eAnimProSkater_DannyWay = 1,
    eAnimProSkater_MikeCarroll = 2,
    eAnimProSkater_PJLadd = 3,
    eAnimProSkater_JasonDill = 4,
    eAnimProSkater_JerryHsu = 5,
    eAnimProSkater_ChrisHaslam = 6,
    eAnimProSkater_AliBoulala = 7,
    eAnimProSkater_RobDyrdek = 8,
    eAnimProSkater_Loose = 9,
    eAnimProSkater_Aggressive = 10,
    eAnimProSkater_Default = 11,
};

/// The pro skater styles, in the order of the kSelectedProSkater choices.
static const Util::FastString<30> kAnimProSkaterName[12] =
{
    "MarkGonzales",
    "DannyWay",
    "MikeCarroll",
    "PJLadd",
    "JasonDill",
    "JerryHsu",
    "ChrisHaslam",
    "AliBoulala",
    "RobDyrdek",
    "Loose",
    "Aggressive",
    "Default"
};

static cVarEnumRef kSelectedProSkater("Animation_Skater", "kSelectedProSkater", "Select A Pro Skater", 11, "MarkGonzales,DannyWay,MikeCarroll,PJLadd,JasonDill,JerryHsu,ChrisHaslam,AliBoulala,RobDyrdek,Loose,Aggressive,Default,", NULL);

static cVarCallbackRef __SetProSkater("Animation_Skater", "SetProSkater", "Select A Pro Skater Commit", SetProSkater, NULL);

/**
  \brief Debug variable callback: gives the local skater the pro skater style selected in
         kSelectedProSkater.
*/
// 0x8284BE68
void SetProSkater(void *formal)
{
    ISkaterAnim *skaterAnim;
    const_cast<Actor *>(TheSimulation::Get().GetSkaterManager().GetLocal())->QueryInterface(&skaterAnim);
    if (skaterAnim != NULL)
        skaterAnim->SetProSkater(kAnimProSkaterName[kSelectedProSkater]);
}

} // namespace AnimProSkater

static cVarEnumRef kGestureSet("Animation_Skater", "kGestureSet", "Select Gesture Set Choose", 0, "ROCK, COOL, PUNK", NULL);
static cVarCallbackRef __SetGestureSet("Animation_Skater", "SetGestureSet", "Select Gesture Set Commit", SetGestureSet, NULL);

/**
  \brief Debug variable callback: gives the local skater the gesture set selected in kGestureSet.
*/
// 0x8284BF80
void SetGestureSet(void *formal)
{
    ISkaterAnim *skaterAnim;
    const_cast<Actor *>(TheSimulation::Get().GetSkaterManager().GetLocal())->QueryInterface(&skaterAnim);
    if (skaterAnim != NULL)
        skaterAnim->SetGestureSet((eGestureSet)(int)kGestureSet);
}

static cVarBoolRef kUseProperPhysBoardBackwards("Animation_Skater", "kUseProperPhysBoardBackwards", "Use Correct Phys Board Backwards", true, NULL);

/**
  \brief Creates the animation of a skater entity: the hands and face pose tree, a goofy natural
         stance, the "Default" pro skater style; local skaters of offline games without ghosts
         use the low blend cull threshold.
  \param owner  The skater entity.
  \param life   Whether the allocations are transient or permanent.
*/
// 0x82868DE8
SkaterAnim::SkaterAnim(Sk8::Entity *owner, Anim::eAnimLifeTime life)
: Anim::ChannelAnimatable(owner, life),
  ISkaterAnim(owner),
  mHandsFaceTree(5000, 40, kMemCategory_Anim, GetXCoreMemFlags(), "BlendPoseTree"),
  mBoardBackwards(NULL),
  mBoardBackwardsIk(NULL),
  mPlayerIndex(owner->GetPlayerID()),
  mIsAnimBoardBackwards(false),
  mIsMirrored(false),
  mIsRidingFakie(false),
  mIsWeightOnNose(false),
  mUseLowBlendCullThresh(false),
  mOpacityMainCameraOnly(false),
  mNaturalStance(GOOFY),
  mRelativeStance(NATURAL),
  mSpawnInRelativeStance(NATURAL),
  mOpacity(1.0f),
  mGestureSet(ROCK),
  mProSkater("Default"),
  mAvgSummaryCount(0)
{
    BE::GameBackEnd *gameBackEnd = static_cast<BE::GameBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_GAME));
    mUseLowBlendCullThresh = owner->IsLocalPlayer() && !gameBackEnd->GetGameInfo().isNetworkGame && !gameBackEnd->GetGhostSystemEnabled();
}

/**
  \brief Frees the hands and face pose tree and pose buffers.
*/
// 0x82869B08
SkaterAnim::~SkaterAnim()
{
}

/**
  \brief Sets up the left hand pose: its local pose buffer and its "Poses" clip.
  \param pbd  The left hand's playback data.
*/
// 0x8286C6B0
void SkaterAnim::InitLeftHand(Anim::PlaybackData *pbd)
{
    mLeftHandLocalPoseBuffer.Init(pbd->GetSkeleton(), GetXCoreMemFlags());
    mLeftHandPoseClip = static_cast<Anim::AnimTree::Clip *>(pbd->GetAnimTree(mHandsFaceTree, "Poses", NULL));
}

/**
  \brief Sets up the right hand pose: its local pose buffer and its "Poses" clip.
  \param pbd  The right hand's playback data.
*/
// 0x8286D0E0
void SkaterAnim::InitRightHand(Anim::PlaybackData *pbd)
{
    mRightHandLocalPoseBuffer.Init(pbd->GetSkeleton(), GetXCoreMemFlags());
    mRightHandPoseClip = static_cast<Anim::AnimTree::Clip *>(pbd->GetAnimTree(mHandsFaceTree, "Poses", NULL));
}

/**
  \brief Sets up the face pose: its local pose buffer and its "Poses" clip.
  \param pbd  The face's playback data.
*/
// 0x8286DB10
void SkaterAnim::InitFace(Anim::PlaybackData *pbd)
{
    mFaceLocalPoseBuffer.Init(pbd->GetSkeleton(), GetXCoreMemFlags());
    mFacePoseClip = static_cast<Anim::AnimTree::Clip *>(pbd->GetAnimTree(mHandsFaceTree, "Poses", NULL));
}

/**
  \brief Binds the skater to his playback data: the T-pose as bind pose, the backwards board
         poses, the tree stores and channels; then applies the CAC settings and the natural
         stance.
  \param playbackData  The skater's playback data.
*/
// 0x8286E540
void SkaterAnim::Init(const Anim::PlaybackData *playbackData)
{
#line 154
    XCORE_ASSERT(playbackData);
    const Anim::DataHeaderSt *bindPose = playbackData->GetPose("rig_Tpose");
    mBoardBackwards = playbackData->GetPose("board_backwards");
    mBoardBackwardsIk = playbackData->GetPose("board_backwards_ik");
    Anim::Animatable::Init(playbackData, bindPose, 6144, 4, 3);
    InitChannelAnimatable(1024, 6);
    SetCACSettings();
    ResetToRelativeStance(NATURAL);
}

/**
  \brief Returns to the natural stance, forward and not mirrored, and resets the channels.
*/
// 0x8286FDA0
void SkaterAnim::ResetSkaterAnim()
{
    mRelativeStance = NATURAL;
    mIsAnimBoardBackwards = false;
    mIsMirrored = false;
    mIsRidingFakie = false;
    mIsWeightOnNose = false;
    Anim::ChannelAnimatable::ResetChannelAnimatable();
}

static cVarFloatRef kSkaterLowBlendCullThresh("Animation_BlendCullThresh", "kSkaterLowBlendCullThresh", "Skater Low BlendCullThresh", 0.01f, 0.0, 0.5, NULL);
static cVarFloatRef kSkaterHighBlendCullThresh("Animation_BlendCullThresh", "kSkaterHighBlendCullThresh", "Skater High BlendCullThresh", 0.1f, 0.0, 0.5, NULL);

/**
  \brief The blend weight below which blend inputs are culled (lower for local offline skaters).
*/
// 0x82846738
float SkaterAnim::GetBlendCullThresh() const
{
    if (mUseLowBlendCullThresh)
        return kSkaterLowBlendCullThresh;
    return kSkaterHighBlendCullThresh;
}

/**
  \brief Builds an animation tree and puts it onto the skater's bind pose (AddBindPose).
  \param tree      The tree to take the nodes from.
  \param animName  The animation (tree) name.
  \return          The tree, or NULL when the animation does not exist.
*/
// 0x828718A0
Anim::AnimTree::Animation *SkaterAnim::GetAnimTree(PoolStack<Anim::AnimTree::Animation> *tree, const Util::FastString<36> &animName)
{
    return AddBindPose(tree, Anim::Animatable::GetAnimTree(tree, animName));
}

/**
  \brief Adds an animation onto the bind pose, then when the board animates backwards the
         backwards board poses onto that, and mirrors the result for a mirrored stance.
  \param tree  The tree to take the nodes from.
  \param anim  The animation, or NULL.
  \return      The resulting node, or NULL when anim is NULL.
*/
// 0x8284C078
Anim::AnimTree::Animation *SkaterAnim::AddBindPose(PoolStack<Anim::AnimTree::Animation> *tree, Anim::AnimTree::Animation *anim)
{
    Anim::AnimTree::Animation *result = anim;
    if (anim != NULL)
    {
        // The animation onto the bind pose (as Animatable::AddBindPose).
        Anim::AnimTree::Pose *bindPose = tree->Push<Anim::AnimTree::Pose>();
        bindPose->Init(mBindPose);
        Anim::AnimTree::AddSQT *bindAdd = tree->Push<Anim::AnimTree::AddSQT>();
        bindAdd->Init(anim, bindPose, Anim::AnimTree::AddSQT::OperandA);
        result = bindAdd;

        if (mIsAnimBoardBackwards)
        {
            Anim::AnimTree::Pose *boardPose = tree->Push<Anim::AnimTree::Pose>();
            boardPose->Init(mBoardBackwards);
            Anim::AnimTree::AddSQT *boardAdd = tree->Push<Anim::AnimTree::AddSQT>();
            boardAdd->Init(boardPose, result, Anim::AnimTree::AddSQT::OperandB);
            Anim::AnimTree::Pose *ikPose = tree->Push<Anim::AnimTree::Pose>();
            ikPose->Init(mBoardBackwardsIk);
            Anim::AnimTree::AddSQT *ikAdd = tree->Push<Anim::AnimTree::AddSQT>();
            ikAdd->Init(boardAdd, ikPose, Anim::AnimTree::AddSQT::OperandA);
            result = ikAdd;
        }

        if (mIsMirrored)
        {
            Anim::AnimTree::Mirror *mirror = tree->Push<Anim::AnimTree::Mirror>();
            mirror->Init(result, GetHierarchy(), AnimCmdSys::UseTrajectoryWithoutAdjtoChildren);
            result = mirror;
        }
    }
    return result;
}

/**
  \brief Copies the poses into the physics input, with the board and stance flags.
  \param data       The physics input.
  \param timeDelta  The frame time.
*/
// 0x82846780
void SkaterAnim::GetPhysUpdateData(Sk8::Physics::AnimOutPhysIn &data, const float timeDelta)
{
    Anim::Animatable::GetPhysUpdateData(data, timeDelta);
    data.mBoardIsFlipped = mIsAnimBoardBackwards != mIsMirrored;
    data.mIsRidingSwitch = GetIsSwitch();
    data.mIsRidingFakie = GetIsRidingFakie();
    // The weight is forward on the nose, or on the tail when riding fakie.
    data.mIsWeightForwards = GetIsRidingFakie() ? !GetIsWeightOnNose() : GetIsWeightOnNose();
    data.mIsRegularStance = mNaturalStance == REGULAR;
}

// 0x8283E9B0
const Util::FastString<30> &SkaterAnim::GetSelectedProSkater() const
{
    return mProSkater;
}

/**
  \brief Applies the player's create-a-character settings: stance, gesture set, and the pro
         skater style (a pro's own, or the CAC style; a normal style keeps the current one).
*/
// 0x8285A9C8
void SkaterAnim::SetCACSettings()
{
    BE::PlayersBackEnd *playersBackEnd = static_cast<BE::PlayersBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_PLAYERS));
    mNaturalStance = playersBackEnd->IsPlayerStanceRegular(mPlayerIndex) ? REGULAR : GOOFY;

    switch (playersBackEnd->GetPlayerCharacter(mPlayerIndex))
    {
        case Schema::eMarqueeRecipe_None:
            switch (playersBackEnd->GetPlayerGestures(mPlayerIndex))
            {
                case BE::eCACCharacterGestures_Rock:
                    mGestureSet = ROCK;
                    break;
                case BE::eCACCharacterGestures_Punk:
                    mGestureSet = PUNK;
                    break;
                case BE::eCACCharacterGestures_Cool:
                    mGestureSet = COOL;
                    break;
                default:
#line 280
                    XCORE_ASSERT_MSG(false, "Unknown Player Gesture Set!\n");
                    break;
            }

            switch (playersBackEnd->GetPlayerStyle(mPlayerIndex))
            {
                case BE::eCACCharacterStyle_Normal:
                    break;
                case BE::eCACCharacterStyle_Loose:
                    SetProSkater("Loose");
                    break;
                case BE::eCACCharacterStyle_Aggressive:
                    SetProSkater("Aggressive");
                    break;
                default:
#line 296
                    XCORE_ASSERT_MSG(false, "Unknown Player Style!\n");
                    break;
            }
            break;

        case Schema::eMarqueeRecipe_mark_gonzales:
            SetProSkater("MarkGonzales");
            break;
        case Schema::eMarqueeRecipe_danny_way:
            SetProSkater("DannyWay");
            break;
        case Schema::eMarqueeRecipe_mike_carroll:
            SetProSkater("MikeCarroll");
            break;
        case Schema::eMarqueeRecipe_pj_ladd:
            SetProSkater("PJLadd");
            break;
        case Schema::eMarqueeRecipe_jason_dill:
            SetProSkater("JasonDill");
            break;
        case Schema::eMarqueeRecipe_jerry_hsu:
            SetProSkater("JerryHsu");
            break;
        case Schema::eMarqueeRecipe_rob_dyrdek:
            SetProSkater("RobDyrdek");
            break;
        default:
            break;
    }
}

/**
  \brief Draws the skeleton of the current world pose (bones and axes).
  \param deck  Not used.
*/
// 0x8284C210
void SkaterAnim::DrawDebugSkeleton(const rw::math::vpu::Matrix44Affine &deck)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    const Anim::HierarchyData *hierarchy = GetHierarchy();
    for (int bone = 0; bone < hierarchy->mNbBones; ++bone)
    {
        const int parent = hierarchy->mParents[bone];
        const rw::math::vpu::Matrix44Affine *pose = mPoseBuffer.GetBuffer();
        const rw::math::vpu::Matrix44Affine &boneMatrix = pose[bone];
        if (parent != -1)
            overlay.DrawLine3D(boneMatrix.WAxis(), pose[parent].WAxis(), 1, xcore::tRGBA(0.7f, 1.0f, 0.7f, 1.0f), 1);
        overlay.DrawAxes(boneMatrix, 0.05f, 1);
    }
#line 355
    XCORE_PRINT("Anim", "\nboard is flipped = %d", mIsAnimBoardBackwards);
}

/**
  \brief Toggles the backwards board, mirroring and switch stance when the current animation has
         the corresponding attribute.
*/
// 0x828520F8
void SkaterAnim::ToggleSkaterStates()
{
    Anim::AnimTree::Attribute attribute;
    if (GetTreeAttr(animboardbackwardName, attribute))
        mIsAnimBoardBackwards = !mIsAnimBoardBackwards;
    if (GetTreeAttr(mirroredName, attribute))
        mIsMirrored = !mIsMirrored;
    if (GetTreeAttr(switchName, attribute))
        mRelativeStance = (mRelativeStance == NATURAL) ? SWITCH : NATURAL;
}

static cVarBoolRef kDisplayBlendTreeSummary("Animation_Skater_BlendTree", "kDisplayBlendTreeSummary", "Display Summary", false, NULL);
static cVarBoolRef kDisplayBlendTree("Animation_Skater_BlendTree", "kDisplayBlendTree", "Display Tree", false, NULL);
static cVarBoolRef kDisplayBlendTreeCompact("Animation_Skater_BlendTree", "kDisplayBlendTreeCompact", "Use Compact Display", false, NULL);

/**
  \brief Draws the stance flags, the channels, and (with the kDisplayBlendTree variables) the
         blend tree and its node counts: current, average and maximum.
  \param x  Screen x of the channel text.
  \param y  Screen y of the channel text.
*/
// 0x82865290
void SkaterAnim::DebugDraw(int x, int y) const
{
    eastl::string flags;
    if (mRelativeStance == SWITCH)
        flags.append("Switch ");
    if (mIsMirrored)
        flags.append("Mirrored ");
    if (mIsAnimBoardBackwards)
        flags.append("AnimBoardBackwards ");
    if (mIsMirrored != mIsAnimBoardBackwards)
        flags.append("BoardIsFlipped ");
    if (GetIsRidingFakie())
        flags.append("Fakie ");
    if (GetIsRidingFakie() ? !GetIsWeightOnNose() : GetIsWeightOnNose())
        flags.append("Weight Forward ");
    TheDebugOverlay::Get().DrawText2D(200, 200, xcore::tRGBA::kYellow, false, "%s", flags.c_str());

    Anim::ChannelAnimatable::DebugDraw(x, y);

    // The summary is kept in mutable debug state of the const animation.
    SkaterAnim *self = const_cast<SkaterAnim *>(this);
    if (!kDisplayBlendTreeSummary)
    {
        self->mMaxSummary = Anim::cAnimDebugDumper::TreeSummary();
        self->mAvgSummary = Anim::cAnimDebugDumper::TreeSummary();
        self->mAvgSummaryCount = 0;
    }

    if (kDisplayBlendTree || kDisplayBlendTreeSummary)
    {
        SkaterDebugDumper dumper(42, 15, kDisplayBlendTree);
        dumper.PushDumpLevel(kDisplayBlendTreeCompact ? Anim::cAnimDebugDumper::eAnimDebugDumpLevel_Full_Compact : Anim::cAnimDebugDumper::eAnimDebugDumpLevel_Full);
        GetCurrAnim()->DebugDump(0, dumper);

        if (kDisplayBlendTreeSummary)
        {
            const Anim::cAnimDebugDumper::TreeSummary &summary = dumper.GetSummary();
            Anim::cAnimDebugDumper::TreeSummary &maxSummary = self->mMaxSummary;
            Anim::cAnimDebugDumper::TreeSummary &avgSummary = self->mAvgSummary;

            maxSummary.adds = (maxSummary.adds <= summary.adds) ? summary.adds : maxSummary.adds;
            maxSummary.blendSpaces = (maxSummary.blendSpaces <= summary.blendSpaces) ? summary.blendSpaces : maxSummary.blendSpaces;
            maxSummary.channels = (maxSummary.channels <= summary.channels) ? summary.channels : maxSummary.channels;
            maxSummary.clips = (maxSummary.clips <= summary.clips) ? summary.clips : maxSummary.clips;
            maxSummary.mirrors = (maxSummary.mirrors <= summary.mirrors) ? summary.mirrors : maxSummary.mirrors;
            maxSummary.phaseBlends = (maxSummary.phaseBlends <= summary.phaseBlends) ? summary.phaseBlends : maxSummary.phaseBlends;
            maxSummary.poses = (maxSummary.poses <= summary.poses) ? summary.poses : maxSummary.poses;
            maxSummary.transitionBlends = (maxSummary.transitionBlends <= summary.transitionBlends) ? summary.transitionBlends : maxSummary.transitionBlends;
            maxSummary.total = (maxSummary.total <= summary.total) ? summary.total : maxSummary.total;

            ++self->mAvgSummaryCount;
            avgSummary.adds += summary.adds;
            avgSummary.blendSpaces += summary.blendSpaces;
            avgSummary.channels += summary.channels;
            avgSummary.clips += summary.clips;
            avgSummary.mirrors += summary.mirrors;
            avgSummary.phaseBlends += summary.phaseBlends;
            avgSummary.poses += summary.poses;
            avgSummary.transitionBlends += summary.transitionBlends;
            avgSummary.total += summary.total;

            // Three columns: this frame (black), the average (green), the maximum (red).
            TheDebugOverlay::Get().DrawText2DOutlined(980, 480, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "Current Frame");
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 480, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "Avg");
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 480, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "Max");
            TheDebugOverlay::Get().DrawText2DOutlined(980, 500, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "Adds: %d", summary.adds);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 500, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.adds / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 500, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.adds);
            TheDebugOverlay::Get().DrawText2DOutlined(980, 520, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "BlendSpaces: %d", summary.blendSpaces);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 520, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.blendSpaces / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 520, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.blendSpaces);
            TheDebugOverlay::Get().DrawText2DOutlined(980, 540, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "Channels: %d", summary.channels);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 540, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.channels / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 540, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.channels);
            TheDebugOverlay::Get().DrawText2DOutlined(980, 560, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "Clips: %d", summary.clips);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 560, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.clips / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 560, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.clips);
            TheDebugOverlay::Get().DrawText2DOutlined(980, 580, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "Mirrors: %d", summary.mirrors);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 580, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.mirrors / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 580, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.mirrors);
            TheDebugOverlay::Get().DrawText2DOutlined(980, 600, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "PhaseBlends: %d", summary.phaseBlends);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 600, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.phaseBlends / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 600, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.phaseBlends);
            TheDebugOverlay::Get().DrawText2DOutlined(980, 620, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "Poses: %d", summary.poses);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 620, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.poses / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 620, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.poses);
            TheDebugOverlay::Get().DrawText2DOutlined(980, 640, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "TransitionBlends: %d", summary.transitionBlends);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 640, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.transitionBlends / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 640, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.transitionBlends);
            TheDebugOverlay::Get().DrawText2DOutlined(980, 660, xcore::tRGBA::kBlack, xcore::tRGBA::kWhite, "Total: %d", summary.total);
            TheDebugOverlay::Get().DrawText2DOutlined(1120, 660, xcore::tRGBA::kGreen, xcore::tRGBA::kWhite, "(%d)", avgSummary.total / mAvgSummaryCount);
            TheDebugOverlay::Get().DrawText2DOutlined(1170, 660, xcore::tRGBA::kRed, xcore::tRGBA::kWhite, "(%d)", maxSummary.total);

            if (mAvgSummaryCount > kMaxAvgSummaryCount)
            {
                self->mAvgSummaryCount = 0;
                avgSummary = Anim::cAnimDebugDumper::TreeSummary();
            }
        }
    }
}

/**
  \brief Logs the stance, gesture and pro skater state for network synchronization checks.
  \param log  The sync log (the values are logged at the medium and high levels).
*/
// 0x8285E880
void SkaterAnim::GetSyncLog(Sk8::SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "SkaterAnim", TableSyncToken::PUSH));
    if (log.GetSyncLevel() == SyncLog::SL_Med || log.GetSyncLevel() == SyncLog::SL_High)
    {
        DoCRC(log, mIsRidingFakie != 0);
        log.AddToken(MakeValueToken(log, "mIsRidingFakie", mIsRidingFakie != 0));
        DoCRC(log, (int)mGestureSet);
        log.AddToken(MakeValueToken(log, "mGestureSet", (int)mGestureSet));
        DoCRC(log, (int)mNaturalStance);
        log.AddToken(MakeValueToken(log, "mNaturalStance", (int)mNaturalStance));
        DoCRC(log, (int)mRelativeStance);
        log.AddToken(MakeValueToken(log, "mRelativeStance", (int)mRelativeStance));
        DoCRC(log, (int)mSpawnInRelativeStance);
        log.AddToken(MakeValueToken(log, "mSpawnInRelativeStance", (int)mSpawnInRelativeStance));
        DoCRC(log, mProSkater);
        log.AddToken(MakeValueToken(log, "mProSkater", mProSkater));
    }
    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

} // namespace Skater
} // namespace Sk8
