// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera shot editor: a debug menu of the edited shot's parameters (ShotEditorWidgets), drawn over the game
/// with a description bar, a context menu of the selected item's functions and a modal dialog, and a camera mode in
/// which the controller flies the edit camera and the shot parameters are measured back from it.

#include "shoteditor.h"

#include "framecomposer.h"
#include "gamecameracontroller.h"
#include "rig.h"
#include "shotdatabase.h"
#include "shotdefinition.h"
#include "shotdefinitionfile.h"
#include "ShotEditorWidgets.h"
#include "shotinstance.h"
#include "shotmanager.h"
#include "camera/cameraframe.h"
#include "camera/cameramanager.h"
#include "debug/widget/widgetrenderer.h"
#include "entity/actor.h"
#include "input/inputsk8.h"
#include "interfaces/icamera.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "render/renderman.h"
#include "render/scenegraph.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/fpu/scalar.h"
#include "rw/math/vpu/detail/matrix33_operation_inline.h"
#include "rw/math/vpu/detail/vector2_operation_inline.h"
#include "rw/math/vpu/vector2.h"
#include "scaffold/core/math/angle.h"
#include "scaffold/core/math/euler.h"
#include "scaffold/core/math/math.h"

#include <string.h>

#define EDITOR_COLLECTION_KEY   0x844B635FFF81B46Aull   // Attrib::StringToKey("editor"): the shot editor's camera settings

