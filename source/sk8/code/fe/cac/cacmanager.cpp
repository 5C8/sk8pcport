// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::CaCManager: the Create-a-Character front end (state flow, part installs and previews, snapshot).

#include "cacmanager.h"

#include "presentation/livingworld/livingworldpresentationtypes.h"   // AnimCmdSys::SQTExt
#include "anim/animcmd/animsys.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "animcmd/animcommandsystem.h"
#include "assets/gameassetmanager.h"
#include "be/be_fe.h"
#include "be/be_stats.h"
#include "be/cac/be_cac.h"
#include "be/cac/cacmorphparams.h"
#include "be/cac/cacpartdb.h"
#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgentercactime.h"
#include "generated/eventsys/messages/cmsgenterrealtime.h"
#include "generated/eventsys/messages/cmsgrendercharacter.h"
#include "generated/eventsys/messages/cmsgsnapshotcomplete.h"
#include "main/modules/gamemodule.h"
#include "main/simpres/presthreadbroadcaster.h"
#include "main/sk8appman.h"
#include "presentation/presentation.h"
#include "scaffold/singletons/thexallocator.h"

#include <string.h>

// The #line directives put each assert and print on the line the binary passes as __LINE__.

namespace Sk8 {

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;

namespace FE {

typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
typedef SingletonHolder<Sk8::BE::CACPartDB, DynamicMemorySingletonTypeTraits<Sk8::BE::CACPartDB> > TheCACPartDB;
typedef SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> > TheDataBaseManager;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > TheFileLoader;

/// What GetSponsorshipStatus reports for a sponsor type.
enum
{
    kSponsorshipNone = 0,           ///< The player has no sponsor of that type.
    kSponsorshipSponsored = 1,      ///< The player has a sponsor of that type.
    kSponsorshipWearsSponsor = 2    ///< ... and the installed part of that type is the sponsor's.
};

/// mIdleAnimCountdown when no idle animation is counting down.
#define CAC_NO_IDLE_COUNTDOWN 0xFFFFFFFFu

/// JPEG quality of the CaC thumbnail.
#define CAC_THUMBNAIL_JPEG_QUALITY 80

const Util::FastString<36> kCACPlaybackDataName("CACskater");

/// Title label (localization ID) of each eCaCCategory.
const unsigned int CaCManager::mCategoryLabels[] =
{
    0x881F8EFA,     // eCaCCategory_None
    0x881F8EFA,     // eCaCCategory_Menu
    0x3DC6FD7C,     // eCaCCategory_Body
    0x3DCA1CC0,     // eCaCCategory_Head
    0xEA446EA9,     // eCaCCategory_Outfit
    0x16C5C65A,     // eCaCCategory_Accessory
    0x646A112E,     // eCaCCategory_Board
    0x881F8EFA      // eCaCCategory_MAX
};

// The binary's line records put entries 1 to 38 on one source line: the original built them from a list macro.
const CaCManager::CaCEventMapping CaCManager::mEventMap[] =
{
    { eCaCEvent_None, eAptInput_Count },
    { eCaCEvent_RefreshScreen, eAptInput_AptNext },
    { eCaCEvent_AcceptSelection, eAptInput_AptNext },
    { eCaCEvent_BlendBackward, eAptInput_AptDRight },
    { eCaCEvent_BlendForward, eAptInput_AptDLeft },
    { eCaCEvent_ChangeValue, eAptInput_AptMisc },
    { eCaCEvent_ColourEdit, eAptInput_AptMisc },
    { eCaCEvent_NextColour, eAptInput_AptRight },
    { eCaCEvent_PreviousColour, eAptInput_AptLeft },
    { eCaCEvent_CursorDown, eAptInput_AptDown },
    { eCaCEvent_CursorLeft, eAptInput_AptLeft },
    { eCaCEvent_CursorRight, eAptInput_AptRight },
    { eCaCEvent_CursorUp, eAptInput_AptUp },
    { eCaCEvent_DecrementFat, eAptInput_AptLStickLeft },
    { eCaCEvent_DecrementHeight, eAptInput_AptLStickDown },
    { eCaCEvent_DecrementMuscle, eAptInput_AptLStickDown },
    { eCaCEvent_DecrementSlider, eAptInput_AptLStickLeft },
    { eCaCEvent_DecrementValue, eAptInput_AptDLeft },
    { eCaCEvent_DetailEdit, eAptInput_AptMisc },
    { eCaCEvent_IncrementFat, eAptInput_AptLStickRight },
    { eCaCEvent_IncrementHeight, eAptInput_AptLStickUp },
    { eCaCEvent_IncrementMuscle, eAptInput_AptLStickUp },
    { eCaCEvent_IncrementSlider, eAptInput_AptLStickRight },
    { eCaCEvent_IncrementValue, eAptInput_AptDRight },
    { eCaCEvent_NextParameter, eAptInput_AptDDown },
    { eCaCEvent_NextStep, eAptInput_AptRShift1 },
    { eCaCEvent_PreviousParameter, eAptInput_AptDUp },
    { eCaCEvent_PreviousStep, eAptInput_AptLShift1 },
    { eCaCEvent_RandomCamera, eAptInput_AptOption },
    { eCaCEvent_Randomize, eAptInput_AptOption },
    { eCaCEvent_ResetCamera, eAptInput_AptRShift3 },
    { eCaCEvent_RotateRingBack, eAptInput_AptUp },
    { eCaCEvent_RotateRingForward, eAptInput_AptDown },
    { eCaCEvent_CameraYAxisNegative2, eAptInput_AptRStickLeft },
    { eCaCEvent_CameraYAxisPositive2, eAptInput_AptRStickRight },
    { eCaCEvent_BlendLeftYPos, eAptInput_AptLStickUp },
    { eCaCEvent_BlendLeftYNeg, eAptInput_AptLStickDown },
    { eCaCEvent_BlendLeftXPos, eAptInput_AptLStickRight },
    { eCaCEvent_BlendLeftXNeg, eAptInput_AptLStickLeft }
};

// One entry per eCaCState, in state order (the state functions index it with the state). Entries 1 to 21 share
// one source line in the binary's line records, as in mEventMap.
const CaCManager::CaCProgressionMapping CaCManager::mProgressionMap[] =
{
    { eCaCState_None, eCaCCategory_None, 0x881F8EFA },
    { eCaCState_MenuCategory, eCaCCategory_Menu, 0x881F8EFA },
    { eCaCState_MenuSubcategory, eCaCCategory_Menu, 0x881F8EFA },
    { eCaCState_BodyDetailed_Shape, eCaCCategory_Body, 0xB02DF0D6 },
    { eCaCState_BodyDetailed_Colour, eCaCCategory_Body, 0x911E3359 },
    { eCaCState_HeadDetailed_Shape, eCaCCategory_Head, 0x2644731A },
    { eCaCState_HeadDetailed_EyesBrows, eCaCCategory_Head, 0xF95F87BF },
    { eCaCState_HeadDetailed_CheekNose, eCaCCategory_Head, 0x2522FAA9 },
    { eCaCState_HeadDetailed_LipsChin, eCaCCategory_Head, 0x26965C2B },
    { eCaCState_HeadDetailed_HeadHair, eCaCCategory_Head, 0xE048963F },
    { eCaCState_HeadDetailed_FaceHair, eCaCCategory_Head, 0xD898633C },
    { eCaCState_OutfitDetailed_Hat, eCaCCategory_Outfit, 0x79FA148F },
    { eCaCState_OutfitDetailed_TopOutside, eCaCCategory_Outfit, 0x77ACA79E },
    { eCaCState_OutfitDetailed_Bottom, eCaCCategory_Outfit, 0xEDFFD147 },
    { eCaCState_OutfitDetailed_Shoes, eCaCCategory_Outfit, 0xE19C4C74 },
    { eCaCState_AccessoryDetailed_Glass, eCaCCategory_Accessory, 0x40D21AD5 },
    { eCaCState_AccessoryDetailed_Wrist, eCaCCategory_Accessory, 0xA81BFABC },
    { eCaCState_AccessoryDetailed_Belt, eCaCCategory_Accessory, 0xEDC6928A },
    { eCaCState_BoardDetailed_Deck, eCaCCategory_Board, 0x926C83D6 },
    { eCaCState_BoardDetailed_Truck, eCaCCategory_Board, 0x05E460BB },
    { eCaCState_BoardDetailed_Wheel, eCaCCategory_Board, 0x0C262827 },
    { eCaCState_BoardDetailed_Tune, eCaCCategory_Board, 0x0616ED74 },
    { eCaCState_MAX, eCaCCategory_None, 0x881F8EFA }
};

/**
  \brief Sets up an inactive manager: no CaC screen, no character, no back end until Initialize.
*/
// 0x8380C1A0
CaCManager::CaCManager()
    : mCurrentState(eCaCState_None),
      mPendingState(eCaCState_None),
      mCaCScreenID(-1),
      mSelectionRing(),
      mIdleAnimCountdown(CAC_NO_IDLE_COUNTDOWN),
      mCommitable(false),
      mCaCBackend(NULL),
      mShuttingDown(false),
      mActivePlayer(Sk8::BE::PLAYER1),
      mSkateShop(Sk8::BE::eCACSkateShopTypes_InitialCAC),
      mAnimHierarchy(NULL),
      mPlaybackData(NULL),
      mBindPoseSQTs(),
      mSnapshotCompleteListener(),
      mbSnapshotProcessing(false),
      mbActive(false)
{
    for (int i = 0; i < Sk8::BE::MAX_PLAYERS; ++i)
    {
        mCharacters[i] = NULL;
    }
}

/**
  \brief Prepares a CaC session: takes the CaC back end, initializes the selection rings and listens for the
         snapshot (thumbnail) render to complete. Purge must have ended the previous session.
*/
// 0x8380C2C8
void CaCManager::Initialize()
{
#line 80
    XCORE_ASSERT_MSG(mCaCScreenID < 0, "CaCManager Initialized _after_ CaC screen opened (or screen was not closed via cacManager)!\n");
    XCORE_ASSERT_MSG(mCaCBackend == NULL, "CaCManager Initialized without Purge being called first!\n");

    mShuttingDown = false;
    mCurrentState = eCaCState_None;
    mCommitable = false;
    mCaCBackend = (Sk8::BE::CACBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_CAC);
    mSelectionRing.Initialize();
    mActivePlayer = Sk8::BE::PLAYER1;

    mSnapshotCompleteListener = TheFrontEndManager::Instance().GetBroadcaster().AddHandler(this, &CaCManager::ReceiveSnapshotCompleteMessage, 0);
    mbSnapshotProcessing = false;
}

/**
  \brief Ends a CaC session: frees the selection rings, the characters, the bind pose, the CaC playback data,
         animation database and command system, and returns the presentation to real time.
*/
// 0x8380C3F0
void CaCManager::Purge()
{
    mSelectionRing.Purge();
    for (int i = 0; i < Sk8::BE::MAX_PLAYERS; ++i)
    {
        delete mCharacters[i];
        mCharacters[i] = NULL;
    }

    mCaCBackend = NULL;

    if (kbAnimateCACCharacter)
    {
        TheXAllocator::Get().GetVectorAllocator(kMemCategory_CAC).Free(mBindPoseSQTs);
        mBindPoseSQTs = xcore::XVectorPtr<AnimCmdSys::SQTExt>();

        // mPlaybackData is not cleared: SetupAnimation replaces it before it is used again.
        delete mPlaybackData;
        const Anim::DataBase *db = TheDataBaseManager::Get().GetDataBase(Util::FastString<36>("CACAnimationDB"));
        delete db;
        TheSimulation::Get().GetACSManager().DeleteACS(Util::FastString<36>("CACAcs"));
    }

    cMsgEnterRealTime msg;
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(msg);

    mSnapshotCompleteListener.Release();
    mCaCScreenID = -1;
}

/**
  \brief Starts a CaC session: a new profile first gets the default parts, colours and morphs; then the
         presentation enters CaC time and the character is created with the installed parts.
  \param fromFlow  Where the player came from (sets the skate shop the rings show).
*/
// 0x8380C648
void CaCManager::Startup(eCACFlowCommands fromFlow)
{
    Initialize();

    if (Sk8::BE::kbPrintOutDB)
    {
        TheCACPartDB::Get().PrintOutPartDB();
    }

    SetFromFlow(fromFlow);

    const Sk8::BE::ProfileBackEnd *profile = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);

