// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Vehicle, the living world's traffic car: drives the RAIN road network, obeys (or breaks) the rules, sees ahead.

#ifndef LIVINGWORLD_ENTITY_VEHICLE_VEHICLE_H
#define LIVINGWORLD_ENTITY_VEHICLE_VEHICLE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vehiclestateout.h"
#include "generated/attribsys/classes/livingworld_vehicle_characteristics.h"
#include "generated/attribsys/classes/livingworld_vehicle_drivers.h"
#include "interfaces/ivehicle.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/rain/dynpassage.h"
#include "physics/icollidable.h"
#include "pegasus/raindata.h"

namespace rw {
namespace collision {

struct VolumeLineSegIntersectResult;

} // namespace collision
} // namespace rw

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

class Curve;
class DynCurve;
class Intersection;
class Passage;
class Road;
class SuperRoad;

} // namespace RAIN

struct tVehicleLineTestBatchEntry;

} // namespace LivingWorld

namespace Physics {

struct ContactInfo;

} // namespace Physics

/// A living world traffic vehicle: follows the lanes, intersections and parking spots of the RAIN road
/// network, keeps its distance to vehicles and entities seen in its vision area, changes lanes, parks,
/// honks, sounds its alarm and runs red lights as its driver attributes allow; tVehicleStateOut is the
/// state it publishes (speed, acceleration, cornering, horn and flags).
class Vehicle : public ILivingEntity, public ICollidable, public IVehicle
{
public:
    /// Positions and headings of the front and rear wheels, used to fit the chassis to the road.
    struct tWheelTransformInfo
    {
        rw::math::vpu::Vector3 mFrontWheelPos;
        rw::math::vpu::Vector3 mFrontWheelHeading;
        rw::math::vpu::Vector3 mRearWheelPos;
        rw::math::vpu::Vector3 mRearWheelHeading;
    };

    /// Light bits of mLightsStatus.
    enum eLight
    {
        LIGHT_NONE = 0,
        LIGHT_HEADLIGHT = 1,
        LIGHT_BRAKE = 2,
        LIGHT_BACKUP = 4,
        LIGHT_LEFTSIGNAL = 8,
        LIGHT_RIGHTSIGNAL = 16,
        LIGHT_SIGNALBLINK = 128,
    };

    /// Driving decision (MakeNewActionDecision).
    enum eAction
    {
        ACTION_NONE = 0,
        ACTION_CHANGELANE = 1,
        ACTION_IMPATIENCE = 2,
        ACTION_PARK = 3,
        ACTION_NUMACTIONS = 4,
    };

    /// Why the vehicle is stopping.
    enum eStopReason
    {
        STOPREASON_NONE = 0,
        STOPREASON_INTERSECTION = 1,
        STOPREASON_PARKING = 2,
        STOPREASON_VEHICLE = 3,
        STOPREASON_ENTITY = 4,
        STOPREASON_RULEBREAKINGVEHICLE = 5,
        STOPREASON_NUMSTOPREASONS = 6,
    };

    /// Lines and spheres around the vehicle that pedestrians' nav rigs are checked against.
    struct tVehicleNavRigValidator
    {
        enum
        {
            eNumSpheres = 4,
            eNumLines = 4,
        };

