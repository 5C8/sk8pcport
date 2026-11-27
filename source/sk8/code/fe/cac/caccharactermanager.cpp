// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::CaCCharacterManager: the Create-a-Character scene (character, skateboard, camera, idle and reaction animations).

#include "caccharactermanager.h"

#include "caccharacter.h"
#include "cacskateboard.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "be/cac/be_cac.h"
#include "debug/debugoverlay.h"
#include "entity/cacanim.h"
#include "rw/core/stdc/string.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "xcore/impl/assert.h"

// The #line directives put each assert on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;

/// Largest number in a CaC character recipe name ("cacplayer_%d"); the count starts again at 1 after it.
#define CAC_MAX_LOADING_ID 99999
/// Bones of the CaC skeleton drawn orange by DebugDrawAnimSkeletons; the bones after them are drawn red.
#define CAC_DEBUG_ORANGE_BONE_COUNT 26

const float CaCCharacterManager::kZoomOffset = 1.0f;
const float CaCCharacterManager::kRotateXAxisOffset = 0.200000003f;
const float CaCCharacterManager::kRotateYAxisOffset = 0.150000006f;
static cVarBoolRef kShowAnimationSkeletonCAC("FE_CAC", "kShowAnimationSkeletonCAC", "Show CAC Animation Skeleton", false, NULL);
static cVarBoolRef kbPlayCalisthenicsAsIdle("FE_CAC", "kbPlayCalisthenicsAsIdle", "Play calisthenics as idle anim", false, NULL);
static cVarBoolRef kbUseCACCharacterAsSkaterAlways("FE_CAC", "kbUseCACCharacterAsSkaterAlways", "Use CAC character as skater even on 'Back'", false, NULL);

/**
  \brief Sets up the scene (nothing loaded yet: see Startup) and names the animation of each eCaCAnimation.
  \param bindposeSQTs  Bind pose of the CaC skater; NULL: no animations.
*/
// 0x8380F928
CaCCharacterManager::CaCCharacterManager(AnimCmdSys::SQTExt *bindposeSQTs)
    : mCurrentState(eCaCState_None),
      mCharacterRot(0.0f),
      mCaCBackend(NULL),
      mCACAnim(NULL),
      mCurrentAnimation(eCaCAnimation_None),
      mIdleAnimation(eCaCAnimation_Idle),
      mCharacter(NULL),
      mStatus(CACCHARACTERMANAGER_NONE),
      mLoadingId(1),
      mActivePlayer(Sk8::BE::PLAYER1),
      mSkateboard(NULL)
{
    mCaCBackend = (Sk8::BE::CACBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_CAC);

    if (bindposeSQTs != NULL)
        mCACAnim = new (kMemCategory_CAC, "CACCharacterManager::cCACAnim", EA::Allocator::MEM_PERM)
            Anim::cCACAnim(this, bindposeSQTs, false, "CACbindpose", "CACSkater");

    mAnimations[eCaCAnimation_None] = Util::FastString<36>("CAC_STAND_NEUTRAL_IDLE");
    if (kbPlayCalisthenicsAsIdle)
        mAnimations[eCaCAnimation_Idle] = Util::FastString<36>("Calastenics_new");
    else
        mAnimations[eCaCAnimation_Idle] = Util::FastString<36>("CAC_STAND_NEUTRAL_IDLE");
    mAnimations[eCaCAnimation_ShoesPositive] = Util::FastString<36>("CAC_SHOES_NEUTRAL_POS");
    mAnimations[eCaCAnimation_ShoesNegative] = Util::FastString<36>("CAC_SHOES_NEUTRAL_NEG");
    mAnimations[eCaCAnimation_ShirtPositive] = Util::FastString<36>("CAC_SHIRT_NEUTRAL_POS");
    mAnimations[eCaCAnimation_ShirtNegative] = Util::FastString<36>("CAC_SHIRT_NEUTRAL_NEG");
    mAnimations[eCaCAnimation_PantsPositive] = Util::FastString<36>("CAC_PANTS_NEUTRAL_POS");
    mAnimations[eCaCAnimation_PantsNegative] = Util::FastString<36>("CAC_PANTS_NEUTRAL_NEG");
    mAnimations[eCaCAnimation_HatGlassesPositive] = Util::FastString<36>("CAC_HAT_GLASSES_NEUTRAL_POS");
    mAnimations[eCaCAnimation_HatGlassesNegative] = Util::FastString<36>("CAC_HAT_GLASSES_NEUTRAL_NEG");
    mAnimations[eCaCAnimation_BoardPositive] = Util::FastString<36>("CAC_BOARD_NEUTRAL_POS");
    mAnimations[eCaCAnimation_BoardNegative] = Util::FastString<36>("CAC_BOARD_NEUTRAL_NEG");
    mAnimations[eCaCAnimation_HeadIdle] = Util::FastString<36>("CAC_HEAD_NEUTRAL_IDLE");
}

