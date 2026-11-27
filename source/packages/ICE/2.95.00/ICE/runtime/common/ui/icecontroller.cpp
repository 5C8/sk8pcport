// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE editor controller: the in-game camera editor's state machine, joypad input handling, menus
/// and timeline bars on top of ICEAuthor (the take being edited).

#include "icecontroller.h"
#include "iceauthor.h"
#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/icechannelmanager.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/icecontextmanager.h"
#include "ICE/runtime/common/iceelementmanager.h"
#include "ICE/runtime/common/icemanager.h"
#include "ICE/runtime/common/interfaces/iiceinputhandler.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/interfaces/iicetimer.h"
#include "ICE/runtime/common/interfaces/iiceworldmanager.h"
#include "ICE/runtime/common/ui/widgets/icewidgetavatarpointer.h"
#include "ICE/runtime/common/ui/widgets/icewidgetcolorpicker.h"
#include "ICE/runtime/common/ui/widgets/icewidgetmenu.h"
#include "ICE/runtime/common/ui/widgets/icewidgettargetbox.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"
#include "ICE/runtime/user/plugins/iceusercontext.h"
#include "ICE/runtime/user/plugins/iceuserinputdesc.h"
#include "ICE/runtime/common/icemath.h"  // ICE::Poly
#include <stdio.h>
#include <string.h>

// NTSC screen size and title-safe border the layout is based on; main time bar position (32, 418).
static const float ICE_NTSC_SAFE = 32.0f;
static const float ICE_NTSC_HEIGHT = 480.0f;
static const float ICE_NTSC_WIDTH = 640.0f;
static const float MAIN_BAR_X = ICE_NTSC_SAFE;
static const float MAIN_BAR_Y = ICE_NTSC_HEIGHT - ICE_NTSC_SAFE - 30.0f;
namespace ICE {
static const float REF_BAR_X = MAIN_BAR_X;
static const float REF_BAR_Y = MAIN_BAR_Y + BAR_ICON_HEIGHT;
} // namespace ICE

// The constants above sit where the binary has them: the PDB puts the dynamic initializers of
// REF_BAR_X/REF_BAR_Y (the reference time bar's position, one icon height below the main bar; never
// read) on lines 39 and 40, so MAIN_BAR_X/Y come before them, and BAR_ICON_HEIGHT from
// icewidgettimebar.h. The ICE editor sources were built as one unity translation unit
// (ICEEditor.obj), where these file statics are also read by icewidgetinfolist.cpp and
// icewidgetcolorpicker.cpp (which declare them extern to compile alone). The binary keeps
// MAIN_BAR_X/Y in .data (PDB: const float, internal) and loads them at every use: their initializers
// were not literals but computed from other constants (folded at compile time; a constant read
// from another such constant, REF_BAR_X/Y, gets a dynamic initializer). The X formula follows from
// the values; for Y only the value 418 is known (30 = BAR_HEIGHT + BAR_BORDER_WIDTH +
// BAR_RANGEBAR_HEIGHT, the main bar with its range bar).

using namespace ICE;

namespace ICE {

/// Colours of the eye/look space bars, per space (eICESpace): { dark, bright }.
const Vector4 *SpaceBarColors[eICE_NUM_SPACES][2] = {
    { &RedDark, &RedBright },
    { &BlueDark, &BluedBright },
    { &VioletDark, &VioletBright },
    { &YellowDark, &YellowBright }
};

} // namespace ICE

/// Names of the joypad actions, printed by DebugPrintJoyHandler.
static DebugJoyHandlerStruct DebugJoyHandler[ICE_NUM_ACTIONS - 1] = {
    { ICE_ACTION_START, "ICE_ACTION_START" },
    { ICE_ACTION_SELECT, "ICE_ACTION_SELECT" },
    { ICE_ACTION_SOUTH, "ICE_ACTION_SOUTH" },
    { ICE_ACTION_SOUTH_PRESS, "ICE_ACTION_SOUTH_PRESS" },
    { ICE_ACTION_NORTH, "ICE_ACTION_NORTH" },
    { ICE_ACTION_NORTH_PRESS, "ICE_ACTION_NORTH_PRESS" },
    { ICE_ACTION_WEST, "ICE_ACTION_WEST" },
    { ICE_ACTION_WEST_PRESS, "ICE_ACTION_WEST_PRESS" },
    { ICE_ACTION_EAST, "ICE_ACTION_EAST" },
    { ICE_ACTION_EAST_PRESS, "ICE_ACTION_EAST_PRESS" },
    { ICE_ACTION_DOWN, "ICE_ACTION_DOWN" },
    { ICE_ACTION_DOWN_PRESS, "ICE_ACTION_DOWN_PRESS" },
    { ICE_ACTION_UP, "ICE_ACTION_UP" },
    { ICE_ACTION_UP_PRESS, "ICE_ACTION_UP_PRESS" },
    { ICE_ACTION_LEFT, "ICE_ACTION_LEFT" },
    { ICE_ACTION_LEFT_PRESS, "ICE_ACTION_LEFT_PRESS" },
    { ICE_ACTION_RIGHT, "ICE_ACTION_RIGHT" },
    { ICE_ACTION_RIGHT_PRESS, "ICE_ACTION_RIGHT_PRESS" },
    { ICE_ACTION_L1, "ICE_ACTION_L1" },
    { ICE_ACTION_L1_PRESS, "ICE_ACTION_L1_PRESS" },
    { ICE_ACTION_R1, "ICE_ACTION_R1" },
    { ICE_ACTION_R1_PRESS, "ICE_ACTION_R1_PRESS" },
    { ICE_ACTION_L2, "ICE_ACTION_L2" },
    { ICE_ACTION_L2_PRESS, "ICE_ACTION_L2_PRESS" },
    { ICE_ACTION_R2, "ICE_ACTION_R2" },
    { ICE_ACTION_R2_PRESS, "ICE_ACTION_R2_PRESS" },
    { ICE_ACTION_L3, "ICE_ACTION_L3" },
    { ICE_ACTION_L3_PRESS, "ICE_ACTION_L3_PRESS" },
    { ICE_ACTION_R3, "ICE_ACTION_R3" },
    { ICE_ACTION_R3_RELEASE, "ICE_ACTION_R3_RELEASE" },
    { ICE_ACTION_LEFTSTICK_LEFT, "ICE_ACTION_LEFTSTICK_LEFT" },
    { ICE_ACTION_LEFTSTICK_RIGHT, "ICE_ACTION_LEFTSTICK_RIGHT" },
    { ICE_ACTION_LEFTSTICK_DOWN, "ICE_ACTION_LEFTSTICK_DOWN" },
    { ICE_ACTION_LEFTSTICK_UP, "ICE_ACTION_LEFTSTICK_UP" },
    { ICE_ACTION_RIGHTSTICK_LEFT, "ICE_ACTION_RIGHTSTICK_LEFT" },
    { ICE_ACTION_RIGHTSTICK_RIGHT, "ICE_ACTION_RIGHTSTICK_RIGHT" },
    { ICE_ACTION_RIGHTSTICK_DOWN, "ICE_ACTION_RIGHTSTICK_DOWN" },
    { ICE_ACTION_RIGHTSTICK_UP, "ICE_ACTION_RIGHTSTICK_UP" }
};

/// Prints every joypad action JoyHandler receives (ICE::DebugPrintJoyHandler).
static bool gDebugPrintJoyHandler;

/**
  \brief Creates the controller with no author, input handler or widgets (Init creates them) and
         resets the editing state.
*/
// 0x8394B6D0
ICEController::ICEController()
{
    mInputHandler = NULL;
    mICEAuthor = NULL;

    for (int menu = 0; menu < eICE_NUM_OF_MENU_TYPES; menu++)
        mWidgetMenus[menu] = NULL;

    mWidgetMainBar = NULL;
    mWidgetRefBar = NULL;
    mTargetBox = NULL;
    mAvatarPointer = NULL;
    Reset();
}

/**
  \brief Resets the editing state: interface visible, browser status, shuttle speeds, bubble view,
         joypad velocities, ICE Lite flags and the marked parameters.
*/
// 0x839477C0
void ICEController::Reset()
{
    mBrowseStatusTimer = 64;
    mBrowseStatus = eICE_BROWSER_OK;
    mBrowseStatusMsg[0] = '\0';
    mAnimationLoadingTimer = 0;
    mInterfaceStatus = eICE_INTERFACE_VISIBLE;
    mShiftPressed = false;
    mIsTargetBoxShown = false;
    mPreviousParameter = 0.0f;
    mShuttleSpeed = 1.0f;
    mShuttleSpeedMultiplier = 3.0f;
    mBubbleSpin = 0;
    mBubbleTilt = 0;
    mBubbleSize = 0.0f;
    ResetJoyVelocities();
    mRightStickVerticalSwitch = false;
    mDoScreenshotStream = false;
    mIceLite = false;
    mIceLiteAssembly = false;
    ResetMarkedParams();
}

/**
  \brief Creates the author, the element descriptions and the editor widgets: the menus, the main and
         reference time bars, the target box, the avatar pointer and the state icon.
*/
// 0x8394F0B0
void ICEController::Init()
{
    mICEAuthor = new ICEAuthor;
    InitICEDescriptions();

    //                                                 title                x               y                       selectable items visible columns column widths
    mWidgetMenus[eICE_MENU_BROWSER] = new ICEWidgetMenu("Browse", HALF_NTSC_XRES, MAIN_BAR_Y - 80.0f, true, 8, 8, 3, 160.0f, 260.0f, 50.0f);
    mWidgetMenus[eICE_MENU_INTERVAL_SETTING] = new ICEWidgetMenu("Interval Settings", HALF_NTSC_XRES, MAIN_BAR_Y - 120.0f, true, 15, 5, 2, 190.0f, 120.0f, 0.0f);
    mWidgetMenus[eICE_MENU_COPY] = new ICEWidgetMenu("Copy", HALF_NTSC_XRES, MAIN_BAR_Y - 40.0f, true, 20, 12, 2, 180.0f, 25.0f, 0.0f);
    mWidgetMenus[eICE_MENU_EXIT_CONFIRM] = new ICEWidgetMenu("Confirm", HALF_NTSC_XRES, MAIN_BAR_Y - 120.0f, true, 3, 3, 1, 310.0f, 0.0f, 0.0f);
    mWidgetMenus[eICE_MENU_DELETE_CONFIRM] = new ICEWidgetMenu("", 0.0f, 0.0f, true, 2, 2, 1, 50.0f, 0.0f, 0.0f);
    mWidgetMenus[eICE_MENU_LENGTH_CONFIRM] = new ICEWidgetMenu("Confirm", HALF_NTSC_XRES, MAIN_BAR_Y - 120.0f, true, 3, 3, 1, 350.0f, 0.0f, 0.0f);
    mWidgetMenus[eICE_MENU_CHANNEL] = new ICEWidgetMenu("Channels", HALF_NTSC_XRES, MAIN_BAR_Y - 40.0f, true, 30, 12, 2, 180.0f, 25.0f, 0.0f);

    mWidgetMainBar = new ICEWidgetTimeBar(MAIN_BAR_X, MAIN_BAR_Y, 560.0f, false);
    mWidgetRefBar = new ICEWidgetTimeBar(MAIN_BAR_X, MAIN_BAR_Y + BAR_ICON_HEIGHT, 560.0f, true);
    mTargetBox = new ICEWidgetTargetBox;
    mAvatarPointer = new ICEWidgetAvatarPointer;

    mStateIcon.Init(MAIN_BAR_X + 2.0f, MAIN_BAR_Y - 34.0f, 28.0f, 28.0f, eIconStateDefault, "");
}

/**
  \brief Destroys the controller and everything Init created.
*/
// 0x83953208
ICEController::~ICEController()
{
    Purge();
}

/**
  \brief Deletes the input handler, the author and the widgets.
*/
// 0x839525F8
void ICEController::Purge()
{
    if (mInputHandler != NULL)
    {
        delete mInputHandler;
        mInputHandler = NULL;
    }

    if (mICEAuthor != NULL)
    {
        delete mICEAuthor;
        mICEAuthor = NULL;
    }

    for (int menu = 0; menu < eICE_NUM_OF_MENU_TYPES; menu++)
    {
        if (mWidgetMenus[menu] != NULL)
        {
            delete mWidgetMenus[menu];
            mWidgetMenus[menu] = NULL;
        }
    }

    if (mWidgetMainBar != NULL)
    {
        delete mWidgetMainBar;
        mWidgetMainBar = NULL;
    }

    if (mWidgetRefBar != NULL)
    {
        delete mWidgetRefBar;
        mWidgetRefBar = NULL;
    }

    if (mTargetBox != NULL)
    {
        delete mTargetBox;
        mTargetBox = NULL;
    }

    if (mAvatarPointer != NULL)
    {
        delete mAvatarPointer;
        mAvatarPointer = NULL;
    }
}

/**
  \brief Switches the author to another editor state, clearing the joypad state first.
  \param state  New eICEAuthorState.
*/
// 0x8394F4F0
void ICEController::SetState(int state)
{
    ResetJoyVelocities();

    if (mICEAuthor != NULL)
    {
        int currentState = mICEAuthor->GetState();

        // Leaving the scrubber or the assembly editor for anything but playback or a screenshot brings
        // the interface back.
        if ((currentState == eICE_STATE_SCRUBBER && state != eICE_STATE_PLAYING_ANIMATION && state != eICE_STATE_SCREENSHOT) ||
            (currentState == eICE_STATE_ASSEMBLY_EDIT && state != eICE_STATE_ASSEMBLY_EDIT_PLAYING && state != eICE_STATE_SCREENSHOT))
        {
            mInterfaceStatus = eICE_INTERFACE_VISIBLE;
        }

        mICEAuthor->SetState(state);
    }
}

/**
  \brief Maps a line of the browse menu to its eICEBrowseOption: contexts that are not scene based
         have no marker line, and outside ICE Lite there is no camera line.
  \param browseMenuIndex  Selected line of the browse menu.
  \return                 What to add to the line to get its eICEBrowseOption.
*/
// 0x83943020
int ICEController::GetBrowseMenuIndexOffset(int browseMenuIndex)
{
    int offset = 0;

    if (!TheICEContextManager.GetContextByIndex(mICEAuthor->GetContextIndex())->GetSceneBased() &&
        browseMenuIndex >= eICE_BROWSE_MARKER)
    {
        offset = 1;
    }

    if (!mIceLite && browseMenuIndex + offset >= eICE_BROWSE_CAMERA)
        offset++;

    return offset;
}

/**
  \brief Leaves the editor.
*/
// 0x8394FEF8
void ICEController::EditorOff()
{
    if (mICEAuthor != NULL && mICEAuthor->IsEditorOn())
        mICEAuthor->SetState(eICE_STATE_OFF);
}

/**
  \brief Enters the editor in the browser.
*/
// 0x8394FF30
void ICEController::EditorOn()
{
    Reset();

    if (mICEAuthor != NULL && mICEAuthor->IsEditorOff())
        mICEAuthor->SetState(eICE_STATE_BROWSER);

    if (mInputHandler == NULL)
        printf("ICE WARNING: No input handler registered!\n");
}

/**
  \brief Tells whether the editor is on.
  \return  true when the author is in an editor state.
*/
// 0x839478C0
bool ICEController::IsEditorOn()
{
    if (mICEAuthor != NULL)
        return mICEAuthor->IsEditorOn();
    return false;
}

/**
  \brief Tells whether the editor is off.
  \return  true when there is no author or it is off.
*/
// 0x839478F0
bool ICEController::IsEditorOff()
{
    if (mICEAuthor != NULL)
        return mICEAuthor->IsEditorOff();
    return true;
}

/**
  \brief Cycles the interface display: visible, time code only, hidden.
*/
// 0x83943090
void ICEController::NextInterfaceStatus()
{
    if (mInterfaceStatus == eICE_INTERFACE_VISIBLE)
        mInterfaceStatus = eICE_INTERFACE_TIMECODE;
    else if (mInterfaceStatus == eICE_INTERFACE_TIMECODE)
        mInterfaceStatus = eICE_INTERFACE_HIDDEN;
    else
        mInterfaceStatus = eICE_INTERFACE_VISIBLE;
}

