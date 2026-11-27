// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Pathogen::NavRig: the fan of navigation rays around an agent, their free distances and the best ray to steer by.
#include "navrig.h"
#include "meshstore.h"
#include "navrigvalidator.h"
#include "debug/debugoverlay.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/util/geotests.h"
#include "physics/collision/customcollision.h"
#include "rw/math/vpu/detail/matrix44affine_type_inline.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"
#include <math.h>
// The #line directives below put the asserts on the lines the binary passes.

static cVarFloatRef kNavRigDistance("AI_Pathogen_NavRig", "kNavRigDistance", "Tuner: Nav Rig Starting Distance", 20.0, 0.0, 600.0, NULL);
static cVarFloatRef kNavRigPhysicsDistance("AI_Pathogen_NavRig", "kNavRigPhysicsDistance", "Physics: Nav Rig Starting Physics Distance", 3.0, 0.0, 600.0, NULL);

static cVarFloatRef kNavRigPhysicsCacheDistance("AI_Pathogen_NavRig", "kNavRigPhysicsCacheDistance", "Physics: NavRig Cache Physics Distance", 0.5, 0.0, 10.0, NULL);
static cVarBoolRef kNavRigPhysics_ShowLineTests("AI_Pathogen_NavRig", "kNavRigPhysics_ShowLineTests", "Physics: show physics line tests when drawing nav rig", false, NULL);

static cVarBoolRef kDoPhysicsCaching("AI_Pathogen_NavRig", "kDoPhysicsCaching", "Physics: Do NavRig Caching", true, NULL);

static cVarBoolRef kDebugGetNavRigDistance("AI_Pathogen_NavRig", "kDebugGetNavRigDistance", "Debug Get NavRig Distance", false, NULL);

namespace Pathogen {

rw::math::vpu::Matrix44Affine NavRig::mBaseRotationTransforms[7];
rw::math::vpu::VecFloat NavRig::mTransformAngles[7];

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlayHolder;

enum
{
    /// Rays 1-3 fan out to one side (negative angles), rays 4-6 to the other; ray 0 is the heading.
    kFirstRightRay = 4,