// 0x8380FC90
CaCCharacterManager::~CaCCharacterManager()
{
    Purge();
    mCaCBackend = NULL;

    if (mCACAnim != NULL)
    {
        delete mCACAnim;
        mCACAnim = NULL;
    }
}

/**
  \brief Turns the character and the skateboard further.
  \param rot  The angle to add, in radians.
*/
// 0x8380FD60
void CaCCharacterManager::RotateCharacter(float rot)
{
    mCharacterRot += rot;
    mCharacter->Rotate(mCharacterRot);
    mSkateboard->Rotate(mCharacterRot);
}

/**
  \brief Resets the state, rotation and animation and sets up the CaC positions.
*/
// 0x8380FDC8
void CaCCharacterManager::Initialize()
{
    mCurrentState = eCaCState_None;
    mCharacterRot = 0.0f;
    mCurrentAnimation = eCaCAnimation_None;
    mPositions.Init();
}

/**
  \brief Checks that the character was shut down (nothing else to release).
*/
// 0x8380FE20
void CaCCharacterManager::Purge()
{
#line 112
    XCORE_ASSERT_MSG(mCharacter == NULL, "Expectation that CACCharacterManager::Purge is called after shutdown not met - cac character is still loaded!!\n");
}

/**
  \brief Starts showing a player's character: makes and loads the character (with the player's morphs)
         and the skateboard (with the player's installed deck, trucks and wheels) unless both exist.
  \param playerNum    The player whose character is edited.
  \param playerParts  The character's parts.
*/
// 0x8380FE80
void CaCCharacterManager::Startup(Sk8::BE::PLAYERS playerNum, const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &playerParts)
{
    mActivePlayer = playerNum;
    mPositions.Refresh();
    mCamera.Start();
    mCharacterRot = 0.0f;

#line 123
    XCORE_ASSERT_MSG(mCharacter == NULL, "Startup called and CAC character already on screen. Only one at a time!!!\n");

    if (mCharacter == NULL || mSkateboard == NULL)
    {
        if (mCharacter == NULL)
        {
            // Each character recipe gets a new name.
            if (mLoadingId > CAC_MAX_LOADING_ID)
                mLoadingId = 1;

            char recipeName[16];
            rw::core::stdc::Sprintf(recipeName, "cacplayer_%d", mLoadingId);
            ++mLoadingId;
            mCharacter = new (kMemCategory_CAC, "CACCharacterManager::DisplayCharacter", 0) CACCharacter(recipeName, playerParts);
#line 138
            XCORE_ASSERT(mCharacter != NULL);
        }

        for (int morphTarget = Sk8::BE::MZONE_NONE; morphTarget < Sk8::BE::TOTAL_MORPH_ZONES; ++morphTarget)
            mCharacter->SetMorphValue((Sk8::BE::MORPH_ZONES)morphTarget, Sk8::BE::CACBackEnd::GetMorphZone((Sk8::BE::MORPH_ZONES)morphTarget, Sk8::BE::PLAYER1));
        mCharacter->Load();

        if (mSkateboard == NULL)
        {
            mSkateboard = new (kMemCategory_CAC, "CACCharacterManager::DisplaySkateboard", 0) CACSkateboard();
#line 150
            XCORE_ASSERT(mSkateboard != NULL);

            Sk8::BE::_CACPartID skatepartid = Sk8::BE::kInvalidPartID;
            skatepartid = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_DECK, mActivePlayer);
            mSkateboard->SetPart(skatepartid, Sk8::BE::SKATE_DECK);
            skatepartid = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_TRUCK, mActivePlayer);
            mSkateboard->SetPart(skatepartid, Sk8::BE::SKATE_TRUCK);
            skatepartid = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_WHEEL, mActivePlayer);
            mSkateboard->SetPart(skatepartid, Sk8::BE::SKATE_WHEEL);
            SetSkateboardPosition();
        }

        mSkateboard->Load();
        mStatus = CACCHARACTERMANAGER_LOADING;
    }
    else
    {
        mStatus = CACCHARACTERMANAGER_NONE;
    }

    mCamera.SetDefaultsForState(mCurrentState);
}

