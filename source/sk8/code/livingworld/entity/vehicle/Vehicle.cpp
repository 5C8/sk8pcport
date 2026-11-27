// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Vehicle: a living world traffic vehicle driving the RAIN road network (lanes, lane changes,
/// intersections, parking), with its vision area, horn, lights, ground fitting and debug drawing.
#include "vehicle.h"

#include "debug/debugoverlay.h"
#include "entity/aigraph.h"
#include "interfaces/iactor.h"
#include "livingworld/collision/lwvehiclecollision.h"
#include "livingworld/livingworldmanager.h"
#include "livingworld/model/lwvehiclemodel.h"
#include "livingworld/rain/intersection.h"
#include "livingworld/rain/road.h"
#include "livingworld/rain/superroad.h"
#include "livingworld_ai/state/pedestrianaistate.h"
#include "scaffold/core/math/math.h"
#include "sim/sim.h"
#include "state/statehierarchicalcontroller.h"
#include "state/StateState.h"

#include <xboxmath.h>

namespace Sk8 {

#line 33
static cVarBoolRef kTrafficVehicleRemovalDebugTests("AI_Traffic", "kTrafficVehicleRemovalDebugTests", "Test Vehicle Removals", false, NULL);
static cVarBoolRef kTrafficDrawVision("AI_Traffic", "kTrafficDrawVision", "Show Vehicle Vision Lines", false, NULL);
static cVarBoolRef kTrafficDrawHornSpheres("AI_Traffic", "kTrafficDrawHornSpheres", "Show Horn Spheres", false, NULL);
static cVarBoolRef kTrafficDrawSkiddingSpheres("AI_Traffic", "kTrafficDrawSkiddingSpheres", "Show Skidding Spheres", false, NULL);
static cVarBoolRef kTrafficDrawCorneringSpheres("AI_Traffic", "kTrafficDrawCorneringSpheres", "Show Cornering Spheres", false, NULL);
static cVarBoolRef kTrafficDrawVehicleLights("AI_Traffic", "kTrafficDrawVehicleLights", "Show Debug Vehicle Lights", false, NULL);
static cVarBoolRef kTrafficDrawLaneChangeCurve("AI_Traffic", "kTrafficDrawLaneChangeCurve", "Show Lane Change Curve", false, NULL);
static cVarBoolRef kTrafficShowDebugText("AI_Traffic", "kTrafficShowDebugText", "Show Vehicle Debug Text", false, NULL);
static cVarBoolRef kTrafficDrawPreStateUpdateTests("AI_Traffic", "kTrafficDrawPreStateUpdateTests", "Show Vehicle Pre-State Update Tests", false, NULL);
static cVarBoolRef kTrafficDrawFidelity("AI_Traffic", "kTrafficDrawFidelity", "Show Vehicle Fidelity", false, NULL);
static cVarBoolRef kTrafficDrawForcedStopping("AI_Traffic", "kTrafficDrawForcedStopping", "Show Forced Stopping", false, NULL);

static cVarBoolRef kTrafficDrawAxes("AI_Traffic_Orientation", "kTrafficDrawAxes", "Show Vehicle Axes", false, NULL);
static cVarBoolRef kShowWheelPositions("AI_Traffic_Orientation", "kShowWheelPositions", "Show Wheel Positions on Curves", false, NULL);
static cVarBoolRef kAdjustHeadingBasedOnWheels("AI_Traffic_Orientation", "kAdjustHeadingBasedOnWheels", "Adjust Heading Based on Wheels", true, NULL);

#line 50
static cVarFloatRef kTrafficDebugTextCullRadius("AI_Traffic_DebugText", "kTrafficDebugTextCullRadius", "Debug Text Cull Radius", 40.0, 20.0, 200.0, NULL);
static cVarBoolRef kTrafficShowID("AI_Traffic_DebugText", "kTrafficShowID", "Show ID", true, NULL);
static cVarBoolRef kTrafficShowState("AI_Traffic_DebugText", "kTrafficShowState", "Show State", true, NULL);
static cVarBoolRef kTrafficShowAcceleration("AI_Traffic_DebugText", "kTrafficShowAcceleration", "Show Acceleration", true, NULL);
static cVarBoolRef kTrafficShowSpeed("AI_Traffic_DebugText", "kTrafficShowSpeed", "Show Speed", true, NULL);
static cVarBoolRef kTrafficShowDimensions("AI_Traffic_DebugText", "kTrafficShowDimensions", "Show Dimensions", true, NULL);
static cVarBoolRef kTrafficShowWheelAngles("AI_Traffic_DebugText", "kTrafficShowWheelAngles", "Show WheelAngles", true, NULL);
static cVarBoolRef kTrafficShowCornering("AI_Traffic_DebugText", "kTrafficShowCornering", "Show Cornering", true, NULL);
static cVarBoolRef kTrafficShowActionDecision("AI_Traffic_DebugText", "kTrafficShowActionDecision", "Show ActionDecision", true, NULL);
static cVarBoolRef kTrafficShowHornState("AI_Traffic_DebugText", "kTrafficShowHornState", "Show Horn State", true, NULL);
static cVarBoolRef kTrafficShowStoppingReason("AI_Traffic_DebugText", "kTrafficShowStoppingReason", "Show Stopping Reason", true, NULL);
static cVarBoolRef kTrafficShowParkingInfo("AI_Traffic_DebugText", "kTrafficShowParkingInfo", "Show Parking Info", true, NULL);
static cVarBoolRef kTrafficShowTimers("AI_Traffic_DebugText", "kTrafficShowTimers", "Show Timers", true, NULL);
static cVarBoolRef kDrawRAINDataBasedOnID("AI_RAIN", "kDrawRAINDataBasedOnID", "Show RAIN Data Based on ID", false, NULL);
static cVarIntRef kDrawRAINDataOfID("AI_RAIN", "kDrawRAINDataOfID", "Show RAIN Data of ID:", 55, 0, 5000, NULL);
static cVarBoolRef kDisplayVehicleEntityIds("AI", "kDisplayVehicleEntityIds", "Display Vehicle Entity IDs", false, NULL);

#line 68
static cVarBoolRef kShowVehicleNavRigValidator("AI_Pathogen_NavRig", "kShowVehicleNavRigValidator", "Show Vehicle NavRig Validator", false, NULL);

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief Constructs the vehicle: neutral driving state, and the characteristic and driver attributes its
         livingworld_entities collection names.
  \param entityKey  The vehicle's livingworld_entities collection key.
  \param modelKey   The vehicle's model key.
*/
// 0x82B52208
Vehicle::Vehicle(unsigned __int64 entityKey, unsigned __int64 modelKey)
    : ILivingEntity(LivingWorld::eBaseEntityType_VEHICLETYPE, entityKey, modelKey)
    , ICollidable(this)
    , IVehicle(this)
    , mTargetWheelHeading(rw::math::vpu::GetVector3_Zero())
    , mNearestPointInVision(rw::math::vpu::GetVector3_Zero(), rw::math::vpu::VecFloat(0.0f), false)
    , mActionDecisionMileage(0.0f)
    , mCurrentRAINItemPos(-1.0f)
    , mSuperRoadPos(-1.0f)
    , mPullOverPos(-1.0f)
    , mLaneChangePassagePos(-1.0f)
    , mIntersectionPassagePos(-1.0f)
    , mBackupPos(-1.0f)
    , mMinDistanceToIntersections(0.0f)
    , mMinDistanceToFrontVehicles(0.0f)
    , mMinDistanceToFrontEntities(0.0f)
    , mMinDistanceToParkingPos(0.0f)
    , mDefaultAcceleration(0.0f)
    , mSpeedLimitDelta(0.0f)
    , mCurrentSpeedLimit(0.0f)
    , mMinLaneChangeDistanceFactor(0.0f)
    , mVehicleWaitingTimer(0.0f)
    , mEntityWaitingTimer(0.0f)
    , mParkingTimer(0.0f)
    , mAlarmTimer(0.0f)
    , mSignalBlinkTimer(0.0f)
    , mHorizontalRoadPos(-1.0f)
    , mOffsetFromLane(0.0f)
    , mWheelRadius(0.0f)
    , mWheelSpinAngle(0.0f)
    , mWheelTurnAngle(0.0f)
    , mFrontVehicleDistance(-1.0f)
    , mCurrentRAINItemID(0)
    , mSuperRoadID(0)
    , mIntersectionID(0)
    , mLaneChangePassage()
    , mCurrentRAINItemType(pegasus::RIT_NUMRITS)
    , mRoadLane(0)
    , mChangeToLane(0)
    , mIntersectionPassageIndex(-1)
    , mStoppingReason(STOPREASON_NONE)
    , mNewActionDecision(ACTION_NONE)
    , mLightsStatus(LIGHT_NONE)
    , mForceNewAction(true)
    , mForceNewBehaviours(true)
    , mForceStopping(false)
    , mWillRunRedLight(false)
    , mWillAvoidNPCs(true)
    , mWillAvoidSkaters(true)
    , mWillAvoidPileup(true)
    , mWillHonk(false)
    , mRegisteredInIntersection(false)
    , mRegisteredInParkingLane(false)
    , mRegisteredToRoadNetwork(false)
    , mEntityInVision(false)
    , mTravelIntent(true)
    , mVehicleState(this)
{
    Attrib::Gen::livingworld_entities vehicleattribs(GetEntityKey(), 0);
    mCharacteristicAttribs = Attrib::Gen::livingworld_vehicle_characteristics(vehicleattribs.VehicleCharacteristic().GetCollectionKey(), 0);
    mDriverAttribs = Attrib::Gen::livingworld_vehicle_drivers(vehicleattribs.VehicleDriver().GetCollectionKey(), 0);
}

/**
  \brief Takes the vehicle off the road network.
*/
// 0x82B529A0
Vehicle::~Vehicle()
{
    RemoveFromRoadNetwork();
}

/**
  \brief Creates the vehicle collision in a living world collision memory block.
*/
// 0x82B35FB0
void Vehicle::CreateLivingWorldCollision()
{
    void *pBlock = TheSimulation::Get().GetLivingWorldManager().GetLWMemory().RequestBlock(LivingWorld::Memory::eMemStore_CollisionObjectData);
    LivingWorld::cLWVehicleCollision *pCollision = new (pBlock) LivingWorld::cLWVehicleCollision();
#line 147
    XCORE_ASSERT(pCollision != 0);
    SetLivingWorldCollision(pCollision);
}

/**
  \brief Reacts to a physics contact: a hard enough knock sets a parked vehicle's alarm off; a contact of
         the skater collision body marks that part as colliding and makes the vehicle stop when the contact
         is ahead of it.
  \param contactInfo  The contact.
  \return             Always true (the contact is taken).
*/
// 0x82B526B0
bool Vehicle::OnEntityCollision(const Physics::ContactInfo &contactInfo)
{
    Attrib::Gen::livingworld_entities vehicleattribs(GetEntityKey(), 0);

    if (mVehicleState.mIsParked)
    {
        if (rw::math::vpu::Magnitude(contactInfo.relativeVel) > mCharacteristicAttribs.AlarmSensitivity())
        {
            mParkingTimer = 0.0f;
            mVehicleState.mIsAlarming = true;
            mAlarmTimer = 0.0f;
        }
    }

    Entity *pOpposingEntity = contactInfo.pBodyOther != NULL ? contactInfo.pBodyOther->GetOwnerEntity() : NULL;
    const Physics::Body *pBodyThis = contactInfo.pBodyThis;
    LivingWorld::cLivingWorldCollision *pCollision = GetLivingWorldCollision();
    if (pBodyThis == pCollision->GetSkaterCollisionBody())
    {
        IActor *opposingActor = UCOM::QueryInterface<IActor>(pOpposingEntity);
#line 177
        XCORE_ASSERT(opposingActor != 0);
        pCollision->SetSkaterCollisionBodyPartColliding(contactInfo.tag, true);
        pCollision->SetCollidingWithSkater(true);

        // Stop for a skater the vehicle is driving into.
        if (rw::math::vpu::Dot(contactInfo.pos - GetTargetPosition(), GetVelocity()) > 0.0f)
        {
            mForceStopping = true;
        }
    }

    return true;
}

/**
  \brief The curve position after one update at the current speed (backwards while backing up).
  \param curvePos  The current curve position.
  \param dT        The update time.
*/
// 0x82B24708
float Vehicle::GetCurvePosUpdate(float curvePos, float dT) const
{
    const float direction = mVehicleState.mIsBackingUp ? -1.0f : 1.0f;
    return direction * GetSpeed() * dT + curvePos;
}

/**
  \brief The curve position of the front wheels for a chassis at curvePos: half a length ahead, closer
         near the curve's ends.
  \param curvePos  The chassis' curve position.
  \param curveLen  The curve's length.
*/
// 0x82B24758
float Vehicle::GetFrontWheelPos(float curvePos, float curveLen) const
{
    const float length = GetLength();
    if (curvePos < length * 0.5f)
    {
        return curvePos * 2.0f;
    }
    if (curveLen - curvePos < length)
    {
        return (curveLen - curvePos) * 0.5f + curvePos;
    }
    return length * 0.5f + curvePos;
}

/**
  \brief The curve position of the rear wheels for a chassis at curvePos: half a length behind, closer
         near the curve's ends.
  \param curvePos  The chassis' curve position.
  \param curveLen  The curve's length.
*/
// 0x82B24818
float Vehicle::GetRearWheelPos(float curvePos, float curveLen) const
{
    const float length = GetLength();
    if (curvePos < length)
    {
        return curvePos * 0.5f;
    }
    if (curveLen - curvePos < length)
    {
        return curvePos - (curveLen - curvePos) * 0.5f;
    }
    return curvePos - length * 0.5f;
}

/**
  \brief Updates the shapes pedestrians' nav rigs are checked against: four spheres along the vehicle's
         length, and the outline of its footprint (1.5 times its size, the front stretched by three
         seconds of velocity) as four lines with flat headings; optionally draws them.
*/
// 0x82B360A0
void Vehicle::UpdateVehicleNavRigValidator()
{
    const rw::math::vpu::Vector3 halfDimensions = GetLivingWorldCollision()->GetLivingWorldModel()->GetDimensions() * 0.5f;
    const rw::math::vpu::Vector3 heading = GetTargetHeading();
    const rw::math::vpu::Vector3 binormal = GetTargetBinormal();
    const rw::math::vpu::Vector3 position = GetTargetPosition();

    const rw::math::vpu::Vector3 halfLength = heading * halfDimensions.GetZ() * rw::math::vpu::VecFloat(1.5f);
    const rw::math::vpu::Vector3 halfWidth = binormal * halfDimensions.GetX() * rw::math::vpu::VecFloat(1.5f);
    const rw::math::vpu::Vector3 front = position + halfLength;
    const rw::math::vpu::Vector3 rear = position - halfLength;
    const rw::math::vpu::Vector3 vel = GetVelocity() * rw::math::vpu::VecFloat(3.0f);

    rw::math::vpu::Vector3 vehicleCorner[tVehicleNavRigValidator::eNumLines];
    vehicleCorner[0] = front + halfWidth + vel;
    vehicleCorner[1] = front - halfWidth + vel;
    vehicleCorner[2] = rear - halfWidth;
    vehicleCorner[3] = rear + halfWidth;

    mVehicleNavRigValidator.sphereRadii[0] = halfDimensions.GetX() + 0.08f;
    mVehicleNavRigValidator.sphereRadii[1] = halfDimensions.GetX() + 0.45f;
    mVehicleNavRigValidator.sphereRadii[2] = halfDimensions.GetX() + 0.45f;
    mVehicleNavRigValidator.sphereRadii[3] = halfDimensions.GetX() + 0.08f;

    const float halfLengthZ = halfDimensions.GetZ();
    mVehicleNavRigValidator.spherePos[0] = position + GetTargetHeading() * halfLengthZ * 0.7f;
    mVehicleNavRigValidator.spherePos[1] = position + GetTargetHeading() * halfLengthZ * 0.2f;
    mVehicleNavRigValidator.spherePos[2] = position - GetTargetHeading() * halfLengthZ * 0.2f;
    mVehicleNavRigValidator.spherePos[3] = position - GetTargetHeading() * halfLengthZ * 0.7f;

    if (kShowVehicleNavRigValidator)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
        debugOverlay.DrawLine3D(vehicleCorner[0], vehicleCorner[1], 1, xcore::tRGBA::kPurple, 5);
        debugOverlay.DrawLine3D(vehicleCorner[1], vehicleCorner[2], 1, xcore::tRGBA::kPurple, 5);
        debugOverlay.DrawLine3D(vehicleCorner[2], vehicleCorner[3], 1, xcore::tRGBA::kPurple, 5);
        debugOverlay.DrawLine3D(vehicleCorner[3], vehicleCorner[0], 1, xcore::tRGBA::kPurple, 5);
        debugOverlay.DrawCircle(mVehicleNavRigValidator.spherePos[0], mVehicleNavRigValidator.sphereRadii[0], 5, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 12);
        debugOverlay.DrawCircle(mVehicleNavRigValidator.spherePos[1], mVehicleNavRigValidator.sphereRadii[1], 5, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 12);
        debugOverlay.DrawCircle(mVehicleNavRigValidator.spherePos[2], mVehicleNavRigValidator.sphereRadii[2], 5, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 12);
        debugOverlay.DrawCircle(mVehicleNavRigValidator.spherePos[3], mVehicleNavRigValidator.sphereRadii[3], 5, xcore::tRGBA::kBlue, xcore::tRGBA::kTransparent, 12);
    }

