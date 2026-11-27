// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_TransitMap: back end state of the train station transit map (pick a station, teleport there).

#include "bestate_transitmap.h"

#include "be/be_stats.h"
#include "be/bestates/main/bestate_loading.h"
#include "be/missions/be_missionmanager.h"
#include "fe/fe.h"
#include "generated/attribsys/classes/challenges.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"
#include "scaffold/attrib/attribsysutils.h"

/// Class key of the Attrib challenges class (the binary loads the constant, not challenges::ClassKey()).
#define TRANSITMAP_CHALLENGES_CLASS_KEY 0x8876E0B556740E36ull

enum
{
    kTransitMapDirectionDelay = 50,     ///< Timer units a single direction is held before it counts (no diagonal came).
    kTransitMapPopup_Yes = 1            ///< Confirm button of the "travel to this station?" popup.
};

namespace Sk8 {

#line 9
FE::eSk8HUDTrainStationType BackEndState_TransitMap::mTeleportDestination = FE::eSk8HUDTrainStationType_Unknown;
eastl::basic_string<char,eastl::allocator> BackEndState_TransitMap::mTeleportLocation("");

/// Clears the chosen location and input state and opens the transit map screen.
// 0x838D5D58
void BackEndState_TransitMap::OnEnter()
{
    mTeleportLocation = "";
    mInputReady = false;
    mInput = eTransitMapInput_None;
    mPreviousInput = FE::eAptInput_Count;
    mInputTimer = 0;

    OpenScreen(FE::eSk8FEScreenState_TransitMap, NULL);
}
/// Closes the screen and locks input until its outro is done (OnOutroDone unlocks it).
// 0x838D5DE0
void BackEndState_TransitMap::OnLeave()
{
    CloseScreen(false);
    TheBackEndStateManager::Instance().LockInput();
}
// 0x838D5E28
void BackEndState_TransitMap::OnUpdate(unsigned int dT)
{
    if (mInput != eTransitMapInput_None)
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
        fe.SetScreenState(mScreenId, mInput);
        mInput = eTransitMapInput_None;
        mPreviousInput = FE::eAptInput_Count;
        mInputTimer = 0;
    }
    else
    {
        FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();

        // A direction is pressed and no second direction (diagonal) came yet.
        if (mPreviousInput == FE::eAptInput_AptUp || mPreviousInput == FE::eAptInput_AptDown || mPreviousInput == FE::eAptInput_AptLeft || mPreviousInput == FE::eAptInput_AptRight)
        {
            mInputTimer += dT;
            if (mInputTimer > kTransitMapDirectionDelay)
            {
                switch (mPreviousInput)
                {
                case FE::eAptInput_AptUp:
                    fe.SetScreenState(mScreenId, eTransitMapInput_Up);
                    break;

                case FE::eAptInput_AptDown:
                    fe.SetScreenState(mScreenId, eTransitMapInput_Down);
                    break;

                case FE::eAptInput_AptLeft:
                    fe.SetScreenState(mScreenId, eTransitMapInput_Left);
                    break;

                case FE::eAptInput_AptRight:
                    fe.SetScreenState(mScreenId, eTransitMapInput_Right);
                    break;
                }

                mInput = eTransitMapInput_None;
                mPreviousInput = FE::eAptInput_Count;
                mInputTimer = 0;
            }
        }
    }
}


/// Previous leaves the map. The first direction pressed is remembered; a second one makes a diagonal
/// and releasing the first alone makes the straight direction (shown by OnUpdate).
/// \return Always false (input not consumed).
// 0x838D5FE8
bool BackEndState_TransitMap::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        TheBackEndStateManager::Instance().PopState();
    }

    if (mPreviousInput == FE::eAptInput_Count)
    {
        // No direction held yet: remember the first one.
        if (keycode == FE::eAptInput_AptUp || keycode == FE::eAptInput_AptDown || keycode == FE::eAptInput_AptLeft || keycode == FE::eAptInput_AptRight)
        {
            mPreviousInput = keycode;
            mInputTimer = 0;
        }
    }
    else if (mPreviousInput == FE::eAptInput_AptUp)
    {
        if (keycode == FE::eAptInput_AptLeft) mInput = eTransitMapInput_UpLeft;
        if (keycode == FE::eAptInput_AptRight) mInput = eTransitMapInput_UpRight;
        if (keycode == FE::eAptInput_AptUpReleased) mInput = eTransitMapInput_Up;
    }
    else if (mPreviousInput == FE::eAptInput_AptDown)
    {
        if (keycode == FE::eAptInput_AptLeft) mInput = eTransitMapInput_DownLeft;
        if (keycode == FE::eAptInput_AptRight) mInput = eTransitMapInput_DownRight;
        if (keycode == FE::eAptInput_AptDownReleased) mInput = eTransitMapInput_Down;
    }
    else if (mPreviousInput == FE::eAptInput_AptLeft)
    {
        if (keycode == FE::eAptInput_AptUp) mInput = eTransitMapInput_UpLeft;
        if (keycode == FE::eAptInput_AptDown) mInput = eTransitMapInput_DownLeft;
        if (keycode == FE::eAptInput_AptLeftReleased) mInput = eTransitMapInput_Left;
    }
    else if (mPreviousInput == FE::eAptInput_AptRight)
    {
        if (keycode == FE::eAptInput_AptUp) mInput = eTransitMapInput_UpRight;
        if (keycode == FE::eAptInput_AptDown) mInput = eTransitMapInput_DownRight;
        if (keycode == FE::eAptInput_AptRightReleased) mInput = eTransitMapInput_Right;
    }

    return false;
}







