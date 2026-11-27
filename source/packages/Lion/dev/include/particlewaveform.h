// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleWaveFormTable: lookup tables of the periodic wave forms Lion particle parameters sample;
/// cParticleWaveForm, one such wave form.

// The Lion types this header uses come from their own headers, included (or forward-declared) here where the
// include of the former global PDB type header was; they sit outside the guard as that include did.
#include "particlerandomseed.h"  // cParticleRandomSeed

#ifndef PARTICLEWAVEFORM_H
#define PARTICLEWAVEFORM_H

#if defined _MSC_VER
    #pragma once
#endif

/// Singleton of six 512-entry tables (noise, sawtooth, inverse sawtooth, sine, square, triangle; values
/// 0..1), read at index & eTABLE_MASK; GetCos reads the sine table a quarter period (128 entries) ahead.
class cParticleWaveFormTable
{
public:
    /// Table size (one period) and the index mask that wraps a phase into it.
    enum
    {
        eTABLE_LIMIT = 512,
        eTABLE_MASK = 511,
    };

private:
    static cParticleWaveFormTable mSingleton;
    float mNoiseTable[512];
    float mSawToothTable[512];
    float mSawToothInvTable[512];
    float mSinTable[512];
    float mSquareTable[512];
    float mTriangleTable[512];

public:
    void Init();

    // 0x831D7F10: the sine table a quarter period ahead.
    float GetCos(const int aIndex)
    {
        return mSinTable[(aIndex + eTABLE_LIMIT / 4) & eTABLE_MASK];
    }

    float GetNoise(const int);

    float GetSawTooth(const int);

    float GetSawToothInv(const int);

    float GetSin(const int);

    float GetSquare(const int);

    float GetTriangle(const int);

    // 0x82A3CAD8
    static cParticleWaveFormTable *GetMe()
    {
        return &cParticleWaveFormTable::mSingleton;
    }

    float *GetNoiseTable();

    float *GetSawToothTable();

    float *GetSawToothInvTable();

    float *GetSinTable();

    float *GetSquareTable();

    float *GetTriangleTable();

    float *GetTable(unsigned int);

private:
    void NoiseTableBuild();

    void SawToothTableBuild();

    void SawToothInvTableBuild();

    void SinTableBuild();

    void SquareTableBuild();

    void TriangleTableBuild();
};

/// Periodic wave form (eTYPE_*) applied to a particle parameter.
class cParticleWaveForm
{
public:
    enum
    {
        eTYPE_NONE = 0,
        eTYPE_NOISE = 1,
        eTYPE_NOISE_SMOOTH = 2,
        eTYPE_SQUARE = 3,
        eTYPE_SAWTOOTH = 4,
        eTYPE_SAWTOOTH_INV = 5,
        eTYPE_SIN = 6,
        eTYPE_TRIANGLE = 7,
        eTYPE_LIMIT = 8,
    };

    unsigned int mID;
    unsigned int mType;
    float mBase;
    float mPhase;
    float mFreq;
    float mAmp;
    float mClampMin;
    float mClampMax;
    float mBaseVariance;
    float mPhaseVariance;
    float mFreqVariance;
    float mAmpVariance;
    float mClampMinVariance;
    float mClampMaxVariance;
    unsigned int mPad[2];

    void Init();

    void Lerp(const cParticleWaveForm &, const cParticleWaveForm &, const float);

    float Evaluate(const float, cParticleRandomSeed &) const;

    float Evaluate(const float) const;

    unsigned int GetType() const;

    void SetType(const unsigned int);

    float GetBase() const;

    void SetBase(const float);

    float GetPhase() const;

    void SetPhase(const float);

    float GetFreq() const;

    void SetFreq(const float);

    float GetAmp() const;

    void SetAmp(const float);

    float GetClampMin() const;

    void SetClampMin(const float);

    float GetClampMax() const;

    void SetClampMax(const float);

    float GetBaseVariance() const;

    void SetBaseVariance(const float);

    float GetPhaseVariance() const;

    void SetPhaseVariance(const float);

    float GetFreqVariance() const;

    void SetFreqVariance(const float);

    float GetAmpVariance() const;

    void SetAmpVariance(const float);

    float GetClampMinVariance() const;

    void SetClampMinVariance(const float);

    float GetClampMaxVariance() const;

    void SetClampMaxVariance(const float);
};

// Inline members (map: inline; copies emitted in ParticleWaveForm.obj).

// 0x831D4470
inline unsigned int cParticleWaveForm::GetType() const
{
    return mType;
}

