// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ROPA constraint solvers: scalar and VMX (four constraints at a time) solvers for particle
/// distance, driver, tube and sphere constraint sets, and the packed vertex readers they use.

#include "constraintssets.h"

#include "Effect.h"
#include "animcmd/vectorutilities.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"

#if !defined(EA_PLATFORM_XENON)
#include "render/dec3n_pc.h"
#endif
#include <stdio.h>
#include <string.h>

namespace ROPA {

/**
  \brief Converts a half-precision float to a float. Denormals and zero (exponent 0) all give -0;
         infinities and NaNs are not special-cased.
  \param f16  The half's bits.
  \return     The float.
*/
// 0x82F49200
float Float16to32(unsigned short f16)
{
    const unsigned int sign = f16 & 0x8000;
    const unsigned int exponent = (f16 >> 10) & 0x1F;
    if (exponent == 0)
        return -0.0f;

    // Rebias the exponent (15 -> 127); the 10 mantissa bits go to the top of the float's 23 and
    // are repeated below them.
    const unsigned int mantissa = f16 & 0x3FF;
    unsigned int result = (sign << 16) | (mantissa << 13) | (mantissa << 3) | ((exponent + 112) << 23);
    return *(float *)&result;
}

/**
  \brief Unpacks a normal stored as signed normalized 11:11:10 (x in bits 0-10, y in 11-21, z in
         22-31); the most negative value of each field is not allowed.
  \param uiV  The packed normal.
  \param fX   Receives x in [-1, 1].
  \param fY   Receives y in [-1, 1].
  \param fZ   Receives z in [-1, 1].
*/

#line 24
// 0x82F49268
void UnpackHenDN3(const unsigned int uiV, float &fX, float &fY, float &fZ)
{
#if defined(EA_PLATFORM_XENON)
    // The high bits to or into a field to sign-extend it, indexed by the field's sign bit.
    static const unsigned int SignExtendXY[] = { 0x00000000, 0xFFFFF800 };
    static const unsigned int SignExtendZ[] = { 0x00000000, 0xFFFFFC00 };

    const unsigned int x = uiV & 0x7FF;
#line 31
    XCORE_ASSERT((uiV & 0x7FF) != 0x400);
    const unsigned int y = (uiV >> 11) & 0x7FF;
#line 32
    XCORE_ASSERT(((uiV >> 11) & 0x7FF) != 0x400);
    const unsigned int z = uiV >> 22;
#line 33
    XCORE_ASSERT(((uiV >> 22) & 0x3FF) != 0x200);

    fX = (float)(short)(SignExtendXY[x >> 10] | x) * (1.0f / 1023.0f);
    fY = (float)(short)(SignExtendXY[y >> 10] | y) * (1.0f / 1023.0f);
    fZ = (float)(short)(SignExtendZ[z >> 9] | z) * (1.0f / 511.0f);
#else
    // PC: packed normals are DEC3N (render/dec3n_pc.h); the converter never writes -512.
    XCORE_ASSERT((uiV & 0x3FF) != 0x200);
    XCORE_ASSERT(((uiV >> 10) & 0x3FF) != 0x200);
    XCORE_ASSERT(((uiV >> 20) & 0x3FF) != 0x200);
    Sk8::Render::UnpackDec3N(uiV, fX, fY, fZ);
#endif
}

/**
  \brief Sets the maximum length of every particle distance constraint to the scaled distance
         between its particle's and its reference's vertices in a vertex buffer (constraints
         whose particles have no vertex are left as they are). Other sets are not changed.
  \param effect     The effect the set belongs to (its particle to vertex mapping).
  \param scale      Scale applied to the vertex positions per axis.
  \param positions  The first vertex position.
  \param stride     Bytes from one vertex to the next.
  \param vFormat    The format of the positions (half4, float4 or 11:11:10; short4 is not
                    supported).
*/

#line 42
// 0x82F4E548
void ConstraintsSet::UpdateParticleDistanceConstraints(const Effect *effect, const rw::math::vpu::Vector3 &scale, void *positions, unsigned int stride, EOutputVertexFormat vFormat)
{
    if (mSolverIdent != kParticleDistanceSolver)
        return;

    const short *vertexMapping = effect->GetVertexMappingArray();
    rw::math::vpu::Vector3 pos1(0.0f, 0.0f, 0.0f);
    rw::math::vpu::Vector3 pos2(0.0f, 0.0f, 0.0f);
    switch (vFormat)
    {
        case kOutputVertex_Float4:
            for (int i = 0; i < mNbConstraintOctets; ++i)
            {
                for (int j = 0; j < 8; ++j)
                {
                    const int refVertex = vertexMapping[mArray[i].mRefObjIdx[j]];
                    const int particleVertex = vertexMapping[mArray[i].mParticleIdx[j]];
                    if (particleVertex >= 0 && refVertex >= 0)
                    {
                        pos1 = *(const rw::math::vpu::Vector3 *)((char *)positions + particleVertex * stride) - *(const rw::math::vpu::Vector3 *)((char *)positions + refVertex * stride);
                        pos1.SetX(pos1.GetX() * scale.GetX());
                        pos1.SetY(pos1.GetY() * scale.GetY());
                        pos1.SetZ(pos1.GetZ() * scale.GetZ());
                        mArray[i].mMax[j] = rw::math::vpu::Magnitude(pos1);
                    }
                }
            }
            break;

        case kOutputVertex_Half4:
            for (int i = 0; i < mNbConstraintOctets; ++i)
            {
                for (int j = 0; j < 8; ++j)
                {
                    const int refVertex = vertexMapping[mArray[i].mRefObjIdx[j]];
                    const int particleVertex = vertexMapping[mArray[i].mParticleIdx[j]];
                    if (particleVertex >= 0 && refVertex >= 0)
                    {
                        const unsigned short *half1 = (const unsigned short *)((char *)positions + particleVertex * stride);
                        pos1.SetX(Float16to32(half1[0]));
                        pos1.SetY(Float16to32(half1[1]));
                        pos1.SetZ(Float16to32(half1[2]));
                        const unsigned short *half2 = (const unsigned short *)((char *)positions + refVertex * stride);
                        pos2.SetX(Float16to32(half2[0]));
                        pos2.SetY(Float16to32(half2[1]));
                        pos2.SetZ(Float16to32(half2[2]));
                        pos1 = pos1 - pos2;
                        pos1.SetX(pos1.GetX() * scale.GetX());
                        pos1.SetY(pos1.GetY() * scale.GetY());
                        pos1.SetZ(pos1.GetZ() * scale.GetZ());
                        mArray[i].mMax[j] = rw::math::vpu::Magnitude(pos1);
                    }
                }
            }
            break;

        case kOutputVertex_11_11_10N:
            for (int i = 0; i < mNbConstraintOctets; ++i)
            {
                for (int j = 0; j < 8; ++j)
                {
                    const int refVertex = vertexMapping[mArray[i].mRefObjIdx[j]];
                    const int particleVertex = vertexMapping[mArray[i].mParticleIdx[j]];
                    if (particleVertex >= 0 && refVertex >= 0)
                    {
                        float x, y, z;
                        UnpackHenDN3(*(const unsigned int *)((char *)positions + particleVertex * stride), x, y, z);
                        pos1 = rw::math::vpu::Vector3(x, y, z);
                        UnpackHenDN3(*(const unsigned int *)((char *)positions + refVertex * stride), x, y, z);
                        pos2 = rw::math::vpu::Vector3(x, y, z);
                        pos1 = pos1 - pos2;
                        pos1.SetX(pos1.GetX() * scale.GetX());
                        pos1.SetY(pos1.GetY() * scale.GetY());
                        pos1.SetZ(pos1.GetZ() * scale.GetZ());
                        mArray[i].mMax[j] = rw::math::vpu::Magnitude(pos1);
                    }
                }
            }
            break;

        default:




















            XCORE_ASSERT_MSG(false, "ROPA, unknown vertex buffer format");
            break;
    }
}

/**
  \brief Debug check of the vector solvers: runs the set's scalar solver, keeps its result, runs
         the vector solver from the same starting particles and prints every particle whose
         position or previous position differs between the two by more than 0.0001.
  \param effect  The effect whose particles are solved (left with the vector solver's result).
  \param mode    Not used (Solve passes the solver ident here).
*/
// 0x82F53220
void ConstraintsSet::TestSolver(const Effect *effect, ESolverMode mode) const
{
    const int nbParticles = effect->GetNbParticles();
    xcore::XVectorPtr<Particle> iparticles = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<Particle>(nbParticles, "ROPA::TestSolver_iparticles");
    xcore::XVectorPtr<Particle> vparticles = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<Particle>(nbParticles, "ROPA::TestSolver_vparticles");

    // The scalar result goes to vparticles; the vector solver then starts from the same particles.
    memcpy(iparticles.GetPtr(), effect->GetParticles(), nbParticles * sizeof(Particle));
    Solve(effect, kScalarSolverMode);
    memcpy(vparticles.GetPtr(), effect->GetParticles(), nbParticles * sizeof(Particle));
    memcpy(effect->GetParticles(), iparticles.GetPtr(), nbParticles * sizeof(Particle));
    Solve(effect, kVectorSolverMode);

    const Particle *particles = effect->GetParticles();
    const Particle *scalarParticles = vparticles.GetPtr();
    float epsilon = 0.0001f;
    const __vector4 vEpsilon = vec_loadsplatword(&epsilon);
    const __vector4 allBits = __vspltisw(-1);
    for (int i = 0; i < nbParticles; ++i, ++particles, ++scalarParticles)
    {
        // |vector - scalar|: the sign bits cleared.
        __vector4 errors[2];
        errors[0] = __vandc(__vsubfp(particles->mPos, scalarParticles->mPos), __vslw(allBits, allBits));
        errors[1] = __vandc(__vsubfp(particles->mPrevPos, scalarParticles->mPrevPos), __vslw(allBits, allBits));
        if (vec_any_gt(__vmaxfp(errors[0], errors[1]), vEpsilon))
        {
            printf("Solver error: %d\n"
                   "    <%12g,%12g,%12g,%12g;%12g,%12g,%12g,%12g>\n"
                   "    <%12g,%12g,%12g,%12g;%12g,%12g,%12g,%12g>\n"
                   "    <%12g,%12g,%12g,%12g;%12g,%12g,%12g,%12g>\n",
                   i,
                   (float)particles->mPos.GetX(), (float)particles->mPos.GetY(), (float)particles->mPos.GetZ(), (float)particles->mPos.GetW(),
                   (float)particles->mPrevPos.GetX(), (float)particles->mPrevPos.GetY(), (float)particles->mPrevPos.GetZ(), (float)particles->mPrevPos.GetW(),
                   (float)scalarParticles->mPos.GetX(), (float)scalarParticles->mPos.GetY(), (float)scalarParticles->mPos.GetZ(), (float)scalarParticles->mPos.GetW(),
                   (float)scalarParticles->mPrevPos.GetX(), (float)scalarParticles->mPrevPos.GetY(), (float)scalarParticles->mPrevPos.GetZ(), (float)scalarParticles->mPrevPos.GetW(),
                   errors[0].x, errors[0].y, errors[0].z, errors[0].w,
                   errors[1].x, errors[1].y, errors[1].z, errors[1].w);
        }
    }

    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(iparticles);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(vparticles);
}

/**
  \brief Scalar particle distance solver: for every constraint whose particle is closer to its
         reference particle than the minimum length (less the compression tolerance) or farther
         than the maximum, moves both apart or together along the line between them, each by its
         share of the inverse masses (the w of mPos); a locked particle does not move.
  \param effect  The effect whose particles are solved.
*/

#line 198
// 0x82F4FAB0
void ConstraintsSet::ParticleDistanceSolve_scalar(const Effect *effect) const
{

    PROFILE_SCOPE(ParticleDistanceConstraintSet);

    const int nbIterations = effect->GetConstraintTuningParameters().mNbIterations;
    const float compression = effect->GetConstraintTuningParameters().mCompression;
    Particle *particles = effect->GetParticles();

    for (int iteration = 0; iteration < nbIterations; ++iteration)
    {
        for (int i = 0; i < mNbConstraintOctets; ++i)
        {
            for (int j = 0; j < 8; ++j)
            {
                const int particleIdx = mArray[i].mParticleIdx[j];
                const int refIdx = mArray[i].mRefObjIdx[j];
                if (refIdx < 0 || particleIdx < 0)
                    continue;

                Particle &particle = particles[particleIdx];
                Particle &ref = particles[refIdx];

                rw::math::vpu::Vector4 delta = particle.mPos - ref.mPos;
                delta.SetW(0.0f);
                const float dist = rw::math::vpu::Magnitude(delta);
                if (dist > Epsilon)
                {
                    rw::math::vpu::Vector4 repulse;
                    if (dist < mArray[i].mMin[j] - compression)
                    {
                        // Too short: push the two apart.
                        const float refInvMass = ref.mPos.GetW();
                        const float particleInvMass = particle.mPos.GetW();
                        const bool refLocked = ref.IsLocked();
                        const bool particleLocked = particle.IsLocked();
                        repulse = delta;
                        const float diff = (mArray[i].mMin[j] - compression - dist) / ((particleInvMass + refInvMass) * dist);
                        repulse = delta * (diff * refInvMass);
                        rw::math::vpu::Vector4 move = delta * (diff * particleInvMass);
                        if (!refLocked)
                            ref.mPos -= repulse;
                        else
                            move += repulse;
                        if (!particleLocked)
                            particle.mPos += move;
                    }
                    else if (dist > mArray[i].mMax[j])
                    {
                        // Too long: pull the two together.
                        const float refInvMass = ref.mPos.GetW();
                        const float particleInvMass = particle.mPos.GetW();
                        const bool refLocked = ref.IsLocked();
                        const bool particleLocked = particle.IsLocked();
                        repulse = delta;
                        const float diff = (dist - mArray[i].mMax[j]) / ((particleInvMass + refInvMass) * dist);
                        repulse = delta * (refInvMass * diff);
                        rw::math::vpu::Vector4 move = delta * (particleInvMass * diff);
                        if (!refLocked)
                            ref.mPos += repulse;
                        else
                            move -= repulse; // binary bug, kept: should add the locked reference's share (as the branch above does)
                        if (!particleLocked)
                            particle.mPos -= move;
                    }
                }
            }
        }
    }
}





















/**
  \brief Vector particle distance solver for one quartet (four constraints) of an octet: the
         particles and their references are loaded and transposed to x/y/z/w rows, and each
         constraint that is too short or too long moves both ends along the line between them
         by their share of the inverse masses (w), as ParticleDistanceSolve_scalar does.
  \param particles             The effect's particles.
  \param constraints           The octet.
  \param quartet               0 for slots 0-3, 1 for slots 4-7.
  \param v0                    0 in each element.
  \param v1                    1.0f in each element.
  \param vNeg1                 -1.0f in each element.
  \param vHalf                 0.5f in each element.
  \param compressionTolerance  How much shorter than its minimum a constraint may get.
  \param vEpsilon              Constraints shorter than this are left alone.
*/
// 0x82F493D8
static void ParticleDistanceSolver_4way(Particle *particles, const ConstraintOctet &constraints, unsigned int quartet, __vector4 v0, __vector4 v1, __vector4 vNeg1, __vector4 vHalf, __vector4 compressionTolerance, __vector4 vEpsilon)
{
    const __vector4 minLength = *(const __vector4 *)&constraints.mMin[quartet * 4];
    const __vector4 maxLength = *(const __vector4 *)&constraints.mMax[quartet * 4];

    Particle &ref0 = particles[constraints.mRefObjIdx[quartet * 4 + 0]];
    Particle &ref1 = particles[constraints.mRefObjIdx[quartet * 4 + 1]];
    Particle &ref2 = particles[constraints.mRefObjIdx[quartet * 4 + 2]];
    Particle &ref3 = particles[constraints.mRefObjIdx[quartet * 4 + 3]];
    Particle &particle0 = particles[constraints.mParticleIdx[quartet * 4 + 0]];
    Particle &particle1 = particles[constraints.mParticleIdx[quartet * 4 + 1]];
    Particle &particle2 = particles[constraints.mParticleIdx[quartet * 4 + 2]];
    Particle &particle3 = particles[constraints.mParticleIdx[quartet * 4 + 3]];

    __vector4 refX, refY, refZ, refW;
    vec_transpose(ref0.mPos, ref1.mPos, ref2.mPos, ref3.mPos, refX, refY, refZ, refW);
    __vector4 posX, posY, posZ, posW;
    vec_transpose(particle0.mPos, particle1.mPos, particle2.mPos, particle3.mPos, posX, posY, posZ, posW);

    const __vector4 dx = __vsubfp(posX, refX);
    const __vector4 dy = __vsubfp(posY, refY);
    const __vector4 dz = __vsubfp(posZ, refZ);
    const __vector4 dist = vec_sqrt(__vmaddfp(dx, dx, __vmaddfp(dy, dy, __vmulfp(dz, dz))), v0, v1, vHalf);

    const __vector4 minDist = __vsubfp(minLength, compressionTolerance);
    const __vector4 isValid = __vcmpgtfp(dist, vEpsilon);
    const __vector4 isTooShort = __vcmpgefp(minDist, dist);
    const __vector4 isTooLong = __vcmpgtfp(dist, maxLength);

    // A particle is free (not locked) when the w of its previous position is not negative.
    const __vector4 refFree = __vand(__vcmpgefp(vec_extract3(ref0.mPrevPos, ref1.mPrevPos, ref2.mPrevPos, ref3.mPrevPos), v0), isValid);
    const __vector4 particleFree = __vand(__vcmpgefp(vec_extract3(particle0.mPrevPos, particle1.mPrevPos, particle2.mPrevPos, particle3.mPrevPos), v0), isValid);

    const __vector4 invDenominator = vec_recip(__vmulfp(dist, __vaddfp(refW, posW)), v1);
    const __vector4 shortScale = __vmulfp(__vsubfp(dist, minDist), invDenominator);
    const __vector4 longScale = __vmulfp(__vsubfp(dist, maxLength), invDenominator);
    const __vector4 refShort = __vmulfp(refW, shortScale);
    const __vector4 refLong = __vmulfp(refW, longScale);
    const __vector4 posShort = __vmulfp(posW, shortScale);
    const __vector4 posLong = __vmulfp(posW, longScale);

    const __vector4 refMoveX = __vsel(__vsel(v0, __vmulfp(dx, refLong), isTooLong), __vmulfp(dx, refShort), isTooShort);
    const __vector4 refMoveY = __vsel(__vsel(v0, __vmulfp(dy, refLong), isTooLong), __vmulfp(dy, refShort), isTooShort);
    const __vector4 refMoveZ = __vsel(__vsel(v0, __vmulfp(dz, refLong), isTooLong), __vmulfp(dz, refShort), isTooShort);
    const __vector4 posMoveX = __vsel(__vsel(v0, __vmulfp(dx, posLong), isTooLong), __vmulfp(dx, posShort), isTooShort);
    const __vector4 posMoveY = __vsel(__vsel(v0, __vmulfp(dy, posLong), isTooLong), __vmulfp(dy, posShort), isTooShort);
    const __vector4 posMoveZ = __vsel(__vsel(v0, __vmulfp(dz, posLong), isTooLong), __vmulfp(dz, posShort), isTooShort);

    // A locked reference's share goes to the particle. Binary bug, kept: the share is the x
    // component of the too-short move only, and it is applied to all three axes.
    const __vector4 lockedRefShare = __vsel(__vmulfp(__vmulfp(dx, refShort), vNeg1), v0, refFree);

    const __vector4 newRefX = __vaddfp(refX, __vsel(v0, refMoveX, refFree));
    const __vector4 newRefY = __vaddfp(refY, __vsel(v0, refMoveY, refFree));
    const __vector4 newRefZ = __vaddfp(refZ, __vsel(v0, refMoveZ, refFree));
    const __vector4 newPosX = __vsubfp(posX, __vsel(v0, __vsubfp(posMoveX, lockedRefShare), particleFree));
    const __vector4 newPosY = __vsubfp(posY, __vsel(v0, __vsubfp(posMoveY, lockedRefShare), particleFree));
    const __vector4 newPosZ = __vsubfp(posZ, __vsel(v0, __vsubfp(posMoveZ, lockedRefShare), particleFree));

    // Written back with w = 1.
    vec_transpose(newRefX, newRefY, newRefZ, v1, ref0.mPos, ref1.mPos, ref2.mPos, ref3.mPos);
    vec_transpose(newPosX, newPosY, newPosZ, v1, particle0.mPos, particle1.mPos, particle2.mPos, particle3.mPos);
}



































































/**
  \brief Vector particle distance solver: ParticleDistanceSolver_4way on both quartets of every
         octet, the set's iteration count times.
  \param effect  The effect whose particles are solved.
*/
// 0x82F50040
void ConstraintsSet::ParticleDistanceSolve_vector(const Effect *effect) const
{

    PROFILE_SCOPE(ParticleDistanceConstraintSet);

    const ConstraintOctet *constraints = mArray;
    Particle *particles = effect->GetParticles();
    float ct = effect->GetConstraintTuningParameters().mCompression;
    const int nbConstraintOctets = mNbConstraintOctets;
    __dcbt(0, constraints);

    const __vector4 vEpsilon = vec_loadsplatword(&Epsilon);
    const int nbIterations = effect->GetConstraintTuningParameters().mNbIterations;
    const __vector4 vNeg1 = __vcfsx(__vspltisw(-1), 0);
    const __vector4 v0 = __vspltisw(0);
    const __vector4 compressionTolerance = vec_loadsplatword(&ct);
    const __vector4 v1 = __vcfux(__vspltisw(1), 0);
    const __vector4 vHalf = __vcfux(__vspltisw(1), 1);

    for (int iteration = 0; iteration < nbIterations; ++iteration)
    {
        const ConstraintOctet *octet = constraints;
        for (int count = nbConstraintOctets; count > 0; --count, ++octet)
        {
            __dcbt(128, octet);
            ParticleDistanceSolver_4way(particles, *octet, 0, v0, v1, vNeg1, vHalf, compressionTolerance, vEpsilon);
            ParticleDistanceSolver_4way(particles, *octet, 1, v0, v1, vNeg1, vHalf, compressionTolerance, vEpsilon);
        }
    }
}


/**
  \brief Scalar driver solver: keeps every free particle within its constraint length of its
         driver (a position and a normal), measured in a space where the vertical distance and
         the distance along the normal are scaled by the tuning; a particle behind the driver's
         plane is brought back onto it. The particle's offset from the driver is then scaled by
         the effect's scale. A locked particle is placed on its driver. The debug colours mark
         the corrections (green: too far, blue: behind the plane).
  \param effect  The effect whose particles are solved.
*/
// 0x82F508F0
void ConstraintsSet::DriverSolve_scalar(const Effect *effect) const
{

    PROFILE_SCOPE(DriverConstraintSet);

    Particle *particles = effect->GetParticles();
    ParticleDebug *particlesDebug = effect->GetParticlesDebug();
    const float vertDistanceScale = effect->GetConstraintTuningParameters().mVertDistanceScale;
    PosNormPair *drivers = effect->GetDrivers();
    const float normDistanceScale = effect->GetConstraintTuningParameters().mNormDistanceScale;
    const float effectScale = effect->GetScale();

    for (int iteration = 0; iteration < mNbIterations; ++iteration)
    {
        for (int i = 0; i < mNbConstraintOctets; ++i)
        {
            for (int j = 0; j < 8; ++j)
            {
                const int driverIdx = mArray[i].mRefObjIdx[j];
                const int particleIdx = mArray[i].mParticleIdx[j];
                if (particleIdx < 0 || driverIdx < 0)
                    continue;

                Particle &particle = particles[particleIdx];
                const PosNormPair &driver = drivers[driverIdx];
                if (particle.mPrevPos.GetW() >= 0.0f)
                {
                    // A positive minimum is a length on the inside of the driver (the normal is
                    // flipped); otherwise the maximum is used.
                    float length = mArray[i].mMin[j];
                    float sign;
                    if (length > 0.0f)
                        sign = -1.0f;
                    else
                    {
                        sign = 1.0f;
                        length = mArray[i].mMax[j];
                    }

                    const rw::math::vpu::Vector4 normal = driver.mNormal * sign;
                    float normalLength = effect->GetConstraintTuningParameters().mNormDistanceScale * sign;
                    ParticleDebug &debug = particlesDebug[mArray[i].mParticleIdx[j]];
                    if (effect->GetConstraintTuningParameters().mUseConstraintLengthOnNormals)
                        normalLength *= length;
                    debug.mLength = normalLength;

                    // The particle's offset to the driver, in the scaled space.
                    rw::math::vpu::Vector4 pos = driver.mPosition;
                    pos -= particle.mPos;
                    rw::math::vpu::Vector4 tempNormal = normal;
                    pos.SetW(0.0f);
                    pos.SetY(pos.GetY() * (1.0f / vertDistanceScale));
                    const float along = rw::math::vpu::Dot(pos, normal);
                    const rw::math::vpu::Vector4 alongNormal = normal * along;
                    tempNormal = (1.0f / normDistanceScale) * alongNormal;
                    pos = pos - alongNormal + tempNormal;

                    const float dist = rw::math::vpu::Magnitude(pos);
                    if (dist > length)
                    {
                        // Too far: move the excess back, unscaled, toward the driver.
                        const rw::math::vpu::Vector4 correction = pos * ((dist - length) / dist);
                        const float correctionAlong = rw::math::vpu::Dot(correction, normal);
                        const rw::math::vpu::Vector4 correctionNormal = normal * correctionAlong;
                        tempNormal = correctionNormal * normDistanceScale;
                        pos = correction - correctionNormal + tempNormal;
                        pos.SetY(pos.GetY() * vertDistanceScale);
                        particle.mPos += pos;
                        debug.mColor += xcore::tRGBA(0.0f, 1.0f, 0.0f, 1.0f);
                    }

                    pos = driver.mPosition;
                    pos -= particle.mPos;
                    tempNormal = normal;
                    pos.SetW(0.0f);
                    const float behind = rw::math::vpu::Dot(pos, tempNormal);
                    if (behind > 0.0f)
                    {
                        // Behind the driver's plane: back onto it.
                        tempNormal = normal * behind;
                        particle.mPos += tempNormal;
                        debug.mColor += xcore::tRGBA(0.0f, 0.0f, 1.0f, 0.0f);
                    }

                    pos = particle.mPos;
                    pos -= driver.mPosition;
                    pos *= effectScale;
                    particle.mPos = driver.mPosition;
                    particle.mPos += pos;
                }
                else
                {
                    particle.Init(driver.mPosition);
                }
            }
        }
    }
}






















/**
  \brief Vector driver solver for one quartet: four consecutive particles and their four drivers
         (a driver set's particles and drivers are stored in constraint order), solved as
         DriverSolve_scalar does, minus the debug colours.
  \param drivers             The quartet's first driver.
  \param particles           The quartet's first particle.
  \param constraints         The octet.
  \param quartet             0 for slots 0-3, 1 for slots 4-7.
  \param vScale              The effect's scale.
  \param vVertDistScale      The tuning's vertical distance scale.
  \param vNormDistScale      The tuning's normal distance scale.
  \param vInvVertDistScale   1 / vVertDistScale.
  \param vInvNormDistScale   1 / vNormDistScale.
  \param v0                  0 in each element.
  \param v1                  1.0f in each element.
  \param vNeg1               -1.0f in each element.
  \param vHalf               0.5f in each element.
*/
// 0x82F49778
static void DriverSolver_4way(PosNormPair *drivers, Particle *particles, const ConstraintOctet &constraints, unsigned int quartet, __vector4 vScale, __vector4 vVertDistScale, __vector4 vNormDistScale, __vector4 vInvVertDistScale, __vector4 vInvNormDistScale, __vector4 v0, __vector4 v1, __vector4 vNeg1, __vector4 vHalf)
{
    const __vector4 minLength = *(const __vector4 *)&constraints.mMin[quartet * 4];
    const __vector4 maxLength = *(const __vector4 *)&constraints.mMax[quartet * 4];

    // A positive minimum is a length on the inside of the driver (the normal is flipped);
    // otherwise the maximum is used.
    const __vector4 isInside = __vcmpgtfp(minLength, v0);
    const __vector4 sign = __vsel(v1, vNeg1, isInside);
    const __vector4 length = __vsel(maxLength, minLength, isInside);

    __vector4 posX, posY, posZ, posW;
    vec_transpose(particles[0].mPos, particles[1].mPos, particles[2].mPos, particles[3].mPos, posX, posY, posZ, posW);
    __vector4 driverX, driverY, driverZ;
    vec_transpose(drivers[0].mPosition, drivers[1].mPosition, drivers[2].mPosition, drivers[3].mPosition, driverX, driverY, driverZ);
    __vector4 normalX, normalY, normalZ;
    vec_transpose(drivers[0].mNormal, drivers[1].mNormal, drivers[2].mNormal, drivers[3].mNormal, normalX, normalY, normalZ);
    normalX = __vmulfp(normalX, sign);
    normalY = __vmulfp(normalY, sign);
    normalZ = __vmulfp(normalZ, sign);
    const __vector4 isFree = __vcmpgefp(vec_extract3(particles[0].mPrevPos, particles[1].mPrevPos, particles[2].mPrevPos, particles[3].mPrevPos), v0);

    // The particle's offset to the driver, in the scaled space.
    const __vector4 dx = __vsubfp(driverX, posX);
    const __vector4 dy = __vmulfp(__vsubfp(driverY, posY), vInvVertDistScale);
    const __vector4 dz = __vsubfp(driverZ, posZ);
    const __vector4 along = __vmaddfp(normalX, dx, __vmaddfp(normalY, dy, __vmulfp(normalZ, dz)));
    const __vector4 alongX = __vmulfp(normalX, along);
    const __vector4 alongY = __vmulfp(normalY, along);
    const __vector4 alongZ = __vmulfp(normalZ, along);
    const __vector4 offsetX = __vmaddfp(alongX, vInvNormDistScale, __vsubfp(dx, alongX));
    const __vector4 offsetY = __vmaddfp(alongY, vInvNormDistScale, __vsubfp(dy, alongY));
    const __vector4 offsetZ = __vmaddfp(alongZ, vInvNormDistScale, __vsubfp(dz, alongZ));

    const __vector4 distSquared = __vmaddfp(offsetX, offsetX, __vmaddfp(offsetY, offsetY, __vmulfp(offsetZ, offsetZ)));
    const __vector4 invDist = __vsel(vec_recip_sqrt(distSquared, v0, v1, vHalf), v0, __vcmpeqfp(distSquared, v0));
    const __vector4 dist = __vmulfp(distSquared, invDist);

    // Too far: move the excess back, unscaled, toward the driver.
    const __vector4 isTooFar = __vcmpgtfp(dist, length);
    const __vector4 excess = __vmulfp(__vsubfp(dist, length), invDist);
    const __vector4 correctionX = __vmulfp(offsetX, excess);
    const __vector4 correctionY = __vmulfp(offsetY, excess);
    const __vector4 correctionZ = __vmulfp(offsetZ, excess);
    const __vector4 correctionAlong = __vmaddfp(normalX, correctionX, __vmaddfp(normalY, correctionY, __vmulfp(normalZ, correctionZ)));
    const __vector4 correctionAlongX = __vmulfp(normalX, correctionAlong);
    const __vector4 correctionAlongY = __vmulfp(normalY, correctionAlong);
    const __vector4 correctionAlongZ = __vmulfp(normalZ, correctionAlong);
    const __vector4 farX = __vsel(posX, __vaddfp(posX, __vmaddfp(correctionAlongX, vNormDistScale, __vsubfp(correctionX, correctionAlongX))), isTooFar);
    const __vector4 farY = __vsel(posY, __vmaddfp(__vmaddfp(correctionAlongY, vNormDistScale, __vsubfp(correctionY, correctionAlongY)), vVertDistScale, posY), isTooFar);
    const __vector4 farZ = __vsel(posZ, __vaddfp(posZ, __vmaddfp(correctionAlongZ, vNormDistScale, __vsubfp(correctionZ, correctionAlongZ))), isTooFar);

    // Behind the driver's plane: back onto it.
    const __vector4 behind = __vmaddfp(normalX, __vsubfp(driverX, farX), __vmaddfp(normalY, __vsubfp(driverY, farY), __vmulfp(normalZ, __vsubfp(driverZ, farZ))));
    const __vector4 isBehind = __vcmpgtfp(behind, v0);
    const __vector4 planeX = __vsel(farX, __vmaddfp(normalX, behind, farX), isBehind);
    const __vector4 planeY = __vsel(farY, __vmaddfp(normalY, behind, farY), isBehind);
    const __vector4 planeZ = __vsel(farZ, __vmaddfp(normalZ, behind, farZ), isBehind);

    // A locked particle is put on its driver; the offset from the driver is scaled by the
    // effect's scale. Written back with the particles' w.
    const __vector4 resultX = __vmaddfp(__vsubfp(__vsel(driverX, planeX, isFree), driverX), vScale, driverX);
    const __vector4 resultY = __vmaddfp(__vsubfp(__vsel(driverY, planeY, isFree), driverY), vScale, driverY);
    const __vector4 resultZ = __vmaddfp(__vsubfp(__vsel(driverZ, planeZ, isFree), driverZ), vScale, driverZ);
    vec_transpose(resultX, resultY, resultZ, posW, particles[0].mPos, particles[1].mPos, particles[2].mPos, particles[3].mPos);
}














































/**
  \brief Vector driver solver: DriverSolver_4way on both quartets of every octet, the set's
         iteration count times; the set's particles and drivers are walked in constraint order.
  \param effect  The effect whose particles are solved.
*/
// 0x82F51138
void ConstraintsSet::DriverSolve_vector(const Effect *effect) const
{

    PROFILE_SCOPE(DriverConstraintSet);

    // The constraint, driver and particle streams.
    const ConstraintOctet *constraints = mArray;
    int private_loopcount_constraintstream = mNbConstraintOctets;
    __dcbt(0, constraints);
    PosNormPair *drivers = effect->GetDrivers();
    int private_loopcounter_driverstream = 0;
    __dcbt(0, drivers);

    const __vector4 v1 = __vcfux(__vspltisw(1), 0);
    const __vector4 v0 = __vspltisw(0);
    const __vector4 vHalf = __vcfux(__vspltisw(1), 1);
    const __vector4 vVertDistScale = vec_loadsplatword(&effect->GetConstraintTuningParameters().mVertDistanceScale);
    const __vector4 vNeg1 = __vcfsx(__vspltisw(-1), 0);
    const __vector4 vNormDistScale = vec_loadsplatword(&effect->GetConstraintTuningParameters().mNormDistanceScale);
    float effectScale = effect->GetScale();
    const __vector4 vInvVertDistScale = vec_recip(vVertDistScale, v1);
    const __vector4 vInvNormDistScale = vec_recip(vNormDistScale, v1);
    const __vector4 vScale = vec_loadsplatword(&effectScale);

    // The streams restart on each iteration after the first.
    const ConstraintOctet *octet = constraints;
    PosNormPair *driver = drivers;
    for (int cIter = 0; cIter < mNbIterations; ++cIter)
    {
        if (cIter != 0)
        {
            octet = constraints;
            private_loopcounter_driverstream = 0;
            driver = drivers;
        }
        Particle *particle = effect->GetParticles();
        __dcbt(0, particle);

        private_loopcounter_driverstream += private_loopcount_constraintstream;
        for (int count = private_loopcount_constraintstream; count > 0; --count)
        {
            __dcbt(128, octet);
            __dcbt(128, driver);
            __dcbt(128, particle);
            DriverSolver_4way(driver, particle, *octet, 0, vScale, vVertDistScale, vNormDistScale, vInvVertDistScale, vInvNormDistScale, v0, v1, vNeg1, vHalf);
            DriverSolver_4way(driver + 4, particle + 4, *octet, 1, vScale, vVertDistScale, vNormDistScale, vInvVertDistScale, vInvNormDistScale, v0, v1, vNeg1, vHalf);
            ++octet;
            driver += 8;
            particle += 8;
        }
    }
}

/**
  \brief Scalar tube solver: the set's collision volume is a tube of radius 0.5 along x from 0
         to 1 in its local space; every free particle inside it is pushed out radially to its
         surface.
  \param effect  The effect whose particles are solved.
*/

#line 795
// 0x82F51940
void ConstraintsSet::TubeSolve_scalar(const Effect *effect) const
{

    PROFILE_SCOPE(TubeConstraintSet);

    Particle *particles = effect->GetParticles();
    const VolumeTransform *volume = effect->GetVolumesTransform(mRefObjIndex);

    for (int iteration = 0; iteration < mNbIterations; ++iteration)
    {
        for (int i = 0; i < mNbConstraintOctets; ++i)
        {
            for (int j = 0; j < 8; ++j)
            {
                const int particleIdx = mArray[i].mParticleIdx[j];
                if (particleIdx < 0)
                    continue;

                Particle &particle = particles[particleIdx];
                if (!(particle.mPrevPos.GetW() >= 0.0f))
                    continue;

                const rw::math::vpu::Vector3 localPos = rw::math::vpu::TransformPoint(rw::math::vpu::Vector3(particle.mPos.GetVector()), volume->mInvTransform);
                if (1.0f > localPos.GetX() && localPos.GetX() > 0.0f)
                {
                    float mag = localPos.GetY() * localPos.GetY() + localPos.GetZ() * localPos.GetZ();
                    if (mag < 0.25f)
                    {
                        // Inside: scale the radial offset out to the radius.
                        mag = 0.5f / (float)rw::math::vpu::Sqrt(mag);
                        const float scale = rw::math::vpu::VecFloat(mag) - 1.0f;
                        rw::math::vpu::Vector3 repulse(0.0f, (float)localPos.GetY() * scale, (float)localPos.GetZ() * scale);
                        repulse = rw::math::vpu::TransformVector(repulse, volume->mTransform);
                        const float w = particle.mPos.GetW();
                        particle.mPos = rw::math::vpu::Vector4(rw::math::vpu::Vector3(particle.mPos.GetVector()) + repulse, w);
                    }
                }
            }
        }
    }
}



















/**
  \brief Vector tube solver for one quartet of an octet, as TubeSolve_scalar: the particles are
         taken into the volume's local space, and those inside the tube are pushed out radially
         to its surface.
  \param particles      The effect's particles.
  \param constraints    The octet.
  \param quartet        0 for slots 0-3, 1 for slots 4-7.
  \param t00            The volume's transform, element row 0 column 0 splatted (t01 .. t22 likewise;
                        rows 0-2: no translation, the offsets are vectors).
  \param i00            The volume's inverse transform, element row 0 column 0 splatted (i01 .. i32
                        likewise; row 3 is the translation).
  \param v0             0 in each element.
  \param v1             1.0f in each element.
  \param vNeg1          -1.0f in each element.
  \param vHalf          0.5f in each element.
  \param baseRadius     The tube's radius.
  \param baseRadiusSqr  The square of the radius.
  \param baseHeight     The tube's length along local x.
*/
// 0x82F49A80
static void TubeSolver_4way(Particle *particles, const ConstraintOctet &constraints, unsigned int quartet, __vector4 t00, __vector4 t01, __vector4 t02, __vector4 t10, __vector4 t11, __vector4 t12, __vector4 t20, __vector4 t21, __vector4 t22, __vector4 i00, __vector4 i01, __vector4 i02, __vector4 i10, __vector4 i11, __vector4 i12, __vector4 i20, __vector4 i21, __vector4 i22, __vector4 i30, __vector4 i31, __vector4 i32, __vector4 v0, __vector4 v1, __vector4 vNeg1, __vector4 vHalf, __vector4 baseRadius, __vector4 baseRadiusSqr, __vector4 baseHeight)
{
    Particle &particle0 = particles[constraints.mParticleIdx[quartet * 4 + 0]];
    Particle &particle1 = particles[constraints.mParticleIdx[quartet * 4 + 1]];
    Particle &particle2 = particles[constraints.mParticleIdx[quartet * 4 + 2]];
    Particle &particle3 = particles[constraints.mParticleIdx[quartet * 4 + 3]];

    __vector4 posX, posY, posZ, posW;
    vec_transpose(particle0.mPos, particle1.mPos, particle2.mPos, particle3.mPos, posX, posY, posZ, posW);

    const __vector4 localX = __vmaddfp(i00, posX, __vmaddfp(i10, posY, __vmaddfp(i20, posZ, i30)));
    const __vector4 localY = __vmaddfp(i01, posX, __vmaddfp(i11, posY, __vmaddfp(i21, posZ, i31)));
    const __vector4 localZ = __vmaddfp(i02, posX, __vmaddfp(i12, posY, __vmaddfp(i22, posZ, i32)));
    const __vector4 isAlong = __vand(__vcmpgtfp(baseHeight, localX), __vcmpgtfp(localX, v0));
    const __vector4 distSquared = __vmaddfp(localY, localY, __vmulfp(localZ, localZ));
    const __vector4 isFree = __vcmpgefp(vec_extract3(particle0.mPrevPos, particle1.mPrevPos, particle2.mPrevPos, particle3.mPrevPos), v0);
    const __vector4 isInside = __vand(__vand(isFree, __vcmpgtfp(baseRadiusSqr, distSquared)), isAlong);

    // Push out to the radius: the radial offset times radius / distance - 1, back in world space
    // (it has no x).
    const __vector4 scale = __vmaddfp(baseRadius, vec_recip_sqrt(distSquared, v0, v1, vHalf), vNeg1);
    const __vector4 repulseY = __vmulfp(localY, scale);
    const __vector4 repulseZ = __vmulfp(localZ, scale);
    const __vector4 repulseWorldX = __vmaddfp(t00, v0, __vmaddfp(t10, repulseY, __vmaddfp(t20, repulseZ, v0)));
    const __vector4 repulseWorldY = __vmaddfp(t01, v0, __vmaddfp(t11, repulseY, __vmaddfp(t21, repulseZ, v0)));
    const __vector4 repulseWorldZ = __vmaddfp(t02, v0, __vmaddfp(t12, repulseY, __vmaddfp(t22, repulseZ, v0)));

    const __vector4 newX = __vaddfp(posX, __vsel(v0, repulseWorldX, isInside));
    const __vector4 newY = __vaddfp(posY, __vsel(v0, repulseWorldY, isInside));
    const __vector4 newZ = __vaddfp(posZ, __vsel(v0, repulseWorldZ, isInside));
    vec_transpose(newX, newY, newZ, posW, particle0.mPos, particle1.mPos, particle2.mPos, particle3.mPos);
}




























/**
  \brief Vector tube solver: TubeSolver_4way on both quartets of every octet, the set's iteration
         count times, with the tube of radius 0.5 and length 1.
  \param effect  The effect whose particles are solved.
*/
// 0x82F51D78
void ConstraintsSet::TubeSolve_vector(const Effect *effect) const
{

    PROFILE_SCOPE(TubeConstraintSet);

    const VolumeTransform *vptr = effect->GetVolumesTransform(mRefObjIndex);
    __dcbt(0, vptr);
    const rw::math::vpu::Matrix44 *iptr = &vptr->mInvTransform;

    // The constraint stream.
    int private_loopcount_constraintstream = mNbConstraintOctets;
    int private_loopiter_constraintstream = 1;
    int private_loopcounter_constraintstream = 0;
    const ConstraintOctet *private_inputstream_constraintstream = mArray;
    const ConstraintOctet *private_inputstream_base_constraintstream = private_inputstream_constraintstream;
    __dcbt(0, private_inputstream_constraintstream);

    const float *transform = (const float *)&vptr->mTransform;
    const float *inverse = (const float *)iptr;
    const __vector4 t00 = vec_loadsplatword(&transform[0]);
    const __vector4 t01 = vec_loadsplatword(&transform[1]);
    const __vector4 t02 = vec_loadsplatword(&transform[2]);
    const __vector4 t10 = vec_loadsplatword(&transform[4]);
    const __vector4 t11 = vec_loadsplatword(&transform[5]);
    const __vector4 t12 = vec_loadsplatword(&transform[6]);
    const __vector4 t20 = vec_loadsplatword(&transform[8]);
    const __vector4 t21 = vec_loadsplatword(&transform[9]);
    const __vector4 t22 = vec_loadsplatword(&transform[10]);
    const __vector4 i00 = vec_loadsplatword(&inverse[0]);
    const __vector4 i01 = vec_loadsplatword(&inverse[1]);
    const __vector4 i02 = vec_loadsplatword(&inverse[2]);
    const __vector4 i10 = vec_loadsplatword(&inverse[4]);
    const __vector4 i11 = vec_loadsplatword(&inverse[5]);
    const __vector4 i12 = vec_loadsplatword(&inverse[6]);
    const __vector4 i20 = vec_loadsplatword(&inverse[8]);
    const __vector4 i21 = vec_loadsplatword(&inverse[9]);
    const __vector4 i22 = vec_loadsplatword(&inverse[10]);
    const __vector4 i30 = vec_loadsplatword(&inverse[12]);
    const __vector4 i31 = vec_loadsplatword(&inverse[13]);
    const __vector4 i32 = vec_loadsplatword(&inverse[14]);
    const __vector4 vHalf = __vcfux(__vspltisw(1), 1);
    const __vector4 vNeg1 = __vcfsx(__vspltisw(-1), 0);
    const __vector4 v1 = __vcfux(__vspltisw(1), 0);
    Particle *particles = effect->GetParticles();
    const __vector4 v0 = __vspltisw(0);
    const __vector4 baseRadius = vHalf;
    const __vector4 baseRadiusSqr = __vmulfp(vHalf, vHalf);
    const __vector4 baseHeight = v1;

    for (private_loopcounter_constraintstream = 0; private_loopcounter_constraintstream < mNbIterations; private_loopcounter_constraintstream += private_loopiter_constraintstream)
    {
        if (private_loopcounter_constraintstream != 0)
            private_inputstream_constraintstream = private_inputstream_base_constraintstream;
        for (int count = private_loopcount_constraintstream; count > 0; --count)
        {
            const ConstraintOctet &octet = *private_inputstream_constraintstream++;
            __dcbt(128, &octet);
            TubeSolver_4way(particles, octet, 0, t00, t01, t02, t10, t11, t12, t20, t21, t22, i00, i01, i02, i10, i11, i12, i20, i21, i22, i30, i31, i32, v0, v1, vNeg1, vHalf, baseRadius, baseRadiusSqr, baseHeight);
            TubeSolver_4way(particles, octet, 1, t00, t01, t02, t10, t11, t12, t20, t21, t22, i00, i01, i02, i10, i11, i12, i20, i21, i22, i30, i31, i32, v0, v1, vNeg1, vHalf, baseRadius, baseRadiusSqr, baseHeight);
        }
    }
}

/**
  \brief Scalar sphere solver: the set's collision volume is a sphere of radius 0.5 around its
         local origin; every free particle inside it is pushed out to its surface.
  \param effect  The effect whose particles are solved.
*/

#line 1001
// 0x82F52528
void ConstraintsSet::SphereSolve_scalar(const Effect *effect) const
{

    PROFILE_SCOPE(SphereConstraintSet);

    const VolumeTransform *volume = effect->GetVolumesTransform(mRefObjIndex);
    Particle *particles = effect->GetParticles();

    for (int iteration = 0; iteration < mNbIterations; ++iteration)
    {
        for (int i = 0; i < mNbConstraintOctets; ++i)
        {
            for (int j = 0; j < 8; ++j)
            {
                const int particleIdx = mArray[i].mParticleIdx[j];
                if (particleIdx < 0)
                    continue;

                Particle &particle = particles[particleIdx];
                if (!(particle.mPrevPos.GetW() >= 0.0f))
                    continue;

                const rw::math::vpu::Vector3 localPos = rw::math::vpu::TransformPoint(rw::math::vpu::Vector3(particle.mPos.GetVector()), volume->mInvTransform);
                float mag = localPos.GetX() * localPos.GetX() + localPos.GetY() * localPos.GetY() + localPos.GetZ() * localPos.GetZ();
                if (mag < 0.25f)
                {
                    // Inside: scale the offset from the centre out to the radius.
                    mag = 0.5f / (float)rw::math::vpu::Sqrt(mag);
                    const float scale = rw::math::vpu::VecFloat(mag) - 1.0f;
                    rw::math::vpu::Vector3 repulse((float)localPos.GetX() * scale, (float)localPos.GetY() * scale, (float)localPos.GetZ() * scale);
                    repulse = rw::math::vpu::TransformVector(repulse, volume->mTransform);
                    const float w = particle.mPos.GetW();
                    particle.mPos = rw::math::vpu::Vector4(rw::math::vpu::Vector3(particle.mPos.GetVector()) + repulse, w);
                }
            }
        }
    }
}











/**
  \brief Vector sphere solver for one quartet of an octet, as SphereSolve_scalar: the particles
         are taken into the volume's local space, and those inside the sphere are pushed out to
         its surface.
  \param particles      The effect's particles.
  \param constraints    The octet.
  \param quartet        0 for slots 0-3, 1 for slots 4-7.
  \param t00            The volume's transform, element row 0 column 0 splatted (t01 .. t22 likewise).
  \param i00            The volume's inverse transform, element row 0 column 0 splatted (i01 .. i32
                        likewise; row 3 is the translation).
  \param v0             0 in each element.
  \param v1             1.0f in each element.
  \param vNeg1          -1.0f in each element.
  \param vHalf          0.5f in each element.
  \param baseRadius     The sphere's radius.
  \param baseRadiusSqr  The square of the radius.
*/
// 0x82F49CF8
static void SphereSolver_4way(Particle *particles, const ConstraintOctet &constraints, unsigned int quartet, __vector4 t00, __vector4 t01, __vector4 t02, __vector4 t10, __vector4 t11, __vector4 t12, __vector4 t20, __vector4 t21, __vector4 t22, __vector4 i00, __vector4 i01, __vector4 i02, __vector4 i10, __vector4 i11, __vector4 i12, __vector4 i20, __vector4 i21, __vector4 i22, __vector4 i30, __vector4 i31, __vector4 i32, __vector4 v0, __vector4 v1, __vector4 vNeg1, __vector4 vHalf, __vector4 baseRadius, __vector4 baseRadiusSqr)
{
    Particle &particle0 = particles[constraints.mParticleIdx[quartet * 4 + 0]];
    Particle &particle1 = particles[constraints.mParticleIdx[quartet * 4 + 1]];
    Particle &particle2 = particles[constraints.mParticleIdx[quartet * 4 + 2]];
    Particle &particle3 = particles[constraints.mParticleIdx[quartet * 4 + 3]];

    __vector4 posX, posY, posZ, posW;
    vec_transpose(particle0.mPos, particle1.mPos, particle2.mPos, particle3.mPos, posX, posY, posZ, posW);

    const __vector4 localX = __vmaddfp(i00, posX, __vmaddfp(i10, posY, __vmaddfp(i20, posZ, i30)));
    const __vector4 localY = __vmaddfp(i01, posX, __vmaddfp(i11, posY, __vmaddfp(i21, posZ, i31)));
    const __vector4 localZ = __vmaddfp(i02, posX, __vmaddfp(i12, posY, __vmaddfp(i22, posZ, i32)));
    const __vector4 distSquared = __vmaddfp(localX, localX, __vmaddfp(localY, localY, __vmulfp(localZ, localZ)));
    const __vector4 isFree = __vcmpgefp(vec_extract3(particle0.mPrevPos, particle1.mPrevPos, particle2.mPrevPos, particle3.mPrevPos), v0);
    const __vector4 isInside = __vand(isFree, __vcmpgtfp(baseRadiusSqr, distSquared));

    // Push out to the radius: the offset from the centre times radius / distance - 1, back in
    // world space.
    const __vector4 scale = __vmaddfp(baseRadius, vec_recip_sqrt(distSquared, v0, v1, vHalf), vNeg1);
    const __vector4 repulseX = __vmulfp(localX, scale);
    const __vector4 repulseY = __vmulfp(localY, scale);
    const __vector4 repulseZ = __vmulfp(localZ, scale);
    const __vector4 repulseWorldX = __vmaddfp(t00, repulseX, __vmaddfp(t10, repulseY, __vmaddfp(t20, repulseZ, v0)));
    const __vector4 repulseWorldY = __vmaddfp(t01, repulseX, __vmaddfp(t11, repulseY, __vmaddfp(t21, repulseZ, v0)));
    const __vector4 repulseWorldZ = __vmaddfp(t02, repulseX, __vmaddfp(t12, repulseY, __vmaddfp(t22, repulseZ, v0)));

    const __vector4 newX = __vaddfp(posX, __vsel(v0, repulseWorldX, isInside));
    const __vector4 newY = __vaddfp(posY, __vsel(v0, repulseWorldY, isInside));
    const __vector4 newZ = __vaddfp(posZ, __vsel(v0, repulseWorldZ, isInside));
    vec_transpose(newX, newY, newZ, posW, particle0.mPos, particle1.mPos, particle2.mPos, particle3.mPos);
}

























/**
  \brief Vector sphere solver: SphereSolver_4way on both quartets of every octet, the set's
         iteration count times, with the sphere of radius 0.5.
  \param effect  The effect whose particles are solved.
*/
// 0x82F528E8
void ConstraintsSet::SphereSolve_vector(const Effect *effect) const
{

    PROFILE_SCOPE(SphereConstraintSet);

    const VolumeTransform *volume = effect->GetVolumesTransform(mRefObjIndex);
    __dcbt(0, volume);
    const ConstraintOctet *constraints = mArray;
    const int nbConstraintOctets = mNbConstraintOctets;
    const ConstraintOctet *octet = constraints;
    __dcbt(0, octet);

    const __vector4 v1 = __vcfux(__vspltisw(1), 0);
    const __vector4 v0 = __vspltisw(0);
    const __vector4 vNeg1 = __vcfsx(__vspltisw(-1), 0);
    const __vector4 vHalf = __vcfux(__vspltisw(1), 1);
    const rw::math::vpu::Matrix44 &transform = volume->mTransform;
    const rw::math::vpu::Matrix44 &inverse = volume->mInvTransform;
    const __vector4 t00 = __vspltw(transform.xAxis, 0);
    const __vector4 t01 = __vspltw(transform.xAxis, 1);
    const __vector4 t02 = __vspltw(transform.xAxis, 2);
    const __vector4 t10 = __vspltw(transform.yAxis, 0);
    const __vector4 t11 = __vspltw(transform.yAxis, 1);
    const __vector4 t12 = __vspltw(transform.yAxis, 2);
    const __vector4 t20 = __vspltw(transform.zAxis, 0);
    const __vector4 t21 = __vspltw(transform.zAxis, 1);
    const __vector4 t22 = __vspltw(transform.zAxis, 2);
    const __vector4 i00 = __vspltw(inverse.xAxis, 0);
    const __vector4 i01 = __vspltw(inverse.xAxis, 1);
    const __vector4 i02 = __vspltw(inverse.xAxis, 2);
    const __vector4 i10 = __vspltw(inverse.yAxis, 0);
    const __vector4 i11 = __vspltw(inverse.yAxis, 1);
    const __vector4 i12 = __vspltw(inverse.yAxis, 2);
    const __vector4 i20 = __vspltw(inverse.zAxis, 0);
    const __vector4 i21 = __vspltw(inverse.zAxis, 1);
    const __vector4 i22 = __vspltw(inverse.zAxis, 2);
    const __vector4 i30 = __vspltw(inverse.wAxis, 0);
    const __vector4 i31 = __vspltw(inverse.wAxis, 1);
    const __vector4 i32 = __vspltw(inverse.wAxis, 2);
    Particle *particles = effect->GetParticles();
    const __vector4 baseRadius = vHalf;
    const __vector4 baseRadiusSqr = __vmulfp(vHalf, vHalf);

    for (int iteration = 0; iteration < mNbIterations; ++iteration)
    {
        if (iteration != 0)
            octet = constraints;
        for (int count = nbConstraintOctets; count > 0; --count, ++octet)
        {
            __dcbt(128, octet);
            SphereSolver_4way(particles, *octet, 0, t00, t01, t02, t10, t11, t12, t20, t21, t22, i00, i01, i02, i10, i11, i12, i20, i21, i22, i30, i31, i32, v0, v1, vNeg1, vHalf, baseRadius, baseRadiusSqr);
            SphereSolver_4way(particles, *octet, 1, t00, t01, t02, t10, t11, t12, t20, t21, t22, i00, i01, i02, i10, i11, i12, i20, i21, i22, i30, i31, i32, v0, v1, vNeg1, vHalf, baseRadius, baseRadiusSqr);
        }
    }
}







/**
  \brief The cube and plane solvers: never written (empty in the binary); each on its PDB line.
*/
// 0x82F49F58
#line 1198
void ConstraintsSet::CubeSolve_scalar(const Effect *effect) const {}

// 0x82F49F60
#line 1199
void ConstraintsSet::CubeSolve_vector(const Effect *effect) const {}

// 0x82F49F68
#line 1201
void ConstraintsSet::PlaneSolve_scalar(const Effect *effect) const {}

// 0x82F49F70
#line 1202
void ConstraintsSet::PlaneSolve_vector(const Effect *effect) const {}

} // namespace ROPA
