// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE camera editor controller: the editor's widgets (menus, time bars, target box, avatar
/// pointers), its joypad input handling and the editing commands it drives through ICEAuthor.

#ifndef ICE_RUNTIME_COMMON_UI_ICECONTROLLER_H
#define ICE_RUNTIME_COMMON_UI_ICECONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/ui/widgets/icewidgeticon.h"
#include "ICE/runtime/common/ui/widgets/icewidgetlogo.h"
#include "ICE/runtime/common/ui/widgets/icewidgetwidescrmarker.h"

class ICEAuthor;
class ICEInputHandler;
class ICETake;
class ICEWidgetAvatarPointer;
class ICEWidgetMenu;
class ICEWidgetTargetBox;
class ICEWidgetTimeBar;

/// The editor's menus (one ICEWidgetMenu each).
enum eICEMenuType
{
    eICE_MENU_BROWSER = 0,
    eICE_MENU_INTERVAL_SETTING = 1,
    eICE_MENU_COPY = 2,
    eICE_MENU_EXIT_CONFIRM = 3,
    eICE_MENU_DELETE_CONFIRM = 4,
    eICE_MENU_LENGTH_CONFIRM = 5,
    eICE_MENU_CHANNEL = 6,
    eICE_NUM_OF_MENU_TYPES = 7,
};

namespace ICE {

// Namespace ICE: the binary's assert text spells it "ICE::ICE_SMALL_FLOAT" (ICEData.cpp).
const float ICE_SMALL_FLOAT = 9.99999975e-06f;

} // namespace ICE

/// The ICE camera editor: owns the editor's widgets, reads the joypad (per-action velocities,
/// accelerations and latches), and turns the input into ICEAuthor edits of the current take
/// (keys, intervals, marks, shuttle and zoom of the time bars).
class ICEController
{
    ICEAuthor *mICEAuthor;
    ICEInputHandler *mInputHandler;
    ICEWidgetMenu *mWidgetMenus[eICE_NUM_OF_MENU_TYPES];
    ICEWidgetTimeBar *mWidgetMainBar;
    ICEWidgetTimeBar *mWidgetRefBar;
    ICEWidgetTargetBox *mTargetBox;
    ICEWidgetAvatarPointer *mAvatarPointer;
    ICEWidgetWideScrMarker mWideScrMarker;
    ICEWidgetLogo mLogo;
    ICEWidgetIcon mStateIcon;
    int mBrowseStatusTimer;
    ICE::eICEBrowserStatus mBrowseStatus;
    char mBrowseStatusMsg[64];
    int mAnimationLoadingTimer;
    ICE::eICEInterfaceStatus mInterfaceStatus;
    bool mShiftPressed;
    bool mIsTargetBoxShown;
    float mPreviousParameter;
    float mShuttleSpeed;
    float mShuttleSpeedMultiplier;
    unsigned short mBubbleSpin;
    unsigned short mBubbleTilt;
    float mBubbleSize;
    float mJoyVelocities[ICE::ICE_NUM_ACTIONS];
    float mJoyAccelerations[ICE::ICE_NUM_ACTIONS];
    bool mJoyLatch[ICE::ICE_NUM_ACTIONS];
    float mButtonDelayTimer;
    bool mRightStickVerticalSwitch;
    bool mDoScreenshotStream;
    float mMarkedParams[2];
    bool mIceLite;
    bool mIceLiteAssembly;

public:
    static void *operator new(unsigned int, void *);

    // 0x83935A48
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEController");
    }

    static void operator delete(void *, void *);

    // 0x83935A58
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEController();

    ~ICEController();

    void Reset();

    void Init();

    void Purge();

    void Render2D();

    void Render3D();

    void Update();

    void JoyHandler();

    void UpdateBrowseLeftRight(int selectedMenuItem, int inc);

    void EditorOn();

    void EditorOff();

    bool IsEditorOff();

    bool IsEditorOn();

    // 0x83935A60
    bool IsInterfaceVisible()
    {
        return mInterfaceStatus != ICE::eICE_INTERFACE_HIDDEN;
    }

    void SetContextIndex(int contextID);

    ICETake *GetEditTake();

    // 0x83935A78
    void SetInputHandler(ICEInputHandler *inputHandler)
    {
        mInputHandler = inputHandler;
    }

    void UpdateInput();

    // 0x839427C0
    // A mark is set when both marked parameters are valid (ResetMarkedParams sets them to -1).
    bool IsMarked()
    {
        return mMarkedParams[0] >= 0.0f && mMarkedParams[1] > 0.0f;
    }

private:
    void SetState(int state);

    int GetBrowseMenuIndexOffset(int browseMenuIndex);

    bool IsAssemblyMode();

    void NextInterfaceStatus();

    void RenderElementData();

    void RenderBars();

    void RenderMenus();

    void RenderTargetBox();

    void RenderAvatarPointer(unsigned int avatarIndex);

    void SetZoomRange();

    void MoveCursor();

    void AdjustShuttleSpeedMultiplier();

    void BarFlipping(bool isChannelFlipping);

    void SaveDataToFile();

    void RefreshMenu(eICEMenuType menuID);

    void ResetJoyVelocities();

    void ChangeKeyElementValues();

    void ChangeKeyElementValue(int elementIndex, float delta);

    // 0x83947590
    // Analog input (0..1) to velocity: above half deflection a steep ramp from 0.2 up to 1.0 at
    // full deflection, below it a slow one (0..0.1).
    void SetJoyVelocities(int eventID, float value)
    {
        if (value > 0.5f)
            mJoyVelocities[eventID] = (value - 0.5f) * 1.6f + 0.2f;
        else
            mJoyVelocities[eventID] = value * 0.2f;
    }

    // 0x839427F0
    float GetJoyVelocities(int eventID)
    {
        return mJoyVelocities[eventID];
    }

    // 0x83942800
    void SetJoyAcceleration(int eventID, float value)
    {
        mJoyAccelerations[eventID] = value;
    }

    // 0x83942810
    float GetJoyAcceleration(int eventID)
    {
        return mJoyAccelerations[eventID];
    }

    void SetJoyLatch(int eventID, bool latch);

    bool GetJoyLatch(int eventID);

    float InputGraph(float data);

    float InputNewVelocity(float velocity, float speed, float accel, float decel, float value);

    bool InputBool(float data);

    float InputCalculateDelta(int type, int incButton, int decButton, float speed, float accel, float decel);

    void ToBubble();

    void FromBubble();

    // 0x83942820
    void SetMarkedParams(float inParam, float outParam)
    {
        mMarkedParams[0] = inParam;
        mMarkedParams[1] = outParam;
    }

    // 0x83942830
    void ResetMarkedParams()
    {
        mMarkedParams[0] = -1.0f;
        mMarkedParams[1] = -1.0f;
    }

    void Load();

    bool ConfirmSceneLength();

    void AdjustSceneLength();
};

namespace ICE {

extern const Vector4 *SpaceBarColors[4][2];

} // namespace ICE

#endif // ICE_RUNTIME_COMMON_UI_ICECONTROLLER_H
