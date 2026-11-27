// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera shot editor (ShotEditor): the debug menu that edits the shots of the game camera controller.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTEDITOR_H
#define CAMERA_CONTROLLERS_GAME_SHOTEDITOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "shotparameterid.h"
#include "debug/widget/widget.h"
#include "interfaces/irenderobject.h"
#include "physics/physdata.h"
#include "scaffold/core/math/angle.h"
#include "debug/widget/listscroller.h"
#include "eventsys/runtime/hermes.h"
#include "generated/attribsys/classes/camera.h"
#include "camera/controllers/game/shotdefinition.h"
namespace Sk8 {
namespace Camera {

class GameCameraController;
class ICamera;
class ShotDefinition;
class ShotGroup;

} // namespace Camera

namespace Debug {

class GroupMenuItemWidget;
class MenuItemWidget;

} // namespace Debug

namespace Input {

class InputSK8;

} // namespace Input

namespace Camera {

/// The shot editor: a menu of widgets (indexed by WidgetID) editing the parameters of the current shot of the game
/// camera controller, drawn over the game, with a camera mode in which the controller flies the edit camera.
class ShotEditor : public Sk8::Debug::IWidgetContext
{
public:
    /// The menu items of the editor (mWidgets indexes); the CTRL_GROUP_ items are groups.
    enum WidgetID
    {
        CTRL_GROUP_ROOT = 0,
        CTRL_SHOTGROUPS = 1,
        CTRL_SAVE = 2,
        CTRL_EXIT = 3,
        CTRL_SHOT_TYPE = 4,
        CTRL_GROUP_CAMERA = 5,
        CTRL_EDIT_CAMERA_POSITION = 6,
        CTRL_MIRROR_CAMERA_POSITION = 7,
        CTRL_LENS_LENGTH = 8,
        CTRL_HEADING = 9,
        CTRL_ELEVATION = 10,
        CTRL_ARM_LENGTH = 11,
        CTRL_FIXED_DUTCH = 12,
        CTRL_FRAMING_X = 13,
        CTRL_FRAMING_Y = 14,
        CTRL_USE_PREVIOUS_SHOT = 15,
        CTRL_GROUP_CAMERA_DYNAMICS = 16,
        CTRL_TRANSITION_TIME = 17,
        CTRL_DIRECTION_SMOOTHING = 18,
        CTRL_ELEVATION_SMOOTHING = 19,
        CTRL_PAN_SMOOTHING = 20,
        CTRL_TILT_SMOOTHING = 21,
        CTRL_GROUP_REFERENCE_POINT = 22,
        CTRL_HEAD_WEIGHT = 23,
        CTRL_HIPS_WEIGHT = 24,
        CTRL_GRIND_WEIGHT = 25,
        CTRL_COM_WEIGHT = 26,
        CTRL_BOARD_WEIGHT = 27,
        CTRL_TRAJECTORY_WEIGHT = 28,
        CTRL_ANCHOR_WEIGHT = 29,
        CTRL_GROUP_OPTIONS = 30,
        CTRL_ANCHOR = 31,
        CTRL_POST_EFFECT = 32,
        CTRL_COLLISION = 33,
        CTRL_SNAP_REFERENCE = 34,
        CTRL_COMPASS_NORTH = 35,
        CTRL_SUBJECTS = 36,
        CTRL_FRAMING = 37,
        CTRL_MIRROR_FOR_STANCE = 38,
        CTRL_MIRROR_FOR_COLLISION = 39,
        CTRL_FOLLOW_IN_AIR = 40,
        CTRL_TRANSITION_BLUR = 41,
        CTRL_SHOT_BLUR = 42,
        CTRL_OPACITY = 43,
        CTRL_GROUP_BLEND = 44,
        CTRL_BLEND_TYPE = 45,
        CTRL_BLEND_SHOT_1 = 46,
        CTRL_BLEND_SHOT_2 = 47,
        CTRL_BLEND_SHOT_3 = 48,
        CTRL_BLEND_SHOT_4 = 49,
        CTRL_BLEND_SHOT_5 = 50,
        CTRL_BLEND_POINT_1 = 51,
        CTRL_BLEND_POINT_2 = 52,
        CTRL_BLEND_POINT_3 = 53,
        CTRL_BLEND_POINT_4 = 54,
        CTRL_BLEND_POINT_5 = 55,
        CTRL_BLEND_VALUE = 56,
        CTRL_BLEND_SMOOTHING = 57,
        CONTROL_ID_COUNT = 58,
    };

private:
    static const unsigned int mMaxDialogMessageLength = 256;
    GameCameraController *mGameCameraController;
    Sk8::Debug::GroupMenuItemWidget *mRootGroup;
    Sk8::Debug::MenuItemWidget *mWidgets[58];
    Sk8::Debug::MenuItemWidget *mCurrentWidget;
    ICamera *mEditCam;
    ShotDefinition *mShot;
    rw::math::vpu::Vector3 mCameraRotation;
    rw::math::vpu::Matrix44Affine mLastSubjectMatrix;
    unsigned int mLowestItem;
    int mStartIndex;
    char mDialogBoxMessage[256];
    bool mDialogBoxActive;
    float mContextMenuTimer;
    Attrib::Gen::camera mAttribsEditor;
    Sk8::Debug::ListScroller mScroller;
    bool mActionButtonDown;
    bool mActionButtonClicked;
    bool mActionButtonDownLast;
    float mAccumulatedHorizontal;
    int mContextMenuIndex;
    xcore::tRGBA mSelectedRGBA;
    xcore::tRGBA mDeselectedRGBA;
    float mTarget;
    Hermes::SmartHandle mButtonPressedListener;
    static float mContextMenuActivationDuration;
    bool mCameraMode;

public:
    ShotEditor(ICamera *editCam, GameCameraController *gameCameraController);

