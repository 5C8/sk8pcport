// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_TransitMap: back-end state of the train station transit map.

#ifndef BE_BESTATES_TRAINSTATION_BESTATE_TRANSITMAP_H
#define BE_BESTATES_TRAINSTATION_BESTATE_TRANSITMAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "be/bestates/bestate_manager.h"

namespace Sk8 {

/// Back-end state of the transit map shown at a train station: the player picks one of the
/// kNumTrainStations stations with the stick (eTransitMapInput directions) and is teleported there
/// (mTeleportDestination / mTeleportLocation).
class BackEndState_TransitMap : public BackEndState
{
public:
    enum eTransitMapInput
    {
        eTransitMapInput_Up = 0,
        eTransitMapInput_UpRight = 1,
        eTransitMapInput_Right = 2,
        eTransitMapInput_DownRight = 3,
        eTransitMapInput_Down = 4,
        eTransitMapInput_DownLeft = 5,
        eTransitMapInput_Left = 6,
        eTransitMapInput_UpLeft = 7,
        eTransitMapInput_Total = 8,
        eTransitMapInput_None = 9,
    };

    static const int kNumTrainStations = 9;
private:
    static eastl::basic_string<char,eastl::allocator> mTeleportLocation;
    static FE::eSk8HUDTrainStationType mTeleportDestination;
    bool mInputReady;
    int mPreviousInput;
    BackEndState_TransitMap::eTransitMapInput mInput;
    unsigned int mInputTimer;

public:
    // 0x838EBD80
    BackEndState_TransitMap()
    {
    }

    // 0x838EBE30
    virtual ~BackEndState_TransitMap()
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    // 0x838EBDC0
    virtual void OnOutroDone()
    {
        SingletonHolder<StateManagerBackEnd,DynamicMemorySingletonTypeTraits<StateManagerBackEnd>>::Instance().UnlockInput();
    }

    virtual void OnUpdate(unsigned int dT);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    int GetCurrentStation();

    int GetNumStations();

    const char *GetStationName(int index);

    const char *GetStationDescription(int index);

    const char *GetStationDistrict(int index);

    void SkateIntoStation();

    static void PopupCallback(int popupid, int index, void *pObject);

private:
    int TrainStationTypeToIndex(FE::eSk8HUDTrainStationType type);

    FE::eSk8HUDTrainStationType IndexToTrainStationType(int index);

    unsigned __int64 GetStationKey(int index);
};

} // namespace Sk8

#endif // BE_BESTATES_TRAINSTATION_BESTATE_TRANSITMAP_H
