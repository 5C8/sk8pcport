// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomDescriptor: one geometry part of a Lion effect, with its trajectories (cLionTrajectory)
/// and the transform its update produces (sLionGeomDesTransform).
/// The Lion library shipped without debug information and the Skate 1 PDB has no Geom type: the class
/// and member function names come from the mangled names, the layouts from the code, most member names
/// from cLionGeomParser's descriptor token table (0x8448A840: "POS_BASE", "FADE_IN_TIME", ...); the
/// header name and the other member names are reconstructions (UNPROVEN).

#ifndef LIONGEOMDESCRIPTOR_H
#define LIONGEOMDESCRIPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "ext-include/gamestructs/ctime.h"  // cTime
#include "lionbindings.h"  // cLionBindings
#include "lioneffect.h"  // cLionEffectDefinition
class cParticleMaterial;
#include "ext-include/maths/vector.h"
#include "particlewaveform.h"
#include "particlerandomseed.h"

class cLionGeomBehaviour;
class cLionGeomPlugin;

/// A randomised path of one vector over a descriptor's time: base value plus velocity * t plus
/// acceleration * t^2 (each with a variance drawn from the bindings' seed), then scaled per axis by a
/// waveform. Used for a descriptor's position, scale and rotation (288 bytes). The token names are
/// "<POS|SCALE|ROT>_BASE", "_VARIANCE", "_VEL_BASE", "_VEL_VARIANCE", "_ACC_BASE", "_ACC_VARIANCE"
/// and "_WAVEX_..." to "_WAVEZ_...". Its operator= is compiler-generated (0x831E9988).
class cLionTrajectory
{
public:
    cVector mBase;
    cVector mVariance;
    cVector mVelBase;
    cVector mVelVariance;
    cVector mAccBase;
    cVector mAccVariance;
    cParticleWaveForm mWaveX;
    cParticleWaveForm mWaveY;
    cParticleWaveForm mWaveZ;

    void Init();

    void Update(cParticleRandomSeed &, float, cVector &);
};

/// What cLionGeomDescriptor::Update hands to the behaviour's Render: the evaluated trajectories and
/// the descriptor's local time. Its constructor (0x831D59F8, empty: cVector leaves its components
/// unset) is compiler-generated.
struct sLionGeomDesTransform
{
    cVector mPosition;
    cVector mRotation;
    cVector mScale;
    float mTime;
};

/// One geometry part of an effect: its timing (pause, fade in, duration, fade out, loop), trajectories,
/// material and the behaviours (shape settings) its plugin made; a node of its cLionGeomEffect's list
/// and, while the effect is attached, of cLionGeomEffectManager's per-render-group lists (992 bytes:
/// cLionGeomEffect::DescriptorAdd's allocation).
class cLionGeomDescriptor
{
public:
    /// mFlags bits (names from the "FLAG_..." tokens).
    enum
    {
        eFLAG_INFINITE = 0x1,       ///< No fade out: on for ever once faded in.
        eFLAG_REPEAT = 0x2,
        eFLAG_TRAJ_POS = 0x4,       ///< Evaluate mPosition (else the position is zero).
        eFLAG_TRAJ_SCALE = 0x8,     ///< Evaluate mScale (else the scale is one).
        eFLAG_TRAJ_ROT = 0x10,      ///< Evaluate mRotation (else the rotation is zero).
        eFLAG_PIVOT = 0x20,
        eFLAG_AXIS = 0x40,
        eFLAG_DOTPROD = 0x80,
        eFLAG_CAMFACE = 0x100,
        eFLAG_DISABLED = 0x200,     ///< Never active.
        eFLAG_LIT = 0x400
    };

