// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Online challenges: lookup of the challenges by type and world file, and the network event listener.

#ifndef CHALLENGE_ONLINE_CHALLENGEONLINEMANAGER_H
#define CHALLENGE_ONLINE_CHALLENGEONLINEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challenge/challengestatus.h"
#include "EASTL/string.h"
#include "EASTL/vector.h"
#include "net/netinterfaces.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Net {

class OutputEvent;

} // namespace Net

namespace Challenge {

/// Manages the challenges of online play: listens to the network events and messages, and finds
/// the online challenges of a type or a world file in the attribute database.
class ChallengeOnlineManager : private Sk8::Net::IEventListener
{
public:
    ChallengeOnlineManager();

    // 0x829B2000
    virtual ~ChallengeOnlineManager()
    {
    }

    // 0x829BEAE0
    static bool GetIsOnlineMode()
    {
        return SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > >::Get().IsNetworkGame();
    }

    static const int GetOnlineChallengesByType(eChallengeTypes challengeType, eastl::vector<unsigned __int64,eastl::allocator> &challengeKeys);

    static const int FilterChallengesByWorldFile(eastl::vector<unsigned __int64,eastl::allocator> &challengesKeys, const char *worldFile);

    static const int GetLocalPlayerIndex();

    static const bool GetIsRaceTypeChallege(eChallengeTypes);

    void Init();

    void DeInit();

    void Update();

protected:
    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &message, __int64 srcId);
};

/// eastl::find_if predicate: matches a location name against the one it was made with.
struct FindLocation
{
private:
    const char *mLocation;

public:
    FindLocation(const char *location);

    bool operator()(const eastl::basic_string<char,eastl::allocator> *loc) const;
};

const bool GetIsRaceTypeChallege(eChallengeTypes challengeType);

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_ONLINE_CHALLENGEONLINEMANAGER_H