namespace Sk8 {
namespace Camera {

float ShotEditor::mContextMenuActivationDuration = 0.25f;

// Speeds of the edit camera in camera mode, per second at full stick: metres sideways and forwards, metres up,
// radians of yaw and pitch, radians of roll, degrees of field of view.
float transSpeed = 3.0f;
float heightSpeed = 0.5f;
float rotSpeed = 2.0f;
float rollSpeed = 0.5f;
float fovSpeed = 25.0f;

/**
  \brief Constructs the editor for the edit camera, builds its menu and adds it to the scene so that it is drawn.
  \param editCam               The camera the editor shows and flies.
  \param gameCameraController  The controller whose shots are edited.
*/
// 0x829929E8
ShotEditor::ShotEditor(ICamera *editCam, GameCameraController *gameCameraController)
: mGameCameraController(gameCameraController),
  mEditCam(editCam),
  mShot(NULL),
  mCameraRotation(0.0f, 0.0f, 0.0f),
  mLowestItem(CONTROL_ID_COUNT),
  mStartIndex(0),
  mDialogBoxActive(false),
  mContextMenuTimer(0.0f),
  mAttribsEditor(EDITOR_COLLECTION_KEY, 0),
  mActionButtonDown(false),
  mActionButtonClicked(false),
  mActionButtonDownLast(false),
  mAccumulatedHorizontal(0.0f),
  mContextMenuIndex(0),
  mTarget(0.5f),
  mCameraMode(false)
{
    CreateWidgets();
    Sk8::Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(this);
}

// 0x8297A9F8
ShotEditor::~ShotEditor()
{
    DestroyWidgets();
    Sk8::Render::RenderMan::Get()->TemporaryGetSceneGraph().Remove(this);
}

/**
  \brief Unfolds the groups of the menu down to the item of a shot.
  \param shot  The shot.
*/
// 0x8297AAB0
void ShotEditor::MakeShotVisibleInMenu(ShotDefinition *shot)
{
    FindWidgetForShot(static_cast<Sk8::Debug::GroupMenuItemWidget *>(mWidgets[CTRL_SHOTGROUPS]), shot)->GetGroup()->SetIsUnfoldedRecursiveUp(true);
}

/**
  \brief Folds the shot groups of the menu and selects their group item.
*/
// 0x8296B8D8
void ShotEditor::CloseShotGroups()
{
    Sk8::Debug::MenuItemWidget *shotGroups = mWidgets[CTRL_SHOTGROUPS];
    shotGroups->SetIsUnfolded(false);
    mCurrentWidget = shotGroups;
}

/**
  \brief Finds the menu item of a shot among the children of a group, then in its subgroups.
  \param parent  The group to search.
  \param shot    The shot.
  \return        The shot's ChooseShotFunctionMenuItemWidget, or NULL when the group does not hold it.
*/
// 0x8296B940
Sk8::Debug::MenuItemWidget *ShotEditor::FindWidgetForShot(Sk8::Debug::GroupMenuItemWidget *parent, ShotDefinition *shot)
{
    for (Sk8::Debug::MenuItemWidget *child = parent->GetChild(0); child != NULL; child = child->GetNextSibling())
    {
        // Every item of a shot group that is not a group chooses a shot.
        if (!child->IsGroup() && static_cast<ChooseShotFunctionMenuItemWidget *>(child)->GetShot() == shot)
            return child;
    }

    for (Sk8::Debug::MenuItemWidget *child = parent->GetChild(0); child != NULL; child = child->GetNextSibling())
    {
        if (child->IsGroup())
        {
            Sk8::Debug::MenuItemWidget *widget = FindWidgetForShot(static_cast<Sk8::Debug::GroupMenuItemWidget *>(child), shot);
            if (widget != NULL)
                return widget;
        }
    }

    return NULL;
}

/**
  \brief Rebuilds the menu items of the shot database's groups and shots under the folded "All shots" group.
*/
// 0x82992BF8
void ShotEditor::CreateShotGroupMenuItems()
{
    Sk8::Debug::GroupMenuItemWidget *shotGroups = static_cast<Sk8::Debug::GroupMenuItemWidget *>(mWidgets[CTRL_SHOTGROUPS]);
    shotGroups->DeleteChildren();
    CreateShotGroupMenuItemsRecursive(shotGroups, mGameCameraController->GetShotManager()->GetShotDatabase()->GetRootGroup());
    shotGroups->SetIsUnfolded(false);
}

/**
  \brief Adds a folded group item per child group of a shot group (with the child group's items under it), then an
         item per shot of the group.
  \param parent     The menu group the items are added to.
  \param shotGroup  The shot group.
*/
// 0x8297AB00
void ShotEditor::CreateShotGroupMenuItemsRecursive(Sk8::Debug::GroupMenuItemWidget *parent, ShotGroup *shotGroup)
{
    for (int groupIndex = 0; groupIndex < shotGroup->GetChildGroupCount(); ++groupIndex)
    {
        ShotGroup *childGroup = shotGroup->GetChildGroup(groupIndex);
        ShotGroupMenuItemWidget *groupWidget = new (kMemCategory_Camera, "ShotGroupMenuItemWidget", EA::Allocator::MEM_PERM) ShotGroupMenuItemWidget(parent, childGroup);
        groupWidget->SetIsUnfolded(false);
        CreateShotGroupMenuItemsRecursive(groupWidget, childGroup);
    }

    // The items add themselves to their group.
    for (int shotIndex = 0; shotIndex < shotGroup->GetShotCount(); ++shotIndex)
        new (kMemCategory_Camera, "ChooseShotFunctionMenuItemWidget", EA::Allocator::MEM_PERM) ChooseShotFunctionMenuItemWidget(parent, shotGroup->GetShot(shotIndex));
}

/**
  \brief Builds the editor's menu: the shot groups, save and exit, the shot type and transition time, then the
         camera, camera dynamics, reference point, options and blend groups with the editors of the shot's
         parameters (indexed by WidgetID in mWidgets), and sets their value names, limits and detents.
*/
// 0x8297ADA0
void ShotEditor::CreateWidgets()
{
    for (int controlID = 0; controlID < CONTROL_ID_COUNT; ++controlID)
        mWidgets[controlID] = NULL;

    mRootGroup = new Sk8::Debug::GroupMenuItemWidget(NULL, "Root", &Sk8::Debug::defaultWidgetSettings);

    mWidgets[CTRL_SHOTGROUPS] = new (kMemCategory_Camera, "GroupMenuItemWidget", EA::Allocator::MEM_PERM) Sk8::Debug::GroupMenuItemWidget(mRootGroup, "All shots", &Sk8::Debug::defaultWidgetSettings);
    mWidgets[CTRL_SAVE] = new (kMemCategory_Camera, "SaveFunctionMenuItemWidget", EA::Allocator::MEM_PERM) SaveFunctionMenuItemWidget(mRootGroup, "Save all");
    mWidgets[CTRL_EXIT] = new (kMemCategory_Camera, "ExitFunctionMenuItemWidget", EA::Allocator::MEM_PERM) ExitFunctionMenuItemWidget(mRootGroup, "Exit shot editor");
    mWidgets[CTRL_SHOT_TYPE] = new (kMemCategory_Camera, "DiscreteParameterMenuItemWidget", EA::Allocator::MEM_PERM) DiscreteParameterMenuItemWidget<ShotTypeID>(mRootGroup);
    mWidgets[CTRL_TRANSITION_TIME] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(mRootGroup, 1.0f, false);

    Sk8::Debug::GroupMenuItemWidget *cameraGroup = new (kMemCategory_Camera, "GroupMenuItemWidget", EA::Allocator::MEM_PERM) Sk8::Debug::GroupMenuItemWidget(mRootGroup, "Camera", &Sk8::Debug::defaultWidgetSettings);
    mWidgets[CTRL_GROUP_CAMERA] = cameraGroup;
    mWidgets[CTRL_EDIT_CAMERA_POSITION] = new (kMemCategory_Camera, "ToggleOptionMenuItemWidget", EA::Allocator::MEM_PERM) ToggleOptionMenuItemWidget(cameraGroup, "Edit camera position", "Edit camera position", "Change camera position and orientation using the controller", false);
    mWidgets[CTRL_MIRROR_CAMERA_POSITION] = new (kMemCategory_Camera, "MirrorFunctionMenuItemWidget", EA::Allocator::MEM_PERM) MirrorFunctionMenuItemWidget(cameraGroup, "Mirror camera position");
    mWidgets[CTRL_LENS_LENGTH] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(cameraGroup, 1.0f, true);
    mWidgets[CTRL_HEADING] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(cameraGroup, 0.5f, true);
    mWidgets[CTRL_ELEVATION] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(cameraGroup, 0.5f, true);
    mWidgets[CTRL_ARM_LENGTH] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(cameraGroup, 0.5f, true);
    mWidgets[CTRL_FIXED_DUTCH] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(cameraGroup, 0.05f, true);
    mWidgets[CTRL_FRAMING_X] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(cameraGroup, 0.05f, false);
    mWidgets[CTRL_FRAMING_Y] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(cameraGroup, 0.05f, false);
    mWidgets[CTRL_USE_PREVIOUS_SHOT] = new (kMemCategory_Camera, "ToggleParameterMenuItemWidget", EA::Allocator::MEM_PERM) ToggleParameterMenuItemWidget(cameraGroup);

    Sk8::Debug::GroupMenuItemWidget *dynamicsGroup = new (kMemCategory_Camera, "GroupMenuItemWidget", EA::Allocator::MEM_PERM) Sk8::Debug::GroupMenuItemWidget(mRootGroup, "Camera Dynamics", &Sk8::Debug::defaultWidgetSettings);
    mWidgets[CTRL_GROUP_CAMERA_DYNAMICS] = dynamicsGroup;
    mWidgets[CTRL_DIRECTION_SMOOTHING] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(dynamicsGroup, 0.25f, false);
    mWidgets[CTRL_ELEVATION_SMOOTHING] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(dynamicsGroup, 0.25f, false);
    mWidgets[CTRL_PAN_SMOOTHING] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(dynamicsGroup, 0.25f, false);
    mWidgets[CTRL_TILT_SMOOTHING] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(dynamicsGroup, 0.25f, false);

    Sk8::Debug::GroupMenuItemWidget *referencePointGroup = new (kMemCategory_Camera, "GroupMenuItemWidget", EA::Allocator::MEM_PERM) Sk8::Debug::GroupMenuItemWidget(mRootGroup, "Reference point", &Sk8::Debug::defaultWidgetSettings);
    mWidgets[CTRL_GROUP_REFERENCE_POINT] = referencePointGroup;
    mWidgets[CTRL_HEAD_WEIGHT] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(referencePointGroup, 0.5f, false);
    mWidgets[CTRL_HIPS_WEIGHT] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(referencePointGroup, 0.5f, false);
    mWidgets[CTRL_GRIND_WEIGHT] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(referencePointGroup, 0.5f, false);
    mWidgets[CTRL_COM_WEIGHT] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(referencePointGroup, 0.5f, false);
    mWidgets[CTRL_BOARD_WEIGHT] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(referencePointGroup, 0.5f, false);
    mWidgets[CTRL_TRAJECTORY_WEIGHT] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(referencePointGroup, 0.5f, false);
    mWidgets[CTRL_ANCHOR_WEIGHT] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(referencePointGroup, 0.5f, false);

    Sk8::Debug::GroupMenuItemWidget *optionsGroup = new (kMemCategory_Camera, "GroupMenuItemWidget", EA::Allocator::MEM_PERM) Sk8::Debug::GroupMenuItemWidget(mRootGroup, "Options", &Sk8::Debug::defaultWidgetSettings);
    mWidgets[CTRL_GROUP_OPTIONS] = optionsGroup;
    mWidgets[CTRL_ANCHOR] = new (kMemCategory_Camera, "DiscreteParameterMenuItemWidget", EA::Allocator::MEM_PERM) DiscreteParameterMenuItemWidget<AnchorID>(optionsGroup);
    mWidgets[CTRL_COMPASS_NORTH] = new (kMemCategory_Camera, "DiscreteParameterMenuItemWidget", EA::Allocator::MEM_PERM) DiscreteParameterMenuItemWidget<CompassNorthID>(optionsGroup);
    mWidgets[CTRL_COLLISION] = new (kMemCategory_Camera, "DiscreteParameterMenuItemWidget", EA::Allocator::MEM_PERM) DiscreteParameterMenuItemWidget<CollisionHint>(optionsGroup);
    mWidgets[CTRL_SNAP_REFERENCE] = new (kMemCategory_Camera, "ToggleParameterMenuItemWidget", EA::Allocator::MEM_PERM) ToggleParameterMenuItemWidget(optionsGroup);
    mWidgets[CTRL_MIRROR_FOR_STANCE] = new (kMemCategory_Camera, "ToggleParameterMenuItemWidget", EA::Allocator::MEM_PERM) ToggleParameterMenuItemWidget(optionsGroup);
    mWidgets[CTRL_FOLLOW_IN_AIR] = new (kMemCategory_Camera, "ToggleParameterMenuItemWidget", EA::Allocator::MEM_PERM) ToggleParameterMenuItemWidget(optionsGroup);
    mWidgets[CTRL_SHOT_BLUR] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(optionsGroup, 0.5f, false);
    mWidgets[CTRL_TRANSITION_BLUR] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(optionsGroup, 0.5f, false);
    mWidgets[CTRL_OPACITY] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(optionsGroup, 0.5f, false);

    Sk8::Debug::GroupMenuItemWidget *blendGroup = new (kMemCategory_Camera, "GroupMenuItemWidget", EA::Allocator::MEM_PERM) Sk8::Debug::GroupMenuItemWidget(mRootGroup, "Blend", &Sk8::Debug::defaultWidgetSettings);
    mWidgets[CTRL_GROUP_BLEND] = blendGroup;
    mWidgets[CTRL_BLEND_TYPE] = new (kMemCategory_Camera, "DiscreteParameterMenuItemWidget", EA::Allocator::MEM_PERM) DiscreteParameterMenuItemWidget<BlendTypeID>(blendGroup);
    mWidgets[CTRL_BLEND_SHOT_1] = new (kMemCategory_Camera, "ShotChoiceParameterMenuItemWidget", EA::Allocator::MEM_PERM) ShotChoiceParameterMenuItemWidget(blendGroup);
    mWidgets[CTRL_BLEND_SHOT_2] = new (kMemCategory_Camera, "ShotChoiceParameterMenuItemWidget", EA::Allocator::MEM_PERM) ShotChoiceParameterMenuItemWidget(blendGroup);
    mWidgets[CTRL_BLEND_SHOT_3] = new (kMemCategory_Camera, "ShotChoiceParameterMenuItemWidget", EA::Allocator::MEM_PERM) ShotChoiceParameterMenuItemWidget(blendGroup);
    mWidgets[CTRL_BLEND_SHOT_4] = new (kMemCategory_Camera, "ShotChoiceParameterMenuItemWidget", EA::Allocator::MEM_PERM) ShotChoiceParameterMenuItemWidget(blendGroup);
    mWidgets[CTRL_BLEND_SHOT_5] = new (kMemCategory_Camera, "ShotChoiceParameterMenuItemWidget", EA::Allocator::MEM_PERM) ShotChoiceParameterMenuItemWidget(blendGroup);
    mWidgets[CTRL_BLEND_POINT_1] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(blendGroup, 0.5f, false);
    mWidgets[CTRL_BLEND_POINT_2] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(blendGroup, 0.5f, false);
    mWidgets[CTRL_BLEND_POINT_3] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(blendGroup, 0.5f, false);
    mWidgets[CTRL_BLEND_POINT_4] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(blendGroup, 0.5f, false);
    mWidgets[CTRL_BLEND_POINT_5] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(blendGroup, 0.5f, false);
    mWidgets[CTRL_BLEND_VALUE] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(blendGroup, 0.5f, false);
    mWidgets[CTRL_BLEND_SMOOTHING] = new (kMemCategory_Camera, "FloatParameterMenuItemWidget", EA::Allocator::MEM_PERM) FloatParameterMenuItemWidget(blendGroup, 0.5f, false);

    mWidgets[CTRL_GROUP_REFERENCE_POINT]->SetIsUnfolded(false);
    mWidgets[CTRL_GROUP_OPTIONS]->SetIsUnfolded(false);

    // The names of the discrete parameters' values.
    DiscreteParameterMenuItemWidget<ShotTypeID> *shotTypeWidget = static_cast<DiscreteParameterMenuItemWidget<ShotTypeID> *>(mWidgets[CTRL_SHOT_TYPE]);
    shotTypeWidget->SetEnumSize(NUM_SHOT_TYPES);
    shotTypeWidget->SetEnumText(ST_NORMAL, "Normal");
    shotTypeWidget->SetEnumText(ST_BLENDED, "Blended");

    DiscreteParameterMenuItemWidget<AnchorID> *anchorWidget = static_cast<DiscreteParameterMenuItemWidget<AnchorID> *>(mWidgets[CTRL_ANCHOR]);
    anchorWidget->SetEnumSize(NUM_ANCHOR_IDS);
    anchorWidget->SetEnumText(AN_SKATEBOARD, "Skateboard");
    anchorWidget->SetEnumText(AN_PLAYER, "Player");
    anchorWidget->SetEnumText(AN_WORLD, "World");

    DiscreteParameterMenuItemWidget<CompassNorthID> *compassNorthWidget = static_cast<DiscreteParameterMenuItemWidget<CompassNorthID> *>(mWidgets[CTRL_COMPASS_NORTH]);
    compassNorthWidget->SetEnumSize(NUM_COMPASS_NORTH_IDS);
    compassNorthWidget->SetEnumText(CN_SUBJECT_VELOCITY, "Subject velocity");
    compassNorthWidget->SetEnumText(CN_UPHILL, "Downhill");
    compassNorthWidget->SetEnumText(CN_LOCKED, "Locked");

    DiscreteParameterMenuItemWidget<CollisionHint> *collisionWidget = static_cast<DiscreteParameterMenuItemWidget<CollisionHint> *>(mWidgets[CTRL_COLLISION]);
    collisionWidget->SetEnumSize(NUM_COLLISION_HINTS);
    collisionWidget->SetEnumText(FULL_COLLISION, "Full Collision");
    collisionWidget->SetEnumText(ARM_COLLISION_ONLY, "Arm Collision Only");
    collisionWidget->SetEnumText(NO_COLLISION, "No Collision");

    // Limits and detents of the float parameters. The heading wraps around and stops at every eighth of a turn.
    FloatParameterMenuItemWidget *headingWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_HEADING]);
    headingWidget->SetLowLimit(-rw::math::fpu::PI);
    headingWidget->SetHighLimit(rw::math::fpu::PI);
    headingWidget->SetWrap(true);
    headingWidget->SetNumDetents(9);
    headingWidget->SetDetent(0, -rw::math::fpu::PI);
    headingWidget->SetDetent(1, -rw::math::fpu::PI * 0.75f);
    headingWidget->SetDetent(2, -rw::math::fpu::HALF_PI);
    headingWidget->SetDetent(3, -rw::math::fpu::PI * 0.25f);
    headingWidget->SetDetent(4, 0.0f);
    headingWidget->SetDetent(5, rw::math::fpu::PI * 0.25f);
    headingWidget->SetDetent(6, rw::math::fpu::HALF_PI);
    headingWidget->SetDetent(7, rw::math::fpu::PI * 0.75f);
    headingWidget->SetDetent(8, rw::math::fpu::PI);