/// A station was picked: remembers it and its teleport location and asks for confirmation.
/// \param index  Station index (0 .. kNumTrainStations - 1).
// 0x838D61F8
void BackEndState_TransitMap::OnMenuSelect(int menuId, int index, const char *pItemText)
{


    XCORE_ASSERT(index < kNumTrainStations);

    mTeleportDestination = IndexToTrainStationType(index);

    unsigned __int64 key = GetStationKey(index);
    Attrib::Gen::challenges activity(key, 0);

    mTeleportLocation = activity.TrainStationTeleportLocation().LocationName;

    const char *name = GetStationName(index);

    char descBuffer[512];
    unsigned int hash = EA::Localizer::LocalizerManager::StringHash("ID_TRANSITMAP_POPUP_MESSAGE");
    int length = EA::Localizer::LocalizerManager::FormatString(descBuffer, hash, name);


    XCORE_ASSERT(length < 512);

    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.OpenPopup(FE::eSk8FEPopup_Transit_ConfirmNewTrainStation, descBuffer, PopupCallback, NULL);
}


// 0x838D6328
void BackEndState_TransitMap::PopupCallback(int popupid, int index, void *pObject)
{
    XCORE_ASSERT(mTeleportLocation.c_str());

    if (index == kTransitMapPopup_Yes)
    {
        TheBackEndStateManager::Instance().PopState();

        BackEndState_LoadingQuick *loadQuick = (BackEndState_LoadingQuick *)TheBackEndStateManager::Instance().GetBackEndState(FE::eSk8HUDState_LoadingQuick);
        loadQuick->SetTeleportAudioType(BackEndState_LoadingQuick::eTeleportAudio_Train);
        SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToLocation(mTeleportLocation.c_str()));

        BE::StatsBackEnd *statsBackEnd = (BE::StatsBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS);
        statsBackEnd->UpdateStats(BE::StatsBackEnd::eStatistic_Public_Transport_Number_of_times_used, 1.0f, false);
    }
    else
    {
        mTeleportDestination = FE::eSk8HUDTrainStationType_Unknown;
    }
}







/// The station to highlight: the one picked last, else the one of the active (train station) mission.
/// \return Station index.
// 0x838D6480
int BackEndState_TransitMap::GetCurrentStation()
{
    if (mTeleportDestination != FE::eSk8HUDTrainStationType_Unknown)
        return TrainStationTypeToIndex(mTeleportDestination);

    Attrib::Gen::challenges activity(BE::MissionBackEndManager::GetActiveMissionKey(), 0);
    FE::eSk8HUDTrainStationType stationType = (FE::eSk8HUDTrainStationType)activity.TrainStationType();

    return TrainStationTypeToIndex(stationType);
}




// 0x838D6510
int BackEndState_TransitMap::GetNumStations()
{
    return kNumTrainStations;
}


/// Title of a station's challenge record, or "#UNKNOWN STATION".
// 0x838D6520
const char *BackEndState_TransitMap::GetStationName(int index)
{
    unsigned __int64 key = GetStationKey(index);
    Attrib::Gen::challenges activity(key, 0);
    if (activity.Title())
    {
        return activity.Title();
    }
    else
    {
        return "#UNKNOWN STATION";
    }
}



/// Description of a station's challenge record, or "#UNKNOWN DESCRIPTION".
// 0x838D65C0
const char *BackEndState_TransitMap::GetStationDescription(int index)
{
    unsigned __int64 key = GetStationKey(index);
    Attrib::Gen::challenges activity(key, 0);
    if (activity.Description())
    {
        return activity.Description();
    }
    else
    {
        return "#UNKNOWN DESCRIPTION";
    }
}


