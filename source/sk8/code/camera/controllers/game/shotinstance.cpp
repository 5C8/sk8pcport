// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The shot instances of the game camera: a shot definition being played (a blended shot plays up to five blend
/// shots, mixed by the blend value) and the interpolated shot that carries the transition from one shot to the next.

#include "shotinstance.h"

#include "gamecameracontroller.h"
#include "rig.h"
#include "shotdatabase.h"
#include "shotdefinition.h"
#include "shotmanager.h"
#include "camera/cameramanager.h"
#include "debug/debugoverlay.h"
#include "interfaces/icamera.h"
#include "rw/math/vpu.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/euler.h"
#include "scaffold/core/math/interpolators.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"

#include <string.h>
#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Camera {

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

/**
  \brief An instance of no shot definition yet (the snapshot, previous and interpolated shots of the shot manager).
  \param shotDatabase  The shot database (looks up the shot choice parameters).
*/
// 0x829A58F0
ShotInstance::ShotInstance(ShotDatabase *shotDatabase)
: ShotParameterCollection(shotDatabase)
{
    Init();
}

/**
  \brief An instance of a shot definition (SetShotDefinition).
  \param shotDatabase    The shot database.
  \param shotDefinition  The shot definition to play.
*/
// 0x829A5978
ShotInstance::ShotInstance(ShotDatabase *shotDatabase, ShotDefinition *shotDefinition)
: ShotParameterCollection(shotDatabase)
{
    Init();
    SetShotDefinition(shotDefinition);
}

/**
  \brief Deletes the blend shot instances.
*/
// 0x8299E418
ShotInstance::~ShotInstance()
{
    for (int i = 0; i < mMaxBlendShots; ++i)
    {
        delete mBlendShots[i];
    }
}

/**
  \brief No blend shots, blend amount 0, no shot definition, not the snapshot.
*/
// 0x8296C630
void ShotInstance::Init()
{
    for (int i = 0; i < mMaxBlendShots; ++i)
    {
        mBlendShots[i] = NULL;
    }
    mBlendAmount = 0.0f;
    mShotDefinition = NULL;
    mIsSnapshot = false;
}

/**
  \brief Plays a shot definition: takes a copy of its parameters; the shot named **SNAPSHOT** makes this instance
         the snapshot proxy (it follows the shot manager's snapshot).
  \param shotDefinition  The shot definition.
*/
// 0x8296C670
void ShotInstance::SetShotDefinition(ShotDefinition *shotDefinition)
{
    mShotDefinition = shotDefinition;
    Clone(shotDefinition);

    if (strcmp("**SNAPSHOT**", mShotDefinition->GetName()) == 0)
    {
        mIsSnapshot = true;
    }
}

/**
  \brief The shot definition's name (NULL without one).
*/
// 0x8296C720
const char *ShotInstance::GetName() const
{
    if (mShotDefinition != NULL)
    {
        return mShotDefinition->GetName();
    }
    return NULL;
}

/**
  \brief Starts playing the shot: a shot that uses the previous shot takes its framing, orientation and weights; a
         blended shot makes (and activates) a new instance of each of its blend shots.
  \param shotDatabase  The shot database.
  \param previousShot  The shot the camera comes from (the shot manager's interpolated shot).
*/
// 0x829A5A18
void ShotInstance::Activate(ShotDatabase *shotDatabase, ShotInstance *previousShot)
{
    if (GetToggleParameterValue(UsePreviousShot))
    {
        CloneParameter(previousShot, FixedDutch);
        CloneParameter(previousShot, LensLength);
        CloneParameter(previousShot, FramingX);
        CloneParameter(previousShot, FramingY);
        CloneParameter(previousShot, Heading);
        CloneParameter(previousShot, Elevation);
        CloneParameter(previousShot, ArmLength);
        CloneParameter(previousShot, HeadWeight);
        CloneParameter(previousShot, HipsWeight);
        CloneParameter(previousShot, GrindWeight);
        CloneParameter(previousShot, BoardWeight);
        CloneParameter(previousShot, COMWeight);
        CloneParameter(previousShot, TrajectoryWeight);
    }

    if (GetDiscreteParameterValue<ShotTypeID>(ShotType) == ST_BLENDED)
    {
        for (int i = 0; i < mMaxBlendShots; ++i)
        {
            const ShotChoiceShotParameter *blendShot = static_cast<const ShotChoiceShotParameter *>(GetShotParameter(static_cast<ShotParameterID>(BlendShot1 + i)));

            delete mBlendShots[i];
            mBlendShots[i] = NULL;

            if (blendShot->Get() != NULL)
            {
                mBlendShots[i] = new (kMemCategory_Camera, "ShotInstance", EA::Allocator::MEM_PERM) ShotInstance(shotDatabase, blendShot->Get());
                mBlendShots[i]->Activate(shotDatabase, previousShot);
            }
        }
    }
}