    // A new profile without a rostral (head) part was never through CaC: dress it in the defaults.
    if (profile->IsNewProfile() && Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::ROSTRAL, mActivePlayer) == Sk8::BE::kInvalidPartID)
    {
        Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();

        Sk8::BE::StatsBackEnd *statsBackEnd = (Sk8::BE::StatsBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_STATS);
        statsBackEnd->UpdateStats(Sk8::BE::StatsBackEnd::eStatistic_Total_Purchaseable_Items, (float)db->GetNumberOfPurchaseableItems(), true);

        bool isMale = Sk8::BE::CACBackEnd::IsCharacterMale(mActivePlayer);
        Sk8::BE::_CACPartID defaultID;

        Sk8::BE::CACBackEnd::SetCharacterHairColourIndex(0, mActivePlayer);
        Sk8::BE::CACBackEnd::SetCharacterSkinColourIndex(0, mActivePlayer);

        for (Sk8::BE::PARTSLOT i = Sk8::BE::ARM; i < Sk8::BE::MAX_PARTSLOT; i = static_cast<Sk8::BE::PARTSLOT>(i + 1))
        {
            defaultID = db->GetDefaultPartID(i, isMale);
            if (defaultID != Sk8::BE::kInvalidPartID)
            {
                Sk8::BE::CACBackEnd::InstallPart(defaultID, i, false, mActivePlayer, NULL);
            }
        }

        Sk8::BE::CACMorphParams morphParams;
        morphParams.Init();
        float morphValue = 0.0f;
        for (Sk8::BE::MORPH_ZONES morphTarget = Sk8::BE::MZONE_NONE; morphTarget < Sk8::BE::TOTAL_MORPH_ZONES; morphTarget = static_cast<Sk8::BE::MORPH_ZONES>(morphTarget + 1))
        {
            if (!morphParams.GetMorphDefault(morphValue, morphTarget))
            {
                morphValue = 0.0f;
            }

            Sk8::BE::CACBackEnd::SetMorphZone(morphTarget, morphValue, mActivePlayer);
        }
    }

    cMsgEnterCaCTime msg;
    Sk8::SK8App->GetPresThreadBroadcaster().SendMsg(msg);

