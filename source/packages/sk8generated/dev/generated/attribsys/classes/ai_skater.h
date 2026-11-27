// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::ai_skater: generated accessors for the "ai_skater" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AI_SKATER_H
#define GENERATED_ATTRIBSYS_CLASSES_AI_SKATER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/aud_playlists_hash.h"
namespace Attrib {
namespace Gen {

/// Behaviour tuning of AI skaters: path following (look-ahead frames, path search radius, path join
/// and leave thresholds, path deviations that make them brake or push), obstacle avoidance (angles,
/// radii, critical distances), rubber banding against the player (separation distances, time
/// differences, scales while the player wipes out in follow-me and race challenges), wipeout
/// durations and speed adjustments on steep slopes; held by Sk8::GlobalAttributeCollection
/// (ai_skater_default); all its attributes are layout attributes.
class ai_skater : private Attrib::Instance
{
    typedef float TypeOf_AirDeviationForMaxTurnDegrees;
    typedef float TypeOf_AirDeviationForMinTurnDegrees;
    typedef float TypeOf_AvoidanceAngleInDegrees;
    typedef float TypeOf_AvoidanceAngleInDegreesClose;
    typedef float TypeOf_AvoidanceMaxExtraSpeed;
    typedef float TypeOf_AvoidanceMinDistanceCriticalToAvoid;
    typedef float TypeOf_AvoidanceMinDistanceCriticalToAvoidForSmallAngle;
    typedef float TypeOf_AvoidanceMinDistanceCriticalToAvoidSmallAngle;
    typedef float TypeOf_AvoidanceMinDistanceToAvoidObstacle;
    typedef float TypeOf_AvoidanceMinPassByDistance;
    typedef float TypeOf_AvoidanceRadius;
    typedef float TypeOf_AvoidanceRadiusClose;
    typedef float TypeOf_AvoidanceSpeedAdjustment;
    typedef float TypeOf_FullBrakeThreshold;
    typedef float TypeOf_FullTurnThreshold;
    typedef float TypeOf_LocalSkaterRadius;
    typedef int TypeOf_LookAheadFarFrameAmount;
    typedef int TypeOf_LookAheadSoonFrameAmount;
    typedef int TypeOf_LookAheadSpeedFrameAmount;
    typedef float TypeOf_ManualAmount;
    typedef float TypeOf_MaximumDistanceForUsingPathOrientation;
    typedef float TypeOf_MaximumDistanceForUsingPathSpeed;
    typedef float TypeOf_MaximumPathDeviationForBrake;
    typedef float TypeOf_MaximumPathDeviationForPush;
    typedef float TypeOf_MaxRubberBandingScaleDuringPlayerWipeoutInFollowMe;
    typedef float TypeOf_MaxRubberBandingScaleDuringPlayerWipeoutInRace;
    typedef float TypeOf_MaxWipeoutDurationInSeconds;
    typedef float TypeOf_MaxWipeoutDurationInSecondsInFollowChallenge;
    typedef float TypeOf_MaxWipeoutDurationInSecondsInRaceChallenge;
    typedef float TypeOf_MinimumSpeedToGetToPath;
    typedef float TypeOf_PathJoinThreshold;
    typedef float TypeOf_PathLeaveThreshold;
    typedef float TypeOf_RadiusForPathSearch;
    typedef float TypeOf_RubberBandingAdjustmentFraction;
    typedef float TypeOf_SeperationDistanceForMaxRubberBanding;
    typedef float TypeOf_SeperationDistanceForMinRubberBanding;
    typedef float TypeOf_SignificantBrakingFraction;
    typedef float TypeOf_SignificantBrakingFractionSteepScalar;
    typedef float TypeOf_SignificantSpeedupFraction;
    typedef float TypeOf_SignificantSpeedupFractionSteepScalar;
    typedef float TypeOf_SignificantSpeedupFractionTrickApproach;
    typedef float TypeOf_SkaterSpeedAdjustmentFraction;
    typedef float TypeOf_SteepDownGradient;
    typedef float TypeOf_SteepUpGradient;
    typedef float TypeOf_TimeDiffForMaxRubberBanding;
    typedef float TypeOf_TimeDiffForMinRubberBanding;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float SeperationDistanceForMinRubberBanding;
        float MaximumDistanceForUsingPathOrientation;
        float AvoidanceMinDistanceCriticalToAvoidSmallAngle;
        float SignificantSpeedupFraction;
        float SignificantSpeedupFractionSteepScalar;
        float SeperationDistanceForMaxRubberBanding;
        float ManualAmount;
        float FullTurnThreshold;
        float AirDeviationForMinTurnDegrees;
        int LookAheadSpeedFrameAmount;
        float PathJoinThreshold;
        float AvoidanceMaxExtraSpeed;
        float AvoidanceMinDistanceCriticalToAvoid;
        float SkaterSpeedAdjustmentFraction;
        float TimeDiffForMinRubberBanding;
        int LookAheadSoonFrameAmount;
        float LocalSkaterRadius;
        float AvoidanceAngleInDegreesClose;
        float AvoidanceAngleInDegrees;
        float AvoidanceMinDistanceToAvoidObstacle;
        float MaxWipeoutDurationInSecondsInRaceChallenge;
        float AvoidanceMinDistanceCriticalToAvoidForSmallAngle;
        float SignificantBrakingFractionSteepScalar;
        float SteepUpGradient;
        float AvoidanceSpeedAdjustment;
        int LookAheadFarFrameAmount;
        float MaxWipeoutDurationInSecondsInFollowChallenge;
        float MaximumPathDeviationForPush;
        float SignificantBrakingFraction;
        float RubberBandingAdjustmentFraction;
        float SteepDownGradient;
        float MinimumSpeedToGetToPath;
        float MaxWipeoutDurationInSeconds;
        float FullBrakeThreshold;
        float TimeDiffForMaxRubberBanding;
        float SignificantSpeedupFractionTrickApproach;
        float AvoidanceRadiusClose;
        float MaximumPathDeviationForBrake;
        float AvoidanceRadius;
        float MaximumDistanceForUsingPathSpeed;
        float RadiusForPathSearch;
        float AirDeviationForMaxTurnDegrees;
        float MaxRubberBandingScaleDuringPlayerWipeoutInFollowMe;
        float PathLeaveThreshold;
        float MaxRubberBandingScaleDuringPlayerWipeoutInRace;
        float AvoidanceMinPassByDistance;
    };