/**
  \brief Starts unloading the character and the skateboard and releases the animations.
  \param applyNewRecipeToSkater  Unused.
*/
// 0x83810218
void CaCCharacterManager::Shutdown(bool applyNewRecipeToSkater)
{
    mStatus = CACCHARACTERMANAGER_UNLOADING;
    mCharacter->Unload();
    mSkateboard->Unload();

    if (mCACAnim != NULL)
    {
        delete mCACAnim;
        mCACAnim = NULL;
    }
}

/**
  \brief Whether the character and the skateboard are unloaded.
*/
// 0x838102C8
bool CaCCharacterManager::IsShutdown()
{
    return mStatus == CACCHARACTERMANAGER_NONE;
}

/**
  \brief Updates the character and the skateboard: once both are loaded they are shown and the idle animation
         starts; once both are unloaded they are deleted.
  \param dT  Frame time, in milliseconds.
*/
// 0x838102E8
void CaCCharacterManager::Update(unsigned int dT)
{
    switch (mStatus)
    {
        case CACCHARACTERMANAGER_LOADING:
            mCharacter->Update(dT);
            mSkateboard->Update(dT);
            if (mCharacter->IsLoaded() && mSkateboard->IsLoaded())
            {
                mStatus = CACCHARACTERMANAGER_READY;

                rw::math::vpu::Vector3 pos;
                float rot = 0.0f;
                mPositions.GetSkaterPos(pos, mCurrentState);
                mPositions.GetSkaterRotation(rot, mCurrentState);
                rot *= rw::math::fpu::DEGREES_TO_RADIANS;
                mCharacter->Display(pos, rot);
                PlayAnimation(mIdleAnimation);
            }
            break;

        case CACCHARACTERMANAGER_READY:
            mCharacter->Update(dT);
            mSkateboard->Update(dT);
            UpdateAnimations(dT);
            break;

        case CACCHARACTERMANAGER_UNLOADING:
            mCharacter->Update(dT);
            mSkateboard->Update(dT);
            if (mCharacter->IsUnloaded() && mSkateboard->IsUnloaded())
            {
                delete mCharacter;
                mCharacter = NULL;
                delete mSkateboard;
                mSkateboard = NULL;
                mCamera.Quit();
                mStatus = CACCHARACTERMANAGER_NONE;
            }
            break;

        default:
            break;
    }
}

/**
  \brief Advances and evaluates the character's animation, and goes back to the idle animation when another
         one has ended.
  \param dT  Frame time, in milliseconds.
*/
// 0x838105E8
void CaCCharacterManager::UpdateAnimations(unsigned int dT)
{
    if (mCACAnim != NULL)
    {
        mCACAnim->AddTime(dT / 1000.0f);

        Anim::PlaybackData *pbd = Sk8::TheSimulation::Get().GetPlaybackDataManager().GetPlaybackData(Util::FastString<36>("CACSkater"), 0);
        AnimCmdSys::AnimCommandSystem *acs = pbd->GetAnimCommandSystem();
        acs->BeginCommandSet();
        for (int i = 0; i < 1; ++i)
            mCACAnim->EvalCurrAnimWithPoseBuffer(pbd, mCACAnim->GetPoseBuffer().GetBuffer(), true);
        acs->EndCommandSet();
        acs->Sync();

        if (mCurrentAnimation != mIdleAnimation)
        {
            const Anim::AnimTree::AnimProperty *props = mCACAnim->GetAnimProp();
            if (props->mHasExpiredOrLooped)
                PlayAnimation(mIdleAnimation);
        }

        if (kShowAnimationSkeletonCAC)
            DebugDrawAnimSkeletons();
    }
}

