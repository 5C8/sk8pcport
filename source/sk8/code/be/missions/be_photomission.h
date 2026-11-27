// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::PhotoMissionBackEnd: back end (failure reason, photo type, current photo) of the photo missions.

#ifndef BE_MISSIONS_BE_PHOTOMISSION_H
#define BE_MISSIONS_BE_PHOTOMISSION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_basemission.h"

namespace Sk8 {
namespace BE {

/// Back end of the photo missions: why the attempt failed, the photo type the challenge asks for, the id of the current
/// photo, the boundary state and the session marker override.
class PhotoMissionBackEnd : public BaseMissionBackEnd
{
public:
    /// Why a photo mission attempt failed (GetFailedText picks the text from it).
    enum ePhotoMissionFailed
    {
        ePhotoMissionFailed_Unknown = 0,
        ePhotoMissionFailed_Bailed = 1,
        ePhotoMissionFailed_DidntGrindRail = 2,
        ePhotoMissionFailed_DidntClearWishbone = 3,
        ePhotoMissionFailed_NotEnoughPoints = 4,
        ePhotoMissionFailed_Count = 5,
    };

private:
    PhotoMissionBackEnd::ePhotoMissionFailed mPhotoMissionFailedState;
    Sk8::Challenge::ePhotoChallengePhotoType mPhotoType;
    unsigned __int64 mCurrentPhoto;
    int mCurrentBoundaryState;
    bool mSessionMarkerOverride;

public:
    PhotoMissionBackEnd();

    virtual ~PhotoMissionBackEnd();

    void Init();

    void Purge();

    void SetFailedResult(PhotoMissionBackEnd::ePhotoMissionFailed state);

    PhotoMissionBackEnd::ePhotoMissionFailed GetFailedResult();

    Sk8::Challenge::ePhotoChallengePhotoType GetPhotoType();

    // 0x82F9AC90
    void SetPhotoType(Sk8::Challenge::ePhotoChallengePhotoType photoType)
    {
        mPhotoType = photoType;
    }

    const char *GetFailedText();

    void Reset();

    virtual void Restart();

    virtual void SetWinState(bool bEnable);

    unsigned __int64 GetCurrentPhoto();

    void SetCurrentPhoto(unsigned __int64 photo);

    int GetBoundaryState();

    void SetBoundaryState(int intNewState);

    bool IsSessionMarkerOverrideSet();

    void SetSessionMarkerOverride(bool boolValue);

protected:
    virtual void GrabDataFromDatabase();
};

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_PHOTOMISSION_H