    FloatParameterMenuItemWidget *framingXWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_FRAMING_X]);
    framingXWidget->SetNumDetents(1);
    framingXWidget->SetDetent(0, 0.0f);
    framingXWidget->SetLowLimit(-rw::math::fpu::PI);
    framingXWidget->SetHighLimit(rw::math::fpu::PI);

    FloatParameterMenuItemWidget *framingYWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_FRAMING_Y]);
    framingYWidget->SetNumDetents(1);
    framingYWidget->SetDetent(0, 0.0f);
    framingYWidget->SetLowLimit(-rw::math::fpu::HALF_PI);
    framingYWidget->SetHighLimit(rw::math::fpu::HALF_PI);

    // The elevation stops just short of straight up and down.
    FloatParameterMenuItemWidget *elevationWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_ELEVATION]);
    elevationWidget->SetLowLimit(-rw::math::fpu::DEGREES_TO_RADIANS * 89.9f);
    elevationWidget->SetHighLimit(rw::math::fpu::DEGREES_TO_RADIANS * 89.9f);

    FloatParameterMenuItemWidget *armLengthWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_ARM_LENGTH]);
    armLengthWidget->SetLowLimit(0.5f);
    armLengthWidget->SetHighLimit(50.0f);

    FloatParameterMenuItemWidget *fixedDutchWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_FIXED_DUTCH]);
    fixedDutchWidget->SetLowLimit(-rw::math::fpu::PI);
    fixedDutchWidget->SetHighLimit(rw::math::fpu::PI);
    fixedDutchWidget->SetWrap(true);
    fixedDutchWidget->SetNumDetents(3);
    fixedDutchWidget->SetDetent(0, -rw::math::fpu::PI);
    fixedDutchWidget->SetDetent(1, rw::math::fpu::PI);
    fixedDutchWidget->SetDetent(2, 0.0f);

    // The lens length (mm) changes in proportion to its value.
    FloatParameterMenuItemWidget *lensLengthWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_LENS_LENGTH]);
    lensLengthWidget->SetLowLimit(12.0f);
    lensLengthWidget->SetHighLimit(500.0f);
    lensLengthWidget->SetProportionalDelta(true);

    FloatParameterMenuItemWidget *headWeightWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_HEAD_WEIGHT]);
    headWeightWidget->SetLowLimit(0.0f);
    headWeightWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *hipsWeightWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_HIPS_WEIGHT]);
    hipsWeightWidget->SetLowLimit(0.0f);
    hipsWeightWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *grindWeightWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_GRIND_WEIGHT]);
    grindWeightWidget->SetLowLimit(0.0f);
    grindWeightWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *comWeightWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_COM_WEIGHT]);
    comWeightWidget->SetLowLimit(0.0f);
    comWeightWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *boardWeightWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BOARD_WEIGHT]);
    boardWeightWidget->SetLowLimit(0.0f);
    boardWeightWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *trajectoryWeightWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_TRAJECTORY_WEIGHT]);
    trajectoryWeightWidget->SetLowLimit(0.0f);
    trajectoryWeightWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *anchorWeightWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_ANCHOR_WEIGHT]);
    anchorWeightWidget->SetLowLimit(0.0f);
    anchorWeightWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *panSmoothingWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_PAN_SMOOTHING]);
    panSmoothingWidget->SetLowLimit(0.0f);
    panSmoothingWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *tiltSmoothingWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_TILT_SMOOTHING]);
    tiltSmoothingWidget->SetLowLimit(0.0f);
    tiltSmoothingWidget->SetHighLimit(1.0f);

    // Transition time in seconds.
    FloatParameterMenuItemWidget *transitionTimeWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_TRANSITION_TIME]);
    transitionTimeWidget->SetLowLimit(0.0f);
    transitionTimeWidget->SetHighLimit(5.0f);

    FloatParameterMenuItemWidget *directionSmoothingWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_DIRECTION_SMOOTHING]);
    directionSmoothingWidget->SetLowLimit(0.0f);
    directionSmoothingWidget->SetHighLimit(1.0f);

    FloatParameterMenuItemWidget *elevationSmoothingWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_ELEVATION_SMOOTHING]);
    elevationSmoothingWidget->SetLowLimit(0.0f);
    elevationSmoothingWidget->SetHighLimit(1.0f);

    // Blur multipliers, 1 by default.
    FloatParameterMenuItemWidget *transitionBlurWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_TRANSITION_BLUR]);
    transitionBlurWidget->SetNumDetents(1);
    transitionBlurWidget->SetDetent(0, 1.0f);
    transitionBlurWidget->SetLowLimit(0.0f);
    transitionBlurWidget->SetHighLimit(10.0f);

    FloatParameterMenuItemWidget *shotBlurWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_SHOT_BLUR]);
    shotBlurWidget->SetNumDetents(1);
    shotBlurWidget->SetDetent(0, 1.0f);
    shotBlurWidget->SetLowLimit(0.0f);
    shotBlurWidget->SetHighLimit(10.0f);

    FloatParameterMenuItemWidget *opacityWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_OPACITY]);
    opacityWidget->SetLowLimit(0.0f);
    opacityWidget->SetHighLimit(1.0f);

    // The blend points stop at 0; their limits depend on the blend type (UpdateForBlendedShot).
    FloatParameterMenuItemWidget *blendPoint1Widget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_POINT_1]);
    blendPoint1Widget->SetNumDetents(1);
    blendPoint1Widget->SetDetent(0, 0.0f);

    FloatParameterMenuItemWidget *blendPoint2Widget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_POINT_2]);
    blendPoint2Widget->SetNumDetents(1);
    blendPoint2Widget->SetDetent(0, 0.0f);

    FloatParameterMenuItemWidget *blendPoint3Widget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_POINT_3]);
    blendPoint3Widget->SetNumDetents(1);
    blendPoint3Widget->SetDetent(0, 0.0f);

    FloatParameterMenuItemWidget *blendPoint4Widget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_POINT_4]);
    blendPoint4Widget->SetNumDetents(1);
    blendPoint4Widget->SetDetent(0, 0.0f);

    FloatParameterMenuItemWidget *blendPoint5Widget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_POINT_5]);
    blendPoint5Widget->SetNumDetents(1);
    blendPoint5Widget->SetDetent(0, 0.0f);

    FloatParameterMenuItemWidget *blendSmoothingWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_SMOOTHING]);
    blendSmoothingWidget->SetLowLimit(0.0f);
    blendSmoothingWidget->SetHighLimit(1.0f);

    DiscreteParameterMenuItemWidget<BlendTypeID> *blendTypeWidget = static_cast<DiscreteParameterMenuItemWidget<BlendTypeID> *>(mWidgets[CTRL_BLEND_TYPE]);
    blendTypeWidget->SetEnumSize(NUM_BLEND_TYPES);
    blendTypeWidget->SetEnumText(BT_STATIC, "Static");
    blendTypeWidget->SetEnumText(BT_SPEED, "Speed");
    blendTypeWidget->SetEnumText(BT_ACCELERATION, "Acceleration");
    blendTypeWidget->SetEnumText(BT_TURNING, "Turning");
    blendTypeWidget->SetEnumText(BT_HEIGHT, "Trajectory height");
    blendTypeWidget->SetEnumText(BT_TRAJECTORY, "Trajectory progress");
    blendTypeWidget->SetEnumText(BT_INCLINE, "Incline angle");
    blendTypeWidget->SetEnumText(BT_ARM_LENGTH, "Previous arm length");
    blendTypeWidget->SetEnumText(BT_TRAJECTORY_WARPED, "Trajectory (warped)");
    blendTypeWidget->SetEnumText(BT_INCLINE_ABS, "Incline (abs)");
    blendTypeWidget->SetEnumText(BT_INCLINE_LANDING_ABS, "Landing incline (abs)");
    blendTypeWidget->SetEnumText(BT_ANIMATION_TURN, "Animation turn");
    blendTypeWidget->SetEnumText(BT_ANIMATION_TARGET_LEAN, "Animation target lean");
    blendTypeWidget->SetEnumText(BT_ANIMATION_INPUT_LEAN, "Animation input lean");
    blendTypeWidget->SetEnumText(BT_UPCOMING_GRIND_TIME, "Upcoming grind time");
    blendTypeWidget->SetEnumText(BT_FRONTSIDE_ANGLE, "Frontside angle");
    blendTypeWidget->SetEnumText(BT_TRAJECTORY_DURATION, "Trajectory time");

    mCurrentWidget = mRootGroup->GetChild(0);
}

