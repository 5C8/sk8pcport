// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_Loading*: back-end states of the loading screens (tips, welcome, controller, quick) and "coming soon".

#ifndef BE_BESTATES_MAIN_BESTATE_LOADING_H
#define BE_BESTATES_MAIN_BESTATE_LOADING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"

namespace Sk8 {

/// Back-end state that shows the "coming soon" screen.
class BackEndState_ComingSoon : public BackEndState
{
public:
    virtual void OnEnter();

    virtual void OnOutroDone();

    virtual void OnLeave();
};

/// Back-end state for the loading screen that shows the controller layout.
class BackEndState_LoadingController : public BackEndState
{
public:
    virtual void OnEnter();

    virtual void OnLeave();
};

/// Back-end state for the quick loading screen (teleports); plays the default or the train teleport audio.
class BackEndState_LoadingQuick : public BackEndState
{
public:
    enum eTeleportAudioType
    {
        eTeleportAudio_Default = 0,
        eTeleportAudio_Train = 1,
        eTeleportAudio_Total = 2,
    };

private:
    BackEndState_LoadingQuick::eTeleportAudioType mTeleportAudioType;

public:
    BackEndState_LoadingQuick();

    virtual void OnIntroDone();

    virtual void OnEnter();

    virtual void OnLeave();

    void SetTeleportAudioType(BackEndState_LoadingQuick::eTeleportAudioType type);
};

/// Back-end state for the loading screen with a tip and image for the district of the starting train station.
class BackEndState_LoadingTips : public BackEndState
{
public:
    enum eLoadingTextState
    {
        eLTS_LOADING = 0,
        eLTS_WAITING = 1,
    };

    struct tLoadingDistrict
    {
        const char *locationName;
        int index;
        const char *tipDesc;
        const char *tipHeader;
    };

private:
    int mTipIndex;
    mutable char mTipsHeader[64];
    mutable char mTipsFooter[64];
    mutable char mTipsDesc[64];
    mutable char mImageFileName[256];
    static BackEndState_LoadingTips::tLoadingDistrict mTrainStations[];

public:
    BackEndState_LoadingTips()
    : mTipIndex(0)
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    const char *GetTipsHeader() const;

    const char *GetTipsFooter() const;

    const char *GetTipsDesc() const;

    const char *GetImageString() const;

    void ShowWaitingForSkaters() const;

private:
    int GetDistrictIndex() const;
};

/// Back-end state for the welcome loading screen (header, description and footer text).
class BackEndState_LoadingWelcome : public BackEndState
{
    int mTipIndex;
    mutable char mTipsHeader[64];
    mutable char mTipsFooter[64];
    mutable char mTipsDesc[64];

public:
    BackEndState_LoadingWelcome()
    : mTipIndex(0)
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    const char *GetTipsHeader() const;

    const char *GetTipsFooter() const;

    const char *GetTipsDesc() const;
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_LOADING_H
