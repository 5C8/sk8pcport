// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_Base: the registries of the audio SFX, SFX controller, state and state
/// manager classes, and the creation, update and teardown of a manager's audio states.

#include "statemgr_base.hpp"

// The functions sit on their PDB lines (#line before each signature).

// Packed IDs of the registered classes (SndBase::TypeInfo::ObjectID, CSTATE_Base::StateInfo::StateID):
// bits 0-15 class index (SFX/controller index in bits 4-15) or state instance type, bits 16-23
// eMAINMAPSTATES, bits 24-27 allocator.
#define STATEMGR_CLASS_INDEX(id)        (((id) >> 4) & 0xFFF)
#define STATEMGR_INSTANCE_TYPE(id)      ((id) & 0xFFFF)
#define STATEMGR_MAIN_STATE(id)         (((id) >> 16) & 0xFF)

namespace Sk8 {
namespace Audio {

#line 9
eastl::vector<SndBase::TypeInfo *,eastl::allocator> CSTATEMGR_Base::m_SFXCTRLClassList;
eastl::vector<SndBase::TypeInfo *,eastl::allocator> CSTATEMGR_Base::m_SFXClassList;
eastl::vector<CSTATE_Base::StateInfo *,eastl::allocator> CSTATEMGR_Base::m_STATEClassList;
eastl::vector<CSTATEMGR_Base::StateInfo *,eastl::allocator> CSTATEMGR_Base::m_STATEMANClassList;

// 0x82956F98
#line 14
CSTATEMGR_Base::CSTATEMGR_Base()
{
    // Assignments, not an initializer list: the binary stores m_pHeadStateObj last.
    m_CurTime = 0.0f;
    m_DeltaTime = 0.0f;
    m_eStateType = eMM_MAIN;
    m_CurNumStates = 0;
    bIsInitialized = false;
    m_pHeadStateObj = NULL;
}

// 0x82956FE0
#line 25
CSTATEMGR_Base::~CSTATEMGR_Base()
{
}

/**
  \brief Disconnects the mixer blocks of every state's SFX objects and controllers.
*/
// 0x82959F38
#line 29
void CSTATEMGR_Base::DisconnectMixMap()
{
    // The head is handled before the loop (the binary's shape).
    CSTATE_Base *state = m_pHeadStateObj;
    if (state != NULL)
    {
        state->DisconnectMixMap();
        for (state = state->m_pNextState; state != NULL; state = state->m_pNextState)
            state->DisconnectMixMap();
    }
}

/**
  \brief Debug report of every state's mixer connections (CSTATE_Base::SafeConnectOrphanObjects).
*/
// 0x82959FA8
#line 43
void CSTATEMGR_Base::SafeConnectOrphanObjects()
{
    // The head is handled before the loop (the binary's shape).
    CSTATE_Base *state = m_pHeadStateObj;
    if (state != NULL)
    {
        state->SafeConnectOrphanObjects();
        for (state = state->m_pNextState; state != NULL; state = state->m_pNextState)
            state->SafeConnectOrphanObjects();
    }
}

/**
  \brief Sets the main map state type whose states and SFX the manager creates.
  \param m_eStateType  The main map state type.
*/
// 0x82956FF8
#line 57
void CSTATEMGR_Base::Initialize(eMAINMAPSTATES m_eStateType)
{
    this->m_eStateType = m_eStateType;
}

// 0x829610F8
#line 62
void CSTATEMGR_Base::RegisterSFXCTL(SndBase::TypeInfo *typeinfo)
{
    m_SFXCTRLClassList.push_back(typeinfo);
}

// 0x82961180
#line 67
void CSTATEMGR_Base::RegisterSTATE(CSTATE_Base::StateInfo *stateinfo)
{
    m_STATEClassList.push_back(stateinfo);
}

// 0x82961208
#line 72
void CSTATEMGR_Base::RegisterSFX(SndBase::TypeInfo *typeinfo)
{
    m_SFXClassList.push_back(typeinfo);
}

// 0x82961290
#line 77
void CSTATEMGR_Base::RegisterSTATEMANAGERS(CSTATEMGR_Base::StateInfo *stateinfo)
{
    m_STATEMANClassList.push_back(stateinfo);
}

// 0x8295F818
#line 82
void CSTATEMGR_Base::InitClassLists()
{
    m_SFXClassList.clear();
    m_SFXCTRLClassList.clear();
    m_STATEClassList.clear();
    m_STATEMANClassList.clear();
}

// 0x8295C9B8
#line 91
void CSTATEMGR_Base::ClearClassLists()
{
    m_SFXClassList.clear();
    m_SFXCTRLClassList.clear();
    m_STATEClassList.clear();
    m_STATEMANClassList.clear();
}

// 0x82957008
#line 99
void CSTATEMGR_Base::Start()
{
    m_CurTime = 0.0f;
    m_DeltaTime = 0.0f;
}

// 0x82957028
#line 105
void CSTATEMGR_Base::Stop()
{
    m_CurTime = 0.0f;
    m_DeltaTime = 0.0f;
}

/**
  \brief Creates SFX object SFXObjID of the manager's main map state for one state instance: of the
         registered classes with that index and state, the most derived one.
  \param Instance  Instance number of the owning state (CSTATE_Base::m_InstNum).
  \param SFXObjID  SFX object class index.
  \return          The new SFX object with its object ID set, or NULL when no class matches.
*/
// 0x8295A018
#line 111
SndBase *CSTATEMGR_Base::CreateSFX(int Instance, int SFXObjID)
{
    SndBase::TypeInfo *bestInfo = NULL;
    for (SndBaseList::iterator it = m_SFXClassList.begin(); it != m_SFXClassList.end(); ++it)
    {
        SndBase::TypeInfo *typeInfo = *it;
        if (STATEMGR_CLASS_INDEX(typeInfo->ObjectID) == SFXObjID && STATEMGR_MAIN_STATE(typeInfo->ObjectID) == m_eStateType)
        {
            if (bestInfo == NULL)
                bestInfo = typeInfo;

            // A later match replaces the best one only when it derives from it.
            if (STATEMGR_MAIN_STATE(bestInfo->ObjectID) == m_eStateType)
            {
                for (SndBase::TypeInfo *baseInfo = typeInfo->baseTypeInfo; baseInfo != NULL; baseInfo = baseInfo->baseTypeInfo)
                {
                    if (baseInfo == bestInfo)
                    {
                        bestInfo = typeInfo;
                        break;
                    }
                }
            }
            else
            {
                bestInfo = typeInfo;
            }
        }
    }

    if (bestInfo != NULL)
    {
        // Not null-checked: a class without a factory would crash here (as in the binary).
        SndBase *sfxObj = bestInfo->CreateObject(0);
        sfxObj->SetObjectID(((((m_eStateType << 5) | Instance) << 7) | SFXObjID) << 4);
        return sfxObj;
    }

    return NULL;
}

/**
  \brief Creates SFX controller SFXCtrlID of the manager's main map state for one state instance: of
         the registered classes with that index and state, the most derived one.
  \param Instance   Instance number of the owning state (CSTATE_Base::m_InstNum).
  \param SFXCtrlID  SFX controller class index.
  \return           The new controller with its object ID set, or NULL when no class matches.
*/
// 0x8295A168
#line 166
SndBase *CSTATEMGR_Base::CreateSFXCTL(int Instance, int SFXCtrlID)
{
    SndBase::TypeInfo *bestInfo = NULL;
    for (SndBaseList::iterator it = m_SFXCTRLClassList.begin(); it != m_SFXCTRLClassList.end(); ++it)
    {
        SndBase::TypeInfo *typeInfo = *it;
        if (STATEMGR_CLASS_INDEX(typeInfo->ObjectID) == SFXCtrlID && STATEMGR_MAIN_STATE(typeInfo->ObjectID) == m_eStateType)
        {
            if (bestInfo == NULL)
                bestInfo = typeInfo;

            // A later match replaces the best one only when it derives from it.
            if (STATEMGR_MAIN_STATE(bestInfo->ObjectID) == m_eStateType)
            {
                for (SndBase::TypeInfo *baseInfo = typeInfo->baseTypeInfo; baseInfo != NULL; baseInfo = baseInfo->baseTypeInfo)
                {
                    if (baseInfo == bestInfo)
                    {
                        bestInfo = typeInfo;
                        break;
                    }
                }
            }
            else
            {
                bestInfo = typeInfo;
            }
        }
    }

    if (bestInfo != NULL)
    {
        // Not null-checked: a class without a factory would crash here (as in the binary).
        SndBase *sfxCtl = bestInfo->CreateObject(0);
        sfxCtl->SetObjectID(((((m_eStateType << 5) | Instance) << 7) | SFXCtrlID) << 4);
        return sfxCtl;
    }

    return NULL;
}

/**
  \brief Creates a state of the manager's main map state and appends it to the state list: the
         most derived registered class of instance type StateInstType, else the first class
         registered for the main map state.
  \param StateInstType  State instance type.
  \return               The new state, or NULL when no class is registered for the main map state.
*/
// 0x8295A2B8
#line 220
CSTATE_Base *CSTATEMGR_Base::CreateState(int StateInstType)
{
    CSTATE_Base::StateInfo *bestInfo = NULL;
    for (StateList::iterator it = m_STATEClassList.begin(); it != m_STATEClassList.end(); ++it)
    {
        CSTATE_Base::StateInfo *stateInfo = *it;
        if (STATEMGR_MAIN_STATE(stateInfo->StateID) == m_eStateType)
        {
            if (bestInfo == NULL)
                bestInfo = stateInfo;

            if (STATEMGR_INSTANCE_TYPE(stateInfo->StateID) == StateInstType)
            {
                // A later match replaces a best one of the same instance type only when it derives
                // from it.
                if (STATEMGR_INSTANCE_TYPE(bestInfo->StateID) == StateInstType)
                {
                    for (CSTATE_Base::StateInfo *baseInfo = stateInfo->baseStateInfo; baseInfo != NULL; baseInfo = baseInfo->baseStateInfo)
                    {
                        if (baseInfo == bestInfo)
                        {
                            bestInfo = stateInfo;
                            break;
                        }
                    }
                }
                else
                {
                    bestInfo = stateInfo;
                }
            }
        }
    }

    if (bestInfo == NULL)
        return NULL;

    // Not null-checked: a class without a factory would crash here (as in the binary).
    CSTATE_Base *state = bestInfo->CreateState(0);
    state->m_pStateMgr = this;
    state->m_InstNum = m_CurNumStates;
    state->m_eStateType = m_eStateType;
    state->m_StateInstType = StateInstType;

    if (m_pHeadStateObj == NULL)
    {
        m_pHeadStateObj = state;
    }
    else
    {
        CSTATE_Base *last = m_pHeadStateObj;
        while (last->m_pNextState != NULL)
            last = last->m_pNextState;
        state->m_pPreviousState = last;
        last->m_pNextState = state;
    }

    ++m_CurNumStates;
    return state;
}

/**
  \brief Creates the state manager registered for a main map state (the first one) and initialises it.
  \param state  The main map state.
  \return       The new manager, or NULL when none is registered.
*/
// 0x8295A468
#line 290
CSTATEMGR_Base *CSTATEMGR_Base::CreateStateMan(eMAINMAPSTATES state)
{
    CSTATEMGR_Base::StateInfo *foundInfo = NULL;
    for (StateManList::iterator it = m_STATEMANClassList.begin(); it != m_STATEMANClassList.end(); ++it)
    {
        if ((*it)->StateID == state && foundInfo == NULL)
            foundInfo = *it;
    }

    if (foundInfo == NULL)
        return NULL;

    // Not null-checked: a class without a factory would crash here (as in the binary).
    CSTATEMGR_Base *stateManager = foundInfo->CreateStateManager(0);
    stateManager->Initialize(state);
    return stateManager;
}

// 0x82957048
#line 317
void CSTATEMGR_Base::EnterGamePlay()
{
    bIsInitialized = true;
}

/**
  \brief The first state not attached to an object.
  \param ObjectPtr  The object to attach (not used here).
  \return           The state, or NULL when all are attached.
*/
// 0x82957058
#line 323
CSTATE_Base *CSTATEMGR_Base::GetFreeState(void *ObjectPtr)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (!state->IsAttached())
            return state;
    }

