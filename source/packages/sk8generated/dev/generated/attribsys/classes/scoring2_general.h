// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::scoring2_general: generated accessors for the "scoring2_general" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_SCORING2_GENERAL_H
#define GENERATED_ATTRIBSYS_CLASSES_SCORING2_GENERAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/scoring2_general_hash.h"
namespace Attrib {
namespace Gen {

/// General trick scoring tuning: air height and distance and grind distance ranges, manual minimum
/// speed, duplicate trick and wipeout penalties, tap trick and tweak scaling, the line timer, the
/// momentum meter (points per second, multipliers and their thresholds) and the big trick and
/// sketchy landing thresholds.
class scoring2_general : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_DuplicateTrickPenalty;
    typedef float TypeOf_LineTimerMaxPoints;
    typedef float TypeOf_LineTimerPointsPerSecond;
    typedef float TypeOf_ManualMinSpeed;
    typedef float TypeOf_MaxAirHeight;
    typedef float TypeOf_MaxAirHorizontalDistance;
    typedef float TypeOf_MaxAirStepHeight;
    typedef float TypeOf_MaxGrindDistance;
    typedef float TypeOf_MinAirHeight;
    typedef float TypeOf_MinAirHorizontalDistance;
    typedef float TypeOf_MinAirStepHeight;
    typedef float TypeOf_MinGrindDistance;
    typedef int TypeOf_MinimumBankedPointsForBigTrick;
    typedef float TypeOf_MinSideSpeedForSketchyLanding;
    typedef float TypeOf_MomentumMeterFirstMultiplier;
    typedef float TypeOf_MomentumMeterFirstMultiplierPointThreshold;
    typedef float TypeOf_MomentumMeterMaxPoints;
    typedef float TypeOf_MomentumMeterMinSequenceScore;
    typedef float TypeOf_MomentumMeterPointsPerSecond;
    typedef float TypeOf_MomentumMeterSecondMultiplier;
    typedef float TypeOf_MomentumMeterSecondMultiplierPointThreshold;
    typedef float TypeOf_MomentumMeterThirdMultiplier;
    typedef float TypeOf_MomentumMeterThirdMultiplierPointThreshold;
    typedef Sk8::PointNegGraphData8 TypeOf_PointRateScalarVsBaseScore;
    typedef float TypeOf_TapTrickPointScalar;
    typedef float TypeOf_TweakThreshold;
    typedef float TypeOf_WipeoutSequencePenalty;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 DuplicateTrickPenalty;
        Sk8::PointNegGraphData8 PointRateScalarVsBaseScore;
        float MomentumMeterSecondMultiplier;
        float MaxAirHorizontalDistance;
        float WipeoutSequencePenalty;
        float MomentumMeterFirstMultiplier;
        float TapTrickPointScalar;
        float MaxAirHeight;
        float MomentumMeterMinSequenceScore;
        float MomentumMeterFirstMultiplierPointThreshold;
        float MinGrindDistance;
        float MinAirHorizontalDistance;
        float MinSideSpeedForSketchyLanding;
        float MinAirStepHeight;
        float MomentumMeterThirdMultiplier;
        float ManualMinSpeed;
        float MomentumMeterMaxPoints;
        float MomentumMeterPointsPerSecond;
        float MaxGrindDistance;
        float MinAirHeight;
        int MinimumBankedPointsForBigTrick;
        float LineTimerPointsPerSecond;
        float MaxAirStepHeight;
        float TweakThreshold;
        float MomentumMeterThirdMultiplierPointThreshold;
        float MomentumMeterSecondMultiplierPointThreshold;
        float LineTimerMaxPoints;
    };

    // 0x82F89460
    static unsigned __int64 ClassKey()
    {
        return 0x349215E2E817703Cull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AD930
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::scoring2_general");
    }

    static void operator delete(void *, void *);