/**
  \brief Selects the camera context the author browses.
  \param contextID  Context index, clamped to the registered contexts.
*/
// 0x839430C0
void ICEController::SetContextIndex(int contextID)
{
    if (mICEAuthor != NULL)
        mICEAuthor->SetContextIndex(Clamp(contextID, 0, TheICEContextManager.GetNumContexts()));
}

/**
  \brief Returns the take being edited.
  \return  The author's edit take.
*/
// 0x83943110
ICETake *ICEController::GetEditTake()
{
    return mICEAuthor->GetEditTake();
}

/**
  \brief Draws the editor's 2D interface: the browser status line, logo, wide screen marker, state
         icon, time bars and menus when the interface is visible, or the camera group name and the
         time bars (at double font scale) in time code mode.
*/
// 0x8394FFA8
void ICEController::Render2D()
{
    if (!IsEditorOn())
        return;

    // A fully transparent quad over the whole screen (normalised screen coordinates), drawn with the
    // alpha texture before the interface.
    Poly poly;
    poly.Vertices[0] = Vector3(0.0f, 0.0f, 1.0f);
    poly.Vertices[1] = Vector3(1.0f, 0.0f, 1.0f);
    poly.Vertices[2] = Vector3(1.0f, 1.0f, 1.0f);
    poly.Vertices[3] = Vector3(0.0f, 1.0f, 1.0f);
    Vector4 vColor(0.0f, 0.0f, 0.0f, 0.0f);
    TheICERenderer->RenderPoly(&poly, &vColor, &vColor, eAlpha, NULL);

    if (mInterfaceStatus == eICE_INTERFACE_VISIBLE)
    {
        int state = mICEAuthor->GetState();

        // The browser status line stays up for mBrowseStatusTimer frames.
        if (mBrowseStatusTimer > 0)
        {
            mBrowseStatusTimer--;

            ICEWidgetMenu *browser = mWidgetMenus[eICE_MENU_BROWSER];
            if (mBrowseStatus == eICE_BROWSER_ERROR)
                TheICERenderer->ScrShadowPrintf((int)browser->GetX() + 10, (int)browser->GetY() - 20, &White, &RedHi, mBrowseStatusMsg);
            else if (mIceLite || mIceLiteAssembly)
                TheICERenderer->ScrPrintf((int)browser->GetX() + 10, (int)browser->GetY() - 20, &WhiteAlpha, "ICE Lite");
            else if (state == eICE_STATE_BROWSER)
                TheICERenderer->ScrPrintf((int)browser->GetX() + 10, (int)browser->GetY() - 20, &WhiteAlpha, "ICE %s", "2.95.00");
        }

        mLogo.Render();
        if (TheICERenderer->IsWidescreen())
            mWideScrMarker.Render();

        switch (state)
        {
        case eICE_STATE_LOADING_ANIMATION:
            mStateIcon.SetTexture(eIconStateLoad, "Load");
            break;
        case eICE_STATE_PLAYING_ANIMATION:
        case eICE_STATE_ASSEMBLY_EDIT_PLAYING:
            mStateIcon.SetTexture(eIconStatePlay, "Play");
            break;
        case eICE_STATE_SCRUBBER:
            mStateIcon.SetTexture(eIconStateScrub, "Scrub");
            break;
        case eICE_STATE_ASSEMBLY_MARK:
        case eICE_STATE_ASSEMBLY_EDIT:
        case eICE_STATE_ASSEMBLY_EDIT_START:
        case eICE_STATE_ASSEMBLY_EDIT_END:
            mStateIcon.SetTexture(eIconAssembly, "ASM");
            break;
        case eICE_STATE_INTERVAL_SETTINGS:
        case eICE_STATE_EDIT_START_KEY:
        case eICE_STATE_EDIT_END_KEY:
        case eICE_STATE_SELECT_COPY_MODE:
            mStateIcon.SetTexture(eIconStateEdit, "Edit");
            break;
        case eICE_STATE_SELECTED_START_KEY:
        case eICE_STATE_SELECTED_END_KEY:
            mStateIcon.SetTexture(eIconStateEdit, "Select");
            break;
        default:
            mStateIcon.SetTexture(eIconStateDefault, "");
            break;
        }

        mStateIcon.Render();
        RenderBars();
        RenderMenus();
    }
    else if (mInterfaceStatus == eICE_INTERFACE_TIMECODE)
    {
        mLogo.Render();
        if (TheICERenderer->IsWidescreen())
            mWideScrMarker.Render();

        ICEGroup *group = TheICEContextManager.GetCameraGroupByIndex(mICEAuthor->GetContextIndex(), mICEAuthor->GetHandleIndex());
        if (group != NULL)
        {
            char groupName[64];
            group->GetName(groupName, false);
            TheICERenderer->ScrShadowPrintf(32, 32, &White, &Black, "%s", groupName);
        }

        ICEScene *scene = TheICESceneManager->GetActiveScene();
        bool isQueueing = scene == NULL || scene->IsQueueing();
        if (!isQueueing)
        {
            TheICERenderer->ScrSetFontScale(2.0f);
            RenderBars();
            TheICERenderer->ScrSetFontScale(1.0f);
        }
    }
}

/**
  \brief Draws the editor's 3D helpers: the target box while a key is edited, and the pointer over
         the selected avatar while an avatar line of the interval settings is selected.
*/
// 0x8394B770
void ICEController::Render3D()
{
    if (mICEAuthor == NULL)
        return;

    int state = mICEAuthor->GetState();
    if (state <= eICE_STATE_OFF)
        return;

    if ((state == eICE_STATE_EDIT_END_KEY || state == eICE_STATE_EDIT_START_KEY) && mIsTargetBoxShown)
        RenderTargetBox();

    if (state == eICE_STATE_INTERVAL_SETTINGS)
    {
        ICEWidgetMenu *settings = mWidgetMenus[eICE_MENU_INTERVAL_SETTING];
        const char *elementName = settings->GetValueAt(settings->GetSelectedItemIndex(), 0);
        int element = TheICEElementManager.GetElementIndexByDisplayName(TheICEManager.GetChannelManager()->GetCurrentChannelID(), elementName);

        if (element == eICE_INTERVAL_AVATAR_EYE)
            RenderAvatarPointer(mICEAuthor->GetCurrentEyeAvatar());
        else if (element == eICE_INTERVAL_AVATAR_LOOK)
            RenderAvatarPointer(mICEAuthor->GetCurrentLookAvatar());
    }
}

/**
  \brief Changes the value of a browse menu line with left/right: context, camera group, scene
         marker, take or assembly. Changing the context or group restarts from its first take.
  \param selectedMenuItem  eICEBrowseOption of the selected line.
  \param inc               -1 (left) or +1 (right).
*/
// 0x8394B8A8
void ICEController::UpdateBrowseLeftRight(int selectedMenuItem, int inc)
{
    switch (selectedMenuItem)
    {
    case eICE_BROWSE_CONTEXT:
        // Internal contexts are skipped.
        do
        {
            mICEAuthor->SetContextIndex(SignedMod(mICEAuthor->GetContextIndex() + inc, TheICEContextManager.GetNumContexts()));
        }
        while (TheICEContextManager.GetContextByIndex(mICEAuthor->GetContextIndex())->GetInternal());

        mICEAuthor->SetHandleIndex(0);
        mICEAuthor->SetMarkerIndex(-1);
        mICEAuthor->SetTakeIndex(0);
        mICEAuthor->SetAssemblyIndex(0);
        mICEAuthor->LoadCurrentTake();
        mICEAuthor->CheckMarker();
        break;

    case eICE_BROWSE_HANDLE:
    {
        int numGroups = TheICEContextManager.GetContextByIndex(mICEAuthor->GetContextIndex())->GetNumGroups();
        if (numGroups != 0)
            mICEAuthor->SetHandleIndex(SignedMod(mICEAuthor->GetHandleIndex() + inc, numGroups));
        else
            mICEAuthor->SetHandleIndex(0);

        mICEAuthor->SetMarkerIndex(-1);
        mICEAuthor->SetTakeIndex(0);
        mICEAuthor->SetAssemblyIndex(0);
        mICEAuthor->LoadCurrentTake();
        mICEAuthor->CheckMarker();
        break;
    }

    case eICE_BROWSE_MARKER:
        if (mICEAuthor->GetMarkerIndex() > -1)
        {
            ICEGroup *group = TheICEContextManager.GetCameraGroupByIndex(mICEAuthor->GetContextIndex(), mICEAuthor->GetHandleIndex());
            if (group != NULL)
            {
                int markerSlot = TheICESceneManager->GetSceneMarkerSlot(group->GetHandle());
                mICEAuthor->SetMarkerIndex(SignedMod(mICEAuthor->GetMarkerIndex() + inc, TheICESceneManager->GetMarkerSlotCount(markerSlot)));
            }
        }
        break;

    case eICE_BROWSE_CAMERA:
    {
        // ICE Lite's camera line walks the assemblies when the group has any, else the takes.
        int numAssemblies = mICEAuthor->GetNumAssemblyTakesInCurrentGroup();
        if (numAssemblies > 0)
        {
            mICEAuthor->SetAssemblyIndex(SignedMod(mICEAuthor->GetAssemblyIndex() + inc, numAssemblies));
            mICEAuthor->LoadCurrentAssembly();
            mIceLiteAssembly = true;
        }
        else
        {
            mIceLiteAssembly = false;

            int numTakes = mICEAuthor->GetNumTakesInCurrentGroup();
            if (numTakes > 0)
            {
                mICEAuthor->SetTakeIndex(SignedMod(mICEAuthor->GetTakeIndex() + inc, numTakes));
                mICEAuthor->LoadCurrentTake();
            }
        }
        break;
    }

    case eICE_BROWSE_TAKE:
    {
        // The index also reaches one past the last take, where LoadCurrentTake starts a new one.
        int numTakes = mICEAuthor->GetNumTakesInCurrentGroup();
        if (numTakes > 0)
        {
            mICEAuthor->SetTakeIndex(SignedMod(mICEAuthor->GetTakeIndex() + inc, numTakes + 1));
            mICEAuthor->LoadCurrentTake();
        }
        break;
    }

    case eICE_BROWSE_ASSEMBLY:
    {
        // As for the takes, one past the last assembly is a new one.
        int numAssemblies = mICEAuthor->GetNumAssemblyTakesInCurrentGroup();
        if (numAssemblies > 0)
        {
            mICEAuthor->SetAssemblyIndex(SignedMod(mICEAuthor->GetAssemblyIndex() + inc, numAssemblies + 1));
            mICEAuthor->LoadCurrentAssembly();
        }
        break;
    }

    default:
        break;
    }
}

/**
  \brief Lets the registered input handler read the joypad.
*/
// 0x83943118
void ICEController::UpdateInput()
{
    if (mInputHandler != NULL)
        mInputHandler->UpdateInput();
}

// Element ID that stands for "no element" (ICEElementValue's default ID; elements without a tangent
// scale element have it as their tangent scale).
enum { kNoElementID = 0xFFFF };