    // 0x830A2600
    static unsigned __int64 ClassKey()
    {
        return 0xCB59C2182C87F89Full;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ADBC0
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::ai_skater");
    }

    static void operator delete(void *, void *);

    // 0x830ADC38
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::ai_skater");
    }

    // 0x830ADCB8
    ai_skater(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ai_skater(const Attrib::RefSpec &, unsigned int);

    ai_skater(const Attrib::Instance &);

    ai_skater(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A25F8
    ~ai_skater()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const ai_skater &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const ai_skater &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const ai_skater &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    // 0x827FF5E0
    const float &AirDeviationForMaxTurnDegrees() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirDeviationForMaxTurnDegrees;
    }

    bool AirDeviationForMaxTurnDegrees(float &) const;

    bool AirDeviationForMaxTurnDegrees(Attrib::TAttrib<float> &) const;

    bool Set_AirDeviationForMaxTurnDegrees(const float &);

    // 0x827FF5F0
    const float &AirDeviationForMinTurnDegrees() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirDeviationForMinTurnDegrees;
    }

    bool AirDeviationForMinTurnDegrees(float &) const;

    bool AirDeviationForMinTurnDegrees(Attrib::TAttrib<float> &) const;

    bool Set_AirDeviationForMinTurnDegrees(const float &);

