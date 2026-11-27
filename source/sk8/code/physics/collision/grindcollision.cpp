// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GrindCollision: the grind primitives near the board and the boardslide, truck and tip collision tests.

#include "grindcollision.h"
#include "debug/debugoverlay.h"
#include "generated/attribsys/classes/physics_grinds.h"
#include "physics/collision/customcollision.h"
#include "physics/collision/grinddata.h"
#include "physics/privatephysdata.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"
namespace Sk8 {
typedef SingletonHolder<GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<GlobalAttributeCollection> > TheGlobalAttributeCollection;
namespace Debug { typedef SingletonHolder<DebugOverlay, DynamicMemorySingletonTypeTraits<DebugOverlay> > TheDebugOverlay; }
namespace Physics {
// 0x82D4AC30
GrindCollision::GrindCollision(ProcessedPhysIn *processedPhysIn)
: mProcessedPhysIn(processedPhysIn) {}

// Half the size of the box around the deck in which FindNearbyPrimitives looks for grind
// primitives (the box is centred on the deck's position, so its sides are twice this long).
// Tunable from the debug console.
static cVarFloatRef kGrindableDetectionRadius("Debug_Physics_GrindDetector", "kGrindableDetectionRadius", "Grind Detection Radius", 1.2f, 0.0, 3.0, NULL);

/// Queries the grind primitives inside a box of kGrindableDetectionRadius around the deck into mGrindDataQueryResult.
// 0x82D4F358
void GrindCollision::FindNearbyPrimitives()
{
    const rw::math::vpu::Vector3 deckPosition = mProcessedPhysIn->mDeckTransform.wAxis;
    const float radius = kGrindableDetectionRadius;
    const rw::math::vpu::Vector3 halfSize(radius, radius, radius);

    // No primitives while the pinning optimisations apply.
    if (mProcessedPhysIn->mApplyPinningOptimizations)
    {
        mGrindDataQueryResult.mNumResults = 0;
    }
    else
    {
        GrindData::BoxTest(deckPosition - halfSize, deckPosition + halfSize, &mGrindDataQueryResult);
    }
    // A full result list may have missed primitives.
    if (mGrindDataQueryResult.mNumResults == GrindDataQueryResult::kMaxNumResults)
    {
        Debug::TheDebugOverlay::Get().DrawText2D(500, 480, xcore::tRGBA::kRed, true, "TOO MANY PRIMITIVES ! ! !");
    }
}

// Draws the intersectors of the collision tests below, the rectangles (as their outlines) that the
// grind primitives are tested against: boardslide white, trucks yellow, tips gray. The boardslide
// intersector is drawn before its test, the truck and tip ones after theirs; they are drawn every
// frame the tests run.
static cVarBoolRef kDrawGrindIntersectors("Physics_Debug", "kDrawGrindIntersectors", "Draw Grind Intersectors", false, NULL);
/**
  \brief Tests the nearby grind primitives against the boardslide intersector (see the body).
*/
// 0x82D4B560
GrindCollTestResult GrindCollision::CalcBoardslideCollision() const
{
    // The intersector: a rectangle in the deck's y/z plane from truck to truck (DeckCenterToTruck),
    // from TestDepthEpsilon above the deck down to TestDepth below it, as two triangles. The result
    // has the collision point and primitive index of the first primitive that crosses it.
    GrindCollTestResult result;
    result.mTestPerformed = true;

    const Attrib::Gen::physics_grinds &grinds = *TheGlobalAttributeCollection::Get().physics_grinds_default;
    const rw::math::vpu::Matrix44Affine &deck = mProcessedPhysIn->mDeckTransform;
    const float deckCenterToTruck = grinds.DeckCenterToTruck();
    const float testDepthEpsilon = grinds.TestDepthEpsilon();
    const float testDepth = grinds.TestDepth();
    const rw::math::vpu::Vector3 centerToTruck = deck.zAxis * deckCenterToTruck;
    const rw::math::vpu::Vector3 deckCenter = deck.wAxis + deck.yAxis * testDepthEpsilon;
    const rw::math::vpu::Vector3 down = deck.yAxis * -(testDepthEpsilon + testDepth);
    const rw::math::vpu::Vector3 frontTruckPos = deckCenter + centerToTruck;
    const rw::math::vpu::Vector3 rearTruckPos = deckCenter - centerToTruck;
    const rw::math::vpu::Vector3 frontBottom = frontTruckPos + down;
    const rw::math::vpu::Vector3 rearBottom = rearTruckPos + down;

    if (kDrawGrindIntersectors)
    {
        Debug::TheDebugOverlay::Get().DrawLine3D(frontTruckPos, rearTruckPos, 1, xcore::tRGBA::kWhite, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearTruckPos, rearBottom, 1, xcore::tRGBA::kWhite, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearBottom, frontBottom, 1, xcore::tRGBA::kWhite, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(frontBottom, frontTruckPos, 1, xcore::tRGBA::kWhite, 1);
    }

    const int numResults = mGrindDataQueryResult.mNumResults;
    for (int i = 0; i < numResults; ++i)
    {
        CustomCollisionInfo collInfo1;
        CustomCollisionInfo collInfo2;
        const rw::math::vpu::Vector3 startPoint = mGrindDataQueryResult.mPrimitives[i].mStartPoint;
        const rw::math::vpu::Vector3 endPoint = mGrindDataQueryResult.mPrimitives[i].mEndPoint;
        const bool hit1 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, frontTruckPos, rearTruckPos, frontBottom, &collInfo1);
        const bool hit2 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, rearBottom, rearTruckPos, frontBottom, &collInfo2);
        if (hit1 || hit2)
        {
            result.mCustomCollInfo = hit1 ? collInfo1 : collInfo2;
            result.mNearbyPrimitivesIndex = i;
            result.mHit = true;
            return result;
        }
    }