    // Each line runs from its corner to the next one; its heading is flattened onto the ground.
    mVehicleNavRigValidator.lineStarts[0] = vehicleCorner[0];
    mVehicleNavRigValidator.lineStarts[1] = vehicleCorner[1];
    mVehicleNavRigValidator.lineStarts[2] = vehicleCorner[2];
    mVehicleNavRigValidator.lineStarts[3] = vehicleCorner[3];

    const rw::math::vpu::Vector3 line0 = vehicleCorner[1] - vehicleCorner[0];
    const rw::math::vpu::Vector3 line1 = vehicleCorner[2] - vehicleCorner[1];
    const rw::math::vpu::Vector3 line2 = vehicleCorner[3] - vehicleCorner[2];
    const rw::math::vpu::Vector3 line3 = vehicleCorner[0] - vehicleCorner[3];
    mVehicleNavRigValidator.lineHeadings[0] = Math::NormalizeXZ(line0);
    mVehicleNavRigValidator.lineHeadings[1] = Math::NormalizeXZ(line1);
    mVehicleNavRigValidator.lineHeadings[2] = Math::NormalizeXZ(line2);
    mVehicleNavRigValidator.lineHeadings[3] = Math::NormalizeXZ(line3);
    mVehicleNavRigValidator.lineMagnitudes[0] = rw::math::vpu::Magnitude(line0);
    mVehicleNavRigValidator.lineMagnitudes[1] = rw::math::vpu::Magnitude(line1);
    mVehicleNavRigValidator.lineMagnitudes[2] = rw::math::vpu::Magnitude(line2);
    mVehicleNavRigValidator.lineMagnitudes[3] = rw::math::vpu::Magnitude(line3);
}

/**
  \brief Switches one light on or off.
  \param light   The light bit.
  \param bState  Whether it is on.
*/
// 0x82B248D8
void Vehicle::SetLight(Vehicle::eLight light, bool bState)
{
    const unsigned char lightBit = static_cast<unsigned char>(light);
    if (bState)
    {
        mLightsStatus |= lightBit;
    }
    else
    {
        mLightsStatus &= ~lightBit;
    }
}

/**
  \brief Whether one light is on.
  \param light  The light bit.
*/
// 0x82B24918
bool Vehicle::GetLight(Vehicle::eLight light)
{
    return (mLightsStatus & light) != 0;
}

/**
  \brief Initialises the models, takes the wheel radius from the vehicle model (1 without one) and loads the
         state graph the entity attributes name.
  \param recipeID  The vehicle's recipe.
*/
// 0x82B36B88
void Vehicle::InitModels(assman::cAssetID recipeID)
{
    Attrib::Gen::livingworld_entities entityAttribs(GetEntityKey(), 0);
    ILivingEntity::InitModels(recipeID);
#line 354
    XCORE_ASSERT(this->GetLivingWorldCollision() != 0);

    const LivingWorld::LWVehicleModel *pVehicleModel = static_cast<const LivingWorld::LWVehicleModel *>(GetLivingWorldCollision()->GetLivingWorldModel());
    mWheelRadius = pVehicleModel != NULL ? static_cast<float>(pVehicleModel->GetWheelRadius()) : 1.0f;
    LoadAIGraph(entityAttribs.StateGraphFileName());
}

/**
  \brief Rolls the driver's speed limit attitude (at, below or over the limit, by the driver's
         frequencies), sets the minimum distances from the vehicle's length and the characteristic's
         factors, and picks a default acceleration between the characteristic's minimum and maximum.
*/
// 0x82B4B2B8
void Vehicle::UpdateAttributes()
{
    xcore::xvector<rw::math::vpu::VecFloat, 26, 0> speedLimitFrequencies;
    speedLimitFrequencies.push_back(rw::math::vpu::VecFloat(mDriverAttribs.WanderingAtLimitFrequency()));
    speedLimitFrequencies.push_back(rw::math::vpu::VecFloat(mDriverAttribs.WanderingBelowLimitFrequency()));
    speedLimitFrequencies.push_back(rw::math::vpu::VecFloat(mDriverAttribs.WanderingOverLimitFrequency()));

    switch (Math::DiscreteRandom(speedLimitFrequencies))
    {
    case 0:
        mSpeedLimitDelta = 0.0f;
        break;
    case 1:
        mSpeedLimitDelta = -mCharacteristicAttribs.UnderSpeedLimitPercentage();
        break;
    case 2:
        mSpeedLimitDelta = mCharacteristicAttribs.OverSpeedLimitPercentage();
        break;
    }

    mMinDistanceToIntersections = GetLength() * mCharacteristicAttribs.MinIntersectionDistanceFactor();
    mMinDistanceToFrontVehicles = GetLength() * mCharacteristicAttribs.MinVehicleDistanceFactor();
    mMinDistanceToFrontEntities = GetLength() * mCharacteristicAttribs.MinEntityDistanceFactor();
    mMinDistanceToParkingPos = GetLength() * mCharacteristicAttribs.MinParkingSpotDistanceFactor();

    // A random percentage (0 to 100) of the way from the minimum to the maximum acceleration.
    const float accelerationRange = mCharacteristicAttribs.MaxAcceleration() - mCharacteristicAttribs.MinAcceleration();
    mDefaultAcceleration = rw::math::vpu::VecFloat(mCharacteristicAttribs.MinAcceleration() + static_cast<float>(rw::math::Random() % 101) * accelerationRange * 0.01f);

    mMinLaneChangeDistanceFactor = mCharacteristicAttribs.MinLaneChangeDistanceFactor();
}

/**
  \brief Puts the vehicle on a road lane: it becomes the current RAIN item, the vehicle is registered on
         the lane of the road's super road, and the target transform is placed at once.
  \param roadID        The road.
  \param roadLane      The lane on the road.
  \param superRoadPos  The vehicle's position along the super road.
*/
// 0x82B36CE8
void Vehicle::AddToRoadNetwork(unsigned __int64 roadID, unsigned int roadLane, float superRoadPos)
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
    LivingWorld::RAIN::Road *pRoad = rainMan.GetRoad(roadID);

    mCurrentRAINItemType = pegasus::RIT_ROAD;
    mCurrentRAINItemID = roadID;
    // The road's start along its super road is its aggregate length minus its own length.
    mCurrentRAINItemPos = superRoadPos - (pRoad->GetAggregateLength() - pRoad->GetLength());
    mCurrentSpeedLimit = pRoad->GetSpeedLimit();
    mSuperRoadPos = superRoadPos;
    mRoadLane = roadLane;
    mSuperRoadID = pRoad->GetSuperRoadID();

#line 416
    XCORE_PRINT("Traffic", "Adding Vehicle: %d to SuperRoad: %I64x Lane: %d\n", static_cast<unsigned int>(GetID()), mSuperRoadID, roadLane);

    LivingWorld::RAIN::SuperRoad *pSuperRoad = rainMan.GetSuperRoad(mSuperRoadID);
    pSuperRoad->RegisterVehicleToLane(GetID(), mRoadLane, mSuperRoadPos, GetLengthSpan());

    UpdateTargetTransform(0.0f);
    mRegisteredToRoadNetwork = true;
}

/**
  \brief Takes the vehicle off the super road of a road.
  \param roadID  The road.
*/
// 0x82B3C708
void Vehicle::RemoveFromRoad(unsigned __int64 roadID)
{
    LivingWorld::RAIN::Road *pRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetRoad(roadID);
    if (pRoad != NULL)
    {
        RemoveFromSuperRoad(pRoad->GetSuperRoadID());
    }
}

/**
  \brief Unregisters the vehicle from its lane(s) of a super road (both lanes during a lane change, which
         is dropped) and from the super road's parking lane.
  \param superRoadID  The super road.
*/
// 0x82B36EC8
void Vehicle::RemoveFromSuperRoad(unsigned __int64 superRoadID)
{
    LivingWorld::RAIN::SuperRoad *pSuperRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetSuperRoad(superRoadID);

#line 442
    XCORE_PRINT("Traffic", "Removing Vehicle: %d from SuperRoad: %I64x Lane: %d\n", static_cast<unsigned int>(GetID()), superRoadID, mRoadLane);

    if (pSuperRoad != NULL)
    {
        if (mLaneChangePassage.IsInitialized())
        {
            pSuperRoad->UnregisterVehicleFromLane(GetID(), mLaneChangePassage.GetOriginLane(), GetLengthSpan());
            pSuperRoad->UnregisterVehicleFromLane(GetID(), mLaneChangePassage.GetDestLane(), GetLengthSpan());
            mLaneChangePassage.Deinit();
        }
        else
        {
            pSuperRoad->UnregisterVehicleFromLane(GetID(), mRoadLane, GetLengthSpan());
        }

        if (mRegisteredInParkingLane)
        {
            pSuperRoad->UnregisterVehicleFromParkingLane(GetID());
            mRegisteredInParkingLane = false;
        }

#line 462
        XCORE_PRINT("Traffic", "Vehicle: %d is removed from SuperRoad: %I64x Lane: %d\n", static_cast<unsigned int>(GetID()), superRoadID, mRoadLane);
    }
}

/**
  \brief Takes the vehicle out of the vehicle list of its passage through an intersection.
  \param intersectionID  The intersection.
*/
// 0x82B3DCC8
void Vehicle::RemoveFromIntersection(unsigned __int64 intersectionID)
{
    LivingWorld::RAIN::Intersection *pIntersection = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetIntersection(intersectionID);

#line 472
    XCORE_PRINT("Traffic", "Removing Vehicle: %d from Intersection: %I64x Passage: %d\n", static_cast<unsigned int>(GetID()), intersectionID, mIntersectionPassageIndex);

    if (pIntersection != NULL)
    {
        if (mIntersectionPassageIndex >= 0 && mIntersectionPassageIndex < pIntersection->GetNumPassages())
        {
            LivingWorld::RAIN::Passage *pPassage = &pIntersection->GetPassage(mIntersectionPassageIndex);
            if (pPassage != NULL)
            {
                eastl::fixed_list<unsigned int, 16, false, eastl::allocator> &vehicleList = pPassage->GetVehicleList();
                eastl::fixed_list<unsigned int, 16, false, eastl::allocator>::iterator it = eastl::find(vehicleList.begin(), vehicleList.end(), static_cast<unsigned int>(GetID()));
                if (it != vehicleList.end())
                {
                    vehicleList.erase(it);
#line 486
                    XCORE_PRINT("Traffic", "Vehicle: %d is removed from Intersection: %I64x Passage: %d\n", static_cast<unsigned int>(GetID()), intersectionID, mIntersectionPassageIndex);
                }
            }
        }
    }
}