/**
  \brief Updates the shot's parameters: the snapshot proxy copies the snapshot, any other shot updates its world
         heading and arm orientation; a blended shot then blends its blend shots.
  \param controller      The game camera controller.
  \param dT              The frame time (seconds).
  \param shotEditor      Whether the shot editor drives the camera.
  \param showBlendDebug  Whether to show the blend values.
*/
// 0x829A7DC0
void ShotInstance::Update(GameCameraController *controller, const float dT, bool shotEditor, bool showBlendDebug)
{
    if (mIsSnapshot)
    {
        Clone(controller->GetShotManager()->GetSnapShot());
    }
    else
    {
        const float worldHeading = controller->UpdateWorldHeadingShotParameter(this);
        controller->UpdateWorldArmOrientationShotParameter(this, worldHeading);
    }

    if (GetDiscreteParameterValue<ShotTypeID>(ShotType) == ST_BLENDED)
    {
        UpdateBlended(controller, dT, shotEditor, showBlendDebug);
    }
}

/**
  \brief The one-letter tag of a compass north: V (subject velocity), I (incline), L (locked), ? (unknown).
*/
// 0x8296C758
const char *GetCompassNorthString(CompassNorthID id)
{
    switch (id)
    {
        case CN_SUBJECT_VELOCITY:
            return "V";
        case CN_UPHILL:
            return "I";
        case CN_LOCKED:
            return "L";
        default:
            return "?";
    }
}

/**
  \brief Points the blend shots that are snapshot proxies at the shot manager's current snapshot.
  \param controller  The game camera controller.
*/
// 0x8297E3B0
void ShotInstance::UpdateSnapshotPointerInBlend(GameCameraController *controller)
{
    for (int i = 0; i < mMaxBlendShots; ++i)
    {
        if (mBlendShots[i] != NULL && mBlendShots[i]->mIsSnapshot)
        {
            mBlendShots[i]->Clone(controller->GetShotManager()->GetSnapShot());
        }
    }
}

/**
  \brief Blends a blended shot: updates the blend amount, then mixes the parameters of the two blend shots around
         it (toggles: on if on in either; Heading is left alone; the others by their interpolation style).
  \param controller      The game camera controller.
  \param dT              The frame time (seconds).
  \param shotEditor      Whether the shot editor drives the camera (no blend debug then).
  \param showBlendDebug  Whether to show the blend values.
*/
// 0x829A5D08
void ShotInstance::UpdateBlended(GameCameraController *controller, const float dT, bool shotEditor, bool showBlendDebug)
{
    float interpolation = 0.0f;
    ShotInstance *shotFrom = NULL;
    ShotInstance *shotTo = NULL;

    UpdateSnapshotPointerInBlend(controller);
    UpdateBlendAmount(controller, dT);
    GetBlendShots(&shotFrom, &shotTo, interpolation);

    const float amount = controller->GetInterpolator(0)->Interpolate(0.0f, 1.0f, interpolation);

    if (shotFrom == NULL)
    {
        return;
    }
    shotFrom->Update(controller, dT, shotEditor, showBlendDebug);

    if (shotTo == NULL)
    {
        return;
    }
    shotTo->Update(controller, dT, shotEditor, showBlendDebug);

    for (unsigned int i = 0; i < PARAMETERID_COUNT; ++i)
    {
        const ShotParameterID id = static_cast<ShotParameterID>(i);
        const ShotParameter *from = shotFrom->GetShotParameter(id);
        const ShotParameter *to = shotTo->GetShotParameter(id);

        if (from->GetDataType() == ShotParameter::TOGGLE)
        {
            if (static_cast<const ToggleShotParameter *>(from)->Get() || static_cast<const ToggleShotParameter *>(to)->Get())
            {
                static_cast<ToggleShotParameter *>(GetShotParameter(id))->Set(true);
            }
        }
        else if (id != Heading)
        {
            switch (GetShotParameter(id)->GetInterpolationStyle())
            {
                case IS_DURATION:
                    GetShotParameter(id)->Interpolate(from, to, amount);
                    break;

                case IS_INSTANT:
                    CloneParameter(shotTo, id);
                    break;
            }
        }
    }

    UpdateSnapToReferencePoint(shotTo);

    if (showBlendDebug && !shotEditor)
    {
        const float blendAmount = mBlendAmount;
        const float toPercent = amount * 100.0f;
        const BlendTypeID blendType = GetBlendTypeID();
        const float rawValue = GetBlendRawValue(controller, dT);
        controller->AddDebugVariable(GetName(), "%s(%0.f%%) %s(%0.f%%) %s = %0.2f(%0.2f)", shotFrom->GetName(), 100.0f - toPercent,
                                     shotTo->GetName(), toPercent, GetBlendTypeIDString(blendType), blendAmount, rawValue);
    }
}