    result.mHit = false;
    return result;
}

/**
  \brief Tests the nearby grind primitives against the truck intersectors: one rectangle across each truck
         (TruckToWheel to either side, from just below the deck 0.2 down), each as two triangles.
  \return  For the front and the rear truck, the collision point and primitive index of the first primitive
           that crosses its rectangle; the search stops once both have hit.
*/
// 0x82D4B9C0
GrindCollTestResultPair GrindCollision::CalcTruckCollisions() const
{
    GrindCollTestResultPair result;
    result.mTestPerformed = true;

    const Attrib::Gen::physics_grinds &grinds = *TheGlobalAttributeCollection::Get().physics_grinds_default;
    const rw::math::vpu::Matrix44Affine &deck = mProcessedPhysIn->mDeckTransform;
    const rw::math::vpu::Vector3 deckCenter = deck.wAxis + deck.yAxis * -0.02f;
    const rw::math::vpu::Vector3 down = deck.yAxis * -0.2f;
    const rw::math::vpu::Vector3 truckToWheel = deck.xAxis * grinds.TruckToWheel();
    const rw::math::vpu::Vector3 centerToTruck = deck.zAxis * grinds.DeckCenterToTruck();
    const rw::math::vpu::Vector3 frontTruck = deckCenter + centerToTruck;
    const rw::math::vpu::Vector3 rearTruck = deckCenter - centerToTruck;
    const rw::math::vpu::Vector3 frontLeftWheelPos = frontTruck + truckToWheel;
    const rw::math::vpu::Vector3 frontRightWheelPos = frontTruck - truckToWheel;
    const rw::math::vpu::Vector3 frontLeftLowPos = frontLeftWheelPos + down;
    const rw::math::vpu::Vector3 frontRightLowPos = frontRightWheelPos + down;
    const rw::math::vpu::Vector3 rearLeftWheelPos = rearTruck + truckToWheel;
    const rw::math::vpu::Vector3 rearRightWheelPos = rearTruck - truckToWheel;
    const rw::math::vpu::Vector3 rearLeftLowPos = rearLeftWheelPos + down;
    const rw::math::vpu::Vector3 rearRightLowPos = rearRightWheelPos + down;

    if (kDrawGrindIntersectors)
    {
        Debug::TheDebugOverlay::Get().DrawLine3D(frontLeftWheelPos, frontRightWheelPos, 1, xcore::tRGBA::kYellow, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(frontRightWheelPos, frontRightLowPos, 1, xcore::tRGBA::kYellow, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(frontRightLowPos, frontLeftLowPos, 1, xcore::tRGBA::kYellow, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(frontLeftLowPos, frontLeftWheelPos, 1, xcore::tRGBA::kYellow, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearLeftWheelPos, rearRightWheelPos, 1, xcore::tRGBA::kYellow, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearRightWheelPos, rearRightLowPos, 1, xcore::tRGBA::kYellow, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearRightLowPos, rearLeftLowPos, 1, xcore::tRGBA::kYellow, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearLeftLowPos, rearLeftWheelPos, 1, xcore::tRGBA::kYellow, 1);
    }

    result.mFront.mHit = false;
    result.mRear.mHit = false;
    const int numResults = mGrindDataQueryResult.mNumResults;
    for (int i = 0; i < numResults; ++i)
    {
        const rw::math::vpu::Vector3 startPoint = mGrindDataQueryResult.mPrimitives[i].mStartPoint;
        const rw::math::vpu::Vector3 endPoint = mGrindDataQueryResult.mPrimitives[i].mEndPoint;

        if (!result.mFront.mHit)
        {
            CustomCollisionInfo collFrontInfo1;
            CustomCollisionInfo collFrontInfo2;
            const bool hit1 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, frontLeftWheelPos, frontRightWheelPos, frontRightLowPos, &collFrontInfo1);
            const bool hit2 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, frontLeftWheelPos, frontLeftLowPos, frontRightLowPos, &collFrontInfo2);
            if (hit1 || hit2)
            {
                result.mFront.mCustomCollInfo = hit1 ? collFrontInfo1 : collFrontInfo2;
                result.mFront.mNearbyPrimitivesIndex = i;
                result.mFront.mHit = true;
            }
        }

        if (!result.mRear.mHit)
        {
            CustomCollisionInfo collRearInfo1;
            CustomCollisionInfo collRearInfo2;
            const bool hit1 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, rearLeftWheelPos, rearRightWheelPos, rearRightLowPos, &collRearInfo1);
            const bool hit2 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, rearLeftWheelPos, rearLeftLowPos, rearRightLowPos, &collRearInfo2);
            if (hit1 || hit2)
            {
                result.mRear.mCustomCollInfo = hit1 ? collRearInfo1 : collRearInfo2;
                result.mRear.mNearbyPrimitivesIndex = i;
                result.mRear.mHit = true;
            }
        }

        if (result.mFront.mHit && result.mRear.mHit)
        {
            break;
        }
    }

