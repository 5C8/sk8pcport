// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ROPA cloth simulation data: particles, constraint octets and the solver and vertex format enums.

#ifndef ROPA_DATA_H
#define ROPA_DATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/math/vpu/vector4.h"
#include "rw/math/vpu/detail/vector4_operation_inline.h"
static const float Epsilon = 0.00001f; // the solvers' smallest constraint length (emitted before effect.cpp's literals)
namespace ROPA {

/// One simulated particle of a ROPA effect: its position this step and the previous one (Verlet
/// integration); w of each is kept when the position is set.
struct Particle
{
    rw::math::vpu::Vector4 mPos;
    rw::math::vpu::Vector4 mPrevPos;

    /**
      \brief Places the particle at rest at pos: both the current and the previous position get
             pos's x, y and z; their w is kept.
      \param pos  The new position (w ignored).
    */
    void Init(const rw::math::vpu::Vector4 &pos)
    {
        rw::math::vpu::SetXYZ(mPos, pos.GetX(), pos.GetY(), pos.GetZ());
        rw::math::vpu::SetXYZ(mPrevPos, pos.GetX(), pos.GetY(), pos.GetZ());
    }

    void SetLocked(bool);

    bool IsLocked() const { return mPrevPos.GetW() < 0.0f; } // a locked particle has a negative previous w (its inlined compares are the binary's operator< <3> at 0x82F4C008)

    Particle();
};

/// The format ROPA writes the simulated vertex positions in (Effect::SetDestinationVertices).
enum EOutputVertexFormat
{
    kOutputVertex_Float4 = 0,
    kOutputVertex_Half4 = 1,
    kOutputVertex_Short4N = 2,
    kOutputVertex_11_11_10N = 3,
};

/// The solver a constraint set runs (ConstraintsSet::Solve).
enum ESolverIdent
{
    kNullSolver = 0,
    kParticleDistanceSolver = 1,
    kDriverSolver = 2,
    kSphereSolver = 3,
    kTubeSolver = 4,
    kCubeSolver = 5,
    kPlaneSolver = 6,
    kNumSolvers = 7,
};

/// Which implementation of the solvers runs: scalar, VMX vector, or the test that compares both.
enum ESolverMode
{
    kScalarSolverMode = 0,
    kVectorSolverMode = 1,
    kTestSolverMode = 2,
};

/// The part every constraint of a loaded .ropa file starts with: the constraint set it goes to.
struct BaseConstraint
{
    int nConstraintSet;
};

/// The tuning of an effect's integrator and solvers (time step limits, gravity, damping and the
/// solver iterations).
struct ConstraintTuningParameters
{
    float mMaxDTRatio;
    float mMinDTIntegration;
    float mFixedDT;
    float mGravity;
    float mVerticalSpeedDampening;
    float mCompression;
    float mVertDistanceScale;
    float mNormDistanceScale;
    int mNbIterations;
    bool mUseConstraintLengthOnNormals;
};

/// Eight constraints solved together (one VMX pass of four lanes, twice): per constraint the
/// particle it moves, the reference particle or object it is constrained to, and the allowed
/// minimum and maximum. An unused slot has a negative particle index; used slots come first.
struct ConstraintOctet
{
    short mParticleIdx[8];
    short mRefObjIdx[8];
    float mMin[8];
    float mMax[8];

    /**
      \brief Makes all eight slots unused, with a zero range.
    */
    ConstraintOctet()
    {
        for (int i = 0; i < 8; ++i)
        {
            mRefObjIdx[i] = -1;
            mParticleIdx[i] = -1;
            mMax[i] = 0.0f;
            mMin[i] = 0.0f;
        }
    }

    /**
      \brief Tells whether a slot uses idx as its particle or its reference.
      \param idx  The particle index to look for.
      \return     true if any of the eight slots has idx as particle or reference index.
    */
    bool ContainsIdx(short idx) const
    {
        for (unsigned int i = 0; i < 8; ++i)
        {
            if (mParticleIdx[i] == idx || mRefObjIdx[i] == idx)
                return true;
        }

        return false;
    }

    /**
      \brief Finds the first unused slot.
      \return  Its index, or 8 when the octet is full.
    */
    int FindFirstUnused() const
    {
        int i;

        for (i = 0; (unsigned int)i < 8; ++i)
        {
            if (mParticleIdx[i] < 0)
                break;
        }

        return i;
    }

    /**
      \brief Scales the ranges of the used slots.
      \param coef  The scale factor.
      \return      This octet.
    */
    ConstraintOctet &operator*=(float coef)
    {
        for (unsigned int i = 0; i < 8; ++i)
        {
            if (mParticleIdx[i] < 0)
                break;
            mMin[i] *= coef;
            mMax[i] *= coef;
        }

        return *this;
    }

    /**
      \brief Adds the ranges of co's slots to those of this octet's used slots.
      \param co  The octet to add (same constraints).
      \return    This octet.
    */
    ConstraintOctet &operator+=(const ConstraintOctet &co)
    {
        for (unsigned int i = 0; i < 8; ++i)
        {
            if (mParticleIdx[i] < 0)
                break;
            mMin[i] += co.mMin[i];
            mMax[i] += co.mMax[i];
        }

        return *this;
    }

    /**
      \brief Replaces each used slot's range by (this - co) * coef, for blending between effects.
      \param co    The octet to subtract; it must have the same constraints.
      \param coef  The factor the difference is scaled by.
      \return      false if a used slot's particle or reference index differs from co's (the
                   slots before it are already changed), true otherwise.
    */
    bool SubAndMult(const ConstraintOctet &co, float coef)
    {
        for (unsigned int i = 0; i < 8; ++i)
        {
            if (mParticleIdx[i] < 0)
                return true;
            if (mParticleIdx[i] != co.mParticleIdx[i] || mRefObjIdx[i] != co.mRefObjIdx[i])
                return false;
            mMin[i] = (mMin[i] - co.mMin[i]) * coef;
            mMax[i] = (mMax[i] - co.mMax[i]) * coef;
        }

        return true;
    }

    /**
      \brief Checks the particle indices of the used slots.
      \param nbParticles  The effect's particle count.
      \return             false if a used slot's particle index is above nbParticles.
    */
    bool CheckParticlesIndices(int nbParticles) const
    {
        for (unsigned int i = 0; i < 8; ++i)
        {
            if (mParticleIdx[i] < 0)
                return true;
            if (mParticleIdx[i] > nbParticles)
                return false;
        }

        return true;
    }
};

} // namespace ROPA

#endif // ROPA_DATA_H