/**
  \brief Takes the vehicle off the road network: its super road, its intersection and its current RAIN
         item, then resets the road network state.
*/
// 0x82B3DF00
void Vehicle::RemoveFromRoadNetwork()
{
    if (mRegisteredToRoadNetwork)
    {
        RemoveFromSuperRoad(mSuperRoadID);
        RemoveFromIntersection(mIntersectionID);

        if (mCurrentRAINItemType == pegasus::RIT_ROAD)
        {
#line 502
            XCORE_PRINT("Traffic", "Removing Vehicle: %d from Current Road: %I64x Lane: %d\n", static_cast<unsigned int>(GetID()), mCurrentRAINItemID, mRoadLane);
            RemoveFromRoad(mCurrentRAINItemID);
        }
        else if (mCurrentRAINItemType == pegasus::RIT_INTERSECTION)
        {
#line 507
            XCORE_PRINT("Traffic", "Removing Vehicle: %d from Current Intersection: %I64x Passage: %d\n", static_cast<unsigned int>(GetID()), mCurrentRAINItemID, mIntersectionPassageIndex);
            RemoveFromIntersection(mCurrentRAINItemID);
        }

        if (kTrafficVehicleRemovalDebugTests)
        {
            TheSimulation::Get().GetLivingWorldManager().GetRAINMan().Debug_CheckThatVehicleDoesNotExists(GetID());
        }

        mCurrentRAINItemPos = -1.0f;
        mCurrentRAINItemType = pegasus::RIT_NUMRITS;
        mCurrentSpeedLimit = 0.0f;
        mSuperRoadPos = -1.0f;
        mHorizontalRoadPos = -1.0f;
        mCurrentRAINItemID = 0;
        mSuperRoadID = 0;
        mIntersectionID = 0;
        mIntersectionPassageIndex = -1;
        mRegisteredInIntersection = false;
        mRegisteredToRoadNetwork = false;
    }
}

/**
  \brief Vehicles keep their state across a reload.
*/
// 0x82B24938
void Vehicle::Reload()
{
}

/**
  \brief Before the state graph update: makes the driving decisions (behaviours only when forced, until
         one is made), checks the vision area and updates the horn and the lights; optionally draws the
         front of the vehicle (blue inside an intersection, red outside) and its intersection stopping
         distance.
  \param dT  The update time.
*/
// 0x82B3C7D0
void Vehicle::PreStateGraphUpdate(const float dT)
{
    ILivingEntity::PreStateGraphUpdate(dT);

    MakeNewActionDecision();
    if (mForceNewBehaviours)
    {
        mForceNewBehaviours = !MakeNewBehaviourDecision();
    }

    CheckEntitiesAgainstVision(dT);
    UpdateHornState(dT);
    UpdateLights(dT);

    if (kTrafficDrawPreStateUpdateTests)
    {
        Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

        const xcore::tRGBA frontColor = mRegisteredInIntersection ? xcore::tRGBA(0.0f, 0.0f, 1.0f, 1.0f) : xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f);
        debugOverlay.DrawSphere(GetTargetPosition() + GetTargetHeading() * (GetLength() * 0.5f) + rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f), GetHeight(), rw::math::vpu::VecFloat(0.0f)),
                                0.5f, frontColor, frontColor, 1);

        // From the front of the vehicle (raised a little) out to the intersection stopping distance.
        const xcore::tRGBA distanceColor(1.0f, 0.0f, 1.0f, 1.0f);
        debugOverlay.DrawLine3D(GetTargetPosition() + GetTargetHeading() * (GetLength() * 0.5f) + rw::math::vpu::GetVector3_YAxis() * 0.1f,
                                GetTargetPosition() + GetTargetHeading() * (GetLength() * 0.5f) + rw::math::vpu::GetVector3_YAxis() * 0.1f +
                                    GetTargetHeading() * mMinDistanceToIntersections,
                                2, distanceColor, 1);
    }
}

/**
  \brief Updates the AI graph's state graph.
  \param dT  The frame time.
*/
// 0x82B24940
void Vehicle::UpdateState(const float dT)
{
    if (GetAIGraph() != NULL)
    {
        GetAIGraph()->GetHierarchicalController()->Update(dT);
    }
}

/**
  \brief Adds the vehicle's three ground line tests to the batch (high fidelity vehicles with a model
         only): vertical segments 2 m above and below the front left, front right and rear right wheels.
  \param batchEntry             The batch.
  \param batchIdx               The next free batch entry; advanced past the added tests.
  \param eMaxLineTestBatchSize  The batch size.
*/
// 0x82B2BCC8
void Vehicle::AddGroundTestsToBatch(LivingWorld::tVehicleLineTestBatchEntry *batchEntry, unsigned int &batchIdx, unsigned int eMaxLineTestBatchSize)
{
#line 597
    XCORE_ASSERT(this->GetLivingWorldCollision() != 0);

    const LivingWorld::LWModel *pModel = GetLivingWorldCollision()->GetLivingWorldModel();
    if (pModel != NULL && GetLOSimType() == LivingWorld::eLOSimType_HiFI)
    {
        const rw::math::vpu::VecFloat half(0.5f);
        const rw::math::vpu::Vector3 halfDimensions = pModel->GetDimensions() * half;

        const rw::math::vpu::Vector3 position = GetTargetPosition();
        const rw::math::vpu::Vector3 halfWidth = GetTargetBinormal() * halfDimensions.GetX();
        const rw::math::vpu::Vector3 testOffset = rw::math::vpu::GetVector3_YAxis() * rw::math::vpu::VecFloat(2.0f);
        // The wheels sit half way between the centre and the ends of the vehicle.
        const rw::math::vpu::Vector3 wheelOffset = GetTargetHeading() * half * halfDimensions.GetZ();
        const rw::math::vpu::Vector3 frontWheels = position + wheelOffset;
        const rw::math::vpu::Vector3 rearWheels = position - wheelOffset;
        const rw::math::vpu::Vector3 frontLeftWheel = frontWheels + halfWidth;
        const rw::math::vpu::Vector3 rearRightWheel = rearWheels - halfWidth;
        const rw::math::vpu::Vector3 frontRightWheel = frontWheels - halfWidth;

        batchEntry[batchIdx].start = frontLeftWheel + testOffset;
        batchEntry[batchIdx].end = frontLeftWheel - testOffset;
        batchEntry[batchIdx].pVehicle = this;
        ++batchIdx;

        batchEntry[batchIdx].start = frontRightWheel + testOffset;
        batchEntry[batchIdx].end = frontRightWheel - testOffset;
        batchEntry[batchIdx].pVehicle = this;
        ++batchIdx;

        batchEntry[batchIdx].start = rearRightWheel + testOffset;
        batchEntry[batchIdx].end = rearRightWheel - testOffset;
        batchEntry[batchIdx].pVehicle = this;
        ++batchIdx;
    }
}

/**
  \brief Fits the target transform to the ground the three line tests of AddGroundTestsToBatch hit:
         heading from the rear right to the front right wheel, normal across the front wheels, position
         between the front left and rear right wheels. Nothing changes unless all three hit.
  \param pGroundProjections  The front left, front right and rear right test results (NULL: no result).
*/
// 0x82B2BF30
void Vehicle::ReceiveGroundTestsFromBatch(const rw::collision::VolumeLineSegIntersectResult *pGroundProjections[])
{
    const bool frontLeftHit = pGroundProjections[0] != NULL && pGroundProjections[0]->lineParam != 0.0f;
    const bool frontRightHit = pGroundProjections[1] != NULL && pGroundProjections[1]->lineParam != 0.0f;
    const bool rearRightHit = pGroundProjections[2] != NULL && pGroundProjections[2]->lineParam != 0.0f;

    if (frontLeftHit && frontRightHit && rearRightHit)
    {
        const rw::math::vpu::Vector3 frontRightPos = pGroundProjections[1]->position;
        const rw::math::vpu::Vector3 rearRightPos = pGroundProjections[2]->position;
        const rw::math::vpu::Vector3 frontLeftPos = pGroundProjections[0]->position;

        SetTargetHeading(frontRightPos - rearRightPos);
        SetTargetNormal(rw::math::vpu::Cross(frontRightPos - frontLeftPos, GetTargetHeading()));
        SetTargetBinormal(rw::math::vpu::Cross(GetTargetNormal(), GetTargetHeading()));
        SetTargetPosition((frontLeftPos + rearRightPos) * rw::math::vpu::VecFloat(0.5f));
    }
}

/**
  \brief Turns the wheels: they spin by the distance driven over their radius (backwards when backing up;
         not while skidding), and their turn angle is the signed angle from the chassis heading to the
         target wheel heading.
  \param dT  The update time.
*/
// 0x82B2C1B0
void Vehicle::UpdateWheelAdjustments(const float dT)
{
    if (!GetSkidding())
    {
        float wheelSpin = rw::math::vpu::Magnitude(GetVelocity() * dT) / mWheelRadius;
        if (GetBackingUp())
        {
            wheelSpin = -wheelSpin;
        }

        // Keep the spin angle in [0, 2 pi).
        const float spinAngle = wheelSpin + mWheelSpinAngle;
        const float spinAngleUp = spinAngle + rw::math::fpu::TWO_PI;
        const float spinAngleDown = spinAngle - rw::math::fpu::TWO_PI;
        mWheelSpinAngle = Math::Fsel(spinAngleDown, spinAngleDown, Math::Fsel(spinAngle, spinAngle, spinAngleUp));
    }

    const rw::math::vpu::Vector3 wheelHeadingCross = rw::math::vpu::Cross(GetTargetHeading(), mTargetWheelHeading);
    const rw::math::vpu::VecFloat wheelHeadingDiffAng = rw::math::vpu::ACos(rw::math::vpu::Clamp(rw::math::vpu::Dot(GetTargetHeading(), mTargetWheelHeading),
                                                                                                  rw::math::vpu::VecFloat(-1.0f), rw::math::vpu::VecFloat(1.0f)));
    // The cross product's y gives the side the wheels turn to.
    mWheelTurnAngle = Math::Fsel(wheelHeadingCross.GetY(), wheelHeadingDiffAng, -wheelHeadingDiffAng);
}

