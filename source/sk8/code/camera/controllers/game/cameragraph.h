// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::CameraGraph: the camera state graph and its choose-shot behaviour and conditions.

#ifndef CAMERA_CONTROLLERS_GAME_CAMERAGRAPH_H
#define CAMERA_CONTROLLERS_GAME_CAMERAGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "itransitionresolver.h"
#include "state/statebehaviour.h"
#include "state/statecomparisoncondition.h"
#include "EASTL/fixed_string.h"
#include "EASTL/intrusive_ptr.h"
#include "EASTL/vector.h"

class IAttributeMap;
namespace Sk8 {

class Actor;
namespace Camera {

class GameCameraController;

} // namespace Camera
} // namespace Sk8

namespace StateGraph {

class Context;
class ExpressionOperator;
class HierarchicalController;
class State;

} // namespace StateGraph

namespace Sk8 {
namespace Camera {

/// State graph behaviour that chooses a camera shot: the shot names come from the attributes shot0, shot1, ...
/// and the time to transition out from transitionOut; Begin starts one of the shots.
class CameraChooseShot : public StateGraph::Behaviour
{
    typedef eastl::vector<eastl::fixed_string<char,64,1,eastl::allocator>,eastl::allocator> ShotNames;
    eastl::vector<eastl::fixed_string<char,64,1,eastl::allocator>,eastl::allocator> mShotNames;
    float mTransitionOutTime;

public:
    static const char *GetShotAttribute(IAttributeMap &attr, unsigned int index);

    CameraChooseShot(StateGraph::State *parent, IAttributeMap &attr);

    virtual void Begin(StateGraph::Context &context) const;

    virtual eastl::intrusive_ptr<StateGraph::Instance> CreateInstance() const;
};

/// Camera state graph (a transition resolver): runs a hierarchical state controller loaded from a graph file;
/// Update steps it, Resolve resolves the transitions (shot editor flag), GetPathExists looks up a state path.
class CameraGraph : public ITransitionResolver
{
    StateGraph::HierarchicalController *mController;
    GameCameraController *mGameCameraController;

public:
    CameraGraph(const Sk8::Actor *actor, GameCameraController *pGameCameraController, const char *filename);

    virtual ~CameraGraph();

    virtual void Update(float dT);

    virtual void Resolve(bool shotEditor);

    virtual void SetActor(const Sk8::Actor *actor);

    StateGraph::HierarchicalController *GetController();