        rw::math::vpu::Vector3 lineStarts[4];
        rw::math::vpu::Vector3 lineHeadings[4];
        rw::math::vpu::VecFloat lineMagnitudes[4];
        rw::math::vpu::VecFloat sphereRadii[4];
        rw::math::vpu::Vector3 spherePos[4];
    };

private:
    rw::math::vpu::Vector3 mTargetWheelHeading;
    rw::math::vpu::Vector3 mVisionArea[4];
    LivingWorld::tVehicleVisionCheckingPoint mNearestPointInVision;
    float mActionDecisionMileage;
    float mCurrentRAINItemPos;
    float mSuperRoadPos;
    float mPullOverPos;
    float mLaneChangePassagePos;
    float mIntersectionPassagePos;
    float mBackupPos;
    float mMinDistanceToIntersections;
    float mMinDistanceToFrontVehicles;
    float mMinDistanceToFrontEntities;
    float mMinDistanceToParkingPos;
    float mDefaultAcceleration;
    float mSpeedLimitDelta;
    float mCurrentSpeedLimit;
    float mMinLaneChangeDistanceFactor;
    float mVisionExtensionMaxScaleFactor;
    float mVisionStandardScaleFactor;
    float mVehicleWaitingTimer;
    float mEntityWaitingTimer;
    float mParkingTimer;
    float mAlarmTimer;
    float mSignalBlinkTimer;
    float mHorizontalRoadPos;
    float mOffsetFromLane;
    float mWheelRadius;
    float mWheelSpinAngle;
    float mWheelTurnAngle;
    float mFrontVehicleDistance;
    Vehicle::tVehicleNavRigValidator mVehicleNavRigValidator;
    Attrib::Gen::livingworld_vehicle_characteristics mCharacteristicAttribs;
    Attrib::Gen::livingworld_vehicle_drivers mDriverAttribs;
    unsigned __int64 mCurrentRAINItemID;
    unsigned __int64 mSuperRoadID;
    unsigned __int64 mIntersectionID;
    LivingWorld::RAIN::DynPassage mLaneChangePassage;
    LivingWorld::RAIN::Passage *mpIntersectionPassage;
    pegasus::eRAINItemType mCurrentRAINItemType;
    unsigned int mRoadLane;
    unsigned int mChangeToLane;
    int mIntersectionPassageIndex;
    Vehicle::eStopReason mStoppingReason;
    Vehicle::eAction mNewActionDecision;
    unsigned char mLightsStatus;
    bool mForceNewAction;
    bool mForceNewBehaviours;
    bool mForceStopping;
    bool mWillRunRedLight;
    bool mWillAvoidNPCs;
    bool mWillAvoidSkaters;
    bool mWillAvoidPileup;
    bool mWillHonk;
    bool mRegisteredInIntersection;
    bool mRegisteredInParkingLane;
    bool mRegisteredToRoadNetwork;
    bool mEntityInVision;
    bool mTravelIntent;
    tVehicleStateOut mVehicleState;

public:
    Vehicle(unsigned __int64 entityKey, unsigned __int64 modelKey);

    virtual ~Vehicle();

    virtual void InitModels(assman::cAssetID recipeID);

    virtual void Reload();

    virtual void UpdateAttributes();

    void DebugDraw();

    virtual void CreateLivingWorldCollision();

    void AddGroundTestsToBatch(LivingWorld::tVehicleLineTestBatchEntry *batchEntry, unsigned int &batchIdx, unsigned int eMaxLineTestBatchSize);

    void ReceiveGroundTestsFromBatch(const rw::collision::VolumeLineSegIntersectResult *pGroundProjections[]);

    void UpdateWheelAdjustments(const float dT);

    bool MakeNewActionDecision();

    bool MakeNewBehaviourDecision();

    // 0x82B27B28
    /// The vehicle's length plus the distance it keeps to the vehicle in front.
    const rw::math::vpu::VecFloat GetLengthSpan()
    {
        return GetLength() + GetMinDistanceToFrontVehicles();
    }

    // 0x82B2E4B8
    /// A driver allowed to run red lights only does so above the driver's minimum speed (km/h).
    bool WillRunRedLight() const
    {
        return mWillRunRedLight && GetSpeedKMH() > mDriverAttribs.MinRedLightRunningSpeed();
    }

    // 0x82B21780
    bool WillAvoidNPCs() const
    {
        return mWillAvoidNPCs;
    }

    // 0x82B21790
    bool WillAvoidSkaters() const
    {
        return mWillAvoidSkaters;
    }

    // 0x82B217A0
    bool WillAvoidPileup() const
    {
        return mWillAvoidPileup;
    }

    // 0x82B217B0
    bool WillHonk() const
    {
        return mWillHonk;
    }

    void AddToRoadNetwork(unsigned __int64 roadID, unsigned int roadLane, float superRoadPos);

    void RemoveFromRoadNetwork();

