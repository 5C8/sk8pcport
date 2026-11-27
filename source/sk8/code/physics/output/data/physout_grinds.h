// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Physics::PhysOut_Grinds: physics output of grinds.

#ifndef PHYSICS_OUTPUT_DATA_PHYSOUT_GRINDS_H
#define PHYSICS_OUTPUT_DATA_PHYSOUT_GRINDS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "physics/physdata.h"
#include "score/trickpattern.h"
#include "pegasus/raindata.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skeleton.h"
#include "score/score2/types/publictypes.h"
#include "state/content/skaterattributenames.h"

namespace Sk8 {
namespace Physics {

/// Physics output of grinds: the grind primitive (direction, position, normal, skew, start and end), camera
/// target root, impact speed and crouch, the grind type and substate, the skating grind types and names
/// (physics, scoring and animation), scorable id, audio surface type, the grind chromosomes (volatile,
/// current and scoring) and the grind state flags. Get/Set accessors for every member; Reset restores
/// the defaults.
struct PhysOut_Grinds
{
private:
    rw::math::vpu::Vector3 mGrindPrimitiveDir;
    rw::math::vpu::Vector3 mGrindPosition;
    rw::math::vpu::Vector3 mGrindNormal;
    rw::math::vpu::Vector3 mGrindSkew;
    rw::math::vpu::Vector3 mPrimitiveStartPos;
    rw::math::vpu::Vector3 mPrimitiveEndPos;
    rw::math::vpu::Vector3 mCamTargetRoot;
    rw::math::vpu::Vector3 mLedgeHighDir;
    float mGrindImpactSpeed;
    float mGrindCrouch;
    eGrindType mGrindType;
    eGrindSubstate mGrindSubstate;
    eSkatingGrindType mSkatingGrindType;
    eSkatingGrindType mSkatingGrindType_Scoring;
    Sk8::Score::EScorableID mGrindScorableID;
    Util::FastString<30> mSkatingGrindName;
    Util::FastString<30> mSkatingGrindName_Scoring;
    Util::FastString<30> mAnimGrindName;
    pegasus::tAudioSurfaceType mGrindAudioSurfaceType;
    GrindChromosome mVolatileChromosome;
    GrindChromosome mGrindChromosome;
    GrindChromosome mGrindChromosome_Scoring;
    bool mIsGrinding;
    bool mIsLeavingGrind;
    bool mIsGrindOnFront;
    bool mIsGrindFacingForwards;
    bool mIsGrindingLedge;
    bool mIsGrindingCurb;
    bool mDidJump;
    bool mHangPrimitiveExists;

public:
    const rw::math::vpu::Vector3 &GetGrindPrimitiveDir() const;

    const rw::math::vpu::Vector3 &GetGrindPosition() const;

    const rw::math::vpu::Vector3 &GetGrindNormal() const;

    const rw::math::vpu::Vector3 &GetGrindSkew() const;

    const rw::math::vpu::Vector3 &GetPrimitiveStartPos() const;

    const rw::math::vpu::Vector3 &GetPrimitiveEndPos() const;

    const rw::math::vpu::Vector3 &GetCamTargetRoot() const;

    const rw::math::vpu::Vector3 &GetLedgeHighDir() const;

    const float &GetGrindImpactSpeed() const;

    const float &GetGrindCrouch() const;

    const eGrindType &GetGrindType() const;

    const eGrindSubstate &GetGrindSubstate() const;

    const eSkatingGrindType &GetSkatingGrindType() const;

    const eSkatingGrindType &GetSkatingGrindType_Scoring() const;

    const Sk8::Score::EScorableID &GetGrindScorableID() const;

    const Util::FastString<30> &GetSkatingGrindName() const;

    const Util::FastString<30> &GetSkatingGrindName_Scoring() const;

    const Util::FastString<30> &GetAnimGrindName() const;

    const pegasus::tAudioSurfaceType &GetGrindAudioSurfaceType() const;

    const GrindChromosome &GetVolatileChromosome() const;

    const GrindChromosome &GetGrindChromosome() const;

    const GrindChromosome &GetGrindChromosome_Scoring() const;

    const bool GetIsGrinding() const;

    const bool GetIsLeavingGrind() const;

    const bool GetIsGrindOnFront() const;

    const bool GetIsGrindFacingForwards() const;

    const bool GetIsGrindingLedge() const;

    const bool GetIsGrindingCurb() const;

    const bool GetDidJump() const;

    const bool GetHangPrimitiveExists() const;

    GrindChromosome &ManageVolatileChromosome();

    GrindChromosome &ManageGrindChromosome();

    GrindChromosome &ManageGrindChromosome_Scoring();

    void SetGrindPrimitiveDir(const rw::math::vpu::Vector3 &val);

    void SetGrindPosition(const rw::math::vpu::Vector3 &val);

