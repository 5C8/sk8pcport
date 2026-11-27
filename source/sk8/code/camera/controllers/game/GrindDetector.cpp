// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The grind detector: finds the grind ahead of the skater inside a frustum and turns it into the camera's grind
/// anticipation.

#include "grinddetector.h"

#include "gamecameraparameters.h"
#include "debug/debugoverlay.h"
#include "physics/collision/grindcollision.h"
#include "physics/collision/grinddata.h"
#include "physics/physdata.h"
#include "rw/math/vpu/detail/matrix44affine_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/math/euler.h"
#include "scaffold/core/math/math.h"
#include "scaffold/util/singletonholder.h"

#include <xboxmath.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

namespace Sk8 {
namespace Camera {

float kGrindAnticipationDecSpeed = 1.0f;
float kGrindAnticipationIncSpeed = 1.0f;
float kObscurerRadius = 0.3f;

// Defined (static) in CameraManager.cpp, which the camera_lib unity build includes before this file: debug drawing
// is skipped while the camera updates in jobs.
extern cVarBoolRef kbEnableMultithreadedCamera;

} // namespace Camera
} // namespace Sk8

static cVarBoolRef kbShowGrindDetector("Camera_Debug", "kbShowGrindDetector", "Show grind detector", false, NULL);

namespace Sk8 {
namespace Camera {

/**
  \brief A detector with no grind found yet.
  \param parameters  The game camera parameters (grind lookahead and frustum tuning).
*/
// 0x8298E380
GrindDetector::GrindDetector(const GameCameraParameters *parameters)
: mParameters(parameters)
{
    Reset();
}

/**
  \brief Forgets the grind found and the anticipation.
*/
// 0x82978858
void GrindDetector::Reset()
{
    mNearestGrindPos = rw::math::vpu::GetVector3_Zero();
    mGrindPosAngle = Math::Angle(0.0f);
    mGrindPosValid = false;
    mGrindHeading = Math::Angle(0.0f);
    mGrindAnticipation = 0.0f;
    mGrindAnticipationShaped = 0.0f;
}

/**
  \brief Searches the grinds ahead (only while not grinding): the lookahead distance grows with the speed, the
         frustum angles come from the parameters. Keeps the nearest end of the best grind and its angle from the
         frustum's forward axis.
  \param frustumMtx  The frustum: its origin and its z axis (the forward direction).
  \param speed       The subject speed.
  \param isGrinding  The subject is grinding: nothing is searched.
*/
// 0x829A1900
void GrindDetector::Update(const rw::math::vpu::Matrix44Affine &frustumMtx, float speed, bool isGrinding)
{
    mGrindPosValid = false;
    mGrindPosAngle = Math::Angle(rw::math::fpu::PI);

    if (!isGrinding)
    {
        const float lookaheadDistance = rw::math::fpu::Clamp(mParameters->mGrindLookaheadTime * speed,
                                                             mParameters->mGrindMinLookaheadDistance,
                                                             mParameters->mGrindMaxLookaheadDistance);
        mGrindPosValid = FindBestGrindCandidate(frustumMtx,
                                                lookaheadDistance,
                                                Math::Angle(mParameters->mGrindFrustumAngleHorizontal * rw::math::fpu::DEGREES_TO_RADIANS),
                                                Math::Angle(mParameters->mGrindFrustumAngleVertical * rw::math::fpu::DEGREES_TO_RADIANS),
                                                Math::Angle(mParameters->mGrindMaxRelativeAngle * rw::math::fpu::DEGREES_TO_RADIANS));
        if (mGrindPosValid)
        {
            // The heading of the grind position in the frustum's frame.
            const rw::math::vpu::Matrix44Affine inverseMtx = rw::math::vpu::Inverse(frustumMtx);
            const rw::math::vpu::Vector3 grindLocalPos = rw::math::vpu::TransformPoint(mNearestGrindPos, inverseMtx);
            mGrindPosAngle = -Math::Angle(rw::math::vpu::ATan2(grindLocalPos.GetX(), grindLocalPos.GetZ()));
        }
    }
}

/**
  \brief Moves the grind anticipation towards 1 while a grind is found and the subject stands between the camera and
         it (towards 0 otherwise), and shapes it with an S curve.
  \param dT          The frame time.
  \param cameraPos   The camera position.
  \param skaterPos   The subject position.
*/
// 0x82999E38
void GrindDetector::UpdateGrindAnticipation(const float dT, const rw::math::vpu::Vector3 &cameraPos, const rw::math::vpu::Vector3 &skaterPos)
{
    if (mGrindPosValid && GetCameraToGrindIsObscured(cameraPos, skaterPos, kObscurerRadius))
    {
        mGrindAnticipation += kGrindAnticipationIncSpeed * dT;
    }
    else
    {
        mGrindAnticipation -= kGrindAnticipationDecSpeed * dT;
    }
    mGrindAnticipation = rw::math::fpu::Clamp(mGrindAnticipation, 0.0f, 1.0f);

    // An S curve: sin over [-PI / 2, PI / 2] mapped to 0..1 (two statements, as the binary's multiply-add).
    float shaped = rw::math::vpu::Sin(rw::math::vpu::VecFloat(mGrindAnticipation * rw::math::fpu::PI - rw::math::fpu::HALF_PI));
    shaped *= 0.5f;
    shaped += 0.5f;
    mGrindAnticipationShaped = shaped;

    if (kbShowGrindDetector)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        if (!kbEnableMultithreadedCamera)
            overlay.DrawText2D(400, 200, xcore::tRGBA::kOrange, false, "%0.3f", mGrindAnticipationShaped);
        if (!kbEnableMultithreadedCamera)
            overlay.DrawCapsule(skaterPos + rw::math::vpu::GetVector3_YAxis(), skaterPos - rw::math::vpu::GetVector3_YAxis(), kObscurerRadius,
                                xcore::tRGBA::kOrange, xcore::tRGBA(1.0f, 1.0f, 0.0f, 0.25f), 1);
        if (mGrindPosValid)
        {
            if (!kbEnableMultithreadedCamera)
                overlay.DrawSphere(mNearestGrindPos, 0.1f, xcore::tRGBA::kOrange, xcore::tRGBA::kOrange, 1);
            if (!kbEnableMultithreadedCamera)
                overlay.DrawLine3D(cameraPos, mNearestGrindPos, 1, xcore::tRGBA::kOrange, 1);
        }
    }
}

/**
  \brief Finds the nearest grind inside the frustum: grinds in the frustum's bounding box (at most kMaxNumResults)
         within frustumRadius of its origin, with both ends inside the frustum angles and running within
         maxRelativeAngle of its forward axis. Keeps the grind's end nearest to the origin and its heading.
  \param frustumMtx        The frustum: its origin and its z axis (the forward direction).
  \param frustumRadius     The frustum length.
  \param frustumAngleX     The largest yaw from the forward axis.
  \param frustumAngleY     The largest pitch from the forward axis.
  \param maxRelativeAngle  The largest angle between the grind and the forward axis (on the ground plane).
  \return                  A grind was found.
*/
// 0x8299A180
#line 106
bool GrindDetector::FindBestGrindCandidate(const rw::math::vpu::Matrix44Affine &frustumMtx, float frustumRadius, Math::Angle frustumAngleX, Math::Angle frustumAngleY, Math::Angle maxRelativeAngle)
{
    // The box around the frustum: its origin, the far point ahead and the far points of its four edge rays.
    rw::math::vpu::Vector3 boxMin = frustumMtx.GetW();
    rw::math::vpu::Vector3 boxMax = frustumMtx.GetW();
    AddPointToBox(boxMin, boxMax, frustumMtx.GetW() + frustumMtx.GetZ() * frustumRadius);
    AddFrustumRayToBox(boxMin, boxMax, frustumMtx, frustumRadius, Math::Angle(0.0f), -frustumAngleX);
    AddFrustumRayToBox(boxMin, boxMax, frustumMtx, frustumRadius, -frustumAngleY, -frustumAngleX);
    AddFrustumRayToBox(boxMin, boxMax, frustumMtx, frustumRadius, Math::Angle(0.0f), frustumAngleX);
    AddFrustumRayToBox(boxMin, boxMax, frustumMtx, frustumRadius, -frustumAngleY, frustumAngleX);

    Sk8::Physics::GrindDataQueryResult res;
    Sk8::Physics::GrindData::BoxTest(boxMin, boxMax, &res);
    if (res.mNumResults == 0)
    {
        return false;
    }

    // The query keeps at most kMaxNumResults grinds: say when it may have dropped some.
    if (res.mNumResults >= Sk8::Physics::GrindDataQueryResult::kMaxNumResults)
    {
#line 136
        XCORE_PRINT("Camera", "NUM RESULTS %d\n", res.mNumResults);
    }

    Sk8::Physics::GrindPrimitive *grinds[Sk8::Physics::GrindDataQueryResult::kMaxNumResults];
    for (int i = 0; i < Sk8::Physics::GrindDataQueryResult::kMaxNumResults; ++i)
    {
        if (i < res.mNumResults)
        {
            grinds[i] = &res.mPrimitives[i];
        }
        else
        {
            grinds[i] = NULL;
        }
    }

    const rw::math::vpu::VecFloat cosMaxRelativeAngle = rw::math::vpu::Cos(rw::math::vpu::VecFloat(maxRelativeAngle.Radians()));
    const rw::math::vpu::Matrix44Affine inverseFrustumMtx = rw::math::vpu::Inverse(frustumMtx);

    // Drop the grinds outside the frustum or running across it; keep the nearest of the others.
    float bestDistance = rw::math::fpu::MAX_FLOAT;
    const Sk8::Physics::GrindPrimitive *bestGrind = NULL;
    for (int i = 0; i < Sk8::Physics::GrindDataQueryResult::kMaxNumResults; ++i)
    {
        Sk8::Physics::GrindPrimitive *grind = grinds[i];
        if (grind == NULL)
        {
            continue;
        }

        const float distance = GetGrindDistance(grind, frustumMtx.GetW());
        if (distance > frustumRadius)
        {
            grinds[i] = NULL;
        }
        else if (GetYawToGrind(grind, inverseFrustumMtx) > frustumAngleX)
        {
            grinds[i] = NULL;
        }
        else if (GetPitchToGrind(grind, inverseFrustumMtx) > frustumAngleY)
        {
            grinds[i] = NULL;
        }
        else
        {
            // The grind's direction on the ground plane against the forward axis.
            rw::math::vpu::Vector3 grindDirXZ = grind->mEndPoint - grind->mStartPoint;
            grindDirXZ.SetY(0.0f);
            grindDirXZ = Math::NormalizeSafe(grindDirXZ);
            if (cosMaxRelativeAngle > rw::math::vpu::Abs(rw::math::vpu::Dot(grindDirXZ, frustumMtx.GetZ())))
            {
                grinds[i] = NULL;
            }
            else if (distance < bestDistance)
            {
                bestDistance = distance;
                bestGrind = grinds[i];
            }
        }
    }

    if (kbShowGrindDetector)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        xcore::tRGBA rgba;
        for (int i = 0; i < Sk8::Physics::GrindDataQueryResult::kMaxNumResults; ++i)
        {
            const Sk8::Physics::GrindPrimitive *grind = grinds[i];
            if (grind != NULL)
            {
                if (grind == bestGrind)
                {
                    rgba = xcore::tRGBA::kGreen;
                }
                else
                {
                    rgba = xcore::tRGBA::kOrange;
                }
                if (!kbEnableMultithreadedCamera)
                    overlay.DrawCapsule(grind->mStartPoint, grind->mEndPoint, 0.1f, rgba, rgba, 1);
            }
        }
    }