/// Localizer label of the district a station is in.
// 0x838D6660
const char *BackEndState_TransitMap::GetStationDistrict(int index)
{
    FE::eSk8HUDTrainStationType stationType = IndexToTrainStationType(index);
    switch (stationType)
    {
    case FE::eSk8HUDTrainStationType_Dist_Financial_Upper:
    case FE::eSk8HUDTrainStationType_Dist_Financial_Lower:
        return "ID_DISTRICT_FINANCIAL";
    case FE::eSk8HUDTrainStationType_Dist_Urban_Res_Upper:
    case FE::eSk8HUDTrainStationType_Dist_Urban_Res_Lower:
        return "ID_DISTRICT_URBAN";
    case FE::eSk8HUDTrainStationType_Dist_Suburbs_Upper:
    case FE::eSk8HUDTrainStationType_Dist_Suburbs_Middle:
    case FE::eSk8HUDTrainStationType_Dist_Suburbs_Lower:
        return "ID_DISTRICT_SUBURBS";
    case FE::eSk8HUDTrainStationType_Dist_Oldtown_Upper:
    case FE::eSk8HUDTrainStationType_Dist_Oldtown_Middle:
    case FE::eSk8HUDTrainStationType_Dist_Oldtown_Lower:
        return "ID_DISTRICT_OLDTOWN";
    case FE::eSk8HUDTrainStationType_Dist_Industrial:
        return "ID_DISTRICT_INDUSTRY";
    }
    return "#UNKNOWN DISTRICT";
}
























/// Finds the challenges record (train_stations collection) of a station.
/// \param index  Station index (0 .. kNumTrainStations - 1).
/// \return The record's collection key, 0 if none has the station's type.
// 0x838D6738
unsigned __int64 BackEndState_TransitMap::GetStationKey(int index)
{
    XCORE_ASSERT(index < kNumTrainStations);

    FE::eSk8HUDTrainStationType stationType = IndexToTrainStationType(index);

    eastl::vector<unsigned __int64> trainStationKeys;
    AttribSysUtils::GetLeafCollections(TRANSITMAP_CHALLENGES_CLASS_KEY, Attrib::StringToKey("train_stations"), trainStationKeys);
    for (eastl::vector<unsigned __int64>::iterator iter = trainStationKeys.begin(); iter != trainStationKeys.end(); ++iter)
    {
        unsigned __int64 key = *iter;
        Attrib::Gen::challenges activity(key, 0);

        if (activity.TrainStationType() == stationType)
        {
            return key;
        }
    }

    return 0;
}



/// Map position (index) of a station type.
/// Both Urban residential stations give index 3 (IndexToTrainStationType(3) is the lower one); Industrial and
/// unknown types give 0.
// 0x838D6890
int BackEndState_TransitMap::TrainStationTypeToIndex(FE::eSk8HUDTrainStationType type)
{
    switch (type)
    {
    case FE::eSk8HUDTrainStationType_Dist_Financial_Upper:
        return 8;
    case FE::eSk8HUDTrainStationType_Dist_Financial_Lower:
        return 7;
    case FE::eSk8HUDTrainStationType_Dist_Urban_Res_Upper:
        return 3;
    case FE::eSk8HUDTrainStationType_Dist_Urban_Res_Lower:
        return 3;
    case FE::eSk8HUDTrainStationType_Dist_Suburbs_Upper:
        return 0;
    case FE::eSk8HUDTrainStationType_Dist_Suburbs_Middle:
        return 1;
    case FE::eSk8HUDTrainStationType_Dist_Suburbs_Lower:
        return 2;
    case FE::eSk8HUDTrainStationType_Dist_Oldtown_Upper:
        return 4;
    case FE::eSk8HUDTrainStationType_Dist_Oldtown_Middle:
        return 5;
    case FE::eSk8HUDTrainStationType_Dist_Oldtown_Lower:
        return 6;
    }

    return 0;
}




/// Station type at a map position (inverse of TrainStationTypeToIndex).
// 0x838D6948
FE::eSk8HUDTrainStationType BackEndState_TransitMap::IndexToTrainStationType(int index)
{
    switch (index)
    {
    case 0:
        return FE::eSk8HUDTrainStationType_Dist_Suburbs_Upper;
    case 1:
        return FE::eSk8HUDTrainStationType_Dist_Suburbs_Middle;
    case 2:
        return FE::eSk8HUDTrainStationType_Dist_Suburbs_Lower;
    case 3:
        return FE::eSk8HUDTrainStationType_Dist_Urban_Res_Lower;
    case 4:
        return FE::eSk8HUDTrainStationType_Dist_Oldtown_Upper;
    case 5:
        return FE::eSk8HUDTrainStationType_Dist_Oldtown_Middle;
    case 6:
        return FE::eSk8HUDTrainStationType_Dist_Oldtown_Lower;
    case 7:
        return FE::eSk8HUDTrainStationType_Dist_Financial_Lower;
    case 8:
        return FE::eSk8HUDTrainStationType_Dist_Financial_Upper;
    }

    return FE::eSk8HUDTrainStationType_Unknown;
}
/// The player skated into a station: no destination picked yet.
// 0x838D69F8
void BackEndState_TransitMap::SkateIntoStation()
{
    mTeleportDestination = FE::eSk8HUDTrainStationType_Unknown;
}

} // namespace Sk8