/**
  \brief The two blend shots around the blend amount and the amount between them: the blend points (one per blend
         shot, in increasing order) up to the first missing blend shot; below the first point both shots are the
         first, beyond the last both are the last but one and the last at amount 1.
  \param shotA          Receives the shot blended from.
  \param shotB          Receives the shot blended to.
  \param interpolation  Receives the amount from shotA to shotB (0..1).
*/
// 0x82994628
void ShotInstance::GetBlendShots(ShotInstance **shotA, ShotInstance **shotB, float &interpolation) const
{
    float points[mMaxBlendShots];
    int numPoints = 0;

    for (int i = 0; i < mMaxBlendShots; ++i)
    {
        const ShotChoiceShotParameter *blendShot = static_cast<const ShotChoiceShotParameter *>(GetShotParameter(static_cast<ShotParameterID>(BlendShot1 + i)));
        if (blendShot->Get() == NULL)
        {
            break;
        }

        ++numPoints;
        points[i] = static_cast<const FloatShotParameter *>(GetShotParameter(static_cast<ShotParameterID>(BlendPoint1 + i)))->Get();
    }

    const float blendAmount = mBlendAmount;
    int index = 0;

    // The first point above the blend amount: blend from the shot before it.
    for (; index < numPoints; ++index)
    {
        if (points[index] > blendAmount)
        {
            *shotB = mBlendShots[index];

            if (index > 0)
            {
                *shotA = mBlendShots[index - 1];
                interpolation = (blendAmount - points[index - 1]) / (points[index] - points[index - 1]);
            }
            else
            {
                interpolation = 1.0f;
                *shotA = mBlendShots[index];
            }
            break;
        }
    }

    // Beyond the last point: the last shot.
    if (index == numPoints && index > 0)
    {
        interpolation = 1.0f;
        *shotB = mBlendShots[numPoints - 1];
        *shotA = (index > 1) ? mBlendShots[numPoints - 2] : mBlendShots[numPoints - 1];
    }
}

/**
  \brief The input that drives the blend value (BlendType parameter).
*/
// 0x8299E498
BlendTypeID ShotInstance::GetBlendTypeID() const
{
    return GetDiscreteParameterValue<BlendTypeID>(BlendType);
}

/**
  \brief Moves the blend amount towards the raw blend value (BlendSmoothing: 0 at once, 1 never), kept between the
         first blend point and the last one with a blend shot.
  \param controller  The game camera controller.
  \param dT          The frame time (seconds).
*/
// 0x829A3AC0
void ShotInstance::UpdateBlendAmount(GameCameraController *controller, const float dT)
{
    const float minPoint = GetFloatParameterValue(BlendPoint1);
    float maxPoint = GetFloatParameterValue(BlendPoint1);

    for (int i = 0; i < mMaxBlendShots; ++i)
    {
        if (GetShotChoiceParameterValue(static_cast<ShotParameterID>(BlendShot1 + i)) == NULL)
        {
            break;
        }
        maxPoint = GetFloatParameterValue(static_cast<ShotParameterID>(BlendPoint1 + i));
    }

    const float rawValue = GetBlendRawValue(controller, dT);
    const float response = 1.0f - static_cast<const FloatShotParameter *>(GetShotParameter(BlendSmoothing))->Get();

    mBlendAmount += (rawValue - mBlendAmount) * (response * response);
    mBlendAmount = rw::math::vpu::Clamp(mBlendAmount, minPoint, maxPoint);
}

/**
  \brief Shows every parameter value (with its units) in the controller's variable debugging.
  \param controller  The game camera controller.
*/
// 0x82994868
void ShotInstance::DrawParameterValues(GameCameraController *controller) const
{
    const ShotParameterFactory &factory = SingletonHolder<ShotParameterFactory, DynamicMemorySingletonTypeTraits<ShotParameterFactory> >::Get();

    controller->StartVariableDebuggingSection("Parameter Values");

    for (int i = 0; i < PARAMETERID_COUNT; ++i)
    {
        const ShotParameterID id = static_cast<ShotParameterID>(i);
        char valueString[300];

        GetShotParameter(id)->GetValueString(valueString);
        if (valueString[0] != 0)
        {
            controller->AddDebugVariable(factory.GetParameterName(id), "%s%s", valueString, factory.GetUnitsString(id));
        }
    }
}