/**
  \brief Moves the vehicle along its current RAIN item: along a lane change curve (mapped onto the super
         road), or along the road or intersection passage, entering the next item past its end (the
         intersection at a road's end, the road at a passage's end) or the previous road when backing up
         past its start. A vehicle whose item cannot be found asks to be culled. Then keeps the super road
         position up to date, and makes the first vehicle of a lane update explicitly near the intersection.
  \param dT  The update time.
*/
// 0x82B3E0F8
void Vehicle::UpdateTargetRAINInfo(const float dT)
{
#line 751
    PROFILE_FUNCTION();

#line 753
    XCORE_ASSERT(this->GetLivingWorldCollision() != 0);
    if (GetLivingWorldCollision()->IsColliding())
    {
        return;
    }

    // The RAIN items' debug drawing can be limited to one vehicle.
    bool drawRAINData = true;
    if (kDrawRAINDataBasedOnID)
    {
        drawRAINData = kDrawRAINDataOfID == static_cast<int>(GetID().ID);
    }

    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
    LivingWorld::RAIN::Road *pRoad = NULL;
    LivingWorld::RAIN::Intersection *pIntersection = NULL;
    pegasus::eRAINItemType newItemType = pegasus::RIT_NUMRITS;
    unsigned __int64 newItemID = 0;
    rw::math::vpu::VecFloat currentRAINItemLength(0.0f);
    rw::math::vpu::VecFloat newItemPos(GetCurvePosUpdate(mCurrentRAINItemPos, dT));

    if (mCurrentRAINItemType == pegasus::RIT_ROAD)
    {
        pRoad = rainMan.GetRoad(mCurrentRAINItemID);
        if (pRoad == NULL)
        {
            RequestExplicitCull();
            return;
        }
        currentRAINItemLength = pRoad->GetLength();
    }
    else if (mCurrentRAINItemType == pegasus::RIT_INTERSECTION && mIntersectionPassageIndex >= 0)
    {
        pIntersection = rainMan.GetIntersection(mCurrentRAINItemID);
        if (pIntersection == NULL)
        {
            RequestExplicitCull();
            return;
        }
        currentRAINItemLength = pIntersection->GetPassage(mIntersectionPassageIndex).GetCurve().GetLength();
    }
    else
    {
        RequestExplicitCull();
        return;
    }

    if (drawRAINData)
    {
        if (pRoad != NULL)
        {
            pRoad->Update(dT);
        }
        else if (pIntersection != NULL)
        {
            pIntersection->Update(dT);
        }
    }

    if (pRoad != NULL && mLaneChangePassage.IsValid())
    {
        // Changing lane: the position on the lane change curve maps linearly onto the super road between
        // the passage's start and end.
        const rw::math::vpu::VecFloat roadStartPos(pRoad->GetAggregateLength() - pRoad->GetLength());
        const rw::math::vpu::VecFloat newLaneChangePos(GetCurvePosUpdate(mLaneChangePassagePos, dT));
        const rw::math::vpu::VecFloat newSuperRoadPos = rw::math::vpu::Lerp(mLaneChangePassage.GetParamStartPos(), mLaneChangePassage.GetParamEndPos(),
                                                                             newLaneChangePos / mLaneChangePassage.GetCurve().GetLength());
        if (newSuperRoadPos > pRoad->GetAggregateLength())
        {
            // Onto the next road of the super road.
            LivingWorld::RAIN::SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pRoad->GetSuperRoadID());
            LivingWorld::RAIN::Road *pNextRoad = pSuperRoad->FindRoadFromDistance(newSuperRoadPos);
#line 839
            XCORE_ASSERT_MSG(pSuperRoad->GetLength() > newSuperRoadPos, "Vehicle cannot enter the intersection while still changing lane!\n");
            if (pNextRoad == NULL)
            {
                RequestExplicitCull();
                return;
            }
            mCurrentRAINItemType = pegasus::RIT_ROAD;
            mCurrentRAINItemID = pNextRoad->GetID();
            mCurrentRAINItemPos = newSuperRoadPos - rw::math::vpu::VecFloat(pNextRoad->GetAggregateLength() - pNextRoad->GetLength());
        }
        else
        {
            mCurrentRAINItemPos = newSuperRoadPos - roadStartPos;
        }

        mLaneChangePassagePos = newLaneChangePos;
        if (mLaneChangePassagePos >= mLaneChangePassage.GetCurve().GetLength())
        {
            // The lane change is complete.
            mRoadLane = mLaneChangePassage.GetDestLane();
            SetExplicitUpdateNextFrame(true);
            mLaneChangePassage.SetValid(false);
        }
    }
    else if (newItemPos > currentRAINItemLength)
    {
        // Past the end of the item: onto the item at its end.
        newItemPos = newItemPos - currentRAINItemLength;
        if (pRoad != NULL)
        {
            newItemType = pRoad->GetDestPin().GetItemType();
            newItemID = pRoad->GetDestPin().GetItemID();
            if (newItemType == pegasus::RIT_INTERSECTION)
            {
                LivingWorld::RAIN::Intersection *pNextIntersection = rainMan.GetIntersection(newItemID);
                if (pNextIntersection == NULL || mIntersectionPassageIndex < 0)
                {
                    RequestExplicitCull();
                    return;
                }
                LivingWorld::RAIN::Passage &passage = pNextIntersection->GetPassage(mIntersectionPassageIndex);
                LivingWorld::RAIN::SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pRoad->GetSuperRoadID());
#line 892
                XCORE_ASSERT_MSG(mRegisteredInIntersection, "Vehicle should be registered into the intersection to put it into the intersection!\n");
                if (!mRegisteredInIntersection)
                {
#line 895
                    XCORE_PRINT("Traffic", "Vehicle: %d on Road: %I64x SuperRoad: %I64x should be registered into the intersection: %I64x to put it in\n", static_cast<unsigned int>(GetID()), pRoad->GetID(), pSuperRoad->GetID(), pNextIntersection->GetID());
                }
                // Leaving the road: off its super road lane.
                pSuperRoad->UnregisterVehicleFromLane(GetID(), passage.GetOriginLane(), GetLengthSpan());
                mSuperRoadPos = -1.0f;
            }
            else if (newItemType == pegasus::RIT_ROAD)
            {
                if (rainMan.GetRoad(newItemID) == NULL)
                {
                    RequestExplicitCull();
                    return;
                }
            }
        }
        else if (pIntersection != NULL)
        {
            LivingWorld::RAIN::Passage &passage = pIntersection->GetPassage(mIntersectionPassageIndex);
            newItemType = pIntersection->GetOutgoingPin(passage.GetDestPinIndex()).GetItemType();
            newItemID = pIntersection->GetOutgoingPin(passage.GetDestPinIndex()).GetItemID();
            if (newItemType == pegasus::RIT_ROAD)
            {
                LivingWorld::RAIN::Road *pNextRoad = rainMan.GetRoad(newItemID);
                if (pNextRoad == NULL)
                {
                    RequestExplicitCull();
                    return;
                }
                LivingWorld::RAIN::SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pNextRoad->GetSuperRoadID());
#line 931
                XCORE_ASSERT_MSG(mRegisteredInIntersection, "Vehicle should be registered into the intersection to put it back to the road!\n");
                if (!mRegisteredInIntersection)
                {
#line 934
                    XCORE_PRINT("Traffic", "Vehicle: %d should be registered into the intersection: %I64x to put it back to Road: %I64x SuperRoad: %I64x\n", static_cast<unsigned int>(GetID()), pIntersection->GetID(), pNextRoad->GetID(), pSuperRoad->GetID());
                }
                // Back onto a road: onto the destination lane of its super road.
                mSuperRoadPos = rw::math::vpu::VecFloat(pNextRoad->GetAggregateLength() - pNextRoad->GetLength()) + newItemPos;
                mRoadLane = passage.GetDestLane();
                pSuperRoad->RegisterVehicleToLane(GetID(), mRoadLane, mSuperRoadPos, GetLengthSpan());
            }
        }

        if (newItemType == pegasus::RIT_NUMRITS)
        {
            RequestExplicitCull();
            return;
        }
        mCurrentRAINItemPos = newItemPos;
        mCurrentRAINItemType = newItemType;
        mCurrentRAINItemID = newItemID;
        SetExplicitUpdateNextFrame(true);
    }
    else if (newItemPos < 0.0f)
    {
        // Backed up past the start of a road: onto the road before it.
        if (pRoad != NULL)
        {
            newItemType = pRoad->GetOriginPin().GetItemType();
            newItemID = pRoad->GetOriginPin().GetItemID();
            if (newItemType == pegasus::RIT_ROAD)
            {
                LivingWorld::RAIN::Road *pPreviousRoad = rainMan.GetRoad(newItemID);
                if (pPreviousRoad != NULL)
                {
                    newItemPos = newItemPos + pPreviousRoad->GetLength();
                }
            }
        }

        if (newItemType == pegasus::RIT_NUMRITS)
        {
            RequestExplicitCull();
            return;
        }
        mCurrentRAINItemPos = newItemPos;
        mCurrentRAINItemType = newItemType;
        mCurrentRAINItemID = newItemID;
        SetExplicitUpdateNextFrame(true);
    }
    else
    {
        mCurrentRAINItemPos = newItemPos;
    }

    if (mCurrentRAINItemType == pegasus::RIT_ROAD)
    {
        LivingWorld::RAIN::Road *pCurrentRoad = rainMan.GetRoad(mCurrentRAINItemID);
        if (pCurrentRoad != NULL)
        {
            mSuperRoadPos = rw::math::vpu::VecFloat(pCurrentRoad->GetAggregateLength() - pCurrentRoad->GetLength()) + mCurrentRAINItemPos;
            if (!mRegisteredInIntersection)
            {
                // The first vehicle of its lane updates explicitly once its front comes within a second's
                // drive of the intersection stopping distance.
                LivingWorld::RAIN::SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pCurrentRoad->GetSuperRoadID());
                if (pSuperRoad->GetLastVehicleInLane(mRoadLane) == GetID())
                {
                    if (rw::math::vpu::VecFloat(static_cast<float>(GetLength() * 0.5f) + mSuperRoadPos) + GetSpeed() >=
                        pSuperRoad->GetLength() - mMinDistanceToIntersections)
                    {
                        SetExplicitUpdateNextFrame(true);
                    }
                }
            }
        }
    }
}

/**
  \brief Places the front and rear wheels on a lane of a super road, for a chassis at chassisSuperRoadPos.
         A wheel position beyond the super road's roads takes the default transform's position and heading.
  \param pSuperRoad           The super road.
  \param defaultTransform     The transform for wheels off the super road.
  \param chassisSuperRoadPos  The chassis' position along the super road.
  \param lane                 The lane.
  \param wheelTransformInfo   Receives the wheel positions and headings.
*/
// 0x82B249D8
void Vehicle::FillOnSuperRoadWheelTransformInfo(LivingWorld::RAIN::SuperRoad *pSuperRoad, const rw::math::vpu::Matrix44Affine &defaultTransform, float chassisSuperRoadPos, unsigned int lane, Vehicle::tWheelTransformInfo &wheelTransformInfo)
{
#line 1019
    XCORE_ASSERT(pSuperRoad != 0);

    const rw::math::vpu::VecFloat frontWheelSuperRoadPos(GetFrontWheelPos(chassisSuperRoadPos, pSuperRoad->GetLength()));
    const rw::math::vpu::VecFloat rearWheelSuperRoadPos(GetRearWheelPos(chassisSuperRoadPos, pSuperRoad->GetLength()));
    LivingWorld::RAIN::Road *pFrontWheelRoad = pSuperRoad->FindRoadFromDistance(frontWheelSuperRoadPos);
    LivingWorld::RAIN::Road *pRearWheelRoad = pSuperRoad->FindRoadFromDistance(rearWheelSuperRoadPos);

    if (pFrontWheelRoad != NULL)
    {
        // The road's start along its super road is its aggregate length minus its own length.
        const rw::math::vpu::VecFloat frontWheelRAINItemPos = frontWheelSuperRoadPos - (pFrontWheelRoad->GetAggregateLength() - pFrontWheelRoad->GetLength());
        wheelTransformInfo.mFrontWheelPos = pFrontWheelRoad->EvaluatePosition(frontWheelRAINItemPos, lane, mOffsetFromLane);
        wheelTransformInfo.mFrontWheelHeading = pFrontWheelRoad->EvaluateTangent(frontWheelRAINItemPos, lane, mOffsetFromLane);
    }
    else
    {
        wheelTransformInfo.mFrontWheelPos = defaultTransform.wAxis;
        wheelTransformInfo.mFrontWheelHeading = defaultTransform.zAxis;
    }

    if (pRearWheelRoad != NULL)
    {
        const rw::math::vpu::VecFloat rearWheelRAINItemPos = rearWheelSuperRoadPos - (pRearWheelRoad->GetAggregateLength() - pRearWheelRoad->GetLength());
        wheelTransformInfo.mRearWheelPos = pRearWheelRoad->EvaluatePosition(rearWheelRAINItemPos, lane, mOffsetFromLane);
        wheelTransformInfo.mRearWheelHeading = pRearWheelRoad->EvaluateTangent(rearWheelRAINItemPos, lane, mOffsetFromLane);
    }
    else
    {
        wheelTransformInfo.mRearWheelPos = defaultTransform.wAxis;
        wheelTransformInfo.mRearWheelHeading = defaultTransform.zAxis;
    }
}

/**
  \brief Places the front and rear wheels on a dynamic curve (a lane change), for a chassis at
         chassisCurvePos along it.
  \param pCurve              The curve.
  \param chassisCurvePos     The chassis' arc length position on the curve.
  \param wheelTransformInfo  Receives the wheel positions and headings.
*/
// 0x82B24C90
void Vehicle::FillOnDynCurveWheelTransformInfo(const LivingWorld::RAIN::DynCurve *pCurve, float chassisCurvePos, Vehicle::tWheelTransformInfo &wheelTransformInfo)
{
#line 1056
    XCORE_ASSERT(pCurve != 0);

    const rw::math::vpu::VecFloat passageCurveLength = pCurve->GetLength();
    const rw::math::vpu::VecFloat frontWheelCurvePos(GetFrontWheelPos(chassisCurvePos, passageCurveLength));
    const rw::math::vpu::VecFloat rearWheelCurvePos(GetRearWheelPos(chassisCurvePos, passageCurveLength));
    rw::math::vpu::VecFloat wheelParam(0.0f);

    wheelParam = pCurve->CalculateParamFromArcLength(frontWheelCurvePos);
    wheelTransformInfo.mFrontWheelPos = pCurve->CalculatePointFromParam(wheelParam);
    wheelTransformInfo.mFrontWheelHeading = pCurve->CalculateTangentFromParam(wheelParam);

    wheelParam = pCurve->CalculateParamFromArcLength(rearWheelCurvePos);
    wheelTransformInfo.mRearWheelPos = pCurve->CalculatePointFromParam(wheelParam);
    wheelTransformInfo.mRearWheelHeading = pCurve->CalculateTangentFromParam(wheelParam);
}

/**
  \brief Places the front and rear wheels on an intersection passage's curve, for a chassis at
         chassisCurvePos along it.
  \param pCurve              The curve.
  \param chassisCurvePos     The chassis' arc length position on the curve.
  \param wheelTransformInfo  Receives the wheel positions and headings.
*/
// 0x82B24E80
void Vehicle::FillOnCurveWheelTransformInfo(const LivingWorld::RAIN::Curve *pCurve, float chassisCurvePos, Vehicle::tWheelTransformInfo &wheelTransformInfo)
{
#line 1077
    XCORE_ASSERT(pCurve != 0);

    const rw::math::vpu::VecFloat passageCurveLength(pCurve->GetLength());
    const rw::math::vpu::VecFloat frontWheelCurvePos(GetFrontWheelPos(chassisCurvePos, passageCurveLength));
    const rw::math::vpu::VecFloat rearWheelCurvePos(GetRearWheelPos(chassisCurvePos, passageCurveLength));
    rw::math::vpu::VecFloat wheelParam(0.0f);

    wheelParam = pCurve->CalculateParamFromArcLength(frontWheelCurvePos);
    wheelTransformInfo.mFrontWheelPos = pCurve->CalculatePointFromParam(wheelParam);
    wheelTransformInfo.mFrontWheelHeading = pCurve->CalculateTangentFromParam(wheelParam);

    wheelParam = pCurve->CalculateParamFromArcLength(rearWheelCurvePos);
    wheelTransformInfo.mRearWheelPos = pCurve->CalculatePointFromParam(wheelParam);
    wheelTransformInfo.mRearWheelHeading = pCurve->CalculateTangentFromParam(wheelParam);
}

/**
  \brief Moves the target transform along the current road lane and places the wheels on the super
         road; adds the distance moved to the action decision mileage.
  \param dT                  The update time.
  \param wheelTransformInfo  Receives the wheel positions and headings.
  \param pRoad               The current road.
*/
// 0x82B370F8
void Vehicle::UpdateOnFollowLaneTargetTransform(const float dT, Vehicle::tWheelTransformInfo &wheelTransformInfo, LivingWorld::RAIN::Road *pRoad)
{
    LivingWorld::RAIN::SuperRoad *pSuperRoad = TheSimulation::Get().GetLivingWorldManager().GetRAINMan().GetSuperRoad(pRoad->GetSuperRoadID());
    const rw::math::vpu::Vector3 previousPosition = GetTargetPosition();
    const rw::math::vpu::VecFloat chassisSuperRoadPos(mSuperRoadPos);

    SetTargetTransform(pRoad->EvaluateTransform(mCurrentRAINItemPos, mRoadLane, mOffsetFromLane));
    FillOnSuperRoadWheelTransformInfo(pSuperRoad, GetTargetTransform(), chassisSuperRoadPos, mRoadLane, wheelTransformInfo);

    mActionDecisionMileage = rw::math::vpu::VecFloat(mActionDecisionMileage + rw::math::vpu::Magnitude(GetTargetPosition() - previousPosition));
}

