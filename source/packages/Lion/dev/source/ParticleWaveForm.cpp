// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleWaveForm and cParticleWaveFormTable: the periodic wave forms Lion particle parameters sample.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions). ParticleWaveForm.obj also emitted the inline members of
/// particlewaveform.h and cParticleRandomSeed::Update/Build first.

#include "particlewaveform.h"
#include "particlerandomseed.h"
#include "ext-include/maths/inlinemathsutils.h"

#include <math.h>

// The map puts the singleton in ParticleWaveForm.obj.
cParticleWaveFormTable cParticleWaveFormTable::mSingleton;

/// Index step of a table entry: one period is eTABLE_MASK steps (the last entry ends the period).
#define WAVEFORM_STEP (1.0f / 511.0f)

/// Half a period of the square and triangle tables.
#define WAVEFORM_HALF_PERIOD 256

/**
  \brief Sets the defaults: a full-amplitude sine of one period per second, clamped to [0, 1], no
         variances (mID is left as it is).
*/
// 0x831D4648
void cParticleWaveForm::Init()
{
    mType = eTYPE_SIN;
    mBase = 0.0f;
    mClampMin = 0.0f;
    mPhase = 0.0f;
    mAmpVariance = 0.0f;
    mAmp = 1.0f;
    mClampMax = 1.0f;
    mFreq = 1.0f;
    mBaseVariance = 0.0f;
    mClampMaxVariance = 0.0f;
    mClampMinVariance = 0.0f;
    mFreqVariance = 0.0f;
    mPhaseVariance = 0.0f;
}

/**
  \brief Samples the wave form.
  \param aTime  Time in seconds.
  \return       mAmp * table value + mBase, clamped to [mClampMin, mClampMax]; the table value is 1 for
                eTYPE_NONE and unknown types.
*/
// 0x831D4698
float cParticleWaveForm::Evaluate(const float aTime) const
{
    cParticleWaveFormTable *pTable = cParticleWaveFormTable::GetMe();
    const float position = (mFreq * aTime + mPhase) * (float)cParticleWaveFormTable::eTABLE_MASK;
    const int index = (int)position;
    float value;

    switch (mType)
    {
    case eTYPE_NOISE:
        value = pTable->GetNoise(index);
        break;

    case eTYPE_NOISE_SMOOTH:
    {
        // Linear blend between this noise entry and the next.
        const float from = pTable->GetNoise(index);
        const float to = pTable->GetNoise(index + 1);

        value = (to - from) * (position - (float)index) + from;
        break;
    }

    case eTYPE_SQUARE:
        value = pTable->GetSquare(index);
        break;

    case eTYPE_SAWTOOTH:
        value = pTable->GetSawTooth(index);
        break;

    case eTYPE_SAWTOOTH_INV:
        value = pTable->GetSawToothInv(index);
        break;

    case eTYPE_SIN:
        value = pTable->GetSin(index);
        break;

    case eTYPE_TRIANGLE:
        value = pTable->GetTriangle(index);
        break;

    default:
        value = 1.0f;
        break;
    }

    return fmax2(fmin2(mAmp * value + mBase, mClampMax), mClampMin);
}

/**
  \brief Samples the wave form with randomised settings: amplitude, base, clamps, frequency and phase
         are each drawn (in that order) from the seed with their variances.
  \param aTime  Time in seconds.
  \param aSeed  Seed the variances are drawn from (stepped 6 times, unless the type is eTYPE_NONE).
  \return       The sample, or 1 for eTYPE_NONE.
*/
// 0x831D4820
float cParticleWaveForm::Evaluate(const float aTime, cParticleRandomSeed &aSeed) const
{
    float result;

    if (mType != eTYPE_NONE)
    {
        cParticleWaveForm wave;

        wave.mType = mType;
        wave.mAmp = aSeed.Build(mAmp, mAmpVariance);
        wave.mBase = aSeed.Build(mBase, mBaseVariance);
        wave.mClampMin = aSeed.Build(mClampMin, mClampMinVariance);
        wave.mClampMax = aSeed.Build(mClampMax, mClampMaxVariance);
        wave.mFreq = aSeed.Build(mFreq, mFreqVariance);
        wave.mPhase = aSeed.Build(mPhase, mPhaseVariance);
        result = wave.Evaluate(aTime);
    }
    else
    {
        result = 1.0f;
    }

    return result;
}

/**
  \brief Fills the noise table from a fixed seed: each entry is the seed's low 16 bits scaled to [0, 1].
*/
// 0x831D49C0
void cParticleWaveFormTable::NoiseTableBuild()
{
    cParticleRandomSeed seed;

    seed.Set(0x12345678);

    for (int index = 0; index < eTABLE_LIMIT; ++index)
    {
        mNoiseTable[index] = (float)(int)(seed.Get() & 0xFFFF) * (1.0f / 65535.0f);
        seed.Update();
    }
}