/**
  \brief Per-frame update of the editor: handles the joypad, then runs the current author state
         (browser auto-repeat, animation loading and playback, screenshots, timeline scrubbing, key
         moves, tangent scaling and assembly slips) and keeps the scene time on the edit take.
*/
// 0x839526F8
void ICEController::Update()
{
    if (!IsEditorOn())
        return;

    JoyHandler();

    int state = mICEAuthor->GetState();
    switch (state)
    {
    case eICE_STATE_BROWSER:
    {
        // Left/right change the value of the selected browse line: once when pressed, then
        // repeatedly while held (velocity 0.1) after half a second.
        int inc = 0;
        if (GetJoyVelocities(ICE_ACTION_LEFT) == 1.0f)
        {
            SetJoyVelocities(ICE_ACTION_LEFT, 0.5f);
            mButtonDelayTimer = 0.5f;
            inc = -1;
        }
        else if (GetJoyVelocities(ICE_ACTION_RIGHT) == 1.0f)
        {
            SetJoyVelocities(ICE_ACTION_RIGHT, 0.5f);
            mButtonDelayTimer = 0.5f;
            inc = 1;
        }
        else if ((GetJoyVelocities(ICE_ACTION_LEFT) == 0.1f || GetJoyVelocities(ICE_ACTION_RIGHT) == 0.1f) && mButtonDelayTimer > 0.0f)
        {
            mButtonDelayTimer -= TheICETimer->GetTimeElapsed();
        }

        if (mButtonDelayTimer <= 0.0f)
        {
            if (GetJoyVelocities(ICE_ACTION_LEFT) == 0.1f)
                inc = -1;
            else if (GetJoyVelocities(ICE_ACTION_RIGHT) == 0.1f)
                inc = 1;
        }

        if (inc != 0)
        {
            int line = mWidgetMenus[eICE_MENU_BROWSER]->GetSelectedItemIndex();
            UpdateBrowseLeftRight(GetBrowseMenuIndexOffset(line) + line, inc);
        }
        break;
    }

    case eICE_STATE_LOADING_ANIMATION:
    {
        TheICEWorldManager->Reset();

        ICEScene *scene = TheICESceneManager->GetActiveScene();
        if (scene != NULL)
        {
            if (scene->IsPlaying())
                scene->Pause();

            TheICEManager.SetupAnimElevation();
            mAnimationLoadingTimer = 1;

            if (!mIceLite && ConfirmSceneLength())
            {
                // The take was authored for another scene length: ask what to do, "no" selected.
                printf("ICE INFO: Scene length change detected\n");
                SetState(eICE_STATE_LENGTH_CONFIRM);
                mWidgetMenus[eICE_MENU_LENGTH_CONFIRM]->SetSelectedItemIndex(eICE_LENGTH_CONFIRM_NO);
            }
            else
            {
                if (IsAssemblyMode())
                    SetState(mIceLite ? eICE_STATE_ASSEMBLY_EDIT : eICE_STATE_ASSEMBLY_MARK);
                else
                    SetState(eICE_STATE_SCRUBBER);

                mICEAuthor->SetParameter(mICEAuthor->GetParameter(), true);
            }
        }

        // Without an active scene the loading timer runs down; once it is out the load has failed.
        if (mAnimationLoadingTimer <= 0)
        {
            mBrowseStatus = eICE_BROWSER_ERROR;
            StrCpy(mBrowseStatusMsg, "COULD NOT LOAD ANIMATION!");
            SetState(eICE_STATE_BROWSER);
        }
        else
        {
            mAnimationLoadingTimer--;
        }
        break;
    }

    case eICE_STATE_PLAYING_ANIMATION:
        if (!mICEAuthor->AdvanceAnimation(TheICETimer->GetTimeElapsed()))
        {
            if (TheICERenderer->IsTakingScreenshotFrames())
            {
                TheICERenderer->StopTakingScreenshotFrames();
                printf("ICE INFO: ScreenShot frame by frame ENDED\n");
            }

            SetState(eICE_STATE_SCRUBBER);
        }
        break;

    case eICE_STATE_SCREENSHOT:
        if (TheICERenderer->IsScreenShotDone())
        {
            printf("ICE INFO: ScreenShot DONE\n");
            mInterfaceStatus = eICE_INTERFACE_VISIBLE;
            SetState(eICE_STATE_SCRUBBER);
        }
        break;

    case eICE_STATE_SCRUBBER:
        SetZoomRange();
        MoveCursor();
        AdjustShuttleSpeedMultiplier();
        BarFlipping(true);
        break;

    case eICE_STATE_ASSEMBLY_MARK:
        SetZoomRange();
        MoveCursor();
        AdjustShuttleSpeedMultiplier();
        BarFlipping(false);
        mICEAuthor->SetSceneTime(mICEAuthor->GetParameter() * mICEAuthor->GetSubTakeParamLength());
        break;

    case eICE_STATE_ASSEMBLY_EDIT:
        SetZoomRange();
        MoveCursor();
        AdjustShuttleSpeedMultiplier();
        mICEAuthor->SetSceneTime(mICEAuthor->GetSubParameter() * mICEAuthor->GetSubTakeParamLength());
        break;

    case eICE_STATE_ASSEMBLY_EDIT_PLAYING:
        if (!mICEAuthor->AdvanceAssemblyAnimation(TheICETimer->GetTimeElapsed()))
            SetState(eICE_STATE_ASSEMBLY_EDIT);
        break;

    case eICE_STATE_SELECTED_START_KEY:
    case eICE_STATE_SELECTED_END_KEY:
    {
        // Move the selected key along the timeline; moving the last end key changes the take length.
        ICEInputDescription &move = ICEInputDescriptions[eICE_INPUT_TIMELINE_MOVE];
        float moveInput = InputCalculateDelta(move.nInputType, move.nIncButton, move.nDecButton, move.fIncDecSpeed, move.fIncDecAccel, move.fIncDecDecel);
        mShuttleSpeed = mICEAuthor->GetShuttleSpeed();
        float delta = mShuttleSpeed * moveInput;

        ICEInputDescription &snap = ICEInputDescriptions[eICE_INPUT_SNAP];
        bool isSnap = InputCalculateDelta(snap.nInputType, snap.nIncButton, snap.nDecButton, snap.fIncDecSpeed, snap.fIncDecAccel, snap.fIncDecDecel) > 0.1f;
        mICEAuthor->MoveParameter(delta, isSnap);

        if (state == eICE_STATE_SELECTED_END_KEY &&
            mICEAuthor->GetCurrentInterval(eICE_CHANNEL_MAIN) == mICEAuthor->GetNumIntervals(eICE_CHANNEL_MAIN) - 1)
        {
            mICEAuthor->ChangeTakeLength(delta);
        }

        // Keep the parameter on the selected key.
        float intervalStart;
        float intervalEnd;
        mICEAuthor->GetIntervalBracket(mICEAuthor->GetCurrentInterval(), &intervalStart, &intervalEnd);
        mICEAuthor->SetParameter(mICEAuthor->IsEndKeyState(-1) ? intervalEnd : intervalStart, false);
        mICEAuthor->AdjustZoomRange();

        // Tangent scaling, once per distinct tangent scale element of the current channel's key
        // elements (the list starts with kNoElementID so that elements without one are skipped).
        ICEChannelDescription *channel = &ICEChannelDescriptions[TheICEManager.GetChannelManager()->GetCurrentChannelID()];
        int *tangentScales = new int[TheICEElementManager.GetNumElements()];
        int numTangentScales = 1;
        tangentScales[0] = kNoElementID;

        for (int key = 0; key < channel->NumKeyElements; key++)
        {
            int tangentScale = TheICEElementManager.GetElementDescByIndex(channel->KeyElements[key])->GetTangentScale();

            bool isListed = false;
            for (int listed = 0; listed < numTangentScales; listed++)
            {
                if (tangentScale == tangentScales[listed])
                {
                    isListed = true;
                    break;
                }
            }

            if (!isListed)
            {
                tangentScales[numTangentScales++] = tangentScale;

                ICEInputDescription &scale = ICEInputDescriptions[eICE_INPUT_TANGENT_SCALE];
                ChangeKeyElementValue(tangentScale, InputCalculateDelta(scale.nInputType, scale.nIncButton, scale.nDecButton, scale.fIncDecSpeed, scale.fIncDecAccel, scale.fIncDecDecel));
            }
        }

        delete[] tangentScales;
        break;
    }

    case eICE_STATE_EDIT_START_KEY:
    case eICE_STATE_EDIT_END_KEY:
        ChangeKeyElementValues();
        break;

    case eICE_STATE_ASSEMBLY_EDIT_START:
    case eICE_STATE_ASSEMBLY_EDIT_END:
    {
        // Slip the selected assembly key; slipping the last end key changes the assembly length.
        ICEInputDescription &move = ICEInputDescriptions[eICE_INPUT_TIMELINE_MOVE];
        float moveInput = InputCalculateDelta(move.nInputType, move.nIncButton, move.nDecButton, move.fIncDecSpeed, move.fIncDecAccel, move.fIncDecDecel);
        float speed = mICEAuthor->GetShuttleSpeed();
        float delta = speed * moveInput;
        mShuttleSpeed = speed;
        mICEAuthor->SlipParameter(delta);

        if (state == eICE_STATE_ASSEMBLY_EDIT_END &&
            mICEAuthor->GetCurrentInterval(eICE_CHANNEL_ASSEMBLY) == mICEAuthor->GetNumIntervals(eICE_CHANNEL_ASSEMBLY) - 1)
        {
            mICEAuthor->ChangeAssemTakeLength(delta);
        }

        float intervalStart;
        float intervalEnd;
        mICEAuthor->GetIntervalBracket(mICEAuthor->GetCurrentInterval(), &intervalStart, &intervalEnd);
        mICEAuthor->SetParameter(mICEAuthor->IsEndKeyState(-1) ? intervalEnd : intervalStart, false);
        mICEAuthor->AdjustZoomRange();
        break;
    }

    default:
        break;
    }

    // States that edit the take re-evaluate it at the current parameter.
    if (state == eICE_STATE_INTERVAL_SETTINGS || state == eICE_STATE_SELECTED_START_KEY || state == eICE_STATE_SELECTED_END_KEY ||
        state == eICE_STATE_EDIT_START_KEY || state == eICE_STATE_EDIT_END_KEY)
    {
        mICEAuthor->SetParameter(mICEAuthor->GetParameter(), true);
    }

    if (state == eICE_STATE_SCRUBBER || state == eICE_STATE_SELECTED_START_KEY || state == eICE_STATE_SELECTED_END_KEY)
        mICEAuthor->SetSceneTime(mICEAuthor->GetParameter() * mICEAuthor->GetParameterLength());
}

namespace ICE {

/**
  \brief Prints a joypad action and its value (debug output of JoyHandler).
  \param action  eJoyAtion received.
  \param data    Its value.
*/
// 0x83943140
static void DebugPrintJoyHandler(int action, float data)
{
    bool isFound = false;

    for (unsigned int entry = 0; entry < sizeof(DebugJoyHandler) / sizeof(DebugJoyHandler[0]); entry++)
    {
        if (action == DebugJoyHandler[entry].action)
        {
            isFound = true;
            printf("ICE DEBUG: Joy Event %s Data %f\n", DebugJoyHandler[entry].name, data);
        }
    }

    if (!isFound)
        printf("ICE DEBUG: Joy Event %d Data %f NOT FOUND\n", action, data);
}

} // namespace ICE