    if (bestGrind == NULL)
    {
        return false;
    }

    const rw::math::vpu::Vector3 &origin = frustumMtx.GetW();
    if (rw::math::vpu::MagnitudeSquared(origin - bestGrind->mEndPoint) > rw::math::vpu::MagnitudeSquared(origin - bestGrind->mStartPoint))
    {
        mNearestGrindPos = bestGrind->mStartPoint;
    }
    else
    {
        mNearestGrindPos = bestGrind->mEndPoint;
    }

    const rw::math::vpu::Vector3 grindDir = rw::math::vpu::Normalize(bestGrind->mEndPoint - bestGrind->mStartPoint);
    const rw::math::vpu::Vector3 euler = Math::EulerXYZFromNormalizedVector(grindDir, 0.0f);
    mGrindHeading = Math::Angle(euler.GetY());
    return true;
}

/**
  \brief Grows a box to hold a point.
  \param boxMin  The box's smallest corner.
  \param boxMax  The box's largest corner.
  \param point   The point.
*/
// 0x8298E3D0
void GrindDetector::AddPointToBox(rw::math::vpu::Vector3 &boxMin, rw::math::vpu::Vector3 &boxMax, const rw::math::vpu::Vector3 &point)
{
    boxMin.X() = rw::math::vpu::Min(boxMin.X(), point.X());
    boxMin.Y() = rw::math::vpu::Min(boxMin.Y(), point.Y());
    boxMin.Z() = rw::math::vpu::Min(boxMin.Z(), point.Z());
    boxMax.X() = rw::math::vpu::Max(boxMax.X(), point.X());
    boxMax.Y() = rw::math::vpu::Max(boxMax.Y(), point.Y());
    boxMax.Z() = rw::math::vpu::Max(boxMax.Z(), point.Z());
}

