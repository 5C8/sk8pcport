// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_CaCDetails: create-a-character details screen (name, stance, style, gesture set).

#ifndef BE_BESTATES_CAC_BESTATE_CACDETAILS_H
#define BE_BESTATES_CAC_BESTATE_CACDETAILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"
#include "be/bestates/bestate.h"

// Upper limit of the screen brightness setting (BRIGHTNESS_STEP_SIZE, bestate_optionsbase.h, is computed from it).
const float MAX_SCREEN_BRIGHTNESS = 0.3f;

namespace Sk8 {

/// Back-end state of the create-a-character details screen: the player picks a stance, style and gesture
/// set (localized through the *HALIDs tables) for the character being created.
class BackEndState_CaCDetails : public BackEndState
{
public:
    /// Field being edited, plus the leave-to-CaC state.
    enum eCaCDetailState
    {
        eCaCDetailState_NONE = 0,
        eCaCDetailState_Stance = 1,
        eCaCDetailState_Style = 2,
        eCaCDetailState_GestureSet = 3,
        eCaCDetailState_MAX = 4,
        eCaCDetailState_GoToCAC = 5,
    };

private:
    BackEndState_CaCDetails::eCaCDetailState mState;
    bool mUserCancelled;
    bool mUserAccepted;
    eastl::basic_string<char,eastl::allocator> mName;
    BE::eCACCharacterStance mStance;
    BE::eCACCharacterStyle mStyle;
    BE::eCACCharacterGestures mGestureSet;
    static const unsigned int mGestureHALIDs[3];
    static const unsigned int mStyleHALIDs[3];
    static const unsigned int mStanceHALIDs[2];
    static const int kScreenUpdateEventCode = 500;
    static const int kScreenUpdateEventCode_AcceptSound = 502;
    static const int kScreenUpdateEventCode_CancelSound = 503;

public:
    BackEndState_CaCDetails();

    virtual ~BackEndState_CaCDetails();

    virtual void OnEnter();

    virtual void OnLoaded();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void SetState(int state);

    // 0x838EE0B8
    bool UserCancelled() const
    {
        return mUserCancelled;
    }

    // 0x82C20C18
    bool UserAccepted() const
    {
        return mUserAccepted;
    }

    // 0x83836350
    eastl::basic_string<char,eastl::allocator> GetCharacterName() const
    {
        return mName;
    }

    void GetCharacterStance(eastl::basic_string<char,eastl::allocator> &stanceLocalized) const;

    void GetCharacterStyle(eastl::basic_string<char,eastl::allocator> &styleLocalized) const;

    void GetCharacterGestureSet(eastl::basic_string<char,eastl::allocator> &gestureSetLocalized) const;

    // 0x83836388
    bool IsStanceRegular() const
    {
        return mStance == BE::eCACCharacterStance_Regular;
    }

private:
    void ChangeField(int direction);

    void ChangeValue(int direction);

    void Apply();

    void UpdateScreen(int eventID);

    void SetDefaults();
};

} // namespace Sk8

#endif // BE_BESTATES_CAC_BESTATE_CACDETAILS_H