// 0x8296BA58
void ShotEditor::DestroyWidgets()
{
    // The groups own their items.
    delete mRootGroup;
}

/**
  \brief Draws the editor over the game: the shot's reference point and the camera anchor, then (except in camera
         mode) the menu on a dark panel, the description bar at the bottom, the context menu or modal dialog and
         the current shot's debug drawing.
*/
// 0x82992CB0
void ShotEditor::Draw()
{
    if (mShot == NULL)
        return;

    ICamera *editCam = mEditCam;
    const bool showMenu = !mCameraMode;

    // The shot's reference point and the camera anchor.
    mGameCameraController->GetFrameComposer().DrawReferencePoint(mGameCameraController->GetRig()->GetSubjectMatrix().GetW(), mShot, true);
    Sk8::Debug::WidgetRenderer::DrawSphere(mGameCameraController->GetRig()->GetAnchorPos(), 0.1f, xcore::tRGBA::kOrange, xcore::tRGBA::kTransparent);

    const float screenWidth = static_cast<float>(editCam->GetViewportWidth());
    const float screenHeight = static_cast<float>(editCam->GetViewportHeight());

    if (showMenu)
    {
        // The menu, on a dark panel down the left of the screen.
        Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(490.0f, screenHeight), xcore::tRGBA(0.0f, 0.0f, 0.0f, 0.35f));

        int x = 20;
        int y = 100;
        int skipCount = mStartIndex;
        mRootGroup->DrawRecursive(x, y, skipCount, mCurrentWidget);

        // Scroll the menu so that the selected item stays on the screen (above y = 500).
        if (mCurrentWidget->GetY() > 500)
            ++mStartIndex;
        else if (mCurrentWidget->GetSkipped())
            --mStartIndex;
    }

    // The description bar (under the menu panel when it is shown).
    Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(showMenu ? 490.0f : 0.0f, screenHeight - 70.0f), rw::math::vpu::Vector2(screenWidth, screenHeight), xcore::tRGBA(0.0f, 0.0f, 0.0f, 0.35f));

    // The description of the selected item, or in camera mode how to leave it.
    if (mCurrentWidget != NULL)
    {
        xcore::tRGBA rgba;
        rgba = !showMenu ? xcore::tRGBA(1.0f, 0.75f, 0.0f, 1.0f) : xcore::tRGBA(0.4f, 0.4f, 0.4f, 1.0f);
        const char *text = showMenu ? mCurrentWidget->GetDescription() : "Press OK to return to Shot Editor";
        Sk8::Debug::WidgetRenderer::DrawText2D(40, static_cast<int>(screenHeight) - 48, rgba, "%s", text);
    }

    if (mDialogBoxActive)
        DrawModalDialog();
    else
        DrawContextMenu();

    mGameCameraController->DrawCurrentShot(true);
}

// 0x8296BA88
void ShotEditor::ResetControls()
{
    static_cast<ToggleOptionMenuItemWidget *>(mWidgets[CTRL_EDIT_CAMERA_POSITION])->SetValue(false);
}

/**
  \brief Updates the editor for a frame: the game camera controller and its rig in editor mode, the menu items of
         the edited shot (the current shot's definition) and their visibility, the camera and the input.
  \param dT     Frame time.
  \param input  The controller input.
*/
// 0x829AFAD0
void ShotEditor::Update(const float dT, Sk8::Input::InputSK8 *input)
{
    // A hidden item, or one in a hidden group, can not stay selected.
    if (!mCurrentWidget->GetIsVisible() || (mCurrentWidget->GetGroup() != NULL && !mCurrentWidget->GetGroup()->GetIsVisible()))
        mCurrentWidget = mRootGroup->GetChild(0);

    mGameCameraController->Update(dT, 0, true);
    mShot = const_cast<ShotDefinition *>(mGameCameraController->GetShotManager()->GetCurrentShot()->GetShotDefinitionConst());

    UpdateShotParameterWidgetMapping();
    SetWidgetVisibility();

    switch (mShot->GetDiscreteParameterValue<ShotTypeID>(ShotType))
    {
    case ST_NORMAL:
        UpdateForNormalShot();
        break;

    case ST_BLENDED:
        UpdateForBlendedShot();
        break;
    }

    mGameCameraController->GetRig()->DoUpdate(mGameCameraController->GetActor(), dT, true, false);
    UpdateCamera();
    UpdateInput(dT, input);
    UpdateBlendPointConstraints();
}

/**
  \brief Keeps the blend points in order: of two neighbouring points that cross, the one being edited is held at
         the other (only points whose next blend shot is chosen are checked).
*/
// 0x829931B0
void ShotEditor::UpdateBlendPointConstraints()
{
    for (int pointIndex = 0; pointIndex < CTRL_BLEND_POINT_5 - CTRL_BLEND_POINT_1; ++pointIndex)
    {
        if (mShot->GetShotChoiceParameterValue(static_cast<ShotParameterID>(BlendShot2 + pointIndex)) == NULL)
            break;

        FloatParameterMenuItemWidget *pointWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_POINT_1 + pointIndex]);
        FloatParameterMenuItemWidget *nextPointWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_POINT_2 + pointIndex]);
        FloatShotParameter *point = pointWidget->GetFloatShotParameter();
        FloatShotParameter *nextPoint = nextPointWidget->GetFloatShotParameter();
        if (point->Get() > nextPoint->Get())
        {
            if (mCurrentWidget == pointWidget)
                point->Set(nextPoint->Get());
            else
                nextPoint->Set(point->Get());
        }
    }
}