/**
  \brief Moves the target transform along the lane change curve (upright on the destination lane's road
         normal) and places the wheels on the curve; optionally updates the curve's debug drawing.
  \param dT                  The update time.
  \param wheelTransformInfo  Receives the wheel positions and headings.
  \param pRoad               The current road.
*/
// 0x82B3EDD8
void Vehicle::UpdateOnLaneChangeTargetTransform(const float dT, Vehicle::tWheelTransformInfo &wheelTransformInfo, LivingWorld::RAIN::Road *pRoad)
{
#line 1127
    PROFILE_FUNCTION();

    const rw::math::vpu::VecFloat chasssisCurvePos(mLaneChangePassagePos);
    {
#line 1135
        PROFILE_SCOPE(ChassisTransform);
        const LivingWorld::RAIN::DynCurve &curve = mLaneChangePassage.GetCurve();
        const rw::math::vpu::VecFloat onCurveParam = curve.CalculateParamFromArcLength(chasssisCurvePos);
        const rw::math::vpu::Vector3 onCurvePoint = curve.CalculatePointFromParam(onCurveParam);
        const rw::math::vpu::Vector3 onCurveTangent = curve.CalculateTangentFromParam(onCurveParam);
        const rw::math::vpu::Vector3 onCurveNormal = pRoad->EvaluateNormal(mCurrentRAINItemPos, mLaneChangePassage.GetDestLane(), mOffsetFromLane);
        const rw::math::vpu::Matrix44Affine transform = Math::Matrix44AffineFromLookAtUpEyePos(onCurvePoint + onCurveTangent, onCurveNormal, onCurvePoint);
        SetTargetTransform(transform);
    }
    {
#line 1149
        PROFILE_SCOPE(LaneChangeWheelTransform);
        FillOnDynCurveWheelTransformInfo(&mLaneChangePassage.GetCurve(), chasssisCurvePos, wheelTransformInfo);
    }

    if (kTrafficDrawLaneChangeCurve)
    {
        mLaneChangePassage.Update(dT);
    }
}

/**
  \brief Moves the target transform along the curve of the vehicle's passage through an intersection
         (upright on the normal of the intersection's inner quad) and places the wheels on the curve.
  \param dT                  The update time.
  \param wheelTransformInfo  Receives the wheel positions and headings.
  \param pIntersection       The current intersection.
*/
// 0x82B3EFE0
void Vehicle::UpdateOnIntersectionTargetTransform(const float dT, Vehicle::tWheelTransformInfo &wheelTransformInfo, LivingWorld::RAIN::Intersection *pIntersection)
{
#line 1164
    PROFILE_FUNCTION();

    LivingWorld::RAIN::Passage &passage = pIntersection->GetPassage(mIntersectionPassageIndex);
    const rw::math::vpu::VecFloat chasssisCurvePos(mCurrentRAINItemPos);
    {
#line 1172
        PROFILE_SCOPE(IntersectionChassisTransform);
        const LivingWorld::RAIN::Curve &curve = passage.GetCurve();
        const rw::math::vpu::VecFloat onCurveParam = curve.CalculateParamFromArcLength(chasssisCurvePos);
        const rw::math::vpu::Vector3 onCurvePoint = curve.CalculatePointFromParam(onCurveParam);
        const rw::math::vpu::Vector3 onCurveTangent = curve.CalculateTangentFromParam(onCurveParam);
        // The normal of the intersection's inner quad, from its diagonals.
        const rw::math::vpu::Vector3 onCurveNormal = rw::math::vpu::Cross(pIntersection->GetInnerCornerPos(3) - pIntersection->GetInnerCornerPos(1),
                                                                          pIntersection->GetInnerCornerPos(2) - pIntersection->GetInnerCornerPos(0));
        const rw::math::vpu::Matrix44Affine transform = Math::Matrix44AffineFromLookAtUpEyePos(onCurvePoint + onCurveTangent, onCurveNormal, onCurvePoint);
        SetTargetTransform(transform);
    }
    {
#line 1187
        PROFILE_SCOPE(IntersectionWheelTransform);
        FillOnCurveWheelTransformInfo(&passage.GetCurve(), chasssisCurvePos, wheelTransformInfo);
    }
}

/**
  \brief The transform turned to the wheels (when kAdjustHeadingBasedOnWheels is on): heading from the
         rear wheels to the chassis position, binormal across it.
  \param wheelTransformInfo  The wheel positions and headings.
  \param transform           The chassis transform.
  \param newTransform        Receives the adjusted transform.
  \param wheelHeading        Receives the wheel heading: the front wheels' heading, or the chassis heading
                             when the front wheels are more than 0.1 away from the chassis position.
*/
// 0x82B25080
void Vehicle::GetWheelAdjustedTransform(const Vehicle::tWheelTransformInfo &wheelTransformInfo, const rw::math::vpu::Matrix44Affine &transform, rw::math::vpu::Matrix44Affine &newTransform, rw::math::vpu::Vector3 &wheelHeading)
{
    newTransform = transform;
    wheelHeading = wheelTransformInfo.mFrontWheelHeading;

    if (kAdjustHeadingBasedOnWheels)
    {
        if (rw::math::vpu::Magnitude(wheelTransformInfo.mFrontWheelPos - transform.wAxis) > 0.1f)
        {
            wheelHeading = transform.zAxis;
        }

        if (rw::math::vpu::Magnitude(transform.wAxis - wheelTransformInfo.mRearWheelPos) > 0.1f)
        {
            newTransform.zAxis = rw::math::vpu::Normalize(transform.wAxis - wheelTransformInfo.mRearWheelPos);
        }
        newTransform.xAxis = rw::math::vpu::Normalize(rw::math::vpu::Cross(transform.yAxis, newTransform.zAxis));
    }
}

/**
  \brief Sets up the lane change curve on a super road: from the wheel adjusted transform at the passage's
         start on the origin lane to the one at its end on the destination lane, with tangents scaled by
         the passage length and the RAIN attributes' tangent factor; then parameterizes it by arc length.
  \param pSuperRoad         The super road.
  \param laneChangePassage  The lane change passage (start and end positions and lanes set).
*/
// 0x82B37300
void Vehicle::FillLaneChangePassageCurveParams(LivingWorld::RAIN::SuperRoad *pSuperRoad, LivingWorld::RAIN::DynPassage &laneChangePassage)
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    const rw::math::vpu::Matrix44Affine startTransform = pSuperRoad->EvaluateRoadPointTransform(laneChangePassage.GetParamStartPos(), laneChangePassage.GetOriginLane(), mOffsetFromLane);
    const rw::math::vpu::Matrix44Affine endTransform = pSuperRoad->EvaluateRoadPointTransform(laneChangePassage.GetParamEndPos(), laneChangePassage.GetDestLane(), mOffsetFromLane);
    const rw::math::vpu::VecFloat tangentLength = (laneChangePassage.GetParamEndPos() - laneChangePassage.GetParamStartPos()) * rainMan.GetRAINAttribs().LaneChangePassageTangentFactor();

    Vehicle::tWheelTransformInfo wheelTransformInfo;
    rw::math::vpu::Matrix44Affine newTransform;
    rw::math::vpu::Vector3 newWheelHeading;

    FillOnSuperRoadWheelTransformInfo(pSuperRoad, startTransform, laneChangePassage.GetParamStartPos(), laneChangePassage.GetOriginLane(), wheelTransformInfo);
    GetWheelAdjustedTransform(wheelTransformInfo, startTransform, newTransform, newWheelHeading);
    const rw::math::vpu::Vector3 fromPoint = newTransform.wAxis;
    rw::math::vpu::Vector3 fromTangent = newTransform.zAxis;

    FillOnSuperRoadWheelTransformInfo(pSuperRoad, endTransform, laneChangePassage.GetParamEndPos(), laneChangePassage.GetDestLane(), wheelTransformInfo);
    GetWheelAdjustedTransform(wheelTransformInfo, endTransform, newTransform, newWheelHeading);
    const rw::math::vpu::Vector3 toPoint = newTransform.wAxis;
    rw::math::vpu::Vector3 toTangent = newTransform.zAxis;

    fromTangent = rw::math::vpu::Normalize(fromTangent) * tangentLength;
    toTangent = rw::math::vpu::Normalize(toTangent) * tangentLength;

    laneChangePassage.GetCurve().SetParams(fromPoint, fromTangent, toPoint, toTangent);
    laneChangePassage.GetCurve().ParameterizeByArclength(rainMan.GetRAINAttribs().NumLaneChangePassageParameters());
}

/**
  \brief Moves the target transform along the current RAIN item (a road lane, a lane change or an
         intersection passage), fits it to the wheels and updates the wheel heading; a colliding vehicle
         only keeps its wheels straight, a vehicle off the road network asks to be culled. Then updates
         the vision area and the nav rig validator, and draws the debug display.
  \param dT  The update time.
*/
// 0x82B3F1F8
void Vehicle::UpdateTargetTransform(const float dT)
{
#line 1260
    PROFILE_FUNCTION();
    {
#line 1263
        PROFILE_SCOPE(VehiclePositionUpdate);

#line 1265
        XCORE_ASSERT(this->GetLivingWorldCollision() != 0);
        if (!GetLivingWorldCollision()->IsColliding())
        {
            if (GetCullStatus() != tCoreEntityData::eCullStatus_Normal)
            {
                return;
            }

            LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

            Vehicle::tWheelTransformInfo wheelTransformInfo;
            wheelTransformInfo.mFrontWheelPos = GetTargetPosition();
            wheelTransformInfo.mFrontWheelHeading = GetTargetHeading();
            wheelTransformInfo.mRearWheelPos = wheelTransformInfo.mFrontWheelPos;
            wheelTransformInfo.mRearWheelHeading = wheelTransformInfo.mFrontWheelHeading;

            switch (mCurrentRAINItemType)
            {
            case pegasus::RIT_ROAD:
            {
                LivingWorld::RAIN::Road *pRoad = rainMan.GetRoad(mCurrentRAINItemID);
#line 1289
                XCORE_ASSERT(pRoad != NULL);
                if (mLaneChangePassage.IsValid())
                {
                    UpdateOnLaneChangeTargetTransform(dT, wheelTransformInfo, pRoad);
                }
                else
                {
                    UpdateOnFollowLaneTargetTransform(dT, wheelTransformInfo, pRoad);
                }
                break;
            }
            case pegasus::RIT_INTERSECTION:
            {
                LivingWorld::RAIN::Intersection *pIntersection = rainMan.GetIntersection(mCurrentRAINItemID);
#line 1304
                XCORE_ASSERT(pIntersection != NULL);
                UpdateOnIntersectionTargetTransform(dT, wheelTransformInfo, pIntersection);
                break;
            }
            default:
                // Off the road network.
                RequestExplicitCull();
                return;
            }

            rw::math::vpu::Matrix44Affine newTransform = GetTargetTransform();
            rw::math::vpu::Vector3 newWheelHeading = GetTargetHeading();
            GetWheelAdjustedTransform(wheelTransformInfo, GetTargetTransform(), newTransform, newWheelHeading);
            SetTargetTransform(newTransform);
            mTargetWheelHeading = rw::math::vpu::Normalize(newWheelHeading);

            if (kShowWheelPositions)
            {
                Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();
                debugOverlay.DrawLine3D(wheelTransformInfo.mFrontWheelPos, wheelTransformInfo.mFrontWheelPos + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), 2, xcore::tRGBA::kBlue, 1);
                debugOverlay.DrawLine3D(wheelTransformInfo.mRearWheelPos, wheelTransformInfo.mRearWheelPos + rw::math::vpu::Vector3(0.0f, 2.0f, 0.0f), 2, xcore::tRGBA::kGreen, 1);
            }
        }
        else
        {
            // A colliding vehicle is moved by the physics: keep the wheels straight.
            mTargetWheelHeading = rw::math::vpu::Normalize(GetTargetHeading());
        }
    }

    UpdateVisionArea();
    UpdateVehicleNavRigValidator();
    {
#line 1360
        PROFILE_SCOPE(VehicleDebugDraw);
        DebugDraw();
    }
}

/**
  \brief Moves the acceleration towards what the stopping distance allows: free driving accelerates by
         the characteristic's delta up to the default acceleration; within reach of a stop the vehicle
         brakes to stop at minDistance before it, or at once (skidding when too hard) for an entity.
  \param dT            The update time.
  \param destDistance  The distance to the stop.
  \param minDistance   The distance to keep from the stop (FLT_MAX: no stop).
*/
// 0x82B25318
void Vehicle::UpdateAcceleration(float dT, float destDistance, float minDistance)
{
    if (GetSkidding())
    {
        return;
    }

    if (mStoppingReason == STOPREASON_NONE)
    {
        if (GetAcceleration() < 0.0f)
        {
            SetAcceleration(0.0f);
        }
        else
        {
            SetAcceleration(mCharacteristicAttribs.AccelerationDelta() * dT + GetAcceleration());
        }
        if (GetAcceleration() > mDefaultAcceleration)
        {
            SetAcceleration(mDefaultAcceleration);
        }
    }

    if (minDistance < FLT_MAX && destDistance <= GetSpeed() + minDistance)
    {
        if (destDistance <= minDistance)
        {
            if (mStoppingReason == STOPREASON_ENTITY)
            {
                // Too close to an entity: stop within a second, skidding if that is too hard.
                SetAcceleration(-GetSpeed());
                if (GetAcceleration() < -mCharacteristicAttribs.SkidStartDeceleration())
                {
                    SetSkidding(true);
                }
            }
            else
            {
                SetAcceleration(0.0f);
                SetSpeed(0.0f);
            }
        }
        else
        {
            // Constant deceleration to stop over the remaining distance: a = -v^2 / 2d.
            SetAcceleration(-(GetSpeed() * GetSpeed()) / ((destDistance - minDistance) * 2.0f + 0.001f));
        }
    }

    if (mForceStopping && GetAcceleration() > -GetSpeed())
    {
        SetAcceleration(-GetSpeed());
        if (GetAcceleration() < -mCharacteristicAttribs.SkidStartDeceleration())
        {
            SetSkidding(true);
        }
    }
}

