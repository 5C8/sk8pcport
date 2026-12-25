// (c) Electronic Arts. All Rights Reserved.
/// \file
/// HudManager, the front end's owner of the challenge and online HUD overlays.

#ifndef FE_HUD_HUDMANAGER_H
#define FE_HUD_HUDMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "onlineeventlog.h"
#include "onlinetimer.h"

namespace Sk8 {
namespace FE {

/// Opens, shows and updates the Apt HUD overlays: the action and base overlays, one HUD per challenge type,
/// and the online event log and timer.
class HudManager
{
public:
    enum eChallengeHud
    {
        eChallengeHud_ActionOverlay = 0,
        eChallengeHud_FilmChallenge = 1,
        eChallengeHud_HudBaseID = 2,
        eChallengeHud_SpotChallenge = 3,
        eChallengeHud_PhotoChallenge = 4,
        eChallengeHud_DeathRaceChallenge = 5,
        eChallengeHud_SpotRaceChallenge = 6,
        eChallengeHud_BestTrickChallenge = 7,
        eChallengeHud_JamChallenge = 8,
        eChallengeHud_DemoChallenge = 9,
        eChallengeHud_ProChallenge = 10,
        eChallengeHud_FollowMeChallenge = 11,
        eChallengeHud_SkateChallenge = 12,
        eChallengeHud_XGamesMegarampChallenge = 13,
        eChallengeHud_XGamesStreetSkatingChallenge = 14,
        eChallengeHud_TutorialChallenge = 15,
        eChallengeHud_OnlineFreeskate = 16,
        eChallengeHud_OnlineSpectator = 17,
        eChallengeHud_Unknown = 18,
        eChallengeHud_Max = 19,
    };

    enum OnlineHudUpdateFlags
    {
        ONLINE_HUD_UPDATE_PLAYERLIST = 2,
        ONLINE_HUD_UPDATE_EVENTLOG = 4,
        ONLINE_HUD_UPDATE_TIMER = 8,
    };

private:
    int mActionOverlay;
    int mHudBaseID;
    int mPhotoTreatment;
    int mOnlineHudUpdateFlag;
    OnlineEventLog mEventLog;
    OnlineTimer mOnlineTimer;
    bool mOnlineHUDEnabled;
    bool mOnlineHudVisible;
    int mOnlineEventLogOverlay;
    int mOnlineTimerOverlay;
    bool mbOverrideShow;
    bool mbShow;
    bool mbMiniMapShown;        ///< 10/11 (f PDB +0x59A): ShowMiniMap showed the mini map.
    bool mbRefreshMiniMap;      ///< 10/11 (f PDB +0x59B): Update refreshes the mini map.
    bool mbShowSpectatorHUD;
    bool mbShowNoSkateZoneMsg;
    HudManager::eChallengeHud mActiveHUD;
    int mChallengeHUD[19];
    int mCount;

public:
    HudManager();

    ~HudManager();

    void Initialize();

    void Shutdown();

    void CloseHUDs();

    void Update(unsigned int dT);

    void SetState();

    void OverrideShow(bool bOverrideShow);

    void Show(bool bShow);

    void ShowTrickDisplay(bool bShow);

    bool IsVisible() const
    {
        return mbShow;
    }

    void ShowSpectatorHUD(bool bShow);

    void StartTrickCallout(int trickId);

    void EndTrickCallout(int playerId);

    void PrepareInput();

    void ReceiveInput(int screenId, int keycode, int controller);

    int GetActionOverlay()
    {
        return mActionOverlay;
    }

    int GetHUDBaseOverlay()
    {
        return mHudBaseID;
    }

    int GetPhotoTreatment() const
    {
        return mPhotoTreatment;
    }

    int GetOnlineEventLogHUD() const
    {
        return mOnlineEventLogOverlay;
    }

    int GetOnlineTimerHUD() const
    {
        return mOnlineTimerOverlay;
    }

    int GetNumOnlineEvents()
    {
        return mEventLog.GetCount();
    }

    const char *GetOnlineEvent(int index);

    void UpdateOnlineHud(int flags)
    {
        mOnlineHudUpdateFlag |= flags;
    }

    void UnUpdateOnlineHud(int flags)
    {
        mOnlineHudUpdateFlag &= ~flags;
    }

    void AddEventLogMessage(const char *msg);

    void OpenOnlineHuds();

    void CloseOnlineHuds();

    void ClearOnlineHuds();

    void SetOnlineHudsVisible(bool bVisible);

    bool IsOnlineHudEnabled() const
    {
        return mOnlineHUDEnabled;
    }

    SK8_ONLINE(bool IsOnlineHudVisible() const { return mOnlineHudVisible; })   // PC: where the lobby chat's prompt shows

    int GetHUD(HudManager::eChallengeHud hud) const;

    void OpenHUD(HudManager::eChallengeHud hud);

    bool IsHudReady();

    OnlineEventLog &GetOnlineEventLog()
    {
        return mEventLog;
    }

    OnlineTimer &GetOnlineTimer()
    {
        return mOnlineTimer;
    }

    bool IsTrickDisplayAllowed();

    void ShowNoSkateZoneMessage(bool bShow);

    /// 10/11: the mini map on the HUD base overlay (the 10/10 link had the HUD2 MiniMap component instead).
    void ShowMiniMap(bool bShow);

    void RefreshMiniMap();

    // f 0x822EECC0 (inline)
    bool GetMiniMapStatus() const
    {
        return mbMiniMapShown;
    }

private:
    static void OverlayReady(int screenId, void *pObject);

    static void TestReady(int screenId, void *pObject);
};

extern const char *HUD_SCREEN_LAYER;

} // namespace FE
} // namespace Sk8

#endif // FE_HUD_HUDMANAGER_H