/**
  \brief Points every parameter editor of the menu at its parameter of the edited shot.
*/
// 0x8299CF10
void ShotEditor::UpdateShotParameterWidgetMapping()
{
    MapWidgetToShotParameter(mShot, CTRL_SHOT_TYPE, ShotType);
    MapWidgetToShotParameter(mShot, CTRL_FRAMING_X, FramingX);
    MapWidgetToShotParameter(mShot, CTRL_FRAMING_X, FramingX);
    MapWidgetToShotParameter(mShot, CTRL_FRAMING_Y, FramingY);
    MapWidgetToShotParameter(mShot, CTRL_HEADING, Heading);
    MapWidgetToShotParameter(mShot, CTRL_ELEVATION, Elevation);
    MapWidgetToShotParameter(mShot, CTRL_ARM_LENGTH, ArmLength);
    MapWidgetToShotParameter(mShot, CTRL_FIXED_DUTCH, FixedDutch);
    MapWidgetToShotParameter(mShot, CTRL_LENS_LENGTH, LensLength);
    MapWidgetToShotParameter(mShot, CTRL_USE_PREVIOUS_SHOT, UsePreviousShot);
    MapWidgetToShotParameter(mShot, CTRL_HEAD_WEIGHT, HeadWeight);
    MapWidgetToShotParameter(mShot, CTRL_HIPS_WEIGHT, HipsWeight);
    MapWidgetToShotParameter(mShot, CTRL_COM_WEIGHT, COMWeight);
    MapWidgetToShotParameter(mShot, CTRL_GRIND_WEIGHT, GrindWeight);
    MapWidgetToShotParameter(mShot, CTRL_BOARD_WEIGHT, BoardWeight);
    MapWidgetToShotParameter(mShot, CTRL_TRAJECTORY_WEIGHT, TrajectoryWeight);
    MapWidgetToShotParameter(mShot, CTRL_ANCHOR_WEIGHT, AnchorWeight);
    MapWidgetToShotParameter(mShot, CTRL_TRANSITION_TIME, TransitionTime);
    MapWidgetToShotParameter(mShot, CTRL_DIRECTION_SMOOTHING, DirectionSmoothing);
    MapWidgetToShotParameter(mShot, CTRL_ELEVATION_SMOOTHING, ElevationSmoothing);
    MapWidgetToShotParameter(mShot, CTRL_MIRROR_FOR_STANCE, MirrorForStance);
    MapWidgetToShotParameter(mShot, CTRL_SHOT_BLUR, ShotBlur);
    MapWidgetToShotParameter(mShot, CTRL_TRANSITION_BLUR, TransitionBlur);
    MapWidgetToShotParameter(mShot, CTRL_OPACITY, Opacity);
    MapWidgetToShotParameter(mShot, CTRL_FOLLOW_IN_AIR, FollowSubjectInAir);
    MapWidgetToShotParameter(mShot, CTRL_SNAP_REFERENCE, SnapToReferencePoint);
    MapWidgetToShotParameter(mShot, CTRL_COMPASS_NORTH, CompassNorth);
    MapWidgetToShotParameter(mShot, CTRL_ANCHOR, Anchor);
    MapWidgetToShotParameter(mShot, CTRL_COLLISION, Collision);
    MapWidgetToShotParameter(mShot, CTRL_PAN_SMOOTHING, PanSmoothing);
    MapWidgetToShotParameter(mShot, CTRL_TILT_SMOOTHING, TiltSmoothing);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_SHOT_1, BlendShot1);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_SHOT_2, BlendShot2);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_SHOT_3, BlendShot3);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_SHOT_4, BlendShot4);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_SHOT_5, BlendShot5);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_POINT_1, BlendPoint1);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_POINT_2, BlendPoint2);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_POINT_3, BlendPoint3);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_POINT_4, BlendPoint4);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_POINT_5, BlendPoint5);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_VALUE, BlendValue);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_TYPE, BlendType);
    MapWidgetToShotParameter(mShot, CTRL_BLEND_SMOOTHING, BlendSmoothing);
}

// 0x8296BAA0
void ShotEditor::UpdateForNormalShot()
{
    mWidgets[CTRL_GROUP_BLEND]->SetIsVisible(false);
}

/**
  \brief Shows the blend items a blended shot uses: the blend value (0 to 1) only for a static blend, the chosen
         blend shots and the next empty one, and a blend point per chosen shot.
*/
// 0x82993268
void ShotEditor::UpdateForBlendedShot()
{
    if (static_cast<DiscreteParameterMenuItemWidget<BlendTypeID> *>(mWidgets[CTRL_BLEND_TYPE])->GetDiscreteShotParameter()->Get() != BT_STATIC)
    {
        mWidgets[CTRL_BLEND_VALUE]->SetIsVisible(false);
    }
    else
    {
        FloatParameterMenuItemWidget *blendValueWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_BLEND_VALUE]);
        blendValueWidget->SetLowLimit(0.0f);
        blendValueWidget->SetHighLimit(1.0f);
        blendValueWidget->SetNumDetents(0);
        mWidgets[CTRL_BLEND_VALUE]->SetIsVisible(true);
    }

    int numBlendShots;
    for (numBlendShots = 0; numBlendShots < ShotParameterCollection::mMaxBlendShots; ++numBlendShots)
    {
        if (mShot->GetShotChoiceParameterValue(static_cast<ShotParameterID>(BlendShot1 + numBlendShots)) == NULL)
            break;
    }

    for (int blendIndex = 0; blendIndex < ShotParameterCollection::mMaxBlendShots; ++blendIndex)
    {
        mWidgets[CTRL_BLEND_POINT_1 + blendIndex]->SetIsVisible(blendIndex < numBlendShots);
        mWidgets[CTRL_BLEND_SHOT_1 + blendIndex]->SetIsVisible(blendIndex <= numBlendShots);
    }
}

/**
  \brief Shows the groups of the edited shot's type: a normal shot's camera, dynamics, reference point and options
         (the precision parameters only when the editor's ShowPrecisionParameters is set), or a blended shot's
         blend group.
*/
// 0x8299DC30
void ShotEditor::SetWidgetVisibility()
{
    bool blended = false;

    switch (mShot->GetDiscreteParameterValue<ShotTypeID>(ShotType))
    {
    case ST_NORMAL:
        {
            blended = false;
            const bool showPrecisionParameters = mAttribsEditor.ShowPrecisionParameters();
            mWidgets[CTRL_FRAMING_X]->SetIsVisible(showPrecisionParameters);
            mWidgets[CTRL_FRAMING_Y]->SetIsVisible(showPrecisionParameters);
            mWidgets[CTRL_HEADING]->SetIsVisible(showPrecisionParameters);
            mWidgets[CTRL_ELEVATION]->SetIsVisible(showPrecisionParameters);
            mWidgets[CTRL_ARM_LENGTH]->SetIsVisible(showPrecisionParameters);
            mWidgets[CTRL_FRAMING_X]->SetIsVisible(showPrecisionParameters);
            mWidgets[CTRL_FIXED_DUTCH]->SetIsVisible(showPrecisionParameters);
        }
        break;

    case ST_BLENDED:
        blended = true;
        break;

    default:
// The assert reports the line of the original file.
#line 773
        XCORE_ASSERT(0);
        break;
    }

    mWidgets[CTRL_GROUP_BLEND]->SetIsVisible(blended);
    mWidgets[CTRL_GROUP_CAMERA]->SetIsVisible(!blended);
    mWidgets[CTRL_GROUP_CAMERA_DYNAMICS]->SetIsVisible(!blended);
    mWidgets[CTRL_GROUP_REFERENCE_POINT]->SetIsVisible(!blended);
    mWidgets[CTRL_GROUP_OPTIONS]->SetIsVisible(!blended);
}

/**
  \brief Reads the action button (which acts when released) and the list scroller, then updates the camera or the
         menu by the controller, and copies the edited definition into the current shot.
  \param dT      Frame time.
  \param pInput  The controller input.
*/
// 0x829A5670
void ShotEditor::UpdateInput(const float dT, Sk8::Input::InputSK8 *pInput)
{
    mActionButtonDown = pInput->getShotEditorActionButtonState();
    mActionButtonClicked = !mActionButtonDown && mActionButtonDownLast;

    mScroller.Update(dT, pInput);

    if (mCameraMode)
        UpdateCameraInput(dT, pInput);
    else
        UpdateEditorInput(dT, pInput);

    ShotInstance *currentShot = mGameCameraController->GetShotManager()->GetCurrentShot();
    currentShot->Clone(currentShot->GetShotDefinitionConst());

    mActionButtonDownLast = mActionButtonDown;
}

/**
  \brief Menu input: the modal dialog or, while the action button is held, the context menu; the left stick edits
         the selected item (a full push accelerates, up to 10) and the shoulders edit it too; the list scroller
         moves the selection up and down.
  \param dT      Frame time.
  \param pInput  The controller input.
*/
// 0x8297CF28
void ShotEditor::UpdateEditorInput(const float dT, Sk8::Input::InputSK8 *pInput)
{
    if (mDialogBoxActive)
    {
        UpdateModalDialog();
        return;
    }

    if (mActionButtonDown)
        ActivateContextMenu(dT);
    UpdateContextMenu(dT);

    mLastSubjectMatrix = mGameCameraController->GetRig()->GetSubjectMatrix();

    float horizontal = pInput->getLeftAnalogStickLRValue();
    const float shoulder = pInput->getShotEditorShoulderValue();
    if (pInput->getShotEditorRollValue() != 0.0f)
        horizontal = pInput->getShotEditorRollValue();

    if (horizontal == 0.0f)
    {
        mAccumulatedHorizontal = 0.0f;
    }
    else if (fabsf(mAccumulatedHorizontal) < 0.9f || fabsf(horizontal) < 0.9f)
    {
        mAccumulatedHorizontal = horizontal;
    }
    else
    {
        // Held fully over, the push grows with time.
        mAccumulatedHorizontal += horizontal * dT;
        mAccumulatedHorizontal = rw::math::fpu::Min(mAccumulatedHorizontal, 10.0f);
    }

    if (mCurrentWidget != NULL)
    {
        mCurrentWidget->OnEdit(this, dT, mAccumulatedHorizontal);
        mCurrentWidget->OnShoulderEdit(this, dT, shoulder);
    }

    // The selection moves while the action button is up.
    const Sk8::Debug::ListScroller::ScrollAction scrollAction = mScroller.GetAction();
    if (!mActionButtonDown)
    {
        if (scrollAction == Sk8::Debug::ListScroller::SA_DOWN)
        {
            if (mCurrentWidget->GetNextDown() != NULL)
            {
                Sk8::Debug::MenuItemWidget *nextWidget = mCurrentWidget->GetNextDown();
                nextWidget->OnFocus(this);
                mScroller.Reset();
                mCurrentWidget = nextWidget;
            }
        }
        else if (scrollAction == Sk8::Debug::ListScroller::SA_UP)
        {
            if (mCurrentWidget->GetNextUp() != NULL)
            {
                Sk8::Debug::MenuItemWidget *nextWidget = mCurrentWidget->GetNextUp();
                nextWidget->OnFocus(this);
                mScroller.Reset();
                mCurrentWidget = nextWidget;
            }
        }
    }
}

