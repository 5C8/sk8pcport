// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ROPA::Effect: loading a .ropa cloth effect, its Verlet integrator (scalar and VMX), the
/// constraint solving and the write-back of the particles to the vertex buffer, run as a job.

#include "Effect.h"

#include "constraintssets.h"
#include "animcmd/vectorstreamutilities.h"
#include "job/jobloader.h"
#include "job/jobmanager.h"
#include "xcore/impl/fileloader.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/singletons/thexallocator.h"
#include "scaffold/util/singletonholder.h"

#include <math.h>
#include <string.h>

typedef SingletonHolder<Sk8::Job::cJobManager, DynamicMemorySingletonTypeTraits<Sk8::Job::cJobManager> > TheJobManager;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > TheFileLoader;

namespace ROPA {

static cVarEnumRef kSolverMode("ROPA_Profile", "kSolverMode", "Solver Mode", 1, "scalar,vector,test", NULL);
static cVarEnumRef kProfilerMode("ROPA_Profile", "kProfilerMode", "Profiler Mode", 8, "integrator,distance,driver,sphere,tube,cube,plane,writeback,off", NULL);
static cVarBoolRef kUseVectorizedIntegrator("ROPA_Profile", "kUseVectorizedIntegrator", "Use vectorized integrator", true, NULL);
static cVarBoolRef kUseRopaJob("ROPA_Profile", "kUseRopaJob", "Use ROPA job", true, NULL);
static cVarIntRef kResetProfileCounters("ROPA_Profile", "kResetProfileCounters", "Reset Profile Counters", 0, 0, 1000000, NULL);
static cVarFloatRef cv_MaxDTRatio("ROPA_Core", "cv_MaxDTRatio", "Max DT Ratio", 3.0, 0.0, 100.0, NULL);
static cVarFloatRef cv_MinDTIntegration("ROPA_Core", "cv_MinDTIntegration", "Min DT Integration (100th of ms)", 0.01f, 0.0, 1.0, NULL);
static cVarBoolRef cv_FixedDT("ROPA_Core", "cv_FixedDT", "Fixed DT", true, NULL);
static cVarFloatRef cv_Gravity("ROPA_Tuning", "cv_Gravity", "Gravity", 2.0, 0.0, 20.0, NULL);
static cVarFloatRef cv_VerticalSpeedDampening("ROPA_Tuning", "cv_VerticalSpeedDampening", "Vertical Speed Dampening", 0.3075f, 0.0, 1.0, NULL);
static cVarFloatRef cv_Compression("ROPA_Tuning", "cv_Compression", "Compression tolerance", 0.057f, 0.0, 0.1f, NULL);
static cVarFloatRef cv_VertDistanceScale("ROPA_Tuning", "cv_VertDistanceScale", "Vertical Distance to Driver scale", 0.375, 0.01f, 5.0, NULL);
static cVarFloatRef cv_NormDistanceScale("ROPA_Tuning", "cv_NormDistanceScale", "Normal Distance to Driver scale", 1.5, 0.01f, 5.0, NULL);
static cVarIntRef cv_NbIterations("ROPA_Tuning", "cv_NbIterations", "Nb Iterations", 1, 0, 10, NULL);
static cVarBoolRef cv_UseConstraintLengthOnNormals("ROPA_Debug", "cv_UseConstraintLengthOnNormals", "Use Constraint Length On Normals", true, NULL);


/**
  \brief The ROPA job's entry point: updates the effect.
  \param gId          Not used.
  \param data         The effect (const Effect *).
  \param datasize     Not used.
  \param istate_addr  Its integrator state (IntegratorState *).
*/
// 0x82F53AA8
static void RopaJobEntryPoint(unsigned int gId, unsigned int data, unsigned int datasize, unsigned int istate_addr)
{
    reinterpret_cast<const Effect *>(data)->DoUpdate(*reinterpret_cast<IntegratorState *>(istate_addr));
}














/**
  \brief An empty effect with the default tuning state, two constraint sets (distance then
         driver) and its job: the ROPA job code is loaded and the job created.
*/
// 0x82F53AB8
Effect::Effect()
    : mDT(0.0f), mProfilerMode(0), mNbParticles(0), mNbVertices(0), mNbVolumes(0), mNumConstraintSets(2), mDistanceCSIndex(0), mDriverCSIndex(1), mCode(NULL), mJob(NULL), mWorkBuffer(NULL), mWorkBufferSize(0), mDstPositions(NULL), mDstStride(0), mEffectScale(1.0f), mBaseEffectScale(1.0f)
{
    mCode = TheJobManager::Get().LoadJobCode(RopaJobEntryPoint, "ropa");
    mJob = new EA::Jobs::Job(NULL);
    mJob->SetEntryPoint(mCode->GetJobEntryPoint());
    mParticlesDebug = NULL;
    mGravity = rw::math::vpu::Vector4(0.0f, -9.81f, 0.0f, 0.0f);
}













/**
  \brief Frees the effect's arrays and its job, and unloads the job code.
*/
// 0x82F4C400
Effect::~Effect()
{
    delete mParticlesDebug;
    mParticlesDebug = NULL;
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(mParticles);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(mVertexMapping);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(mMappedVertices);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(mReverseMapping);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(mDrivers);
    TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(mVolumesTransform);
    for (int i = 0; i < mNumConstraintSets; ++i)
        TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(mArrays[i]);
    delete mJob;
    TheJobManager::Get().UnLoadJobCode(mCode);
}




/**
  \brief Sets the number of vertices the effect drives, reallocating the vertex to particle
         mapping when it changes.
  \param n  The vertex count.
*/
// 0x82F4C6E8
void Effect::SetNbVertices(int n)
{
    if (n != mNbVertices)
    {
        TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).Free(mReverseMapping);
        mReverseMapping = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<unsigned short>(n, "ROPA::Reverse mapping table");
        mNbVertices = n;
    }
}

/**
  \brief Scales the length ranges of every constraint.
  \param coef  The scale factor.
  \return      This effect.
*/
// 0x82F4B710
Effect &Effect::operator*=(float coef)
{
    for (int i = 0; i < mNumConstraintSets; ++i)
    {
        ConstraintOctet *octet = mArrays[i].GetPtr();
        for (int count = mConstraintsSets[i].GetNbConstraintOctets(); count > 0; --count, ++octet)
            *octet *= coef;
    }
    return *this;
}

/**
  \brief Adds the length ranges of rhs's constraints to this effect's (blending effects with the
         same constraints).
  \param rhs  The effect to add.
  \return     false if a constraint set's octet count differs (the sets before it are already
              changed), true otherwise.
*/
// 0x82F4B7E8
bool Effect::Add(const Effect &rhs)
{
    for (int i = 0; i < mNumConstraintSets; ++i)
    {
        const int nbConstraintOctets = mConstraintsSets[i].GetNbConstraintOctets();
        if (nbConstraintOctets != rhs.mConstraintsSets[i].GetNbConstraintOctets())
            return false;
        ConstraintOctet *octets = mArrays[i].GetPtr();
        const ConstraintOctet *rhsOctets = rhs.mArrays[i].GetPtr();
        for (int j = 0; j < nbConstraintOctets; ++j)
            octets[j] += rhsOctets[j];
    }
    return true;
}