    SetupAnimation();
    for (int i = 0; i < Sk8::BE::MAX_PLAYERS; ++i)
    {
        if (kbAnimateCACCharacter)
        {
            mCharacters[i] = new (kMemCategory_CAC, "CACCharacterManager::cCACAnim", EA::Allocator::MEM_PERM) CaCCharacterManager(mBindPoseSQTs.GetPtr());
        }
        else
        {
            mCharacters[i] = new (kMemCategory_CAC, "CACCharacterManager::cCACAnim", EA::Allocator::MEM_PERM) CaCCharacterManager(NULL);
        }

#line 194
        XCORE_ASSERT(mCharacters[i]);

        mCharacters[i]->Initialize();

        eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> playerParts;
        Sk8::BE::_CACPartID partID;
        for (Sk8::BE::PARTSLOT slot = Sk8::BE::ARM; slot < Sk8::BE::MAX_PARTSLOT; slot = static_cast<Sk8::BE::PARTSLOT>(slot + 1))
        {
            partID = Sk8::BE::CACBackEnd::GetInstalledPartID(slot, mActivePlayer);
            playerParts.insert(eastl::make_pair(slot, partID));
        }

        EnsureCompatableParts(playerParts);
        mCharacters[i]->Startup(mActivePlayer, playerParts);
    }

    mSelectionRing.Startup(mActivePlayer, mSkateShop);
}

/**
  \brief With CaC animation on (kbAnimateCACCharacter): loads the CaC animation database, creates the CaC
         playback data and animation command system, and extracts the bind pose into mBindPoseSQTs.
*/
// 0x8380CB18
void CaCManager::SetupAnimation()
{
    if (kbAnimateCACCharacter)
    {
        void *buffer = TheFileLoader::Get().SyncLoad("data\\anim/CACAnimationDB.abin", NULL, 1, 16, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Anim));

        Anim::DataBase *db = new Anim::DataBase(TheDataBaseManager::Get());
        db->SetDBContent(buffer, Anim::DataBase::E_DELETE);

        mPlaybackData = new Anim::PlaybackData(TheSimulation::Get().GetPlaybackDataManager(), kCACPlaybackDataName, 0);
        mAnimHierarchy = db->GetHierarchy();

        // One character: a small command system that records into a command buffer and fetches by blending.
        AnimCmdSys::ACSParams params;
        params.SetSQTMatrixMaximums(2, 2, 5, 1, 2);
        params.SetSQTMatrixDefaultAverages();
        params.MaxNBlendCommandsPerAnimEntity = 0;
        params.mode = AnimCmdSys::CMDBUFFER;
        params.fetchmode = AnimCmdSys::FETCHBLEND;
        params.category = AnimCmdSys::JOB_CATEGORY_0;

        Anim::AnimCmd::FetchSys *fSys;
        AnimCmdSys::AnimCommandSystem *acs = TheSimulation::Get().GetACSManager().NewACS(TheDataBaseManager::Get(), Util::FastString<36>("CACAcs"), mAnimHierarchy, fSys, 1, params, 0.5f, true, 0);
        mPlaybackData->SetAnimCommandSystem(acs);
        mPlaybackData->SetFetchSys(fSys);
        mPlaybackData->SetSkeleton(mAnimHierarchy);
        mPlaybackData->GetDBList().push_back(db);

        unsigned int numBones = mAnimHierarchy->GetNbBones();
        mBindPoseSQTs = TheXAllocator::Get().GetVectorAllocator(kMemCategory_CAC).AllocVectorPtr<AnimCmdSys::SQTExt>(numBones, "CACManager::mBindPoseSQTs");

        const Anim::DataHeaderSt *bindpose = db->GetPose(Util::FastString<36>("CAC_bindpose"));
        fSys->GetSQTsForPose(fSys->GetPoseGuid(bindpose), mBindPoseSQTs);
    }
}

/**
  \brief Starts shutting the session down: the characters and rings unload (committing the changes when the
         player chose to), and Update purges the session once they are done.
*/
// 0x8380CE80
void CaCManager::Shutdown()
{
    mShuttingDown = true;

    for (int i = 0; i < Sk8::BE::MAX_PLAYERS; ++i)
    {
        mCharacters[i]->Shutdown(mCommitable);
    }

    mSelectionRing.Shutdown();
}

/**
  \brief Moves the characters and the selection rings to a CaC state.
  \param state  The new state; eCaCState_MAX or above is ignored.
*/
// 0x8380CF00
void CaCManager::SetCurrentState(eCaCState state)
{
    if (state < eCaCState_MAX)
    {
        for (int i = 0; i < Sk8::BE::MAX_PLAYERS; ++i)
        {
            mCharacters[i]->SetCurrentState(state);
        }

        mSelectionRing.SetCurrentState(state);
        mCurrentState = state;
    }
}

/**
  \brief Lists the CaC events an Apt input stands for (mEventMap).
  \param events   Receives the events (eCaCEvent values).
  \param aptcode  The Apt input.
*/
// 0x8380CF90
void CaCManager::GetCaCEventsForAptEvent(eastl::vector<int,eastl::allocator> &events, const eAptInput aptcode) const
{
    int maplen = sizeof(mEventMap) / sizeof(mEventMap[0]);

    for (int i = 0; i < maplen; ++i)
    {
        if (mEventMap[i].inputevent == aptcode)
        {
            events.push_back(mEventMap[i].cacevent);
        }
    }
}

/**
  \brief The state after a state (the last state stays).
  \param fromState  The state to step from.
  \return           The next state.
*/
// 0x8380D038
eCaCState CaCManager::IncrementState(eCaCState fromState)
{
    eCaCState toState = fromState;

    int index = fromState;
    if (index < eCaCState_MAX - 1)
    {
        ++index;
        toState = (eCaCState)index;
    }

    return toState;
}

/**
  \brief The first state of the category after a state's category (the board category, the last one, stays).
  \param fromState  The state to step from.
  \return           The first state whose category differs, or fromState.
*/
// 0x8380D078
eCaCState CaCManager::IncrementCategory(eCaCState fromState)
{
    eCaCCategory currentCategory = mProgressionMap[fromState].category;
    int index = currentCategory;
    eCaCState toState = fromState;

    if (index < eCaCCategory_Board)
    {
        while (mProgressionMap[toState].category == currentCategory)
        {
            toState = IncrementState(toState);
        }
    }

    return toState;
}

/**
  \brief Steps the current state to the next one.
  \return  The new current state.
*/
// 0x8380D110
eCaCState CaCManager::IncrementState()
{
    mCurrentState = IncrementState(mCurrentState);
    return mCurrentState;
}

/**
  \brief Steps the pending state to the next one.
  \return  The new pending state.
*/
// 0x8380D150
eCaCState CaCManager::IncrementPendingState()
{
    mPendingState = IncrementState(mPendingState);
    return mPendingState;
}

/**
  \brief Steps the current state into the next category.
  \return  The new current state.
*/
// 0x8380D190
eCaCState CaCManager::IncrementCategory()
{
    mCurrentState = IncrementCategory(mCurrentState);
    return mCurrentState;
}

/**
  \brief Steps the pending state into the next category.
  \return  The new pending state.
*/
// 0x8380D1D0
eCaCState CaCManager::IncrementPendingCategory()
{
    mPendingState = IncrementCategory(mPendingState);
    return mPendingState;
}

/**
  \brief The state before a state (eCaCState_None stays).
  \param fromState  The state to step from.
  \return           The previous state.
*/
// 0x8380D210
eCaCState CaCManager::DecrementState(eCaCState fromState)
{
    int index = fromState;
    eCaCState toState = fromState;

    if (index > eCaCState_None)
    {
        --index;
        toState = (eCaCState)index;
    }

    return toState;
}

/**
  \brief Steps the current state to the previous one.
  \return  The new current state.
*/
// 0x8380D250
eCaCState CaCManager::DecrementState()
{
    mCurrentState = DecrementState(mCurrentState);
    return mCurrentState;
}

