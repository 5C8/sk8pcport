// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Base class and class registries of the audio state managers.

#ifndef AUDIO_STATEMANAGER_STATEMGR_BASE_HPP
#define AUDIO_STATEMANAGER_STATEMGR_BASE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/vector.h"
#include "audio/sndbase.hpp"
#include "audio/States/state_base.hpp"

namespace Sk8 {
namespace Audio {

/// Base of the audio state managers: creates and updates the audio state objects (CSTATE_Base) of
/// one main map state type; its statics are the registries of the SFX, SFX controller, state and
/// state manager classes.
class CSTATEMGR_Base
{
public:
    /// Registration record of a state manager class: ID, name and factory.
    struct StateInfo
    {
        int StateID;
        const char *stateManName;
        CSTATEMGR_Base *(*createStatemanager)(unsigned int);

        /**
          \brief Creates an instance of the state manager class.
          \param allocator  Not used: the allocator passed to the factory is bits 24-27 of StateID.
          \return           The new state manager, or NULL when the class has no factory.
        */
        // 0x82956F68
        CSTATEMGR_Base *CreateStateManager(unsigned int allocator)
        {
            if (createStatemanager == NULL)
                return NULL;
            return createStatemanager((StateID >> 24) & 0xF);
        }
    };

    typedef eastl::vector<SndBase::TypeInfo *,eastl::allocator> SndBaseList;
    typedef eastl::vector<CSTATE_Base::StateInfo *,eastl::allocator> StateList;
    typedef eastl::vector<CSTATEMGR_Base::StateInfo *,eastl::allocator> StateManList;
    static eastl::vector<SndBase::TypeInfo *,eastl::allocator> m_SFXClassList;
    static eastl::vector<SndBase::TypeInfo *,eastl::allocator> m_SFXCTRLClassList;
    static eastl::vector<CSTATE_Base::StateInfo *,eastl::allocator> m_STATEClassList;
    static eastl::vector<CSTATEMGR_Base::StateInfo *,eastl::allocator> m_STATEMANClassList;
protected:
    float m_CurTime;
    float m_DeltaTime;
    eMAINMAPSTATES m_eStateType;
    CSTATE_Base *m_pHeadStateObj;
    int m_CurNumStates;
    bool bIsInitialized;

public:
    CSTATEMGR_Base();

    virtual ~CSTATEMGR_Base();

    static void RegisterSFXCTL(SndBase::TypeInfo *typeinfo);

    static void RegisterSFX(SndBase::TypeInfo *typeinfo);

    static void RegisterSTATE(CSTATE_Base::StateInfo *stateinfo);

    static void RegisterSTATEMANAGERS(CSTATEMGR_Base::StateInfo *stateinfo);

    static void InitClassLists();

    static void ClearClassLists();

    void SafeConnectOrphanObjects();

    void DisconnectMixMap();

    virtual void Initialize(eMAINMAPSTATES m_eStateType);

    virtual void EnterGamePlay();

    virtual CSTATE_Base *GetFreeState(void *ObjectPtr);

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void ExitGamePlay();

    eMAINMAPSTATES GetStateType();

    CSTATE_Base *GetStateObj(void *testattachment);

    CSTATE_Base *GetStateObj(int nInstance);

    // 0x828B9828
    int GetStateObjCount()
    {
        return m_CurNumStates;
    }

    int GetAttachedStateCount();

    static CSTATEMGR_Base *CreateStateMan(eMAINMAPSTATES state);

protected:  friend class CSTATE_Base;   // CSTATE_Base::NewSFXObj/NewSFXCtrl call CreateSFX/CreateSFXCTL (same line: keeps the line numbers)
    CSTATE_Base *CreateState(int StateInstType);

    SndBase *CreateSFX(int Instance, int SFXObjID);

    SndBase *CreateSFXCTL(int Instance, int SFXCtrlID);

    void Start();

    void Stop();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_BASE_HPP