    /// Rig updates after which cached physics distances are thrown away (TransformRig).
    kMaxPhysicsCacheAge = 40,
};

/**
  \brief A rig with no cells yet.
*/
// 0x82B8FE50
NavRig::NavRig()
{
    miCacheStaleCounter = 0;
}

// 0x82B7D1D8
NavRig::~NavRig()
{
}

/**
  \brief The free distance along a direction: finds the two neighbouring rays whose angles from the
         heading bracket the direction, and intersects the line between their end points with the
         direction from the rig's position.
  \param Heading  A unit direction on the ground plane.
  \return           The distance to the line between the ray ends, or 0 (behind, no bracketing rays).
*/
// 0x82BB3968
rw::math::vpu::VecFloat NavRig::GetNavRigDistance(const rw::math::vpu::Vector3 &Heading) const
{
    using rw::math::vpu::VecFloat;
    using rw::math::vpu::Vector3;

    const VecFloat angle(rw::math::fpu::RadToDeg(static_cast<float>(acos(static_cast<float>(Dot(Math::NormalizeXZ(mUnitDirections[0]), Heading))))));

    bool found = false;
    unsigned int lowRay = 0;
    unsigned int highRay = 0;
    const unsigned int firstRightRay = kFirstRightRay;

    if (angle > Abs(GetTransformAngle(eNumTransforms - 1)))
    {
        // Beyond the outermost rays: between the last ray of each side.
        found = true;
        lowRay = firstRightRay - 1;
        highRay = eNumTransforms - 1;
    }
    else
    {
        // acos gives no sign, so the negative-angle side never brackets the Heading (as the binary).
        unsigned int previousRay = 0;
        for (unsigned int ray = 1; ray < firstRightRay && !found; ++ray)
        {
            const VecFloat previousAngle = GetTransformAngle(previousRay);
            const VecFloat rayAngle = GetTransformAngle(ray);
            if (previousAngle > angle && angle > rayAngle)
            {
                found = true;
                lowRay = previousRay;
                highRay = ray;
            }
            previousRay = ray;
        }

        previousRay = 0;
        for (unsigned int ray = firstRightRay; ray < eNumTransforms && !found; ++ray)
        {
            const VecFloat previousAngle = GetTransformAngle(previousRay);
            const VecFloat rayAngle = GetTransformAngle(ray);
            if (angle > previousAngle && rayAngle > angle)
            {
                found = true;
                lowRay = previousRay;
                highRay = ray;
            }
            previousRay = ray;
        }
    }

    if (found)
    {
        Vector3 lowEnd = mPosition + mUnitDirections[lowRay] * mDistances[lowRay];
        const Vector3 highEnd = mPosition + mUnitDirections[highRay] * mDistances[highRay];
        const Vector3 edgeDirection = Math::NormalizeXYSafe(highEnd - lowEnd);
        lowEnd.SetY(mPosition.GetY());

        Sk8::Physics::LineIntersectInfo info;
        Sk8::Physics::CustomCollision::Line_Line_Test(lowEnd, edgeDirection, mPosition, Heading, info);

        if (kDebugGetNavRigDistance)
        {
            Sk8::Debug::DebugOverlay &overlay = DebugOverlayHolder::Get();
            const Vector3 edgeExtent = edgeDirection * info.distance1;
            overlay.DrawLine3D(lowEnd + edgeExtent, lowEnd - edgeExtent, 1, xcore::tRGBA::kPurple, 12);
            const Vector3 rayExtent = Heading * info.distance2;
            overlay.DrawLine3D(mPosition + rayExtent, mPosition - rayExtent, 1, xcore::tRGBA::kBlue, 12);
            const Vector3 intersection = mPosition + Heading * info.distance2;
            overlay.DrawLine3D(intersection - Vector3(0.0f, 9.0f, 0.0f), intersection + Vector3(0.0f, 9.0f, 0.0f), 1, xcore::tRGBA::kBlue, 12);
        }

        if (info.distance2 > 0.0f)
        {
            return info.distance2;
        }
    }

    return VecFloat(0.0f);
}

/**
  \brief Picks the ray to steer along towards a desired direction.
  \param rayId             Receives the ray (unchanged when the heading itself is free).
  \param requestedDirection  The unit direction the agent wants to go.
  \param minDistance       The free distance a ray needs.
  \param maxTurn           Turns (ray angles) above it set bMaxTurnExceeded.
  \param bMaxTurnExceeded  Receives whether the chosen ray turns more than maxTurn.
  \return                  true when the desired direction itself is free (bestRay 0 or unchanged),
                           false when another ray was chosen or none is free.
*/
// 0x82BB40C0
bool NavRig::GetBestNavRay(unsigned int &rayId, const rw::math::vpu::Vector3 &requestedDirection, float minDistance, float maxTurn, bool &bMaxTurnExceeded) const
{
    using rw::math::vpu::VecFloat;

    VecFloat bestDot(0.0f);
    bMaxTurnExceeded = false;

    const float angleToDesired = rw::math::fpu::RadToDeg(static_cast<float>(acos(static_cast<float>(Dot(mUnitDirections[0], requestedDirection)))));
    if (angleToDesired < 1.0f || Math::IsZero(requestedDirection))
    {
        if (mDistances[0] > minDistance)
        {
            return true;
        }
    }

    // Behind the agent the free distance only needs to be half as long.
    const bool behind = fabs(angleToDesired) > 160.0f;
    const VecFloat navRigDistance = GetNavRigDistance(requestedDirection);
    const bool clearAhead = navRigDistance > minDistance;
    const bool clearBehind = behind && navRigDistance > minDistance * 0.5f;
    if (clearAhead || clearBehind)
    {
        rayId = 0;
        return true;
    }

    // The ray closest to the desired direction, if it is free.
    unsigned int closestRay = 0;
    for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
    {
        const VecFloat dot = Dot(requestedDirection, GetRay(ray));
        if (dot > bestDot)
        {
            closestRay = ray;
            bestDot = dot;
        }
    }

    if (GetDistance(closestRay) > minDistance)
    {
        if (Abs(GetTransformAngle(closestRay)) > VecFloat(maxTurn))
        {
            bMaxTurnExceeded = true;
        }
        rayId = closestRay;
        return false;
    }

    // Else the first free ray within kSearchAngle of the heading, then the first free one beyond it.
    const VecFloat kSearchAngle(60.0f);
    for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
    {
        if (kSearchAngle > Abs(GetTransformAngle(ray)) && minDistance < GetDistance(ray))
        {
            if (Abs(GetTransformAngle(ray)) > maxTurn)
            {
                bMaxTurnExceeded = true;
            }
            rayId = ray;
            return false;
        }
    }

    for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
    {
        if (Abs(GetTransformAngle(ray)) >= kSearchAngle && minDistance < GetDistance(ray))
        {
            if (Abs(GetTransformAngle(ray)) > maxTurn)
            {
                bMaxTurnExceeded = true;
            }
            rayId = ray;
            return false;
        }
    }

    return false;
}

/**
  \brief The angle of a ray from the heading, in degrees.
  \param rayNum  The ray.
*/
// 0x82B7D1F0
rw::math::vpu::VecFloat NavRig::GetTransformAngle(unsigned int rayNum)
{
#line 223
    XCORE_ASSERT(rayNum < eNumTransforms);
    return mTransformAngles[rayNum];
}

/**
  \brief The rotation of a ray from the heading.
  \param rayNum  The ray.
*/
// 0x82B7D278
rw::math::vpu::Matrix44Affine NavRig::GetTransform(unsigned int rayNum)
{
#line 228
    XCORE_ASSERT(rayNum < eNumTransforms);
    return mBaseRotationTransforms[rayNum];
}

/**
  \brief Tilts the rays to follow the navigation mesh: moves each ray's end (at most maxDistance out)
         onto the height of the mesh cell under it, and takes the new direction when it is no more
         than maxAngle from the old one.
  \param position     The rig's position.
  \param meshStore    The navigation mesh.
  \param maxAngle     The largest change of a ray's direction, in degrees.
  \param maxDistance  The longest ray end distance to test.
*/
// 0x82BE2148
void NavRig::AdjustNavRigVerticalAngleToNavMesh(const rw::math::vpu::Vector3 &position, MeshStore &meshStore, float maxAngle, float maxDistance)
{
    using rw::math::vpu::VecFloat;
    using rw::math::vpu::Vector3;

    Vector3 rayEnds[eNumTransforms];

    for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
    {
        rayEnds[ray] = position + GetRay(ray) * rw::math::fpu::Min(maxDistance, GetDistance(ray));

        const tMeshCell meshCell = meshStore.GetMeshCell(rayEnds[ray]);
        if (meshCell.IsValid())
        {
            bool bTestValid = false;
            const VecFloat yResult = Sk8::geotest::ComputeBarycentricY(bTestValid, rayEnds[ray], meshCell.GetPoint(0), meshCell.GetPoint(1), meshCell.GetPoint(2));
            if (bTestValid)
            {
                rayEnds[ray].SetY(yResult);
            }
        }
    }

    for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
    {
        const Vector3 newDirection = Math::NormalizeSafe(rayEnds[ray] - position);
        if (!Math::IsZero(newDirection)
            && rw::math::fpu::RadToDeg(static_cast<float>(acos(static_cast<float>(Dot(mUnitDirections[ray], newDirection))))) <= maxAngle)
        {
            mUnitDirections[ray] = newDirection;
        }
    }
}

/**
  \brief Moves the rig: resets the ray distances, turns the rays to the heading and decides whether
         the physics distances of the last update can be reused (heading and position about the same,
         cache not too old).
  \param position     The new position.
  \param unitHeading  The new heading.
*/
// 0x82B8FEE8
void NavRig::TransformRig(const rw::math::vpu::Vector3 &position, const rw::math::vpu::Vector3 &unitHeading)
{
    for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
    {
        mDistances[ray] = kNavRigDistance;
    }

    bReUseCachedPhysicsValues = false;
#line 280
    XCORE_ASSERT(!Math::IsAnyNaN(unitHeading ));

    if (kDoPhysicsCaching)
    {
        bReUseCachedPhysicsValues = Dot(mUnitDirections[0], unitHeading) > 0.98f;
        ++miCacheStaleCounter;
        if (bReUseCachedPhysicsValues)
        {
            bReUseCachedPhysicsValues = Math::CompareMagnitude(position - mPosition, kNavRigPhysicsCacheDistance) < 0.0f;
        }
        if (miCacheStaleCounter > kMaxPhysicsCacheAge)
        {
            miCacheStaleCounter = 0;
            bReUseCachedPhysicsValues = false;
        }
    }

    mUnitDirections[0] = Math::NormalizeSafe(unitHeading);
    for (unsigned int cx = 1; cx < eNumTransforms; ++cx)
    {
        mUnitDirections[cx] = Math::NormalizeXYSafe(TransformPoint(unitHeading, mBaseRotationTransforms[cx]));
#line 309
        XCORE_ASSERT(!Math::IsAnyNaN( mUnitDirections[cx] ));
        XCORE_ASSERT(!Math::IsZero( mUnitDirections[cx] ));
    }

    if (!bReUseCachedPhysicsValues)
    {
        mPosition = position;
        for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
        {
            mPhysicsDistances[ray] = kNavRigPhysicsDistance;
        }
    }

    uiStartingTestId = 0;
    uiEndingTestId = 0;
}

/**
  \brief The longest ray distance.
*/
// 0x82B7D338
float NavRig::GetMaxRange() const
{
    float maxRange = 0.0f;
    for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
    {
        maxRange = Math::Fsel(maxRange - GetDistance(ray), maxRange, GetDistance(ray));
    }
    return maxRange;
}

/**
  \brief The unit direction of a ray.
  \param rayNum  The ray.
*/
// 0x82B7D400
rw::math::vpu::Vector3 NavRig::GetRay(unsigned int rayNum) const
{
#line 340
    XCORE_ASSERT(rayNum < eNumTransforms);
    return mUnitDirections[rayNum];
}

/**
  \brief Sets up the ray angles (0, -11, -55, -125, 11, 55, 125 degrees) and their rotations.
*/
// 0x82B90348
void NavRig::InitializeRig()
{
    mTransformAngles[0] = 0.0f;
    mTransformAngles[1] = -11.0f;
    mTransformAngles[2] = -55.0f;
    mTransformAngles[3] = -125.0f;
    mTransformAngles[4] = 11.0f;
    mTransformAngles[5] = 55.0f;
    mTransformAngles[6] = 125.0f;

    mBaseRotationTransforms[0].SetIdentity();
    mBaseRotationTransforms[1] = rw::math::vpu::Matrix44AffineFromYRotationAngle(mTransformAngles[1] * rw::math::fpu::DEGREES_TO_RADIANS);
    mBaseRotationTransforms[2] = rw::math::vpu::Matrix44AffineFromYRotationAngle(mTransformAngles[2] * rw::math::fpu::DEGREES_TO_RADIANS);
    mBaseRotationTransforms[3] = rw::math::vpu::Matrix44AffineFromYRotationAngle(mTransformAngles[3] * rw::math::fpu::DEGREES_TO_RADIANS);
    mBaseRotationTransforms[4] = rw::math::vpu::Matrix44AffineFromYRotationAngle(mTransformAngles[4] * rw::math::fpu::DEGREES_TO_RADIANS);
    mBaseRotationTransforms[5] = rw::math::vpu::Matrix44AffineFromYRotationAngle(mTransformAngles[5] * rw::math::fpu::DEGREES_TO_RADIANS);
    mBaseRotationTransforms[6] = rw::math::vpu::Matrix44AffineFromYRotationAngle(mTransformAngles[6] * rw::math::fpu::DEGREES_TO_RADIANS);
}

// 0x82B7D470
float NavRig::GetStartingPhysicsDistance() const
{
    return kNavRigPhysicsDistance;
}

/**
  \brief Takes the results of the rig's batched line tests (uiStartingTestId to uiEndingTestId): a ray
         whose test hit the other line within both segments is cut to the hit distance.
*/
// 0x82BB46D8
void NavRig::UpdateNavRigWithBatchResults()
{
    const NavRigValidator &validator = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetNavRigValidator();

    for (unsigned int testId = uiStartingTestId; testId < uiEndingTestId; ++testId)
    {
        const tNavRigTest &test = validator.GetNavRigTestEntry(testId);
        const float currentDistance = GetDistance(test.rayId);

        // A hit counts when both distances lie within their segments (all four tests pass).
        const float numInside = Math::Fsel(test.fDistanceResult0, 1.0f, 0.0f)
            + Math::Fsel(test.fDistanceResult1, 1.0f, 0.0f)
            + Math::Fsel(static_cast<float>(test.lineMag0) - test.fDistanceResult0, 1.0f, 0.0f)
            + Math::Fsel(static_cast<float>(test.lineMag1) - test.fDistanceResult1, 1.0f, 0.0f);
        const float hitDistance = Math::Fsel(3.5f - numInside, 1000.0f, test.fDistanceResult0);

        SetDistance(test.rayId, Math::Fsel(test.fIsNotParallel, rw::math::fpu::Min(currentDistance, hitDistance), currentDistance));
    }

    uiStartingTestId = 0;
    uiEndingTestId = 0;
}

/**
  \brief Sets a ray's physics distance.
  \param rayNum    The ray.
  \param distance  The distance.
*/
// 0x82B7D490
void NavRig::SetPhysicsDistance(unsigned int rayNum, float distance)
{
#line 423
    XCORE_ASSERT(rayNum < eNumTransforms);
    mPhysicsDistances[rayNum] = distance;
}

/**
  \brief Sets a ray's distance when it is shorter than kNavRigDistance and not negative.
  \param rayNum    The ray.
  \param distance  The distance.
*/
// 0x82B7D518
void NavRig::SetDistance(unsigned int rayNum, float distance)
{
    if (distance < kNavRigDistance && distance >= 0.0f)
    {
#line 430
        XCORE_ASSERT(rayNum < eNumTransforms);
        XCORE_ASSERT(!Math::IsNaN( distance ));
        mDistances[rayNum] = distance;
    }
}

/**
  \brief Remembers where the rig's line tests start in the validator's batch.
*/
// 0x82BB4918
void NavRig::NotifyResultsBatchBegin()
{
    uiStartingTestId = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetNavRigValidator().GetNumBatches();
}

/**
  \brief Remembers where the rig's line tests end in the validator's batch.
*/
// 0x82BB49C8
void NavRig::NotifyResultsBatchEnd()
{
    uiEndingTestId = Sk8::TheSimulation::Get().GetLivingWorldManager().GetMeshMan().GetNavRigValidator().GetNumBatches();
}

/**
  \brief Draws the rig one metre above position: the outline of each side's ray ends (green, red),
         the line closing them behind (orange), the rays (white) and, with
         kNavRigPhysics_ShowLineTests, the physics distances (yellow, gray when reused).
  \param overlay   The debug overlay.
  \param position  The agent's position.
*/
// 0x82B908C0
void NavRig::DebugDraw(Sk8::Debug::DebugOverlay &overlay, const rw::math::vpu::Vector3 &position)
{
    using rw::math::vpu::Vector3;

    const Vector3 origin = position + Vector3(0.0f, 1.0f, 0.0f);
    xcore::tRGBA leftColour = xcore::tRGBA::kGreen;
    leftColour.SetW(0.5f);    // alpha
    xcore::tRGBA rightColour = xcore::tRGBA::kRed;
    rightColour.SetW(0.5f);    // alpha
    xcore::tRGBA backColour = xcore::tRGBA::kOrange;
    backColour.SetW(0.5f);    // alpha
    xcore::tRGBA rayColour = xcore::tRGBA::kWhite;
    rayColour.SetW(0.5f);    // alpha

    int previousRay = 0;
    for (int ray = 1; ray < kFirstRightRay; ++ray)
    {
        overlay.DrawLine3D(origin + mUnitDirections[previousRay] * mDistances[previousRay], origin + mUnitDirections[ray] * mDistances[ray], 1, leftColour, 1);
        previousRay = ray;
    }
    const int lastLeftRay = previousRay;

    previousRay = 0;
    for (int ray = kFirstRightRay; ray < eNumTransforms; ++ray)
    {
        overlay.DrawLine3D(origin + mUnitDirections[previousRay] * mDistances[previousRay], origin + mUnitDirections[ray] * mDistances[ray], 1, rightColour, 1);
        previousRay = ray;
    }

    overlay.DrawLine3D(origin + mUnitDirections[previousRay] * mDistances[previousRay], origin + mUnitDirections[lastLeftRay] * mDistances[lastLeftRay], 1, backColour, 1);

    for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
    {
        overlay.DrawLine3D(origin, origin + mUnitDirections[ray] * mDistances[ray], 1, rayColour, 5);
    }

    if (kNavRigPhysics_ShowLineTests)
    {
        const Vector3 physicsOrigin = origin + Vector3(0.0f, 0.1f, 0.0f);
        xcore::tRGBA physicsColour = xcore::tRGBA::kYellow;
        if (bReUseCachedPhysicsValues)
        {
            physicsColour = xcore::tRGBA::kGray;
        }

        for (unsigned int ray = 0; ray < eNumTransforms; ++ray)
        {
            overlay.DrawLine3D(physicsOrigin, physicsOrigin + mUnitDirections[ray] * mPhysicsDistances[ray], 1, physicsColour, 5);
        }
    }
}

} // namespace Pathogen
