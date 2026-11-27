// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::scoring2_states: generated accessors for the "scoring2_states" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_SCORING2_STATES_H
#define GENERATED_ATTRIBSYS_CLASSES_SCORING2_STATES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "be/be_game.h"
namespace Attrib {
namespace Gen {

/// Scoring of trick states: the points for airs (height, travel, flips, spins, grab time), grinds,
/// manuals, powerslides and ground grabs (time and distance), revert points, the bonus scales for
/// airs taken off from or landed into other states, and the line and momentum countdowns; read by
/// Sk8::Score::ScoreModule, Sk8::Score::Nursary and Sk8::AIPath::PathManager.
class scoring2_states : private Attrib::Instance
{
    typedef float TypeOf_AdditionalMinTrickTimeForTappedGrabTransitions;
    typedef float TypeOf_AirFromFakieBonusScale;
    typedef float TypeOf_AirFromGrindBonusScale;
    typedef float TypeOf_AirFromManualBonusScale;
    typedef float TypeOf_AirFromStationaryBonusScale;
    typedef float TypeOf_AirFromSwitchBonusScale;
    typedef Sk8::PointNegGraphData8 TypeOf_AirGrabTimeScore;
    typedef Sk8::PointNegGraphData8 TypeOf_AirHeightToPeak;
    typedef Sk8::PointNegGraphData8 TypeOf_AirHorizontalTravel;
    typedef float TypeOf_AirLaunchMinGroundSpeedForNonStationary;
    typedef float TypeOf_AirLineCountdown;
    typedef float TypeOf_AirMomentumCountdown;
    typedef Sk8::PointNegGraphData8 TypeOf_AirPlayerSpin;
    typedef float TypeOf_AirPointsPerFlip;
    typedef float TypeOf_AirThresholdFor180Spins;
    typedef float TypeOf_AirThresholdFor360BoardFlips;
    typedef float TypeOf_AirThresholdFor360PlayerFlips;
    typedef float TypeOf_AirToFakieBonusScale;
    typedef float TypeOf_AirToGrindBonusScale;
    typedef float TypeOf_AirToManualBonusScale;
    typedef float TypeOf_AirToSketchyLandingPointScale;
    typedef float TypeOf_AirToSwitchedBonusScale;
    typedef Sk8::PointNegGraphData8 TypeOf_AirTotalHeightGain;
    typedef Sk8::PointNegGraphData8 TypeOf_GrindLengthScore;
    typedef float TypeOf_GrindLineCountdown;
    typedef float TypeOf_GrindMomentumCountdown;
    typedef Sk8::PointNegGraphData8 TypeOf_GrindTimeScore;
    typedef Sk8::PointNegGraphData8 TypeOf_GroundGrabDistScore;
    typedef Sk8::PointNegGraphData8 TypeOf_GroundGrabTimeScore;
    typedef float TypeOf_GroundTrickLineCountdown;
    typedef float TypeOf_GroundTrickMomentumCountdown;
    typedef Sk8::PointNegGraphData8 TypeOf_ManualDistScore;
    typedef Sk8::PointNegGraphData8 TypeOf_ManualTimeScore;
    typedef float TypeOf_MaxSecondsGroundSequenceMaintainsLine;
    typedef Sk8::PointNegGraphData8 TypeOf_PowerslideTimeScore;
    typedef Sk8::PointNegGraphData8 TypeOf_PoweslideDistScore;
    typedef float TypeOf_RevertPoints;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointNegGraphData8 ManualTimeScore;
        Sk8::PointNegGraphData8 PoweslideDistScore;
        Sk8::PointNegGraphData8 AirHorizontalTravel;
        Sk8::PointNegGraphData8 AirGrabTimeScore;
        Sk8::PointNegGraphData8 GroundGrabTimeScore;
        Sk8::PointNegGraphData8 AirPlayerSpin;
        Sk8::PointNegGraphData8 ManualDistScore;
        Sk8::PointNegGraphData8 GrindTimeScore;
        Sk8::PointNegGraphData8 AirHeightToPeak;
        Sk8::PointNegGraphData8 AirTotalHeightGain;
        Sk8::PointNegGraphData8 PowerslideTimeScore;
        Sk8::PointNegGraphData8 GroundGrabDistScore;
        Sk8::PointNegGraphData8 GrindLengthScore;
        float AirThresholdFor360PlayerFlips;
        float AirToFakieBonusScale;
        float AirFromStationaryBonusScale;
        float AirPointsPerFlip;
        float GrindMomentumCountdown;
        float AirFromManualBonusScale;
        float AirMomentumCountdown;
        float AirLaunchMinGroundSpeedForNonStationary;
        float AdditionalMinTrickTimeForTappedGrabTransitions;
        float MaxSecondsGroundSequenceMaintainsLine;
        float AirFromGrindBonusScale;
        float GroundTrickLineCountdown;
        float AirThresholdFor180Spins;
        float AirLineCountdown;
        float AirToSketchyLandingPointScale;
        float AirToGrindBonusScale;
        float AirFromSwitchBonusScale;
        float AirToSwitchedBonusScale;
        float GroundTrickMomentumCountdown;
        float AirFromFakieBonusScale;
        float RevertPoints;
        float AirThresholdFor360BoardFlips;
        float GrindLineCountdown;
        float AirToManualBonusScale;
    };