/**
  \brief Camera mode input: the sticks and triggers move the edit camera in its horizontal plane and up and down,
         turn it (pitch limited to 89 degrees; with LockCameraLookatToHorizonPoint the heading follows the
         skateboard), roll it and zoom it; the camera follows the subject's movement. The action button leaves
         camera mode; the shot parameters are measured from the camera every frame.
  \param dT      Frame time.
  \param pInput  The controller input.
*/
// 0x829A3288
void ShotEditor::UpdateCameraInput(const float dT, Sk8::Input::InputSK8 *pInput)
{
    /// What the camera mode input moves (the seven values read below).
    enum Action
    {
        TRANS_X = 0,
        TRANS_Y = 1,
        TRANS_Z = 2,
        YAW = 3,
        PITCH = 4,
        ROLL = 5,
        FOV = 6,
        NUM_ACTIONS = 7,
    };

    // The sticks and triggers, scaled by the frame time and the edit speeds.
    float moveX = -pInput->getShotEditorTranslateXValue();
    float moveY = -pInput->getShotEditorTranslateYValue();
    float moveZ = pInput->getShotEditorTranslateZValue();
    float yaw = -pInput->getShotEditorYawValue();
    float pitch = -pInput->getShotEditorPitchValue();
    float fov = -pInput->getShotEditorFOVValue();
    float roll = pInput->getShotEditorRollValue();

    moveX = transSpeed * (moveX * dT);
    moveY = heightSpeed * (moveY * dT);
    moveZ = transSpeed * (moveZ * dT);
    yaw = rotSpeed * (yaw * dT);
    pitch = rotSpeed * (pitch * dT);
    roll = rollSpeed * (roll * dT);
    fov = fovSpeed * (fov * dT);

    // Move sideways and forwards in the horizontal plane of the camera, and up and down.
    rw::math::vpu::Matrix44Affine mtx = mEditCam->GetMatrix();
    mtx.SetW(mtx.GetW() + Math::NormalizeXZ(mtx.GetX()) * moveX + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f) * moveY + Math::NormalizeXZ(mtx.GetZ()) * moveZ);

    // Pitch (stopping short of straight up and down), yaw and roll accumulate in mCameraRotation.
    const float pitchLimit = rw::math::fpu::DEGREES_TO_RADIANS * 89.0f;
    mCameraRotation.SetX(rw::math::vpu::Clamp(mCameraRotation.GetX() + pitch, rw::math::vpu::VecFloat(-pitchLimit), rw::math::vpu::VecFloat(pitchLimit)));
    mCameraRotation.SetY(mCameraRotation.GetY() + yaw);
    mCameraRotation.SetZ(mCameraRotation.GetZ() + roll);

    rw::math::vpu::Vector3 pitchYawEuler(mCameraRotation.GetX(), mCameraRotation.GetY(), 0.0f);
    if (mAttribsEditor.LockCameraLookatToHorizonPoint())
    {
        // The heading is the skateboard's.
        rw::math::vpu::Vector3 boardZ(0.0f, 0.0f, 1.0f);
        const Sk8::Actor *actor = mGameCameraController->GetActor();
        if (actor != NULL)
            boardZ = actor->GetPhysOut()->GetSkateboardReckoning()->GetEffectiveTransform().GetZ();
        pitchYawEuler.SetY(Math::GetHeadingFromVector(boardZ));
    }

    // Roll about the camera's own look direction.
    rw::math::vpu::Matrix33 rotMtx = rw::math::vpu::Matrix33FromEulerXYZ(pitchYawEuler);
    rotMtx = Math::RotateAroundArbitraryAxis(rotMtx, rotMtx.GetZ(), mCameraRotation.GetZ());
    mtx.SetX(rotMtx.GetX());
    mtx.SetY(rotMtx.GetY());
    mtx.SetZ(rotMtx.GetZ());

    // The camera moves with the subject.
    mtx.GetW() += mGameCameraController->GetRig()->GetSubjectMatrix().GetW() - mLastSubjectMatrix.GetW();

    mEditCam->SetMatrix(mtx);
    mEditCam->SetFOVY(mEditCam->GetFOVY() + fov);

    if (mActionButtonClicked)
        ResetControls();

    CopyCameraSettingsToShotParameters();
    mLastSubjectMatrix = mGameCameraController->GetRig()->GetSubjectMatrix();
}

/**
  \brief Removes a stick dead zone: inside it the result is 0, outside the push is rescaled to start at 0 at its edge
         and reach 1 at full push.
  \param deadzone  The dead zone (0 to 1).
  \param amount    The stick position, -1 to 1.
  \return          The rescaled position.
*/
// 0x8296BAB8
float ShotEditor::ApplyDeadzone(float deadzone, float amount)
{
    if (fabsf(amount) < deadzone)
        return 0.0f;
    if (amount > 0.0f)
        amount -= deadzone;
    else
        amount += deadzone;
    return amount / (1.0f - deadzone);
}

/**
  \brief The offset of a camera from the camera anchor of the rig (the subject dummy at the reference height).
  \param camera  The camera.
  \return        The camera position less the anchor position.
*/
// 0x8297D290
rw::math::vpu::Vector3 ShotEditor::CalculateCameraOffsetFromAnchor(ICamera *camera)
{
    const rw::math::vpu::Vector3 anchorPos = mGameCameraController->GetRig()->GetAnchorPos();
    return camera->GetMatrix().GetW() - anchorPos;
}

/**
  \brief The heading of a camera seen from the subject, relative to the edited shot's compass north (negated when
         the stance is mirrored).
  \param subjectMtx  The subject's transform.
  \param camera      The camera.
  \return            The heading.
*/
// 0x8299DD58
Math::Angle ShotEditor::CalculateHeading(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera)
{
    rw::math::vpu::Vector3 camDir = camera->GetMatrix().GetW() - subjectMtx.GetW();
    camDir = rw::math::vpu::Normalize(camDir);
    const rw::math::vpu::Vector3 euler = Math::EulerXYZFromNormalizedVector(camDir, 0.0f);

    // A locked compass north is 0.
    Math::Angle compassNorth(0.0f);
    switch (mShot->GetDiscreteParameterValue<CompassNorthID>(CompassNorth))
    {
    case CN_SUBJECT_VELOCITY:
        compassNorth = mGameCameraController->GetCompassNorthVelocityBased().Radians();
        break;

    case CN_UPHILL:
        compassNorth = mGameCameraController->GetCompassNorthInclineBased().Radians();
        break;
    }

    Math::Angle heading = static_cast<float>(-euler.GetY()) - compassNorth.Radians();
    if (mGameCameraController->GetMirroredStance())
        return -heading;
    return heading;
}

/**
  \brief The elevation of a camera seen from the subject.
  \param subjectMtx  The subject's transform.
  \param camera      The camera.
  \return            The elevation (radians).
*/
// 0x82993380
float ShotEditor::CalculateElevation(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera)
{
    const rw::math::vpu::Vector3 armDir = rw::math::vpu::Normalize(camera->GetPosition() - subjectMtx.GetW());
    const rw::math::vpu::Vector3 armEuler = Math::EulerXYZFromNormalizedVector(armDir, 0.0f);
    return armEuler.GetX();
}

/**
  \brief The distance from the subject to a camera.
  \param subjectMtx  The subject's transform.
  \param camera      The camera.
  \return            The distance.
*/
// 0x8296BB28
float ShotEditor::CalculateArmLength(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera)
{
    return rw::math::vpu::Magnitude(subjectMtx.GetW() - camera->GetPosition());
}

/**
  \brief The horizontal distance from the subject to a camera.
  \param subjectMtx  The subject's transform.
  \param camera      The camera.
  \return            The distance in the XZ plane.
*/
// 0x8297D330
float ShotEditor::CalculateDistance(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera)
{
    return rw::math::vpu::Magnitude(rw::math::vpu::Vector2(subjectMtx.GetW().GetX() - camera->GetMatrix().GetW().GetX(), subjectMtx.GetW().GetZ() - camera->GetMatrix().GetW().GetZ()));
}