/**
  \brief Integrates the speed, capped at the speed limit scaled by the driver's speed limit delta; a
         vehicle that has come to rest stops skidding and forced stopping.
  \param dT          The update time.
  \param speedLimit  The speed limit where the vehicle is.
*/
// 0x82B256E0
void Vehicle::UpdateSpeed(float dT, float speedLimit)
{
    mCurrentSpeedLimit = (mSpeedLimitDelta + 1.0f) * speedLimit;
    SetSpeed(GetSpeed() + GetAcceleration() * dT);

    if (GetAcceleration() >= 0.0f && GetSpeed() > mCurrentSpeedLimit)
    {
        SetAcceleration(0.0f);
        SetSpeed(mCurrentSpeedLimit);
    }

    if (GetAcceleration() <= 0.001f && GetSpeed() <= 0.01f)
    {
        SetAcceleration(0.0f);
        SetSpeed(0.0f);
        SetSkidding(false);
        mForceStopping = false;
    }
}

/**
  \brief Updates the vision area: a quad from the rear (front when backing up) corners of the vehicle,
         widened by the characteristic's standard scale factor, to the front (rear) corners widened more
         with speed (on the turning side only while turning in an intersection), stretched forwards by
         the speed plus the minimum distance to front entities.
*/
// 0x82B2C410
void Vehicle::UpdateVisionArea()
{
#line 1452
    XCORE_ASSERT(this->GetLivingWorldCollision() != 0);

    if (GetLivingWorldCollision()->GetLivingWorldModel() != NULL)
    {
        SetVisionExtensionMaxScaleFactor(mCharacteristicAttribs.VisionExtensionMaxScaleFactor());
        SetVisionStandardScaleFactor(mCharacteristicAttribs.VisionStandardScaleFactor());

        const rw::math::vpu::VecFloat kZero = rw::math::vpu::GetVecFloat_Zero();
        const rw::math::vpu::VecFloat one = rw::math::vpu::GetVecFloat_One();
        const rw::math::vpu::Vector3 heading = GetTargetHeading();
        const rw::math::vpu::Vector3 position = GetTargetPosition();
        const rw::math::vpu::Vector3 binormal = GetTargetBinormal();
        const rw::math::vpu::Vector3 halfDimensions = GetLivingWorldCollision()->GetLivingWorldModel()->GetDimensions() * rw::math::vpu::GetVecFloat_Half();
        const rw::math::vpu::VecFloat speed(GetSpeed());
        const rw::math::vpu::VecFloat maxspeed(mCurrentSpeedLimit);
        const rw::math::vpu::Vector3 halfLength = heading * halfDimensions.GetZ();
        const rw::math::vpu::Vector3 halfWidth = binormal * halfDimensions.GetX();

#line 1476
        XCORE_ASSERT(!Math::IsNaN(maxspeed));
        const rw::math::vpu::VecFloat speedRatio = maxspeed > kZero ? speed / maxspeed : kZero;

        const rw::math::vpu::Vector3 rear = position - halfLength;
        const rw::math::vpu::Vector3 front = position + halfLength;
        const rw::math::vpu::Vector3 one_p_extension_m_halfwidth = halfWidth * (speedRatio * mVisionExtensionMaxScaleFactor + one);
        const rw::math::vpu::Vector3 one_p_standard_m_halfwidth = halfWidth * (one + rw::math::vpu::VecFloat(mVisionStandardScaleFactor));

        // While turning in an intersection the far corner on the turning side is widened with speed.
        enum { kNoCorner = -1, kLeftFarCorner = 2, kRightFarCorner = 3 };
        int extendedCorner = kNoCorner;
        if (mRegisteredInIntersection && fabsf(mWheelTurnAngle) > 0.025f)
        {
            extendedCorner = mWheelTurnAngle > 0.0f ? kRightFarCorner : kLeftFarCorner;
        }

        if (!GetBackingUp())
        {
            mVisionArea[0] = rear - one_p_standard_m_halfwidth;
            mVisionArea[1] = rear + one_p_standard_m_halfwidth;
            mVisionArea[2] = front - (extendedCorner == kLeftFarCorner ? one_p_extension_m_halfwidth : one_p_standard_m_halfwidth);
            mVisionArea[3] = front + (extendedCorner == kRightFarCorner ? one_p_extension_m_halfwidth : one_p_standard_m_halfwidth);
        }
        else
        {
            // Backing up: the vision area looks backwards.
            mVisionArea[0] = front + one_p_standard_m_halfwidth;
            mVisionArea[1] = front - one_p_standard_m_halfwidth;
            mVisionArea[2] = rear + (extendedCorner == kLeftFarCorner ? one_p_extension_m_halfwidth : one_p_standard_m_halfwidth);
            mVisionArea[3] = rear - (extendedCorner == kRightFarCorner ? one_p_extension_m_halfwidth : one_p_standard_m_halfwidth);
        }

        // Stretch the far corners along the sides.
        const rw::math::vpu::VecFloat visionLength = speed + rw::math::vpu::VecFloat(mMinDistanceToFrontEntities);
        mVisionArea[2] = rw::math::vpu::Normalize(mVisionArea[2] - mVisionArea[0]) * visionLength + mVisionArea[2];
        mVisionArea[3] = rw::math::vpu::Normalize(mVisionArea[3] - mVisionArea[1]) * visionLength + mVisionArea[3];
    }
}

/**
  \brief Updates the horn: the alarm for an alarming parked vehicle; for a driver who honks: a rule
         breaking vehicle cutting in, waiting too long behind a vehicle (a jam unless the driver avoids
         pileups), or an entity in vision making the vehicle wait too long (the pedestrian learns who honks)
         or cutting close in front at speed.
  \param dT  The update time.
*/
// 0x82B376C0
void Vehicle::UpdateHornState(const float dT)
{
    SetHornState(tVehicleStateOut::HORNSTATE_OFF);

    if (GetParked())
    {
        if (GetAlarming())
        {
            SetHornState(tVehicleStateOut::HORNSTATE_ALARM);
        }
    }
    else if (mWillHonk)
    {
        if (mStoppingReason == STOPREASON_RULEBREAKINGVEHICLE)
        {
            SetHornState(tVehicleStateOut::HORNSTATE_VEHICLECUTS);
        }
        else if (mVehicleWaitingTimer > mDriverAttribs.HornVehicleWaitingTime())
        {
            SetHornState(mWillAvoidPileup ? tVehicleStateOut::HORNSTATE_VEHICLEWAITS : tVehicleStateOut::HORNSTATE_JAM);
        }
        else if (mEntityInVision && !mNearestPointInVision.mCompulsoryStop)
        {
            // Distance from the front of the vehicle to the edge of the entity.
            const rw::math::vpu::VecFloat entityDistance = rw::math::vpu::Magnitude(mNearestPointInVision.mPoint - GetTargetPosition()) -
                                                           mNearestPointInVision.mRadius - GetLength() * 0.5f;
            if (mEntityWaitingTimer > mDriverAttribs.HornEntityWaitingTime())
            {
                if (mNearestPointInVision.mPedestrianId != LivingWorld::tVehicleVisionCheckingPoint::eInvalidPedestrian)
                {
                    Pedestrian *pPedestrian = TheSimulation::Get().GetLivingWorldManager().GetPedestrian(mNearestPointInVision.mPedestrianId);
                    if (pPedestrian != NULL)
                    {
                        pPedestrian->GetAIStateStorage().mHonkingVehicleId = GetID();
                    }
                }
                SetHornState(tVehicleStateOut::HORNSTATE_ENTITYWAITS);
            }
            else if (GetLength() * 2.0f > entityDistance && GetSpeedKMH() > mDriverAttribs.WaitingToleranceSpeed())
            {
                SetHornState(tVehicleStateOut::HORNSTATE_ENTITYCUTS);
            }
        }
    }
}

/**
  \brief Updates the lights: a parked vehicle shows only its hazard lights while its alarm sounds; a
         driving one its backup lights while backing up and its brake lights while braking. Signals blink
         at the characteristic's blink time.
  \param dT  The update time.
*/
// 0x82B2C8C0
void Vehicle::UpdateLights(const float dT)
{
    if (!GetParked())
    {
        SetLight(LIGHT_BACKUP, GetBackingUp());
        if (GetSpeed() > 0.0f && GetAcceleration() < 0.0f)
        {
            SetLight(LIGHT_BRAKE, true);
        }
        else if (GetAcceleration() > 0.0f)
        {
            SetLight(LIGHT_BRAKE, false);
        }
    }
    else
    {
        // A parked vehicle shows only its hazard lights, while its alarm sounds.
        mLightsStatus = LIGHT_NONE;
        if (GetAlarming())
        {
            mLightsStatus = LIGHT_LEFTSIGNAL | LIGHT_RIGHTSIGNAL;
        }
    }

    if (GetLight(LIGHT_LEFTSIGNAL) || GetLight(LIGHT_RIGHTSIGNAL))
    {
        mSignalBlinkTimer += dT;
        if (mSignalBlinkTimer > mCharacteristicAttribs.SignalLightBlinkTime())
        {
            mSignalBlinkTimer = 0.0f;
            SetLight(LIGHT_SIGNALBLINK, (mLightsStatus & LIGHT_SIGNALBLINK) == 0);
        }
    }
    else
    {
        mSignalBlinkTimer = 0.0f;
        SetLight(LIGHT_SIGNALBLINK, false);
    }
}

/**
  \brief Finds the entities (pedestrians, then skaters) on the road network within stopping reach that
         are in the vision area, and keeps the nearest as mNearestPointInVision. Points that need no
         compulsory stop are ignored above the driver's avoiding speed, or when the driver does not avoid
         them or runs red lights.
  \param dT  The update time.
*/
// 0x82B379E0
void Vehicle::CheckEntitiesAgainstVision(const float dT)
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();
    rw::math::vpu::VecFloat nearestDistance(FLT_MAX);
    mEntityInVision = false;

    eastl::vector<LivingWorld::tVehicleVisionCheckingPoint, eastl::allocator> &entityPoints = rainMan.GetEntityPointsOnRoadNetwork();
    for (eastl::vector<LivingWorld::tVehicleVisionCheckingPoint, eastl::allocator>::iterator it = entityPoints.begin(); it != entityPoints.end(); ++it)
    {
        if (!it->mCompulsoryStop && GetSpeedKMH() <= mDriverAttribs.MaxNPCAvoidingSpeed() && (!mWillAvoidNPCs || WillRunRedLight()))
        {
            continue;
        }

        const rw::math::vpu::VecFloat entityDistance = rw::math::vpu::Magnitude(it->mPoint - GetTargetPosition()) - it->mRadius - GetLength() * 0.5f;
        if (mMinDistanceToFrontEntities + GetSpeed() > entityDistance)
        {
            if ((it->mRadius > 0.0f && IsCylinderInVisionRegion(it->mPoint, it->mRadius)) || IsPointInVisionRegion(it->mPoint))
            {
                mEntityInVision = true;
                if (nearestDistance > entityDistance)
                {
                    nearestDistance = entityDistance;
                    mNearestPointInVision = *it;
                }
            }
        }
    }

    eastl::vector<LivingWorld::tVehicleVisionCheckingPoint, eastl::allocator> &skaterPoints = rainMan.GetSkaterPointsOnRoadNetwork();
    for (eastl::vector<LivingWorld::tVehicleVisionCheckingPoint, eastl::allocator>::iterator it = skaterPoints.begin(); it != skaterPoints.end(); ++it)
    {
        if (!it->mCompulsoryStop && GetSpeedKMH() <= mDriverAttribs.MaxSkaterAvoidingSpeed() && (!mWillAvoidSkaters || WillRunRedLight()))
        {
            continue;
        }

        const rw::math::vpu::VecFloat skaterDistance = rw::math::vpu::Magnitude(it->mPoint - GetTargetPosition()) - it->mRadius - GetLength() * 0.5f;
        if (mMinDistanceToFrontEntities + GetSpeed() > skaterDistance)
        {
            if ((it->mRadius > 0.0f && IsCylinderInVisionRegion(it->mPoint, it->mRadius)) || IsPointInVisionRegion(it->mPoint))
            {
                mEntityInVision = true;
                if (nearestDistance > skaterDistance)
                {
                    nearestDistance = skaterDistance;
                    mNearestPointInVision = *it;
                }
            }
        }
    }
}

/**
  \brief Takes the vehicle in front into account: the nearest distance to it, the travel intent (kept only
         while there is room), the stop distance (stopping as for an intersection behind a vehicle that
         stops at one or breaks the rules), and the waiting timer while stuck behind it.
  \param frontVehicleDistance     The distance to the vehicle in front.
  \param frontVehicleMinDistance  The distance to keep from it.
  \param frontVehicleStopReason   Why it is stopping.
  \param destDistance             The distance to the nearest stop; lowered to frontVehicleDistance.
  \param minDistance              The distance to keep from that stop.
  \param dT                       The update time.
*/
// 0x82B2CA48
void Vehicle::UpdateFrontVehicleParams(float frontVehicleDistance, float frontVehicleMinDistance, Vehicle::eStopReason frontVehicleStopReason, rw::math::vpu::VecFloat &destDistance, rw::math::vpu::VecFloat &minDistance, float dT)
{
    if (frontVehicleDistance < mFrontVehicleDistance)
    {
        mFrontVehicleDistance = frontVehicleDistance;
    }

    if (frontVehicleDistance <= GetSpeed() + frontVehicleMinDistance)
    {
        mTravelIntent = mTravelIntent && frontVehicleDistance > frontVehicleMinDistance;
        if (destDistance > frontVehicleDistance)
        {
            destDistance = frontVehicleDistance;
            minDistance = frontVehicleMinDistance;
            mStoppingReason = (frontVehicleStopReason == STOPREASON_INTERSECTION || frontVehicleStopReason == STOPREASON_RULEBREAKINGVEHICLE) ? STOPREASON_INTERSECTION : STOPREASON_VEHICLE;
        }
    }

    if (mTravelIntent)
    {
        mVehicleWaitingTimer = 0.0f;
    }
    else if (mStoppingReason == STOPREASON_VEHICLE && GetSpeedKMH() < mDriverAttribs.WaitingToleranceSpeed())
    {
        mVehicleWaitingTimer += dT;
    }
}