    bool GetPathExists(const char *pathname);

private:
    bool GetPathExistsRecursive(StateGraph::State *state, const char *pathname);
};

/// Camera graph condition: compares the camera subject acceleration (GetValue) with a value using a comparison operator.
class CameraSubjectAcceleration : public StateGraph::ComparisonCondition
{
public:
    CameraSubjectAcceleration(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the camera subject speed (GetValue) with a value using a comparison operator.
class CameraSubjectSpeed : public StateGraph::ComparisonCondition
{
public:
    CameraSubjectSpeed(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the camera subject speed y (GetValue) with a value using a comparison operator.
class CameraSubjectSpeedY : public StateGraph::ComparisonCondition
{
public:
    CameraSubjectSpeedY(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the frontside angle (GetValue) with a value using a comparison operator.
class FrontsideAngle : public StateGraph::ComparisonCondition
{
public:
    FrontsideAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the height relative to takeoff (GetValue) with a value using a comparison operator.
class HeightRelativeToTakeoff : public StateGraph::ComparisonCondition
{
public:
    HeightRelativeToTakeoff(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the incline alignment angle (GetValue) with a value using a comparison operator.
class InclineAlignmentAngle : public StateGraph::ComparisonCondition
{
public:
    InclineAlignmentAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the incline angle (GetValue) with a value using a comparison operator.
class InclineAngle : public StateGraph::ComparisonCondition
{
public:
    InclineAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the incline angle abs (GetValue) with a value using a comparison operator.
class InclineAngleAbs : public StateGraph::ComparisonCondition
{
public:
    InclineAngleAbs(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: is frontside (ActivationFunc).
class IsFrontside : public StateGraph::Condition
{
public:
    IsFrontside(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is grind forwards (ActivationFunc).
class IsGrindForwards : public StateGraph::Condition
{
public:
    IsGrindForwards(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is grind ledge left (ActivationFunc).
class IsGrindLedgeLeft : public StateGraph::Condition
{
public:
    IsGrindLedgeLeft(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is grind ledge right (ActivationFunc).
class IsGrindLedgeRight : public StateGraph::Condition
{
public:
    IsGrindLedgeRight(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is grind type 5050 (ActivationFunc).
class IsGrindType5050 : public StateGraph::Condition
{
public:
    IsGrindType5050(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is grind type 5o (ActivationFunc).
class IsGrindType5O : public StateGraph::Condition
{
public:
    IsGrindType5O(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is grind type boardslide (ActivationFunc).
class IsGrindTypeBoardslide : public StateGraph::Condition
{
public:
    IsGrindTypeBoardslide(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is in manual (ActivationFunc).
class IsInManual : public StateGraph::Condition
{
public:
    IsInManual(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is in volume (ActivationFunc).
class IsInVolume : public StateGraph::Condition
{
    eastl::fixed_string<char,64,1,eastl::allocator> mName;

public:
    IsInVolume(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is noseslide (ActivationFunc).
class IsNoseslide : public StateGraph::Condition
{
public:
    IsNoseslide(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is player skateboard on ground (ActivationFunc).
class IsPlayerSkateboardOnGround : public StateGraph::Condition
{
public:
    IsPlayerSkateboardOnGround(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is preparing to jump (ActivationFunc).
class IsPreparingToJump : public StateGraph::Condition
{
public:
    IsPreparingToJump(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is reentry (ActivationFunc).
class IsReentry : public StateGraph::Condition
{
public:
    IsReentry(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is tailslide (ActivationFunc).
class IsTailslide : public StateGraph::Condition
{
public:
    IsTailslide(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is upcoming grind valid (ActivationFunc).
class IsUpcomingGrindValid : public StateGraph::Condition
{
public:
    IsUpcomingGrindValid(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: is wiping out (ActivationFunc).
class IsWipingOut : public StateGraph::Condition
{
public:
    IsWipingOut(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the landing incline angle (GetValue) with a value using a comparison operator.
class LandingInclineAngle : public StateGraph::ComparisonCondition
{
public:
    LandingInclineAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the launch incline angle (GetValue) with a value using a comparison operator.
class LaunchInclineAngle : public StateGraph::ComparisonCondition
{
public:
    LaunchInclineAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the predicted air time (GetValue) with a value using a comparison operator.
class PredictedAirTime : public StateGraph::ComparisonCondition
{
public:
    PredictedAirTime(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the predicted height distance ratio (GetValue) with a value using a comparison operator.
class PredictedHeightDistanceRatio : public StateGraph::ComparisonCondition
{
public:
    PredictedHeightDistanceRatio(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the predicted landing height (GetValue) with a value using a comparison operator.
class PredictedLandingHeight : public StateGraph::ComparisonCondition
{
public:
    PredictedLandingHeight(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the predicted max height (GetValue) with a value using a comparison operator.
class PredictedMaxHeight : public StateGraph::ComparisonCondition
{
public:
    PredictedMaxHeight(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the previous heading (GetValue) with a value using a comparison operator.
class PreviousHeading : public StateGraph::ComparisonCondition
{
public:
    PreviousHeading(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: skater is being chased (ActivationFunc).
class SkaterIsBeingChased : public StateGraph::Condition
{
public:
    SkaterIsBeingChased(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: skater is grinding (ActivationFunc).
class SkaterIsGrinding : public StateGraph::Condition
{
public:
    SkaterIsGrinding(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: skater is on road (ActivationFunc).
class SkaterIsOnRoad : public StateGraph::Condition
{
public:
    SkaterIsOnRoad(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: skater was grinding (ActivationFunc).
class SkaterWasGrinding : public StateGraph::Condition
{
public:
    SkaterWasGrinding(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual bool ActivationFunc(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the trajectory progress warped (GetValue) with a value using a comparison operator.
class TrajectoryProgressWarped : public StateGraph::ComparisonCondition
{
public:
    TrajectoryProgressWarped(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the transfer angle (GetValue) with a value using a comparison operator.
class TransferAngle : public StateGraph::ComparisonCondition
{
public:
    TransferAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the turning centred time (GetValue) with a value using a comparison operator.
class TurningCentredTime : public StateGraph::ComparisonCondition
{
public:
    TurningCentredTime(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the turning time (GetValue) with a value using a comparison operator.
class TurningTime : public StateGraph::ComparisonCondition
{
public:
    TurningTime(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

/// Camera graph condition: compares the upcoming grind angle (GetValue) with a value using a comparison operator.
class UpcomingGrindAngle : public StateGraph::ComparisonCondition
{
public:
    UpcomingGrindAngle(StateGraph::ExpressionOperator *parent, IAttributeMap &attr);

private:
    virtual float GetValue(const StateGraph::Context &context) const;
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_CAMERAGRAPH_H