/**
  \brief Reads every pending joypad action from the input handler and runs it in the current author
         state: browser and confirmation menus, playback, scrubbing and key editing, interval
         settings, copy and channel selection, assembly marking and editing.
*/
// 0x83950480
void ICEController::JoyHandler()
{
    if (mInputHandler == NULL)
        return;

    mInputHandler->InitializeInputs();

    while (mInputHandler->HasMoreInputs())
    {
        float data = 0.0f;
        int action = ICE_NULL_ACTION;
        mInputHandler->GetInput(action, data);

        if (gDebugPrintJoyHandler)
            DebugPrintJoyHandler(action, data);

        if (action >= ICE_ACTION_START && action <= ICE_ACTION_RIGHTSTICK_UP)
        {
            ICEContext *context = TheICEContextManager.GetContextByIndex(mICEAuthor->GetContextIndex());
            int state = mICEAuthor->GetState();
            SetJoyVelocities(action, data);

            switch (state)
            {
            case eICE_STATE_BROWSER:
            {
                ICEWidgetMenu *browser = mWidgetMenus[eICE_MENU_BROWSER];
                int line = browser->GetSelectedItemIndex();
                int option = GetBrowseMenuIndexOffset(line) + line;

                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                    switch (option)
                    {
                    case eICE_BROWSE_TAKE_DELETE:
                        if (mICEAuthor->GetNumTakesInCurrentGroup() > 0)
                        {
                            SetState(eICE_STATE_DELETE_CONFIRM);
                            mWidgetMenus[eICE_MENU_DELETE_CONFIRM]->SetSelectedItemIndex(eICE_DELETE_CONFIRM_NO);
                        }
                        break;
                    case eICE_BROWSE_ASSEMBLY_DELETE:
                        if (mICEAuthor->GetNumAssemblyTakesInCurrentGroup() > 0)
                        {
                            SetState(eICE_STATE_DELETE_CONFIRM);
                            mWidgetMenus[eICE_MENU_DELETE_CONFIRM]->SetSelectedItemIndex(eICE_DELETE_CONFIRM_NO);
                        }
                        break;
                    case eICE_BROWSE_SAVE:
                        SaveDataToFile();
                        break;
                    default:
                        Load();
                        break;
                    }
                    break;

                case ICE_ACTION_NORTH_PRESS:
                    // Toggles ICE Lite (shown on the browser status line).
                    mBrowseStatusTimer = 64;
                    mIceLite = !mIceLite;
                    browser->SetSelectedItemIndex(0);
                    break;

                case ICE_ACTION_DOWN_PRESS:
                case ICE_ACTION_UP_PRESS:
                    if (action == ICE_ACTION_UP_PRESS)
                        browser->MoveUp();
                    else
                        browser->MoveDown();

                    if (IsAssemblyMode())
                        mICEAuthor->LoadCurrentAssembly();
                    else
                        mICEAuthor->LoadCurrentTake();
                    break;
                }
                break;
            }

            case eICE_STATE_EXIT_CONFIRM:
            {
                ICEWidgetMenu *confirm = mWidgetMenus[eICE_MENU_EXIT_CONFIRM];
                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                    switch (confirm->GetSelectedItemIndex())
                    {
                    case eICE_EXIT_SAVE:
                        if (IsAssemblyMode())
                            mICEAuthor->CommitCurrentAssembly();
                        else
                            mICEAuthor->CommitCurrentTake();
                        SetState(eICE_STATE_BROWSER);
                        break;

                    case eICE_EXIT_DISCARD:
                        // Back to the browser, reloading the stored take over the edits.
                        SetState(eICE_STATE_BROWSER);
                        if (IsAssemblyMode())
                            mICEAuthor->LoadCurrentAssembly();
                        else
                            mICEAuthor->LoadCurrentTake();
                        break;

                    case eICE_CANCEL_RESET_TAKE:
                    {
                        // Restarts from an empty take as long as the scene, and goes on editing.
                        mICEAuthor->ClearEditTake();
                        ICEScene *scene = TheICESceneManager->GetActiveScene();
                        if (scene != NULL)
                            mICEAuthor->SetParameterLength(scene->GetTimeTotalLength());

                        if (IsAssemblyMode())
                            SetState(mIceLite ? eICE_STATE_ASSEMBLY_EDIT : eICE_STATE_ASSEMBLY_MARK);
                        else
                            SetState(eICE_STATE_SCRUBBER);
                        break;
                    }
                    }
                    break;

                case ICE_ACTION_NORTH_PRESS:
                    // Cancel: back to editing.
                    if (IsAssemblyMode())
                        SetState(mIceLite ? eICE_STATE_ASSEMBLY_EDIT : eICE_STATE_ASSEMBLY_MARK);
                    else
                        SetState(eICE_STATE_SCRUBBER);
                    break;

                case ICE_ACTION_DOWN_PRESS:
                    confirm->MoveDown();
                    break;

                case ICE_ACTION_UP_PRESS:
                    confirm->MoveUp();
                    break;
                }
                break;
            }

            case eICE_STATE_DELETE_CONFIRM:
            {
                ICEWidgetMenu *confirm = mWidgetMenus[eICE_MENU_DELETE_CONFIRM];
                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                    switch (confirm->GetSelectedItemIndex())
                    {
                    case eICE_DELETE_CONFIRM_NO:
                        SetState(eICE_STATE_BROWSER);
                        break;

                    case eICE_DELETE_CONFIRM_YES:
                        if (IsAssemblyMode())
                        {
                            mICEAuthor->DeleteCurrentAssembly();
                            mICEAuthor->LoadCurrentAssembly();
                        }
                        else
                        {
                            mICEAuthor->DeleteCurrentTake();
                            mICEAuthor->LoadCurrentTake();
                        }
                        SetState(eICE_STATE_BROWSER);
                        break;
                    }
                    break;

                case ICE_ACTION_NORTH_PRESS:
                    SetState(eICE_STATE_BROWSER);
                    break;

                case ICE_ACTION_DOWN_PRESS:
                    confirm->MoveDown();
                    break;

                case ICE_ACTION_UP_PRESS:
                    confirm->MoveUp();
                    break;
                }
                break;
            }

            case eICE_STATE_LENGTH_CONFIRM:
            {
                ICEWidgetMenu *confirm = mWidgetMenus[eICE_MENU_LENGTH_CONFIRM];
                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                {
                    int choice = confirm->GetSelectedItemIndex();
                    if (choice == eICE_LENGTH_CONFIRM_NO || choice == eICE_LENGTH_CONFIRM_YES)
                    {
                        if (choice == eICE_LENGTH_CONFIRM_YES)
                            AdjustSceneLength();

                        if (IsAssemblyMode())
                            SetState(mIceLite ? eICE_STATE_ASSEMBLY_EDIT : eICE_STATE_ASSEMBLY_MARK);
                        else
                            SetState(eICE_STATE_SCRUBBER);

                        mICEAuthor->SetParameter(mICEAuthor->GetParameter(), true);
                    }
                    break;
                }

                case ICE_ACTION_NORTH_PRESS:
                    SetState(eICE_STATE_BROWSER);
                    break;

                // The first line is the question: the selection skips it.
                case ICE_ACTION_DOWN_PRESS:
                    confirm->MoveDown();
                    if (confirm->GetSelectedItemIndex() == eICE_LENGTH_CONFIRM_DESC)
                        confirm->MoveDown();
                    break;

                case ICE_ACTION_UP_PRESS:
                    confirm->MoveUp();
                    if (confirm->GetSelectedItemIndex() == eICE_LENGTH_CONFIRM_DESC)
                        confirm->MoveUp();
                    break;
                }
                break;
            }

            case eICE_STATE_PLAYING_ANIMATION:
                if (action == ICE_ACTION_R1_PRESS)
                {
                    // Stop playback.
                    if (TheICERenderer->IsTakingScreenshotFrames())
                    {
                        TheICERenderer->StopTakingScreenshotFrames();
                        printf("ICE INFO: ScreenShot frame by frame ENDED\n");
                    }

                    if (context->GetSceneBased())
                    {
                        ICEScene *scene = TheICESceneManager->GetActiveScene();
                        if (scene != NULL && scene->IsPlaying())
                            scene->Pause();
                    }

                    SetState(eICE_STATE_SCRUBBER);
                }
                else if (action == ICE_ACTION_L3_PRESS)
                {
                    NextInterfaceStatus();
                }
                break;

            case eICE_STATE_SCRUBBER:
                switch (action)
                {
                case ICE_ACTION_NORTH_PRESS:
                    if (mIceLite)
                        SetState(eICE_STATE_BROWSER);
                    else
                        SetState(eICE_STATE_EXIT_CONFIRM);
                    break;

                case ICE_ACTION_DOWN_PRESS:
                    // Inserts a key, a hard cut while R2 is held.
                    if (!mIceLite)
                    {
                        if (GetJoyVelocities(ICE_ACTION_R2) <= 0.0f)
                            mICEAuthor->Insert(false);
                        else
                            mICEAuthor->Insert(true);
                    }
                    break;

                case ICE_ACTION_L1_PRESS:
                    if (!mICEAuthor->Undo())
                        printf("ICE INFO: Nothing to undo!\n");
                    break;

                case ICE_ACTION_R1_PRESS:
                    // Play; with R3 held before, every frame is saved as a screenshot.
                    if (mDoScreenshotStream)
                    {
                        mDoScreenshotStream = false;
                        TheICERenderer->StartTakingScreenshotFrames();
                        printf("ICE INFO: ScreenShot frame by frame STARTED\n");
                    }
                    SetState(eICE_STATE_PLAYING_ANIMATION);
                    break;

                case ICE_ACTION_L3_PRESS:
                    NextInterfaceStatus();
                    break;

                case ICE_ACTION_R3:
                    mDoScreenshotStream = true;
                    break;

                case ICE_ACTION_R3_RELEASE:
                    mDoScreenshotStream = false;
                    printf("ICE INFO: ScreenShot START\n");
                    TheICERenderer->StartScreenShot();
                    SetState(eICE_STATE_SCREENSHOT);
                    break;
                }

                // Key editing, outside ICE Lite and when the current channel has keys.
                if (!mIceLite && mICEAuthor->GetNumKeys() != 0)
                {
                    switch (action)
                    {
                    case ICE_ACTION_SOUTH_PRESS:
                        SetState(eICE_STATE_INTERVAL_SETTINGS);
                        mWidgetMenus[eICE_MENU_INTERVAL_SETTING]->SetSelectedItemIndex(0);
                        break;

                    case ICE_ACTION_WEST_PRESS:
                        mICEAuthor->JumpToPreviousKey();
                        break;

                    case ICE_ACTION_EAST_PRESS:
                        mICEAuthor->JumpToNextKey();
                        break;

                    case ICE_ACTION_UP_PRESS:
                        mICEAuthor->DeleteLeftSideKey();
                        break;

                    // Holding left/right selects the key before/after the parameter.
                    case ICE_ACTION_LEFT:
                        if (data > 0.0f)
                            SetState(eICE_STATE_SELECTED_START_KEY);
                        break;

                    case ICE_ACTION_RIGHT:
                        if (data > 0.0f)
                            SetState(eICE_STATE_SELECTED_END_KEY);
                        break;
                    }
                }
                break;

            case eICE_STATE_ASSEMBLY_MARK:
                switch (action)
                {
                case ICE_ACTION_NORTH_PRESS:
                    // Clears the marks first, leaves on a second press.
                    if (mWidgetMainBar->IsMarkedIn() || mWidgetMainBar->IsMarkedOut())
                        mWidgetMainBar->ResetMarkingParam();
                    else if (mIceLite)
                        SetState(eICE_STATE_BROWSER);
                    else
                        SetState(eICE_STATE_EXIT_CONFIRM);
                    break;

                case ICE_ACTION_WEST_PRESS:
                    mICEAuthor->JumpToPreviousKey();
                    break;

                case ICE_ACTION_EAST_PRESS:
                    mICEAuthor->JumpToNextKey();
                    break;

                case ICE_ACTION_DOWN_PRESS:
                {
                    // Marks the segment of the sub take to insert: mark in, then mark out (a mark out
                    // before the mark in moves the mark in); a third press starts again.
                    float parameter = mICEAuthor->GetParameter();
                    int frame = mICEAuthor->GetSubTakeFrameNum(mICEAuthor->GetParameter());

                    if (mWidgetMainBar->IsMarkedIn() && mWidgetMainBar->IsMarkedOut())
                    {
                        mWidgetMainBar->ResetMarkingParam();
                        ResetMarkedParams();
                        mWidgetMainBar->SetMarkIn(parameter, frame);
                    }
                    else if (mWidgetMainBar->IsMarkedIn())
                    {
                        mWidgetMainBar->SetMarkOut(parameter, frame);
                        SetMarkedParams(mWidgetMainBar->GetMarkedIn(), mWidgetMainBar->GetMarkedOut());
                    }
                    else
                    {
                        mWidgetMainBar->SetMarkIn(parameter, frame);
                    }
                    break;
                }

                case ICE_ACTION_R2_PRESS:
                    SetState(eICE_STATE_ASSEMBLY_EDIT);
                    mWidgetMainBar->ResetMarkingParam();
                    break;

                case ICE_ACTION_L3_PRESS:
                    NextInterfaceStatus();
                    break;
                }
                break;

            case eICE_STATE_ASSEMBLY_EDIT:
                switch (action)
                {
                case ICE_ACTION_NORTH_PRESS:
                    if (mIceLite)
                        SetState(eICE_STATE_BROWSER);
                    else
                        SetState(eICE_STATE_EXIT_CONFIRM);
                    break;

                case ICE_ACTION_R1_PRESS:
                    SetState(eICE_STATE_ASSEMBLY_EDIT_PLAYING);
                    break;

                case ICE_ACTION_L3_PRESS:
                    NextInterfaceStatus();
                    break;
                }

                if (!mIceLite)
                {
                    switch (action)
                    {
                    case ICE_ACTION_WEST_PRESS:
                        mICEAuthor->JumpToPreviousKey();
                        break;

                    case ICE_ACTION_EAST_PRESS:
                        mICEAuthor->JumpToNextKey();
                        break;

                    case ICE_ACTION_DOWN_PRESS:
                        // Inserts the segment marked in the assembly mark state, scaled from the sub
                        // take's parameter range to the assembly's.
                        if (IsMarked() &&
                            mICEAuthor->InsertTakeSegment(mMarkedParams[0], (mMarkedParams[1] - mMarkedParams[0]) * mICEAuthor->GetSubAssemRatio()))
                        {
                            ResetMarkedParams();
                        }
                        break;

                    case ICE_ACTION_UP_PRESS:
                        mICEAuthor->DeleteTakeSegment();
                        break;

                    case ICE_ACTION_LEFT:
                        if (data > 0.0f)
                            SetState(eICE_STATE_ASSEMBLY_EDIT_START);
                        break;

                    case ICE_ACTION_RIGHT:
                        if (data > 0.0f)
                            SetState(eICE_STATE_ASSEMBLY_EDIT_END);
                        break;

                    case ICE_ACTION_R2_PRESS:
                        SetState(eICE_STATE_ASSEMBLY_MARK);
                        break;
                    }
                }
                break;

            case eICE_STATE_ASSEMBLY_EDIT_PLAYING:
                if (action == ICE_ACTION_R1_PRESS)
                {
                    if (context->GetSceneBased())
                    {
                        ICEScene *scene = TheICESceneManager->GetActiveScene();
                        if (scene != NULL && scene->IsPlaying())
                            scene->Pause();
                    }

                    SetState(eICE_STATE_ASSEMBLY_EDIT);
                }
                else if (action == ICE_ACTION_L3_PRESS)
                {
                    NextInterfaceStatus();
                }
                break;

            case eICE_STATE_INTERVAL_SETTINGS:
            {
                ICEWidgetMenu *settings = mWidgetMenus[eICE_MENU_INTERVAL_SETTING];
                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                case ICE_ACTION_NORTH_PRESS:
                    SetState(eICE_STATE_SCRUBBER);
                    break;

                case ICE_ACTION_DOWN_PRESS:
                    settings->MoveDown();
                    break;

                case ICE_ACTION_UP_PRESS:
                    settings->MoveUp();
                    break;

                case ICE_ACTION_LEFT_PRESS:
                case ICE_ACTION_RIGHT_PRESS:
                {
                    // Steps the selected interval element of the current interval through its values.
                    int inc = -1;
                    if (action != ICE_ACTION_LEFT_PRESS)
                        inc = 1;

                    const char *elementName = settings->GetValueAt(settings->GetSelectedItemIndex(), 0);
                    int element = TheICEElementManager.GetElementIndexByDisplayName(TheICEManager.GetChannelManager()->GetCurrentChannelID(), elementName);
                    if (element == -1)
                        break;

                    ICEElementDesc *elementDesc = TheICEElementManager.GetElementDescByIndex(element);

                    ICEScene *scene = TheICESceneManager->GetActiveScene();
                    unsigned int sceneHash = 0;
                    if (scene != NULL)
                        sceneHash = scene->GetSceneHash();

                    int value = mICEAuthor->GetValueInt(element);
                    int newValue;
                    if (element == eICE_INTERVAL_AVATAR_EYE || element == eICE_INTERVAL_AVATAR_LOOK)
                    {
                        // Avatars: 0 for none, then one per avatar of the scene, up to the element's maximum.
                        unsigned int maxAvatar = elementDesc->GetMaxUnsignedInt();
                        int numAvatars = TheICESceneManager->GetAvatarCount();
                        newValue = SignedMod(value + inc, Min(maxAvatar, numAvatars + 1));
                    }
                    else if (elementDesc->GetTokensType() == 1)
                    {
                        // Values the channel manager knows for the scene (e.g. its markers).
                        newValue = TheICEManager.GetChannelManager()->GetCurrentRelativeValue(sceneHash, element, value, inc);
                    }
                    else
                    {
                        newValue = SignedMod(value + inc, TheICEElementManager.GetElementDescByIndex(element)->GetNumTokens());
                    }

                    // A changed setting makes both ends of the interval hard cuts.
                    if (value != newValue)
                    {
                        mICEAuthor->Harden(mICEAuthor->GetCurrentInterval(), 0);
                        mICEAuthor->Harden(mICEAuthor->GetCurrentInterval(), 1);
                    }

                    // A new eye/look space or avatar converts the interval's positions to it.
                    switch (element)
                    {
                    case eICE_INTERVAL_AVATAR_EYE:
                        mICEAuthor->SwitchEyeSpace(mICEAuthor->GetCurrentInterval(eICE_CHANNEL_MAIN), mICEAuthor->GetCurrentEyeSpace(), newValue);
                        break;
                    case eICE_INTERVAL_AVATAR_LOOK:
                        mICEAuthor->SwitchLookSpace(mICEAuthor->GetCurrentInterval(eICE_CHANNEL_MAIN), mICEAuthor->GetCurrentLookSpace(), newValue);
                        break;
                    case eICE_INTERVAL_SPACE_EYE:
                        mICEAuthor->SwitchEyeSpace(mICEAuthor->GetCurrentInterval(eICE_CHANNEL_MAIN), newValue, mICEAuthor->GetCurrentEyeAvatar());
                        break;
                    case eICE_INTERVAL_SPACE_LOOK:
                        mICEAuthor->SwitchLookSpace(mICEAuthor->GetCurrentInterval(eICE_CHANNEL_MAIN), newValue, mICEAuthor->GetCurrentLookAvatar());
                        break;
                    }

                    mICEAuthor->SetValue(element, mICEAuthor->GetCurrentInterval(), ICEValue(newValue));
                    break;
                }
                }
                break;
            }

            case eICE_STATE_SELECTED_START_KEY:
            case eICE_STATE_SELECTED_END_KEY:
            {
                bool isEndKey = state != eICE_STATE_SELECTED_START_KEY;
                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                    // Edit the selected key; the main channel is edited in bubble coordinates.
                    SetState(isEndKey ? eICE_STATE_EDIT_END_KEY : eICE_STATE_EDIT_START_KEY);
                    if (TheICEManager.GetChannelManager()->GetCurrentChannelID() == eICE_CHANNEL_MAIN)
                        ToBubble();
                    break;

                case ICE_ACTION_WEST_PRESS:
                    mICEAuthor->SetState(eICE_STATE_SELECT_COPY_MODE);
                    mWidgetMenus[eICE_MENU_COPY]->SetSelectedItemIndex(0);
                    break;

                case ICE_ACTION_EAST_PRESS:
                    mICEAuthor->PasteKeyElements();
                    break;

                // Releasing the direction that selected the key deselects it.
                case ICE_ACTION_LEFT:
                    if (data == 0.0f && state == eICE_STATE_SELECTED_START_KEY)
                        SetState(eICE_STATE_SCRUBBER);
                    break;

                case ICE_ACTION_RIGHT:
                    if (data == 0.0f && state == eICE_STATE_SELECTED_END_KEY)
                        SetState(eICE_STATE_SCRUBBER);
                    break;

                case ICE_ACTION_R2_PRESS:
                    mICEAuthor->ToggleKey();
                    break;
                }
                break;
            }

            case eICE_STATE_EDIT_START_KEY:
            case eICE_STATE_EDIT_END_KEY:
                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                    SetState(eICE_STATE_SCRUBBER);
                    break;

                case ICE_ACTION_NORTH:
                    // Held: edits move the look point and the eye follows (see FromBubble).
                    mShiftPressed = data > 0.1f;
                    break;

                case ICE_ACTION_L3_PRESS:
                    mIsTargetBoxShown = !mIsTargetBoxShown;
                    break;

                case ICE_ACTION_R3:
                    // Re-centres the edited point (the eye, or the look point while shifted) on its
                    // space's origin, then recomputes the bubble view.
                    if (TheICEManager.GetChannelManager()->GetCurrentChannelID() == eICE_CHANNEL_MAIN)
                    {
                        unsigned char space = mShiftPressed ? mICEAuthor->GetCurrentLookSpace() : mICEAuthor->GetCurrentEyeSpace();
                        if (space == eICE_PLAYER_SPACE || space == eICE_HYBRID_SPACE)
                        {
                            mICEAuthor->SetKeyElementValue(eICE_KEY_LOOK_X, 0.0f);
                            mICEAuthor->SetKeyElementValue(eICE_KEY_LOOK_Y, 0.0f);
                            ToBubble();
                        }
                        else if (space == eICE_SCENE_SPACE || space == eICE_WORLD_SPACE)
                        {
                            if (mShiftPressed)
                            {
                                mICEAuthor->SetKeyElementValue(eICE_KEY_LOOK_X, 0.0f);
                                mICEAuthor->SetKeyElementValue(eICE_KEY_LOOK_Y, 0.0f);
                            }
                            else
                            {
                                mICEAuthor->SetKeyElementValue(eICE_KEY_EYE_X, 0.0f);
                                mICEAuthor->SetKeyElementValue(eICE_KEY_EYE_Y, 0.0f);
                            }
                            ToBubble();
                        }
                    }
                    break;
                }
                break;

            case eICE_STATE_SELECT_COPY_MODE:
                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                    mICEAuthor->CopyKeyElements();
                    SetState(eICE_STATE_SCRUBBER);
                    break;

                case ICE_ACTION_DOWN_PRESS:
                    mWidgetMenus[eICE_MENU_COPY]->MoveDown();
                    break;

                case ICE_ACTION_UP_PRESS:
                    mWidgetMenus[eICE_MENU_COPY]->MoveUp();
                    break;

                case ICE_ACTION_LEFT_PRESS:
                case ICE_ACTION_RIGHT_PRESS:
                {
                    // Toggles whether the selected key element is copied.
                    int line = mWidgetMenus[eICE_MENU_COPY]->GetSelectedItemIndex();
                    ICEChannelDescription *channel = &ICEChannelDescriptions[TheICEManager.GetChannelManager()->GetCurrentChannelID()];
                    if (line < channel->NumKeyElements)
                        TheICEElementManager.ToggleCopyMask(channel->KeyElements[line]);
                    break;
                }
                }
                break;

            case eICE_STATE_SELECT_CHANNEL_MODE:
                switch (action)
                {
                case ICE_ACTION_SOUTH_PRESS:
                    SetState(eICE_STATE_SCRUBBER);
                    break;

                case ICE_ACTION_DOWN_PRESS:
                    mWidgetMenus[eICE_MENU_CHANNEL]->MoveDown();
                    break;

                case ICE_ACTION_UP_PRESS:
                    mWidgetMenus[eICE_MENU_CHANNEL]->MoveUp();
                    break;

                case ICE_ACTION_LEFT_PRESS:
                case ICE_ACTION_RIGHT_PRESS:
                    TheICEManager.GetChannelManager()->ToggleVisibilityByIndex(mWidgetMenus[eICE_MENU_CHANNEL]->GetSelectedItemIndex());
                    break;
                }
                break;

            case eICE_STATE_ASSEMBLY_EDIT_START:
            case eICE_STATE_ASSEMBLY_EDIT_END:
                // Releasing the direction that selected the assembly key deselects it.
                if ((action == ICE_ACTION_LEFT && data == 0.0f && state == eICE_STATE_ASSEMBLY_EDIT_START) ||
                    (action == ICE_ACTION_RIGHT && data == 0.0f && state == eICE_STATE_ASSEMBLY_EDIT_END))
                {
                    SetState(eICE_STATE_ASSEMBLY_EDIT);
                }
                break;
            }
        }

        mInputHandler->ClearProcessedInput();
    }
}