/**
  \brief Steps the pending state to the previous one.
  \return  The new pending state.
*/
// 0x8380D290
eCaCState CaCManager::DecrementPendingState()
{
    mPendingState = DecrementState(mPendingState);
    return mPendingState;
}

/**
  \brief The last state of the category before a state's category (the menu and none categories stay).
  \param fromState  The state to step from.
  \return           The first state back whose category differs, or fromState.
*/
// 0x8380D2D0
eCaCState CaCManager::DecrementCategory(eCaCState fromState)
{
    eCaCState toState = fromState;

    eCaCCategory currentCategory = mProgressionMap[fromState].category;
    int index = currentCategory;

    if (index > eCaCCategory_Menu)
    {
        while (mProgressionMap[toState].category == currentCategory)
        {
            toState = DecrementState(toState);
        }
    }

    return toState;
}

/**
  \brief Steps the current state into the previous category.
  \return  The new current state.
*/
// 0x8380D368
eCaCState CaCManager::DecrementCategory()
{
    mCurrentState = DecrementCategory(mCurrentState);
    return mCurrentState;
}

/**
  \brief Steps the pending state into the previous category.
  \return  The new pending state.
*/
// 0x8380D3A8
eCaCState CaCManager::DecrementPendingCategory()
{
    mPendingState = DecrementCategory(mPendingState);
    return mPendingState;
}

/**
  \brief Sends the current state to the CaC screen, the characters and the selection rings (only while a CaC
         screen is open).
*/
// 0x8380D3E8
void CaCManager::SendState()
{
    if (mCaCScreenID >= 0)
    {
        FrontEndManager &feMan = TheFrontEndManager::Get();

        feMan.SetScreenState(mCaCScreenID, mCurrentState);
        for (int i = 0; i < Sk8::BE::MAX_PLAYERS; ++i)
        {
            mCharacters[i]->SetCurrentState(mCurrentState);
        }

        mSelectionRing.SetCurrentState(mCurrentState);
    }
}

/**
  \brief Sends every CaC event an Apt input stands for.
  \param keycode  The Apt input (eAptInput).
*/
// 0x8380D498
void CaCManager::SendEvent(int keycode)
{
#line 465
    XCORE_ASSERT((keycode >= 0) && (keycode < static_cast<int>(FE::eAptInput_Count)));

    eastl::vector<int,eastl::allocator> inputmap;
    GetCaCEventsForAptEvent(inputmap, static_cast<eAptInput>(keycode));

    int mapsize = inputmap.size();

    for (int i = 0; i < mapsize; ++i)
    {
        SendEvent(static_cast<eCaCEvent>(inputmap.at(i)));
    }

    inputmap.clear();
}

/**
  \brief Sends a CaC event to the characters, the selection rings and the CaC screen (only while active).
  \param eventID  The event.
*/
// 0x8380D580
void CaCManager::SendEvent(eCaCEvent eventID)
{
    if (IsActive())
    {
        int i = 0;

        for (i = 0; i < Sk8::BE::MAX_PLAYERS; ++i)
        {
            mCharacters[i]->OnEvent(eventID);
        }

        mSelectionRing.OnEvent(eventID);

        FrontEndManager *fe = &TheFrontEndManager::Get();
        fe->SetScreenState(mCaCScreenID, eventID);
    }
}

/**
  \brief Puts the installed parts of some slots on the active character.
  \param affectedSlots  The slots whose installed parts changed.
*/
// 0x8380D638
void CaCManager::ApplyPartsToCharacter(eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator> &affectedSlots)
{
    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> parts;

    eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator>::iterator iter = affectedSlots.begin();
    eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator>::iterator slotsend = affectedSlots.end();

    Sk8::BE::_CACPartID installedID = Sk8::BE::kInvalidPartID;
    for (; iter != slotsend; ++iter)
    {
        installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(*iter, mActivePlayer);
        parts.insert(eastl::make_pair(*iter, installedID));
    }

    ApplyPartsToCharacter(parts);
}

/**
  \brief Puts parts on the active character, after dropping the ones the other parts rule out
         (EnsureCompatableParts).
  \param parts  The part of each slot to put on (kInvalidPartID: take the slot's part off).
*/
// 0x8380D758
void CaCManager::ApplyPartsToCharacter(eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts)
{
    EnsureCompatableParts(parts);

    bool hasValid = false;
    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator>::iterator iter = parts.begin(), endparts = parts.end();
    for (; iter != endparts; ++iter)
    {
        hasValid = hasValid || iter->second != Sk8::BE::kInvalidPartID;
    }

    // Only removals: add the installed wheels, so the character still gets a part to swap.
    if (!hasValid)
    {
        parts.insert(eastl::make_pair(Sk8::BE::SKATE_WHEEL, Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_WHEEL, mActivePlayer)));
    }

    mCharacters[mActivePlayer]->SwapParts(parts);
}

/**
  \brief Whether the installed pants have belt loops.
  \return  DoesPantPartSupportBelt of the installed bottom part.
*/
// 0x8380D8A0
bool CaCManager::IsPlayerWearingPantsThatSupportBelt() const
{
    Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();
    Sk8::BE::_CACPartID pantsID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::BOTTOM, mActivePlayer);
    return db->DoesPantPartSupportBelt(pantsID);
}

/**
  \brief Drops the parts other parts rule out: a belt on pants without belt loops, a wristband with an arm
         (top) part that does not support wrist items. A slot missing from parts uses its installed part.
  \param parts  The parts about to be put on; changed in place.
*/
// 0x8380D8F0
void CaCManager::EnsureCompatableParts(eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> &parts)
{
    Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();

    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator>::iterator partFound = parts.find(Sk8::BE::BELT);
    if (partFound != parts.end() && partFound->second != Sk8::BE::kInvalidPartID)
    {
        Sk8::BE::_CACPartID pantsID = Sk8::BE::kInvalidPartID;
        eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator>::iterator pants = parts.find(Sk8::BE::BOTTOM);
        if (pants != parts.end())
        {
            pantsID = pants->second;
        }
        else
        {
            pantsID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::BOTTOM, mActivePlayer);
        }

        if (!db->DoesPantPartSupportBelt(pantsID))
        {
            partFound->second = Sk8::BE::kInvalidPartID;
        }
    }

    partFound = parts.find(Sk8::BE::WRISTBAND);
    Sk8::BE::_CACPartID wristID = Sk8::BE::kInvalidPartID;
    if (partFound != parts.end())
    {
        wristID = partFound->second;
    }
    else
    {
        wristID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::WRISTBAND, mActivePlayer);
    }

    if (wristID != Sk8::BE::kInvalidPartID)
    {
        // The wristband goes into the list even when it was only installed, so it comes off with the arm part.
        parts[Sk8::BE::WRISTBAND] = wristID;

        const Sk8::BE::CACPart *armItem = NULL;
        partFound = parts.find(Sk8::BE::ARM);
        if (partFound != parts.end())
        {
            armItem = db->GetPart(partFound->second, Sk8::BE::ARM);
        }
        else
        {
            armItem = db->GetPart(Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::ARM, mActivePlayer), Sk8::BE::ARM);
        }

        if (armItem != NULL &&
            !armItem->SupportsWristItems())
        {
            parts[Sk8::BE::WRISTBAND] = Sk8::BE::kInvalidPartID;
        }
    }
}