    void RemoveFromRoad(unsigned __int64);

    void RemoveFromSuperRoad(unsigned __int64);

    void RemoveFromIntersection(unsigned __int64);

    bool IsRegisteredToRoadNetwork() const;

    void UpdateAcceleration(float dT, float destDistance, float minDistance);

    void UpdateSpeed(float dT, float speedLimit);

    void UpdateLights(const float dT);

    void UpdateHornState(const float dT);

    void UpdateVisionArea();

    void CheckEntitiesAgainstVision(const float dT);

    bool PointInVehicleQuad(const rw::math::vpu::Vector3 &point3D);

    bool IsPointInVisionRegion(const rw::math::vpu::Vector3 &point3D);

    bool IsCylinderInVisionRegion(const rw::math::vpu::Vector3 &point3D, float radius);

    void UpdateFrontVehicleParams(float frontVehicleDistance, float frontVehicleMinDistance, Vehicle::eStopReason frontVehicleStopReason, rw::math::vpu::VecFloat &destDistance, rw::math::vpu::VecFloat &minDistance, float dT);

    void UpdateFrontEntityParams(rw::math::vpu::VecFloat &destDistance, rw::math::vpu::VecFloat &minDistance, float dT);

    virtual bool OnEntityCollision(const Physics::ContactInfo &contactInfo);

    float GetCurvePosUpdate(float curvePos, float dT) const;

    float GetFrontWheelPos(float curvePos, float curveLen) const;

    float GetRearWheelPos(float curvePos, float curveLen) const;

    void SetLight(Vehicle::eLight light, bool bState);

    bool GetLight(Vehicle::eLight light);

    // 0x82B217C0
    const rw::math::vpu::Vector3 &GetTargetWheelHeading() const
    {
        return mTargetWheelHeading;
    }

    // 0x82B217D0
    float GetActionDecisionMileage() const
    {
        return mActionDecisionMileage;
    }

    // 0x82B217E0
    float GetWheelRadius() const
    {
        return mWheelRadius;
    }

    // 0x82B217F0
    float GetWheelSpinAngle() const
    {
        return mWheelSpinAngle;
    }

    // 0x82B21800
    float GetWheelTurnAngle() const
    {
        return mWheelTurnAngle;
    }

    // 0x82B21810
    float GetFrontVehicleDistance() const
    {
        return mFrontVehicleDistance;
    }

    // 0x82B21820
    const Attrib::Gen::livingworld_vehicle_characteristics &GetCharacteristicAttribs() const
    {
        return mCharacteristicAttribs;
    }

    // 0x82B21830
    const Attrib::Gen::livingworld_vehicle_drivers &GetDriverAttribs() const
    {
        return mDriverAttribs;
    }

    // 0x82B21840
    float GetAcceleration() const
    {
        return mVehicleState.mAcceleration;
    }

    // 0x82B21860
    float GetSpeed() const
    {
        return mVehicleState.mSpeed;
    }

    // 0x82B27BC8
    float GetSpeedKMH() const
    {
        // Metres per second to kilometres per hour.
        return mVehicleState.mSpeed * 3.6f;
    }

    // 0x82B21880
    float GetCornering() const
    {
        return mVehicleState.mCornering;
    }

    // 0x82B218A0
    tVehicleStateOut::tHornState GetHornState() const
    {
        return mVehicleState.mHornState;
    }

    // 0x82B218B0
    bool GetParked() const
    {
        return mVehicleState.mIsParked;
    }

    // 0x82B218C0
    bool GetBackingUp() const
    {
        return mVehicleState.mIsBackingUp;
    }

    // 0x82B218D0
    bool GetAlarming() const
    {
        return mVehicleState.mIsAlarming;
    }

    // 0x82B218E0
    bool GetSkidding() const
    {
        return mVehicleState.mIsSkidding;
    }

    // 0x82B5AE78
    bool GetBreakingRules() const
    {
        return mVehicleState.mIsBreakingRules;
    }

    // 0x82B218F0
    Vehicle::eStopReason GetStoppingReason() const
    {
        return mStoppingReason;
    }