/**
  \brief Grows a box to hold the far end of a frustum ray.
  \param boxMin         The box's smallest corner.
  \param boxMax         The box's largest corner.
  \param frustumMtx     The frustum: its origin and its z axis (the forward direction).
  \param frustumRadius  The ray length.
  \param pitch          The ray's pitch from the forward axis.
  \param yaw            The ray's yaw from the forward axis.
*/
// 0x8298E5E8
void GrindDetector::AddFrustumRayToBox(rw::math::vpu::Vector3 &boxMin, rw::math::vpu::Vector3 &boxMax, const rw::math::vpu::Matrix44Affine &frustumMtx, float frustumRadius, Math::Angle pitch, Math::Angle yaw)
{
    const rw::math::vpu::Vector3 euler(pitch.Radians(), yaw.Radians(), 0.0f);
    const rw::math::vpu::Matrix44Affine rotMtx = rw::math::vpu::Mult(rw::math::vpu::Matrix44AffineFromEulerXYZ(euler), frustumMtx);
    const rw::math::vpu::Vector3 endPoint = rw::math::vpu::TransformPoint(rw::math::vpu::Vector3(0.0f, 0.0f, frustumRadius), rotMtx);
    AddPointToBox(boxMin, boxMax, endPoint);

    if (kbShowGrindDetector)
    {
        Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
        if (!kbEnableMultithreadedCamera)
            overlay.DrawLine3D(frustumMtx.GetW(), endPoint, 1, xcore::tRGBA::kGreen, 1);
    }
}

