// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindGeometryAnalyzer: line collision tests around a grind primitive that classify it (rail, ledge, curb, stair).

#include "grindgeometry.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_grinds.h"
#include "pegasus/collisionsurfacetypes.h"
#include "rw/math/fpu/constants.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"
namespace Sk8 {
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
namespace Debug { typedef SingletonHolder<DebugOverlay, DynamicMemorySingletonTypeTraits<DebugOverlay> > TheDebugOverlay; }
namespace Physics {

/**
  \brief The distance of the far geometry test lines from the primitive (physics_grinds DeckCenterToTruck).
*/
// 0x82D4C8C0
float GrindGeometryAnalyzer::GetGeometryCollisionOffset()
{
    return TheGlobalAttributeCollection::Get().physics_grinds_default->DeckCenterToTruck();
}

// Draws the four side lines of each geometry test: red where the line hit something, green where not.
static cVarBoolRef kDrawGrindGeometryTest("Physics_Debug", "kDrawGrindGeometryTest", "Draw Grind Geometry Test", false, NULL);

/**
  \brief Probes the world around a grind position with five vertical line collision tests (see the body).
  \param closeDistFromPrimitive    Sideways distance of the two close lines from the position.
  \param closeLength               How far the close lines and the centre line reach above and below.
  \param farDistFromPrimitive      Sideways distance of the two far lines from the position.
  \param farLength                 How far the far lines reach above and below.
  \param collResults               Receives the five test results, indexed by eGrindGeometryTestID.
  \param farLine1LowPoint_outArg   Receives where far line 1 hit, or its low end when it hit nothing.
  \param farLine2LowPoint_outArg   The same for far line 2.
*/
// 0x82D4C938
void GrindGeometryAnalyzer::DoGeometryTest(float closeDistFromPrimitive, float closeLength, float farDistFromPrimitive, float farLength, const rw::math::vpu::Vector3 &position, const rw::math::vpu::Vector3 &normal, const rw::math::vpu::Vector3 &grindDir, Island &island, GrindGeometryAnalyzer::CollResultsArray &collResults, rw::math::vpu::Vector3 *farLine1LowPoint_outArg, rw::math::vpu::Vector3 *farLine2LowPoint_outArg)
{
    // Every line runs along normal, from length above to length below its foot point. The feet of
    // the close and far lines lie on either side of the position, across grindDir (line 1 on the
    // side of normal x grindDir, line 2 opposite); the centre line goes through the position
    // itself. Each line is tested from its high end down.
    using namespace rw::math::vpu;
    XCORE_ASSERT(Math::Magnitude( normal ) > 0.98f && Math::Magnitude( normal ) < 1.02f && Math::Magnitude( grindDir ) > 0.98f && Math::Magnitude( grindDir ) < 1.02f && closeLength > 0.f && farLength > 0.f);

    const Vector3 side = Cross(normal, grindDir);
    const Vector3 closeOffset = side * closeDistFromPrimitive;
    const Vector3 closeExtent = normal * closeLength;
    const Vector3 farOffset = side * farDistFromPrimitive;
    const Vector3 farExtent = normal * farLength;

    const Vector3 closeLine1Hi = position + closeOffset + closeExtent;
    const Vector3 closeLine1Lo = position + closeOffset - closeExtent;
    const Vector3 closeLine2Hi = position - closeOffset + closeExtent;
    const Vector3 closeLine2Lo = position - closeOffset - closeExtent;
    const Vector3 farLine1Hi = position + farOffset + farExtent;
    const Vector3 farLine1Lo = position + farOffset - farExtent;
    const Vector3 farLine2Hi = position - farOffset + farExtent;
    const Vector3 farLine2Lo = position - farOffset - farExtent;
    const Vector3 hiPos = position + closeExtent;
    const Vector3 loPos = position - closeExtent;

    PhysicsUtility::LineWorldCollisionTest(closeLine1Hi, closeLine1Lo, island, &collResults.mResults[CLOSE_RESULT_1]);
    PhysicsUtility::LineWorldCollisionTest(closeLine2Hi, closeLine2Lo, island, &collResults.mResults[CLOSE_RESULT_2]);
    PhysicsUtility::LineWorldCollisionTest(farLine1Hi, farLine1Lo, island, &collResults.mResults[FAR_RESULT_1]);
    PhysicsUtility::LineWorldCollisionTest(farLine2Hi, farLine2Lo, island, &collResults.mResults[FAR_RESULT_2]);
    PhysicsUtility::LineWorldCollisionTest(hiPos, loPos, island, &collResults.mResults[CENTRE_RESULT]);

    if (kDrawGrindGeometryTest)
    {
        Debug::TheDebugOverlay::Get().DrawLine3D(closeLine1Hi, closeLine1Lo, 1, collResults.mResults[CLOSE_RESULT_1].mHit ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(closeLine2Hi, closeLine2Lo, 1, collResults.mResults[CLOSE_RESULT_2].mHit ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(farLine1Hi, farLine1Lo, 1, collResults.mResults[FAR_RESULT_1].mHit ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(farLine2Hi, farLine2Lo, 1, collResults.mResults[FAR_RESULT_2].mHit ? xcore::tRGBA::kRed : xcore::tRGBA::kGreen, 1);
    }

    *farLine1LowPoint_outArg = collResults.mResults[FAR_RESULT_1].mHit ? collResults.mResults[FAR_RESULT_1].mPosition : farLine1Lo;
    *farLine2LowPoint_outArg = collResults.mResults[FAR_RESULT_2].mHit ? collResults.mResults[FAR_RESULT_2].mPosition : farLine2Lo;
}

// The landing angle range of a grind is widened by this (degrees) to clear the wheels.
static cVarFloatRef kWheelClearAngleDeg("Physics_States_GrindCommon", "kWheelClearAngleDeg", "Wheel Clearance landing angle [deg]", 16.0, 0.0, 20.0, NULL);
static cVarFloatRef kTestHeightHeuristic("Physics_States_GrindCommon", "kTestHeightHeuristic", "Grind Collision Test Height Heuristic", 1.06f, 0.0, 4.0, NULL);
static cVarFloatRef kFineGeometryDist("Physics_States_GrindCommon", "kFineGeometryDist", "Fine Geometry Distance", 0.09f, 0.0, 0.2f, NULL);
static cVarFloatRef kFineGeometryDepth("Physics_States_GrindCommon", "kFineGeometryDepth", "Fine Geometry Depth", 0.07f, 0.0, 0.2f, NULL);
static cVarFloatRef kCoarseCurbParam("Physics_States_GrindCommon", "kCoarseCurbParam", "Coarse curb param", 0.65f, 0.0, 1.0, NULL);

/**
  \brief Works out the geometry around a grind position on a primitive (see the body).
  \param primitive      The grind primitive (a line segment).
  \param grindPosition  Where on (or near) the primitive the grind is.
  \param physicsIsland  The physics island to test against.
  \return               The rail, ledge or curb found there, its normal, hit points and landing angle limits.
*/
// 0x82D4D0A0
GrindGeometry GrindGeometryAnalyzer::CalcGrindGeometry(const GrindPrimitive &primitive, const rw::math::vpu::Vector3 &grindPosition, Island &physicsIsland)
{
    using namespace rw::math::vpu;
    GrindGeometry result;
    Vector3 grindPos = grindPosition;
    const Vector3 grindDir = primitive.mEndPoint - primitive.mStartPoint;
    const Vector3 grindDirNorm = grindDir / Magnitude(grindDir);
    result.mPrimitiveDir = grindDirNorm;

    // The grind normal is perpendicular to the primitive in the vertical plane through it (y is
    // up): the upward direction with the primitive's own direction removed. The horizontal side
    // vector across the primitive gives the high side direction.
    const Vector3 side = Cross(GetVector3_YAxis(), grindDir);
    Vector3 grindNorm = Cross(grindDir, side);
    const Vector3 sideNorm = Normalize(side);
    const float grindNormLen = Magnitude(grindNorm);
    const float collisionOffset = GetGeometryCollisionOffset();

    if (grindNormLen > 0.00001f)
    {
        // Move the grind position onto the primitive's line.
        const Vector3 pointOnLine = primitive.mStartPoint + grindDirNorm * Dot(grindPos - primitive.mStartPoint, grindDirNorm);
        grindPos = grindPos - (grindPos - pointOnLine);
        grindNorm = grindNorm / grindNormLen;
        result.mUpmostNormal = grindNorm;

        // Close lines just beside the primitive (kFineGeometryDist) reaching kFineGeometryDepth up
        // and down, far lines at the collision offset reaching kTestHeightHeuristic times as far.
        CollResultsArray collResults;
        Vector3 line1HitPos;
        Vector3 line2HitPos;
        DoGeometryTest(kFineGeometryDist, kFineGeometryDepth, collisionOffset, kTestHeightHeuristic * collisionOffset, grindPos, grindNorm, grindDirNorm, physicsIsland, collResults, &line1HitPos, &line2HitPos);

        // Surface right beside the primitive on both sides: the top of something thin (a rail
        // apex); on neither side: a thin rail. Surface on one side only: the high side is that
        // side, and the far line there tells a ledge (it hit in its upper part) from a fat rail.
        const PhysicsUtility::CollTestResult &closeResult1 = collResults.mResults[CLOSE_RESULT_1];
        const PhysicsUtility::CollTestResult &closeResult2 = collResults.mResults[CLOSE_RESULT_2];
        const PhysicsUtility::CollTestResult &farResult1 = collResults.mResults[FAR_RESULT_1];
        const PhysicsUtility::CollTestResult &farResult2 = collResults.mResults[FAR_RESULT_2];
        if (closeResult1.mHit && closeResult2.mHit)
        {
            result.mGrindGeometryType = GRIND_GEOMETRY_TYPE_THIN_RAIL;
            result.mHighSideDir = sideNorm;
            result.mIsApex = true;
        }
        else if (closeResult1.mHit)
        {
            result.mGrindGeometryType = (farResult1.mHit && farResult1.mLineParam < kCoarseCurbParam) ? GRIND_GEOMETRY_TYPE_LEDGE : GRIND_GEOMETRY_TYPE_FAT_RAIL;
            result.mHighSideDir = sideNorm;
        }
        else if (closeResult2.mHit)
        {
            result.mGrindGeometryType = (farResult2.mHit && farResult2.mLineParam < kCoarseCurbParam) ? GRIND_GEOMETRY_TYPE_LEDGE : GRIND_GEOMETRY_TYPE_FAT_RAIL;
            result.mHighSideDir = -sideNorm;
        }
        else
        {
            result.mGrindGeometryType = GRIND_GEOMETRY_TYPE_THIN_RAIL;
            result.mHighSideDir = sideNorm;
        }

        result.mIsStair = IsStair(collResults);
        const bool isCurb = IsCurb(collResults, grindNorm, grindPos, result.mGrindGeometryType);
        result.mIsCurb = isCurb;
        result.mGrindSurfaceInfo = ResolveSurfaceInfo(collResults, result.mGrindGeometryType, isCurb);

        const Vector3 toLine1HitPos = line1HitPos - grindPos;
        result.mLine1HitPos = line1HitPos;
        const Vector3 toLine2HitPos = line2HitPos - grindPos;
        result.mLine2HitPos = line2HitPos;
        const float toLine1HitPosLen = Magnitude(toLine1HitPos);
        const float toLine2HitPosLen = Magnitude(toLine2HitPos);
#line 227
        XCORE_ASSERT(toLine1HitPosLen > 0.f && toLine2HitPosLen > 0.f);

        // The landing angle limits: the angles of the two far hit points below the grind normal,
        // measured from the normal's side, widened by kWheelClearAngleDeg.
        const Vector3 toLine1HitDir = toLine1HitPos / toLine1HitPosLen;
        const Vector3 toLine2HitDir = toLine2HitPos / toLine2HitPosLen;
        const Vector3 down = -grindNorm;
        const float wheelClearAngle = XMConvertToRadians(kWheelClearAngleDeg);
        result.mLoNormalLimitAngle = ACos(Clamp(Dot(down, toLine1HitDir), VecFloat(-1.0f), VecFloat(1.0f))) + rw::math::fpu::HALF_PI + wheelClearAngle;
        const VecFloat line2Angle = ACos(Clamp(Dot(down, toLine2HitDir), VecFloat(-1.0f), VecFloat(1.0f)));
        result.mUncertain = false;
        result.mHiNormalLimitAngle = rw::math::fpu::TWO_PI - line2Angle - rw::math::fpu::HALF_PI - wheelClearAngle;
    }
    else
    {
        // A vertical primitive has no such normal: no tests, an uncertain geometry with a fixed
        // normal, hit points on either side of the position and a polished concrete surface.
        const Vector3 hitOffset = GetVector3_XAxis() * collisionOffset;
        result.mUncertain = true;
        result.mHiNormalLimitAngle = 0.0f;
        result.mLoNormalLimitAngle = 0.0f;
        result.mLine1HitPos = grindPos + hitOffset;
        result.mLine2HitPos = grindPos - hitOffset;
        result.mUpmostNormal = GetVector3_ZAxis();
        result.mGrindSurfaceInfo.mAudioSurfaceType = pegasus::eAudioSurfaceType_ConcretePolished;
        result.mGrindSurfaceInfo.mPhysicsSurfaceType = pegasus::ePhysicsSurfaceType_Smooth;
    }

    return result;
}

// A curb: a ledge whose two far hits face the way the grind normal does, the high side level with
// the grind position and the low side about kAvgCurbHeight below it.
static cVarFloatRef kCurbNormalLikeness("Physics_States_Grinds_Geometry", "kCurbNormalLikeness", "Curb Normal Likeness", 0.99f, 0.98f, 1.0, NULL);
static cVarFloatRef kAvgCurbHeight("Physics_States_Grinds_Geometry", "kAvgCurbHeight", "Avg Curb Height", 0.22f, 0.0, 1.0, NULL);
static cVarFloatRef kCurbHeightRange("Physics_States_Grinds_Geometry", "kCurbHeightRange", "Curb Height Range", 0.02f, 0.0, 1.0, NULL);
static cVarFloatRef kCurbHighSideRange("Physics_States_Grinds_Geometry", "kCurbHighSideRange", "Curb High Side Range", 0.035f, 0.0, 1.0, NULL);

/**
  \brief Whether the geometry test results show a curb (see the cvars above).
  \param upmostNormal  The grind normal.
  \param grindPos      The grind position on the primitive.
  \param geometryType  The geometry type found; only a ledge can be a curb.
*/
// 0x82D49A80
bool GrindGeometryAnalyzer::IsCurb(const GrindGeometryAnalyzer::CollResultsArray &collResults, const rw::math::vpu::Vector3 &upmostNormal, const rw::math::vpu::Vector3 &grindPos, const eGrindGeometryType geometryType)
{
    using namespace rw::math::vpu;
    if (geometryType != GRIND_GEOMETRY_TYPE_LEDGE)
    {
        return false;
    }
    if (!collResults.mResults[FAR_RESULT_1].mHit || !collResults.mResults[FAR_RESULT_2].mHit)
    {
        return false;
    }
    if (!(Dot(upmostNormal, collResults.mResults[FAR_RESULT_1].mNormal) > kCurbNormalLikeness) || !(Dot(upmostNormal, collResults.mResults[FAR_RESULT_2].mNormal) > kCurbNormalLikeness))
    {
        return false;
    }

    // Heights of the two far hits above the grind position.
    const float height1 = Dot(collResults.mResults[FAR_RESULT_1].mPosition - grindPos, upmostNormal);
    const float height2 = Dot(collResults.mResults[FAR_RESULT_2].mPosition - grindPos, upmostNormal);
    float lowSideHeight;
    float highSideHeight;
    if (height1 < height2)
    {
        lowSideHeight = height1;
        highSideHeight = height2;
    }
    else
    {
        lowSideHeight = height2;
        highSideHeight = height1;
    }

    if (highSideHeight > -kCurbHighSideRange && highSideHeight < kCurbHighSideRange
        && lowSideHeight > -kAvgCurbHeight - kCurbHeightRange && lowSideHeight < kCurbHeightRange - kAvgCurbHeight)
    {
        return true;
    }
    return false;
}

/**
  \brief Whether a geometry test line hit a stair surface.
*/
// 0x82D49C60
bool GrindGeometryAnalyzer::IsTestAStair(const PhysicsUtility::CollTestResult &collResult)
{
    return collResult.mHit && pegasus::cSurfaceID::GetPhysicsSurface(collResult.mSurfaceID) == pegasus::ePhysicsSurfaceType_Stair;
}

/**
  \brief Whether either close geometry test line hit a stair surface.
*/
// 0x82D49C98
bool GrindGeometryAnalyzer::IsStair(const GrindGeometryAnalyzer::CollResultsArray &collResults)
{
    return IsTestAStair(collResults.mResults[CLOSE_RESULT_1]) || IsTestAStair(collResults.mResults[CLOSE_RESULT_2]);
}

/**
  \brief The audio and physics surface types of one geometry test's hit.
*/
// 0x82D49D28
GrindSurfaceInfo GrindGeometryAnalyzer::GetSurfaceInfo(const GrindGeometryAnalyzer::CollResultsArray &collResults, GrindGeometryAnalyzer::eGrindGeometryTestID testID)
{
    const unsigned short surfaceID = collResults.mResults[testID].mSurfaceID;
    GrindSurfaceInfo result;
    result.mAudioSurfaceType = pegasus::cSurfaceID::GetAudioSurface(surfaceID);
    result.mPhysicsSurfaceType = pegasus::cSurfaceID::GetPhysicsSurface(surfaceID);
    return result;
}

/**
  \brief The surface of the grind: rough concrete on a curb; on a thin rail a slippery surface with
         the centre hit's audio type (solid round metal when it missed); otherwise the surface of the
         first test that hit, taking the higher hit of a close or far pair (polished concrete when
         none hit).
*/
// 0x82D4AD88
GrindSurfaceInfo GrindGeometryAnalyzer::ResolveSurfaceInfo(const GrindGeometryAnalyzer::CollResultsArray &collResults, eGrindGeometryType grindGeometryType, bool isCurb)
{
    GrindSurfaceInfo result;
    result.mPhysicsSurfaceType = pegasus::ePhysicsSurfaceType_Smooth;
    result.mAudioSurfaceType = pegasus::eAudioSurfaceType_ConcretePolished;
    if (isCurb)
    {
        result.mPhysicsSurfaceType = pegasus::ePhysicsSurfaceType_Rough;
        result.mAudioSurfaceType = pegasus::eAudioSurfaceType_ConcreteRough;
        return result;
    }

    if (grindGeometryType == GRIND_GEOMETRY_TYPE_THIN_RAIL)
    {
        result.mPhysicsSurfaceType = pegasus::ePhysicsSurfaceType_Slippery;
        if (collResults.mResults[CENTRE_RESULT].mHit)
        {
            result.mAudioSurfaceType = GetSurfaceInfo(collResults, CENTRE_RESULT).mAudioSurfaceType;
        }
        else
        {
            result.mAudioSurfaceType = pegasus::eAudioSurfaceType_MetalSolidRound1;
        }
        return result;
    }

    if (collResults.mResults[CLOSE_RESULT_1].mHit && collResults.mResults[CLOSE_RESULT_2].mHit)
    {
        result = GetSurfaceInfo(collResults, collResults.mResults[CLOSE_RESULT_1].mPosition.GetY() > collResults.mResults[CLOSE_RESULT_2].mPosition.GetY() ? CLOSE_RESULT_1 : CLOSE_RESULT_2);
    }
    else if (collResults.mResults[CLOSE_RESULT_1].mHit)
    {
        result = GetSurfaceInfo(collResults, CLOSE_RESULT_1);
    }
    else if (collResults.mResults[CLOSE_RESULT_2].mHit)
    {
        result = GetSurfaceInfo(collResults, CLOSE_RESULT_2);
    }
    else if (collResults.mResults[FAR_RESULT_1].mHit && collResults.mResults[FAR_RESULT_2].mHit)
    {
        result = GetSurfaceInfo(collResults, collResults.mResults[FAR_RESULT_1].mPosition.GetY() > collResults.mResults[FAR_RESULT_2].mPosition.GetY() ? FAR_RESULT_1 : FAR_RESULT_2);
    }
    else if (collResults.mResults[FAR_RESULT_1].mHit)
    {
        result = GetSurfaceInfo(collResults, FAR_RESULT_1);
    }
    else if (collResults.mResults[FAR_RESULT_2].mHit)
    {
        result = GetSurfaceInfo(collResults, FAR_RESULT_2);
    }
    else if (collResults.mResults[CENTRE_RESULT].mHit)
    {
        result = GetSurfaceInfo(collResults, CENTRE_RESULT);
    }
    return result;
}

} // namespace Physics
} // namespace Sk8