/**
  \brief Rescales the camera group and the edited take (or assembly sub take) to the active scene's
         new length.
*/
// 0x8394BB78
void ICEController::AdjustSceneLength()
{
    if (TheICESceneManager->GetActiveScene() == NULL)
        return;

    float sceneLength = TheICESceneManager->GetActiveScene()->GetTimeTotalLength();

    printf("ICE INFO: Fixing Camera Group length (%f) to match the new scene length (%f)\n", mICEAuthor->GetParameterLength(), sceneLength);
    mICEAuthor->ScaleCameraGroupLength(sceneLength);

    if (IsAssemblyMode())
    {
        printf("ICE INFO: Fixing assembly take length (%f) to match new scene length (%f)\n", mICEAuthor->GetSubTakeParamLength(), sceneLength);
        mICEAuthor->ScaleTakeLengthInAssembly(mICEAuthor->GetEditTake(), sceneLength);
    }
    else
    {
        printf("ICE INFO: Fixing take length (%f) to match new scene length (%f)\n", mICEAuthor->GetParameterLength(), sceneLength);
        mICEAuthor->ScaleTakeLength(mICEAuthor->GetEditTake(), sceneLength);
    }

    // An assembly keeps its own length, unless it still has the default length 1.
    if (!IsAssemblyMode() || mICEAuthor->GetParameterLength() == 1.0f)
        mICEAuthor->SetParameterLength(sceneLength);
}

/**
  \brief Tells whether the active scene's length no longer matches the edited take, so that the user
         has to confirm a rescale (contexts that are not scene based never ask).
  \return  true when the lengths differ by more than 0.03 seconds (about a frame).
*/
// 0x83947920
bool ICEController::ConfirmSceneLength()
{
    bool isLengthChanged = false;

    if (TheICEContextManager.GetContextByIndex(mICEAuthor->GetContextIndex())->GetSceneBased())
    {
        float sceneLength = TheICESceneManager->GetActiveScene()->GetTimeTotalLength();
        if (sceneLength <= 0.0f)
        {
            mICEAuthor->SetParameterLength(0.0f);
            return isLengthChanged;
        }

        float takeLength = IsAssemblyMode() ? mICEAuthor->GetSubTakeParamLength() : mICEAuthor->GetParameterLength();
        if (Abs(takeLength - sceneLength) > 0.03f)
            isLengthChanged = true;
    }

    return isLengthChanged;
}

/**
  \brief Opens the browsed camera group for editing: loads its scene (the take is edited once the
         animation is in, see the loading state in Update), or edits right away for contexts that
         are not scene based. Failures go to the browser status line.
*/
// 0x8394F580
void ICEController::Load()
{
    mBrowseStatusTimer = 64;
    mBrowseStatus = eICE_BROWSER_OK;

    ICEGroup *group = TheICEContextManager.GetCameraGroupByIndex(mICEAuthor->GetContextIndex(), mICEAuthor->GetHandleIndex());
    if (group == NULL)
    {
        mBrowseStatus = eICE_BROWSER_ERROR;
        StrCpy(mBrowseStatusMsg, "CAMERA GROUP IS NOT DEFINED!");
        return;
    }

    if (!TheICEContextManager.GetContextByIndex(mICEAuthor->GetContextIndex())->GetSceneBased())
    {
        TheICESceneManager->ReleaseScene();
        mBrowseStatus = eICE_BROWSER_OK;

        if (IsAssemblyMode())
            SetState(mIceLite ? eICE_STATE_ASSEMBLY_EDIT : eICE_STATE_ASSEMBLY_MARK);
        else
            SetState(eICE_STATE_SCRUBBER);

        TheICEManager.GetChannelManager()->OnTakeSetup();
    }
    else if (TheICESceneManager->LoadScene(group->GetHandle(), mICEAuthor->GetMarkerIndex()))
    {
        SetState(eICE_STATE_LOADING_ANIMATION);
        mAnimationLoadingTimer = 10800;  // frames to wait for the animation: 6 minutes at 30 fps
        TheICEManager.GetChannelManager()->OnTakeSetup();
    }
    else
    {
        mBrowseStatus = eICE_BROWSER_ERROR;
        StrCpy(mBrowseStatusMsg, "ANIMATION SCENE NOT FOUND!");
        TheICEManager.GetChannelManager()->OnTakeSetup();
    }
}

/**
  \brief Tells whether the editor works on assemblies: an assembly line of the browser is selected,
         or ICE Lite browses an assembly.
  \return  true in assembly mode.
*/
// 0x839431D8
bool ICEController::IsAssemblyMode()
{
    int line = mWidgetMenus[eICE_MENU_BROWSER]->GetSelectedItemIndex();

    // The browser lines of the assembly options (the option minus its line offset).
    bool isAssemblyLine = line == eICE_BROWSE_ASSEMBLY - GetBrowseMenuIndexOffset(eICE_BROWSE_ASSEMBLY) ||
                          line == eICE_BROWSE_ASSEMBLY_DELETE - GetBrowseMenuIndexOffset(eICE_BROWSE_ASSEMBLY_DELETE);

    return isAssemblyLine || (mIceLite && mIceLiteAssembly);
}

/**
  \brief Fills and draws the two time bars. The main bar shows the intervals of the current channel
         (of the main channel in assembly mode) with interpolation and space colours, the reference
         bar those of the main channel (of the assembly channel in assembly mode); both get the
         parameter cursor, zoom range, frame numbers and the per-state extras (scrub speed, frame
         rate, edit marks, tangent lengths, assembly segment).
*/
// 0x8394BD48
void ICEController::RenderBars()
{
    int state = mICEAuthor->GetState();
    mWidgetMainBar->Reset();
    mWidgetRefBar->Reset();

    // Take (or assembly and sub take) numbers left of the bars.
    if (mInterfaceStatus != eICE_INTERFACE_TIMECODE)
    {
        if (IsAssemblyMode())
        {
            int assembly = mICEAuthor->GetAssemblyIndex();
            int subtake = mICEAuthor->GetCurrentSubtakeNum();
            if (state == eICE_STATE_ASSEMBLY_MARK)
                subtake = mICEAuthor->GetSelectedAssemblyTakeNum();

            if (subtake != -1)
                TheICERenderer->ScrShadowPrintf((int)(MAIN_BAR_X + 2.0f), (int)(MAIN_BAR_Y + 1.0f), &White, &Black, "T%d", subtake);
            TheICERenderer->ScrShadowPrintf((int)(MAIN_BAR_X + 2.0f), (int)(MAIN_BAR_Y + 30.0f), &White, &Black, "A%d", assembly);
            mWidgetMainBar->SetIconVisible(false);
        }
        else
        {
            TheICERenderer->ScrShadowPrintf((int)(MAIN_BAR_X + 2.0f), (int)(MAIN_BAR_Y + 30.0f), &White, &Black, "T%d", mICEAuthor->GetTakeIndex());
            TheICEManager.GetChannelManager()->SetCurrentIcon(mWidgetMainBar);
        }
    }

    // Main bar: one element per interval of the channel.
    int channel;
    if (IsAssemblyMode())
        channel = eICE_CHANNEL_MAIN;
    else
        channel = TheICEManager.GetChannelManager()->GetCurrentChannelID();

    int selectedInterval = mICEAuthor->GetCurrentInterval(channel);
    if (selectedInterval >= mICEAuthor->GetNumIntervals(channel))
        selectedInterval = 0;

    if (mInterfaceStatus != eICE_INTERFACE_TIMECODE)
    {
        if (mICEAuthor->GetNumIntervals(channel) == 0)
        {
            mWidgetMainBar->AddElement(0.0f);
            selectedInterval = 0;
        }
        else
        {
            // The interpolation (cubic or linear) element of the channel's first key element that has one.
            int cubicLinear = kNoElementID;
            ICEChannelDescription &channelDesc = ICEChannelDescriptions[channel];
            for (int key = 0; key < channelDesc.NumKeyElements; key++)
            {
                if (TheICEElementManager.GetElementDescByID(channelDesc.KeyElements[key])->GetCubicLinear() != kNoElementID)
                {
                    cubicLinear = TheICEElementManager.GetElementDescByID(channelDesc.KeyElements[key])->GetCubicLinear();
                    break;
                }
            }

            for (int interval = 0; interval < mICEAuthor->GetNumIntervals(channel); interval++)
            {
                mWidgetMainBar->AddElement(mICEAuthor->GetIntervalStart(channel, interval));

                bool isSelected = state >= eICE_STATE_SCRUBBER && interval == selectedInterval;

                // Borders: violet for cubic, cyan for linear interpolation (the main channel shows the
                // eye above and the look point below), grey for channels without one.
                const Vector4 *upperBorderColor;
                const Vector4 *lowerBorderColor;
                if (cubicLinear == kNoElementID)
                {
                    upperBorderColor = &Grey;
                    lowerBorderColor = &Grey;
                }
                else if (channel == eICE_CHANNEL_MAIN)
                {
                    upperBorderColor = mICEAuthor->GetValueInt(eICE_INTERVAL_CUBIC_EYE, interval) <= 0 ? &CyanLight : &VioletLight;
                    lowerBorderColor = mICEAuthor->GetValueInt(eICE_INTERVAL_CUBIC_LOOK, interval) <= 0 ? &CyanLight : &VioletLight;
                }
                else
                {
                    upperBorderColor = mICEAuthor->GetValueInt(cubicLinear, interval) <= 0 ? &CyanLight : &VioletLight;
                    lowerBorderColor = upperBorderColor;
                }

                // Fills: the eye and look space colours on the main channel, the channel's own colour
                // (green by default) on the others.
                const Vector4 *upperFillColor;
                const Vector4 *lowerFillColor;
                if (channel == eICE_CHANNEL_MAIN)
                {
                    upperFillColor = SpaceBarColors[mICEAuthor->GetEyeSpace(interval)][isSelected];
                    lowerFillColor = SpaceBarColors[mICEAuthor->GetLookSpace(interval)][isSelected];
                }
                else
                {
                    lowerFillColor = TheICEManager.GetChannelManager()->GetFillColorByID(channel, mICEAuthor->GetEditTake(), interval, isSelected);
                    if (lowerFillColor == NULL)
                        lowerFillColor = isSelected ? &GreenBright : &GreenDark;
                    upperFillColor = lowerFillColor;
                }

                mWidgetMainBar->SetUpperBorderColorForElem(interval, upperBorderColor);
                mWidgetMainBar->SetLowerBorderColorForElem(interval, lowerBorderColor);
                mWidgetMainBar->SetUpperFillColorForElem(interval, upperFillColor);
                mWidgetMainBar->SetLowerFillColorForElem(interval, lowerFillColor);

                if (mICEAuthor->IsHardCut(channel, interval, 1))
                    mWidgetMainBar->SetHardCut(interval);
            }
        }
    }

    // Main bar cursor, zoom range and frame numbers; assemblies count in sub take frames.
    float parameter;
    if (state == eICE_STATE_ASSEMBLY_EDIT || state == eICE_STATE_ASSEMBLY_EDIT_START || state == eICE_STATE_ASSEMBLY_EDIT_END ||
        state == eICE_STATE_ASSEMBLY_EDIT_PLAYING)
    {
        parameter = mICEAuthor->GetSubParameter();
    }
    else
    {
        parameter = mICEAuthor->GetParameter();
    }

    if (mInterfaceStatus != eICE_INTERFACE_TIMECODE)
        mWidgetMainBar->SetCursorPostion(parameter);

    float selectedStart = mICEAuthor->GetIntervalStart(channel, selectedInterval);
    float selectedEnd = mICEAuthor->GetIntervalEnd(channel, selectedInterval);

    float zoomStart;
    float zoomEnd;
    int cursorFrame;
    int startFrame;
    int endFrame;
    int selectedStartFrame;
    int selectedEndFrame;
    if (IsAssemblyMode())
    {
        mICEAuthor->GetAssemblyTakeParamLimits(zoomStart, zoomEnd);
        cursorFrame = mICEAuthor->GetSubTakeFrameNum(parameter);
        startFrame = mICEAuthor->GetSubTakeFrameNum(zoomStart);
        endFrame = mICEAuthor->GetSubTakeFrameNum(zoomEnd);
        selectedStartFrame = mICEAuthor->GetSubTakeFrameNum(selectedStart);
        selectedEndFrame = mICEAuthor->GetSubTakeFrameNum(selectedEnd);
    }
    else
    {
        mICEAuthor->GetParamLimits(zoomStart, zoomEnd);
        cursorFrame = mICEAuthor->GetFrameNum(parameter);
        startFrame = mICEAuthor->GetFrameNum(zoomStart);
        endFrame = mICEAuthor->GetFrameNum(zoomEnd);
        selectedStartFrame = mICEAuthor->GetFrameNum(selectedStart);
        selectedEndFrame = mICEAuthor->GetFrameNum(selectedEnd);
    }

    if (mInterfaceStatus != eICE_INTERFACE_TIMECODE)
    {
        mWidgetMainBar->SetZoomRange(zoomStart, zoomEnd);
        mWidgetMainBar->SetFrameNum(startFrame, endFrame, selectedStartFrame, selectedEndFrame, cursorFrame, selectedInterval);
    }

    // Main bar time line, scrub speed (seconds of take per second) and frame rate.
    float length = IsAssemblyMode() ? mICEAuthor->GetSubTakeParamLength() : mICEAuthor->GetParameterLength();
    float scrubbedTime = (parameter - mPreviousParameter) * mICEAuthor->GetParameterLength();
    float timeElapsed = TheICETimer->GetTimeElapsed();
    if (mInterfaceStatus == eICE_INTERFACE_TIMECODE)
    {
        if (state == eICE_STATE_PLAYING_ANIMATION || state == eICE_STATE_ASSEMBLY_EDIT_PLAYING)
            mWidgetMainBar->SetRealTimeInfo(mICEAuthor->GetRealTimeFrame(), 1.0f, ICE_FPS);
        else
            mWidgetMainBar->SetRealTimeInfo(parameter, length, ICE_FPS);
    }
    else
    {
        mWidgetMainBar->SetScrubSpeedMultiplier(mShuttleSpeedMultiplier);
        mWidgetMainBar->SetScrubSpeed(scrubbedTime / timeElapsed);
        mWidgetMainBar->SetFPS(TheICETimer->GetFrameRate());
        mWidgetMainBar->SetTimeInfo(parameter, length, ICE_FPS);
    }

    // Reference bar: the main channel's intervals in their space colours, or in assembly mode the
    // assembly channel's (green where an interval holds a sub take).
    int refChannel = IsAssemblyMode() ? eICE_CHANNEL_ASSEMBLY : eICE_CHANNEL_MAIN;
    int refSelectedInterval = selectedInterval;
    if (mInterfaceStatus != eICE_INTERFACE_TIMECODE)
    {
        refSelectedInterval = mICEAuthor->GetCurrentInterval(refChannel);
        if (refSelectedInterval >= mICEAuthor->GetNumIntervals(refChannel))
            refSelectedInterval = 0;

        if (mICEAuthor->GetNumIntervals(refChannel) != 0)
        {
            for (int interval = 0; interval < mICEAuthor->GetNumIntervals(refChannel); interval++)
            {
                mWidgetRefBar->AddElement(mICEAuthor->GetIntervalStart(refChannel, interval));

                bool isSelected = state >= eICE_STATE_SCRUBBER && interval == mICEAuthor->GetCurrentInterval(refChannel);

                if (refChannel != eICE_CHANNEL_MAIN)
                {
                    mWidgetRefBar->SetUpperBorderColorForElem(interval, &GreyBright);
                    mWidgetRefBar->SetLowerBorderColorForElem(interval, &GreyBright);

                    if (mICEAuthor->GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE, interval) != 0)
                    {
                        mWidgetRefBar->SetUpperFillColorForElem(interval, &Green);
                        mWidgetRefBar->SetLowerFillColorForElem(interval, &Green);
                    }
                    else
                    {
                        mWidgetRefBar->SetUpperFillColorForElem(interval, &Grey);
                        mWidgetRefBar->SetLowerFillColorForElem(interval, &Grey);
                    }
                }
                else
                {
                    mWidgetRefBar->SetUpperFillColorForElem(interval, SpaceBarColors[mICEAuthor->GetEyeSpace(interval)][isSelected]);
                    mWidgetRefBar->SetLowerFillColorForElem(interval, SpaceBarColors[mICEAuthor->GetLookSpace(interval)][isSelected]);

                    if (mICEAuthor->IsHardCut(eICE_CHANNEL_MAIN, interval, 1))
                        mWidgetRefBar->SetHardCut(interval);
                }
            }
        }
        else
        {
            mWidgetRefBar->AddElement(0.0f);

            if (refChannel == eICE_CHANNEL_ASSEMBLY)
            {
                mWidgetRefBar->SetUpperBorderColorForElem(0, &GreyBright);
                mWidgetRefBar->SetLowerBorderColorForElem(0, &GreyBright);
                mWidgetRefBar->SetUpperFillColorForElem(0, &Grey);
                mWidgetRefBar->SetLowerFillColorForElem(0, &Grey);
            }
        }
    }

    // Reference bar cursor, zoom range and frame numbers, in take frames.
    float refParameter = mICEAuthor->GetParameter();
    if (mInterfaceStatus != eICE_INTERFACE_TIMECODE)
        mWidgetRefBar->SetCursorPostion(mICEAuthor->GetParameter());

    float refZoomStart;
    float refZoomEnd;
    mICEAuthor->GetParamLimits(refZoomStart, refZoomEnd);
    if (mInterfaceStatus != eICE_INTERFACE_TIMECODE)
        mWidgetRefBar->SetZoomRange(refZoomStart, refZoomEnd);

    float refSelectedStart = mICEAuthor->GetIntervalStart(refChannel, refSelectedInterval);
    float refSelectedEnd = mICEAuthor->GetIntervalEnd(refChannel, refSelectedInterval);
    int refCursorFrame = mICEAuthor->GetFrameNum(refParameter);
    int refStartFrame = mICEAuthor->GetFrameNum(refZoomStart);
    int refEndFrame = mICEAuthor->GetFrameNum(refZoomEnd);
    int refSelectedStartFrame = mICEAuthor->GetFrameNum(refSelectedStart);
    int refSelectedEndFrame = mICEAuthor->GetFrameNum(refSelectedEnd);
    if (mInterfaceStatus != eICE_INTERFACE_TIMECODE)
        mWidgetRefBar->SetFrameNum(refStartFrame, refEndFrame, refSelectedStartFrame, refSelectedEndFrame, refCursorFrame, refSelectedInterval);

    // Assembly editing: the main bar's time line follows the assembly parameter, the scrub speed the
    // sub take.
    if (state == eICE_STATE_ASSEMBLY_EDIT || state == eICE_STATE_ASSEMBLY_EDIT_PLAYING)
    {
        float takeLength = mICEAuthor->GetParameterLength();
        float assemblyScrubbedTime = (refParameter - mPreviousParameter) * mICEAuthor->GetSubTakeParamLength();
        float scrubSpeed = assemblyScrubbedTime / TheICETimer->GetTimeElapsed();
        if (mInterfaceStatus == eICE_INTERFACE_TIMECODE)
        {
            if (state == eICE_STATE_PLAYING_ANIMATION || state == eICE_STATE_ASSEMBLY_EDIT_PLAYING)
                mWidgetMainBar->SetRealTimeInfo(mICEAuthor->GetRealTimeFrame(), 1.0f, ICE_FPS);
            else
                mWidgetMainBar->SetRealTimeInfo(refParameter, takeLength, ICE_FPS);
        }
        else
        {
            mWidgetMainBar->SetScrubSpeed(scrubSpeed);
            mWidgetMainBar->SetTimeInfo(refParameter, takeLength, ICE_FPS);
        }
    }

    // What each state shows on the bars; the editing states also draw the current channel's UI.
    if (mInterfaceStatus == eICE_INTERFACE_TIMECODE)
    {
        mWidgetMainBar->SetTimeVisible(true);
    }
    else
    {
        bool showsChannelUI = true;
        switch (state)
        {
        case eICE_STATE_PLAYING_ANIMATION:
        case eICE_STATE_SCRUBBER:
            mWidgetMainBar->SetCursorVisible(true);
            mWidgetMainBar->SetFrameNumVisible(true);
            mWidgetMainBar->SetTimeVisible(true);
            if (state == eICE_STATE_SCRUBBER)
                mWidgetMainBar->SetScrubInfoVisible(true);
            else
                mWidgetMainBar->SetFPSVisible(true);
            mWidgetRefBar->SetCursorVisible(true);
            mWidgetRefBar->SetFrameNumVisible(true);
            break;

        case eICE_STATE_ASSEMBLY_MARK:
            mWidgetMainBar->SetCursorVisible(true);
            mWidgetMainBar->SetFrameNumVisible(true);
            mWidgetMainBar->SetTimeVisible(true);
            mWidgetMainBar->SetScrubInfoVisible(true);
            mWidgetRefBar->SetFrameNumVisible(true);
            mWidgetRefBar->SetRangeBarVisible(true);
            break;

        case eICE_STATE_ASSEMBLY_EDIT:
        case eICE_STATE_ASSEMBLY_EDIT_PLAYING:
            // Length of the marked sub take segment, in assembly parameter units.
            mWidgetRefBar->SetTakeSegmentLength((mMarkedParams[1] - mMarkedParams[0]) * mICEAuthor->GetSubAssemRatio());
            mWidgetMainBar->SetFrameNumVisible(true);
            if (mICEAuthor->GetValueInt(eICE_INTERVAL_CONTAINS_SUBTAKE) != 0)
                mWidgetMainBar->SetCursorVisible(true);
            else
                mWidgetMainBar->SetCursorFrameVisible(false);
            mWidgetMainBar->SetTimeVisible(true);
            if (state == eICE_STATE_ASSEMBLY_EDIT)
                mWidgetMainBar->SetScrubInfoVisible(true);
            else
                mWidgetMainBar->SetFPSVisible(true);
            mWidgetRefBar->SetCursorVisible(true);
            mWidgetRefBar->SetFrameNumVisible(true);
            mWidgetRefBar->SetRangeBarVisible(true);
            break;

        case eICE_STATE_INTERVAL_SETTINGS:
            mWidgetMainBar->SetTimeVisible(true);
            break;

        case eICE_STATE_SELECTED_START_KEY:
        case eICE_STATE_SELECTED_END_KEY:
        {
            mWidgetMainBar->SetCursorVisible(true);
            mWidgetMainBar->SetCursorFrameVisible(true);
            mWidgetMainBar->SetTimeVisible(true);
            mWidgetRefBar->SetCursorVisible(true);
            mWidgetRefBar->SetFrameNumVisible(true);

            // Tangent lengths at the selected key, from the channel's first key element with a
            // tangent scale element (the main channel shows the eye and look tangents).
            int currentChannel = TheICEManager.GetChannelManager()->GetCurrentChannelID();
            bool isEndKey = mICEAuthor->IsEndKeyState(-1);
            ICEChannelDescription &channelDesc = ICEChannelDescriptions[currentChannel];
            for (int key = 0; key < channelDesc.NumKeyElements; key++)
            {
                ICEElementDesc *elementDesc = TheICEElementManager.GetElementDescByID(channelDesc.KeyElements[key]);
                if (elementDesc->GetTangentScale() != kNoElementID)
                {
                    int tangentScale = elementDesc->GetTangentScale();
                    if (tangentScale != kNoElementID)
                    {
                        if (currentChannel != eICE_CHANNEL_MAIN)
                        {
                            mWidgetMainBar->SetTangentLength(refSelectedInterval, isEndKey, TheICEElementManager.GetElementValueByID(tangentScale)->GetValue(), -1.0f);
                        }
                        else
                        {
                            float eyeTangent = TheICEElementManager.GetElementValueByID(eICE_KEY_TANGENT_EYE)->GetValue();
                            float lookTangent = TheICEElementManager.GetElementValueByID(eICE_KEY_TANGENT_LOOK)->GetValue();
                            mWidgetMainBar->SetTangentLength(refSelectedInterval, isEndKey, eyeTangent, lookTangent);
                        }
                    }
                    break;
                }
            }
            break;
        }

        case eICE_STATE_EDIT_START_KEY:
        case eICE_STATE_EDIT_END_KEY:
            mWidgetMainBar->SetEditMark(state == eICE_STATE_EDIT_START_KEY ? eICE_BAR_START_KEY : eICE_BAR_END_KEY);
            mWidgetMainBar->SetCursorFrameVisible(true);
            mWidgetMainBar->SetTimeVisible(true);
            mWidgetRefBar->SetFrameNumVisible(true);
            break;

        case eICE_STATE_ASSEMBLY_EDIT_START:
        case eICE_STATE_ASSEMBLY_EDIT_END:
            mWidgetMainBar->SetCursorVisible(true);
            mWidgetMainBar->SetCursorFrameVisible(true);
            mWidgetMainBar->SetTimeVisible(true);
            mWidgetRefBar->SetCursorVisible(true);
            mWidgetRefBar->SetFrameNumVisible(true);
            mWidgetRefBar->SetRangeBarVisible(true);
            break;

        default:
            showsChannelUI = false;
            break;
        }

        if (showsChannelUI && !mIceLite && !mIceLiteAssembly)
            TheICEManager.GetChannelManager()->RenderCurrentUI(mICEAuthor->GetEditTake());
    }

    mWidgetMainBar->Render();
    mWidgetRefBar->Render();
}