/**
  \brief Fills the sawtooth table: a ramp from 0 to 1.
*/
// 0x831D4A18
void cParticleWaveFormTable::SawToothTableBuild()
{
    for (int index = 0; index < eTABLE_LIMIT; ++index)
    {
        mSawToothTable[index] = (float)index * WAVEFORM_STEP;
    }
}

/**
  \brief Fills the inverse sawtooth table: a ramp from 1 to 0.
*/
// 0x831D4A58
void cParticleWaveFormTable::SawToothInvTableBuild()
{
    for (int index = 0; index < eTABLE_LIMIT; ++index)
    {
        mSawToothInvTable[index] = 1.0f - (float)index * WAVEFORM_STEP;
    }
}

/**
  \brief Fills the sine table: one period of a sine scaled to [0, 1].
*/
// 0x831D4AA0
void cParticleWaveFormTable::SinTableBuild()
{
    for (int index = 0; index < eTABLE_LIMIT; ++index)
    {
        mSinTable[index] = (float)sin((float)index * WAVEFORM_STEP * 6.2831855f) * 0.5f + 0.5f;
    }
}

/**
  \brief Fills the square table: 1 for the first half period, then 0.
*/
// 0x831D4B40
void cParticleWaveFormTable::SquareTableBuild()
{
    for (int index = 0; index < eTABLE_LIMIT; ++index)
    {
        mSquareTable[index] = (index < WAVEFORM_HALF_PERIOD) ? 1.0f : 0.0f;
    }
}

/**
  \brief Fills the triangle table: up from 0 to 1 over the first half period, then back down.
*/
// 0x831D4B88
void cParticleWaveFormTable::TriangleTableBuild()
{
    for (int index = 0; index < eTABLE_LIMIT; ++index)
    {
        if (index < WAVEFORM_HALF_PERIOD)
        {
            mTriangleTable[index] = (float)index * (1.0f / WAVEFORM_HALF_PERIOD);
        }
        else
        {
            mTriangleTable[index] = 1.0f - (float)(index - WAVEFORM_HALF_PERIOD) * (1.0f / WAVEFORM_HALF_PERIOD);
        }
    }
}

/**
  \brief Blends two wave forms' settings (the type and id are aFrom's).
  \param aFrom    Settings at aWeight 0.
  \param aTo      Settings at aWeight 1.
  \param aWeight  Blend weight.
*/
// 0x831D4BF8
void cParticleWaveForm::Lerp(const cParticleWaveForm &aFrom, const cParticleWaveForm &aTo, const float aWeight)
{
    mID = aFrom.mID;
    mType = aFrom.mType;
    mBase = (aTo.mBase - aFrom.mBase) * aWeight + aFrom.mBase;
    mPhase = (aTo.mPhase - aFrom.mPhase) * aWeight + aFrom.mPhase;
    mFreq = (aTo.mFreq - aFrom.mFreq) * aWeight + aFrom.mFreq;
    mAmp = (aTo.mAmp - aFrom.mAmp) * aWeight + aFrom.mAmp;
    mClampMin = (aTo.mClampMin - aFrom.mClampMin) * aWeight + aFrom.mClampMin;
    mClampMax = (aTo.mClampMax - aFrom.mClampMax) * aWeight + aFrom.mClampMax;
    mBaseVariance = (aTo.mBaseVariance - aFrom.mBaseVariance) * aWeight + aFrom.mBaseVariance;
    mPhaseVariance = (aTo.mPhaseVariance - aFrom.mPhaseVariance) * aWeight + aFrom.mPhaseVariance;
    mFreqVariance = (aTo.mFreqVariance - aFrom.mFreqVariance) * aWeight + aFrom.mFreqVariance;
    mAmpVariance = (aTo.mAmpVariance - aFrom.mAmpVariance) * aWeight + aFrom.mAmpVariance;
    mClampMinVariance = (aTo.mClampMinVariance - aFrom.mClampMinVariance) * aWeight + aFrom.mClampMinVariance;
    mClampMaxVariance = (aTo.mClampMaxVariance - aFrom.mClampMaxVariance) * aWeight + aFrom.mClampMaxVariance;
}

/**
  \brief Builds the six tables (the compiler inlined the sawtooth and square builds here).
*/
// 0x831D4D00
void cParticleWaveFormTable::Init()
{
    NoiseTableBuild();
    SawToothTableBuild();
    SawToothInvTableBuild();
    SinTableBuild();
    SquareTableBuild();
    TriangleTableBuild();
}