    // 0x827EF060
    static unsigned __int64 ClassKey()
    {
        return 0x546C36B656038E04ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x827FF278
    scoring2_states(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    scoring2_states(const Attrib::RefSpec &, unsigned int);

    scoring2_states(const Attrib::Instance &);

    scoring2_states(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x827EF058
    ~scoring2_states()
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

    const scoring2_states &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const scoring2_states &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const scoring2_states &) const;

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

    // 0x82F8BF70
    const float &AdditionalMinTrickTimeForTappedGrabTransitions() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AdditionalMinTrickTimeForTappedGrabTransitions;
    }

    bool AdditionalMinTrickTimeForTappedGrabTransitions(float &) const;

    bool AdditionalMinTrickTimeForTappedGrabTransitions(Attrib::TAttrib<float> &) const;

    bool Set_AdditionalMinTrickTimeForTappedGrabTransitions(const float &);

    // 0x82F8BF80
    const float &AirFromFakieBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirFromFakieBonusScale;
    }

    bool AirFromFakieBonusScale(float &) const;

    bool AirFromFakieBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirFromFakieBonusScale(const float &);

    // 0x82F8BF90
    const float &AirFromGrindBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirFromGrindBonusScale;
    }

    bool AirFromGrindBonusScale(float &) const;

    bool AirFromGrindBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirFromGrindBonusScale(const float &);