/**
  \brief Puts the installed part of a slot back on the character (after a preview), with the slots it
         affects: a hat the hair, the hair the rostral (head), pants the legs and belt, a top the arms.
  \param slot  The slot; MAX_PARTSLOT: the current state's slot.
*/
// 0x8380DC30
void CaCManager::RevertToInstalledItem(Sk8::BE::PARTSLOT slot)
{
    eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator> affectedSlots;
    Sk8::BE::PARTSLOT slotID = slot;

    if (slotID == Sk8::BE::MAX_PARTSLOT)
    {
        slotID = GetPartSlotForState(mCurrentState);
    }

    affectedSlots.push_back(slotID);

    switch (slotID)
    {
        case Sk8::BE::HAT:
            affectedSlots.push_back(Sk8::BE::HAIR);
            break;

        case Sk8::BE::HAIR:
            affectedSlots.push_back(Sk8::BE::ROSTRAL);
            break;

        case Sk8::BE::BOTTOM:
            affectedSlots.push_back(Sk8::BE::LEG);
            affectedSlots.push_back(Sk8::BE::BELT);
            break;

        case Sk8::BE::OUTER_TORSO:
            affectedSlots.push_back(Sk8::BE::ARM);
            break;

        default:
            break;
    }

    ApplyPartsToCharacter(affectedSlots);
}

/**
  \brief Previews the selection ring's current part on the character (while a ring is active).
*/
// 0x8380DD88
void CaCManager::PreviewCurrentRingSelection()
{
    Sk8::BE::_CACPartID partID = Sk8::BE::kInvalidPartID;
    Sk8::BE::PARTSLOT slotID = Sk8::BE::MAX_PARTSLOT;

    eastl::vector<Sk8::BE::_CACPartID,eastl::allocator> partids;

    if (mSelectionRing.IsActive())
    {
        partID = mSelectionRing.GetCurrentSelection();
        slotID = mSelectionRing.GetCurrentRingSlot();
        PreviewItem(partID, slotID);
    }
}

/**
  \brief Puts a part on the character without installing it, with the parts installing it would change.
  \param partID  The part.
  \param slot    Its slot.
*/
// 0x8380DE60
void CaCManager::PreviewItem(const Sk8::BE::_CACPartID &partID, const Sk8::BE::PARTSLOT slot)
{
#line 673
    XCORE_ASSERT_MSG(slot != Sk8::BE::MAX_PARTSLOT, "CAC ERROR: PreviewCurrentRingSelection called for a CAC state that does not support part swapping? (Current state=%d, PARTSLOT=%d)\n", mCurrentState, slot);

    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> partsToInstall;
    Sk8::BE::CACBackEnd::GetInstallListForPart(partsToInstall, partID, slot, mActivePlayer);

    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator>::iterator iter = partsToInstall.begin();
    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator>::iterator installend = partsToInstall.end();
    bool hasValidParts = false;
    for (; iter != installend && !hasValidParts; ++iter)
    {
        hasValidParts = iter->second != Sk8::BE::kInvalidPartID;
    }

    // Only removals: add the installed wheels, so the character still gets a part to swap.
    if (!hasValidParts)
    {
        Sk8::BE::_CACPartID notAhackAtAll = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_WHEEL, mActivePlayer);
        partsToInstall.insert(eastl::make_pair(Sk8::BE::SKATE_WHEEL, notAhackAtAll));
    }

    ApplyPartsToCharacter(partsToInstall);
}

/**
  \brief Installs (buys) the selection ring's current part and puts it on the character; when the install
         fails, the slot's installed part goes back on.
  \return  Whether the part was installed.
*/
// 0x8380DFD8
bool CaCManager::AcceptCurrentRingSelection()
{
    bool installed = false;
    Sk8::BE::_CACPartID partID = Sk8::BE::kInvalidPartID;
    Sk8::BE::PARTSLOT slotID = Sk8::BE::MAX_PARTSLOT;

    eastl::vector<Sk8::BE::_CACPartID,eastl::allocator> parts;

    if (mSelectionRing.IsActive())
    {
        partID = mSelectionRing.GetCurrentSelection();
        slotID = mSelectionRing.GetCurrentRingSlot();
        eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator> affectedSlots;

#line 713
        XCORE_ASSERT_MSG(slotID != Sk8::BE::MAX_PARTSLOT, "CAC ERROR: AcceptCurrentRingSelection called for a CAC state that does not support part swapping? (Current state=%d, PARTSLOT=%d)\n", mCurrentState, slotID);

        installed = Sk8::BE::CACBackEnd::InstallPart(partID, true, mActivePlayer, &affectedSlots);
        if (installed)
        {
            ApplyPartsToCharacter(affectedSlots);
        }
        else
        {
            RevertToInstalledItem(slotID);
        }
    }

    return installed;
}

/**
  \brief Updates the characters and the selection rings while a CaC state is on, and purges the session
         once Shutdown's unloading is done.
  \param dT  Elapsed time.
*/
// 0x8380E160
void CaCManager::Update(unsigned int dT)
{
    if (mCurrentState > eCaCState_None && mCurrentState < eCaCState_MAX)
    {
        if (!mbActive)
        {
            mbActive = true;
        }
    }
    else
    {
        if (mbActive)
        {
            mbActive = false;
        }
    }

    if (mbActive)
    {
        for (int i = 0; i < Sk8::BE::MAX_PLAYERS; ++i)
        {
            mCharacters[i]->Update(dT);
        }

        mSelectionRing.Update(dT);

        if (mShuttingDown)
        {
            int i = 0;
            bool charsShutdown = true;
            while (i < Sk8::BE::MAX_PLAYERS && charsShutdown)
            {
                charsShutdown = charsShutdown && mCharacters[i]->IsShutdown();
                ++i;
            }

            mShuttingDown = !(charsShutdown && mSelectionRing.IsShutdown());

            if (!mShuttingDown)
            {
                mIdleAnimCountdown = CAC_NO_IDLE_COUNTDOWN;
                mCurrentState = eCaCState_None;
                Purge();
            }
        }
    }
}

/**
  \brief The title label of a category.
  \param category  The category.
  \return          Its localization ID.
*/
// 0x8380E358
unsigned int CaCManager::GetCategoryLabelLocalID(eCaCCategory category)
{
    return mCategoryLabels[category];
}

/**
  \brief The title label of a state (subcategory).
  \param subcategory  The state.
  \return             Its localization ID.
*/
// 0x8380E378
unsigned int CaCManager::GetSubcategoryLabelLocalID(eCaCState subcategory)
{
    return mProgressionMap[subcategory].labelID;
}

/**
  \brief The first and last state of a category.
  \param min     Receives the first state (eCaCState_None: the category has none).
  \param max     Receives the last state.
  \param curCat  The category.
*/
// 0x8380E3A0
void CaCManager::GetSubcategoryRange(eCaCState &min, eCaCState &max, eCaCCategory curCat)
{
    min = eCaCState_None;
    max = eCaCState_None;

    for (int i = 0; i < eCaCState_MAX; ++i)
    {
        if (mProgressionMap[i].category == curCat)
        {
            if (min == eCaCState_None)
            {
                min = mProgressionMap[i].state;
            }

            max = mProgressionMap[i].state;
        }
    }
}

/**
  \brief The selection ring's current part.
  \return  Its part ID.
*/
// 0x8380E460
Sk8::BE::_CACPartID CaCManager::GetCurrentRingItem() const
{
    return mSelectionRing.GetCurrentSelection();
}