/**
  \brief The current blend amount.
*/
// 0x8296C7B0
float ShotInstance::GetBlendAmount() const
{
    return mBlendAmount;
}

/**
  \brief The value of the blend input (BlendType parameter).
  \param controller  The game camera controller.
  \param dT          The frame time (seconds).
  \return            The blend value: speeds in m/s, angles in degrees, progress 0..1.
*/
// 0x8299E4A8
float ShotInstance::GetBlendRawValue(GameCameraController *controller, const float dT)
{
    Rig *rig = controller->GetRig();

    switch (GetDiscreteParameterValue<BlendTypeID>(BlendType))
    {
        case BT_STATIC:
            return GetFloatParameterValue(BlendValue);

        case BT_SPEED:
        {
            float speed = rig->GetSubjectSpeed();
            if (speed < 0.0f)
            {
                speed *= -1.0f;
            }
            SK8_MOD_highcam(speed = ::Mods::HighCam::BlendSpeed(GetName(), rig, speed);)  // MOD(highcam) HC17: retail's speed blend (|velocity . forward|)
            return speed;
        }

        case BT_ACCELERATION:
            // The acceleration along the subject's forward axis.
            return rw::math::vpu::Dot(rig->GetSubjectAcceleration(), rig->GetSubjectMatrix().GetZ());

        case BT_TURNING:
            return static_cast<float>(-rig->GetSubjectAngularVelocity().GetY()) * rig->GetHeadingMirroringMultiplier();

        case BT_HEIGHT:
            return controller->GetTrajectoryHeight();

        case BT_TRAJECTORY:
            return controller->GetTrajectoryProgress();

        case BT_INCLINE:
            return controller->GetInclineAngle().Degrees();

        case BT_ARM_LENGTH:
            return controller->GetPreviousArmLength();

        case BT_TRAJECTORY_WARPED:
            return controller->GetTrajectoryProgressWarped();

        case BT_INCLINE_ABS:
            return controller->GetInclineAngleAbs().Degrees();

        case BT_INCLINE_LANDING_ABS:
            return controller->GetInclineAngleAbsOnLanding().Degrees();

        case BT_ANIMATION_TURN:
            return controller->GetAnimationTurn();

        case BT_ANIMATION_TARGET_LEAN:
            return controller->GetAnimationTargetLean();

        case BT_ANIMATION_INPUT_LEAN:
            return controller->GetAnimationInputLean();

        case BT_UPCOMING_GRIND_TIME:
            // No grind is ever upcoming: as far away as possible (0 while paused).
            if (dT != 0.0f)
            {
                return rw::math::fpu::MAX_FLOAT;
            }
            return 0.0f;

        case BT_FRONTSIDE_ANGLE:
            return controller->GetFrontsideAngle();

        case BT_TRAJECTORY_DURATION:
            return controller->GetTrajectoryCollisionTime();

        default:
            return 0.5f;
    }
}

/**
  \brief Draws a heading as a line from the screen centre (relative to the current camera's heading), labelled with
         text and the heading in degrees.
  \param heading  The world heading.
  \param rgba     The colour.
  \param text     The label.
*/
// 0x829949D0
void ShotInstance::DebugDrawHeading(Math::Angle heading, xcore::tRGBA rgba, const char *text)
{
    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    ICamera *camera = TheSimulation::Get().GetCameraManager().GetCurrentCamera();

    const rw::math::vpu::Vector3 cameraEuler = Math::EulerXYZFromNormalizedVector(camera->GetHeading(), 0.0f);
    const rw::math::vpu::Vector2 origin(640.0f, 350.0f);
    const float angle = heading.Radians() - static_cast<float>(-cameraEuler.GetY());
    rw::math::vpu::Vector2 offset(rw::math::vpu::Sin(rw::math::vpu::VecFloat(angle)), -rw::math::vpu::Cos(rw::math::vpu::VecFloat(angle)));
    offset = origin + offset * 300.0f;

    if (!kbEnableMultithreadedCamera)
        overlay.DrawLine2D(origin, offset, 2, rgba, 1);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(static_cast<int>(offset.GetX()), static_cast<int>(offset.GetY()), rgba, true, text);
    if (!kbEnableMultithreadedCamera)
        overlay.DrawText2D(static_cast<int>(offset.GetX()), static_cast<int>(offset.GetY() + 20.0f), rgba, true, "%0.0f", heading.Degrees());
}

