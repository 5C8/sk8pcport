// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_FreeSkateOption: back-end state of the free skate setup screen.

#ifndef BE_BESTATES_MAIN_BESTATE_FREESKATEOPTION_H
#define BE_BESTATES_MAIN_BESTATE_FREESKATEOPTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "be/bestates/bestate.h"
#include "command/commanddata.h"

namespace Sk8 {

/// Back-end state of the free skate setup screen: picks the character (marquee skaters and the
/// CaC skater), the location (district and world file) and the traffic, pedestrian and security
/// settings before a free skate session.
class BackEndState_FreeSkateOption : public BackEndState
{
public:
    /// A selectable character: name, Flash portrait and marquee recipe.
    struct tCharacterItem
    {
        const char *mName;
        const char *mFlashPortrait;
        Schema::eMarqueeRecipe mRecipe;
    };

    /// A selectable location: HAL and name string ids, the challenge that unlocks it, world file,
    /// Flash image and presence district.
    struct tLocationItem
    {
        const char *mHALID;
        const char *mNameID;
        const char *mUnlockChallengeID;
        const char *mWorldFile;
        const char *mFlashImage;
        const Net::PresenceDistrict mDistrict;
    };

    static const char *xGamePreq1;
    static const char *xGamePreq2;
    static const char *lockedFileName;
private:
    eFreeSkateOptionState mState;
    float mTrafficSetting;
    float mPedestrianSetting;
    bool mSecuritySetting;
    int mSelectedCharacterIndex;
    int mSelectedLocationIndex;
    bool mSecurityLocked;
    int mNumCharacters;
    Net::PresenceDistrict mLocationDistrict;
    static BackEndState_FreeSkateOption::tCharacterItem mFreeSkateCharacters[29];
    static BackEndState_FreeSkateOption::tCharacterItem mCharacterTable[29];
    static BackEndState_FreeSkateOption::tLocationItem mFreeSkateLocations[9];
    static char tempBuffer[64];

public:
    // 0x838EAA68
    BackEndState_FreeSkateOption()
    {
    }

    // 0x838EAAF0
    virtual ~BackEndState_FreeSkateOption()
    {
    }

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnLoaded();

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    void MoreTraffic();

    void LessTraffic();

    float GetTrafficSetting();

    void MorePedestrian();

    void LessPedestrian();

    float GetPedestrianSetting();

    void ToggleSecuritySetting();

    bool GetSecuritySetting();

    bool IsSecurityLocked();

    // 0x82A98AD0
    void JuiceUnlockSecuritySetting()
    {
        mSecurityLocked = false;
    }

    const char *GetCharacterName();

    const char *GetCharacterName(int index);

    const char *GetCharacterImageFile();

    void GetCharacterRecipeName(char *name, int index);

    void NextCharacter();

    void PreviousCharacter();

    const char *GetLocationName();

    const char *GetLocationImageFile();

    void NextLocation();

    void PreviousLocation();

    bool IsProceedEnabled();

    // 0x838EE120
    Net::PresenceDistrict GetFreeskateDistrict()
    {
        return mLocationDistrict;
    }

private:
    void GotoNextState();

    void GotoPreviousState();

    void UpdateGameSettings();

    bool IsCharacterUnlocked(int index);

    bool IsCharacterUnlocked(Schema::eMarqueeRecipe recipe);

    bool IsLocationUnlocked(int index);

    const char *GetCACSkaterName();

    void DoInitialUnlock();

    void InitializeSkaters();
};

} // namespace Sk8

#endif // BE_BESTATES_MAIN_BESTATE_FREESKATEOPTION_H