/**
  \brief Plays an animation on the character; if it cannot be played, the current one is restarted.
  \param anim  The animation.
*/
// 0x838107A0
void CaCCharacterManager::PlayAnimation(eCaCAnimation anim)
{
    if (mCACAnim != NULL)
    {
        if (mCACAnim->PlayAnim(mAnimations[anim], 1.0f, 0.0f))
        {
            mCurrentAnimation = anim;
        }
        else
        {
            bool playedAnim = mCACAnim->PlayAnim(mAnimations[mCurrentAnimation], 1.0f, 0.0f);
#line 292
            XCORE_ASSERT_MSG(playedAnim, "Could not play animations for CAC character - check your animation db names and resolve them!");
        }
    }
}

/**
  \brief Sets the idle animation; it starts now if the idle animation is playing or enforce is set.
  \param anim     The new idle animation.
  \param enforce  Start it even if another animation is playing.
*/
// 0x838108C8
void CaCCharacterManager::SetCurrentIdleAnimation(eCaCAnimation anim, bool enforce)
{
    if (enforce || mCurrentAnimation == mIdleAnimation)
        PlayAnimation(anim);
    mIdleAnimation = anim;
}

/**
  \brief Whether the selected part is liked (always: picks the positive reaction animations).
*/
// 0x83810930
bool CaCCharacterManager::SelectionIsCool()
{
    return true;
}

/**
  \brief Gives the reaction animation for the current CaC state (positive or negative by SelectionIsCool).
  \return  The animation, eCaCAnimation_None in states without one.
*/
// 0x83810940
eCaCAnimation CaCCharacterManager::GetAnimation()
{
    eCaCAnimation animToPlay = eCaCAnimation_None;
    bool coolness = SelectionIsCool();
    switch (mCurrentState)
    {
        case eCaCState_OutfitDetailed_Shoes:
            if (coolness)
                animToPlay = eCaCAnimation_ShoesPositive;
            else
                animToPlay = eCaCAnimation_ShoesNegative;
            break;

        case eCaCState_OutfitDetailed_TopOutside:
            if (coolness)
                animToPlay = eCaCAnimation_ShirtPositive;
            else
                animToPlay = eCaCAnimation_ShirtNegative;
            break;

        case eCaCState_OutfitDetailed_Bottom:
            if (coolness)
                animToPlay = eCaCAnimation_PantsPositive;
            else
                animToPlay = eCaCAnimation_PantsNegative;
            break;

        case eCaCState_OutfitDetailed_Hat:
        case eCaCState_AccessoryDetailed_Glass:
            if (coolness)
                animToPlay = eCaCAnimation_HatGlassesPositive;
            else
                animToPlay = eCaCAnimation_HatGlassesNegative;
            break;

        case eCaCState_BoardDetailed_Deck:
        case eCaCState_BoardDetailed_Truck:
        case eCaCState_BoardDetailed_Wheel:
        case eCaCState_BoardDetailed_Tune:
            if (coolness)
                animToPlay = eCaCAnimation_BoardPositive;
            else
                animToPlay = eCaCAnimation_BoardNegative;
            break;

        default:
            animToPlay = eCaCAnimation_None;
            break;
    }

    return animToPlay;
}

/**
  \brief Moves to another CaC state: camera, character and skateboard take that state's places.
  \param state  The new state.
*/
// 0x83810AA0
void CaCCharacterManager::SetCurrentState(eCaCState state)
{
    if (mCurrentState != state)
    {
        mCharacterRot = 0.0f;
        mCurrentState = state;
        mCamera.SetDefaultsForState(mCurrentState);
        mPositions.Refresh();
        SetCharacterPosition();
        SetSkateboardPosition();
    }
}

/**
  \brief Handles a CaC event (nothing to do).
  \param eventID  The event.
*/
// 0x83810B28
void CaCCharacterManager::OnEvent(eCaCEvent eventID)
{
}

// 0x83810B38
void CaCCharacterManager::RefreshCharacter()
{
}