/**
  \brief Takes the nearest entity in vision into account: the stop distance in front of it, and the
         waiting timer while the vehicle crawls towards it (reset when no entity is in vision).
  \param destDistance  The distance to the nearest stop; lowered to the entity's distance.
  \param minDistance   The distance to keep from that stop.
  \param dT            The update time.
*/
// 0x82B2CC98
void Vehicle::UpdateFrontEntityParams(rw::math::vpu::VecFloat &destDistance, rw::math::vpu::VecFloat &minDistance, float dT)
{
    if (mEntityInVision)
    {
        const rw::math::vpu::VecFloat entityDistance = rw::math::vpu::Magnitude(mNearestPointInVision.mPoint - GetTargetPosition()) -
                                                       mNearestPointInVision.mRadius - GetLength() * 0.5f;
        if (destDistance > entityDistance)
        {
            destDistance = entityDistance;
            minDistance = mMinDistanceToFrontEntities;
            mStoppingReason = STOPREASON_ENTITY;
        }

        if (mStoppingReason == STOPREASON_ENTITY && mTravelIntent && GetSpeedKMH() < mDriverAttribs.WaitingToleranceSpeed())
        {
            mEntityWaitingTimer = dT + mEntityWaitingTimer;
        }
    }
    else
    {
        mEntityWaitingTimer = 0.0f;
    }
}

/**
  \brief Whether a point lies inside the vehicle's footprint (on the ground plane).
  \param point3D  The point.
*/
// 0x82B2CEE0
bool Vehicle::PointInVehicleQuad(const rw::math::vpu::Vector3 &point3D)
{
    rw::math::vpu::Vector3 point2D = point3D;
    point2D.SetY(0.0f);

    const rw::math::vpu::Vector3 halfDimensions = GetLivingWorldCollision()->GetLivingWorldModel()->GetDimensions() * 0.5f;
    const rw::math::vpu::Vector3 halfWidth = GetTargetBinormal() * halfDimensions.GetX();
    const rw::math::vpu::Vector3 halfLength = GetTargetHeading() * halfDimensions.GetZ();
    const rw::math::vpu::Vector3 position = GetTargetPosition();
    const rw::math::vpu::Vector3 front = position + halfLength;
    const rw::math::vpu::Vector3 rear = position - halfLength;

    rw::math::vpu::Vector3 vFrontLeft = front + halfWidth;
    vFrontLeft.SetY(0.0f);
    rw::math::vpu::Vector3 vFrontRight = front - halfWidth;
    vFrontRight.SetY(0.0f);
    rw::math::vpu::Vector3 vRearRight = rear - halfWidth;
    vRearRight.SetY(0.0f);
    rw::math::vpu::Vector3 vRearLeft = rear + halfWidth;
    vRearLeft.SetY(0.0f);

    return LivingWorld::RAINMan::SameSide(point2D, vFrontLeft, vFrontRight, vRearRight) &&
           LivingWorld::RAINMan::SameSide(point2D, vFrontLeft, vRearLeft, vRearRight) &&
           LivingWorld::RAINMan::SameSide(point2D, vFrontRight, vFrontLeft, vRearLeft) &&
           LivingWorld::RAINMan::SameSide(point2D, vRearLeft, vFrontLeft, vFrontRight);
}

/**
  \brief Whether a point lies inside the vision area (on the ground plane).
  \param point3D  The point.
*/
// 0x82B258D0
bool Vehicle::IsPointInVisionRegion(const rw::math::vpu::Vector3 &point3D)
{
    rw::math::vpu::Vector3 point2D = point3D;
    point2D.SetY(0.0f);

    return LivingWorld::RAINMan::SameSide(point2D, mVisionArea[3], mVisionArea[2], mVisionArea[0]) &&
           LivingWorld::RAINMan::SameSide(point2D, mVisionArea[2], mVisionArea[0], mVisionArea[1]) &&
           LivingWorld::RAINMan::SameSide(point2D, mVisionArea[0], mVisionArea[1], mVisionArea[3]);
}

/**
  \brief Whether a vertical cylinder touches the vision area: its circle crosses one of the area's
         outer edges, or its centre lies inside.
  \param point3D  The cylinder's centre.
  \param radius   The cylinder's radius.
*/
// 0x82B259C0
bool Vehicle::IsCylinderInVisionRegion(const rw::math::vpu::Vector3 &point3D, float radius)
{
    rw::math::vpu::Vector3 point2D = point3D;
    point2D.SetY(0.0f);

    return LivingWorld::RAINMan::CircleLineIntersection(point2D, radius, mVisionArea[0], mVisionArea[2]) ||
           LivingWorld::RAINMan::CircleLineIntersection(point2D, radius, mVisionArea[2], mVisionArea[3]) ||
           LivingWorld::RAINMan::CircleLineIntersection(point2D, radius, mVisionArea[3], mVisionArea[1]) ||
           IsPointInVisionRegion(point3D);
}

/**
  \brief Makes a new driving decision on a road (none inside an intersection or while one is pending):
         out of impatience after waiting too long, change to the emptiest lane when the vehicles around
         are not changing lane themselves; else, every so many metres driven, change lane (where the super
         road allows it) or pull over to park (from the outermost lane, to the best spot far enough ahead),
         each by the driver's frequencies.
  \return  False when no decision was due, true when one was made (possibly ACTION_NONE).
*/
// 0x82B38120
bool Vehicle::MakeNewActionDecision()
{
    LivingWorld::RAINMan &rainMan = TheSimulation::Get().GetLivingWorldManager().GetRAINMan();

    if (mRegisteredInIntersection)
    {
        return false;
    }
    LivingWorld::RAIN::Road *pRoad = rainMan.GetRoad(mCurrentRAINItemID);
    if (pRoad == NULL)
    {
        return false;
    }
    LivingWorld::RAIN::SuperRoad *pSuperRoad = rainMan.GetSuperRoad(pRoad->GetSuperRoadID());
    if (mNewActionDecision != ACTION_NONE)
    {
        return false;
    }

    if (Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.ImpatienceFrequency())) && !mLaneChangePassage.IsValid() &&
        mVehicleWaitingTimer > mDriverAttribs.ImpatienceActionTime())
    {
        const unsigned int toLane = pSuperRoad->GetNearestMostEmptyLane(mRoadLane, false);
        const unsigned int frontVehicleIndex = pSuperRoad->GetFrontVehicleIndex(mRoadLane, GetID());
        const unsigned int rearVehicleIndex = pSuperRoad->GetRearVehicleIndex(mRoadLane, GetID());

        // Not while the vehicle in front or behind is changing lane itself (before backing up).
        bool canChangeLane = true;
        if (frontVehicleIndex != 0)
        {
            Vehicle *pFrontVehicle = rainMan.GetVehicle(frontVehicleIndex);
#line 1830
            XCORE_ASSERT(pFrontVehicle != 0);
            if (pFrontVehicle != NULL && pFrontVehicle->mLaneChangePassage.IsValid() && pFrontVehicle->mBackupPos < 0.0f)
            {
                canChangeLane = false;
            }
        }
        if (rearVehicleIndex != 0)
        {
            Vehicle *pRearVehicle = rainMan.GetVehicle(rearVehicleIndex);
#line 1845
            XCORE_ASSERT(pRearVehicle != 0);
            if (pRearVehicle != NULL && pRearVehicle->mLaneChangePassage.IsValid() && pRearVehicle->mBackupPos < 0.0f)
            {
                canChangeLane = false;
            }
        }

        if (canChangeLane && toLane != mRoadLane && pSuperRoad->IsGoodToPutVehicleOnPos(mSuperRoadPos, toLane, GetLength(), GetSpeed(), true))
        {
            mVehicleWaitingTimer = 0.0f;
            mEntityWaitingTimer = 0.0f;
            mChangeToLane = toLane;
            mNewActionDecision = ACTION_IMPATIENCE;
            return true;
        }
    }

    if (mNewActionDecision == ACTION_IMPATIENCE || mActionDecisionMileage <= mCharacteristicAttribs.MinActionDecisionMileage())
    {
        return false;
    }
    mActionDecisionMileage = 0.0f;

    if (Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.LaneChangeFrequency())))
    {
        const bool checkDensity = Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.LaneDensityCheckingFrequency()));
        if (pSuperRoad->IsLaneChangingAllowed())
        {
            const unsigned int toLane = pSuperRoad->GetNearestMostEmptyLane(mRoadLane, checkDensity);
            if (toLane != mRoadLane && pSuperRoad->IsGoodToPutVehicleOnPos(mSuperRoadPos, toLane, GetLength(), GetSpeed(), true))
            {
                mChangeToLane = toLane;
                mNewActionDecision = ACTION_CHANGELANE;
                return true;
            }
        }
    }

    if (Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.ParkingFrequency())))
    {
        mPullOverPos = -1.0f;
        if (pSuperRoad->HasParkingLane() && mRoadLane == pSuperRoad->GetNumLanes() - 1)
        {
            const rw::math::vpu::VecFloat bestParkingSpot(pSuperRoad->FindBestParkingSpotDistance(GetID()));
            if (bestParkingSpot >= mMinDistanceToParkingPos + mSuperRoadPos)
            {
                mPullOverPos = bestParkingSpot;
                pSuperRoad->RegisterVehicleToParkingLane(GetID(), mPullOverPos);
                mRegisteredInParkingLane = true;
                mNewActionDecision = ACTION_PARK;
                return true;
            }
        }
    }

    mNewActionDecision = ACTION_NONE;
    return true;
}

/**
  \brief Rolls the driver's behaviours from the driver attributes' frequencies.
  \return  Always true.
*/
// 0x82B2D150
bool Vehicle::MakeNewBehaviourDecision()
{
    mWillAvoidPileup = Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.PileupAvoidingFrequency()));
    mWillAvoidNPCs = Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.NPCAvoidingFrequency()));
    mWillAvoidSkaters = Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.SkaterAvoidingFrequency()));
    mWillRunRedLight = Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.RedLightRunningFrequency()));
    mWillHonk = Math::BernoulliRandom(rw::math::vpu::VecFloat(mDriverAttribs.HonkingFrequency()));
    return true;
}

