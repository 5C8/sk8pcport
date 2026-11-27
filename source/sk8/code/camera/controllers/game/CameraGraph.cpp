// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The camera state graph: the hierarchical state controller the game camera runs, its choose-shot behaviour and
/// the conditions its transitions test (skater state, trajectory, inclines and grinds from the camera controller).

#include "cameragraph.h"

#include "camera/cameramanager.h"
#include "gamecameracontroller.h"
#include "rig.h"
#include "shotmanager.h"
#include "debug/debugoverlay.h"
#include "entity/actor.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_state.h"
#include "physics/phystypes.h"
#include "rw/core/stdc/string.h"
#include "rw/math/fpu.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"
#include "state/statecontext.h"
#include "state/statefactory.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"

#include <math.h>
#include <string.h>

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Camera {

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

static cVarBoolRef kbLockShot("Camera_Debug", "kbLockShot", "Lock shot", false, NULL);

/**
  \brief Loads the camera state graph from filename into a new hierarchical controller whose context is the
         actor and the game camera controller.
  \param actor                  The skater the camera follows.
  \param pGameCameraController  The game camera controller the conditions read.
  \param filename               The state graph file.
*/
// 0x829764A0
CameraGraph::CameraGraph(const Sk8::Actor *actor, GameCameraController *pGameCameraController, const char *filename)
: mGameCameraController(pGameCameraController)
{
    StateGraph::Context context(const_cast<Sk8::Actor *>(actor));
    context.SetGameCameraController(pGameCameraController);

    mController = new StateGraph::HierarchicalController(context, StateGraph::DEBUG_NONE, StateGraph::DEBUG_NO_BUFFER);
    mController->Load(filename);
}

/**
  \brief Destroys the hierarchical controller.
*/
// 0x82967438
CameraGraph::~CameraGraph()
{
    delete mController;
}

/**
  \brief ITransitionResolver: nothing to do (the context keeps the actor it was built with).
  \param actor  The new skater.
*/
// 0x829674B0
void CameraGraph::SetActor(const Sk8::Actor *actor)
{
}

/**
  \brief Steps the state graph by the fixed update time (dT is ignored).
  \param dT  The frame time (seconds).
*/
// 0x829674B8
void CameraGraph::Update(float dT)
{
    mController->Update(kUpdateTime);
}

/**
  \brief Prints the path of the current camera state (not in the shot editor, nor while the camera is multithreaded).
  \param shotEditor  Whether the shot editor runs the camera.
*/
// 0x829899B8
void CameraGraph::Resolve(bool shotEditor)
{
    if (!shotEditor)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        const StateGraph::State *state = mController->GetCurrentState();
        if (state != NULL && !kbEnableMultithreadedCamera)
            overlay.DrawText2D(40, 40, xcore::tRGBA::kWhite, false, state->GetPath());
    }
}

/**
  \brief Whether the state graph has a state at pathname (state names separated by '.', from the root).
  \param pathname  The path.
  \return          True when it exists.
*/
// 0x82998700
bool CameraGraph::GetPathExists(const char *pathname)
{
    return GetPathExistsRecursive(mController->GetRootState(), pathname);
}