/**
  \brief The height of a camera above the rig's anchor, along the skeleton root's up axis, plus the rig's y offset.
  \param subjectMtx  The subject's transform (not used).
  \param camera      The camera.
  \return            The height.
*/
// 0x82993478
float ShotEditor::CalculateHeight(const rw::math::vpu::Matrix44Affine &subjectMtx, ICamera *camera)
{
    Rig *rig = mGameCameraController->GetRig();
    const rw::math::vpu::Vector3 offset = CalculateCameraOffsetFromAnchor(camera) + rig->GetPhysOut()->GetSkeleton()->GetSkeletonRootMatrix().GetY() * rig->GetYOffset();
    return offset.GetY();
}

/**
  \brief The framing of a camera: the angles of its look direction from the direction to the shot's reference point
         (the point the shot's reference weights give), x negated when the stance is mirrored.
  \param camera  The camera.
  \return        (horizontal angle, vertical angle) in radians.
*/
// 0x82993540
rw::math::vpu::Vector2 ShotEditor::CalculateRelativeFraming(ICamera *camera)
{
    FrameComposer &frameComposer = mGameCameraController->GetFrameComposer();
    const rw::math::vpu::Matrix44Affine &subjectMtx = mGameCameraController->GetRig()->GetSubjectMatrix();
    const rw::math::vpu::Vector3 referencePoint = frameComposer.CalculateReferencePoint(
        subjectMtx.GetW(),
        mShot->GetFloatParameterValue(HeadWeight),
        mShot->GetFloatParameterValue(HipsWeight),
        mShot->GetFloatParameterValue(GrindWeight),
        mShot->GetFloatParameterValue(COMWeight),
        mShot->GetFloatParameterValue(BoardWeight),
        mShot->GetFloatParameterValue(TrajectoryWeight),
        mShot->GetFloatParameterValue(AnchorWeight));

    // The camera's look direction in the frame of a camera looking straight at the reference point.
    const rw::math::vpu::Vector3 zDir = rw::math::vpu::Normalize(referencePoint - camera->GetMatrix().GetW());
    const rw::math::vpu::Matrix33 rotMtx = Math::Matrix33FromLookAtRoll(zDir, 0.0f);
    const rw::math::vpu::Matrix33 invMtx = rw::math::vpu::Inverse(rotMtx);
    const rw::math::vpu::Vector3 lookAt = camera->GetMatrix().GetZ() * invMtx;

    rw::math::vpu::Vector3 euler = Math::EulerXYZFromNormalizedVector(lookAt, 0.0f);
    if (mGameCameraController->GetMirroredStance())
        euler.SetY(-euler.GetY());

    return rw::math::vpu::Vector2(euler.GetY(), euler.GetX());
}

/**
  \brief The roll of a camera: the angle between its x axis and the horizontal.
  \param camera  The camera.
  \return        The roll (radians), negative when the x axis points down.
*/
// 0x8297D4A0
float ShotEditor::CalculateRoll(ICamera *camera)
{
    const rw::math::vpu::Matrix44Affine mtx = camera->GetMatrix();
    const rw::math::vpu::Vector3 referenceZ(mtx.GetZ().GetX(), 0.0f, mtx.GetZ().GetZ());

    // The direction perpendicular to the x axis and the horizontal z axis: up when the camera is not rolled.
    const rw::math::vpu::Vector3 up = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::Normalize(referenceZ), mtx.GetX()));
    float roll = static_cast<float>(-rw::math::vpu::ASin(up.GetY())) + rw::math::fpu::HALF_PI;
    if (mtx.GetX().GetY() < rw::math::vpu::VecFloat(0.0f))
        roll *= -1.0f;
    return roll;
}

/**
  \brief The lens size (mm) of a camera's vertical field of view, for a medium size film.
  \param camera  The camera.
  \return        The lens size.
*/
// 0x8296BBF8
float ShotEditor::CalculateLensSize(ICamera *camera)
{
    return CameraManager::GetLensSizeFromVerticalFOV(camera->GetFOVY(), GameCameraController::kMediumSize, camera->GetAspectRatio());
}

/**
  \brief Measures the edit camera into the edited shot's parameters: heading, arm length, elevation and dutch from
         the subject (at the rig's anchor), the lens length and the framing.
*/
// 0x8299DF60
void ShotEditor::CopyCameraSettingsToShotParameters()
{
    Rig *rig = mGameCameraController->GetRig();
    rw::math::vpu::Matrix44Affine subjectMtx = rig->GetSubjectMatrix();
    subjectMtx.SetW(rig->GetAnchorPos());

    const float heading = CalculateHeading(subjectMtx, mEditCam);
    const float armLength = CalculateArmLength(subjectMtx, mEditCam);
    const float elevation = CalculateElevation(subjectMtx, mEditCam);
    const float roll = CalculateRoll(mEditCam);
    const float lensSize = CalculateLensSize(mEditCam);
    const rw::math::vpu::Vector2 framing = CalculateRelativeFraming(mEditCam);

    static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_HEADING])->GetFloatShotParameter()->Set(heading);
    static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_ARM_LENGTH])->GetFloatShotParameter()->Set(armLength);
    static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_ELEVATION])->GetFloatShotParameter()->Set(elevation);
    static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_FIXED_DUTCH])->GetFloatShotParameter()->Set(roll);

    FloatParameterMenuItemWidget *lensLengthWidget = static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_LENS_LENGTH]);
    lensLengthWidget->GetFloatShotParameter()->Set(lensSize);
    lensLengthWidget->ProcessLimits();

    static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_FRAMING_X])->GetFloatShotParameter()->Set(framing.GetX());
    static_cast<FloatParameterMenuItemWidget *>(mWidgets[CTRL_FRAMING_Y])->GetFloatShotParameter()->Set(framing.GetY());
}

/**
  \brief Puts the edit camera where the game camera is: its whole frame, or only its position.
  \param partial  true to set only the position.
*/
// 0x8296BC90
void ShotEditor::CopyShotParametersToCameraSettings(bool partial)
{
    const CameraFrame &frame = mGameCameraController->GetFrame();
    if (partial)
        mEditCam->SetPosition(frame.GetMatrix().GetW());
    else
        mEditCam->SetMatrix(frame.GetMatrix());
    mEditCam->SetFOVY(frame.GetFOV());
}

/**
  \brief Writes the shot database to its script file (under d:\data\script\).
  \return  true when the file was written.
*/
// 0x829A5790
bool ShotEditor::WriteAllShots()
{
    ShotDatabase *shotDatabase = mGameCameraController->GetShotManager()->GetShotDatabase();

    char fullfilename[1024] = "d:\\data\\script\\";
    strcat(fullfilename, shotDatabase->GetFilename());

    ShotDefinitionFileXbox2 file(fullfilename);
    return file.Write(shotDatabase) != false;
}

// 0x8296BD50
void ShotEditor::DrawShotName(ShotDefinition *shot)
{
}

/**
  \brief Points a parameter editor of the menu at a parameter of a shot.
  \param shot         The shot.
  \param controlID    The editor.
  \param parameterID  The parameter.
*/
// 0x82993830
void ShotEditor::MapWidgetToShotParameter(ShotDefinition *shot, ShotEditor::WidgetID controlID, ShotParameterID parameterID)
{
    ShotParameterMenuItemWidget *widget = static_cast<ShotParameterMenuItemWidget *>(mWidgets[controlID]);
    widget->SetShotParameter(shot->GetShotParameter(parameterID));
}

/**
  \brief Leaves the edit camera to the controller in camera mode, or puts it where the game camera is; sets the
         shot's fixed dutch as the frame composer's roll and snaps the rig's heading and elevation trackers.
*/
// 0x829938C0
void ShotEditor::UpdateCamera()
{
    Rig *rig = mGameCameraController->GetRig();

    if (static_cast<ToggleOptionMenuItemWidget *>(mWidgets[CTRL_EDIT_CAMERA_POSITION])->GetValue())
    {
        mCameraMode = true;
    }
    else
    {
        mCameraMode = false;
        CopyShotParametersToCameraSettings(false);
    }

    const Math::Angle fixedDutch = mShot->GetAngleParameterValue(FixedDutch);
    mGameCameraController->GetFrameComposer().SetRoll(fixedDutch);

    rig->UpdateHeadingTrackerInstant();
    rig->UpdateElevationTrackerInstant();
}

/**
  \brief Opens the modal dialog with a message (lines separated by '\n'), closed with the action button.
  \param text     The message, shorter than mMaxDialogMessageLength.
  \param choice1  Not used.
  \param choice2  Not used.
*/
// 0x8296BD58
// (#line: the body starts on line 1301 as in the original file; the assert reports line 1302.)
void ShotEditor::ShowModalDialog(const char *text, const char *choice1, const char *choice2)
#line 1301
{
    XCORE_ASSERT(strlen( text ) < mMaxDialogMessageLength);
    strcpy(mDialogBoxMessage, text);
    mDialogBoxActive = true;
}