    // 0x82B21900
    const pegasus::eRAINItemType GetCurrentRAINItemType() const
    {
        return mCurrentRAINItemType;
    }

    // 0x82B21910
    const unsigned __int64 GetCurrentRAINItemID() const
    {
        return mCurrentRAINItemID;
    }

    // 0x82B21920
    float GetCurrentRAINItemPos() const
    {
        return mCurrentRAINItemPos;
    }

    // 0x82B21930
    const unsigned __int64 &GetSuperRoadID() const
    {
        return mSuperRoadID;
    }

    // 0x82B21940
    float GetSuperRoadPos() const
    {
        return mSuperRoadPos;
    }

    float GetHorizontalRoadPos() const;

    // 0x82B21950
    unsigned int GetRoadLane() const
    {
        return mRoadLane;
    }

    // 0x82B21960
    float GetPullOverPos() const
    {
        return mPullOverPos;
    }

    // 0x82B7B128
    unsigned int GetChangeToLane() const
    {
        return mChangeToLane;
    }

    // 0x82B21970
    bool GetRegisteredInParkingLane() const
    {
        return mRegisteredInParkingLane;
    }

    // 0x82B21980
    float GetBackupPos() const
    {
        return mBackupPos;
    }

    // 0x82B21990
    float GetLaneChangePassagePos() const
    {
        return mLaneChangePassagePos;
    }

    // 0x82B219A0
    LivingWorld::RAIN::DynPassage &GetLaneChangePassage()
    {
        return mLaneChangePassage;
    }

    // 0x82B7B428
    const LivingWorld::RAIN::DynPassage &GetLaneChangePassage() const
    {
        return mLaneChangePassage;
    }

    // 0x82B219B0
    const unsigned __int64 &GetIntersectionID() const
    {
        return mIntersectionID;
    }

    // 0x82B219C0
    bool GetRegisteredInIntersection() const
    {
        return mRegisteredInIntersection;
    }

    float GetIntersectionPassagePos() const;

    // 0x82B219D0
    int GetIntersectionPassageIndex() const
    {
        return mIntersectionPassageIndex;
    }

    // 0x82B219E0
    float GetOffsetFromLane() const
    {
        return mOffsetFromLane;
    }

    // 0x82B219F0
    float GetDefaultAcceleration() const
    {
        return mDefaultAcceleration;
    }

    // 0x82B21A00
    float GetSpeedLimitDelta() const
    {
        return mSpeedLimitDelta;
    }

    // 0x82B21A10
    float GetCurrentSpeedLimit() const
    {
        return mCurrentSpeedLimit;
    }

    // 0x82B7B0C0
    float GetMinLaneChangeDistanceFactor() const
    {
        return mMinLaneChangeDistanceFactor;
    }

    // 0x82B21A20
    float GetMinDistanceToIntersections() const
    {
        return mMinDistanceToIntersections;
    }

    // 0x82B21A30
    float GetMinDistanceToFrontVehicles() const
    {
        return mMinDistanceToFrontVehicles;
    }

    // 0x82B21A40
    float GetMinDistanceToFrontEntities() const
    {
        return mMinDistanceToFrontEntities;
    }

    // 0x82B21A50
    float GetMinDistanceToParkingPos() const
    {
        return mMinDistanceToParkingPos;
    }

    // 0x82B21A60
    float GetVisionExtensionMaxScaleFactor() const
    {
        return mVisionExtensionMaxScaleFactor;
    }

    // 0x82B21A70
    float GetVisionStandardScaleFactor() const
    {
        return mVisionStandardScaleFactor;
    }

    // 0x82B21A80
    bool GetEntityInVision() const
    {
        return mEntityInVision;
    }

    // 0x82B21A90
    const LivingWorld::tVehicleVisionCheckingPoint &GetNearestPointInVision() const
    {
        return mNearestPointInVision;
    }

    // 0x82B21AA0
    bool GetTravelIntent() const
    {
        return mTravelIntent;
    }

    // 0x82B21AB0
    bool GetForceStopping() const
    {
        return mForceStopping;
    }

