// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOutConditioner_Grinds: grind classification and naming of the physics output.

#ifndef PHYSICS_OUTPUT_CONDITIONERS_GRINDCONDITIONER_H
#define PHYSICS_OUTPUT_CONDITIONERS_GRINDCONDITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iphysoutconditioner.h"
#include "physics/privatephysdata.h"
#include "score/trickpattern.h"
#include "util/finitehistory.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

/// One row of the grind table: the skating grind type, its name, the grind name and the scorable id for a combination
/// of the grind chromosome.
struct GrindChromosomeFunction
{
    eSkatingGrindType mSkatingGrindType;
    const char *mSkatingGrindName;
    const char *mGrindName;
    Sk8::Score::EScorableID mScorableID;

    GrindChromosomeFunction();

    GrindChromosomeFunction(eSkatingGrindType skatingGrindType, const char *skatingGrindName, const char *grindName, Sk8::Score::EScorableID scorableID);
};

/// Static initializer of the grind name tables: the constructor fills, for every combination of the five chromosome
/// flags and each of 5 variants, the grind name, the skating grind type and the FastString of the skating grind name
/// from the GrindChromosomeFunction array.
struct GrindNameTableInitializer
{
    GrindNameTableInitializer();
};

/// Conditioner that classifies and names the current grind: Update runs UpdateGrindChromosome (approach, location,
/// twist, tilt, orientation and type from the physics state, with the approach reckoning history) and, while grinding,
/// NameGrind writes the grind names of the chromosome and of the scoring chromosome ("A-FS", "NOSE", "5_O" ... tokens)
/// and the skating grind type is looked up from the grind table.
class PhysOutConditioner_Grinds : public IPhysOutConditioner
{
public:
    /// Size of the grind name buffers and length of the approach history.
    enum
    {
        kGrindNameStringLen = 256,
        kApproachGroundHistory = 30,
    };

private:
    ePhysicsCategory mLastPhysicsCategory;
    eGrindType mLastGrindType;
    eGrindApproach mGrindApproach;
    eGrindLocation mGrindLocation;
    GrindApproachReckoning mLastOllieApproachReckoning;
    GrindChromosome mStableChromosome;
    GrindChromosome mStableChromosome_Scoring;
    GrindChromosome mCandidateChromosome;
    int mConsecutiveNonGrindFrames;
    int mFramesOfChromosomeEquality;
    char mGrindName[256];
    char mGrindName_Scoring[256];
    Sk8::FiniteHistory<GrindApproachReckoning,30> mApproachGroundHistory;

public:
    PhysOutConditioner_Grinds(PhysOut *physOut);

    virtual void Update(const PhysOutConditionerExternalInput &externalInput);

    virtual void Reset();

private:
    void UpdateGrindChromosome();

    eGrindApproach GetGrindApproach() const;

    eGrindLocation GetGrindLocation() const;

    eGrindTwist GetGrindTwist() const;

    eGrindTilt GetGrindTilt() const;

    eGrindOrientation GetGrindOrientation() const;

    eGrindType GetGrindType() const;

    void WatchForApproach(ePhysicsCategory currentPhysicsCategory);

    void ManageApproachReckoning();

    void CalcApproach(const GrindApproachReckoning &gap);

    void CalcLocation(const GrindApproachReckoning &gap);

    GrindApproachReckoning &GetGrindApproachReckoning();

    void NameGrind(const GrindChromosome &gc, char *dest);

    void WriteToken(int *writeCursor_outArg, const char *string, char *dest);

    void DebugDraw();
};

} // namespace Physics
} // namespace Sk8

#endif // PHYSICS_OUTPUT_CONDITIONERS_GRINDCONDITIONER_H