/**
  \brief Draws the current channel's own interface (outside ICE Lite).
*/
// 0x839432D8
void ICEController::RenderElementData()
{
    if (!mIceLite && !mIceLiteAssembly)
        TheICEManager.GetChannelManager()->RenderCurrentUI(mICEAuthor->GetEditTake());
}

/**
  \brief Refreshes and draws the menu of the current state (the browser stays up behind the delete
         confirmation). The length confirmation pauses the scene while it is up.
*/
// 0x8394F778
void ICEController::RenderMenus()
{
    int state = mICEAuthor->GetState();
    switch (state)
    {
    case eICE_STATE_EXIT_CONFIRM:
        RefreshMenu(eICE_MENU_EXIT_CONFIRM);
        mWidgetMenus[eICE_MENU_EXIT_CONFIRM]->Render();
        break;

    case eICE_STATE_SELECT_COPY_MODE:
        RefreshMenu(eICE_MENU_COPY);
        mWidgetMenus[eICE_MENU_COPY]->Render();
        break;

    case eICE_STATE_SELECT_CHANNEL_MODE:
        RefreshMenu(eICE_MENU_CHANNEL);
        mWidgetMenus[eICE_MENU_CHANNEL]->Render();
        break;

    case eICE_STATE_BROWSER:
    case eICE_STATE_DELETE_CONFIRM:
        RefreshMenu(eICE_MENU_BROWSER);
        mWidgetMenus[eICE_MENU_BROWSER]->Render();

        if (state == eICE_STATE_DELETE_CONFIRM)
        {
            RefreshMenu(eICE_MENU_DELETE_CONFIRM);
            mWidgetMenus[eICE_MENU_DELETE_CONFIRM]->Render();
        }
        break;

    case eICE_STATE_LENGTH_CONFIRM:
        if (TheICESceneManager->GetActiveScene() != NULL && TheICESceneManager->GetActiveScene()->IsPlaying())
            TheICESceneManager->GetActiveScene()->Pause();

        RefreshMenu(eICE_MENU_LENGTH_CONFIRM);
        mWidgetMenus[eICE_MENU_LENGTH_CONFIRM]->Render();
        break;

    case eICE_STATE_INTERVAL_SETTINGS:
        RefreshMenu(eICE_MENU_INTERVAL_SETTING);
        mWidgetMenus[eICE_MENU_INTERVAL_SETTING]->Render();
        break;

    default:
        break;
    }
}

/**
  \brief Draws the pointer over an avatar of the scene (main channel only).
  \param avatarIndex  Avatar value of an avatar interval element: 1 + the scene's avatar index (the
                      element's minimum, 0, is no avatar).
*/
// 0x83947A38
void ICEController::RenderAvatarPointer(unsigned int avatarIndex)
{
    if (TheICEManager.GetChannelManager()->GetCurrentChannelID() != eICE_CHANNEL_MAIN)
        return;

    if (avatarIndex > TheICEElementManager.GetElementDescByID(eICE_INTERVAL_AVATAR_EYE)->GetMinUnsignedInt())
    {
        int avatar = avatarIndex - 1;

        Matrix4 transMat;
        const Vector3 *position = TheICESceneManager->GetAvatarPosition(avatar, false);
        const Matrix4 *orientation = TheICESceneManager->GetAvatarOrientation(avatar, false);
        Copy(&transMat, orientation, position);

        mAvatarPointer->SetLocalWorldMatrix(&transMat);
        mAvatarPointer->Render();
    }
}

/**
  \brief Draws the target box at the look point of the selected key (main channel only).
*/
// 0x83947B60
void ICEController::RenderTargetBox()
{
    if (TheICEManager.GetChannelManager()->GetCurrentChannelID() != eICE_CHANNEL_MAIN)
        return;

    Matrix4 transMat;
    Identity(&transMat);
    mICEAuthor->GetSpaceTransformationMatrix(&transMat, mICEAuthor->GetCurrentLookSpace(), mICEAuthor->GetCurrentLookAvatar());

    // The selected key: the start key of the current interval, or its end key.
    unsigned short key = mICEAuthor->GetIntervalKey(mICEAuthor->GetCurrentInterval()) + mICEAuthor->IsEndKeyState(-1);

    float lookX = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_X, key);
    float lookY = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_Y, key);
    float lookZ = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_Z, key);
    Vector3 vLook(lookX, lookY, lookZ);

    // The box goes where the look point is in world space: the translation row of its matrix.
    MulMatrix((Vector3 *)&transMat.v3, &transMat, &vLook);

    mTargetBox->SetLocalWorldMatrix(&transMat);
    mTargetBox->Render();
}

/**
  \brief Zooms the timeline (or in assembly marking the sub take's) around the parameter with the
         zoom input; zooming in stops at a range of 0.02.
*/
// 0x83947DD0
void ICEController::SetZoomRange()
{
    int state = mICEAuthor->GetState();
    float parameter = mICEAuthor->GetParameter();

    ICEInputDescription &zoom = ICEInputDescriptions[eICE_INPUT_TIMELINE_ZOOM];
    float zoomInput = InputCalculateDelta(zoom.nInputType, zoom.nIncButton, zoom.nDecButton, zoom.fIncDecSpeed, zoom.fIncDecAccel, zoom.fIncDecDecel);

    float zoomStart;
    float zoomEnd;
    if (state == eICE_STATE_ASSEMBLY_MARK)
        mICEAuthor->GetAssemblyTakeParamLimits(zoomStart, zoomEnd);
    else
        mICEAuthor->GetParamLimits(zoomStart, zoomEnd);

    if ((zoomInput != 0.0f && zoomEnd - zoomStart >= 0.02f) || zoomInput < 0.0f)
    {
        float newStart = Clamp((parameter - zoomStart) * zoomInput + zoomStart, 0.0f, 1.0f);
        float newEnd = Clamp(zoomEnd - (zoomEnd - parameter) * zoomInput, 0.0f, 1.0f);

        if (state == eICE_STATE_ASSEMBLY_MARK)
            mICEAuthor->SetAssemblyTakeParamLimits(newStart, newEnd);
        else
            mICEAuthor->SetParamLimits(newStart, newEnd);
    }
}

