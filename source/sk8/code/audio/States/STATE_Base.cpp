// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATE_Base: creation, sorting, update and teardown of the SFX objects and SFX
/// controllers an audio state owns.

#include "state_base.hpp"

#include "audio/sndbase.hpp"
#include "audio/SFXCTL/sfxctl.hpp"
#include "audio/StateManager/statemgr_base.hpp"
#include "coreallocator/icoreallocator.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

// The functions sit on their PDB lines (#line before each signature) so the asserts and the prints
// report the original lines.

/// Most SFX controllers one state can hold (SortSFXCtl's sort buffer).
#define MAX_NUM_SFX_CTLS 64

/// Number of values in a dynamic-mixer input or output block.
#define STATE_BASE_DMIX_BLOCK_SIZE 16

namespace Sk8 {
namespace Audio {

#line 13
CSTATE_Base::StateInfo CSTATE_Base::s_StateInfo = { 0, "CSTATE_Base", NULL, CSTATE_Base::CreateState };

// 0x82958618
#line 12
CSTATE_Base::StateInfo *CSTATE_Base::GetStateInfo() const
{
    return &CSTATE_Base::s_StateInfo;
}

// 0x82958628
#line 12
const char *CSTATE_Base::GetStateName() const
{
    return CSTATE_Base::s_StateInfo.stateName;
}

/**
  \brief Creates a base audio state.
  \param allocator  Not used: the state comes from the audio memory category.
  \return           The new state, or NULL when out of memory.
*/
// 0x8295BA58
#line 12
CSTATE_Base *CSTATE_Base::CreateState(unsigned int allocator)
{
    return new (kMemCategory_Audio, CSTATE_Base::s_StateInfo.stateName, EA::Allocator::MEM_PERM) CSTATE_Base;
}

// 0x82958640
#line 26
CSTATE_Base::CSTATE_Base()
    : m_pNextState(NULL),
      m_pPreviousState(NULL),
      m_pStateMgr(NULL),
      m_InstNum(0),
      m_eStateType(eMM_MAIN),
      m_pHeadSFXCTL(NULL),
      m_pHeadSFXObj(NULL),
      m_NumLoadedSFXObj(0),
      m_NumLoadedSFXCTL(0),
      t_CurTime(0.0f),
      t_DeltaTime(0.0f)
{
}

/**
  \brief Sets the state up: creates the SFX objects the flags select, then the controllers they ask for.
  \param m_SFXFlags  Bit i set: create SFX object i.
*/
// 0x82960580
#line 31
void CSTATE_Base::Setup(int m_SFXFlags)
{
    this->m_SFXFlags = m_SFXFlags;
    m_pAttachment = NULL;
    bIsAttached = false;
    CreateSFXObjs();
    CreateSFXCtrls();
}

// 0x8295BB20
#line 41
CSTATE_Base::~CSTATE_Base()
{
    Destroy();
}

/**
  \brief Clears the mixer input and output blocks of every SFX object and controller and unlinks
         them from their dynamic-mixer I/O.
*/
// 0x829586A8
#line 51
void CSTATE_Base::DisconnectMixMap()
{
    for (SndBase *sfxObj = m_pHeadSFXObj; sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
    {
        int *mixOutputs = sfxObj->GetDMixOutputPtr();
        if (mixOutputs != NULL)
        {
            for (int i = 0; i < STATE_BASE_DMIX_BLOCK_SIZE; ++i)
                mixOutputs[i] = 0;
        }

        int *mixInputs = sfxObj->GetDMixInputPtr();
        if (mixInputs != NULL)
        {
            for (int i = 0; i < STATE_BASE_DMIX_BLOCK_SIZE; ++i)
                mixInputs[i] = 0;
        }

        sfxObj->SetDMixIOPtr(NULL);
    }

    for (SndBase *sfxCtl = m_pHeadSFXCTL; sfxCtl != NULL; sfxCtl = sfxCtl->m_pNextSFX)
    {
        int *mixOutputs = sfxCtl->GetDMixOutputPtr();
        if (mixOutputs != NULL)
        {
            for (int i = 0; i < STATE_BASE_DMIX_BLOCK_SIZE; ++i)
                mixOutputs[i] = 0;
        }

        int *mixInputs = sfxCtl->GetDMixInputPtr();
        if (mixInputs != NULL)
        {
            for (int i = 0; i < STATE_BASE_DMIX_BLOCK_SIZE; ++i)
                mixInputs[i] = 0;
        }

        sfxCtl->SetDMixIOPtr(NULL);
    }
}

/**
  \brief Debug report: prints, for every SFX object and controller, whether its mixer input and
         output blocks are connected.
*/
// 0x82958830
#line 109
void CSTATE_Base::SafeConnectOrphanObjects()
{
    for (SndBase *sfxObj = m_pHeadSFXObj; sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
    {
        int *mixInputs = sfxObj->GetDMixInputPtr();
        if (mixInputs == NULL)
        {
#line 117
            XCORE_PRINT("Audio", "SFXObj %s, ID %x, Has no Dynamic Mixer Input Array Ptr\n", sfxObj->GetTypeName(), sfxObj->GetUniqueID());
        }
        else
        {
#line 121
            XCORE_PRINT("Audio", "SFXObj %s, ID %x, Connected the Dynamic Mixer Input Array Ptr %x\n", sfxObj->GetTypeName(), sfxObj->GetUniqueID(), mixInputs);
        }

        int *mixOutputs = sfxObj->GetDMixOutputPtr();
        if (mixOutputs == NULL)
        {
#line 126
            XCORE_PRINT("Audio", "SFXObj %s, ID %x, Has no Dynamic Mixer Output Array Ptr\n", sfxObj->GetTypeName(), sfxObj->GetUniqueID());
        }
        else
        {
#line 130
            XCORE_PRINT("Audio", "SFXObj %s, ID %x, Connected the Dynamic Mixer Output Array Ptr %x\n", sfxObj->GetTypeName(), sfxObj->GetUniqueID(), mixOutputs);
        }
    }

    for (SndBase *sfxCtl = m_pHeadSFXCTL; sfxCtl != NULL; sfxCtl = sfxCtl->m_pNextSFX)
    {
        int *mixInputs = sfxCtl->GetDMixInputPtr();
        if (mixInputs == NULL)
        {
#line 141
            XCORE_PRINT("Audio", "SFXCTL %s, ID %x, Has no Dynamic Mixer Input Array Ptr\n", sfxCtl->GetTypeName(), sfxCtl->GetUniqueID());
        }
        else
        {
#line 145
            XCORE_PRINT("Audio", "SFXCTL %s, ID %x, Connected the Dynamic Mixer Input Array Ptr %x\n", sfxCtl->GetTypeName(), sfxCtl->GetUniqueID(), mixInputs);
        }

        int *mixOutputs = sfxCtl->GetDMixOutputPtr();
        if (mixOutputs == NULL)
        {
#line 150
            XCORE_PRINT("Audio", "SFXCTL %s, ID %x, Has no Dynamic Mixer Output Array Ptr\n", sfxCtl->GetTypeName(), sfxCtl->GetUniqueID());
        }
        else
        {
#line 154
            XCORE_PRINT("Audio", "SFXCTL %s, ID %x, Connected the Dynamic Mixer Output Array Ptr %x\n", sfxCtl->GetTypeName(), sfxCtl->GetUniqueID(), mixOutputs);
        }
    }
}

/**
  \brief Creates the SFX objects m_SFXFlags selects (bit i: SFX object i).
*/
// 0x8295E850
#line 161
void CSTATE_Base::CreateSFXObjs()
{
    for (int sfxIndex = 0; sfxIndex < 32; ++sfxIndex)
    {
        if (((1 << sfxIndex) & m_SFXFlags) != 0)
            NewSFXObj(sfxIndex);
    }
}

/**
  \brief Creates the SFX controllers a flag set selects, whether or not an SFX object asks for them.
  \param iSFXCtrls  Bit i set: create SFX controller i.
*/
// 0x8295E8B0
#line 172
void CSTATE_Base::ForceCreateSFXCtrls(int iSFXCtrls)
{
    for (int ctlIndex = 0; ctlIndex < 32; ++ctlIndex)
    {
        if (((1 << ctlIndex) & iSFXCtrls) != 0)
            NewSFXCtrl(ctlIndex);
    }
}

/**
  \brief Creates and attaches the controllers every SFX object and every controller asks for
         (GetController until -1), then sorts the controller list by SFX ID.
*/
// 0x8295E910
#line 183
void CSTATE_Base::CreateSFXCtrls()
{
    m_NumLoadedSFXCTL = 0;

    for (SndBase *sfxObj = m_pHeadSFXObj; sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
    {
        for (int i = 0; sfxObj->GetController(i) != -1; ++i)
        {
            SFXCTL *controller = NewSFXCtrl(sfxObj->GetController(i));
            sfxObj->AttachController(controller);
        }
    }

    // Controllers may depend on further controllers; the ones added here are visited by this loop too.
    for (SndBase *sfxCtl = m_pHeadSFXCTL; sfxCtl != NULL; sfxCtl = sfxCtl->m_pNextSFX)
    {
        for (int i = 0; sfxCtl->GetController(i) != -1; ++i)
        {
            SFXCTL *controller = NewSFXCtrl(sfxCtl->GetController(i));
            sfxCtl->AttachController(controller);
        }
    }

    SortSFXCtl();
}

/**
  \brief Re-links the controller list in ascending SFX ID order (a selection sort through a buffer),
         so controllers update before the ones that read them.
*/
// 0x82958BE0
#line 216
void CSTATE_Base::SortSFXCtl()
{
    XCORE_ASSERT(m_NumLoadedSFXCTL < MAX_NUM_SFX_CTLS);

    SndBase *unsorted[MAX_NUM_SFX_CTLS];
    rw::core::stdc::MemFill8(unsorted, 0, sizeof(unsorted));

    SndBase **slot = unsorted;
    for (SndBase *sfxCtl = m_pHeadSFXCTL; sfxCtl != NULL; sfxCtl = sfxCtl->m_pNextSFX)
        *slot++ = sfxCtl;

    SndBase *tail = NULL;
    m_pHeadSFXCTL = NULL;

    for (;;)
    {
        // Find the remaining controller with the lowest SFX ID.
        bool found = false;
        int lowestIndex = 0;
        int lowestID = MAX_NUM_SFX_CTLS;
        for (int i = 0; i < m_NumLoadedSFXCTL; ++i)
        {
            if (unsorted[i] != NULL)
            {
                found = true;
                if (unsorted[i]->GetSFX_ID() < lowestID)
                {
                    lowestID = unsorted[i]->GetSFX_ID();
                    lowestIndex = i;
                }
            }
        }

        if (!found)
            break;

        // Append it to the sorted list.
        if (m_pHeadSFXCTL == NULL)
        {
            tail = unsorted[lowestIndex];
            m_pHeadSFXCTL = tail;
            tail->m_pNextSFX = NULL;
        }
        else
        {
            tail->m_pNextSFX = unsorted[lowestIndex];
            tail = unsorted[lowestIndex];
            tail->m_pNextSFX = NULL;
        }

        unsorted[lowestIndex] = NULL;
    }
}

/**
  \brief Creates SFX object esfxobj through the state manager, sets it up and appends it to the
         object list.
  \param esfxobj  SFX object index.
*/
// 0x8295BB38
#line 274
void CSTATE_Base::NewSFXObj(int esfxobj)
{
    SndBase *sfxObj = m_pStateMgr->CreateSFX(m_InstNum, esfxobj);
    if (sfxObj != NULL)
    {
        sfxObj->SetupSFX(this);
        ++m_NumLoadedSFXObj;

        if (m_pHeadSFXObj == NULL)
        {
            m_pHeadSFXObj = sfxObj;
        }
        else
        {
            SndBase *last = m_pHeadSFXObj;
            while (last->m_pNextSFX != NULL)
                last = last->m_pNextSFX;
            last->m_pNextSFX = sfxObj;
        }
    }
}

/**
  \brief Returns controller esfxctl, creating it through the state manager and appending it to the
         controller list when the state has none yet.
  \param esfxctl  SFX controller index (-1 asserts).
  \return         The controller, or NULL when the manager has none registered under that index.
*/
// 0x8295BC00
#line 304
SFXCTL *CSTATE_Base::NewSFXCtrl(int esfxctl)
{
    SFXCTL *sfxCtl = HasCtrlBeenAdded(esfxctl);
    if (sfxCtl == NULL)
    {
        if (esfxctl == -1)
        {
#line 315
            XCORE_ASSERT(false);
            return NULL;
        }

        sfxCtl = static_cast<SFXCTL *>(m_pStateMgr->CreateSFXCTL(m_InstNum, esfxctl));
        if (sfxCtl == NULL)
        {
#line 323
            XCORE_PRINT("Audio", "SND_ERROR: Could not find SFXCTL ID: %i  for STATE: %i. Have you registered it?\n", esfxctl, m_eStateType);
            return NULL;
        }

        sfxCtl->SetupSFX(this);

        if (m_pHeadSFXCTL == NULL)
        {
            m_pHeadSFXCTL = sfxCtl;
        }
        else
        {
            SndBase *last = m_pHeadSFXCTL;
            while (last->m_pNextSFX != NULL)
                last = last->m_pNextSFX;
            last->m_pNextSFX = sfxCtl;
        }

        ++m_NumLoadedSFXCTL;
    }

    return sfxCtl;
}

/**
  \brief Finds the controller with class index esfxctrl in the controller list.
  \param esfxctrl  SFX controller class index (SndBase::GetObjectIndex).
  \return          The controller, or NULL.
*/
// 0x82958D70
#line 344
SFXCTL *CSTATE_Base::HasCtrlBeenAdded(int esfxctrl)
{
    for (SFXCTL *sfxCtl = static_cast<SFXCTL *>(m_pHeadSFXCTL); sfxCtl != NULL; sfxCtl = static_cast<SFXCTL *>(sfxCtl->m_pNextSFX))
    {
        if (sfxCtl->GetObjectIndex() == esfxctrl)
            return sfxCtl;
    }

    return NULL;
}

// 0x82958E10
#line 358
void CSTATE_Base::LoadData()
{
    for (SndBase *sfxObj = m_pHeadSFXObj; sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
        sfxObj->SetupLoadData();
}

// 0x82958E78
#line 369
void CSTATE_Base::ProcessUpdate()
{
    for (SndBase *sfxObj = m_pHeadSFXObj; sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
        sfxObj->ProcessUpdate();
}

/**
  \brief Advances the state's clock and, while attached, updates the controllers and then the SFX
         objects (parameters, then mixer outputs).
  \param t  Frame time step.
*/
// 0x82958EE0
#line 379
void CSTATE_Base::UpdateParams(float t)
{
    t_DeltaTime = t;
    t_CurTime += t;

    if (bIsAttached)
    {
        for (SndBase *sfxCtl = m_pHeadSFXCTL; sfxCtl != NULL; sfxCtl = sfxCtl->m_pNextSFX)
        {
            sfxCtl->UpdateParams(t);
            sfxCtl->UpdateMixerOutputs();
        }

        for (SndBase *sfxObj = m_pHeadSFXObj; sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
        {
            sfxObj->UpdateParams(t);
            sfxObj->UpdateMixerOutputs();
        }
    }
}

/**
  \brief Deletes every controller and SFX object of the state and empties both lists.
*/
// 0x82958FF8
#line 405
void CSTATE_Base::Destroy()
{
    SndBase *sfxCtl = m_pHeadSFXCTL;
    while (sfxCtl != NULL)
    {
        SndBase *next = sfxCtl->m_pNextSFX;
        delete sfxCtl;
        sfxCtl = next;
    }

    SndBase *sfxObj = m_pHeadSFXObj;
    while (sfxObj != NULL)
    {
        SndBase *next = sfxObj->m_pNextSFX;
        delete sfxObj;
        sfxObj = next;
    }

    m_pHeadSFXCTL = NULL;
    m_pHeadSFXObj = NULL;
    m_NumLoadedSFXObj = 0;
    m_NumLoadedSFXCTL = 0;
}

/**
  \brief Finds the SFX object with an SFX ID.
  \param SFXId  SFX ID (SndBase::GetSFX_ID).
  \return       The object, or NULL.
*/
// 0x829590C8
#line 430
SndBase *CSTATE_Base::GetSFXObject(int SFXId)
{
    for (SndBase *sfxObj = m_pHeadSFXObj; sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
    {
        if (sfxObj->GetSFX_ID() == SFXId)
            return sfxObj;
    }

    return NULL;
}

/**
  \brief Finds the controller with an SFX ID.
  \param SFXId  SFX ID (SndBase::GetSFX_ID).
  \return       The controller, or NULL.
*/
// 0x82959110
#line 441
SndBase *CSTATE_Base::GetSFXCTLObject(int SFXId)
{
    SndBase *sfxCtl;
    for (sfxCtl = m_pHeadSFXCTL; sfxCtl != NULL; sfxCtl = sfxCtl->m_pNextSFX)
    {
        if (sfxCtl->GetSFX_ID() == SFXId)
            break;
    }

    return sfxCtl;
}

/**
  \brief Attaches the state to its game object: initialises the controllers and loads the SFX
         objects' data.
  \param pAttachment  The game object.
*/
// 0x82959150
#line 453
void CSTATE_Base::Attach(void *pAttachment)
{
    m_pAttachment = pAttachment;
    bIsAttached = true;

    for (SndBase *sfxCtl = m_pHeadSFXCTL; sfxCtl != NULL; sfxCtl = sfxCtl->m_pNextSFX)
        sfxCtl->InitSFX();

    LoadData();
}

/**
  \brief Detaches the state from its game object: detaches every SFX object (mixer output switched
         off, inputs cleared) and every controller (inputs cleared).
  \return  Always true.
*/
// 0x829591F0
#line 480
bool CSTATE_Base::Detach()
{
    m_pAttachment = NULL;
    bIsAttached = false;

    for (SndBase *sfxObj = m_pHeadSFXObj; sfxObj != NULL; sfxObj = sfxObj->m_pNextSFX)
    {
        sfxObj->Detach();
        sfxObj->TurnOffMixer();

        int *mixInputs = sfxObj->GetDMixInputPtr();
        if (mixInputs != NULL)
            rw::core::stdc::MemFill8(mixInputs, 0, STATE_BASE_DMIX_BLOCK_SIZE * sizeof(int));
    }

    for (SndBase *sfxCtl = m_pHeadSFXCTL; sfxCtl != NULL; sfxCtl = sfxCtl->m_pNextSFX)
    {
        sfxCtl->Detach();

        int *mixInputs = sfxCtl->GetDMixInputPtr();
        if (mixInputs != NULL)
            rw::core::stdc::MemFill8(mixInputs, 0, STATE_BASE_DMIX_BLOCK_SIZE * sizeof(int));
    }

    return true;
}

} // namespace Audio
} // namespace Sk8