    return NULL;
}

/**
  \brief Advances the manager's clock and updates every state, once gameplay has started.
  \param t  Frame time step.
*/
// 0x82957090
#line 338
void CSTATEMGR_Base::UpdateParams(float t)
{
    if (bIsInitialized)
    {
        m_DeltaTime = t;
        m_CurTime += t;

        for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
            state->UpdateParams(t);
    }
}

// 0x82957130
#line 354
void CSTATEMGR_Base::ProcessUpdate()
{
    if (bIsInitialized)
    {
        for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
            state->ProcessUpdate();
    }
}

/**
  \brief Finds the state with an instance number.
  \param nInstance  Instance number (CSTATE_Base::m_InstNum).
  \return           The state, or NULL.
*/
// 0x829571A8
#line 368
CSTATE_Base *CSTATEMGR_Base::GetStateObj(int nInstance)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (state->m_InstNum == nInstance)
            return state;
    }

    return NULL;
}

/**
  \brief Finds the state attached to an object.
  \param testattachment  The object.
  \return                The state, or NULL.
*/
// 0x829571E0
#line 383
CSTATE_Base *CSTATEMGR_Base::GetStateObj(void *testattachment)
{
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (state->IsAttachedToThis(testattachment))
            return state;
    }

    return NULL;
}

/**
  \brief Ends gameplay: detaches and deletes every state.
*/
// 0x82957218
#line 399
void CSTATEMGR_Base::ExitGamePlay()
{
    bIsInitialized = false;
    m_CurNumStates = 0;

    CSTATE_Base *next = m_pHeadStateObj;
    while (next != NULL)
    {
        CSTATE_Base *state = next;
        next = next->m_pNextState;
        state->Detach();
        delete state;
    }

    m_pHeadStateObj = NULL;
    m_CurNumStates = 0;
}

/**
  \brief Number of states attached to an object.
*/
// 0x829572B0
#line 420
int CSTATEMGR_Base::GetAttachedStateCount()
{
    int attachedCount = 0;
    for (CSTATE_Base *state = m_pHeadStateObj; state != NULL; state = state->m_pNextState)
    {
        if (state->IsAttached())
            ++attachedCount;
    }

    return attachedCount;
}

} // namespace Audio
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (audiostates_lib.cpp).
namespace Sk8 {
namespace Audio {

/// Debug switch for printing mixer connections (.data 0x8451FB34, zero; no code in the binary reads it).
int DEBUGPRINT_MIXERCONNECT;

} // namespace Audio
} // namespace Sk8
