// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::CSTATEMGR_TrafficCar: the audio state manager of the traffic vehicles around the listener.

#ifndef AUDIO_STATEMANAGER_STATEMGR_TRAFFICCAR_HPP
#define AUDIO_STATEMANAGER_STATEMGR_TRAFFICCAR_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"
#include "presentation/PresentationObjects.h"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;

/// Hands out the traffic car audio states (one per vehicle the presentation layer reports near the
/// listener) and limits how many whoosh sounds play at once.
class CSTATEMGR_TrafficCar : public CSTATEMGR_Base
{
protected:
    static CSTATEMGR_Base::StateInfo s_StateInfo;
private:
    int mNumVehiclesAround;
    int mNumWhooshes;
    float mLoadBuffer;

public:
    virtual CSTATEMGR_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateManName() const;

    // 0x828C1420
    static CSTATEMGR_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATEMGR_TrafficCar::s_StateInfo;
    }

    static CSTATEMGR_Base *CreateStateMan(unsigned int allocator);

    CSTATEMGR_TrafficCar();

    virtual ~CSTATEMGR_TrafficCar();

    virtual void EnterGamePlay();

    virtual void UpdateParams(float t);

    virtual CSTATE_Base *GetFreeState(void *ObjectPtr);

    const Sk8::AudioPresentation::VehicleData *FindVehicleByID(unsigned int vehicleID);

    // 0x8290D2D0
    bool CanPlayWhoosh()
    {
        return mNumWhooshes < 2;
    }

    // 0x8290D2F8
    void WhooshPlayed()
    {
        ++mNumWhooshes;
    }

    // 0x8290D310
    void WhooshDestroyed()
    {
        --mNumWhooshes;
    }

private:
    void DebugDisplayTrafficConnections();
};

extern bool DEBUG_TRAFFIC_CAR_CONNECTIONS;

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_TRAFFICCAR_HPP