/**
  \brief Draws the vehicle's debug display, each part switched by its console variable: entity id,
         forced stopping, simulation fidelity, axes, vision area and headings, horn state, skidding,
         cornering, lights, and the debug text above the vehicle.
*/
// 0x82B38710
void Vehicle::DebugDraw()
{
    Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

    if (kDisplayVehicleEntityIds)
    {
        debugOverlay.DrawText3D(GetPosition() + rw::math::vpu::Vector3(0.0f, 3.0f, 0.0f), 100.0f, xcore::tRGBA::kGreen, "ID: %d", GetID().ID);
    }

    if (kTrafficDrawForcedStopping)
    {
        // Yellow while forced to stop, else black.
        const xcore::tRGBA color = mForceStopping ? xcore::tRGBA(1.0f, 1.0f, 0.0f, 1.0f) : xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f);
        debugOverlay.DrawSphere(GetTargetPosition() + GetTargetHeading() * (GetLength() * 0.5f) + rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f), GetHeight(), rw::math::vpu::VecFloat(0.0f)),
                                0.4f, color, color, 1);
    }

    if (kTrafficDrawFidelity)
    {
        // Red for high, green for low, blue for no fidelity.
        xcore::tRGBA color(1.0f, 1.0f, 1.0f, 1.0f);
        switch (GetLOSimType())
        {
        case LivingWorld::eLOSimType_HiFI:
            color = xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f);
            break;
        case LivingWorld::eLOSimType_LoFI:
            color = xcore::tRGBA(0.0f, 1.0f, 0.0f, 1.0f);
            break;
        case LivingWorld::eLOSimType_NoFI:
            color = xcore::tRGBA(0.0f, 0.0f, 1.0f, 1.0f);
            break;
        default:
            color = xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f);
            break;
        }
        debugOverlay.DrawSphere(GetTargetPosition() + rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f), GetHeight(), rw::math::vpu::VecFloat(0.0f)), 0.5f, color, color, 1);
    }

    if (kTrafficDrawAxes)
    {
        debugOverlay.DrawAxes(GetTargetTransform(), GetLength(), 1);
    }

    if (kTrafficDrawVision)
    {
        // The vision area's outline, red while an entity is in vision, else green.
        const rw::math::vpu::Vector3 raise(0.0f, 0.2f, 0.0f);
        const xcore::tRGBA color = mEntityInVision ? xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f) : xcore::tRGBA(0.0f, 1.0f, 0.0f, 1.0f);
        debugOverlay.DrawLine3D(mVisionArea[2] + raise, mVisionArea[0] + raise, 2, color, 1);
        debugOverlay.DrawLine3D(mVisionArea[0] + raise, mVisionArea[1] + raise, 2, color, 1);
        debugOverlay.DrawLine3D(mVisionArea[1] + raise, mVisionArea[3] + raise, 2, color, 1);

        // A post at the back of the area: red when the driver avoids skaters, else blue.
        const xcore::tRGBA skaterColor = (!mWillAvoidSkaters || WillRunRedLight()) ? xcore::tRGBA(0.0f, 0.0f, 1.0f, 1.0f) : xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f);
        debugOverlay.DrawLine3D((mVisionArea[0] + mVisionArea[1]) * 0.5f,
                                (mVisionArea[0] + mVisionArea[1]) * 0.5f + rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f), GetHeight() * 2.0f, rw::math::vpu::VecFloat(0.0f)),
                                2, skaterColor, 1);

        // The chassis heading (magenta) and the wheel heading (red), 3 m long, 1 m up.
        const xcore::tRGBA headingColor(1.0f, 0.0f, 1.0f, 1.0f);
        debugOverlay.DrawLine3D(GetTargetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
                                GetTargetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f) + GetTargetHeading() * 3.0f, 2, headingColor, 1);
        const xcore::tRGBA wheelHeadingColor(1.0f, 0.0f, 0.0f, 1.0f);
        debugOverlay.DrawLine3D(GetTargetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f),
                                GetTargetPosition() + rw::math::vpu::Vector3(0.0f, 1.0f, 0.0f) + mTargetWheelHeading * 3.0f, 2, wheelHeadingColor, 1);
    }

    if (kTrafficDrawHornSpheres)
    {
        xcore::tRGBA color(1.0f, 1.0f, 1.0f, 1.0f);
        switch (GetHornState())
        {
        case tVehicleStateOut::HORNSTATE_ENTITYCUTS:
            color = xcore::tRGBA(1.0f, 0.0f, 0.0f, 1.0f);
            break;
        case tVehicleStateOut::HORNSTATE_ENTITYWAITS:
            color = xcore::tRGBA(0.0f, 1.0f, 0.0f, 1.0f);
            break;
        case tVehicleStateOut::HORNSTATE_VEHICLECUTS:
            color = xcore::tRGBA(0.0f, 0.0f, 1.0f, 1.0f);
            break;
        case tVehicleStateOut::HORNSTATE_VEHICLEWAITS:
            color = xcore::tRGBA(1.0f, 0.0f, 1.0f, 1.0f);
            break;
        case tVehicleStateOut::HORNSTATE_JAM:
            color = xcore::tRGBA(1.0f, 1.0f, 0.0f, 1.0f);
            break;
        case tVehicleStateOut::HORNSTATE_ALARM:
            color = xcore::tRGBA(0.0f, 1.0f, 1.0f, 1.0f);
            break;
        default:
            color = xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f);
            break;
        }
        debugOverlay.DrawSphere(GetTargetPosition() + rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f), GetHeight(), rw::math::vpu::VecFloat(0.0f)), 0.5f, color, color, 1);
    }

    if (kTrafficDrawSkiddingSpheres)
    {
        // At the front: blue while skidding, else black.
        const xcore::tRGBA color = GetSkidding() ? xcore::tRGBA(0.0f, 0.0f, 1.0f, 1.0f) : xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f);
        debugOverlay.DrawSphere(GetTargetPosition() + GetTargetHeading() * (GetLength() * 0.5f) + rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f), GetHeight(), rw::math::vpu::VecFloat(0.0f)),
                                0.5f, color, color, 1);
    }

    if (kTrafficDrawCorneringSpheres)
    {
        // At the back, growing with the cornering.
        const xcore::tRGBA color(0.0f, 1.0f, 1.0f, 1.0f);
        const float cornering = GetCornering();
        debugOverlay.DrawSphere(GetTargetPosition() - GetTargetHeading() * (GetLength() * 0.5f) + rw::math::vpu::Vector3(rw::math::vpu::VecFloat(0.0f), GetHeight(), rw::math::vpu::VecFloat(0.0f)),
                                cornering + 0.2f, color, color, 1);
    }

    if (kTrafficDrawVehicleLights)
    {
        const xcore::tRGBA white(1.0f, 1.0f, 1.0f, 1.0f);
        const bool leftSignal = GetLight(LIGHT_LEFTSIGNAL);
        const bool rightSignal = GetLight(LIGHT_RIGHTSIGNAL);
        const bool backupLights = GetLight(LIGHT_BACKUP);
        const bool signalBlink = GetLight(LIGHT_SIGNALBLINK);
        rw::math::vpu::Vector3 lightPos;

        // Brake lights: high at the back corners.
        const xcore::tRGBA brakeColor = GetLight(LIGHT_BRAKE) ? xcore::tRGBA::kRed : xcore::tRGBA::kBlack;
        lightPos = GetTargetPosition() - GetTargetHeading() * (GetLength() * 0.5f) - GetTargetBinormal() * (GetWidth() * 0.5f) + GetTargetNormal() * (GetHeight() * 0.75f);
        debugOverlay.DrawSphere(lightPos, 0.1f, brakeColor, brakeColor, 1);
        lightPos = GetTargetPosition() - GetTargetHeading() * (GetLength() * 0.5f) + GetTargetBinormal() * (GetWidth() * 0.5f) + GetTargetNormal() * (GetHeight() * 0.75f);
        debugOverlay.DrawSphere(lightPos, 0.1f, brakeColor, brakeColor, 1);

        // Signals: half way up at the back and the front corners, while blinking.
        const xcore::tRGBA leftSignalColor = leftSignal && signalBlink ? xcore::tRGBA::kYellow : xcore::tRGBA::kBlack;
        lightPos = GetTargetPosition() - GetTargetHeading() * (GetLength() * 0.5f) + GetTargetBinormal() * (GetWidth() * 0.5f) + GetTargetNormal() * (GetHeight() * 0.5f);
        debugOverlay.DrawSphere(lightPos, 0.1f, leftSignalColor, leftSignalColor, 1);
        lightPos = GetTargetHeading() * GetLength() + lightPos;
        debugOverlay.DrawSphere(lightPos, 0.1f, leftSignalColor, leftSignalColor, 1);

        const xcore::tRGBA rightSignalColor = rightSignal && signalBlink ? xcore::tRGBA::kOrange : xcore::tRGBA::kBlack;
        lightPos = GetTargetPosition() - GetTargetHeading() * (GetLength() * 0.5f) - GetTargetBinormal() * (GetWidth() * 0.5f) + GetTargetNormal() * (GetHeight() * 0.5f);
        debugOverlay.DrawSphere(lightPos, 0.1f, rightSignalColor, rightSignalColor, 1);
        lightPos = GetTargetHeading() * GetLength() + lightPos;
        debugOverlay.DrawSphere(lightPos, 0.1f, rightSignalColor, rightSignalColor, 1);

        // Backup lights: low at the back corners.
        const xcore::tRGBA backupColor = backupLights ? xcore::tRGBA::kWhite : xcore::tRGBA::kBlack;
        lightPos = GetTargetPosition() - GetTargetHeading() * (GetLength() * 0.5f) - GetTargetBinormal() * (GetWidth() * 0.5f) + GetTargetNormal() * (GetHeight() * 0.25f);
        debugOverlay.DrawSphere(lightPos, 0.1f, backupColor, backupColor, 1);
        lightPos = GetTargetPosition() - GetTargetHeading() * (GetLength() * 0.5f) + GetTargetBinormal() * (GetWidth() * 0.5f) + GetTargetNormal() * (GetHeight() * 0.25f);
        debugOverlay.DrawSphere(lightPos, 0.1f, backupColor, backupColor, 1);
    }

    if (kTrafficShowDebugText)
    {
        // Lines of text upwards from 1.5 times the vehicle's height.
        const rw::math::vpu::VecFloat textLineHeight(0.1f);
        rw::math::vpu::Vector3 textPos = GetTargetPosition();
        textPos.SetY(GetHeight() * 1.5f + textPos.GetY());
        char tempBuffer[64];

        if (kTrafficShowCornering)
        {
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Cornering: %f", GetCornering());
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowTimers)
        {
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Waiting For Entity: %f sec.", mEntityWaitingTimer);
            textPos.SetY(textPos.GetY() + textLineHeight);
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Waiting For Vehicle: %f sec.", mVehicleWaitingTimer);
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowParkingInfo)
        {
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Min Distance to Parking Position: %f m.", mMinDistanceToParkingPos);
            textPos.SetY(textPos.GetY() + textLineHeight);
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Pull-Over Position: %f m.", mPullOverPos);
            textPos.SetY(textPos.GetY() + textLineHeight);
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Road Position: %f m.", mSuperRoadPos);
            textPos.SetY(textPos.GetY() + textLineHeight);
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Parking Timer: %f m.", mParkingTimer);
            textPos.SetY(textPos.GetY() + textLineHeight);
            sprintf(tempBuffer, mTravelIntent ? "True" : "False");
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Travel Intent: %s", tempBuffer);
            textPos.SetY(textPos.GetY() + textLineHeight);
            sprintf(tempBuffer, GetAlarming() ? "True" : "False");
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Alarming: %s", tempBuffer);
            textPos.SetY(textPos.GetY() + textLineHeight);
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Alarm Timer: %f m.", mAlarmTimer);
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowStoppingReason)
        {
            switch (mStoppingReason)
            {
            case STOPREASON_NONE:
                sprintf(tempBuffer, "STOPREASON_NONE");
                break;
            case STOPREASON_INTERSECTION:
                sprintf(tempBuffer, "STOPREASON_INTERSECTION");
                break;
            case STOPREASON_PARKING:
                sprintf(tempBuffer, "STOPREASON_PARKING");
                break;
            case STOPREASON_VEHICLE:
                sprintf(tempBuffer, "STOPREASON_VEHICLE");
                break;
            case STOPREASON_ENTITY:
                sprintf(tempBuffer, "STOPREASON_ENTITY");
                break;
            case STOPREASON_RULEBREAKINGVEHICLE:
                sprintf(tempBuffer, "STOPREASON_RULEBREAKINGVEHICLE");
                break;
            default:
                sprintf(tempBuffer, "STOPREASON_INVALID");
                break;
            }
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Stopping Reason: %s", tempBuffer);
            textPos.SetY(textPos.GetY() + textLineHeight);

            if (mStoppingReason == STOPREASON_ENTITY)
            {
                debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Entity Distance: %f",
                                        rw::math::vpu::Magnitude(GetTargetPosition() - mNearestPointInVision.mPoint).GetFloat());
                textPos.SetY(textPos.GetY() + textLineHeight);
            }
        }

        if (kTrafficShowHornState)
        {
            switch (GetHornState())
            {
            case tVehicleStateOut::HORNSTATE_OFF:
                sprintf(tempBuffer, "HORNSTATE_OFF");
                break;
            case tVehicleStateOut::HORNSTATE_ENTITYCUTS:
                sprintf(tempBuffer, "HORNSTATE_ENTITYCUTS");
                break;
            case tVehicleStateOut::HORNSTATE_ENTITYWAITS:
                sprintf(tempBuffer, "HORNSTATE_ENTITYWAITS");
                break;
            case tVehicleStateOut::HORNSTATE_VEHICLECUTS:
                sprintf(tempBuffer, "HORNSTATE_VEHICLECUTS");
                break;
            case tVehicleStateOut::HORNSTATE_VEHICLEWAITS:
                sprintf(tempBuffer, "HORNSTATE_VEHICLEWAITS");
                break;
            case tVehicleStateOut::HORNSTATE_JAM:
                sprintf(tempBuffer, "HORNSTATE_JAM");
                break;
            case tVehicleStateOut::HORNSTATE_ALARM:
                sprintf(tempBuffer, "HORNSTATE_ALARM");
                break;
            default:
                sprintf(tempBuffer, "HORNSTATE_INVALID");
                break;
            }
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Horn State: %s", tempBuffer);
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowActionDecision)
        {
            switch (mNewActionDecision)
            {
            case ACTION_NONE:
                sprintf(tempBuffer, "ACTION_NONE");
                break;
            case ACTION_CHANGELANE:
                sprintf(tempBuffer, "ACTION_CHANGELANE");
                break;
            case ACTION_IMPATIENCE:
                sprintf(tempBuffer, "ACTION_IMPATIENCE");
                break;
            case ACTION_PARK:
                sprintf(tempBuffer, "ACTION_PARK");
                break;
            default:
                sprintf(tempBuffer, "ACTION_INVALID");
                break;
            }
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Action Decision: %s", tempBuffer);
            textPos.SetY(textPos.GetY() + textLineHeight);
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Action Decision Mileage: %f", mActionDecisionMileage);
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowWheelAngles)
        {
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Wheel Turn Angle: %f", mWheelTurnAngle);
            textPos.SetY(textPos.GetY() + textLineHeight);
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Wheel Spin Angle: %f", mWheelSpinAngle);
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowDimensions)
        {
#line 2212
            XCORE_ASSERT(this->GetLivingWorldCollision() != 0);
            const LivingWorld::LWModel *pModel = GetLivingWorldCollision()->GetLivingWorldModel();
            if (pModel != NULL)
            {
                const rw::math::vpu::Vector3 dimensions = pModel->GetDimensions();
                debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Dimensions: L:%f W:%f H:%f",
                                        dimensions.GetZ().GetFloat(), dimensions.GetX().GetFloat(), dimensions.GetY().GetFloat());
            }
            else
            {
                debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Dimensions: No Attached Model");
            }
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowSpeed)
        {
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Speed: %f m/s", GetSpeed());
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowAcceleration)
        {
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "Acceleration: %f m/s2", GetAcceleration());
            textPos.SetY(textPos.GetY() + textLineHeight);
        }

        if (kTrafficShowState)
        {
            AIGraph *pAIGraph = GetAIGraph();
            if (pAIGraph != NULL)
            {
                const StateGraph::State *pState = pAIGraph->GetHierarchicalController()->GetCurrentState();
                if (pState != NULL)
                {
                    debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "State: %s", pState->GetName());
                    textPos.SetY(textPos.GetY() + textLineHeight);
                }
            }
        }

        if (kTrafficShowID)
        {
            debugOverlay.DrawText3D(textPos, kTrafficDebugTextCullRadius, xcore::tRGBA::kOrange, "ID: %d", static_cast<unsigned int>(GetID()));
        }
    }
}

} // namespace Sk8