    void SetGrindNormal(const rw::math::vpu::Vector3 &val);

    void SetGrindSkew(const rw::math::vpu::Vector3 &val);

    void SetPrimitiveStartPos(const rw::math::vpu::Vector3 &val);

    void SetPrimitiveEndPos(const rw::math::vpu::Vector3 &val);

    void SetCamTargetRoot(const rw::math::vpu::Vector3 &val);

    void SetLedgeHighDir(const rw::math::vpu::Vector3 &val);

    void SetGrindImpactSpeed(const float &val);

    void SetGrindCrouch(const float &val);

    void SetGrindType(const eGrindType &val);

    void SetGrindSubstate(const eGrindSubstate &val);

    void SetSkatingGrindType(const eSkatingGrindType &val);

    void SetSkatingGrindType_Scoring(const eSkatingGrindType &val);

    void SetGrindScorableID(const Sk8::Score::EScorableID &val);

    void SetSkatingGrindName(const Util::FastString<30> &val);

    void SetSkatingGrindName_Scoring(const Util::FastString<30> &val);

    void SetAnimGrindName(const Util::FastString<30> &val);

    void SetGrindAudioSurfaceType(const pegasus::tAudioSurfaceType &val);

    void SetIsGrinding(const bool &val);

    void SetIsLeavingGrind(const bool &val);

    void SetIsGrindOnFront(const bool &val);

    void SetIsGrindFacingForwards(const bool &val);

    void SetIsGrindingLedge(const bool &val);

    void SetIsGrindingCurb(const bool &val);

    void SetDidJump(const bool &val);

    void SetHangPrimitiveExists(const bool &val);

    void SetVolatileChromosome(const GrindChromosome &val);

    void SetGrindChromosome(const GrindChromosome &val);

    void SetGrindChromosome_Scoring(const GrindChromosome &val);

    PhysOut_Grinds();

    void Reset();

private:
    void SetResetValues();
};

} // namespace Physics
} // namespace Sk8

// Member lists of the macro template physics/output/data/implementation.h
// (it writes the accessors, constructor, Reset and SetResetValues from them).
#define PHYSOUT_CLASS PhysOut_Grinds
#define PHYSOUT_VALUES(X) \
    X(rw::math::vpu::Vector3, GrindPrimitiveDir, rw::math::vpu::GetVector3_XAxis()) \
    X(rw::math::vpu::Vector3, GrindPosition, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, GrindNormal, rw::math::vpu::GetVector3_YAxis()) \
    X(rw::math::vpu::Vector3, GrindSkew, rw::math::vpu::GetVector3_YAxis()) \
    X(rw::math::vpu::Vector3, PrimitiveStartPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, PrimitiveEndPos, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, CamTargetRoot, rw::math::vpu::GetVector3_Zero()) \
    X(rw::math::vpu::Vector3, LedgeHighDir, rw::math::vpu::GetVector3_Zero()) \
    X(float, GrindImpactSpeed, 0.0f) \
    X(float, GrindCrouch, 0.0f) \
    X(eGrindType, GrindType, GRIND_TYPE_NONE) \
    X(eGrindSubstate, GrindSubstate, GRIND_SUBSTATE_INVALID) \
    X(eSkatingGrindType, SkatingGrindType, INVALID) \
    X(eSkatingGrindType, SkatingGrindType_Scoring, INVALID) \
    X(Sk8::Score::EScorableID, GrindScorableID, Sk8::Score::eScorableID_INVALID) \
    X(Util::FastString<30>, SkatingGrindName, NULL_SKATINGGRINDNAME) \
    X(Util::FastString<30>, SkatingGrindName_Scoring, NULL_SKATINGGRINDNAME) \
    X(Util::FastString<30>, AnimGrindName, nullStringName) \
    X(pegasus::tAudioSurfaceType, GrindAudioSurfaceType, pegasus::eAudioSurfaceType_Undefined)
#define PHYSOUT_BOOLS(X) \
    X(bool, IsGrinding, false) \
    X(bool, IsLeavingGrind, false) \
    X(bool, IsGrindOnFront, false) \
    X(bool, IsGrindFacingForwards, false) \
    X(bool, IsGrindingLedge, false) \
    X(bool, IsGrindingCurb, false) \
    X(bool, DidJump, false) \
    X(bool, HangPrimitiveExists, false)
#define PHYSOUT_STRUCTS(X) \
    X(GrindChromosome, VolatileChromosome, PHYSOUT_CALL_RESET) \
    X(GrindChromosome, GrindChromosome, PHYSOUT_CALL_RESET) \
    X(GrindChromosome, GrindChromosome_Scoring, PHYSOUT_CALL_RESET)
#define PHYSOUT_ARRAYS(X)
#include "physics/output/data/implementation.h"

#endif // PHYSICS_OUTPUT_DATA_PHYSOUT_GRINDS_H