    // 0x82B21AC0
    bool GetForceNewBehaviours() const
    {
        return mForceNewBehaviours;
    }

    bool GetForceNewAction() const;

    // 0x82B21AD0
    Vehicle::eAction GetNewActionDecision() const
    {
        return mNewActionDecision;
    }

    // 0x82E8CB88
    unsigned char GetLightsStatus() const
    {
        return mLightsStatus;
    }

    // 0x82B21AE0
    float GetVehicleWaitingTimer() const
    {
        return mVehicleWaitingTimer;
    }

    // 0x82B21AF0
    float GetEntityWaitingTimer() const
    {
        return mEntityWaitingTimer;
    }

    // 0x82B21B00
    float GetParkingTimer() const
    {
        return mParkingTimer;
    }

    // 0x82B21B10
    float GetAlarmTimer() const
    {
        return mAlarmTimer;
    }

    // 0x82B21B20
    float GetSignalBlinkTimer() const
    {
        return mSignalBlinkTimer;
    }

    // 0x82B27C28
    void SetTargetWheelHeading(const rw::math::vpu::Vector3 &targetWheelHeading)
    {
        mTargetWheelHeading = rw::math::vpu::Normalize(targetWheelHeading);
    }

    // 0x82B21B30
    void SetWheelRadius(float wheelRadius)
    {
        mWheelRadius = wheelRadius;
    }

    // 0x82B21B40
    void SetWheelSpinAngle(float wheelSpinAngle)
    {
        mWheelSpinAngle = wheelSpinAngle;
    }

    // 0x82B21B50
    void SetWheelTurnAngle(float wheelTurnAngle)
    {
        mWheelTurnAngle = wheelTurnAngle;
    }

    // 0x82B21B60
    void SetFrontVehicleDistance(float frontVehicleDistance)
    {
        mFrontVehicleDistance = frontVehicleDistance;
    }

    // 0x82B21B70
    void SetActionDecisionMileage(float actionDecisionMileage)
    {
        mActionDecisionMileage = actionDecisionMileage;
    }

    // 0x82B21B80
    void SetAcceleration(float acceleration)
    {
        mVehicleState.mAcceleration = acceleration;
    }

    // 0x82B21BC0
    void SetSpeed(float speed)
    {
        mVehicleState.mSpeed = speed;
    }

    // 0x82B87098
    void SetCornering(float cornering)
    {
        mVehicleState.mCornering = cornering;
    }

    // 0x82B21C00
    void SetHornState(tVehicleStateOut::tHornState hornState)
    {
        mVehicleState.mHornState = hornState;
    }

    // 0x82B7AEA8
    void SetParked(bool parked)
    {
        mVehicleState.mIsParked = parked;
    }

    // 0x82B7AD10
    void SetBackingUp(bool backingUp)
    {
        mVehicleState.mIsBackingUp = backingUp;
    }

    // 0x82B52650
    void SetAlarming(bool alarming)
    {
        mVehicleState.mIsAlarming = alarming;
    }

    // 0x82B21C10
    void SetSkidding(bool skidding)
    {
        mVehicleState.mIsSkidding = skidding;
    }

    // 0x82B7BAC0
    void SetBreakingRules(bool breakingRules)
    {
        mVehicleState.mIsBreakingRules = breakingRules;
    }

    // 0x82B21C20
    void SetStoppingReason(Vehicle::eStopReason newStoppingReason)
    {
        mStoppingReason = newStoppingReason;
    }

    // 0x82B21C30
    void SetCurrentRAINItemType(pegasus::eRAINItemType currentRAINItemType)
    {
        mCurrentRAINItemType = currentRAINItemType;
    }

    // 0x82B21C40
    void SetCurrentRAINItemID(unsigned __int64 currentRAINItemID)
    {
        mCurrentRAINItemID = currentRAINItemID;
    }

    // 0x82B21C50
    void SetCurrentRAINItemPos(float currentRAINItemPos)
    {
        mCurrentRAINItemPos = currentRAINItemPos;
    }