    virtual ~ShotEditor();

    virtual void Draw();

    void Update(const float dT, Sk8::Input::InputSK8 *input);

    bool WriteAllShots();

    void DrawShotName(ShotDefinition *shot);

    void ResetControls();

    static float ApplyDeadzone(float deadzone, float amount);

    void ShowModalDialog(const char *text, const char *choice1, const char *choice2);

    void ActivateContextMenu(const float dT);

    void CreateShotGroupMenuItems();

    void CloseShotGroups();

    void MakeShotVisibleInMenu(ShotDefinition *shot);

    const GameCameraController *GetGameCameraController() const
    {
        return mGameCameraController;
    }

    GameCameraController *GetGameCameraController()
    {
        return mGameCameraController;
    }

    void CreateShot(ShotGroup *group);

    void RenameShot();

    void DuplicateShot(ShotGroup *group);

    void DeleteShot();

    void GoToShot(ShotDefinition *shot, bool resetMenus);

    void MirrorShot();

private:
    void CreateWidgets();

    void CreateShotGroupMenuItemsRecursive(Sk8::Debug::GroupMenuItemWidget *parent, ShotGroup *shotGroup);

    void DestroyWidgets();

    void UpdateBlendPointConstraints();

    void UpdateForNormalShot();

    void UpdateForBlendedShot();

    void UpdateCamera();

    void SetWidgetVisibility();

    void UpdateInput(const float dT, Sk8::Input::InputSK8 *pInput);

    void UpdateEditorInput(const float dT, Sk8::Input::InputSK8 *pInput);

    void UpdateCameraInput(const float dT, Sk8::Input::InputSK8 *pInput);

    rw::math::vpu::Vector3 CalculateCameraOffsetFromAnchor(ICamera *camera);

    Math::Angle CalculateHeading(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera);

    float CalculateElevation(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera);

    float CalculateArmLength(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera);

    float CalculateDistance(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera);

    float CalculateHeight(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera);

    rw::math::vpu::Vector2 CalculateRelativeFraming(ICamera *camera);

    float CalculateRoll(ICamera *camera);

    float CalculateLensSize(ICamera *camera);

    void CopyCameraSettingsToShotParameters();

    void CopyShotParametersToCameraSettings(bool partial);

    Sk8::Debug::MenuItemWidget *FindWidgetForShot(Sk8::Debug::GroupMenuItemWidget *parent, ShotDefinition *shot);

    void MapWidgetToShotParameter(ShotDefinition *shot, ShotEditor::WidgetID controlID, ShotParameterID parameterID);

    void UpdateContextMenu(const float dT);

    void UpdateModalDialog();

    void DrawModalDialog();

    void DrawContextMenu();

    void UpdateShotParameterWidgetMapping();

    void DrawLocator(const rw::math::vpu::Vector3 &, xcore::tRGBA);
};

extern float transSpeed;
extern float heightSpeed;
extern float rotSpeed;
extern float rollSpeed;
extern float fovSpeed;

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTEDITOR_H