/**
  \brief The distance from a position to the nearer end of a grind.
  \param grind  The grind.
  \param pos    The position.
  \return       The distance.
*/
// 0x82969470
float GrindDetector::GetGrindDistance(Sk8::Physics::GrindPrimitive *grind, const rw::math::vpu::Vector3 &pos)
{
    return rw::math::vpu::Min(rw::math::vpu::Magnitude(grind->mStartPoint - pos), rw::math::vpu::Magnitude(grind->mEndPoint - pos));
}

/**
  \brief The smaller pitch of the two ends of a grind in the frustum's frame.
  \param grind              The grind.
  \param inverseFrustumMtx  The inverse of the frustum matrix.
  \return                   The pitch (never negative).
*/
// 0x829788A0
Math::Angle GrindDetector::GetPitchToGrind(Sk8::Physics::GrindPrimitive *grind, const rw::math::vpu::Matrix44Affine &inverseFrustumMtx)
{
    const rw::math::vpu::Vector3 startDir = rw::math::vpu::Normalize(rw::math::vpu::TransformPoint(grind->mStartPoint, inverseFrustumMtx));
    const rw::math::vpu::Vector3 endDir = rw::math::vpu::Normalize(rw::math::vpu::TransformPoint(grind->mEndPoint, inverseFrustumMtx));
    return Math::Angle(rw::math::vpu::Min(rw::math::vpu::Abs(rw::math::vpu::ASin(startDir.GetY())), rw::math::vpu::Abs(rw::math::vpu::ASin(endDir.GetY()))));
}