    cLionTrajectory mPosition;
    cLionTrajectory mScale;
    cLionTrajectory mRotation;
    cVector mPivot;                         ///< Init: (0.5, 0.5, 0.5); no token sets it (name a guess).
    cVector mAxis;                          ///< Init: zero; no token sets it (name a guess).
    unsigned int mUnused0;                  ///< Cleared by Init, copied by operator=, read nowhere.
    float mDotProdBase;
    float mDotProdAdd;                      ///< Not set by Init.
    float mDotProdMax;
    float mDotProdMin;
    float mDotProdMul;
    float mDuration;
    float mUnused1;                         ///< Cleared by Init, copied by operator=, read nowhere.
    float mFadeInTime;
    float mFadeOutTime;
    unsigned int mFrameLerpMode;
    unsigned int mFlags;                    ///< eFLAG_* bits.
    float mLoopTime;
    float mPauseTime;
    unsigned int mRenderGroup;              ///< Clamped to 63 by cLionGeomEffectManager::DefinitionAttach.
    int mPriority;
    cParticleMaterial *mpMaterial;
    cLionGeomBehaviour *mpBehaviour;        ///< Behaviour to render: set to mpBehaviours by Update.
    cLionGeomBehaviour *mpBehaviours;       ///< List of the behaviours (through cLionGeomBehaviour::mpNext).
    cLionGeomBehaviour *mpBehaviourTemp;    ///< Scratch behaviour made with the descriptor.
    cLionGeomPlugin *mpPlugin;              ///< Shape plugin that makes the behaviours.
    cLionEffectDefinition *mpDef;           ///< Set by cLionGeomEffectManager::DefinitionAttach.
    cLionGeomDescriptor *mpNext;
    unsigned int mUnused2;                  ///< Copied by operator=, read nowhere.

    void Init(cLionGeomPlugin *);

    unsigned int IsActive(const cTime &, cLionBindings *, float &, float &);

    unsigned int Update(const cTime &, cLionBindings &, sLionGeomDesTransform *);

    cLionGeomBehaviour *BehaviourAdd();

    void BehaviourRemove(cLionGeomBehaviour *);

    cParticleMaterial *MaterialAdd();

    void MaterialRemove();

    void MaterialRemove(cParticleMaterial *);

    void DeInit();

    void CloneInit(const cLionGeomDescriptor *);
};

// Inline members (map: inline; copies emitted in LionGeomDescriptor.obj).

/**
  \brief Clears the trajectory: zero vectors, and waveforms set up by cParticleWaveForm::Init but
         switched off (eTYPE_NONE).
*/
// 0x831E94E8
inline void cLionTrajectory::Init()
{
    mWaveX.Init();
    mWaveY.Init();
    mWaveZ.Init();
    mBase.Zero();
    mWaveX.mType = cParticleWaveForm::eTYPE_NONE;
    mWaveY.mType = cParticleWaveForm::eTYPE_NONE;
    mWaveZ.mType = cParticleWaveForm::eTYPE_NONE;
    mVariance.Zero();
    mVelBase.Zero();
    mVelVariance.Zero();
    mAccBase.Zero();
    mAccVariance.Zero();
}

/**
  \brief Evaluates the trajectory at time aTime.
  \param aSeed    Seed the base, velocity and acceleration variances are drawn from (stepped 9 times).
  \param aTime    Time in seconds.
  \param aResult  Receives base + velocity * aTime + acceleration * aTime^2, scaled per axis by the
                  waveforms (w is the drawn base's, 0).
*/
// 0x831E95A0
inline void cLionTrajectory::Update(cParticleRandomSeed &aSeed, float aTime, cVector &aResult)
{
    cVector velocity;
    cVector acceleration;

    aSeed.Build(aResult, mBase, mVariance);
    aSeed.Build(velocity, mVelBase, mVelVariance);
    aSeed.Build(acceleration, mAccBase, mAccVariance);

    velocity *= aTime;
    acceleration *= aTime * aTime;
    aResult += velocity;
    aResult += acceleration;

    // The constructor's arguments are evaluated right to left: the z waveform steps the seed first.
    aResult.Mul(aResult, cVector(mWaveX.Evaluate(aTime, aSeed), mWaveY.Evaluate(aTime, aSeed),
                                 mWaveZ.Evaluate(aTime, aSeed)));
}

#endif // LIONGEOMDESCRIPTOR_H