/**
  \brief Replaces the length ranges of every constraint by (this - effect) * coef.
  \param effect  The effect to subtract; it must have the same constraints.
  \param coef    The factor the difference is scaled by.
  \return        false if a set's octet count or a constraint's particles differ (what comes
                 before is already changed), true otherwise.
*/
// 0x82F4B8B0
bool Effect::SubAndMult(const Effect &effect, float coef)
{
    for (int i = 0; i < mNumConstraintSets; ++i)
    {
        const int nbConstraintOctets = mConstraintsSets[i].GetNbConstraintOctets();
        if (nbConstraintOctets != effect.mConstraintsSets[i].GetNbConstraintOctets())
            return false;
        ConstraintOctet *octets = mArrays[i].GetPtr();
        const ConstraintOctet *otherOctets = effect.mArrays[i].GetPtr();
        for (int j = 0; j < nbConstraintOctets; ++j)
        {
            if (!octets[j].SubAndMult(otherOctets[j], coef))
                return false;
        }
    }
    return true;
}

/**
  \brief Copies the tuning console variables into the effect's tuning parameters.
*/
// 0x82F4B9A0
void Effect::UpdateTuningParameters()
{
    mTuningParameters.mMaxDTRatio = cv_MaxDTRatio;
    mTuningParameters.mMinDTIntegration = cv_MinDTIntegration;
    mTuningParameters.mFixedDT = cv_FixedDT; // the bool, as 0 or 1
    mTuningParameters.mGravity = cv_Gravity;
    mTuningParameters.mVerticalSpeedDampening = cv_VerticalSpeedDampening;
    mTuningParameters.mCompression = cv_Compression;
    mTuningParameters.mVertDistanceScale = cv_VertDistanceScale;
    mTuningParameters.mNormDistanceScale = cv_NormDistanceScale;
    mTuningParameters.mNbIterations = cv_NbIterations;
    mTuningParameters.mUseConstraintLengthOnNormals = cv_UseConstraintLengthOnNormals;
}

/**
  \brief Checks that no constraint refers to a particle past the effect's last.
  \return  false if one does.
*/
// 0x82F4BAB8
bool Effect::CheckParticlesIndices() const
{
    const int numConstraintSets = mNumConstraintSets;
    for (int i = 0; i < numConstraintSets; ++i)
    {
        const ConstraintOctet *octets = mArrays[i].GetPtr();
        for (int j = 0; j < mConstraintsSets[i].GetNbConstraintOctets(); ++j)
        {
            if (!octets[j].CheckParticlesIndices(mNbParticles))
                return false;
        }
    }
    return true;
}

/**
  \brief Sets the maximum length of the particle distance constraints from a vertex buffer (see
         ConstraintsSet::UpdateParticleDistanceConstraints).
  \param scale      Scale applied to the vertex positions per axis.
  \param positions  The first vertex position.
  \param stride     Bytes from one vertex to the next.
  \param vFormat    The format of the positions.
*/
// 0x82F4EF68
void Effect::UpdateDistanceConstraints(const rw::math::vpu::Vector3 &scale, void *positions, unsigned int stride, EOutputVertexFormat vFormat)
{
    for (int i = 0; i < mNumConstraintSets; ++i)
        mConstraintsSets[i].UpdateParticleDistanceConstraints(this, scale, positions, stride, vFormat);
}

/**
  \brief Splits a time step into integration sub-steps that grow geometrically: finds how many
         sub-steps of a series with the given ratio fit in dtRatio, then refines the ratio (by
         bisection) so that the series sums to dtRatio.
  \param dtRatio     The time step over the previous one.
  \param idealRatio  In: the largest growth ratio between sub-steps; out: the refined ratio.
  \param i           Receives the number of sub-steps.
*/
// 0x82F4BBA0
static void EulerIntegrationOfDtRatio(float dtRatio, float &idealRatio, int &i)
{
    static int maxIter = 50;

    bool done = false;
    float sum = 0.0f;
    float term = 1.0f;
    i = 1;
    do
    {
        term = idealRatio * term;
        sum = term + sum;
        if (sum > dtRatio)
            done = true;
        else
            ++i;
    }
    while (!done);

    float ratio = idealRatio;
    float step = ratio * 0.5f;
    int iter = 0;
    float error;
    do
    {
        ++iter;
        // ratio + ratio^2 + ... + ratio^i
        float total = ratio;
        for (int k = 1; k < i; ++k)
            total = (total + 1.0f) * ratio;
        error = dtRatio - total;
        if (error < 0.0f)
            ratio -= step;
        else
            ratio = step + ratio;
        step *= 0.5f;
    }
    while (iter < maxIter && fabs(error) > 0.001);
    idealRatio = ratio;
}

/**
  \brief Starts the effect's update for a time step: refreshes the tuning, then runs DoUpdate
         in the effect's job (after inputjob) or, with kUseRopaJob off, right away (after
         waiting for inputjob).
  \param inputjob        The job the update must wait for, or NULL.
  \param dt              The time step; below Epsilon nothing is done.
  \param systemPosition  The effect's transform this frame.
  \return                The effect's job when it was scheduled, NULL otherwise.
*/
// 0x82F53D38
EA::Jobs::Job *Effect::Update(EA::Jobs::Job *inputjob, float dt, const rw::math::vpu::Matrix44 &systemPosition)
{
    SetSystemPosition(systemPosition);
    if (dt < Epsilon)
        return NULL;

    UpdateTuningParameters();
    mGravity.SetY(-mTuningParameters.mGravity);
    mDeltaPos = mSystemPosition;
    mIntegratorState.mSpeed = 0.0f;
    mDT = dt;
    if (kUseRopaJob)
    {
        if (inputjob != NULL)
            mJob->DependsOn(inputjob, EA::Jobs::Event::EVENT_WHEN_JOB_END);
        // RopaJobEntryPoint's data, size and integrator state.
        mJob->SetParam(1, (unsigned int)this);
        mJob->SetParam(2, sizeof(Effect));
        mJob->SetParam(3, (unsigned int)&mIntegratorState);
        mJob->SetAffinity(EA::Jobs::JOB_AFFINITY_2);
        return mJob;
    }

    if (inputjob != NULL)
        inputjob->WaitOn(NULL, NULL, -1);
    DoUpdate(mIntegratorState);
    return NULL;
}