    return result;
}

/**
  \brief Tests the nearby grind primitives against the tip intersectors: one rectangle in the deck's y/z plane
         from each truck ("near") to 0.215 past it ("far", the tip, raised 0.03), from just above the deck
         0.2 down, each as two triangles. In a tipslide or backslash only the end the skater grinds on
         (mIsGrindOnFront) is tested.
  \return  The collision point and primitive index of the first primitive that crosses the front or the rear
           rectangle; the search stops at the first hit of either.
*/
// 0x82D4C0F0
GrindCollTestResultPair GrindCollision::CalcTipCollisions() const
{
    GrindCollTestResultPair result;
    result.mTestPerformed = true;

    const Attrib::Gen::physics_grinds &grinds = *TheGlobalAttributeCollection::Get().physics_grinds_default;
    const rw::math::vpu::Matrix44Affine &deck = mProcessedPhysIn->mDeckTransform;
    const rw::math::vpu::Vector3 tipLift = deck.yAxis * 0.03f;
    const rw::math::vpu::Vector3 down = deck.yAxis * -0.2f;
    const rw::math::vpu::Vector3 deckCenter = deck.wAxis + deck.yAxis * 0.02f;
    const rw::math::vpu::Vector3 centerToTruck = deck.zAxis * grinds.DeckCenterToTruck();
    const rw::math::vpu::Vector3 centerToTip = deck.zAxis * (grinds.DeckCenterToTruck() + 0.215f);
    const rw::math::vpu::Vector3 frontNearHiPos = deckCenter + centerToTruck;
    const rw::math::vpu::Vector3 rearNearHiPos = deckCenter - centerToTruck;
    const rw::math::vpu::Vector3 frontFarHiPos = deckCenter + centerToTip + tipLift;
    const rw::math::vpu::Vector3 rearFarHiPos = deckCenter - centerToTip + tipLift;
    const rw::math::vpu::Vector3 frontNearLoPos = frontNearHiPos + down;
    const rw::math::vpu::Vector3 rearNearLoPos = rearNearHiPos + down;
    const rw::math::vpu::Vector3 frontFarLoPos = frontFarHiPos + down;
    const rw::math::vpu::Vector3 rearFarLoPos = rearFarHiPos + down;

    result.mFront.mHit = false;
    result.mRear.mHit = false;

    bool testFront = true;
    bool testRear = true;
    if (mProcessedPhysIn->mPhysicsState == PHYSICS_STATE_GRIND_TIPSLIDE || mProcessedPhysIn->mPhysicsState == PHYSICS_STATE_GRIND_BACKSLASH)
    {
        if (mProcessedPhysIn->mIsGrindOnFront)
        {
            testRear = false;
        }
        else
        {
            testFront = false;
        }
    }

    const int numResults = mGrindDataQueryResult.mNumResults;
    for (int i = 0; i < numResults; ++i)
    {
        bool frontHit1 = false;
        bool frontHit2 = false;
        bool rearHit1 = false;
        bool rearHit2 = false;
        CustomCollisionInfo collFrontInfo1;
        CustomCollisionInfo collFrontInfo2;
        CustomCollisionInfo collRearInfo1;
        CustomCollisionInfo collRearInfo2;
        const rw::math::vpu::Vector3 startPoint = mGrindDataQueryResult.mPrimitives[i].mStartPoint;
        const rw::math::vpu::Vector3 endPoint = mGrindDataQueryResult.mPrimitives[i].mEndPoint;

        if (testFront)
        {
            frontHit1 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, frontNearHiPos, frontFarHiPos, frontFarLoPos, &collFrontInfo1);
            frontHit2 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, frontNearLoPos, frontNearHiPos, frontFarLoPos, &collFrontInfo2);
        }
        if (testRear)
        {
            rearHit1 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, rearNearHiPos, rearFarHiPos, rearFarLoPos, &collRearInfo1);
            rearHit2 = CustomCollision::LineSegment_Triangle_Test(startPoint, endPoint, rearNearLoPos, rearNearHiPos, rearFarLoPos, &collRearInfo2);
        }

        if (frontHit1 || frontHit2)
        {
            result.mFront.mCustomCollInfo = frontHit1 ? collFrontInfo1 : collFrontInfo2;
            result.mFront.mNearbyPrimitivesIndex = i;
            result.mFront.mHit = true;
        }
        if (rearHit1 || rearHit2)
        {
            result.mRear.mCustomCollInfo = rearHit1 ? collRearInfo1 : collRearInfo2;
            result.mRear.mNearbyPrimitivesIndex = i;
            result.mRear.mHit = true;
        }

        if (result.mRear.mHit || result.mFront.mHit)
        {
            break;
        }
    }

    if (kDrawGrindIntersectors)
    {
        Debug::TheDebugOverlay::Get().DrawLine3D(frontNearHiPos, frontFarHiPos, 1, xcore::tRGBA::kGray, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(frontFarHiPos, frontFarLoPos, 1, xcore::tRGBA::kGray, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(frontFarLoPos, frontNearLoPos, 1, xcore::tRGBA::kGray, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(frontNearLoPos, frontNearHiPos, 1, xcore::tRGBA::kGray, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearNearHiPos, rearFarHiPos, 1, xcore::tRGBA::kGray, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearFarHiPos, rearFarLoPos, 1, xcore::tRGBA::kGray, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearFarLoPos, rearNearLoPos, 1, xcore::tRGBA::kGray, 1);
        Debug::TheDebugOverlay::Get().DrawLine3D(rearNearLoPos, rearNearHiPos, 1, xcore::tRGBA::kGray, 1);
    }

    return result;
}

} // namespace Physics
} // namespace Sk8