/**
  \brief The smaller yaw of the two ends of a grind in the frustum's frame.
  \param grind              The grind.
  \param inverseFrustumMtx  The inverse of the frustum matrix.
  \return                   The yaw (never negative).
*/
// 0x82978A88
Math::Angle GrindDetector::GetYawToGrind(Sk8::Physics::GrindPrimitive *grind, const rw::math::vpu::Matrix44Affine &inverseFrustumMtx)
{
    const rw::math::vpu::Vector3 startDir = rw::math::vpu::Normalize(rw::math::vpu::TransformPoint(grind->mStartPoint, inverseFrustumMtx));
    const rw::math::vpu::Vector3 endDir = rw::math::vpu::Normalize(rw::math::vpu::TransformPoint(grind->mEndPoint, inverseFrustumMtx));
    return Math::Angle(rw::math::vpu::Min(rw::math::vpu::Abs(rw::math::vpu::ASin(startDir.GetX())), rw::math::vpu::Abs(rw::math::vpu::ASin(endDir.GetX()))));
}

/**
  \brief Whether an obscurer stands on the line from the camera to the grind (on the ground plane).
  \param cameraPos       The camera position.
  \param obscurerPos     The obscurer position.
  \param obscurerRadius  The obscurer radius.
  \return                The obscurer is within its radius of the line.
*/
// 0x8298E7D8
bool GrindDetector::GetCameraToGrindIsObscured(const rw::math::vpu::Vector3 &cameraPos, const rw::math::vpu::Vector3 &obscurerPos, float obscurerRadius) const
{
    const rw::math::vpu::Vector2 cameraPos2D(cameraPos.GetX(), cameraPos.GetZ());
    const rw::math::vpu::Vector2 obscurerPos2D(obscurerPos.GetX(), obscurerPos.GetZ());
    const rw::math::vpu::Vector2 grindPosXZ(mNearestGrindPos.GetX(), mNearestGrindPos.GetZ());
    return LineToPointDistance2DSquared(cameraPos2D, grindPosXZ, obscurerPos2D) < obscurerRadius * obscurerRadius;
}

/**
  \brief The squared distance from a point to a line.
  \param linePt1  A point on the line.
  \param linePt2  Another point on the line.
  \param testPt   The point.
  \return         The squared distance.
*/
// 0x82978C70
float GrindDetector::LineToPointDistance2DSquared(const rw::math::vpu::Vector2 &linePt1, const rw::math::vpu::Vector2 &linePt2, const rw::math::vpu::Vector2 &testPt)
{
    const rw::math::vpu::Vector2 line = linePt2 - linePt1;
    // The position of the nearest point along the line (0 at linePt1, 1 at linePt2).
    const rw::math::vpu::VecFloat projection = (testPt.GetY() - linePt1.GetY()) * (linePt2.GetY() - linePt1.GetY())
                                             + (testPt.GetX() - linePt1.GetX()) * (linePt2.GetX() - linePt1.GetX());
    const rw::math::vpu::VecFloat t = projection / rw::math::vpu::MagnitudeSquared(line);
    const rw::math::vpu::Vector2 nearestPt = linePt1 + line * t;
    return rw::math::vpu::MagnitudeSquared(nearestPt - testPt);
}

} // namespace Camera
} // namespace Sk8
