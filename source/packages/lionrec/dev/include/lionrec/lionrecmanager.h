// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECManager (the game's owner of the Lion particle system), its job item CParticleJob and the effect
/// instance handle cLefInstance. The inline members sit on their PDB lines (47-48 and 97).

#ifndef LIONREC_LIONRECMANAGER_H
#define LIONREC_LIONRECMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lionrecallocator.h"
#include "lionrecrender.h"

namespace xcore { class FileLoader; }
class cInstanceScope;

/// Work item of a LionREC particle update job (time step and particle group); LionRECManager keeps an
/// array of them. DoWork is empty in this build.
class CParticleJob
{
public:
    float mTime;
    unsigned int mGroup;
    void DoWork();
};

/// Game-side handle of one Lion effect instance: position, rotation, definition, Lion instance and bindings.
class cLefInstance
{
public:
    float mPosX;
    float mPosY;
    float mPosZ;
    float mRotX;
    float mRotY;
    float mRotZ;
    int mEffectDefIndex;
    cLionEffectInstance *mIns;
    cParticleLocator *mLocator;
    cParticleTrigger *mTrigger;
    cParticleScaler *mScaler;
    // 0x837ACEA0
    cLefInstance()
        : mPosX(0.0f), mPosY(0.0f), mPosZ(0.0f), mRotX(0.0f), mRotY(0.0f), mRotZ(0.0f), mEffectDefIndex(-1), mIns(NULL), mLocator(NULL), mTrigger(NULL), mScaler(NULL)
    {}
};

/// Lion particle system front end: loads Lion effect definitions (.lef files, reference counted by
/// name), creates and kills effect instances, steps the Lion time and draws through its
/// LionRECRender, with its own LionRECAllocator.
class LionRECManager
{
public:
    enum
    {
        kMaxEmitters = 256,
    };

    /// Loaded effect definition slot: the Lion definition, its reference count and file name.
    struct cEffectDefinition
    {
        cLionEffectDefinition *mDefinition;
        int mRefCount;
        char mName[64];
    };

    typedef int EffectDefinition;
protected:
    int mNumEffectDefinitions;
    cTime mLionTime;
    float mLionTimeMS;
    LionRECAllocator mLionAllocator;
    LionRECRender mLionRenderer;
    unsigned int mIndex0;
    unsigned int mIndex1;
    LionRECManager::cEffectDefinition mEffectDefinitions[30];
    int mNumCurrentEmitters;
    char mDataPath[512];
    xcore::FileLoader *mpFileLoader;
    CParticleJob mJobs[4];

public:
    LionRECManager();
    virtual ~LionRECManager();
    void Init(cInstanceScope *pScope, xcore::FileLoader *pFileLoader, const char *pDataPath);
    void Purge();
    void SetDataPath(const char *pNewDataPath);
    void SetFileLoader(xcore::FileLoader *pNewFileLoader);
    void Update(const rw::math::vpu::Matrix44 &viewMat, float dt);
    void Draw();
    int LoadEffect(const char *effectName);
    void UnLoadEffect(int effectDefIndex);
    // 0x82E3B640
    cLionEffectDefinition *GetLionEffectDefinition(int effectDefIndex) { return mEffectDefinitions[effectDefIndex].mDefinition; }

    cLefInstance *CreateEffectInstance(int effectDefIndex, const rw::math::vpu::Matrix44 &posOri);

    void KillEffectInstance(cLefInstance *lefInstance);

    void SetEffectInstancePosOri(cLefInstance *lefInstance, const rw::math::vpu::Matrix44 &posOri);

    void SetEffectInstanceEmissionBase(cLefInstance *lefInstance, const rw::math::vpu::VecFloat &emissionBase);
};

#endif // LIONREC_LIONRECMANAGER_H