/**
  \brief The part slot a CaC state edits.
  \param state  The state.
  \return       The slot; MAX_PARTSLOT for a state without part swapping.
*/
// 0x8380E498
Sk8::BE::PARTSLOT CaCManager::GetPartSlotForState(eCaCState state) const
{
    Sk8::BE::PARTSLOT slot = Sk8::BE::MAX_PARTSLOT;

    switch (state)
    {
        case eCaCState_OutfitDetailed_Bottom:
            slot = Sk8::BE::BOTTOM;
            break;

        case eCaCState_OutfitDetailed_TopOutside:
            slot = Sk8::BE::OUTER_TORSO;
            break;

        case eCaCState_OutfitDetailed_Hat:
            slot = Sk8::BE::HAT;
            break;

        case eCaCState_OutfitDetailed_Shoes:
            slot = Sk8::BE::FEET;
            break;

        case eCaCState_AccessoryDetailed_Belt:
            slot = Sk8::BE::BELT;
            break;

        case eCaCState_AccessoryDetailed_Glass:
            slot = Sk8::BE::GLASSES;
            break;

        case eCaCState_AccessoryDetailed_Wrist:
            slot = Sk8::BE::WRISTBAND;
            break;

        case eCaCState_BoardDetailed_Deck:
            slot = Sk8::BE::SKATE_DECK;
            break;

        case eCaCState_BoardDetailed_Truck:
            slot = Sk8::BE::SKATE_TRUCK;
            break;

        case eCaCState_BoardDetailed_Wheel:
            slot = Sk8::BE::SKATE_WHEEL;
            break;

        case eCaCState_HeadDetailed_HeadHair:
            slot = Sk8::BE::HAIR;
            break;

        default:
            slot = Sk8::BE::MAX_PARTSLOT;
            break;
    }

    return slot;
}

/**
  \brief Changes the colour of the current state's hair part (head or facial hair).
  \param colourIndex  The hair colour.
  \param install      true: install the coloured part; false: only preview it.
  \return             Whether the part changed.
*/
// 0x8380E5A8
bool CaCManager::ChangeHairItemColour(int colourIndex, bool install)
{
    Sk8::BE::PARTSLOT slot = GetPartSlotForState(mCurrentState);
    if (Sk8::BE::kbEnableAssetAttributeAsserts)
    {
#line 862
        XCORE_ASSERT_MSG(slot != Sk8::BE::MAX_PARTSLOT, "Request to change facial/head-hair colour during state (%d), not supported!\n", mCurrentState);
    }

    Sk8::BE::CACPartDB *partDB = &TheCACPartDB::Get();
    Sk8::BE::_CACPartID partid;
    if (slot == Sk8::BE::HAIR)
    {
        Sk8::BE::CACBackEnd::GetInstalledHairID(partid, mActivePlayer);
    }
    else
    {
        partid = Sk8::BE::CACBackEnd::GetInstalledPartID(slot, mActivePlayer);
    }

    Sk8::BE::_CACPartID newpartid = partid;

    if (partid != Sk8::BE::kInvalidPartID)
    {
        partDB->GetAlternateHairColourPartID(newpartid, partid, colourIndex);
        if (newpartid != Sk8::BE::kInvalidPartID)
        {
            if (install)
            {
                eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator> affectedSlots;
                Sk8::BE::CACBackEnd::InstallPart(newpartid, false, mActivePlayer, &affectedSlots);
                ApplyPartsToCharacter(affectedSlots);
            }
            else
            {
                eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> parts;
                Sk8::BE::CACBackEnd::GetInstallListForPart(parts, newpartid, slot, mActivePlayer);
                ApplyPartsToCharacter(parts);
            }
        }
        else
        {
#line 897
            XCORE_PRINT("FE", "Request for colour update on part (id:%u:%u) that has no colour index information associated with it or no colour index variant\n", partid.model(), partid.material());
        }
    }

    return partid != newpartid;
}

/**
  \brief Changes the skin colour: every installed part with a variant in that skin colour is swapped for it.
  \param colourIndex  The skin colour.
  \param install      true: install the colour and the parts; false: only preview them.
*/
// 0x8380E7F8
void CaCManager::ChangeSkinItemsColour(int colourIndex, bool install)
{
    if (install)
    {
        Sk8::BE::CACBackEnd::SetCharacterSkinColourIndex(colourIndex, mActivePlayer);
    }

    Sk8::BE::CACPartDB *partDB = &TheCACPartDB::Get();
    Sk8::BE::_CACPartID skinPartID = Sk8::BE::kInvalidPartID, altSkinPartID = Sk8::BE::kInvalidPartID;
    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> newparts;
    Sk8::BE::PARTSLOT curSlot = Sk8::BE::MAX_PARTSLOT;

    for (int i = 0; i < Sk8::BE::MAX_PARTSLOT; ++i)
    {
        curSlot = (Sk8::BE::PARTSLOT)i;
        skinPartID = Sk8::BE::CACBackEnd::GetInstalledPartID(curSlot, mActivePlayer);
        partDB->GetAlternateSkinColourPartID(altSkinPartID, skinPartID, colourIndex);
        if (skinPartID != altSkinPartID)
        {
            if (install)
            {
                Sk8::BE::CACBackEnd::InstallPart(altSkinPartID, false, mActivePlayer, NULL);
            }

            newparts.insert(eastl::make_pair(curSlot, altSkinPartID));
        }
    }

    if (!newparts.empty())
    {
        ApplyPartsToCharacter(newparts);
    }
}

/**
  \brief Previews a morph zone value on the active character.
  \param zone        The morph zone.
  \param morphValue  Its value.
*/
// 0x8380E9D0
void CaCManager::UpdateMorphValue(Sk8::BE::MORPH_ZONES zone, float morphValue)
{
    mCharacters[mActivePlayer]->UpdateMorphValue(zone, morphValue);
}

/**
  \brief Whether the CaC character animates: animation on, a CaC state on and not shutting down.
  \return  true when animating.
*/
// 0x8380EA20
bool CaCManager::AnimationEnabled() const
{
    return !mShuttingDown && kbAnimateCACCharacter && mCurrentState > eCaCState_None && mCurrentState < eCaCState_MAX;
}

/**
  \brief Records whether the player keeps the changes; when kept, saves the character recipe and sets the
         installed sponsor of each sponsor type from the installed board, wheel, truck and shoe parts.
  \param userSaidCommit  Whether the player chose to keep the changes.
*/
// 0x8380EAA8
void CaCManager::CommitChanges(bool userSaidCommit)
{
    mCommitable = userSaidCommit;

    if (mCommitable)
    {
        Schema::CharacterSchema *recipe = mCharacters[mActivePlayer]->GetRecipe();
        Sk8::BE::CACBackEnd::SerializeRecipe(recipe, mActivePlayer);
        Sk8::BE::ProfileBackEnd *profbe = (Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);

        Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();

        Sk8::BE::_CACPartID installedID = Sk8::BE::kInvalidPartID;
        Sk8::BE::ProfileBackEnd::eSponsorType st;

        for (int i = 0; i < Sk8::BE::ProfileBackEnd::eSponsorType_Total; ++i)
        {
            st = (Sk8::BE::ProfileBackEnd::eSponsorType)i;
            switch (st)
            {
                case Sk8::BE::ProfileBackEnd::eSponsorType_Board:
                    installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_DECK, Sk8::BE::PLAYER1);
                    break;

                case Sk8::BE::ProfileBackEnd::eSponsorType_Wheel:
                    installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_WHEEL, Sk8::BE::PLAYER1);
                    break;

                case Sk8::BE::ProfileBackEnd::eSponsorType_Truck:
                    installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_TRUCK, Sk8::BE::PLAYER1);
                    break;

                case Sk8::BE::ProfileBackEnd::eSponsorType_Shoe:
                    installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::FEET, Sk8::BE::PLAYER1);
                    break;
            }

            profbe->SetInstalledSponsor(st, db->GetSponsorID(installedID));
        }
    }
}