/**
  \brief The effect's update (the job's work): integrates the particles over mDT, solves the
         constraints and writes the vertices. With mFixedDT the step is the average of the last
         IntegratorState::MAX_DTS steps; otherwise mDT is cut into steps of at most maxDT, each
         integrated in geometrically growing sub-steps (EulerIntegrationOfDtRatio), solving the
         constraints after each. A step below mMinDTIntegration only solves the constraints.
  \param iState  The integrator state.
*/
// 0x82F537E0
void Effect::DoUpdate(IntegratorState &iState) const
{
    static float maxDT = 1.0f;

    const float dt = mDT;
    if (mTuningParameters.mFixedDT != 0.0f)
    {
        iState.mLastDTs[iState.mLastDTsIndex] = dt;
        if (++iState.mLastDTsIndex == IntegratorState::MAX_DTS)
            iState.mLastDTsIndex = 0;

        float sum = 0.0f;
        for (int k = 0; k < IntegratorState::MAX_DTS; ++k)
            sum += iState.mLastDTs[k];
        const float averageDT = sum * (1.0f / IntegratorState::MAX_DTS);
        if (iState.mReset)
        {
            iState.mLastDT = averageDT;
            iState.mReset = false;
        }
        if (kUseVectorizedIntegrator)
            TCVIntegrate_Vectorized(averageDT, mDeltaPos);
        else
            TCVIntegrate(averageDT, mDeltaPos);
        iState.mLastDT = averageDT;
        SolveConstraints();
    }
    else if (dt > mTuningParameters.mMinDTIntegration)
    {
        const int nbSteps = (int)(dt / maxDT) + 1;
        const float stepDT = dt / nbSteps;
        for (int step = 0; step < nbSteps; ++step)
        {
            float subDT = iState.mLastDT;
            float idealRatio = mTuningParameters.mMaxDTRatio;
            int nbIterations;
            EulerIntegrationOfDtRatio(stepDT / subDT, idealRatio, nbIterations);
            for (int i = 0; i < nbIterations; ++i)
            {
                subDT *= idealRatio;
                if (iState.mReset)
                {
                    iState.mLastDT = dt;
                    iState.mReset = false;
                }
                if (kUseVectorizedIntegrator)
                    TCVIntegrate_Vectorized(subDT, mDeltaPos);
                else
                    TCVIntegrate(subDT, mDeltaPos);
                // The whole step, not the sub-step (as the binary does).
                iState.mLastDT = dt;
                SolveConstraints();
            }
            iState.mLastFullDT = dt;
        }
    }
    else
    {
        SolveConstraints();
    }
    WriteDestination();
}

/**
  \brief Time-corrected Verlet integration of the particles over dt: each free particle that
         drives a vertex moves by its last displacement times dt / the last time step, plus
         gravity * dt * dt; the vertical part of the displacement is damped. The particles'
         debug colours and lengths are reset.
  \param dt     The time step.
  \param accel  Not used.
*/
#line 423
// 0x82F4F340
void Effect::TCVIntegrate(float dt, const rw::math::vpu::Matrix44 &accel) const
{

    PROFILE_SCOPE(TCVIntegrate);

    // The loop is pipelined: the next particle's positions are read at the end of each pass
    // (also past the last particle).
    Particle *particle = mParticles.GetPtr();
    const float gravityX = mGravity.GetX();
    float x = particle->mPos.GetX();
    float y = particle->mPos.GetY();
    float z = particle->mPos.GetZ();
    const float gravityDTX = gravityX * dt * dt;
    const float gravityY = mGravity.GetY();
    float prevX = particle->mPrevPos.GetX();
    const float gravityDTY = gravityY * dt * dt;
    float prevY = particle->mPrevPos.GetY();
    const float gravityZ = mGravity.GetZ();
    float prevZ = particle->mPrevPos.GetZ();
    const float gravityDTZ = gravityZ * dt * dt;
    rw::math::vpu::Inverse(mSystemPosition); // computed and not used
    const float verticalDamping = 1.0f - mTuningParameters.mVerticalSpeedDampening;

    for (int i = 0; i < mNbParticles; ++i)
    {
        mParticlesDebug[i].mColor = xcore::tRGBA(0.0f, 0.0f, 0.0f, 1.0f);
        mParticlesDebug[i].mLength = 0.0f;
        if (mVertexMapping[i] >= 0 && particle->mPrevPos.GetW() > 0.0f)
        {
            const float dtRatio = dt / mIntegratorState.mLastDT;
            Particle *current = particle++;
            current->mPrevPos.SetX(current->mPos.GetX());
            current->mPrevPos.SetY(current->mPos.GetY());
            current->mPrevPos.SetZ(current->mPos.GetZ());
            const float moveX = dtRatio * (x - prevX);
            const float moveY = dtRatio * (y - prevY) * verticalDamping;
            const float moveZ = dtRatio * (z - prevZ);
            current->mPos.SetX(moveX + gravityDTX + x);
            current->mPos.SetY(moveY + gravityDTY + y);
            current->mPos.SetZ(moveZ + gravityDTZ + z);
            x = particle->mPos.GetX();
            y = particle->mPos.GetY();
            z = particle->mPos.GetZ();
            prevX = particle->mPrevPos.GetX();
            prevY = particle->mPrevPos.GetY();
            prevZ = particle->mPrevPos.GetZ();
        }
        else
        {
            ++particle;
            x = particle->mPos.GetX();
            y = particle->mPos.GetY();
            z = particle->mPos.GetZ();
            prevX = particle->mPrevPos.GetX();
            prevY = particle->mPrevPos.GetY();
            prevZ = particle->mPrevPos.GetZ();
        }
    }
}






























