// 0x831D4478
inline void cParticleWaveForm::SetType(const unsigned int aType)
{
    mType = aType;
}

// 0x831D4480
inline float cParticleWaveForm::GetBase() const
{
    return mBase;
}

// 0x831D4488
inline void cParticleWaveForm::SetBase(const float aBase)
{
    mBase = aBase;
}

// 0x831D4490
inline float cParticleWaveForm::GetPhase() const
{
    return mPhase;
}

// 0x831D4498
inline void cParticleWaveForm::SetPhase(const float aPhase)
{
    mPhase = aPhase;
}

// 0x831D44A0
inline float cParticleWaveForm::GetFreq() const
{
    return mFreq;
}

// 0x831D44A8
inline void cParticleWaveForm::SetFreq(const float aFreq)
{
    mFreq = aFreq;
}

// 0x831D44B0
inline float cParticleWaveForm::GetAmp() const
{
    return mAmp;
}

// 0x831D44B8
inline void cParticleWaveForm::SetAmp(const float aAmp)
{
    mAmp = aAmp;
}

// 0x831D44C0
inline float cParticleWaveForm::GetClampMin() const
{
    return mClampMin;
}

// 0x831D44C8
inline void cParticleWaveForm::SetClampMin(const float aClampMin)
{
    mClampMin = aClampMin;
}

// 0x831D44D0
inline float cParticleWaveForm::GetClampMax() const
{
    return mClampMax;
}

// 0x831D44D8
inline void cParticleWaveForm::SetClampMax(const float aClampMax)
{
    mClampMax = aClampMax;
}

// 0x831D44E0
inline float cParticleWaveForm::GetBaseVariance() const
{
    return mBaseVariance;
}

// 0x831D44E8
inline void cParticleWaveForm::SetBaseVariance(const float aBaseVariance)
{
    mBaseVariance = aBaseVariance;
}

// 0x831D44F0
inline float cParticleWaveForm::GetPhaseVariance() const
{
    return mPhaseVariance;
}

// 0x831D44F8
inline void cParticleWaveForm::SetPhaseVariance(const float aPhaseVariance)
{
    mPhaseVariance = aPhaseVariance;
}

// 0x831D4500
inline float cParticleWaveForm::GetFreqVariance() const
{
    return mFreqVariance;
}

// 0x831D4508
inline void cParticleWaveForm::SetFreqVariance(const float aFreqVariance)
{
    mFreqVariance = aFreqVariance;
}

// 0x831D4510
inline float cParticleWaveForm::GetAmpVariance() const
{
    return mAmpVariance;
}

// 0x831D4518
inline void cParticleWaveForm::SetAmpVariance(const float aAmpVariance)
{
    mAmpVariance = aAmpVariance;
}

// 0x831D4520
inline float cParticleWaveForm::GetClampMinVariance() const
{
    return mClampMinVariance;
}

// 0x831D4528
inline void cParticleWaveForm::SetClampMinVariance(const float aClampMinVariance)
{
    mClampMinVariance = aClampMinVariance;
}

// 0x831D4530
inline float cParticleWaveForm::GetClampMaxVariance() const
{
    return mClampMaxVariance;
}

// 0x831D4538
inline void cParticleWaveForm::SetClampMaxVariance(const float aClampMaxVariance)
{
    mClampMaxVariance = aClampMaxVariance;
}

// 0x831D4540
inline float cParticleWaveFormTable::GetNoise(const int aIndex)
{
    return mNoiseTable[aIndex & eTABLE_MASK];
}

// 0x831D4550
inline float cParticleWaveFormTable::GetSawTooth(const int aIndex)
{
    return mSawToothTable[aIndex & eTABLE_MASK];
}

// 0x831D4568
inline float cParticleWaveFormTable::GetSawToothInv(const int aIndex)
{
    return mSawToothInvTable[aIndex & eTABLE_MASK];
}

// 0x831D4580
inline float cParticleWaveFormTable::GetSin(const int aIndex)
{
    return mSinTable[aIndex & eTABLE_MASK];
}

// 0x831D4598
inline float cParticleWaveFormTable::GetSquare(const int aIndex)
{
    return mSquareTable[aIndex & eTABLE_MASK];
}

// 0x831D45B0
inline float cParticleWaveFormTable::GetTriangle(const int aIndex)
{
    return mTriangleTable[aIndex & eTABLE_MASK];
}
#endif // PARTICLEWAVEFORM_H
