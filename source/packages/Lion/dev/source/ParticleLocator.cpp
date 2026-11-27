// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleLocator: a moving frame the Lion emitters are bound to. It keeps the last two matrices it
/// was given (as rotation quaternion, position and time) and interpolates between them to the time
/// the particle system is rendering, so emitters move smoothly between game updates.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "particlelocator.h"
#include "particlelocatormanager.h"
#include "ext-include/maths/quat.h"
#include "ext-include/common/common.h"

// mIndex is the cache slot the next Update writes, so it holds the older sample and mIndex ^ 1 the
// latest one.

/**
  \brief Resets the locator: identity matrix, no velocity, empty caches; the first Update after it is
         treated as a teleport.
*/
// 0x831F2FD8
void cParticleLocator::Init()
{
    mMat.BuildIdentity();
    mVel.Zero();
    mTime.BuildZero();
    mIndex = 0;
    mFlags = eFLAG_TELEPORT;
    mpPosEvaluator = NULL;
    for (unsigned int slot = 0; slot < 2; ++slot)
    {
        mCacheQuat[slot].BuildIdentity();
        mCacheTime[slot].BuildZero();
        mCachePos[slot].Zero();
    }
}

/**
  \brief Records a new matrix and time and derives the velocity from the last two samples (none after a
         teleport or while a sample time is still zero).
  \param aMatrix  The locator's new matrix.
  \param aTime    Its time.
*/
// 0x831F3098
void cParticleLocator::Update(const cMatrix &aMatrix, const cTime &aTime)
{
    mCachePos[mIndex] = aMatrix.GetAxisW();
    mCacheTime[mIndex] = aTime;
    mCacheQuat[mIndex].FromMatrix(aMatrix);
    const unsigned int latest = mIndex;
    mIndex ^= 1;

    if (!(mFlags & eFLAG_TELEPORT) && mCacheTime[latest].GetTimeMilliSeconds() != 0 && mCacheTime[mIndex].GetTimeMilliSeconds() != 0)
    {
        const float deltaTime = mCacheTime[latest].GetTimeDiffSeconds(mCacheTime[mIndex]);
        if (deltaTime > 0.0f)
        {
            mVel.Sub(mCachePos[latest], mCachePos[mIndex]);
            mVel /= deltaTime;
        }
    }
    else
    {
        mFlags &= ~eFLAG_TELEPORT;
        mVel.Zero();
    }
}

/**
  \brief Records a new matrix and time without motion between the samples: the locator jumps there.
  \param aMatrix  The locator's new matrix.
  \param aTime    Its time.
*/
// 0x831F3260
void cParticleLocator::Teleport(const cMatrix &aMatrix, const cTime &aTime)
{
    mCachePos[mIndex] = aMatrix.GetAxisW();
    mCacheTime[mIndex] = aTime;
    mCacheQuat[mIndex].FromMatrix(aMatrix);
    mIndex ^= 1;
    mFlags |= eFLAG_TELEPORT;
    mVel.Zero();
}

/**
  \brief Brings mMat to aTime: the rotation and position interpolated between the two cached samples
         (clamped to them), or the latest sample alone when there is no span to interpolate over.
  \param aTime  The time to build the matrix for.
*/
// 0x831F3310
void cParticleLocator::BridgeUpdate(const cTime &aTime)
{
    if (aTime != mTime)
    {
        const unsigned int older = mIndex;
        const unsigned int latest = older ^ 1;
        const float span = mCacheTime[latest].GetTimeDiffSeconds(mCacheTime[older]);
        if (span > 0.0f && mCacheTime[older].GetTimeMilliSeconds() != 0)
        {
            float weight = aTime.GetTimeDiffSeconds(mCacheTime[older]) / span;
            if (weight < 1.0f)
            {
                if (weight <= 0.0f)
                {
                    weight = 0.0f;
                }
            }
            else
            {
                weight = 1.0f;
            }
            prefetch(&mMat);
            cMatrix from;
            cMatrix to;
            mCacheQuat[older].ToMatrix(from);
            mCacheQuat[latest].ToMatrix(to);
            from.SetTrans(mCachePos[mIndex]);
            to.SetTrans(mCachePos[latest]);
            mMat.Lerp(from, to, weight);
        }
        else
        {
            mCacheQuat[latest].ToMatrix(mMat);
            mMat.SetTrans(mCachePos[latest]);
        }
        mTime = aTime;
    }
}

// 0x831F34E8: the matrix at aTime.
cMatrix &cParticleLocator::GetMat(const cTime &aTime)
{
    BridgeUpdate(aTime);
    return mMat;
}

// 0x831F3518: the matrix at the time of the locator manager's last Update.
cMatrix &cParticleLocator::GetMat()
{
    BridgeUpdate(cParticleLocatorManager::GetMe()->GetTime());
    return mMat;
}

// 0x831F3558: the time mMat is at, after bringing it to the locator manager's time.
cTime &cParticleLocator::GetTime()
{
    BridgeUpdate(cParticleLocatorManager::GetMe()->GetTime());
    return mTime;
}