/**
  \brief VMX version of TCVIntegrate, four particles at a time: the particles that drive a
         vertex (mMappedVertices flags) and are free move by their last displacement times
         dt / the last time step, plus gravity * dt * dt. Unlike TCVIntegrate it applies no
         vertical damping and leaves the debug data alone.
  \param dt     The time step.
  \param accel  Not used.
*/
// 0x82F4F758
void Effect::TCVIntegrate_Vectorized(float dt, const rw::math::vpu::Matrix44 &accel) const
{


    PROFILE_SCOPE(TCVIntegrate);

    Particle *particle = mParticles.GetPtr();
    const __vector4 v1 = __vspltisw(1);
    const __vector4 v0 = __vspltisw(0);
    __dcbt(0, particle);
    __dcbt(128, particle);
    const int nbParticles = mNbParticles;
    const __vector4 vFour = __vspltisw(4);
    const __vector4 vLastDT = vec_loadsplatword(&mIntegratorState.mLastDT);
    const unsigned int *mappedFlags = mMappedVertices.GetPtr();
    // (0, 1, 2, 3): lane k of a quartet tests flag bit k (then k + 4, k + 8, ...).
    const __vector4 vLaneShifts = __vsldoi(__vsldoi(__vsldoi(v0, v1, 4), __vspltisw(2), 4), __vspltisw(3), 4);
    const __vector4 vDT = vec_loadsplatword(&dt);
    const __vector4 gravityDT2 = __vmulfp(mGravity, __vmulfp(vDT, vDT));
    const __vector4 gravityX = __vspltw(gravityDT2, 0);
    const __vector4 gravityY = __vspltw(gravityDT2, 1);
    const __vector4 gravityZ = __vspltw(gravityDT2, 2);
    const __vector4 dtRatio = __vmulfp(vDT, vec_recip(vLastDT, __vcfux(v1, 0)));

    int i = 0;
    while (i < nbParticles)
    {
        // One flag word covers 32 particles: eight quartets.
        __vector4 flags = __vsrw(vec_loadsplatword(mappedFlags++), vLaneShifts);
        const int end = fast_minint(i + 32, nbParticles);
        for (; i < end; i += 4, particle += 4)
        {
            __dcbt(256, particle);
            const __vector4 isUnmapped = __vsubuwm(__vand(flags, v1), v1);
            flags = __vsrw(flags, vFour);

            __vector4 posX, posY, posZ, posW;
            vec_transpose(particle[0].mPos, particle[1].mPos, particle[2].mPos, particle[3].mPos, posX, posY, posZ, posW);
            __vector4 prevX, prevY, prevZ, prevW;
            vec_transpose(particle[0].mPrevPos, particle[1].mPrevPos, particle[2].mPrevPos, particle[3].mPrevPos, prevX, prevY, prevZ, prevW);

            const __vector4 integrate = __vandc(__vcmpgtfp(prevW, v0), isUnmapped);
            const __vector4 newX = __vmaddfp(__vsubfp(posX, prevX), dtRatio, __vaddfp(posX, gravityX));
            const __vector4 newY = __vmaddfp(__vsubfp(posY, prevY), dtRatio, __vaddfp(posY, gravityY));
            const __vector4 newZ = __vmaddfp(__vsubfp(posZ, prevZ), dtRatio, __vaddfp(posZ, gravityZ));

            vec_transpose(__vsel(prevX, posX, integrate), __vsel(prevY, posY, integrate), __vsel(prevZ, posZ, integrate), prevW,
                          particle[0].mPrevPos, particle[1].mPrevPos, particle[2].mPrevPos, particle[3].mPrevPos);
            vec_transpose(__vsel(posX, newX, integrate), __vsel(posY, newY, integrate), __vsel(posZ, newZ, integrate), posW,
                          particle[0].mPos, particle[1].mPos, particle[2].mPos, particle[3].mPos);
        }
    }
}






























/**
  \brief The clamp constants: 0, 1 and -1.
*/
// 0x82F488A0
vec_put_short4_clamped_quartet::vec_put_short4_clamped_quartet()
{
    zero = __vspltisw(0);
    one = __vcfsx(__vspltisw(1), 0);
    negone = __vcfsx(__vspltisw(-1), 0);
}

/**
  \brief Stores four vectors as four normalized short4s: each element clamped to [-1, 1] and
         converted to a signed 16-bit fraction.
  \param count  Not used.
  \param src0   The first vector (src1 .. src3 likewise).
  \param dst0   Where the first one goes, 8-byte aligned (dst1 .. dst3 likewise).
*/
// 0x82F488D8
void vec_put_short4_clamped_quartet::operator()(unsigned int count, __vector4 src0, __vector4 src1, __vector4 src2, __vector4 src3, void *dst0, void *dst1, void *dst2, void *dst3)
{
    // A shift count of -16 is 16: the shifts use the low five bits.
    const __vector4 shift16 = __vspltisw(-16);
    src0 = __vsel(__vsel(src0, one, __vcmpgtfp(src0, one)), negone, __vcmpgefp(negone, src0));
    src1 = __vsel(__vsel(src1, one, __vcmpgtfp(src1, one)), negone, __vcmpgefp(negone, src1));
    src2 = __vsel(__vsel(src2, one, __vcmpgtfp(src2, one)), negone, __vcmpgefp(negone, src2));
    src3 = __vsel(__vsel(src3, one, __vcmpgtfp(src3, one)), negone, __vcmpgefp(negone, src3));
    // Signed 1.31 fixed point, of which the top 16 bits are kept.
#if defined(EA_PLATFORM_XENON)
    const __vector4 packed01 = __vpkuwum(__vsrw(__vctsxs(src0, 31), shift16), __vsrw(__vctsxs(src1, 31), shift16));
    const __vector4 packed23 = __vpkuwum(__vsrw(__vctsxs(src2, 31), shift16), __vsrw(__vctsxs(src3, 31), shift16));
#else
    // PC: SHORT4N vertex elements are four little-endian int16 (swap unit 2,
    // docs/design_render_pc.md 2.3); the word image holds each pair high half first.
    const __vector4 packed01 = sk8_vmx_halves(__vpkuwum(__vsrw(__vctsxs(src0, 31), shift16), __vsrw(__vctsxs(src1, 31), shift16)));
    const __vector4 packed23 = sk8_vmx_halves(__vpkuwum(__vsrw(__vctsxs(src2, 31), shift16), __vsrw(__vctsxs(src3, 31), shift16)));
#endif
    vec_put_dword(packed01, 0, dst0, 0);
    vec_put_dword(packed01, 1, dst1, 0);
    vec_put_dword(packed23, 0, dst2, 0);
    vec_put_dword(packed23, 1, dst3, 0);
}

