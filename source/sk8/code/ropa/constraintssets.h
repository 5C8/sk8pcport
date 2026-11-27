// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ROPA constraint sets: arrays of constraint octets that one solver applies to an effect's particles.

#ifndef ROPA_CONSTRAINTSSETS_H
#define ROPA_CONSTRAINTSSETS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "data.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/assert.h"
#include "singletons/thejobmanager.h"
namespace ROPA {

class Effect;
struct ConstraintOctet;

/// A set of constraints of one kind (particle distance, driver, sphere, tube, ...) over an effect's
/// particles, stored as octets of constraints and solved by the solver its ident names.
class ConstraintsSet
{
protected:
    ConstraintOctet *mArray;
    int mNbConstraintOctets;
    int mNbIterations;
    short mSolverIdent;
    short mRefObjIndex;

public:
    ConstraintsSet() : mArray(NULL), mNbConstraintOctets(0), mNbIterations(1), mSolverIdent(kNullSolver), mRefObjIndex(0) {}
    ~ConstraintsSet() {}

    void SetSolverIdent(ESolverIdent si) { mSolverIdent = si; }
    void SetConstraintsArray(ConstraintOctet *constraints, int nbConstraintOctets) { mArray = constraints; SetNbConstraints(nbConstraintOctets); }
    void SetNbConstraints(int nbConstraintOctets) { XCORE_ASSERT((nbConstraintOctets < 65536) && nbConstraintOctets >= 0); mNbConstraintOctets = nbConstraintOctets; }
    void SetNbIterations(int);
    void SetRefObjIndex(int);

    ConstraintOctet *GetConstraintsArray() const { return mArray; }
    int GetNbConstraintOctets() const { return mNbConstraintOctets; }
    int GetParticleIndex(int, int) const;

    void UpdateParticleDistanceConstraints(const Effect *effect, const rw::math::vpu::Vector3 &scale, void *positions, unsigned int stride, EOutputVertexFormat vFormat);

    /**
      \brief Runs this set's solver on the effect's particles.
      \param effect  The effect the particles belong to.
      \param mode    Scalar or vector solvers, or the test comparing both.
    */
    void Solve(const Effect *effect, ESolverMode mode) const
    {
        switch (mode)
        {
            case kScalarSolverMode:
                switch (mSolverIdent)
                {
                    case kParticleDistanceSolver: ParticleDistanceSolve_scalar(effect); break;
                    case kDriverSolver: DriverSolve_scalar(effect); break;
                    case kSphereSolver: SphereSolve_scalar(effect); break;
                    case kTubeSolver: TubeSolve_scalar(effect); break;
                    case kCubeSolver: CubeSolve_scalar(effect); break;
                    case kPlaneSolver: PlaneSolve_scalar(effect); break;
                }
                break;
            case kVectorSolverMode:
                switch (mSolverIdent)
                {
                    case kParticleDistanceSolver: ParticleDistanceSolve_vector(effect); break;
                    case kDriverSolver: DriverSolve_vector(effect); break;
                    case kSphereSolver: SphereSolve_vector(effect); break;
                    case kTubeSolver: TubeSolve_vector(effect); break;
                    case kCubeSolver: CubeSolve_vector(effect); break;
                    case kPlaneSolver: PlaneSolve_vector(effect); break;
                }
                break;
            case kTestSolverMode:
                // The binary passes the solver ident where TestSolver takes a mode.
                TestSolver(effect, (ESolverMode)mSolverIdent);
                break;
        }
    }

    /**
      \brief Solves a list of constraint sets: the particle distance sets first, then the driver
             sets, then all others, each pass in list order.
      \param count  Number of sets in cslist.
    */
    static void SolveList(const Effect *effect, const ConstraintsSet *cslist, int count, ESolverMode mode)
    {
        int n = count;
        for (const ConstraintsSet *cs = cslist; n-- > 0; ++cs)
            if (cs->mSolverIdent == kParticleDistanceSolver)
                cs->Solve(effect, mode);

        n = count;
        for (const ConstraintsSet *cs = cslist; n-- > 0; ++cs)
            if (cs->mSolverIdent == kDriverSolver)
                cs->Solve(effect, mode);

        n = count;
        for (const ConstraintsSet *cs = cslist; n-- > 0; ++cs)
            if (cs->mSolverIdent != kDriverSolver && cs->mSolverIdent != kParticleDistanceSolver)
                cs->Solve(effect, mode);
    }

    /// Points the unused slots of every octet at the dummy particle nbParticles (so the solvers can
    /// run all eight lanes) and checks the used indices; nbVolumes is not used.
    void FinishInitialization(int nbParticles, int nbVolumes)
    {
        for (int i = 0; i < mNbConstraintOctets; ++i)
        {
            for (int j = 0; j < 8; ++j)
            {
                if (mArray[i].mParticleIdx[j] < 0)
                    mArray[i].mParticleIdx[j] = nbParticles;
                else
                    XCORE_ASSERT(mArray[i].mParticleIdx[j]<nbParticles);

                if (mArray[i].mRefObjIdx[j] < 0)
                {
                    // A distance constraint without a reference holds to the dummy particle; any other one is moved onto it, against reference 0.
                    if (mSolverIdent == kParticleDistanceSolver)
                        mArray[i].mRefObjIdx[j] = nbParticles;
                    else
                    {
                        mArray[i].mParticleIdx[j] = nbParticles;
                        mArray[i].mRefObjIdx[j] = 0;
                    }
                }
                else
                    XCORE_ASSERT(mArray[i].mRefObjIdx[j]<nbParticles);
            }
        }
    }

protected:
    void TestSolver(const Effect *effect, ESolverMode mode) const;

    void ParticleDistanceSolve_scalar(const Effect *effect) const;

    void ParticleDistanceSolve_vector(const Effect *effect) const;

    void DriverSolve_scalar(const Effect *effect) const;

    void DriverSolve_vector(const Effect *effect) const;

    void SphereSolve_scalar(const Effect *effect) const;

    void SphereSolve_vector(const Effect *effect) const;

    void TubeSolve_scalar(const Effect *effect) const;

    void TubeSolve_vector(const Effect *effect) const;

    void CubeSolve_scalar(const Effect *effect) const;

    void CubeSolve_vector(const Effect *effect) const;

    void PlaneSolve_scalar(const Effect *effect) const;

    void PlaneSolve_vector(const Effect *effect) const;
};

float Float16to32(unsigned short f16);

void UnpackHenDN3(const unsigned int uiV, float &fX, float &fY, float &fZ);

} // namespace ROPA

#endif // ROPA_CONSTRAINTSSETS_H