    // 0x82F8BFA0
    const float &AirFromManualBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirFromManualBonusScale;
    }

    bool AirFromManualBonusScale(float &) const;

    bool AirFromManualBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirFromManualBonusScale(const float &);

    // 0x82F8BFB0
    const float &AirFromStationaryBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirFromStationaryBonusScale;
    }

    bool AirFromStationaryBonusScale(float &) const;

    bool AirFromStationaryBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirFromStationaryBonusScale(const float &);

    // 0x82F8BFC0
    const float &AirFromSwitchBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirFromSwitchBonusScale;
    }

    bool AirFromSwitchBonusScale(float &) const;

    bool AirFromSwitchBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirFromSwitchBonusScale(const float &);

    // 0x82F8BFD0
    const Sk8::PointNegGraphData8 &AirGrabTimeScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirGrabTimeScore;
    }

    bool AirGrabTimeScore(Sk8::PointNegGraphData8 &) const;

    bool AirGrabTimeScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_AirGrabTimeScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8BFE0
    const Sk8::PointNegGraphData8 &AirHeightToPeak() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirHeightToPeak;
    }

    bool AirHeightToPeak(Sk8::PointNegGraphData8 &) const;

    bool AirHeightToPeak(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_AirHeightToPeak(const Sk8::PointNegGraphData8 &);

    // 0x82F8BFF0
    const Sk8::PointNegGraphData8 &AirHorizontalTravel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirHorizontalTravel;
    }

    bool AirHorizontalTravel(Sk8::PointNegGraphData8 &) const;

    bool AirHorizontalTravel(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_AirHorizontalTravel(const Sk8::PointNegGraphData8 &);

    // 0x82F8C000
    const float &AirLaunchMinGroundSpeedForNonStationary() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirLaunchMinGroundSpeedForNonStationary;
    }

    bool AirLaunchMinGroundSpeedForNonStationary(float &) const;

    bool AirLaunchMinGroundSpeedForNonStationary(Attrib::TAttrib<float> &) const;

    bool Set_AirLaunchMinGroundSpeedForNonStationary(const float &);

    // 0x82F8C010
    const float &AirLineCountdown() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirLineCountdown;
    }

    bool AirLineCountdown(float &) const;

    bool AirLineCountdown(Attrib::TAttrib<float> &) const;

    bool Set_AirLineCountdown(const float &);

    // 0x82F8C020
    const float &AirMomentumCountdown() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirMomentumCountdown;
    }

    bool AirMomentumCountdown(float &) const;

    bool AirMomentumCountdown(Attrib::TAttrib<float> &) const;

    bool Set_AirMomentumCountdown(const float &);

    // 0x82F8C030
    const Sk8::PointNegGraphData8 &AirPlayerSpin() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirPlayerSpin;
    }

    bool AirPlayerSpin(Sk8::PointNegGraphData8 &) const;

    bool AirPlayerSpin(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_AirPlayerSpin(const Sk8::PointNegGraphData8 &);

    // 0x82F8C040
    const float &AirPointsPerFlip() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirPointsPerFlip;
    }

    bool AirPointsPerFlip(float &) const;

    bool AirPointsPerFlip(Attrib::TAttrib<float> &) const;

    bool Set_AirPointsPerFlip(const float &);

    // 0x827FF318
    const float &AirThresholdFor180Spins() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirThresholdFor180Spins;
    }

    bool AirThresholdFor180Spins(float &) const;

    bool AirThresholdFor180Spins(Attrib::TAttrib<float> &) const;

    bool Set_AirThresholdFor180Spins(const float &);

    const float &AirThresholdFor360BoardFlips() const;

    bool AirThresholdFor360BoardFlips(float &) const;

    bool AirThresholdFor360BoardFlips(Attrib::TAttrib<float> &) const;

    bool Set_AirThresholdFor360BoardFlips(const float &);

    const float &AirThresholdFor360PlayerFlips() const;

    bool AirThresholdFor360PlayerFlips(float &) const;

    bool AirThresholdFor360PlayerFlips(Attrib::TAttrib<float> &) const;

    bool Set_AirThresholdFor360PlayerFlips(const float &);

    // 0x82F8C050
    const float &AirToFakieBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirToFakieBonusScale;
    }

    bool AirToFakieBonusScale(float &) const;

    bool AirToFakieBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirToFakieBonusScale(const float &);

    // 0x82F8C060
    const float &AirToGrindBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirToGrindBonusScale;
    }

    bool AirToGrindBonusScale(float &) const;

    bool AirToGrindBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirToGrindBonusScale(const float &);

    // 0x82F8C070
    const float &AirToManualBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirToManualBonusScale;
    }

    bool AirToManualBonusScale(float &) const;

    bool AirToManualBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirToManualBonusScale(const float &);

    const float &AirToSketchyLandingPointScale() const;

    bool AirToSketchyLandingPointScale(float &) const;

    bool AirToSketchyLandingPointScale(Attrib::TAttrib<float> &) const;

    bool Set_AirToSketchyLandingPointScale(const float &);

    // 0x82F8C080
    const float &AirToSwitchedBonusScale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirToSwitchedBonusScale;
    }

    bool AirToSwitchedBonusScale(float &) const;

    bool AirToSwitchedBonusScale(Attrib::TAttrib<float> &) const;

    bool Set_AirToSwitchedBonusScale(const float &);

    // 0x82F8C090
    const Sk8::PointNegGraphData8 &AirTotalHeightGain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AirTotalHeightGain;
    }

    bool AirTotalHeightGain(Sk8::PointNegGraphData8 &) const;

    bool AirTotalHeightGain(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_AirTotalHeightGain(const Sk8::PointNegGraphData8 &);

    // 0x82F8C0A0
    const Sk8::PointNegGraphData8 &GrindLengthScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLengthScore;
    }

    bool GrindLengthScore(Sk8::PointNegGraphData8 &) const;

    bool GrindLengthScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_GrindLengthScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8C0B0
    const float &GrindLineCountdown() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindLineCountdown;
    }

    bool GrindLineCountdown(float &) const;

    bool GrindLineCountdown(Attrib::TAttrib<float> &) const;

    bool Set_GrindLineCountdown(const float &);

    // 0x82F8C0C0
    const float &GrindMomentumCountdown() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindMomentumCountdown;
    }

    bool GrindMomentumCountdown(float &) const;

    bool GrindMomentumCountdown(Attrib::TAttrib<float> &) const;

    bool Set_GrindMomentumCountdown(const float &);

    // 0x82F8C0D0
    const Sk8::PointNegGraphData8 &GrindTimeScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GrindTimeScore;
    }

    bool GrindTimeScore(Sk8::PointNegGraphData8 &) const;

    bool GrindTimeScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_GrindTimeScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8C0E0
    const Sk8::PointNegGraphData8 &GroundGrabDistScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundGrabDistScore;
    }

    bool GroundGrabDistScore(Sk8::PointNegGraphData8 &) const;

    bool GroundGrabDistScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_GroundGrabDistScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8C0F0
    const Sk8::PointNegGraphData8 &GroundGrabTimeScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundGrabTimeScore;
    }

    bool GroundGrabTimeScore(Sk8::PointNegGraphData8 &) const;

    bool GroundGrabTimeScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_GroundGrabTimeScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8C100
    const float &GroundTrickLineCountdown() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundTrickLineCountdown;
    }

    bool GroundTrickLineCountdown(float &) const;

    bool GroundTrickLineCountdown(Attrib::TAttrib<float> &) const;

    bool Set_GroundTrickLineCountdown(const float &);

    // 0x82F8C110
    const float &GroundTrickMomentumCountdown() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GroundTrickMomentumCountdown;
    }

    bool GroundTrickMomentumCountdown(float &) const;

    bool GroundTrickMomentumCountdown(Attrib::TAttrib<float> &) const;

    bool Set_GroundTrickMomentumCountdown(const float &);

    // 0x82F8C120
    const Sk8::PointNegGraphData8 &ManualDistScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualDistScore;
    }

    bool ManualDistScore(Sk8::PointNegGraphData8 &) const;

    bool ManualDistScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_ManualDistScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8C130
    const Sk8::PointNegGraphData8 &ManualTimeScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ManualTimeScore;
    }

    bool ManualTimeScore(Sk8::PointNegGraphData8 &) const;

    bool ManualTimeScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_ManualTimeScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8C140
    const float &MaxSecondsGroundSequenceMaintainsLine() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxSecondsGroundSequenceMaintainsLine;
    }

    bool MaxSecondsGroundSequenceMaintainsLine(float &) const;

    bool MaxSecondsGroundSequenceMaintainsLine(Attrib::TAttrib<float> &) const;

    bool Set_MaxSecondsGroundSequenceMaintainsLine(const float &);

    // 0x82F8C150
    const Sk8::PointNegGraphData8 &PowerslideTimeScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PowerslideTimeScore;
    }

    bool PowerslideTimeScore(Sk8::PointNegGraphData8 &) const;

    bool PowerslideTimeScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_PowerslideTimeScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8C160
    const Sk8::PointNegGraphData8 &PoweslideDistScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PoweslideDistScore;
    }

    bool PoweslideDistScore(Sk8::PointNegGraphData8 &) const;

    bool PoweslideDistScore(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_PoweslideDistScore(const Sk8::PointNegGraphData8 &);

    // 0x82F8C170
    const float &RevertPoints() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->RevertPoints;
    }

    bool RevertPoints(float &) const;

    bool RevertPoints(Attrib::TAttrib<float> &) const;

    bool Set_RevertPoints(const float &);

private:
    static unsigned int GetLayoutSize();

    static const scoring2_states &ConvertFromInstance(const Attrib::Instance &);

    static scoring2_states &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_SCORING2_STATES_H