/**
  \brief Writes the particles that drive vertices to the destination vertex buffer in its
         format, taken back out of the effect's space (the inverse of mSystemPosition); short4
         positions are first moved by the packing offset and scaled by 1 / its w.
*/
// 0x82F4C7D8
void Effect::WriteDestination() const
{
    Particle *particles = mParticles.GetPtr();
    unsigned short *reverseMapping = mReverseMapping.GetPtr();
    const int nbVertices = mNbVertices;
    rw::math::vpu::Matrix44 mat = rw::math::vpu::Inverse(mSystemPosition);
    switch (mVFormat)
    {
        case kOutputVertex_Float4:
            vec_transformconvertquadwordstream_srcindexed(nbVertices, reverseMapping, &mat, particles, sizeof(Particle), mDstPositions, mDstStride, vec_put_float4_quartet());
            break;

        case kOutputVertex_Half4:
            vec_transformconvertquadwordstream_srcindexed(nbVertices, reverseMapping, &mat, particles, sizeof(Particle), mDstPositions, mDstStride, vec_put_half4_quartet());
            break;

        case kOutputVertex_Short4N:
        {
            const rw::math::vpu::Vector4 zero(__vspltisw(0));
            const rw::math::vpu::VecFloat one(__vcfsx(__vspltisw(1), 0));
            const rw::math::vpu::VecFloat scale = rw::math::vpu::VecFloat(1.0f) / mVertexPositionPackingOffset.GetW();
            rw::math::vpu::Matrix44 transmat;
            transmat.xAxis = zero;
            transmat.xAxis.SetX(one);
            transmat.yAxis = zero;
            transmat.yAxis.SetY(one);
            transmat.zAxis = zero;
            transmat.zAxis.SetZ(one);
            rw::math::vpu::Matrix44 scalemat;
            scalemat.xAxis = zero;
            scalemat.xAxis.SetX(scale);
            scalemat.yAxis = zero;
            scalemat.yAxis.SetY(scale);
            scalemat.zAxis = zero;
            scalemat.zAxis.SetZ(scale);
            scalemat.wAxis = zero;
            scalemat.wAxis.SetW(one);
            transmat.wAxis = mVertexPositionPackingOffset * rw::math::vpu::VecFloat(-1.0f);
            transmat.wAxis.SetW(one);
            transmat = rw::math::vpu::Mult(rw::math::vpu::Mult(mat, transmat), scalemat);
            mat = transmat;
            vec_transformconvertquadwordstream_srcindexed(nbVertices, reverseMapping, &mat, particles, sizeof(Particle), mDstPositions, mDstStride, vec_put_short4_clamped_quartet());
            break;
        }

        case kOutputVertex_11_11_10N:
            vec_transformconvertquadwordstream_srcindexed(nbVertices, reverseMapping, &mat, particles, sizeof(Particle), mDstPositions, mDstStride, vec_put_11_11_10_quartet());
            break;
    }
}

/**
  \brief Solves the effect's constraint sets with the solvers kSolverMode selects.
*/
#line 706
// 0x82F530B8
void Effect::SolveConstraints() const
{
    PROFILE_SCOPE(SolveConstraints);

    ConstraintsSet::SolveList(this, mConstraintsSets, mNumConstraintSets, (ESolverMode)(int)kSolverMode);
}

/**
  \brief Reads count elements of size bytes from a loaded file and moves past them.
  \param dest    Where they go.
  \param size    The size of one element.
  \param count   The number of elements.
  \param binary  The read position in the file.
  \return        The number of bytes read.
*/
// 0x82F48A18
int mread(void *const dest, const unsigned int size, const unsigned int count, char *&binary)
{
    const unsigned int bytes = size * count;
    rw::core::stdc::MemCopy(dest, binary, bytes);
    binary += bytes;
    return bytes;
}



/**
  \brief Starts loading a .ropa effect file.
  \param filename  The file.
  \return          The load operation; ParseLoadedFile takes it once done.
*/
// 0x82F4CC30
xcore::ASyncLoadOp *Effect::Load(const char *filename)
{
    return TheFileLoader::Get().ASyncLoad(filename, 1, 16, NULL, &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Anim), 0);
}

/**
  \brief Builds the effect from a loaded .ropa file (signature "ROPA2FILE_0.5"): the header,
         global parameters, collision volumes, particles, drivers, constraints and forces, each
         only if the ones before it loaded; then finishes the constraint sets and frees the file.
  \param asyncop  The finished load operation (Load).
  \return         true if the file had the signature (whether or not its parts loaded).
*/
// 0x82F4F0F0
bool Effect::ParseLoadedFile(xcore::ASyncLoadOp *asyncop)
{
    void *pEffectBuffer = NULL;
    unsigned int size;
    asyncop->Release(&pEffectBuffer, &size);
    bool result = false;
    if (pEffectBuffer != NULL)
    {
        char szSignature[16];
        rw::core::stdc::MemClear(szSignature, 16);
        rw::core::stdc::MemCopy(szSignature, pEffectBuffer, 16);
        szSignature[15] = 0;
        char *effect = (char *)pEffectBuffer + 16;
        if (rw::core::stdc::StringCompare(szSignature, "ROPA2FILE_0.5") == 0)
        {
            if (LoadHeader(effect) && LoadGlobalParameters(effect) && LoadCollisionVolumes(effect) && LoadParticles(effect) && LoadDrivers(effect) && LoadConstraints(effect))
                LoadForces(effect);
            result = true;
        }

        for (int i = 0; i < mNumConstraintSets; ++i)
            mConstraintsSets[i].FinishInitialization(mNbParticles, mNbVolumes);

        EA::Allocator::ICoreAllocator *allocator = &TheXAllocator::Get().GetCoreAllocator(kMemCategory_Anim);

































































        XCORE_ASSERT(allocator);
        allocator->Free(pEffectBuffer, 0);
    }
    return result;
}

/**
  \brief Reverses the byte order of the 32-bit value at ptr (the .ropa files are little-endian).
  \param ptr  The value.
*/
// 0x82F48A80
void ToBigEndian(char *ptr)
{
#if defined(SK8_PC)
    // The .ropa / .r2b files are little-endian; the console reverses each value into its native
    // (big-endian) order. On a little-endian host the native order is the file's: nothing to do
    // (reversing made the counts huge: an allocation failure in LoadHeader).
    (void)ptr;
    return;
#endif
    const char byte0 = ptr[0];
    const char byte3 = ptr[3];
    const char byte2 = ptr[2];
    ptr[3] = byte0;
    const char byte1 = ptr[1];
    ptr[0] = byte3;
    ptr[1] = byte2;
    ptr[2] = byte1;
}

