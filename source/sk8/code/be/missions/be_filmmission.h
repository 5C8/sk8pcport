// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Back end of the film missions: the selected film mission, its point requirement, the failure
/// reason, the replay state and the session marker the player returns to.

#ifndef BE_MISSIONS_BE_FILMMISSION_H
#define BE_MISSIONS_BE_FILMMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Back end (state and front end texts) of a film challenge: one line skated for the camera that
/// must reach a point requirement without bailing or leaving the zone; also the film tutorial texts
/// and the session marker a restart returns the player to.
class FilmMissionBackEnd : public BaseMissionBackEnd
{
public:
    /// Why the film mission failed (selects the failure text).
    enum eFilmMissionFailed
    {
        eFilmMissionFailed_Unknown = 0,
        eFilmMissionFailed_Bailed = 1,
        eFilmMissionFailed_NoLine = 2,
        eFilmMissionFailed_LeftNoSkateZone = 3,
        eFilmMissionFailed_NotEnoughPoints = 4,
        eFilmMissionFailed_Count = 5,
    };

private:
    int mSelectedFilmIndex;
    unsigned __int64 mFilmMissionKey;
    FilmMissionBackEnd::eFilmMissionFailed mFilmChallengeFailedState;
    bool mbInReplay;
    bool mbTriggeredFilmTutorial;
    int mTotalNumFilmMissions;
    int mPointRequirement;
    rw::math::vpu::Matrix44Affine mSessionMarker;

public:
    FilmMissionBackEnd();

    virtual ~FilmMissionBackEnd();

    void Init();

    void Purge();

    void SetTriggeredFilmTutorial(bool triggeredFilmTutorial);

    bool GetTriggeredFilmTutorial();

    // 0x838364D8
    int GetPointRequirement() const
    {
        return mPointRequirement;
    }

    void SetFailedResult(FilmMissionBackEnd::eFilmMissionFailed state);

    FilmMissionBackEnd::eFilmMissionFailed GetFailedResult();

    void SetInReplay(bool inReplay);

    bool GetInReplay();

    const char *GetFailedText();

    virtual const char *GetTitle();

    virtual const char *GetDescription();

    void SetFilmMissionKey(unsigned __int64);

    unsigned __int64 GetFilmMissionKey();

    void SetSelectedFilmIndex(int selectedindex);

    int GetSelectedFilmIndex();

    const char *GetTutorialTitle();

    const char *GetTutorialDescription();

    const char *GetTutorialOption1();

    const char *GetTutorialOption2();

    const char *GetTutorialHint();

    const char *GetTutorialOk();

    int GetTotalNumberOfFilmMissions();

    virtual void Restart();

    // 0x82F9C450
    void SetSessionMarker(rw::math::vpu::Matrix44Affine sessionMarker)
    {
        mSessionMarker = sessionMarker;
    }

    void ReturnPlayerToSessionMarker(int playerID);

    void ResetActiveMissionIndex();

    void CheckRemoveContinuteFromOptions();

protected:
    virtual void GrabDataFromDatabase();
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_FILMMISSION_H