/**
  \brief Takes another collection's parameters, as a normal (not blended) shot.
  \param shot  The collection to copy.
*/
// 0x8299E950
void InterpolatedShotInstance::Clone(const ShotParameterCollection *shot)
{
    ShotParameterCollection::Clone(shot);
    SetDiscreteParameterValue<ShotTypeID>(ShotType, ST_NORMAL);
}

/**
  \brief The name of a compass north (Velocity, Incline, Locked, unknown).
*/
// 0x8296C7C0
const char *GetCompassNorthName(CompassNorthID id)
{
    switch (id)
    {
        case CN_SUBJECT_VELOCITY:
            return "Velocity";
        case CN_UPHILL:
            return "Incline";
        case CN_LOCKED:
            return "Locked";
        default:
            return "unknown";
    }
}

/**
  \brief Ends the transition (the time since it reaches its duration).
*/
// 0x82994E10
void InterpolatedShotInstance::FinishInterpolation()
{
    mTimeSinceTransition = GetTransitionDuration();
}

/**
  \brief Advances the transition: updates the shot transitioned to and interpolates every parameter from the shot
         transitioned from by its interpolation style (Heading is the from shot's; a tilt smoothing above 0.999 is
         taken at once).
  \param controller           The game camera controller.
  \param dT                   The frame time (seconds).
  \param shotEditor           Whether the shot editor drives the camera.
  \param interpolationAmount  The transition progress (the shot manager's S curve, 0..1).
  \param showBlendDebug       Whether to show the blend values.
*/
// 0x8299E9B0
void InterpolatedShotInstance::UpdateInterpolated(GameCameraController *controller, const float dT, bool shotEditor, float interpolationAmount, bool showBlendDebug)
{
    if (showBlendDebug && !shotEditor)
    {
        controller->StartVariableDebuggingSection("Blend Values");
    }

    mTimeSinceTransition += dT;
    mShotTo->Update(controller, dT, shotEditor, showBlendDebug);

    for (unsigned int i = 0; i < PARAMETERID_COUNT; ++i)
    {
        const ShotParameterID id = static_cast<ShotParameterID>(i);

        if (i == Heading)
        {
            CloneParameter(mShotFrom, Heading);
            continue;
        }

        InterpolationStyle style = GetShotParameter(id)->GetInterpolationStyle();

        // A (near) maximum tilt smoothing locks the tilt: no gradual change into it.
        if (i == TiltSmoothing && mShotTo->GetFloatParameterValue(TiltSmoothing) > 0.999f)
        {
            style = IS_INSTANT;
        }

        switch (style)
        {
            case IS_DURATION:
                GetShotParameter(id)->Interpolate(mShotFrom->GetShotParameter(id), mShotTo->GetShotParameter(id), interpolationAmount);
                break;

            case IS_INSTANT:
                CloneParameter(mShotTo, id);
                break;
        }
    }

    UpdateSnapToReferencePoint(mShotTo);
}

/**
  \brief Starts a transition between two shots.
  \param shotFrom  The shot transitioned from.
  \param shotTo    The shot transitioned to.
  \param instant   Whether the transition is already over (the time since it is shotTo's transition duration).
*/
// 0x82994E50
void InterpolatedShotInstance::SetNewTransition(ShotInstance *shotFrom, ShotInstance *shotTo, bool instant)
{
    mShotFrom = shotFrom;
    mShotTo = shotTo;

    if (instant)
    {
        mTimeSinceTransition = shotTo->GetTransitionDuration();
    }
    else
    {
        mTimeSinceTransition = 0.0f;
    }
}

/**
  \brief Takes the reference point weights of shotTo when it snaps to its reference point.
  \param shotTo  The shot blended or transitioned to.
*/
// 0x82994ED8
void ShotInstance::UpdateSnapToReferencePoint(const ShotInstance *shotTo)
{
    if (shotTo->GetToggleParameterValue(SnapToReferencePoint))
    {
        SetFloatParameterValue(HeadWeight, shotTo->GetFloatParameterValue(HeadWeight));
        SetFloatParameterValue(HipsWeight, shotTo->GetFloatParameterValue(HipsWeight));
        SetFloatParameterValue(GrindWeight, shotTo->GetFloatParameterValue(GrindWeight));
        SetFloatParameterValue(COMWeight, shotTo->GetFloatParameterValue(COMWeight));
        SetFloatParameterValue(BoardWeight, shotTo->GetFloatParameterValue(BoardWeight));
        SetFloatParameterValue(TrajectoryWeight, shotTo->GetFloatParameterValue(TrajectoryWeight));
        SetFloatParameterValue(AnchorWeight, shotTo->GetFloatParameterValue(AnchorWeight));
    }
}

} // namespace Camera
} // namespace Sk8
