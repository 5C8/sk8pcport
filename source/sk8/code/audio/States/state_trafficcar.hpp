// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The audio state of a traffic car.

#ifndef AUDIO_STATES_STATE_TRAFFICCAR_HPP
#define AUDIO_STATES_STATE_TRAFFICCAR_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "state_base.hpp"

namespace Sk8 {
namespace Audio {

/// Audio state attached to a traffic car; keeps the car's traffic state id.
class CSTATE_TrafficCar : public CSTATE_Base
{
protected:
    static CSTATE_Base::StateInfo s_StateInfo;
private:
    unsigned int mTrafficCarStateID;

public:
    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_TrafficCar::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    CSTATE_TrafficCar();

    virtual ~CSTATE_TrafficCar();

    virtual void UpdateParams(float t);

    virtual void Attach(void *pAttachment);

    virtual bool Detach();

    void SetTrafficCarStateID(unsigned int stateID);

    unsigned int GetTrafficCarStateID()
    {
        return mTrafficCarStateID;
    }
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_TRAFFICCAR_HPP