    // 0x82B21C60
    void SetSuperRoadID(unsigned __int64 superRoadID)
    {
        mSuperRoadID = superRoadID;
    }

    // 0x82B21C70
    void SetSuperRoadPos(float superRoadPos)
    {
        mSuperRoadPos = superRoadPos;
    }

    // 0x82B21C80
    void SetRoadHorizontalPos(float horizontalRoadPos)
    {
        mHorizontalRoadPos = horizontalRoadPos;
    }

    // 0x82B21C90
    void SetRoadLane(unsigned int roadLane)
    {
        mRoadLane = roadLane;
    }

    // 0x82B7B6B0
    void SetBackupPos(float backupPos)
    {
        mBackupPos = backupPos;
    }

    // 0x82B21CA0
    void SetPullOverPos(float pullOverPos)
    {
        mPullOverPos = pullOverPos;
    }

    // 0x82B21CB0
    void SetChangeToLane(unsigned int changeToLane)
    {
        mChangeToLane = changeToLane;
    }

    // 0x82B21CC0
    void SetRegisteredInParkingLane(bool registeredInParkingLane)
    {
        mRegisteredInParkingLane = registeredInParkingLane;
    }

    // 0x82B21CD0
    void SetLaneChangePassagePos(float laneChangePassagePos)
    {
        mLaneChangePassagePos = laneChangePassagePos;
    }

    // 0x82B21CE0
    void SetIntersectionID(unsigned __int64 intersectionID)
    {
        mIntersectionID = intersectionID;
    }

    // 0x82B21CF0
    void SetRegisteredInIntersection(bool registeredInIntersection)
    {
        mRegisteredInIntersection = registeredInIntersection;
    }

    void SetIntersectionPassagePos(float);

    // 0x82B21D00
    void SetIntersectionPassageIndex(int intersectionPassageIndex)
    {
        mIntersectionPassageIndex = intersectionPassageIndex;
    }

    void SetOffsetFromLane(float);

    // 0x82B21D10
    void SetDefaultAcceleration(float defaultAcceleration)
    {
        mDefaultAcceleration = defaultAcceleration;
    }

    // 0x82B21D20
    void SetSpeedLimitDelta(float speedLimitDelta)
    {
        mSpeedLimitDelta = speedLimitDelta;
    }

    // 0x82B21D30
    void SetCurrentSpeedLimit(float currentSpeedLimit)
    {
        mCurrentSpeedLimit = currentSpeedLimit;
    }

    // 0x82B21D40
    void SetMinLaneChangeDistanceFactor(float minLaneChangeDistanceFactor)
    {
        mMinLaneChangeDistanceFactor = minLaneChangeDistanceFactor;
    }

    // 0x82B21D50
    void SetMinDistanceToIntersections(float minDistanceToIntersections)
    {
        mMinDistanceToIntersections = minDistanceToIntersections;
    }

    // 0x82B21D60
    void SetMinDistanceToFrontVehicles(float minDistanceToFrontVehicles)
    {
        mMinDistanceToFrontVehicles = minDistanceToFrontVehicles;
    }

    // 0x82B21D70
    void SetMinDistanceToFrontEntities(float minDistanceToFrontEntities)
    {
        mMinDistanceToFrontEntities = minDistanceToFrontEntities;
    }

    // 0x82B21D80
    void SetMinDistanceToParkingPos(float minDistanceToParkingPos)
    {
        mMinDistanceToParkingPos = minDistanceToParkingPos;
    }

    // 0x82B21D90
    void SetVisionExtensionMaxScaleFactor(float VisionExtensionMaxScaleFactor)
    {
        mVisionExtensionMaxScaleFactor = VisionExtensionMaxScaleFactor;
    }

    // 0x82B21DA0
    void SetVisionStandardScaleFactor(float VisionStandardScaleFactor)
    {
        mVisionStandardScaleFactor = VisionStandardScaleFactor;
    }

    // 0x82B21DB0
    void SetEntityInVision(bool entityInVision)
    {
        mEntityInVision = entityInVision;
    }