/**
  \brief Counts the time the action button is held towards opening the context menu (starting at its first
         function).
  \param dT  Frame time.
*/
// 0x8296BE20
void ShotEditor::ActivateContextMenu(const float dT)
{
    if (mContextMenuTimer == 0.0f)
        mContextMenuIndex = 0;
    mContextMenuTimer += dT;
}

/**
  \brief Context menu input: a click runs the chosen function of the selected item and closes the menu; the list
         scroller moves the choice up and down (the last function, Cancel, is past the item's functions).
  \param dT  Frame time.
*/
// 0x8296BE58
void ShotEditor::UpdateContextMenu(const float dT)
{
    if (mContextMenuTimer == 0.0f)
        return;

    if (mActionButtonClicked)
    {
        mCurrentWidget->OnFunction(this, mContextMenuIndex);
        mContextMenuTimer = 0.0f;
        mActionButtonClicked = false;
    }

    switch (mScroller.GetAction())
    {
    case Sk8::Debug::ListScroller::SA_UP:
        if (--mContextMenuIndex < 0)
            mContextMenuIndex = 0;
        break;

    case Sk8::Debug::ListScroller::SA_DOWN:
        {
            // Past the item's functions only Cancel is left.
            char functionName[256];
            ++mContextMenuIndex;
            if (mCurrentWidget->GetFunctionName(this, mContextMenuIndex - 1, functionName) == NULL)
                --mContextMenuIndex;
        }
        break;
    }
}

/**
  \brief Draws the context menu once the action button has been held long enough: a button per function of the
         selected item, under it, and a Cancel button; the chosen one is highlighted.
*/
// 0x8297D6C0
void ShotEditor::DrawContextMenu()
{
    char functionName[128];
    if (mContextMenuTimer < mContextMenuActivationDuration || mCurrentWidget->GetFunctionName(this, 0, functionName) == NULL)
        return;

    const xcore::tRGBA dialogRGBA(0.4f, 0.4f, 0.4f, 1.0f);
    const xcore::tRGBA buttonRectRGBA(1.0f, 0.75f, 0.0f, 1.0f);
    const xcore::tRGBA buttonTextRGBA = xcore::tRGBA::kBlack;

    int y = mCurrentWidget->GetY() - 16;
    int functionIndex = 0;
    while (mCurrentWidget->GetFunctionName(this, functionIndex, functionName) != NULL)
    {
        Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(200.0f, static_cast<float>(y)), rw::math::vpu::Vector2(700.0f, static_cast<float>(y + 28)), functionIndex == mContextMenuIndex ? buttonRectRGBA : dialogRGBA);
        Sk8::Debug::WidgetRenderer::DrawText2D(206, y + 19, functionIndex == mContextMenuIndex ? buttonTextRGBA : xcore::tRGBA::kWhite, functionName);
        ++functionIndex;
        y += 28;
    }

    Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(200.0f, static_cast<float>(y)), rw::math::vpu::Vector2(700.0f, static_cast<float>(y + 28)), functionIndex == mContextMenuIndex ? buttonRectRGBA : dialogRGBA);
    Sk8::Debug::WidgetRenderer::DrawLine2D(rw::math::vpu::Vector2(200.0f, static_cast<float>(y)), rw::math::vpu::Vector2(700.0f, static_cast<float>(y)), xcore::tRGBA::kWhite);
    Sk8::Debug::WidgetRenderer::DrawText2D(206, y + 19, functionIndex == mContextMenuIndex ? buttonTextRGBA : xcore::tRGBA::kWhite, "Cancel");
}

// 0x8296BF80
void ShotEditor::UpdateModalDialog()
{
    if (mActionButtonClicked)
    {
        mDialogBoxActive = false;
        mActionButtonClicked = false;
    }
}

/**
  \brief Draws the modal dialog: a white-framed grey box with an OK button and the message, a line per '\n'.
*/
// 0x8297DB00
void ShotEditor::DrawModalDialog()
{
    const xcore::tRGBA &dialogRGBA = xcore::tRGBA(0.4f, 0.4f, 0.4f, 1.0f);
    const xcore::tRGBA &buttonRectRGBA = xcore::tRGBA(1.0f, 0.75f, 0.0f, 1.0f);
    const xcore::tRGBA buttonTextRGBA = xcore::tRGBA::kBlack;
    const xcore::tRGBA &textRGBA = xcore::tRGBA::kWhite;

    Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(598.0f, 148.0f), rw::math::vpu::Vector2(1002.0f, 452.0f), textRGBA);
    Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(600.0f, 150.0f), rw::math::vpu::Vector2(1000.0f, 450.0f), dialogRGBA);
    Sk8::Debug::WidgetRenderer::DrawRectangle(rw::math::vpu::Vector2(860.0f, 400.0f), rw::math::vpu::Vector2(980.0f, 440.0f), buttonRectRGBA);
    Sk8::Debug::WidgetRenderer::DrawText2D(906, 427, buttonTextRGBA, "OK");

    // Each line is cut out of the message for drawing, then the '\n' is put back.
    char *line = mDialogBoxMessage;
    int y = 190;
    for (char *c = mDialogBoxMessage; ; ++c)
    {
        const bool lastLine = (*c == 0);
        if (*c == '\n' || lastLine)
        {
            *c = 0;
            Sk8::Debug::WidgetRenderer::DrawText2D(620, y, textRGBA, line);
            if (lastLine)
                break;
            line = c + 1;
            *c = '\n';
            y += 20;
        }
    }
}

/**
  \brief Renames the edited shot to a unique name made from the editor's new shot name, and relabels its menu item.
*/
// 0x829939E8
void ShotEditor::RenameShot()
{
    ShotManager *shotManager = mGameCameraController->GetShotManager();
    ShotDatabase *shotDatabase = shotManager->GetShotDatabase();

    char uniqueName[ShotParameter::mMaxNameLength];
    shotDatabase->GetUniqueName(mAttribsEditor.NewShotName(), uniqueName);

    Attrib::Gen::camera attribs(EDITOR_COLLECTION_KEY, 0);
    ShotDefinition *shot = const_cast<ShotDefinition *>(shotManager->GetCurrentShot()->GetShotDefinitionConst());
    shotDatabase->GetUniqueName(attribs.NewShotName(), uniqueName);
    shot->SetName(uniqueName);

    static_cast<ChooseShotFunctionMenuItemWidget *>(mCurrentWidget)->SetShot(shot);
}

// 0x8296BFA8
void ShotEditor::DeleteShot()
{
    ShowModalDialog("Not yet implemented.", NULL, NULL);
}

/**
  \brief Mirrors the current shot from left to right: negates its heading, horizontal framing and fixed dutch.
*/
// 0x82993AC8
void ShotEditor::MirrorShot()
{
    ShotInstance *currentShot = mGameCameraController->GetShotManager()->GetCurrentShot();

    const Math::Angle heading = currentShot->GetAngleParameterValue(Heading);
    const Math::Angle framingX = currentShot->GetAngleParameterValue(FramingX);
    const Math::Angle fixedDutch = currentShot->GetAngleParameterValue(FixedDutch);

    currentShot->SetAngleParameterValue(Heading, -heading);
    currentShot->SetAngleParameterValue(FramingX, -framingX);
    currentShot->SetAngleParameterValue(FixedDutch, -fixedDutch);
}

// 0x8296BFC8
void ShotEditor::DuplicateShot(ShotGroup *group)
{
}

/**
  \brief Creates a shot in a group (named from the editor's new shot name, a copy of the current shot), makes it the
         current shot and selects its menu item.
  \param group  The shot group.
*/
// 0x829AC5D0
void ShotEditor::CreateShot(ShotGroup *group)
{
    ShotManager *shotManager = mGameCameraController->GetShotManager();
    ShotDatabase *shotDatabase = shotManager->GetShotDatabase();

    Attrib::Gen::camera attribs(EDITOR_COLLECTION_KEY, 0);
    // An empty name lets the database make one up.
    const char *name = attribs.NewShotName();
    if (*name == 0)
        name = NULL;

    ShotDefinition *shot = shotDatabase->CreateShot(name, group);
    shot->Clone(shotManager->GetCurrentShot());
    shotManager->SetShot(shot);

    CreateShotGroupMenuItems();
    MakeShotVisibleInMenu(shot);
    mCurrentWidget = FindWidgetForShot(static_cast<Sk8::Debug::GroupMenuItemWidget *>(mWidgets[CTRL_SHOTGROUPS]), shot);
}

/**
  \brief Makes a shot the current shot.
  \param shot        The shot.
  \param resetMenus  true to fold the shot groups and select the first menu item.
*/
// 0x829A9BD8
void ShotEditor::GoToShot(ShotDefinition *shot, bool resetMenus)
{
    mGameCameraController->GetShotManager()->SetShot(shot);
    if (resetMenus)
    {
        CloseShotGroups();
        mCurrentWidget = mRootGroup->GetChild(0);
    }
}

} // namespace Camera
} // namespace Sk8
