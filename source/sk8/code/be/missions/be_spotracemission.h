// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::SpotRaceMissionBackEnd: back end (objective and race HUD texts) of the spot race missions.

#ifndef BE_MISSIONS_BE_SPOTRACEMISSION_H
#define BE_MISSIONS_BE_SPOTRACEMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Back end of the spot race missions (608 bytes): the trick type and the score to beat (and the previous ones, for the old
/// objective title) and the split time update counter; it overrides the leaderboard and race HUD texts and formats times
/// with LocalizeTime.
class SpotRaceMissionBackEnd : public BaseMissionBackEnd
{
    int mSplitTimeUpdateCount;
    static const int kUpdateCycles;
    Sk8::Score::ETrickType mTrickType;
    int mScoreToBeat;
    Sk8::Score::ETrickType mOldTrickType;
    int mOldScoreToBeat;

public:
    SpotRaceMissionBackEnd();

    virtual ~SpotRaceMissionBackEnd();

    virtual void GrabDataFromDatabase();

    virtual void GrabUpdatingDataFromDatabase();

    void LocalizeTime(char *localizedTimeStr, float time);

    virtual int GetLeaderboardPlayerIndex(int row) const;

    virtual const char *GetLeaderboardMessage();

    virtual const char *GetLeaderboardCellText(int row, int column);

    virtual void SetLeaderboardType(eLeaderboardType leaderboardType);

    virtual const char *GetRaceHUDCurrentPlayerValue();

    virtual const char *GetRaceHUDPlayerValue(int playerIndex);

    virtual const char *GetRaceHUDLapField();

    const char *GetObjectiveTitle();

    const char *GetOldObjectiveTitle();

    void SetObjective(Sk8::Score::ETrickType trickType, int score);
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_SPOTRACEMISSION_H
