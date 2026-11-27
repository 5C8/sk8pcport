// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SndBase: base class of the audio sound objects and controllers.

#ifndef AUDIO_SNDBASE_HPP
#define AUDIO_SNDBASE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "nicotine/dmixio.hpp"
#include "audio/States/state_base.hpp"
namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class SFXCTL;

/// Dynamic-mixer block constants used by the inline SndBase members.
enum
{
    kDMixOutputOnIndex = 15,    ///< output block word that switches the mixer output on (1) or off (0), as DMixIO::TurnOnMixOutput/TurnOffMixOutput set it
    kDMixInputMax = 0x7FFF      ///< largest mixer input value (the mixer works on 15-bit values)
};

/// Base class of the audio sound objects (SFX objects) and their controllers (SFXCTL): run-time
/// type info, a link in the owner's object list, the dynamic-mixer I/O block (Nicotine::DMixIO) the
/// object drives, the audio state it belongs to and a packed object ID.
class SndBase
{
public:
    /// Run-time type record of a SndBase class: packed type ID (bits 4-15 class index, bits 24-27
    /// allocator index), name, base class record and factory function.
    struct TypeInfo
    {
        int ObjectID;
        const char *typeName;
        SndBase::TypeInfo *baseTypeInfo;
        SndBase *(*createObject)(unsigned int);

        // 0x82956F38
        SndBase *CreateObject(unsigned int allocator)
        {
            if (createObject == NULL)
                return NULL;
            // The factory gets the allocator index of the type's own ID; the parameter is not used.
            return createObject((ObjectID >> 24) & 0xF);
        }
    };

    SndBase *m_pNextSFX;
private:   friend class AudioSystem;   // AudioSystem::ConnectDMixIO sets m_pDMixIO (same line: keeps the line numbers)
    bool m_bIsEnabled;
    Nicotine::DMixIO *m_pDMixIO;
public:
    static float m_fRunningTime;
    static float m_fDeltaTime;
protected:
    static SndBase::TypeInfo s_TypeInfo;
    CSTATE_Base *m_pStateBase;
    unsigned short m_refCount;
    unsigned short m_allocatorIndex;
    int objectID;

public:
    SndBase();

    virtual ~SndBase();

    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo();

    // 0x82956EF0
    int GetObjectIndex()
    {
        return (GetTypeInfo()->ObjectID >> 4) & 0xFFF;
    }

    // 0x82956EE0
    void SetObjectID(int id)
    {
        objectID = id;
    }

    int GetInstanceID();

    int GetGroupID();

    // 0x829055D0
    int GetSFX_ID()
    {
        return (objectID >> 4) & 0x7F;
    }

    // 0x82956ED0
    int GetUniqueID()
    {
        return objectID;
    }

    bool IsOfExactType(const SndBase::TypeInfo *typeInfo) const;

    bool IsOfType(const SndBase::TypeInfo *typeInfo) const;

    // 0x828C1A80
    virtual int GetController(int Index)
    {
        return -1;
    }

    // 0x828C1A90
    virtual void AttachController(SFXCTL *psfxctl)
    {
    }

    virtual void SetupSFX(CSTATE_Base *StateBase);

    // 0x828C1A98
    virtual void SetupLoadData()
    {
        InitSFX();
    }

    // 0x828C1AB0
    virtual void InitSFX()
    {
        // Switch the mixer output on (what DMixIO::TurnOnMixOutput does).
        if (m_pDMixIO != NULL)
        {
            int *mixOutputs = m_pDMixIO->GetDMixOutputPtr();
            if (mixOutputs != NULL)
                mixOutputs[kDMixOutputOnIndex] = 1;
        }
    }

    // 0x828C1AE0
    virtual void Destroy()
    {
    }

    // 0x828C1AE8
    virtual void UpdateParams(float t)
    {
    }

    // 0x828C1AF0
    virtual void ProcessUpdate()
    {
    }

    // 0x82956E50
    void TurnOffMixer()
    {
        // Switch the mixer output off (what DMixIO::TurnOffMixOutput does).
        if (m_pDMixIO != NULL)
        {
            int *mixOutputs = m_pDMixIO->GetDMixOutputPtr();
            if (mixOutputs != NULL)
                mixOutputs[kDMixOutputOnIndex] = 0;
        }
    }

    // 0x828C1AF8
    virtual void Detach()
    {
    }

    // 0x828C1B00
    virtual void UpdateMixerOutputs()
    {
    }

    bool IsEnabled();

    void Enable();

    void Disable();

    // 0x82905518
    void Set3DMix_Input(int index, int value)
    {
        if (m_pDMixIO != NULL)
            m_pDMixIO->SetDMixInput(index, value);
    }

    // 0x82905548
    void SetDMIX_Input(int index, int value)
    {
        if (value < 0)
            value = 0;
        else if (value > kDMixInputMax)
            value = kDMixInputMax;

        if (m_pDMixIO != NULL)
            m_pDMixIO->SetDMixInput(index, value);
    }

    // 0x82905598
    int GetDMIX_InputValue(int index)
    {
        if (m_pDMixIO != NULL)
            return m_pDMixIO->GetDMixInput(index);
        return 0;
    }

    // 0x82956E80
    int *GetDMixInputPtr()
    {
        if (m_pDMixIO != NULL)
            return m_pDMixIO->GetDMixInputPtr();
        return NULL;
    }

    // 0x82956EA8
    int *GetDMixOutputPtr()
    {
        if (m_pDMixIO != NULL)
            return m_pDMixIO->GetDMixOutputPtr();
        return NULL;
    }

    int *GetInputBlockPtr();

    void SetDMixIOPtr(Nicotine::DMixIO *pdmio);

    int GetDMixOutput(int idx, Nicotine::DMixIO::DMX_PRESET_TYPE etype);

    bool IsMixInConnected();

    bool IsMixOutConnected();

    // 0x828B8158
    void SetStateBase(CSTATE_Base *StateBase)
    {
        m_pStateBase = StateBase;
    }

    // 0x82905508
    CSTATE_Base *GetStateBase()
    {
        return m_pStateBase;
    }

    void DebugPrintOrphanObjects();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SNDBASE_HPP