    // 0x82B27C90
    void SetNearestPointInVision(const LivingWorld::tVehicleVisionCheckingPoint &nearestPointInVision)
    {
        mNearestPointInVision = nearestPointInVision;
    }

    // 0x82B21DC0
    void SetTravelIntent(bool travelIntent)
    {
        mTravelIntent = travelIntent;
    }

    // 0x82B21DD0
    void SetForceStopping(bool forceStopping)
    {
        mForceStopping = forceStopping;
    }

    // 0x82B21DE0
    void SetForceNewBehaviours(bool forceNewBehaviours)
    {
        mForceNewBehaviours = forceNewBehaviours;
    }

    void SetForceNewAction(bool);

    // 0x82B21DF0
    void SetNewActionDecision(Vehicle::eAction newActionDecision)
    {
        mNewActionDecision = newActionDecision;
    }

    // 0x82B21E00
    void SetLightsStatus(unsigned char newLightsStatus)
    {
        mLightsStatus = newLightsStatus;
    }

    // 0x82B21E10
    void SetVehicleWaitingTimer(float vehicleWaitingTimer)
    {
        mVehicleWaitingTimer = vehicleWaitingTimer;
    }

    // 0x82B21E20
    void SetEntityWaitingTimer(float entityWaitingTimer)
    {
        mEntityWaitingTimer = entityWaitingTimer;
    }

    // 0x82B52660
    void SetParkingTimer(float parkingTimer)
    {
        mParkingTimer = parkingTimer;
    }

    // 0x82B52670
    void SetAlarmTimer(float alarmTimer)
    {
        mAlarmTimer = alarmTimer;
    }

    // 0x82B21E30
    void SetSignalBlinkTimer(float signalBlinkTimer)
    {
        mSignalBlinkTimer = signalBlinkTimer;
    }

    virtual void PreStateGraphUpdate(const float dT);

    virtual void UpdateState(const float dT);

    void UpdateTargetRAINInfo(const float dT);

    virtual void UpdateTargetTransform(const float dT);

    void GetWheelAdjustedTransform(const Vehicle::tWheelTransformInfo &wheelTransformInfo, const rw::math::vpu::Matrix44Affine &transform, rw::math::vpu::Matrix44Affine &newTransform, rw::math::vpu::Vector3 &wheelHeading);

    void FillOnSuperRoadWheelTransformInfo(LivingWorld::RAIN::SuperRoad *pSuperRoad, const rw::math::vpu::Matrix44Affine &defaultTransform, float chassisSuperRoadPos, unsigned int lane, Vehicle::tWheelTransformInfo &wheelTransformInfo);

    void FillOnDynCurveWheelTransformInfo(const LivingWorld::RAIN::DynCurve *pCurve, float chassisCurvePos, Vehicle::tWheelTransformInfo &wheelTransformInfo);

    void FillOnCurveWheelTransformInfo(const LivingWorld::RAIN::Curve *pCurve, float chassisCurvePos, Vehicle::tWheelTransformInfo &wheelTransformInfo);

    void UpdateOnFollowLaneTargetTransform(const float dT, Vehicle::tWheelTransformInfo &wheelTransformInfo, LivingWorld::RAIN::Road *pRoad);

    void UpdateOnLaneChangeTargetTransform(const float dT, Vehicle::tWheelTransformInfo &wheelTransformInfo, LivingWorld::RAIN::Road *pRoad);

    void UpdateOnIntersectionTargetTransform(const float dT, Vehicle::tWheelTransformInfo &wheelTransformInfo, LivingWorld::RAIN::Intersection *pIntersection);

    void FillLaneChangePassageCurveParams(LivingWorld::RAIN::SuperRoad *pSuperRoad, LivingWorld::RAIN::DynPassage &laneChangePassage);

    // 0x82E481E0
    const tVehicleStateOut &GetVehicleState()
    {
        return mVehicleState;
    }

    void UpdateVehicleNavRigValidator();

    // 0x82B21E40
    const Vehicle::tVehicleNavRigValidator &GetNavRigValidator() const
    {
        return mVehicleNavRigValidator;
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_ENTITY_VEHICLE_VEHICLE_H
