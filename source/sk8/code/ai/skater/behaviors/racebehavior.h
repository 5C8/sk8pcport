// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The AI race behavior.

#ifndef AI_SKATER_BEHAVIORS_RACEBEHAVIOR_H
#define AI_SKATER_BEHAVIORS_RACEBEHAVIOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ai/aipaths/aipathfilter.h"
#include "ai/skater/behavior.h"

namespace Sk8 {
namespace AI {

class AIController;

} // namespace AI

namespace AIPath {

class AIPathID;

} // namespace AIPath

namespace AI {

/// The AI behavior that races a skater along an AI path (start line, racing, ended; single or lap race).
class RaceBehavior : public Behavior
{
public:
    enum RaceState
    {
        eRaceState_StartLine = 0,
        eRaceState_Racing = 1,
        eRaceState_Ended = 2,
        eRaceState_Invalid = 3,
    };

private:
    Sk8::AIPath::SingleFilter mSingleFilter;
    const Sk8::AIPath::IFilter *mCurrentFilter;
    bool mLapRace;
    RaceBehavior::RaceState mRaceState;
    static AIProcessID mAIProcessID;

public:
    // 0x82819F50
    virtual const char *GetName()
    {
        return "Race";
    }

    void SetPathID(const Sk8::AIPath::AIPathID &id);

    void SetFilter(const Sk8::AIPath::IFilter *filter);

    // 0x827F9AE0
    void SetLapRace(const bool lapRace)
    {
        mLapRace = lapRace;
    }

    void SetRaceState(const RaceBehavior::RaceState state);

protected:
    virtual void OnBegin();

    virtual void OnEnd();

    virtual bool OnUpdate(const float dT);

private:
    // Created only by AIController::SetBehavior (the constructor is private in the binary, ??0...@AAA@);
    // the friend declaration is not in the PDB.
    friend class AIController;
    RaceBehavior(AIController *controller);

    void SetupStartLineState();

    void SetupRacingState();

    void SetupRaceEndedState();

    void UpdateRacing();

public:
    // 0x82819F60
    virtual AIProcessID GetID() const
    {
        return mAIProcessID;
    }

    static AIProcessID GetIDStatic();
};

} // namespace AI
} // namespace Sk8

#endif // AI_SKATER_BEHAVIORS_RACEBEHAVIOR_H
