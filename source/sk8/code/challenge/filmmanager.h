// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Challenge::cFilmManager: keeps the list of the film challenges the player can start.

#ifndef CHALLENGE_FILMMANAGER_H
#define CHALLENGE_FILMMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_vector.h"
#include "EASTL/string.h"
#include "eventsys/runtime/hermes.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace Challenge {
namespace ActivityUtils {

class IActivityController;

} // namespace ActivityUtils
} // namespace Challenge
} // namespace Sk8

class cMsgWorldPainter_KeyChange;

namespace Sk8 {
namespace Challenge {

/// Manager of the film challenges (the activities in which the player films tricks). Init takes the level's film
/// activities (AllFilmActivities); ReevaluateFilmActivties and ResetFilmChallengeList rebuild which of them are
/// available (FilmActivitiesPassedPrereq, AvailableFilmChallengeKeys) and are redone when the world painter key
/// changes (WorldPainterKeyChangeMessageHandler). GetFilmChallenge, GetFilmChallengeName and StartFilmChallenge take an
/// index into the available ones. CanStartFilmChallenge needs single player mode and an available film challenge;
/// CanStartAntiHeroFilmChallenge also needs the skater to be in a no skate zone (IsInNoSkateZone, kept up to date from
/// the security messages).
class cFilmManager
{
    Hermes::SmartHandle WorldPainterMessageHandler;
    bool IsInNoSkateZone;
    ActivityUtils::IActivityController &ActivityController;
    eastl::vector<unsigned __int64,eastl::allocator> AvailableFilmChallengeKeys;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> AllFilmActivities;
    eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> FilmActivitiesPassedPrereq;

public:
    cFilmManager(ActivityUtils::IActivityController &activityController);

    virtual ~cFilmManager();

    void Init(const eastl::fixed_vector<ChallengeRuntime::cActivity *,128,1,eastl::allocator> &filmVector);

    void DeInit();

    bool CanStartFilmChallenge();

    bool CanStartAntiHeroFilmChallenge();

    unsigned int ResetFilmChallengeList();

    unsigned __int64 GetFilmChallenge(unsigned int index);

    void GetFilmChallengeName(eastl::basic_string<char,eastl::allocator> &name, unsigned int index);

    void StartFilmChallenge(unsigned int index);

    bool SkaterIsInNoSkateZone();

    void Update();

    void ReevaluateFilmActivties();

private:
    void WorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg);
};

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_FILMMANAGER_H