/**
  \brief Turns the selection ring to its next part.
  \param nextID  Receives the part.
*/
// 0x8380EC70
void CaCManager::RingNext(Sk8::BE::_CACPartID &nextID)
{
    mSelectionRing.RingNext(nextID);
}

/**
  \brief Turns the selection ring to its previous part.
  \param prevID  Receives the part.
*/
// 0x8380ECA8
void CaCManager::RingPrevious(Sk8::BE::_CACPartID &prevID)
{
    mSelectionRing.RingPrevious(prevID);
}

/**
  \brief Shows the selection ring of a slot.
  \param slot             The slot.
  \param manufacturer_id  The brand whose parts the ring shows.
*/
// 0x8380ECE0
void CaCManager::ShowRing(Sk8::BE::PARTSLOT slot, unsigned int manufacturer_id)
{
    mSelectionRing.Show(slot, manufacturer_id);
}

/**
  \brief Hides the selection ring.
*/
// 0x8380ED20
void CaCManager::HideRing()
{
    mSelectionRing.Hide();
}

/**
  \brief Takes a slot's part off the character (uninstalls it); the top is replaced by the default torso in
         the skin colour instead.
  \param slot  The slot.
*/
// 0x8380ED50
void CaCManager::RemoveItemFromCharacter(Sk8::BE::PARTSLOT slot)
{
    Sk8::BE::_CACPartID replacePartID = Sk8::BE::kInvalidPartID;

    eastl::map<enum Sk8::BE::PARTSLOT,Sk8::BE::_CACPartID,eastl::less<enum Sk8::BE::PARTSLOT>,eastl::allocator> removedparts;
    eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator> affectedSlots;

    if (slot == Sk8::BE::OUTER_TORSO)
    {
        Sk8::BE::CACPartDB *cacdb = &TheCACPartDB::Get();
        Sk8::BE::_CACPartID torso = cacdb->GetDefaultPartID(slot, Sk8::BE::CACBackEnd::IsCharacterMale(mActivePlayer));
        Sk8::BE::_CACPartID altTorso = Sk8::BE::kInvalidPartID;
        cacdb->GetAlternateSkinColourPartID(altTorso, torso, Sk8::BE::CACBackEnd::GetCharacterSkinColourIndex(mActivePlayer));
        Sk8::BE::CACBackEnd::InstallPart(altTorso, false, mActivePlayer, &affectedSlots);
    }
    else
    {
        Sk8::BE::CACBackEnd::UninstallPart(slot, mActivePlayer, &affectedSlots);
        affectedSlots.push_back(Sk8::BE::SKATE_DECK);
    }

    ApplyPartsToCharacter(affectedSlots);
}

/**
  \brief Asks the presentation to render the character into the CaC thumbnail (ReceiveSnapshotCompleteMessage
         gets the result).
*/
// 0x8380EED0
void CaCManager::TakeSnapshot()
{
    mbSnapshotProcessing = true;

    assman::cAssetID characterAssetId;
    mCharacters[mActivePlayer]->GetCharacterAssetID(characterAssetId);

    rw::math::vpu::Matrix44 mat;
    mat.SetIdentity();
    cMsgRenderCharacter smsg(characterAssetId, stdRecipe, mat, updateScreenshot);
    Sk8::Presentation::Get()->GetBroadcaster().SendMsg(smsg);
}

/**
  \brief Encodes the rendered snapshot as the character's JPEG thumbnail, then frees the snapshot and
         removes it from the asset registry.
  \param msg  The snapshot message.
*/
// 0x8380EF90
void CaCManager::ReceiveSnapshotCompleteMessage(const cMsgSnapshotComplete &msg)
{
    assman::cAssetID snapshotAssetID = msg.GetSnapshotAssetID();

    if (snapshotAssetID != assman::kNullAssetID)
    {
        JPEG::tImageData *snapshot = TheGameAssetManager::Get().GetRegistryObject<JPEG::tImageData>(snapshotAssetID);

        EA::Allocator::ICoreAllocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_CAC);

        JPEG::tImageBuffer buffer;
        if (JPEG::WriteJPEG(*snapshot, *allocator, CAC_THUMBNAIL_JPEG_QUALITY, buffer, true))
        {
            Sk8::BE::CACBackEnd::SetThumbnail(buffer, mActivePlayer);
        }

        // The pixels came from the CaC allocator; the image record is a plain new.
        allocator->Free(snapshot->data, 0);
        delete snapshot;
#line 1088
        XCORE_ASSERT(Sk8::TheGameAssetManager::Get().RemRegistryAsset(snapshotAssetID));
    }

    mbSnapshotProcessing = false;
}

/**
  \brief Whether the active player owns a part.
  \param nextID  The part.
  \return        CACBackEnd::IsPartOwned.
*/
// 0x8380F0D8
bool CaCManager::IsPartOwned(const Sk8::BE::_CACPartID &nextID) const
{
    return Sk8::BE::CACBackEnd::IsPartOwned(nextID, mActivePlayer);
}

/**
  \brief Whether the selection ring of the current state's slot and a brand is loaded.
  \param ringbrand  The brand.
  \return           CaCSelectionRingManager::RingReady.
*/
// 0x8380F110
bool CaCManager::IsRingLoaded(unsigned int ringbrand) const
{
    return mSelectionRing.RingReady(GetPartSlotForState(mCurrentState), ringbrand);
}

/**
  \brief The style and colour of the installed hair.
  \param hairStyle   Receives the style (eCACHeadHair_Bald without hair).
  \param hairColour  Receives the colour index (-1 without hair).
*/
// 0x8380F168
void CaCManager::GetCurrentHairAttributes(Sk8::BE::eCACHeadHair &hairStyle, int &hairColour) const
{
    hairStyle = Sk8::BE::eCACHeadHair_Bald;
    hairColour = -1;

    Sk8::BE::_CACPartID hairID;

    Sk8::BE::CACBackEnd::GetInstalledHairID(hairID, mActivePlayer);
    if (hairID != Sk8::BE::kInvalidPartID)
    {
        const Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();
        const Sk8::BE::CACPart *hair = db->GetPart(hairID);
        if (hair != NULL)
        {
            hairStyle = hair->GetHairStyle();
            hairColour = hair->GetHairColourIndex();
        }
    }
}

/**
  \brief The style and colour of the beard.
  \param beardStyle   Receives the style.
  \param beardColour  Receives the colour index.
*/
// 0x8380F228
void CaCManager::GetCurrentBeardAttributes(Sk8::BE::eCACBeard &beardStyle, int &beardColour) const
{
    Sk8::BE::CACBackEnd::GetCharacterBeardAttributes(beardStyle, beardColour, mActivePlayer);
}

