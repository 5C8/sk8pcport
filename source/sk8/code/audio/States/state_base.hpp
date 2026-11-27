// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Base class of the audio states: the per-object audio logic (player, environment, traffic car,
/// ...) that owns SFX objects and SFX controllers.

#ifndef AUDIO_STATES_STATE_BASE_HPP
#define AUDIO_STATES_STATE_BASE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "sk8/code/audio/eaxsoundenums.hpp"  // eMAINMAPSTATES
namespace rw {
namespace collision {

class ClusteredMesh;

} // namespace collision

namespace math {
namespace vpu {

class Vector3;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace Audio {

class CSTATEMGR_Base;
class SFXCTL;
class SndBase;

/// Base of the audio states: one instance per sound-producing game object, created by the state
/// manager (CSTATEMGR_Base) of its main map state type and linked into that manager's list; it owns
/// the SFX objects and SFX controllers (SndBase lists) of the object it is attached to.
class CSTATE_Base
{
public:
    /// Registration record of a state class: ID, name, base class record and factory. StateID packs
    /// the instance type (bits 0-15), the eMAINMAPSTATES main state (bits 16-23) and the allocator
    /// passed to the factory (bits 24-27).
    struct StateInfo
    {
        int StateID;
        const char *stateName;
        CSTATE_Base::StateInfo *baseStateInfo;
        CSTATE_Base *(*createState)(unsigned int);

        /**
          \brief Creates an instance of the state class.
          \param allocator  Not used: the allocator passed to the factory is bits 24-27 of StateID.
          \return           The new state, or NULL when the class has no factory.
        */
        // 0x82956E20
        CSTATE_Base *CreateState(unsigned int allocator)
        {
            if (createState == NULL)
                return NULL;
            return createState((StateID >> 24) & 0xF);
        }
    };

protected:
    static CSTATE_Base::StateInfo s_StateInfo;
public:
    CSTATE_Base *m_pNextState;
    CSTATE_Base *m_pPreviousState;
    CSTATEMGR_Base *m_pStateMgr;
    int m_InstNum;
    eMAINMAPSTATES m_eStateType;
    int m_StateInstType;
    void *m_pAttachment;
protected:
    SndBase *m_pHeadSFXCTL;
    SndBase *m_pHeadSFXObj;
    int m_SFXFlags;
    int m_NumLoadedSFXObj;
    int m_NumLoadedSFXCTL;
    bool bIsAttached;
    float t_CurTime;
    float t_DeltaTime;

public:
    CSTATE_Base();

    virtual ~CSTATE_Base();

    virtual void Setup(int m_SFXFlags);

    // 0x829586A0
    virtual void PreLoadAssets()
    {
    }

    virtual void Attach(void *pAttachment);

    virtual void LoadData();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual bool Detach();

    virtual void Destroy();

    SndBase *GetSFXObject(int SFXId);

    SndBase *GetSFXCTLObject(int SFXId);

    void SafeConnectOrphanObjects();

    void DisconnectMixMap();

    virtual CSTATE_Base::StateInfo *GetStateInfo() const;

    virtual const char *GetStateName() const;

    // 0x82956DE0
    static CSTATE_Base::StateInfo *GetStaticStateInfo()
    {
        return &CSTATE_Base::s_StateInfo;
    }

    static CSTATE_Base *CreateState(unsigned int allocator);

    void ForceCreateSFXCtrls(int iSFXCtrls);

    float GetCurTime();

    // 0x829054F8
    float GetDeltaTime()
    {
        return t_DeltaTime;
    }

    // 0x828B8128
    bool IsAttached()
    {
        return bIsAttached;
    }

    // 0x82956DF0
    bool IsAttachedToThis(void *testattachment)
    {
        return testattachment == m_pAttachment;
    }

    // 0x82956E10
    SndBase *GetHeadSFXOBJ()
    {
        return m_pHeadSFXObj;
    }

protected:
    void CreateSFXCtrls();

    void CreateSFXObjs();

    void NewSFXObj(int esfxobj);

    SFXCTL *NewSFXCtrl(int esfxctl);

    SFXCTL *HasCtrlBeenAdded(int esfxctrl);

    void SortSFXCtl();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATES_STATE_BASE_HPP