/**
  \brief Moves the parameter with the timeline input, at a speed proportional to the visible range
         (snapping while the snap input is held), and scrolls the zoom range to keep it in view.
*/
// 0x83947EE8
void ICEController::MoveCursor()
{
    ICEInputDescription &move = ICEInputDescriptions[eICE_INPUT_TIMELINE_MOVE];
    float moveInput = InputCalculateDelta(move.nInputType, move.nIncButton, move.nDecButton, move.fIncDecSpeed, move.fIncDecAccel, move.fIncDecDecel);

    float zoomStart;
    float zoomEnd;
    if (mICEAuthor->GetState() == eICE_STATE_ASSEMBLY_MARK)
        mICEAuthor->GetAssemblyTakeParamLimits(zoomStart, zoomEnd);
    else
        mICEAuthor->GetParamLimits(zoomStart, zoomEnd);

    // Shuttle speed: the visible part of the parameter range per second of take.
    float speed;
    if (mICEAuthor->GetParameterLength() > 0.0f)
        speed = (zoomEnd - zoomStart) / mICEAuthor->GetParameterLength();
    else
        speed = 1.0f;

    mShuttleSpeed = speed;
    float delta = mShuttleSpeedMultiplier * speed * moveInput;

    ICEInputDescription &snap = ICEInputDescriptions[eICE_INPUT_SNAP];
    bool isSnap = InputCalculateDelta(snap.nInputType, snap.nIncButton, snap.nDecButton, snap.fIncDecSpeed, snap.fIncDecAccel, snap.fIncDecDecel) > 0.1f;

    mPreviousParameter = mICEAuthor->GetParameter();
    mICEAuthor->SetParameterChange(delta, isSnap);

    float parameter = mICEAuthor->GetParameter();
    if (mICEAuthor->GetState() == eICE_STATE_ASSEMBLY_MARK)
        mICEAuthor->GetAssemblyTakeParamLimits(zoomStart, zoomEnd);
    else
        mICEAuthor->GetParamLimits(zoomStart, zoomEnd);

    if (parameter < zoomStart)
    {
        zoomEnd -= zoomStart - parameter;
        zoomStart = mICEAuthor->GetParameter();
    }
    else if (parameter > zoomEnd)
    {
        float overshoot = mICEAuthor->GetParameter() - zoomEnd;
        zoomEnd = mICEAuthor->GetParameter();
        zoomStart = overshoot + zoomStart;
    }
    else
    {
        return;
    }

    if (mICEAuthor->GetState() == eICE_STATE_ASSEMBLY_MARK)
        mICEAuthor->SetAssemblyTakeParamLimits(zoomStart, zoomEnd);
    else
        mICEAuthor->SetParamLimits(zoomStart, zoomEnd);
}

/**
  \brief Changes the scrub speed multiplier with the timeline speed input (1 to 20).
*/
// 0x83948060
void ICEController::AdjustShuttleSpeedMultiplier()
{
    ICEInputDescription &speed = ICEInputDescriptions[eICE_INPUT_TIMELINE_SPEED];
    float speedChange = InputCalculateDelta(speed.nInputType, speed.nIncButton, speed.nDecButton, speed.fIncDecSpeed, speed.fIncDecAccel, speed.fIncDecDecel);
    mShuttleSpeedMultiplier = Clamp(mShuttleSpeedMultiplier + speedChange, 1.0f, 20.0f);
}

/**
  \brief Flips through the channels (or, while marking an assembly, the takes) with the stick's
         up/down actions (ICE_ACTION_LEFTSTICK_UP/DOWN), once per push; with L2 held a push opens the
         channel menu instead.
  \param isChannelFlipping  true to flip channels, false to flip takes.
*/
// 0x8394F928
void ICEController::BarFlipping(bool isChannelFlipping)
{
    float stickUp = GetJoyVelocities(ICE_ACTION_LEFTSTICK_UP);

    if ((stickUp > 0.3f || GetJoyVelocities(ICE_ACTION_LEFTSTICK_DOWN) > 0.3f) && !mRightStickVerticalSwitch)
    {
        if (!mIceLite && isChannelFlipping && GetJoyVelocities(ICE_ACTION_L2) > 0.3f)
        {
            SetState(eICE_STATE_SELECT_CHANNEL_MODE);
            mWidgetMenus[eICE_MENU_CHANNEL]->SetSelectedItemIndex(0);
        }
        else
        {
            // One flip per push: the switch holds until the stick is back in the middle.
            mRightStickVerticalSwitch = true;

            if (stickUp > 0.3f)
            {
                if (isChannelFlipping)
                    TheICEManager.GetChannelManager()->FlipChannelUp();
                else
                    mICEAuthor->FlipTakeUp();
            }
            else if (isChannelFlipping)
            {
                TheICEManager.GetChannelManager()->FlipChannelDown();
            }
            else
            {
                mICEAuthor->FlipTakeDown();
            }

            mWidgetMainBar->ResetMarkingParam();
        }
    }
    else if (stickUp < 0.3f && GetJoyVelocities(ICE_ACTION_LEFTSTICK_DOWN) < 0.3f)
    {
        mRightStickVerticalSwitch = false;
    }
}

/**
  \brief Saves the camera data (browser "save" line); a failure goes to the browser status line.
*/
// 0x839480D0
void ICEController::SaveDataToFile()
{
    mBrowseStatus = eICE_BROWSER_OK;
    mBrowseStatusTimer = 64;

    if (!mICEAuthor->SaveData())
    {
        mBrowseStatus = eICE_BROWSER_ERROR;
        StrCpy(mBrowseStatusMsg, "SAVING FAILED!");
    }
}

/**
  \brief Fills a menu with the current editor data: the browser (context, camera group, marker, take,
         assembly, delete and save lines with their values), the interval settings of the current
         channel, the copy mask of its key elements, the confirmation texts or the channel list.
  \param menuID  Menu to refresh.
*/
// 0x8394D100
void ICEController::RefreshMenu(eICEMenuType menuID)
{
    ICEContext *context = TheICEContextManager.GetContextByIndex(mICEAuthor->GetContextIndex());
    if (context == NULL)
        return;

    switch (menuID)
    {
    case eICE_MENU_BROWSER:
    {
        ICEWidgetMenu *browser = mWidgetMenus[eICE_MENU_BROWSER];
        browser->ClearMenuContent();
        ICEGroup *group = TheICEContextManager.GetCameraGroupByIndex(mICEAuthor->GetContextIndex(), mICEAuthor->GetHandleIndex());

        // Labels: context, camera group (named after the context), marker (scene based contexts
        // only), then the camera line in ICE Lite, or the take and assembly lines, each followed by
        // its delete line, and the save line.
        browser->SetValueAt(0, 0, "Context");
        int line = 1;
        browser->SetValueAt(line, 0, context->GetName());
        if (context->GetSceneBased())
        {
            line = 2;
            browser->SetValueAt(line, 0, "Marker");
        }

        if (mIceLite)
        {
            browser->SetValueAt(line + 1, 0, "Camera");
        }
        else
        {
            browser->SetValueAt(line + 1, 0, "Take");
            browser->SetValueAt(line + 2, 0, "Delete");
            browser->SetValueAt(line + 3, 0, "Assembly");
            browser->SetValueAt(line + 4, 0, "Delete");
            browser->SetValueAt(line + 5, 0, "Save All");
        }

        // Values (column 1) and positions in their lists (column 2).
        browser->SetFormattedValueAt(0, 1, "%s Cameras", context->GetName());
        if (group != NULL)
        {
            int lastLine = 1;
            int handle = mICEAuthor->GetHandleIndex();
            int take = mICEAuthor->GetTakeIndex();
            int assembly = mICEAuthor->GetAssemblyIndex();
            int marker = mICEAuthor->GetMarkerIndex();

            char groupName[256];
            group->GetName(groupName, false);
            browser->SetValueAt(1, 1, groupName);
            browser->SetFormattedValueAt(1, 2, "(%d/%d)", handle + 1, context->GetNumGroups());

            if (context->GetSceneBased())
            {
                lastLine = 2;
                if (marker <= -1)
                {
                    browser->SetValueAt(2, 1, "<None>");
                }
                else
                {
                    int markerSlot = TheICESceneManager->GetSceneMarkerSlot(group->GetHandle());
                    browser->SetValueAt(2, 1, TheICESceneManager->GetNameOfMarker(markerSlot));
                    browser->SetFormattedValueAt(2, 2, "(%d/%d)", marker + 1, TheICESceneManager->GetMarkerSlotCount(markerSlot));
                }
            }

            if (mIceLite)
            {
                // The camera line shows the assembly when the group has any, else the take.
                int numAssemblies = mICEAuthor->GetNumAssemblyTakesInCurrentGroup();
                if (numAssemblies > 0)
                {
                    browser->SetFormattedValueAt(lastLine + 1, 1, "A%d", assembly);
                    browser->SetFormattedValueAt(lastLine + 1, 2, "(%d/%d)", assembly + 1, numAssemblies);
                }
                else
                {
                    int numTakes = mICEAuthor->GetNumTakesInCurrentGroup();
                    if (numTakes > 0)
                    {
                        browser->SetFormattedValueAt(lastLine + 1, 1, "T%d", take);
                        browser->SetFormattedValueAt(lastLine + 1, 2, "(%d/%d)", take + 1, numTakes);
                    }
                    else
                    {
                        browser->SetValueAt(lastLine + 1, 1, "");
                        browser->SetValueAt(lastLine + 1, 2, "");
                    }
                }
            }
            else
            {
                // The take and assembly indices run one past the last, which stands for a new one.
                int numTakes = mICEAuthor->GetNumTakesInCurrentGroup();
                if (take < numTakes)
                    browser->SetFormattedValueAt(lastLine + 1, 1, "%d", take);
                else if (take == numTakes)
                    browser->SetValueAt(lastLine + 1, 1, "<New>");
                else
                    browser->SetValueAt(lastLine + 1, 1, "");
                browser->SetFormattedValueAt(lastLine + 1, 2, "(%d/%d)", take + 1, numTakes);

                if (numTakes != 0)
                    browser->SetValueAt(lastLine + 2, 1, take >= numTakes ? "All Takes" : "This Take");
                else
                    browser->SetValueAt(lastLine + 2, 1, "<None>");

                int numAssemblies = mICEAuthor->GetNumAssemblyTakesInCurrentGroup();
                if (assembly < numAssemblies)
                    browser->SetFormattedValueAt(lastLine + 3, 1, "%d", assembly);
                else if (assembly == numAssemblies)
                    browser->SetValueAt(lastLine + 3, 1, "<New>");
                else
                    browser->SetValueAt(lastLine + 3, 1, "");
                browser->SetFormattedValueAt(lastLine + 3, 2, "(%d/%d)", assembly + 1, numAssemblies);

                if (numAssemblies != 0)
                    browser->SetValueAt(lastLine + 4, 1, assembly >= numAssemblies ? "All Assembly Takes" : "This Assembly");
                else
                    browser->SetValueAt(lastLine + 4, 1, "<None>");

                browser->SetValueAt(lastLine + 5, 1, "Press Here");
            }
        }
        else
        {
            int lastLine = 1;
            browser->SetValueAt(1, 1, "<None>");
            if (context->GetSceneBased())
            {
                lastLine = 2;
                browser->SetValueAt(2, 1, "<None>");
            }

            browser->SetValueAt(lastLine + 1, 1, "<None>");
            if (mIceLite)
            {
                browser->SetValueAt(lastLine + 2, 1, "<None>");
            }
            else
            {
                browser->SetValueAt(lastLine + 2, 1, "<None>");
                browser->SetValueAt(lastLine + 3, 1, "<None>");
                browser->SetValueAt(lastLine + 4, 1, "<None>");
                browser->SetValueAt(lastLine + 5, 1, "Press Here");
            }
        }

        // Selection box: green, or for a while after a browser action the status colour (an error
        // blinks red).
        if (mBrowseStatusTimer <= 32)
            browser->SetSelectedBoxColor(&Green);
        else if (mBrowseStatus == eICE_BROWSER_OK)
            browser->SetSelectedBoxColor(&GreenHi);
        else if (mBrowseStatus == eICE_BROWSER_ERROR)
            browser->SetSelectedBoxColor(mBrowseStatusTimer % 8 <= 1 ? &Black : &RedHi);
        else
            browser->SetSelectedBoxColor(&BlueHi);
        break;
    }

    case eICE_MENU_INTERVAL_SETTING:
    {
        // One line per interval element of the current channel: its name and current value.
        ICEWidgetMenu *settings = mWidgetMenus[eICE_MENU_INTERVAL_SETTING];
        settings->ClearMenuContent();

        ICEScene *scene = TheICESceneManager->GetActiveScene();
        unsigned int sceneHash = 0;
        if (scene != NULL)
            sceneHash = scene->GetSceneHash();

        int line = 0;
        for (int element = 0; element < TheICEElementManager.GetNumElements(); element++)
        {
            ICEElementDesc *elementDesc = TheICEElementManager.GetElementDescByIndex(element);
            if (elementDesc->GetElementType() == eICE_KEY || elementDesc->GetChannelNumber() != TheICEManager.GetChannelManager()->GetCurrentChannelID())
                continue;

            settings->SetValueAt(line, 0, elementDesc->GetDisplayName());

            unsigned int value = mICEAuthor->GetValueInt(element);
            if (elementDesc->GetTokens() != NULL)
            {
                settings->SetValueAt(line, 1, elementDesc->GetTokens()[value]);
            }
            else if (element == eICE_INTERVAL_AVATAR_EYE || element == eICE_INTERVAL_AVATAR_LOOK)
            {
                if (value <= elementDesc->GetMinUnsignedInt())
                    settings->SetValueAt(line, 1, "<NONE>");
                else
                    settings->SetValueAt(line, 1, TheICESceneManager->GetAvatarName(value - 1));
            }
            else if (elementDesc->GetTokensType() == 1)
            {
                settings->SetValueAt(line, 1, TheICEManager.GetChannelManager()->GetCurrentLabel(sceneHash, element, value));
            }

            line++;
        }

        if (settings->GetNumNonEmptyItems() == 0)
            settings->SetValueAt(0, 0, "<NO DATA>");
        break;
    }

    case eICE_MENU_COPY:
    {
        // One line per key element of the current channel: its name and whether key copies take it.
        ICEWidgetMenu *copy = mWidgetMenus[eICE_MENU_COPY];
        copy->ClearMenuContent();

        ICEChannelDescription &channelDesc = ICEChannelDescriptions[TheICEManager.GetChannelManager()->GetCurrentChannelID()];
        for (int key = 0; key < channelDesc.NumKeyElements; key++)
        {
            int element = channelDesc.KeyElements[key];
            ICEElementDesc *elementDesc = TheICEElementManager.GetElementDescByID(element);
            copy->SetValueAt(key, 0, elementDesc->GetDisplayName());

            if (TheICEElementManager.IsCopyMaskSet(element))
                copy->SetValueAt(key, 1, "Yes");
            else
                copy->SetValueAt(key, 1, "No");
        }
        break;
    }

    case eICE_MENU_EXIT_CONFIRM:
    {
        ICEWidgetMenu *confirm = mWidgetMenus[eICE_MENU_EXIT_CONFIRM];
        confirm->SetValueAt(eICE_EXIT_SAVE, 0, "Commit Changes");
        confirm->SetValueAt(eICE_EXIT_DISCARD, 0, "Discard Changes");
        confirm->SetValueAt(eICE_CANCEL_RESET_TAKE, 0, "Reset Take");
        break;
    }

    case eICE_MENU_DELETE_CONFIRM:
    {
        // Opens next to the browser's delete line.
        ICEWidgetMenu *confirm = mWidgetMenus[eICE_MENU_DELETE_CONFIRM];
        int option = IsAssemblyMode() ? eICE_BROWSE_ASSEMBLY_DELETE : eICE_BROWSE_TAKE_DELETE;
        mWidgetMenus[eICE_MENU_BROWSER]->SetSubMenuPosition(confirm, option - GetBrowseMenuIndexOffset(option));

        confirm->SetValueAt(eICE_DELETE_CONFIRM_NO, 0, "Cancel");
        confirm->SetValueAt(eICE_DELETE_CONFIRM_YES, 0, "Delete");
        break;
    }

    case eICE_MENU_LENGTH_CONFIRM:
    {
        ICEWidgetMenu *confirm = mWidgetMenus[eICE_MENU_LENGTH_CONFIRM];
        confirm->SetValueAt(eICE_LENGTH_CONFIRM_DESC, 0, "Scene length has changed, adjust camera?");
        confirm->SetValueAt(eICE_LENGTH_CONFIRM_NO, 0, "No");
        confirm->SetValueAt(eICE_LENGTH_CONFIRM_YES, 0, "Yes");
        break;
    }

    case eICE_MENU_CHANNEL:
        TheICEManager.GetChannelManager()->PopulateMenu(mWidgetMenus[eICE_MENU_CHANNEL]);
        break;

    default:
        break;
    }
}