/**
  \brief Draws the character's animated skeleton (kShowAnimationSkeletonCAC): a line from each bone to its parent.
*/
// 0x83810B40
void CaCCharacterManager::DebugDrawAnimSkeletons()
{
    Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Default);
    Sk8::Debug::DebugOverlay &debugOverlay = TheDebugOverlay::Get();
    rw::math::vpu::Matrix44Affine *poseBuffer;
    for (int i = 0; i < 1; ++i)
    {
        poseBuffer = mCACAnim->GetPoseBuffer().GetBuffer();
        const Anim::DataBase *db = TheDataBaseManager::Get().GetDataBase(Util::FastString<36>("CACAnimationDB"));
        const Anim::HierarchyData *hierarchy = db->GetHierarchy();
        int parentidx;
        for (unsigned int bone = 0; bone < hierarchy->GetNbBones(); ++bone)
        {
            parentidx = hierarchy->GetParent(bone);
            if (parentidx != -1 && parentidx != 0)
            {
                if (bone < CAC_DEBUG_ORANGE_BONE_COUNT)
                    debugOverlay.DrawLine3D(poseBuffer[bone].GetW(), poseBuffer[parentidx].GetW(), 2, xcore::tRGBA(1.0f, 0.6f, 0.0f, 1.0f), 1);
                else
                    debugOverlay.DrawLine3D(poseBuffer[bone].GetW(), poseBuffer[parentidx].GetW(), 2, xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f), 1);
            }
        }
    }
}

/**
  \brief Queues parts to swap on the character and the skateboard (the character must be ready).
  \param parts  The new parts by slot.
*/
// 0x83810D98
void CaCCharacterManager::SwapParts(const eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts)
{
#line 450
    XCORE_ASSERT_MSG(mCharacter != NULL, "Character is not loaded or even instantiated!!! Why swap parts now?");
    XCORE_ASSERT_MSG(mStatus == CACCHARACTERMANAGER_READY, "Character manager status isn't ready, its %d. Likely hasn't finished loading the character to display yet... swapping parts isn't a good idea yet", mStatus);
    mCharacter->SwapParts(parts);
    mSkateboard->SwapParts(parts);
}

/**
  \brief Sets a morph of the character and applies it.
  \param zone        The morph zone.
  \param morphValue  The new value.
*/
// 0x83810E58
void CaCCharacterManager::UpdateMorphValue(Sk8::BE::MORPH_ZONES zone, float morphValue)
{
    mCharacter->SetMorphValue(zone, morphValue);
    mCharacter->UpdateMorphs(zone);
}

// 0x83810EA8
Schema::CharacterSchema *CaCCharacterManager::GetRecipe() const
{
    return mCharacter->GetRecipe();
}

/**
  \brief Gives the asset ID of the character's recipe (the character must exist).
  \param assetID  Receives the ID.
*/
// 0x83810ED8
void CaCCharacterManager::GetCharacterAssetID(assman::cAssetID &assetID) const
{
#line 472
    XCORE_ASSERT_MSG(mCharacter != NULL, "ERROR: Request for asset id of CAC recipe occurs when character is not loaded!\n");
    assetID = mCharacter->GetAssetID();
}

/**
  \brief Whether the character and the skateboard exist and are loaded.
*/
// 0x83810F58
bool CaCCharacterManager::IsLoaded() const
{
    return mCharacter != NULL && mCharacter->IsLoaded() && mSkateboard != NULL && mSkateboard->IsLoaded();
}

/**
  \brief Places the character where the current CaC state shows it.
*/
// 0x83810FE8
void CaCCharacterManager::SetCharacterPosition()
{
    rw::math::vpu::Vector3 pos;
    float rot = 0.0f;
    mPositions.GetSkaterPos(pos, mCurrentState);
    mPositions.GetSkaterRotation(rot, mCurrentState);
    rot *= rw::math::fpu::DEGREES_TO_RADIANS;
    mCharacter->MoveAndRotate(pos, rot);
}

/**
  \brief Places the skateboard where the current CaC state shows it.
*/
// 0x83811080
void CaCCharacterManager::SetSkateboardPosition()
{
    rw::math::vpu::Vector3 pos;
    float xrot = 0.0f;
    float yrot = 0.0f;
    mPositions.GetBoardPos(pos, mCurrentState);
    mPositions.GetBoardRotation(xrot, yrot, mCurrentState);
    xrot *= rw::math::fpu::DEGREES_TO_RADIANS;
    yrot *= rw::math::fpu::DEGREES_TO_RADIANS;
    mSkateboard->MoveAndRotate(pos, xrot, yrot);
}

/**
  \brief Whether the character exists and no part swap is in progress.
*/
// 0x83811148
bool CaCCharacterManager::IsReadyForSave() const
{
    return mCharacter != NULL && mCharacter->IsPartSwapComplete();
}

} // namespace FE
} // namespace Sk8