    // 0x830AD9A8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::scoring2_general");
    }

    // 0x82F8B350
    scoring2_general(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    scoring2_general(const Attrib::RefSpec &, unsigned int);

    scoring2_general(const Attrib::Instance &);

    scoring2_general(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82F89458
    ~scoring2_general()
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

    const scoring2_general &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const scoring2_general &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const scoring2_general &) const;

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

    // 0x82F8B3F0
    const Sk8::PointNegGraphData8 &DuplicateTrickPenalty() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DuplicateTrickPenalty;
    }

    bool DuplicateTrickPenalty(Sk8::PointNegGraphData8 &) const;

    bool DuplicateTrickPenalty(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_DuplicateTrickPenalty(const Sk8::PointNegGraphData8 &);

    // 0x82F8DB40
    const float &LineTimerMaxPoints() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LineTimerMaxPoints;
    }

    bool LineTimerMaxPoints(float &) const;

    bool LineTimerMaxPoints(Attrib::TAttrib<float> &) const;

    bool Set_LineTimerMaxPoints(const float &);

    // 0x82F8DB50
    const float &LineTimerPointsPerSecond() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->LineTimerPointsPerSecond;
    }

    bool LineTimerPointsPerSecond(float &) const;

    bool LineTimerPointsPerSecond(Attrib::TAttrib<float> &) const;

    bool Set_LineTimerPointsPerSecond(const float &);

    // 0x82F8B400
    const float &ManualMinSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualMinSpeed;
    }

    bool ManualMinSpeed(float &) const;

    bool ManualMinSpeed(Attrib::TAttrib<float> &) const;

    bool Set_ManualMinSpeed(const float &);

    // 0x838E62B8
    const float &MaxAirHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAirHeight;
    }

    bool MaxAirHeight(float &) const;

    bool MaxAirHeight(Attrib::TAttrib<float> &) const;

    bool Set_MaxAirHeight(const float &);

    // 0x838E6288
    const float &MaxAirHorizontalDistance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAirHorizontalDistance;
    }

    bool MaxAirHorizontalDistance(float &) const;

    bool MaxAirHorizontalDistance(Attrib::TAttrib<float> &) const;

    bool Set_MaxAirHorizontalDistance(const float &);

    // 0x838E62E8
    const float &MaxAirStepHeight() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxAirStepHeight;
    }

    bool MaxAirStepHeight(float &) const;

    bool MaxAirStepHeight(Attrib::TAttrib<float> &) const;

    bool Set_MaxAirStepHeight(const float &);

    // 0x838E6318
    const float &MaxGrindDistance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxGrindDistance;
    }

    bool MaxGrindDistance(float &) const;

    bool MaxGrindDistance(Attrib::TAttrib<float> &) const;

    bool Set_MaxGrindDistance(const float &);

    const float &MinAirHeight() const;

    bool MinAirHeight(float &) const;

    bool MinAirHeight(Attrib::TAttrib<float> &) const;

    bool Set_MinAirHeight(const float &);

    const float &MinAirHorizontalDistance() const;

    bool MinAirHorizontalDistance(float &) const;

    bool MinAirHorizontalDistance(Attrib::TAttrib<float> &) const;

    bool Set_MinAirHorizontalDistance(const float &);

    const float &MinAirStepHeight() const;

    bool MinAirStepHeight(float &) const;

    bool MinAirStepHeight(Attrib::TAttrib<float> &) const;

    bool Set_MinAirStepHeight(const float &);

    const float &MinGrindDistance() const;

    bool MinGrindDistance(float &) const;

    bool MinGrindDistance(Attrib::TAttrib<float> &) const;

    bool Set_MinGrindDistance(const float &);

    // 0x827FE9B0
    const int &MinimumBankedPointsForBigTrick() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinimumBankedPointsForBigTrick;
    }

    bool MinimumBankedPointsForBigTrick(int &) const;

    bool MinimumBankedPointsForBigTrick(Attrib::TAttrib<int> &) const;

    bool Set_MinimumBankedPointsForBigTrick(const int &);

    // 0x82F8B410
    const float &MinSideSpeedForSketchyLanding() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinSideSpeedForSketchyLanding;
    }

    bool MinSideSpeedForSketchyLanding(float &) const;

    bool MinSideSpeedForSketchyLanding(Attrib::TAttrib<float> &) const;

    bool Set_MinSideSpeedForSketchyLanding(const float &);

    // 0x82F8B420
    const float &MomentumMeterFirstMultiplier() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterFirstMultiplier;
    }

    bool MomentumMeterFirstMultiplier(float &) const;

    bool MomentumMeterFirstMultiplier(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterFirstMultiplier(const float &);

    // 0x82F8B430
    const float &MomentumMeterFirstMultiplierPointThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterFirstMultiplierPointThreshold;
    }

    bool MomentumMeterFirstMultiplierPointThreshold(float &) const;

    bool MomentumMeterFirstMultiplierPointThreshold(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterFirstMultiplierPointThreshold(const float &);

    // 0x82F8B8C0
    const float &MomentumMeterMaxPoints() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterMaxPoints;
    }

    bool MomentumMeterMaxPoints(float &) const;

    bool MomentumMeterMaxPoints(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterMaxPoints(const float &);

    // 0x82F8B440
    const float &MomentumMeterMinSequenceScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterMinSequenceScore;
    }

    bool MomentumMeterMinSequenceScore(float &) const;

    bool MomentumMeterMinSequenceScore(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterMinSequenceScore(const float &);

    // 0x82F8B8D0
    const float &MomentumMeterPointsPerSecond() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterPointsPerSecond;
    }

    bool MomentumMeterPointsPerSecond(float &) const;

    bool MomentumMeterPointsPerSecond(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterPointsPerSecond(const float &);

    // 0x82F8B450
    const float &MomentumMeterSecondMultiplier() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterSecondMultiplier;
    }

    bool MomentumMeterSecondMultiplier(float &) const;

    bool MomentumMeterSecondMultiplier(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterSecondMultiplier(const float &);

    // 0x82F8B460
    const float &MomentumMeterSecondMultiplierPointThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterSecondMultiplierPointThreshold;
    }

    bool MomentumMeterSecondMultiplierPointThreshold(float &) const;

    bool MomentumMeterSecondMultiplierPointThreshold(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterSecondMultiplierPointThreshold(const float &);

    // 0x82F8B470
    const float &MomentumMeterThirdMultiplier() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterThirdMultiplier;
    }

    bool MomentumMeterThirdMultiplier(float &) const;

    bool MomentumMeterThirdMultiplier(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterThirdMultiplier(const float &);

    // 0x82F8B480
    const float &MomentumMeterThirdMultiplierPointThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MomentumMeterThirdMultiplierPointThreshold;
    }

    bool MomentumMeterThirdMultiplierPointThreshold(float &) const;

    bool MomentumMeterThirdMultiplierPointThreshold(Attrib::TAttrib<float> &) const;

    bool Set_MomentumMeterThirdMultiplierPointThreshold(const float &);

    // 0x82F8B490
    const Sk8::PointNegGraphData8 &PointRateScalarVsBaseScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PointRateScalarVsBaseScore;
    }

    bool PointRateScalarVsBaseScore(Sk8::PointNegGraphData8 &) const;

    bool PointRateScalarVsBaseScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_PointRateScalarVsBaseScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8B4A0
    const float &TapTrickPointScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TapTrickPointScalar;
    }

    bool TapTrickPointScalar(float &) const;

    bool TapTrickPointScalar(Attrib::TAttrib<float> &) const;

    bool Set_TapTrickPointScalar(const float &);

    // 0x82F8B4B0
    const float &TweakThreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TweakThreshold;
    }

    bool TweakThreshold(float &) const;

    bool TweakThreshold(Attrib::TAttrib<float> &) const;

    bool Set_TweakThreshold(const float &);

    // 0x82F8B4C0
    const float &WipeoutSequencePenalty() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WipeoutSequencePenalty;
    }

    bool WipeoutSequencePenalty(float &) const;

    bool WipeoutSequencePenalty(Attrib::TAttrib<float> &) const;

    bool Set_WipeoutSequencePenalty(const float &);

private:
    static unsigned int GetLayoutSize();

    static const scoring2_general &ConvertFromInstance(const Attrib::Instance &);

    static scoring2_general &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_SCORING2_GENERAL_H
