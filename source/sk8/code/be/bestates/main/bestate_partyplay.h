// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_PartyPlay: back-end state of the party play setup (players, skaters, game, location).

#ifndef BE_BESTATES_MAIN_BESTATE_PARTYPLAY_H
#define BE_BESTATES_MAIN_BESTATE_PARTYPLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_profile.h"
#include "be/bestates/bestate.h"
#include "command/commanddata.h"

namespace Sk8 {

/// Back-end state of the party play setup menus: walks the players through controller, skater, game and
/// location selection (NavigateFlow with FORWARD/BACKWARD) and holds the static menu tables.
class BackEndState_PartyPlay : public BackEndState
{
public:
    /// Pro skater menu entry: name string ID, portrait, unlock and demo flags, character recipe.
    struct tProSkaterItem
    {
        const char *mNameID;
        const char *mFlashPortrait;
        bool mUseUnlock;
        bool mUseInDemo;
        Schema::eMarqueeRecipe mRecipe;
    };

    /// Marquee (create-a-skater preset) skater menu entry.
    struct tMarqueeSkaterItem
    {
        const char *mMarqueeNameID;
        const char *mMarqueeFileName;
        const char *mFlashPortrait;
        bool mUseInDemo;
        Schema::eMarqueeRecipe mRecipe;
    };

    /// Party game menu entry: name and description string IDs, portrait.
    struct tGameItem
    {
        const char *mNameID;
        const char *mDescriptionID;
        const char *mFlashPortrait;
        bool mUseInDemo;
    };

    /// Location menu entry: name string ID, world file, portrait, unlock string and flags.
    struct tLocationItem
    {
        const char *mNameID;
        const char *mWorldFileName;
        const char *mFlashPortrait;
        const char *mUnlockString;
        bool mUseUnlock;
        bool mUseInDemo;
    };

private:
    static const int FORWARD = 1;
    static const int BACKWARD = -1;
    static const int MAX_PARTY_PLAY_PLAYERS = 4;
    int mSkaterIndex[4];
    int mControllerIndex[4];
    int mPartyPlayFlow[4];
    int mPlayerIndex;
    int mPlayerCount;
    int mGameIndex;
    int mLocationIndex;
    int mLocationCount;
    int mTotalSkater;
    int mTotalProSkater;
    int mTotalMarqueeSkater;
    int mControllerCount;
    ePartyPlaySelection mPartyPlaySelection;
    BE::ProfileBackEnd::eMusicMode mMusicMode;
    static BackEndState_PartyPlay::tProSkaterItem mProSkaters[];
    static BackEndState_PartyPlay::tMarqueeSkaterItem mMarqueeSkaters[];
    static BackEndState_PartyPlay::tGameItem mGames[];
    static BackEndState_PartyPlay::tLocationItem mLocations[2][29];

public:
    BackEndState_PartyPlay();

    virtual ~BackEndState_PartyPlay()
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnIntroDone();

    virtual void OnUpdate(unsigned int dT);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    int GetCurrentPlayer() const
    {
        return mPlayerIndex;
    }

    int GetPlayerCount() const
    {
        return mPlayerCount;
    }

    int GetSkaterIndex(int playerIndex) const;

    int GetSkaterIndex() const
    {
        return mSkaterIndex[mPlayerIndex];
    }

    int GetControllerIndex(int index) const
    {
        return mControllerIndex[index];
    }

    const char *GetPortraitFile() const;

    Schema::eMarqueeRecipe GetSkaterRecipe(int index) const;

    const char *GetSkaterName() const;

    const char *GetSkaterNameFromPlayerIndex(int playerIndex) const;

    const char *GetGameName() const
    {
        return BackEndState_PartyPlay::mGames[mGameIndex].mNameID;
    }

    const char *GetGameDescription() const
    {
        return BackEndState_PartyPlay::mGames[mGameIndex].mDescriptionID;
    }

    const char *GetGameFile() const
    {
        return BackEndState_PartyPlay::mGames[mGameIndex].mFlashPortrait;
    }

    const char *GetLocationName();

    const char *GetLocationFile() const
    {
        return BackEndState_PartyPlay::mLocations[mGameIndex][mLocationIndex].mFlashPortrait;
    }

    ePartyPlaySelection GetFlow() const
    {
        return mPartyPlaySelection;
    }

    void SetSelection(ePartyPlaySelection selection);

    BE::ProfileBackEnd::eMusicMode GetMusicMode() const
    {
        return mMusicMode;
    }

    void SetMusicMode(BE::ProfileBackEnd::eMusicMode musicMode)
    {
        mMusicMode = musicMode;
    }

private:
    void Clear();

    void NavigateFlow(int direction);

    void NextController(int index);

    bool SkaterAlreadySelected();

    void NextSkater();

    void PreviousSkater();

    void NextGame();

    void PreviousGame();

    void NextLocation();

    void PreviousLocation();

    void CalculateLocationCount();
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_PARTYPLAY_H