    // 0x827FF600
    const float &AvoidanceAngleInDegrees() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceAngleInDegrees;
    }

    bool AvoidanceAngleInDegrees(float &) const;

    bool AvoidanceAngleInDegrees(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceAngleInDegrees(const float &);

    // 0x827FF610
    const float &AvoidanceAngleInDegreesClose() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceAngleInDegreesClose;
    }

    bool AvoidanceAngleInDegreesClose(float &) const;

    bool AvoidanceAngleInDegreesClose(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceAngleInDegreesClose(const float &);

    // 0x827FF620
    const float &AvoidanceMaxExtraSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceMaxExtraSpeed;
    }

    bool AvoidanceMaxExtraSpeed(float &) const;

    bool AvoidanceMaxExtraSpeed(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceMaxExtraSpeed(const float &);

    // 0x827FF630
    const float &AvoidanceMinDistanceCriticalToAvoid() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceMinDistanceCriticalToAvoid;
    }

    bool AvoidanceMinDistanceCriticalToAvoid(float &) const;

    bool AvoidanceMinDistanceCriticalToAvoid(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceMinDistanceCriticalToAvoid(const float &);

    // 0x827FF640
    const float &AvoidanceMinDistanceCriticalToAvoidForSmallAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceMinDistanceCriticalToAvoidForSmallAngle;
    }

    bool AvoidanceMinDistanceCriticalToAvoidForSmallAngle(float &) const;

    bool AvoidanceMinDistanceCriticalToAvoidForSmallAngle(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceMinDistanceCriticalToAvoidForSmallAngle(const float &);

    // 0x827FF650
    const float &AvoidanceMinDistanceCriticalToAvoidSmallAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceMinDistanceCriticalToAvoidSmallAngle;
    }

    bool AvoidanceMinDistanceCriticalToAvoidSmallAngle(float &) const;

    bool AvoidanceMinDistanceCriticalToAvoidSmallAngle(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceMinDistanceCriticalToAvoidSmallAngle(const float &);

    const float &AvoidanceMinDistanceToAvoidObstacle() const;

    bool AvoidanceMinDistanceToAvoidObstacle(float &) const;

    bool AvoidanceMinDistanceToAvoidObstacle(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceMinDistanceToAvoidObstacle(const float &);

    const float &AvoidanceMinPassByDistance() const;

    bool AvoidanceMinPassByDistance(float &) const;

    bool AvoidanceMinPassByDistance(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceMinPassByDistance(const float &);

    // 0x827FF660
    const float &AvoidanceRadius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceRadius;
    }

    bool AvoidanceRadius(float &) const;

    bool AvoidanceRadius(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceRadius(const float &);

    // 0x827FF670
    const float &AvoidanceRadiusClose() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceRadiusClose;
    }

    bool AvoidanceRadiusClose(float &) const;

    bool AvoidanceRadiusClose(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceRadiusClose(const float &);

    // 0x827FF680
    const float &AvoidanceSpeedAdjustment() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AvoidanceSpeedAdjustment;
    }

    bool AvoidanceSpeedAdjustment(float &) const;

    bool AvoidanceSpeedAdjustment(Attrib::TAttrib<float> &) const;

    bool Set_AvoidanceSpeedAdjustment(const float &);

    // 0x827FF690
    const float &FullBrakeThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FullBrakeThreshold;
    }

    bool FullBrakeThreshold(float &) const;

    bool FullBrakeThreshold(Attrib::TAttrib<float> &) const;

    bool Set_FullBrakeThreshold(const float &);

    // 0x827FF6A0
    const float &FullTurnThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FullTurnThreshold;
    }

    bool FullTurnThreshold(float &) const;

    bool FullTurnThreshold(Attrib::TAttrib<float> &) const;

    bool Set_FullTurnThreshold(const float &);

    // 0x827FF6B0
    const float &LocalSkaterRadius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LocalSkaterRadius;
    }

    bool LocalSkaterRadius(float &) const;

    bool LocalSkaterRadius(Attrib::TAttrib<float> &) const;

    bool Set_LocalSkaterRadius(const float &);

    const int &LookAheadFarFrameAmount() const;

    bool LookAheadFarFrameAmount(int &) const;

    bool LookAheadFarFrameAmount(Attrib::TAttrib<int> &) const;

    bool Set_LookAheadFarFrameAmount(const int &);

    const int &LookAheadSoonFrameAmount() const;

    bool LookAheadSoonFrameAmount(int &) const;

    bool LookAheadSoonFrameAmount(Attrib::TAttrib<int> &) const;

    bool Set_LookAheadSoonFrameAmount(const int &);

    const int &LookAheadSpeedFrameAmount() const;

    bool LookAheadSpeedFrameAmount(int &) const;

    bool LookAheadSpeedFrameAmount(Attrib::TAttrib<int> &) const;

    bool Set_LookAheadSpeedFrameAmount(const int &);

    // 0x827FF6C0
    const float &ManualAmount() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualAmount;
    }

    bool ManualAmount(float &) const;

    bool ManualAmount(Attrib::TAttrib<float> &) const;

    bool Set_ManualAmount(const float &);

    // 0x827FF6D0
    const float &MaximumDistanceForUsingPathOrientation() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaximumDistanceForUsingPathOrientation;
    }

    bool MaximumDistanceForUsingPathOrientation(float &) const;

    bool MaximumDistanceForUsingPathOrientation(Attrib::TAttrib<float> &) const;

    bool Set_MaximumDistanceForUsingPathOrientation(const float &);

    // 0x827FF6E0
    const float &MaximumDistanceForUsingPathSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaximumDistanceForUsingPathSpeed;
    }

    bool MaximumDistanceForUsingPathSpeed(float &) const;

    bool MaximumDistanceForUsingPathSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaximumDistanceForUsingPathSpeed(const float &);

    // 0x827FF6F0
    const float &MaximumPathDeviationForBrake() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaximumPathDeviationForBrake;
    }

    bool MaximumPathDeviationForBrake(float &) const;

    bool MaximumPathDeviationForBrake(Attrib::TAttrib<float> &) const;

    bool Set_MaximumPathDeviationForBrake(const float &);

    // 0x827FF700
    const float &MaximumPathDeviationForPush() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaximumPathDeviationForPush;
    }

    bool MaximumPathDeviationForPush(float &) const;

    bool MaximumPathDeviationForPush(Attrib::TAttrib<float> &) const;

    bool Set_MaximumPathDeviationForPush(const float &);

    // 0x827FF710
    const float &MaxRubberBandingScaleDuringPlayerWipeoutInFollowMe() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxRubberBandingScaleDuringPlayerWipeoutInFollowMe;
    }

    bool MaxRubberBandingScaleDuringPlayerWipeoutInFollowMe(float &) const;

    bool MaxRubberBandingScaleDuringPlayerWipeoutInFollowMe(Attrib::TAttrib<float> &) const;

    bool Set_MaxRubberBandingScaleDuringPlayerWipeoutInFollowMe(const float &);

    // 0x827FF720
    const float &MaxRubberBandingScaleDuringPlayerWipeoutInRace() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxRubberBandingScaleDuringPlayerWipeoutInRace;
    }

    bool MaxRubberBandingScaleDuringPlayerWipeoutInRace(float &) const;

    bool MaxRubberBandingScaleDuringPlayerWipeoutInRace(Attrib::TAttrib<float> &) const;

    bool Set_MaxRubberBandingScaleDuringPlayerWipeoutInRace(const float &);

    // 0x827FF730
    const float &MaxWipeoutDurationInSeconds() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxWipeoutDurationInSeconds;
    }

    bool MaxWipeoutDurationInSeconds(float &) const;

    bool MaxWipeoutDurationInSeconds(Attrib::TAttrib<float> &) const;

    bool Set_MaxWipeoutDurationInSeconds(const float &);

    // 0x827FF740
    const float &MaxWipeoutDurationInSecondsInFollowChallenge() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxWipeoutDurationInSecondsInFollowChallenge;
    }

    bool MaxWipeoutDurationInSecondsInFollowChallenge(float &) const;

    bool MaxWipeoutDurationInSecondsInFollowChallenge(Attrib::TAttrib<float> &) const;

    bool Set_MaxWipeoutDurationInSecondsInFollowChallenge(const float &);

    // 0x827FF750
    const float &MaxWipeoutDurationInSecondsInRaceChallenge() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxWipeoutDurationInSecondsInRaceChallenge;
    }

    bool MaxWipeoutDurationInSecondsInRaceChallenge(float &) const;

    bool MaxWipeoutDurationInSecondsInRaceChallenge(Attrib::TAttrib<float> &) const;

    bool Set_MaxWipeoutDurationInSecondsInRaceChallenge(const float &);

    // 0x827FF760
    const float &MinimumSpeedToGetToPath() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinimumSpeedToGetToPath;
    }

    bool MinimumSpeedToGetToPath(float &) const;

    bool MinimumSpeedToGetToPath(Attrib::TAttrib<float> &) const;

    bool Set_MinimumSpeedToGetToPath(const float &);

    // 0x827FF770
    const float &PathJoinThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PathJoinThreshold;
    }

    bool PathJoinThreshold(float &) const;

    bool PathJoinThreshold(Attrib::TAttrib<float> &) const;

    bool Set_PathJoinThreshold(const float &);

    // 0x827FF780
    const float &PathLeaveThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PathLeaveThreshold;
    }

    bool PathLeaveThreshold(float &) const;

    bool PathLeaveThreshold(Attrib::TAttrib<float> &) const;

    bool Set_PathLeaveThreshold(const float &);

    // 0x827FF790
    const float &RadiusForPathSearch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RadiusForPathSearch;
    }

    bool RadiusForPathSearch(float &) const;

    bool RadiusForPathSearch(Attrib::TAttrib<float> &) const;

    bool Set_RadiusForPathSearch(const float &);

    // 0x827FF7A0
    const float &RubberBandingAdjustmentFraction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RubberBandingAdjustmentFraction;
    }

    bool RubberBandingAdjustmentFraction(float &) const;

    bool RubberBandingAdjustmentFraction(Attrib::TAttrib<float> &) const;

    bool Set_RubberBandingAdjustmentFraction(const float &);

    // 0x827FF7B0
    const float &SeperationDistanceForMaxRubberBanding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SeperationDistanceForMaxRubberBanding;
    }

    bool SeperationDistanceForMaxRubberBanding(float &) const;

    bool SeperationDistanceForMaxRubberBanding(Attrib::TAttrib<float> &) const;

    bool Set_SeperationDistanceForMaxRubberBanding(const float &);

    // 0x827FF7C0
    const float &SeperationDistanceForMinRubberBanding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SeperationDistanceForMinRubberBanding;
    }

    bool SeperationDistanceForMinRubberBanding(float &) const;

    bool SeperationDistanceForMinRubberBanding(Attrib::TAttrib<float> &) const;

    bool Set_SeperationDistanceForMinRubberBanding(const float &);

    const float &SignificantBrakingFraction() const;

    bool SignificantBrakingFraction(float &) const;

    bool SignificantBrakingFraction(Attrib::TAttrib<float> &) const;

    bool Set_SignificantBrakingFraction(const float &);

    const float &SignificantBrakingFractionSteepScalar() const;

    bool SignificantBrakingFractionSteepScalar(float &) const;

    bool SignificantBrakingFractionSteepScalar(Attrib::TAttrib<float> &) const;

    bool Set_SignificantBrakingFractionSteepScalar(const float &);

    const float &SignificantSpeedupFraction() const;

    bool SignificantSpeedupFraction(float &) const;

    bool SignificantSpeedupFraction(Attrib::TAttrib<float> &) const;

    bool Set_SignificantSpeedupFraction(const float &);

    const float &SignificantSpeedupFractionSteepScalar() const;

    bool SignificantSpeedupFractionSteepScalar(float &) const;

    bool SignificantSpeedupFractionSteepScalar(Attrib::TAttrib<float> &) const;

    bool Set_SignificantSpeedupFractionSteepScalar(const float &);

    const float &SignificantSpeedupFractionTrickApproach() const;

    bool SignificantSpeedupFractionTrickApproach(float &) const;

    bool SignificantSpeedupFractionTrickApproach(Attrib::TAttrib<float> &) const;

    bool Set_SignificantSpeedupFractionTrickApproach(const float &);

    // 0x827FF7D0
    const float &SkaterSpeedAdjustmentFraction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SkaterSpeedAdjustmentFraction;
    }

    bool SkaterSpeedAdjustmentFraction(float &) const;

    bool SkaterSpeedAdjustmentFraction(Attrib::TAttrib<float> &) const;

    bool Set_SkaterSpeedAdjustmentFraction(const float &);

    const float &SteepDownGradient() const;

    bool SteepDownGradient(float &) const;

    bool SteepDownGradient(Attrib::TAttrib<float> &) const;

    bool Set_SteepDownGradient(const float &);

    const float &SteepUpGradient() const;

    bool SteepUpGradient(float &) const;

    bool SteepUpGradient(Attrib::TAttrib<float> &) const;

    bool Set_SteepUpGradient(const float &);

    // 0x827FF7E0
    const float &TimeDiffForMaxRubberBanding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TimeDiffForMaxRubberBanding;
    }

    bool TimeDiffForMaxRubberBanding(float &) const;

    bool TimeDiffForMaxRubberBanding(Attrib::TAttrib<float> &) const;

    bool Set_TimeDiffForMaxRubberBanding(const float &);

    // 0x827FF7F0
    const float &TimeDiffForMinRubberBanding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TimeDiffForMinRubberBanding;
    }

    bool TimeDiffForMinRubberBanding(float &) const;

    bool TimeDiffForMinRubberBanding(Attrib::TAttrib<float> &) const;

    bool Set_TimeDiffForMinRubberBanding(const float &);

private:
    static unsigned int GetLayoutSize();

    static const ai_skater &ConvertFromInstance(const Attrib::Instance &);

    static ai_skater &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AI_SKATER_H