/**
  \brief Clears the joypad velocities, accelerations and latches and the button repeat delay.
*/
// 0x83943310
void ICEController::ResetJoyVelocities()
{
    for (int action = 0; action < ICE_NUM_ACTIONS; action++)
    {
        mJoyVelocities[action] = 0.0f;
        mJoyAccelerations[action] = 0.0f;
        mJoyLatch[action] = false;
    }

    mButtonDelayTimer = 0.0f;
}

/**
  \brief Applies the joypad to the selected key: on the main channel the bubble size input resizes
         the bubble, otherwise each pressed button changes the key elements of the current channel
         bound to it (elements with a shift binding only while shifted, except on the main channel).
*/
// 0x839524A8
void ICEController::ChangeKeyElementValues()
{
    for (int button = 0; button < ICE_NUM_ACTIONS; button++)
    {
        if (button == ICE_NULL_ACTION)
            continue;

        ICEInputDescription &bubbleSize = ICEInputDescriptions[eICE_INPUT_BUBBLE_SIZE];
        if (TheICEManager.GetChannelManager()->GetCurrentChannelID() == eICE_CHANNEL_MAIN &&
            (bubbleSize.nIncButton == button || bubbleSize.nDecButton == button))
        {
            ChangeKeyElementValue(-1, InputCalculateDelta(bubbleSize.nInputType, bubbleSize.nIncButton, bubbleSize.nDecButton, bubbleSize.fIncDecSpeed, bubbleSize.fIncDecAccel, bubbleSize.fIncDecDecel));
        }
        else
        {
            for (int element = 0; element < TheICEElementManager.GetNumElements(); element++)
            {
                ICEElementDesc *elementDesc = TheICEElementManager.GetElementDescByIndex(element);
                if (elementDesc->GetElementType() == eICE_KEY &&
                    (mShiftPressed == elementDesc->GetShiftKey() || TheICEManager.GetChannelManager()->GetCurrentChannelID() == eICE_CHANNEL_MAIN) &&
                    (button == elementDesc->GetIncButton() || button == elementDesc->GetDecButton()) &&
                    elementDesc->GetChannelNumber() == TheICEManager.GetChannelManager()->GetCurrentChannelID())
                {
                    ChangeKeyElementValue(element, InputCalculateDelta(elementDesc->GetInputType(), elementDesc->GetIncButton(), elementDesc->GetDecButton(),
                                                                       elementDesc->GetIncDecSpeed(), elementDesc->GetIncDecAccel(), elementDesc->GetIncDecDecel()));
                }
            }
        }
    }
}

/**
  \brief Changes one key element of the selected key. On the main channel the eye and look
         coordinates are edited through the bubble view: the eye X/Y inputs spin and tilt the bubble,
         the look X/Y inputs move its centre in the view's plane (the look point while shifted, else
         the eye), the bubble size input (-1) resizes it, and FromBubble writes the result back.
  \param elementIndex  Element to change, or -1 for the bubble size.
  \param delta         Change from the input.
*/
// 0x8394FAC0
void ICEController::ChangeKeyElementValue(int elementIndex, float delta)
{
    bool isBubbleSize = elementIndex < 0;
    if (delta == 0.0f)
        return;

    bool isBubbleEdit = false;
    if (TheICEManager.GetChannelManager()->GetCurrentChannelID() == eICE_CHANNEL_MAIN)
    {
        // Spin and tilt changes in 16-bit angle units (the input is in degrees).
        float spinChange = 0.0f;
        float tiltChange = 0.0f;
        if (elementIndex == eICE_KEY_EYE_X)
        {
            spinChange = (short)DegToAng(delta);
            isBubbleEdit = true;
        }
        else if (elementIndex == eICE_KEY_EYE_Y)
        {
            tiltChange = (short)DegToAng(delta);
            isBubbleEdit = true;
        }

        // Orbiting the look point around the eye turns the other way.
        if (!mShiftPressed)
        {
            spinChange = spinChange * -1.0f;
            tiltChange = tiltChange * -1.0f;
        }

        float moveX = 0.0f;
        float moveY = 0.0f;
        if (elementIndex == eICE_KEY_LOOK_X)
        {
            moveX = delta;
            isBubbleEdit = true;
        }
        else if (elementIndex == eICE_KEY_LOOK_Y)
        {
            moveY = delta;
            isBubbleEdit = true;
        }

        if (isBubbleEdit)
        {
            // The tilt stays within 85 degrees of the horizon.
            const float maxTilt = 15473.0f;
            mBubbleSpin = FloatToAng((short)mBubbleSpin + spinChange);
            mBubbleTilt = FloatToAng(Clamp((short)mBubbleTilt + tiltChange, -maxTilt, maxTilt));

            // The move, turned with the bubble's spin, from the edited point's space to world space.
            float sinSpin;
            float cosSpin;
            SinCos(&sinSpin, &cosSpin, mBubbleSpin);
            Vector3 vChange;
            vChange.x = -(sinSpin * moveX) - cosSpin * moveY;
            vChange.y = cosSpin * moveX - sinSpin * moveY;

            unsigned char space = mShiftPressed ? mICEAuthor->GetCurrentLookSpace() : mICEAuthor->GetCurrentEyeSpace();
            unsigned char avatar = mShiftPressed ? mICEAuthor->GetCurrentLookAvatar() : mICEAuthor->GetCurrentEyeAvatar();
            Matrix4 orientationMat;
            Identity(&orientationMat);
            mICEAuthor->GetWorldOrientationMatrix(&orientationMat, space, avatar);
            MulMatrix(&vChange, &orientationMat, &vChange);

            if (!mShiftPressed)
            {
                mICEAuthor->SetKeyElementValueChange(eICE_KEY_EYE_X, vChange.x);
                mICEAuthor->SetKeyElementValueChange(eICE_KEY_EYE_Y, vChange.y);
            }
            else
            {
                mICEAuthor->SetKeyElementValueChange(eICE_KEY_LOOK_X, vChange.x);
                mICEAuthor->SetKeyElementValueChange(eICE_KEY_LOOK_Y, vChange.y);
            }
        }

        if (isBubbleSize)
        {
            isBubbleEdit = true;
            mBubbleSize = Clamp(mBubbleSize + delta, 0.5f, 1000.0f);
        }

        if (isBubbleEdit)
            FromBubble();
    }

    if (!isBubbleEdit)
        mICEAuthor->SetKeyElementValueChange(elementIndex, delta);
}

/**
  \brief Response curve of an analog input: gentle up to half way, steeper above.
  \param data  Input value, 0 to 1.
  \return      Velocity, 0 to 1.
*/
// 0x83943350
float ICEController::InputGraph(float data)
{
    if (data > 0.5f)
        return (data - 0.5f) * 1.6f + 0.2f;
    else
        return data * 0.2f;
}

/**
  \brief Accelerates a velocity while its input is held, and decelerates it to 0 once released.
  \param velocity  Current velocity.
  \param speed     Velocity limit (both directions).
  \param accel     Acceleration per unit of input.
  \param decel     Deceleration once the input is released.
  \param value     Input value (0: released).
  \return          New velocity.
*/
// 0x83943390
float ICEController::InputNewVelocity(float velocity, float speed, float accel, float decel, float value)
{
    if (value == 0.0f)
    {
        if (velocity < 0.0f)
            return Min(0.0f, velocity + decel);

        if (velocity > 0.0f)
            return Max(0.0f, velocity - decel);

        return 0.0f;
    }

    return Clamp(accel * value + velocity, -speed, speed);
}

/**
  \brief Reads an input as a button.
  \param data  Input value.
  \return      true when pressed.
*/
// 0x839433E0
bool ICEController::InputBool(float data)
{
    return data > 0.1f;
}

/**
  \brief Turns a pair of increase/decrease buttons into a value change for this frame, by input type:
         analog (proportional to the buttons and the frame time), discreet (one step when pressed,
         repeated while held) or accelerated (a velocity per button, see InputNewVelocity).
  \param type       ICEInputType.
  \param incButton  Action that increases the value.
  \param decButton  Action that decreases the value.
  \param speed      Speed (analog), repeat rate (discreet) or velocity limit (accelerated).
  \param accel      Acceleration (accelerated).
  \param decel      Deceleration (accelerated).
  \return           Change of the value.
*/
// 0x83943400
float ICEController::InputCalculateDelta(int type, int incButton, int decButton, float speed, float accel, float decel)
{
    float incValue = mJoyVelocities[incButton];
    float decValue = -mJoyVelocities[decButton];

    if (type == eICE_INPUT_ANALOG)
    {
        return TheICETimer->GetTimeElapsed() * (decValue + incValue) * speed;
    }
    else if (type == eICE_INPUT_ACCELERATED)
    {
        float incVelocity = InputNewVelocity(mJoyAccelerations[incButton], speed, accel, decel, incValue);
        float decVelocity = InputNewVelocity(mJoyAccelerations[decButton], speed, accel, decel, decValue);
        float timeElapsed = TheICETimer->GetTimeElapsed();
        mJoyAccelerations[incButton] = incVelocity;
        mJoyAccelerations[decButton] = decVelocity;
        return timeElapsed * (decVelocity + incVelocity);
    }
    else if (type == eICE_INPUT_DISCREET)
    {
        float input = decValue + incValue;
        if (InputBool(Abs(input)))
        {
            float direction = input > 0.0f ? 1.0f : -1.0f;

            // The increase button's acceleration slot keeps the time held: a step when pressed, then
            // another each time a whole step has been held.
            float step = TheICETimer->GetTimeElapsed() * direction * speed;
            if (mJoyAccelerations[incButton] == 0.0f)
            {
                mJoyAccelerations[incButton] = step;
                return step > 0.0f ? 1.0f : -1.0f;
            }

            if (Abs(mJoyAccelerations[incButton] + step) < 1.0f)
                mJoyAccelerations[incButton] = mJoyAccelerations[incButton] + step;
            else
                mJoyAccelerations[incButton] = 0.0f;
        }
    }

    return 0.0f;
}

/**
  \brief Sets the bubble view (spin, tilt and size of the eye around the look point) from the
         selected key's eye and look points (main channel only).
*/
// 0x83948148
void ICEController::ToBubble()
{
    if (TheICEManager.GetChannelManager()->GetCurrentChannelID() != eICE_CHANNEL_MAIN)
        return;

    unsigned short key = mICEAuthor->GetIntervalKey(mICEAuthor->GetCurrentInterval()) + mICEAuthor->IsEndKeyState(-1);

    float eyeX = mICEAuthor->GetValueFloat(eICE_KEY_EYE_X, key);
    float eyeY = mICEAuthor->GetValueFloat(eICE_KEY_EYE_Y, key);
    float eyeZ = mICEAuthor->GetValueFloat(eICE_KEY_EYE_Z, key);
    Vector3 eye(eyeX, eyeY, eyeZ);
    if (mICEAuthor->GetCurrentEyeSpace() == eICE_SCENE_SPACE)
        TheICEManager.FixAnimElevation(&eye);

    float lookX = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_X, key);
    float lookY = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_Y, key);
    float lookZ = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_Z, key);
    Vector3 look(lookX, lookY, lookZ);
    if (mICEAuthor->GetCurrentLookSpace() == eICE_SCENE_SPACE)
        TheICEManager.FixAnimElevation(&look);

    // Both points in world space.
    Matrix4 transMat;
    Identity(&transMat);
    mICEAuthor->GetSpaceTransformationMatrix(&transMat, mICEAuthor->GetCurrentEyeSpace(), mICEAuthor->GetCurrentEyeAvatar());
    MulMatrix(&eye, &transMat, &eye);
    mICEAuthor->GetSpaceTransformationMatrix(&transMat, mICEAuthor->GetCurrentLookSpace(), mICEAuthor->GetCurrentLookAvatar());
    MulMatrix(&look, &transMat, &look);

    float dx = eye.x - look.x;
    float dy = eye.y - look.y;
    float dz = eye.z - look.z;
    mBubbleSpin = ATan(dx, dy);
    mBubbleTilt = ATan(Sqrt(dx * dx + dy * dy), dz);
    mBubbleSize = Sqrt(dz * dz + dx * dx + dy * dy);
}

/**
  \brief Writes the bubble view back to the selected key (main channel only): while shifted the eye
         is placed on the bubble around the look point, otherwise the look point is placed at the
         bubble's centre from the eye.
*/
// 0x8394E288
void ICEController::FromBubble()
{
    if (TheICEManager.GetChannelManager()->GetCurrentChannelID() != eICE_CHANNEL_MAIN)
        return;

    float sinSpin;
    float cosSpin;
    float sinTilt;
    float cosTilt;
    SinCos(&sinSpin, &cosSpin, mBubbleSpin);
    SinCos(&sinTilt, &cosTilt, mBubbleTilt);

    // The eye's offset from the look point, in world space.
    float offsetZ = mBubbleSize * sinTilt;
    float offsetX = mBubbleSize * cosTilt * cosSpin;
    float offsetY = mBubbleSize * cosTilt * sinSpin;

    Vector3 eye;
    Vector3 look;
    Matrix4 transMat;
    Identity(&transMat);

    unsigned short key = mICEAuthor->GetIntervalKey(mICEAuthor->GetCurrentInterval()) + mICEAuthor->IsEndKeyState(-1);

    if (mShiftPressed)
    {
        float lookX = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_X, key);
        float lookY = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_Y, key);
        float lookZ = mICEAuthor->GetValueFloat(eICE_KEY_LOOK_Z, key);
        look = Vector3(lookX, lookY, lookZ);
        if (mICEAuthor->GetCurrentLookSpace() == eICE_SCENE_SPACE)
            TheICEManager.FixAnimElevation(&look);

        mICEAuthor->GetSpaceTransformationMatrix(&transMat, mICEAuthor->GetCurrentLookSpace(), mICEAuthor->GetCurrentLookAvatar());
        MulMatrix(&look, &transMat, &look);

        eye.x = offsetX + look.x;
        eye.y = offsetY + look.y;
        eye.z = offsetZ + look.z;

        // Back from world space to the eye's space.
        mICEAuthor->GetWorldTransformationMatrix(&transMat, mICEAuthor->GetCurrentEyeSpace(), mICEAuthor->GetCurrentEyeAvatar());
        if (mICEAuthor->GetCurrentEyeSpace() == eICE_SCENE_SPACE)
            eye.z = eye.z - TheICEManager.GetAnimElevationFixup(&eye);
        MulMatrix(&eye, &transMat, &eye);

        mICEAuthor->SetKeyElementValue(eICE_KEY_EYE_X, eye.x);
        mICEAuthor->SetKeyElementValue(eICE_KEY_EYE_Y, eye.y);
        mICEAuthor->SetKeyElementValue(eICE_KEY_EYE_Z, eye.z);
    }
    else
    {
        float eyeX = mICEAuthor->GetValueFloat(eICE_KEY_EYE_X, key);
        float eyeY = mICEAuthor->GetValueFloat(eICE_KEY_EYE_Y, key);
        float eyeZ = mICEAuthor->GetValueFloat(eICE_KEY_EYE_Z, key);
        eye = Vector3(eyeX, eyeY, eyeZ);
        if (mICEAuthor->GetCurrentEyeSpace() == eICE_SCENE_SPACE)
            TheICEManager.FixAnimElevation(&eye);

        mICEAuthor->GetSpaceTransformationMatrix(&transMat, mICEAuthor->GetCurrentEyeSpace(), mICEAuthor->GetCurrentEyeAvatar());
        MulMatrix(&eye, &transMat, &eye);

        look.x = eye.x - offsetX;
        look.y = eye.y - offsetY;
        look.z = eye.z - offsetZ;

        // Back from world space to the look point's space.
        mICEAuthor->GetWorldTransformationMatrix(&transMat, mICEAuthor->GetCurrentLookSpace(), mICEAuthor->GetCurrentLookAvatar());
        if (mICEAuthor->GetCurrentLookSpace() == eICE_SCENE_SPACE)
            look.z = look.z - TheICEManager.GetAnimElevationFixup(&look);
        MulMatrix(&look, &transMat, &look);

        mICEAuthor->SetKeyElementValue(eICE_KEY_LOOK_X, look.x);
        mICEAuthor->SetKeyElementValue(eICE_KEY_LOOK_Y, look.y);
        mICEAuthor->SetKeyElementValue(eICE_KEY_LOOK_Z, look.z);
    }
}