/**
  \brief Changes the hair to a style and colour.
  \param hairstyle   The style; eCACHeadHair_Bald takes the hair off.
  \param haircolour  The colour index.
  \param install     true: install it; false: only preview it.
*/
// 0x8380F268
void CaCManager::ChangeCharacterHair(Sk8::BE::eCACHeadHair hairstyle, int haircolour, bool install)
{
    // rostralID and newRostralID are unused.
    Sk8::BE::_CACPartID rostralID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::ROSTRAL, mActivePlayer);
    Sk8::BE::_CACPartID newRostralID = Sk8::BE::kInvalidPartID;

    Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();
    Sk8::BE::_CACPartID hairID;
    db->GetHairModelByStyleAndColour(hairID, hairstyle, haircolour);

    if (install)
    {
        eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator> affectedSlots;
        if (hairstyle == Sk8::BE::eCACHeadHair_Bald)
        {
            Sk8::BE::CACBackEnd::UninstallPart(Sk8::BE::HAIR, mActivePlayer, &affectedSlots);
        }
        else
        {
            Sk8::BE::CACBackEnd::InstallPart(hairID, false, mActivePlayer, &affectedSlots);
        }

        ApplyPartsToCharacter(affectedSlots);
    }
    else
    {
        PreviewItem(hairID, Sk8::BE::HAIR);
    }
}

/**
  \brief Changes the beard to a style and colour: the beard is a variant of the rostral (head) part.
  \param beardstyle   The style.
  \param beardcolour  The colour index.
  \param install      true: install it; false: only preview it.
*/
// 0x8380F390
void CaCManager::ChangeCharacterBeard(Sk8::BE::eCACBeard beardstyle, int beardcolour, bool install)
{
    Sk8::BE::_CACPartID rostralID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::ROSTRAL, mActivePlayer);
    Sk8::BE::_CACPartID newRostralID = Sk8::BE::kInvalidPartID;

    Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();
    db->GetAlternateRostralByBeard(newRostralID, rostralID, beardstyle, beardcolour);

    if (install)
    {
        eastl::vector<enum Sk8::BE::PARTSLOT,eastl::allocator> affectedSlots;
        Sk8::BE::CACBackEnd::InstallPart(newRostralID, false, mActivePlayer, &affectedSlots);
        ApplyPartsToCharacter(affectedSlots);
    }
    else
    {
        PreviewItem(newRostralID, Sk8::BE::ROSTRAL);
    }
}

/**
  \brief Turns the active character (once loaded).
  \param rotateby  The angle in radians.
*/
// 0x8380F490
void CaCManager::RotateCharacterByRadians(float rotateby)
{
    if (IsLoaded())
    {
        mCharacters[mActivePlayer]->RotateCharacter(rotateby);
    }
}

/**
  \brief Whether the player has a sponsor of a type and wears its part.
  \param sponsorType  The sponsor type (board, shoe, truck, wheel).
  \return             kSponsorshipNone, kSponsorshipSponsored, or kSponsorshipWearsSponsor when the installed
                      part of that type is the sponsor's.
*/
// 0x8380F4E8
int CaCManager::GetSponsorshipStatus(Sk8::BE::ProfileBackEnd::eSponsorType sponsorType) const
{
    int status = kSponsorshipNone;
    const Sk8::BE::ProfileBackEnd *profileBackEnd = (const Sk8::BE::ProfileBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE);
    const char *sponsor = profileBackEnd->GetSponsor(sponsorType);

    if (sponsor != NULL && *sponsor != '\0')
    {
        status = kSponsorshipSponsored;

        Sk8::BE::_CACPartID installedID = Sk8::BE::kInvalidPartID;

        switch (sponsorType)
        {
            case Sk8::BE::ProfileBackEnd::eSponsorType_Board:
                installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_DECK, Sk8::BE::PLAYER1);
                break;

            case Sk8::BE::ProfileBackEnd::eSponsorType_Wheel:
                installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_WHEEL, Sk8::BE::PLAYER1);
                break;

            case Sk8::BE::ProfileBackEnd::eSponsorType_Truck:
                installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::SKATE_TRUCK, Sk8::BE::PLAYER1);
                break;

            case Sk8::BE::ProfileBackEnd::eSponsorType_Shoe:
                installedID = Sk8::BE::CACBackEnd::GetInstalledPartID(Sk8::BE::FEET, Sk8::BE::PLAYER1);
                break;
        }

        if (installedID != Sk8::BE::kInvalidPartID)
        {
            const Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();
            const char *sponsorOfPart = db->GetSponsorID(installedID);
            if (sponsorOfPart != NULL && rw::core::stdc::StringCompare(sponsor, sponsorOfPart) == 0)
            {
                status = kSponsorshipWearsSponsor;
            }
        }
    }

    return status;
}

/**
  \brief Picks the skate shop whose parts the rings show from where the player came from.
  \param fromFlow  Where the player came from.
*/
// 0x8380F6A8
void CaCManager::SetFromFlow(eCACFlowCommands fromFlow)
{
    switch (fromFlow)
    {
        case eCACFlowCommands_FromSkateshop:
        {
            Sk8::BE::FEBackEnd *feBackEnd = (Sk8::BE::FEBackEnd *)Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE);
            switch (feBackEnd->GetSkateShopType())
            {
                case Sk8::BE::eFESkateShopTypes_Adidas:
                    mSkateShop = Sk8::BE::eCACSkateShopTypes_Adidas;
                    break;

                case Sk8::BE::eFESkateShopTypes_Street:
                    mSkateShop = Sk8::BE::eCACSkateShopTypes_Street;
                    break;

                case Sk8::BE::eFESkateShopTypes_Punk:
                    mSkateShop = Sk8::BE::eCACSkateShopTypes_Punk;
                    break;

                default:
#line 1257
                    XCORE_PRINT("FE", "****** WARNING ******** Skate shop type we are coming from has NOT been specified in the backend. Putting 'skateshop ALL' as the skateshop.\n");
                    mSkateShop = Sk8::BE::eCACSkateShopTypes_All;
                    break;
            }

            break;
        }

        case eCACFlowCommands_FromBackpackAccessories:
        case eCACFlowCommands_FromBackpackOutfit:
        case eCACFlowCommands_FromBackpackSkateboard:
            mSkateShop = Sk8::BE::eCACSkateShopTypes_Backpack;
            break;

        case eCACFlowCommands_InitialCAC:
            mSkateShop = Sk8::BE::eCACSkateShopTypes_InitialCAC;
            break;

        default:
#line 1272
            XCORE_PRINT("FE", "****** WARNING ******** Skate shop flowtype we are coming from has NOT been specified in the backend. Putting 'skateshop ALL' as the skateshop.\n");
            mSkateShop = Sk8::BE::eCACSkateShopTypes_All;
            break;
    }
}

/**
  \brief How many parts a state's ring would show in a skate shop.
  \param state      The state.
  \param skateshop  The skate shop; eCACSkateShopTypes_Backpack: the owned parts.
  \return           The number of parts shown; 0 for a state without part swapping.
*/
// 0x8380F820
int CaCManager::GetAvailableItemsCount(eCaCState state, Sk8::BE::eCACSkateShopTypes skateshop) const
{
    int count = 0;

    Sk8::BE::PARTSLOT slot = GetPartSlotForState(state);
    if (slot < Sk8::BE::MAX_PARTSLOT)
    {
        const Sk8::BE::CACPartDB *db = &TheCACPartDB::Get();
        xcore::xvector<Sk8::BE::CACPart const *,9,0> parts;
        switch (skateshop)
        {
            case Sk8::BE::eCACSkateShopTypes_Backpack:
            {
                eastl::vector<Sk8::BE::_CACPartID,eastl::allocator> partids;
                Sk8::BE::CACBackEnd::GetOwnedPartList(partids, slot, true, mActivePlayer);
                db->ConvertToPartRefList(parts, partids);
                break;
            }

            default:
                db->GetParts(parts, slot, 0u);
                break;
        }

        db->FilterPartsForDisplay(parts, skateshop);
        count = parts.size();
    }

    return count;
}

} // namespace FE
} // namespace Sk8