/**
  \brief Whether state matches the first name of pathname and, for a longer path, one of its children has the rest.
  \param state     The state.
  \param pathname  The path from state.
  \return          True when the path exists.
*/
// 0x82989AA8
#line 92
bool CameraGraph::GetPathExistsRecursive(StateGraph::State *state, const char *pathname)
{
    const unsigned int length = strlen(pathname);

    // The end of the first name.
    unsigned int nameLength;
    for (nameLength = 0; nameLength < length; ++nameLength)
    {
        if (pathname[nameLength] == '.')
            break;
    }

#line 105
    XCORE_PRINT("Camera", "state->GetName() == %s\n", state->GetName());
    // Binary bug, kept: compares one character fewer than the first name.
    if (strncmp(pathname, state->GetName(), nameLength - 1) == 0)
    {
        if (nameLength == length)
            return true;

        const char *childPath = &pathname[nameLength + 1];
        for (unsigned int i = 0; i < state->GetChildCount(); ++i)
        {
            if (GetPathExistsRecursive(state->GetChild(i).get(), childPath))
                return true;
        }
    }

    return false;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829674D0
CameraSubjectAcceleration::CameraSubjectAcceleration(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the subject acceleration (camera rig) (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82967590
float CameraSubjectAcceleration::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetRig()->GetSubjectAccelerationScalar();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829675C8
CameraSubjectSpeed::CameraSubjectSpeed(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the subject speed (camera rig) (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82989CA0
float CameraSubjectSpeed::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetRig()->GetSubjectSpeed();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967620
CameraSubjectSpeedY::CameraSubjectSpeedY(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the vertical subject speed (camera rig) (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x829766D8
float CameraSubjectSpeedY::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetRig()->GetSubjectVelocity().GetY();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967678
InclineAlignmentAngle::InclineAlignmentAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the incline alignment angle in degrees (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82976788
float InclineAlignmentAngle::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetInclineAlignmentAngle().Degrees();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829676D0
TransferAngle::TransferAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the transfer angle in degrees (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82967720
float TransferAngle::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetTransferAngle() * rw::math::fpu::RADIANS_TO_DEGREES;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967760
InclineAngle::InclineAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the incline angle in degrees (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x829768E0
float InclineAngle::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetInclineAngle().Degrees();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829677B8
InclineAngleAbs::InclineAngleAbs(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the absolute incline angle in degrees (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x829769D0
float InclineAngleAbs::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return fabsf(context.GetGameCameraController()->GetInclineAngleAbs().Degrees());
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967810
LaunchInclineAngle::LaunchInclineAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the absolute incline angle at launch in degrees (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82976AC8
float LaunchInclineAngle::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetInclineAngleAbsOnLaunch().Degrees();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967868
LandingInclineAngle::LandingInclineAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the absolute incline angle at the landing in degrees (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82976BB8
float LandingInclineAngle::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetInclineAngleAbsOnLanding().Degrees();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829678C0
TrajectoryProgressWarped::TrajectoryProgressWarped(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the warped progress along the trajectory (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82989CC8
float TrajectoryProgressWarped::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetTrajectoryProgressWarped();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967918
UpcomingGrindAngle::UpcomingGrindAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the upcoming grind angle in degrees (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82989CF0
float UpcomingGrindAngle::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetUpcomingGrindAngle().Degrees();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967970
PredictedAirTime::PredictedAirTime(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The predicted time in the air: the trajectory's total time while it is valid, else 0.
  \param context  The camera graph context.
  \return         The value compared.
*/
// 0x82976D78
float PredictedAirTime::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() != NULL && GetPhysOutVar(context.GetGameCameraController()->GetPhysOut(), Air, IsTrajValid))
        return GetPhysOutVar(context.GetGameCameraController()->GetPhysOut(), Air, TrajTotalTime);
    else
        return 0.0f;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829679C8
PredictedLandingHeight::PredictedLandingHeight(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the predicted landing height (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82967A18
float PredictedLandingHeight::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetTrajectoryLandingHeight();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967A48
PredictedMaxHeight::PredictedMaxHeight(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the predicted maximum height (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82967A98
float PredictedMaxHeight::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetTrajectoryHeight();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967AC8
PredictedHeightDistanceRatio::PredictedHeightDistanceRatio(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the predicted height to distance ratio (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82967B28
float PredictedHeightDistanceRatio::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetTrajectoryHeightDistanceRatio();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967B58
TurningTime::TurningTime(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the turning time (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82967BA8
float TurningTime::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetTurningTime();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967BD8
TurningCentredTime::TurningCentredTime(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the centred turning time (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82967C28
float TurningCentredTime::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetTurningCentredTime();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967C58
HeightRelativeToTakeoff::HeightRelativeToTakeoff(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the height relative to the takeoff (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x82998718
float HeightRelativeToTakeoff::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetHeightRelativeToTakeoff();
}

/**
  \brief Builds the condition: the trigger volume named by the attribute "volume".
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829A6FD8
IsInVolume::IsInVolume(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
, mName(attr.GetString("volume"))
{
}

/**
  \brief Whether the subject is in the volume.
  \param context  The camera graph context.
  \return         True when it is.
*/
// 0x829A7180
bool IsInVolume::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->IsInVolume(mName.c_str());
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967CB0
IsWipingOut::IsWipingOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the skater is wiping out (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82967D00
bool IsWipingOut::ActivationFunc(const StateGraph::Context &context) const
{
    GameCameraController *controller = context.GetGameCameraController();
    if (controller != NULL)
        return GetPhysOutVar(controller->GetPhysOut(), State, IsWipingOut);
    else
        return false;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967D38
IsFrontside::IsFrontside(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the skater is frontside (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82967D88
bool IsFrontside::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetIsFrontside();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967DB8
IsInManual::IsInManual(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the skater is in a manual (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82977168
bool IsInManual::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetIsInManual();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967E10
SkaterIsGrinding::SkaterIsGrinding(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the subject is grinding (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82977230
bool SkaterIsGrinding::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetSubjectState() == Rig::SS_GRINDING;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967E68
SkaterWasGrinding::SkaterWasGrinding(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the subject was grinding (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x829772D0
bool SkaterWasGrinding::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetSubjectStatePrevious() == Rig::SS_GRINDING;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967EC0
SkaterIsBeingChased::SkaterIsBeingChased(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the skater is being chased (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82998740
bool SkaterIsBeingChased::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetIsSkaterBeingChased();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967F18
IsGrindForwards::IsGrindForwards(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the skater grinds facing forwards (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x829773D8
bool IsGrindForwards::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetIsGrindForwards();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967F70
IsNoseslide::IsNoseslide(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the grind is a nose slide (a tip slide: the binary does not tell nose from tail) (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82977470
bool IsNoseslide::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetGrindType() == Sk8::Physics::GRIND_TYPE_TIPSLIDE;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82967FC8
IsTailslide::IsTailslide(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the grind is a tail slide (a tip slide: the binary does not tell nose from tail) (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82977518
bool IsTailslide::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetGrindType() == Sk8::Physics::GRIND_TYPE_TIPSLIDE;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968020
IsGrindType5050::IsGrindType5050(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the grind is a 50-50 (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x829775C0
bool IsGrindType5050::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetGrindType() == Sk8::Physics::GRIND_TYPE_5050;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968078
IsGrindTypeBoardslide::IsGrindTypeBoardslide(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the grind is a boardslide (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82977660
bool IsGrindTypeBoardslide::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetGrindType() == Sk8::Physics::GRIND_TYPE_BOARDSLIDE;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829680D0
IsGrindType5O::IsGrindType5O(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the grind is a 5-0.
  \param context  The camera graph context.
  \return         True when it is.
*/
// 0x82977708
bool IsGrindType5O::ActivationFunc(const StateGraph::Context &context) const
{
    GameCameraController *controller = context.GetGameCameraController();
    // Binary bug, kept: tests for a 50-50 (GRIND_TYPE_5050), not GRIND_TYPE_5_O.
    return controller != NULL && controller->GetGrindType() == Sk8::Physics::GRIND_TYPE_5050;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968128
FrontsideAngle::FrontsideAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the frontside angle (radians) (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x829777A8
float FrontsideAngle::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetFrontsideAngle();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968180
PreviousHeading::PreviousHeading(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::ComparisonCondition(parent, attr)
{
}

/**
  \brief The value compared: the previous heading in degrees (0 without a camera controller).
  \param context  The camera graph context.
  \return         The value.
*/
// 0x829681D0
float PreviousHeading::GetValue(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return 0.0f;

    return context.GetGameCameraController()->GetPreviousHeading() * rw::math::fpu::RADIANS_TO_DEGREES;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968210
IsReentry::IsReentry(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the skater is coming back in (reentry) (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x82968260
bool IsReentry::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetIsReentry();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968290
IsUpcomingGrindValid::IsUpcomingGrindValid(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Never true: the upcoming grind is not used (the original ignores the controller).
  \param context  The camera graph context.
  \return         False.
*/
// 0x829682E0
bool IsUpcomingGrindValid::ActivationFunc(const StateGraph::Context &context) const
{
    return false;
}

/**
  \brief The shot attribute of a shot choice: "shot1", "shot2", ...
  \param attr   The behaviour's attributes.
  \param index  The shot (from 0).
  \return       The shot name, or NULL when there is no such attribute.
*/
// 0x829682F8
const char *CameraChooseShot::GetShotAttribute(IAttributeMap &attr, unsigned int index)
{
    char attributeName[10];
    rw::core::stdc::Snprintf(attributeName, sizeof(attributeName), "shot%d", index + 1);
    return attr.GetString(attributeName, NULL);
}

/**
  \brief Reads the shot names (shot1, shot2, ... until one is missing) and the transition out time
         (transitionOut, -1 when missing).
  \param parent  The state the behaviour belongs to.
  \param attr    The behaviour's attributes.
*/
// 0x829ACE58
CameraChooseShot::CameraChooseShot(StateGraph::State *parent, IAttributeMap &attr)
: StateGraph::Behaviour(parent, attr)
{
    for (const char *shotName = GetShotAttribute(attr, mShotNames.size()); shotName != NULL; shotName = GetShotAttribute(attr, mShotNames.size()))
        mShotNames.push_back(eastl::fixed_string<char,64,1,eastl::allocator>(shotName));

    mTransitionOutTime = attr.GetFloat("transitionOut", -1.0f);
}

/**
  \brief Offers the shot manager the shots and lets it choose one (unless kbLockShot).
  \param context  The camera graph context.
*/
// 0x829AD360
void CameraChooseShot::Begin(StateGraph::Context &context) const
{
    if (context.GetGameCameraController() != NULL && !kbLockShot)
    {
        ShotManager *shotManager = context.GetGameCameraController()->GetShotManager();
        shotManager->ClearShotChoices();
        for (unsigned int i = 0; i < mShotNames.size(); ++i)
            shotManager->AddShotChoice(mShotNames[i].c_str());

        shotManager->MakeShotChoice(mTransitionOutTime);
    }
}

/**
  \brief The behaviour keeps no per-instance data.
  \return  NULL.
*/
// 0x829AD2C8
eastl::intrusive_ptr<StateGraph::Instance> CameraChooseShot::CreateInstance() const
{
    return eastl::intrusive_ptr<StateGraph::Instance>();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968370
IsPlayerSkateboardOnGround::IsPlayerSkateboardOnGround(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the subject is on the ground (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x829683C0
bool IsPlayerSkateboardOnGround::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetSubjectState() == Rig::SS_ONGROUND;
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968400
IsPreparingToJump::IsPreparingToJump(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the skater is preparing to jump (false without a camera controller).
  \param context  The camera graph context.
  \return         True when so.
*/
// 0x829779D8
bool IsPreparingToJump::ActivationFunc(const StateGraph::Context &context) const
{
    if (context.GetGameCameraController() == NULL)
        return false;

    return context.GetGameCameraController()->GetIsPreparingToJump();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968458
IsGrindLedgeLeft::IsGrindLedgeLeft(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether there is a grind ledge on the left (camera manager global condition data).
  \param context  The camera graph context (unused).
  \return         True when so.
*/
// 0x82989D80
bool IsGrindLedgeLeft::ActivationFunc(const StateGraph::Context &context) const
{
    return TheSimulation::Get().GetCameraManager().GetGlobalConditionData().GetIsGrindLedgeLeft();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x829684D0
IsGrindLedgeRight::IsGrindLedgeRight(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether there is a grind ledge on the right (camera manager global condition data).
  \param context  The camera graph context (unused).
  \return         True when so.
*/
// 0x82989E30
bool IsGrindLedgeRight::ActivationFunc(const StateGraph::Context &context) const
{
    return TheSimulation::Get().GetCameraManager().GetGlobalConditionData().GetIsGrindLedgeRight();
}

/**
  \brief Builds the condition from its attributes (the comparison operator and value for a comparison).
  \param parent  The expression the condition belongs to.
  \param attr    The condition's attributes.
*/
// 0x82968538
SkaterIsOnRoad::SkaterIsOnRoad(StateGraph::ExpressionOperator *parent, IAttributeMap &attr)
: StateGraph::Condition(parent, attr)
{
}

/**
  \brief Whether the skater is on a road (camera manager global condition data).
  \param context  The camera graph context (unused).
  \return         True when so.
*/
// 0x82989EE0
bool SkaterIsOnRoad::ActivationFunc(const StateGraph::Context &context) const
{
    return TheSimulation::Get().GetCameraManager().GetGlobalConditionData().GetSkaterIsOnRoad();
}

/// The factories the conditions and the behaviour register with.
typedef StateGraph::Factory<StateGraph::Condition, StateGraph::ExpressionOperator> tConditionFactory;
typedef SingletonHolder<tConditionFactory, DynamicMemorySingletonTypeTraits<tConditionFactory> > tConditionFactorySingleton;
typedef StateGraph::Factory<StateGraph::Behaviour, StateGraph::State> tBehaviourFactory;
typedef SingletonHolder<tBehaviourFactory, DynamicMemorySingletonTypeTraits<tBehaviourFactory> > tBehaviourFactorySingleton;

static bool RegisteredSkaterIsOnRoad = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsOnRoad>("SkaterIsOnRoad");
static bool RegisteredIsPlayerSkateboardOnGround = tConditionFactorySingleton::Instance().RegisterNewClass<IsPlayerSkateboardOnGround>("IsPlayerSkateboardOnGround");
static bool RegisteredIsWipingOut = tConditionFactorySingleton::Instance().RegisterNewClass<IsWipingOut>("IsWipingOut");
static bool RegisteredIsFrontside = tConditionFactorySingleton::Instance().RegisterNewClass<IsFrontside>("IsFrontside");
static bool RegisteredIsInManual = tConditionFactorySingleton::Instance().RegisterNewClass<IsInManual>("IsInManual");
static bool RegisteredSkaterIsGrinding = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsGrinding>("SkaterIsGrinding");
static bool RegisteredSkaterWasGrinding = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterWasGrinding>("SkaterWasGrinding");
static bool RegisteredIsGrindForwards = tConditionFactorySingleton::Instance().RegisterNewClass<IsGrindForwards>("IsGrindForwards");
static bool RegisteredIsGrindType5050 = tConditionFactorySingleton::Instance().RegisterNewClass<IsGrindType5050>("IsGrindType5050");
static bool RegisteredIsGrindTypeBoardslide = tConditionFactorySingleton::Instance().RegisterNewClass<IsGrindTypeBoardslide>("IsGrindTypeBoardslide");
static bool RegisteredIsGrindType5O = tConditionFactorySingleton::Instance().RegisterNewClass<IsGrindType5O>("IsGrindType5O");
static bool RegisteredIsNoseslide = tConditionFactorySingleton::Instance().RegisterNewClass<IsNoseslide>("IsNoseslide");
static bool RegisteredIsTailslide = tConditionFactorySingleton::Instance().RegisterNewClass<IsTailslide>("IsTailslide");
static bool RegisteredIsReentry = tConditionFactorySingleton::Instance().RegisterNewClass<IsReentry>("IsReentry");
static bool RegisteredIsUpcomingGrindValid = tConditionFactorySingleton::Instance().RegisterNewClass<IsUpcomingGrindValid>("IsUpcomingGrindValid");
static bool RegisteredIsPreparingToJump = tConditionFactorySingleton::Instance().RegisterNewClass<IsPreparingToJump>("IsPreparingToJump");
static bool RegisteredIsGrindLedgeLeft = tConditionFactorySingleton::Instance().RegisterNewClass<IsGrindLedgeLeft>("IsGrindLedgeLeft");
static bool RegisteredIsGrindLedgeRight = tConditionFactorySingleton::Instance().RegisterNewClass<IsGrindLedgeRight>("IsGrindLedgeRight");
static bool RegisteredTurningCentredTime = tConditionFactorySingleton::Instance().RegisterNewClass<TurningCentredTime>("TurningCentredTime");
static bool RegisteredTurningTime = tConditionFactorySingleton::Instance().RegisterNewClass<TurningTime>("TurningTime");
static bool RegisteredCameraSubjectSpeed = tConditionFactorySingleton::Instance().RegisterNewClass<CameraSubjectSpeed>("CameraSubjectSpeed");
static bool RegisteredCameraSubjectSpeedY = tConditionFactorySingleton::Instance().RegisterNewClass<CameraSubjectSpeedY>("CameraSubjectSpeedY");
static bool RegisteredCameraSubjectAcceleration = tConditionFactorySingleton::Instance().RegisterNewClass<CameraSubjectAcceleration>("CameraSubjectAcceleration");
static bool RegisteredHeightRelativeToTakeoff = tConditionFactorySingleton::Instance().RegisterNewClass<HeightRelativeToTakeoff>("HeightRelativeToTakeoff");
static bool RegisteredPredictedAirTime = tConditionFactorySingleton::Instance().RegisterNewClass<PredictedAirTime>("PredictedAirTime");
static bool RegisteredPredictedLandingHeight = tConditionFactorySingleton::Instance().RegisterNewClass<PredictedLandingHeight>("PredictedLandingHeight");
static bool RegisteredPredictedMaxHeight = tConditionFactorySingleton::Instance().RegisterNewClass<PredictedMaxHeight>("PredictedMaxHeight");
static bool RegisteredPredictedHeightDistanceRatio = tConditionFactorySingleton::Instance().RegisterNewClass<PredictedHeightDistanceRatio>("PredictedHeightDistanceRatio");
static bool RegisteredFrontsideAngle = tConditionFactorySingleton::Instance().RegisterNewClass<FrontsideAngle>("FrontsideAngle");
static bool RegisteredInclineAlignmentAngle = tConditionFactorySingleton::Instance().RegisterNewClass<InclineAlignmentAngle>("InclineAlignmentAngle");
static bool RegisteredInclineAngle = tConditionFactorySingleton::Instance().RegisterNewClass<InclineAngle>("InclineAngle");
static bool RegisteredInclineAngleAbs = tConditionFactorySingleton::Instance().RegisterNewClass<InclineAngleAbs>("InclineAngleAbs");
static bool RegisteredTransferAngle = tConditionFactorySingleton::Instance().RegisterNewClass<TransferAngle>("TransferAngle");
static bool RegisteredLaunchInclineAngle = tConditionFactorySingleton::Instance().RegisterNewClass<LaunchInclineAngle>("LaunchInclineAngle");
static bool RegisteredLandingInclineAngle = tConditionFactorySingleton::Instance().RegisterNewClass<LandingInclineAngle>("LandingInclineAngle");
static bool RegisteredTrajectoryProgressWarped = tConditionFactorySingleton::Instance().RegisterNewClass<TrajectoryProgressWarped>("TrajectoryProgressWarped");
static bool RegisteredUpcomingGrindAngle = tConditionFactorySingleton::Instance().RegisterNewClass<UpcomingGrindAngle>("UpcomingGrindAngle");
static bool RegisteredSkaterIsBeingChased = tConditionFactorySingleton::Instance().RegisterNewClass<SkaterIsBeingChased>("SkaterIsBeingChased");
static bool RegisteredPreviousHeading = tConditionFactorySingleton::Instance().RegisterNewClass<PreviousHeading>("PreviousHeading");
static bool RegisteredIsInVolume = tConditionFactorySingleton::Instance().RegisterNewClass<IsInVolume>("IsInVolume");

static bool RegisteredCameraChooseShot = tBehaviourFactorySingleton::Instance().RegisterNewClass<CameraChooseShot>("CameraChooseShot");

} // namespace Camera
} // namespace Sk8