/**
  \brief Reads the effect file's header (its counts, byte-swapped) and allocates the particle,
         driver, vertex mapping and debug arrays for its particles.
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F4CD08
bool Effect::LoadHeader(char *&effect)
{
    bool result = false;
    if (effect != NULL)
    {
        mread(&mHeader, sizeof(EFFECTSHEADER), 1, effect);
        ToBigEndian((char *)&mHeader.nNumParticles);
        ToBigEndian((char *)&mHeader.nNumConstraints);
        ToBigEndian((char *)&mHeader.nNumStaticForces);
        ToBigEndian((char *)&mHeader.nNumDynamicForces);
        ToBigEndian((char *)&mHeader.nNumConstraintsDistance);
        ToBigEndian((char *)&mHeader.nNumConstraintsPlane);
        ToBigEndian((char *)&mHeader.nNumDrivers);
        ToBigEndian((char *)&mHeader.nNumPlaneVolumes);
        ToBigEndian((char *)&mHeader.nNumSphereVolumes);
        ToBigEndian((char *)&mHeader.nNumConstraintsSphere);

        // One flag bit per particle, but one word is allocated per particle (rounded up to 32).
        const int nbMappingFlags = (mHeader.nNumParticles + 31) & ~31;
        mNbParticles = mHeader.nNumParticles;
        mParticles = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<Particle>(mNbParticles, "ROPA::Particles");
        mDrivers = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<PosNormPair>(mNbParticles, "ROPA::Drivers");
        mVertexMapping = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<short>(mNbParticles, "ROPA::Mapping table");
        mMappedVertices = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<unsigned int>(nbMappingFlags, "ROPA::Mapping flags");
        // Binary bug, kept: allocated with new[], freed with delete (~Effect).
        mParticlesDebug = new (kMemCategory_Anim, "ROPA::Particles", 1) ParticleDebug[mNbParticles];

        for (int i = 0; i < mNbParticles; ++i)
            mVertexMapping[i] = -1;
        for (int i = 0; i < nbMappingFlags; ++i)
            mMappedVertices[i] = 0;
        result = true;
    }
    return result;
}

/**
  \brief Reads past the effect file's global parameters (not used).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F48AB0
bool Effect::LoadGlobalParameters(char *&effect)
{
    /// The global parameters of a .ropa file.
    struct EFFECT_GLOBALPARAMETERS
    {
        char szEffectName[16];
        char szCategory[16];
        float fDT;
        int nNumIterationLoops;
        int nNumRunUpLoops;
        float fGlobalMass;
        int integrator;
    };

    bool result = false;
    if (effect != NULL)
    {
        EFFECT_GLOBALPARAMETERS globalParams;
        mread(&globalParams, sizeof(EFFECT_GLOBALPARAMETERS), 1, effect);
        result = true;
    }
    return result;
}

/**
  \brief Reads the particles: position, whether it is locked (a negative previous w) and its
         mass (mPos.w is its inverse; a mass below Epsilon counts as 1).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F4BCF8
bool Effect::LoadParticles(char *&effect)
{
    /// A particle of a .ropa file.
    struct LoadedParticle
    {
        float position[4];
        char szName[64];
        int boLocked;
        float mass;
    };

    bool result = false;
    if (effect != NULL)
    {
        if (mNbParticles != 0)
        {
            LoadedParticle partTemp;
            for (int i = 0; i < mNbParticles; ++i)
            {
                mread(&partTemp, sizeof(LoadedParticle), 1, effect);
                ToBigEndian((char *)&partTemp.position[0]);
                ToBigEndian((char *)&partTemp.position[1]);
                ToBigEndian((char *)&partTemp.position[2]);
                ToBigEndian((char *)&partTemp.position[3]);
                ToBigEndian((char *)&partTemp.boLocked);
                ToBigEndian((char *)&partTemp.mass);

                mParticles[i].mPos = rw::math::vpu::Vector4(partTemp.position[0], partTemp.position[1], partTemp.position[2], 1.0f);
                mParticles[i].mPrevPos = mParticles[i].mPos;
                mParticles[i].mPrevPos.SetW(partTemp.boLocked == 1 ? -1.0f : 1.0f);
                if (partTemp.mass >= Epsilon)
                    mParticles[i].mPos.SetW(1.0f / partTemp.mass);
                else
                    mParticles[i].mPos.SetW(1.0f);
            }
        }
        result = true;
    }
    return result;
}

/**
  \brief Reads the collision volumes (the plane volumes, then the sphere volumes).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F4EFF0
bool Effect::LoadCollisionVolumes(char *&effect)
{
    bool result = false;
    if (effect != NULL)
    {
        LoadPlaneVolumes(effect);
        LoadSphereVolumes(effect);
        result = true;
    }
    return result;
}

/**
  \brief Allocates two volume transforms and reads past the plane volumes (their data is not
         used).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F4D200
bool Effect::LoadPlaneVolumes(char *&effect)
{
    /// A plane collision volume of a .ropa file.
    struct PlaneVolume
    {
        int positionFrom;
        int positionElem;
        int normalFrom;
        int normalElem;
        float x;
        float y;
        float z;
        float nx;
        float ny;
        float nz;
        float wcnx;
        float wcny;
        float wcnz;
        char szName[64];
    };

    bool result = false;
    if (effect != NULL)
    {
        mNbVolumes = 2;
        mVolumesTransform = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<VolumeTransform>(mNbVolumes, "ROPA::VolumeTransform");
        if (mHeader.nNumPlaneVolumes != 0)
        {
            PlaneVolume planeTemp;
            for (int i = 0; i < mHeader.nNumPlaneVolumes; ++i)
            {
                mread(&planeTemp, sizeof(PlaneVolume), 1, effect);
                ToBigEndian((char *)&planeTemp.positionFrom);
                ToBigEndian((char *)&planeTemp.positionElem);
                ToBigEndian((char *)&planeTemp.normalFrom);
                ToBigEndian((char *)&planeTemp.normalElem);
                ToBigEndian((char *)&planeTemp.x);
                ToBigEndian((char *)&planeTemp.y);
                ToBigEndian((char *)&planeTemp.z);
                ToBigEndian((char *)&planeTemp.nx);
                ToBigEndian((char *)&planeTemp.ny);
                ToBigEndian((char *)&planeTemp.nz); // wcnx..wcnz are left as read
            }
        }
        result = true;
    }
    return result;
}

/**
  \brief Reads past the sphere volumes (their data is not used).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F48B20
bool Effect::LoadSphereVolumes(char *&effect)
{
    /// A sphere collision volume of a .ropa file.
    struct SphereVolume
    {
        int positionFrom;
        int positionElem;
        float x;
        float y;
        float z;
        float radius;
        char szName[64];
    };

    bool result = false;
    if (effect != NULL)
    {
        if (mHeader.nNumSphereVolumes != 0)
        {
            SphereVolume sphereTemp;
            for (int i = 0; i < mHeader.nNumSphereVolumes; ++i)
            {
                mread(&sphereTemp, sizeof(SphereVolume), 1, effect);
                ToBigEndian((char *)&sphereTemp.positionFrom);
                ToBigEndian((char *)&sphereTemp.positionElem);
                ToBigEndian((char *)&sphereTemp.x);
                ToBigEndian((char *)&sphereTemp.y);
                ToBigEndian((char *)&sphereTemp.z); // radius is left as read
            }
        }
        result = true;
    }
    return result;
}

/**
  \brief Reads the drivers: builds the driver constraint set, constraint i holding particle i to
         driver i (the drivers' data itself is not used).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F4D498
bool Effect::LoadDrivers(char *&effect)
{
    /// The updates a driver of a .ropa file applies before or after the simulation.
    struct OPERATIONS
    {
        bool bUpdatePosition;
        bool bUpdateNormal;
        bool bUpdateWorldMatrix;
        int nUpdatePositionParticle;
    };
    /// What a driver of a .ropa file is attached to.
    enum PARTICLETYPE
    {
        PARTICLETYPE_VERTEX = 0,
        PARTICLETYPE_JOINT = 1,
        PARTICLETYPE_OTHER = 2,
        PARTICLETYPE_MAX_PARTICLETYPE = 3,
    };
    /// A driver of a .ropa file.
    struct Driver
    {
        char szElementName[64];
        int nElementID;
        PARTICLETYPE PartType;
        float x;
        float y;
        float z;
        float nx;
        float ny;
        float nz;
        float worldMatrix[16];
        float inverseWorldMatrix[16];
        OPERATIONS preSimOperations;
        OPERATIONS postSimOperations;
    };

    bool result = false;
    if (effect != NULL)
    {
        const int nbDrivers = mHeader.nNumDrivers;
        if (nbDrivers != 0)
        {
            const int nbOctets = (nbDrivers + 7) >> 3;
            mArrays[mDriverCSIndex] = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<ConstraintOctet>(nbOctets, "ROPA::DriverConstraints array");
            ConstraintOctet *cArray = mArrays[mDriverCSIndex].GetPtr();
            for (int i = 0; i < nbOctets; ++i)
                new (&cArray[i]) ConstraintOctet;
            mConstraintsSets[mDriverCSIndex].SetSolverIdent(kDriverSolver);
            mConstraintsSets[mDriverCSIndex].SetConstraintsArray(cArray, nbOctets);

            Driver driverTemp;
            int octet = 0;
            int slot = 0;
            for (int i = 0; i < nbDrivers; ++i)
            {
                mread(&driverTemp, sizeof(Driver), 1, effect);
                ToBigEndian((char *)&driverTemp.nElementID);
                ToBigEndian((char *)&driverTemp.PartType);
                ToBigEndian((char *)&driverTemp.x);
                ToBigEndian((char *)&driverTemp.y);
                ToBigEndian((char *)&driverTemp.z);
                ToBigEndian((char *)&driverTemp.nx);
                ToBigEndian((char *)&driverTemp.ny);
                ToBigEndian((char *)&driverTemp.nz);
                ToBigEndian((char *)&driverTemp.preSimOperations.nUpdatePositionParticle);
                ToBigEndian((char *)&driverTemp.postSimOperations.nUpdatePositionParticle);
                cArray[octet].mParticleIdx[slot] = i;
                cArray[octet].mRefObjIdx[slot] = i;
                octet += (slot + 1) >> 3;
                slot = (slot + 1) & 7;
            }
        }
        result = true;
    }
    return result;
}

/**
  \brief Reads the constraints: distance, then plane, then sphere.
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F4F068
bool Effect::LoadConstraints(char *&effect)
{
    bool result = false;
    if (effect != NULL)
    {
        LoadDistanceConstraints(effect);
        LoadPlaneConstraints(effect);
        LoadSphereConstraints(effect);
        result = true;
    }
    return result;
}

/**
  \brief Reads the distance constraints. One to a driver sets the range of that driver's
         constraint (a zero range locks the particle to its driver). The others are packed into
         the particle distance set so that no octet holds a particle twice (the vector solver
         moves the four constraints of a quartet at once): a constraint goes into the first
         octet with room that holds neither of its particles; when that octet cannot take it,
         a constraint of an earlier octet that holds neither particle is swapped out for it and
         placed instead.
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
#line 1205
// 0x82F4D898
bool Effect::LoadDistanceConstraints(char *&effect)
{
    /// A distance constraint of a .ropa file: between two particles, or a particle and a driver.
    struct DistanceConstraint : public BaseConstraint
    {
        int nParticle1;
        int bElem2Driver;
        int nElement2;
        float fMinDistance;
        float fMaxDistance;
        float fTolerance;
        float fPercentage;
        int boKeepOriginal;
        float debugColorR;
        float debugColorG;
        float debugColorB;
    };

    bool result = false;
    if (effect == NULL)
        return result;
    int nDistanceConstraints = mHeader.nNumConstraintsDistance;
    if (nDistanceConstraints == 0)
        return true;

    const int nbOctets = (nDistanceConstraints + 7) >> 3;
    ConstraintOctet *driverConstraints = mArrays[mDriverCSIndex].GetPtr();
    mArrays[mDistanceCSIndex] = TheXAllocator::Get().GetVectorAllocator(kMemCategory_Anim).AllocVectorPtr<ConstraintOctet>(nbOctets, "ROPA::DistanceConstraints array");
    ConstraintOctet *cArray = mArrays[mDistanceCSIndex].GetPtr();
    for (int i = 0; i < nbOctets; ++i)
        new (&cArray[i]) ConstraintOctet;
    mConstraintsSets[mDistanceCSIndex].SetSolverIdent(kParticleDistanceSolver);
    mConstraintsSets[mDistanceCSIndex].SetConstraintsArray(cArray, nbOctets);

    int lastOctet = 0;
    int insertOctet = 0;
    int evictSlot = 0;
    DistanceConstraint distTemp;
    for (int i = 0; i < nDistanceConstraints; ++i)
    {
        mread(&distTemp, sizeof(DistanceConstraint), 1, effect);
        ToBigEndian((char *)&distTemp.nConstraintSet);
        ToBigEndian((char *)&distTemp.nParticle1);
        ToBigEndian((char *)&distTemp.bElem2Driver);
        ToBigEndian((char *)&distTemp.nElement2);
        ToBigEndian((char *)&distTemp.fMinDistance);
        ToBigEndian((char *)&distTemp.fMaxDistance);
        ToBigEndian((char *)&distTemp.fTolerance); // fPercentage is left as read
        ToBigEndian((char *)&distTemp.boKeepOriginal);
        ToBigEndian((char *)&distTemp.debugColorR);
        ToBigEndian((char *)&distTemp.debugColorG);
        ToBigEndian((char *)&distTemp.debugColorB);

        if (distTemp.bElem2Driver)
        {
            const int elem2octet = distTemp.nElement2 >> 3;
            const int elem2idx = distTemp.nElement2 & 7;












            XCORE_ASSERT(driverConstraints[elem2octet].mParticleIdx[elem2idx] == distTemp.nParticle1);
            driverConstraints[elem2octet].mMax[elem2idx] = distTemp.fMaxDistance;
            driverConstraints[elem2octet].mMin[elem2idx] = distTemp.fMinDistance;
            if (distTemp.fMaxDistance == 0.0f && distTemp.fMinDistance == 0.0f)
                mParticles[driverConstraints[elem2octet].mParticleIdx[elem2idx]].mPrevPos.SetW(-1.0f);
            continue;
        }

        float fMin = distTemp.fMinDistance;
        short p1 = distTemp.nParticle1;
        float fMax = distTemp.fMaxDistance;
        short p2 = distTemp.nElement2;

        while (insertOctet < nbOctets - 1 && cArray[insertOctet].FindFirstUnused() == 8)
            ++insertOctet;


        XCORE_ASSERT(insertOctet < nbOctets);

        bool found = false;
        int octet = insertOctet;
        int tries = insertOctet;
        const int firstInsertOctet = insertOctet;
        do
        {
            if (!cArray[octet].ContainsIdx(p1) && !cArray[octet].ContainsIdx(p2) && cArray[insertOctet].FindFirstUnused() != 8)
            {
                found = true;
            }
            else
            {
                // An earlier octet holding neither particle gives up a constraint for this one.
                int prevOctet;
                for (prevOctet = insertOctet - 1; prevOctet >= 0; --prevOctet)
                {
                    if (!cArray[prevOctet].ContainsIdx(p1) && !cArray[prevOctet].ContainsIdx(p2))
                        break;
                }
                if (prevOctet < 0)
                {
                    // None: the next octet after insertOctet that can take it.
#line 1306
                    XCORE_ASSERT(insertOctet+1 < nbOctets);
                    for (octet = insertOctet + 1; ; ++octet)
                    {
                        if (!cArray[octet].ContainsIdx(p1) && !cArray[octet].ContainsIdx(p2) && cArray[octet].FindFirstUnused() != 8)
                            break;
#line 1308
                        XCORE_ASSERT(octet < nbOctets);
                    }
                    found = true;
                }
                else
                {
                    ConstraintOctet &evicted = cArray[prevOctet];
                    const short evictedP1 = evicted.mParticleIdx[evictSlot];
                    evicted.mParticleIdx[evictSlot] = p1;
                    octet = insertOctet;
                    p1 = evictedP1;
                    const short evictedP2 = evicted.mRefObjIdx[evictSlot];
                    evicted.mRefObjIdx[evictSlot] = p2;
                    const float evictedMin = evicted.mMin[evictSlot];
                    evicted.mMin[evictSlot] = fMin;
                    p2 = evictedP2;
                    const float evictedMax = evicted.mMax[evictSlot];
                    fMin = evictedMin;
                    evicted.mMax[evictSlot] = fMax;
                    fMax = evictedMax;
                    evictSlot = (evictSlot + 1) & 7;
                }
            }
            // Out of earlier octets to swap with: insert at the end from now on.
            if (--tries < 0)
                insertOctet = nbOctets - 1;
        }
        while (!found);
        insertOctet = firstInsertOctet;
#line 1330
        XCORE_ASSERT((octet >= 0) && (octet < nbOctets));
        XCORE_ASSERT(!cArray[octet].ContainsIdx(p1) && !cArray[octet].ContainsIdx(p2));
        const int idx = cArray[octet].FindFirstUnused();


        XCORE_ASSERT(idx < 8);
        cArray[octet].mParticleIdx[idx] = p1;
        cArray[octet].mRefObjIdx[idx] = p2;
        cArray[octet].mMin[idx] = fMin;
        cArray[octet].mMax[idx] = fMax;
        if (octet > lastOctet)
            lastOctet = octet;
    }
    mConstraintsSets[mDistanceCSIndex].SetNbConstraints(lastOctet + 1);
    return true;
}






/**
  \brief Reads past the plane constraints (their data is not used).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F48C78
bool Effect::LoadPlaneConstraints(char *&effect)
{
    /// A plane constraint of a .ropa file.
    struct PlaneConstraint : public BaseConstraint
    {
        int nParticle;
        int nPlane;
        int bKeepOut;
        float fDampFactor;
        float fPercentage;
    };

    bool result = false;
    if (effect != NULL)
    {
        PlaneConstraint planeTemp;
        const int nbConstraints = mHeader.nNumConstraintsPlane;
        for (int i = 0; i < nbConstraints; ++i)
        {
            mread(&planeTemp, sizeof(PlaneConstraint), 1, effect);
            ToBigEndian((char *)&planeTemp.nParticle);
            ToBigEndian((char *)&planeTemp.nPlane);
            ToBigEndian((char *)&planeTemp.bKeepOut);
            ToBigEndian((char *)&planeTemp.fDampFactor);
            ToBigEndian((char *)&planeTemp.fPercentage);
        }
        result = true;
    }
    return result;
}






/**
  \brief Reads past the sphere constraints (their data is not used).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F48DE0
bool Effect::LoadSphereConstraints(char *&effect)
{
    /// A sphere constraint of a .ropa file.
    struct SphereConstraint : public BaseConstraint
    {
        int nParticle;
        int nSphere;
        int bKeepOut;
        float fDampFactor;
        float fPercentage;
    };

    bool result = false;
    if (effect != NULL)
    {
        SphereConstraint sphereTemp;
        const int nbConstraints = mHeader.nNumConstraintsSphere;
        for (int i = 0; i < nbConstraints; ++i)
        {
            mread(&sphereTemp, sizeof(SphereConstraint), 1, effect);
            ToBigEndian((char *)&sphereTemp.nParticle);
            ToBigEndian((char *)&sphereTemp.nSphere);
            ToBigEndian((char *)&sphereTemp.bKeepOut);
            ToBigEndian((char *)&sphereTemp.fDampFactor);
            ToBigEndian((char *)&sphereTemp.fPercentage);
        }
        result = true;
    }
    return result;
}






/**
  \brief Reads past the static and dynamic forces (their data is not used).
  \param effect  The read position in the file.
  \return        false if there is no file.
*/
// 0x82F48F48
bool Effect::LoadForces(char *&effect)
{
    /// A constant force of a .ropa file.
    struct StaticForce
    {
        char szName[64];
        float x;
        float y;
        float z;
    };
    /// A force of a .ropa file that changes over time.
    struct DynamicForce
    {
        char szName[64];
        float x0;
        float y0;
        float z0;
        float x1;
        float y1;
        float z1;
        float x;
        float y;
        float z;
        float fMagnitude;
        float fImpulseTimeStep;
        float fImpulseUntilCalc;
        float fTimeStep;
        float fTimeNextCalc;
    };

    bool result = false;
    if (effect != NULL)
    {
        {
            StaticForce forceTemp;
            for (int i = 0; i < mHeader.nNumStaticForces; ++i)
            {
                mread(&forceTemp, sizeof(StaticForce), 1, effect);
                ToBigEndian((char *)&forceTemp.x);
                ToBigEndian((char *)&forceTemp.y);
                ToBigEndian((char *)&forceTemp.z);
            }
        }
        {
            DynamicForce forceTemp;
            for (int i = 0; i < mHeader.nNumDynamicForces; ++i)
            {
                mread(&forceTemp, sizeof(DynamicForce), 1, effect);
                ToBigEndian((char *)&forceTemp.x0);
                ToBigEndian((char *)&forceTemp.y0);
                ToBigEndian((char *)&forceTemp.z0);
                ToBigEndian((char *)&forceTemp.x1);
                ToBigEndian((char *)&forceTemp.y1);
                ToBigEndian((char *)&forceTemp.z1);
                ToBigEndian((char *)&forceTemp.fMagnitude);
                ToBigEndian((char *)&forceTemp.fImpulseTimeStep);
                ToBigEndian((char *)&forceTemp.fTimeStep);
            }
        }
        result = true;
    }
    return result;
}

} // namespace ROPA
