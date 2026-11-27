// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The pass-by whoosh sound object of a traffic car.

#ifndef AUDIO_SFXOBJ_SFXOBJ_TRAFFICWOOSH_HPP
#define AUDIO_SFXOBJ_SFXOBJ_TRAFFICWOOSH_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/splicer/spliceobjects.h"
#include "generated/attribsys/classes/aud_whooshby.h"
#include "xcore/impl/memory.h"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_TrafficCar;
class SFXCTL;
class SFXCTL_3DTrafficCarPos;
class SFXCTL_TrafficCarPhysics;

/// Sound object of the whoosh a traffic car makes passing the local skater (a whoosh splice by the
/// relative speed).
class SFXObj_TrafficWoosh : public SFXObjBase
{
public:
    /// Whoosh speeds (index into the aud_whooshby car arrays).
    enum eWhooshBy
    {
        eWhooshBy_Fast = 0,
        eWhooshBy_Medium = 1,
        eWhooshBy_Slow = 2,
        eWhooshBy_NumWhooshes = 3,
    };

    /// The whoosh in progress: its splice, speed, splice index, remaining delay and whether it waits
    /// for the delay to run out.
    struct tWhooshby
    {
        Splice *mpSplice;
        SFXObj_TrafficWoosh::eWhooshBy whoosh;
        int index;
        float delay;
        bool toBePlayed;

        // 0x8291E070
        void Init()
        {
            delay = 0.0f;
            toBePlayed = false;
            index = 0;
            mpSplice = NULL;
            whoosh = eWhooshBy_NumWhooshes;
        }

        // 0x8291E0A8
        void SafeDestroy()
        {
            if (mpSplice != NULL)
            {
                delete mpSplice;
                mpSplice = NULL;
            }
        }
    };

protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_TrafficCarPhysics *mpTrafficCarPhysicsCtrl;
    SFXCTL_3DTrafficCarPos *mpSFXCTLTrafficCarPos;
    CSTATE_TrafficCar *mpVehicleState;
    Attrib::Gen::aud_whooshby mWhooshAttrib;
    SFXObj_TrafficWoosh::tWhooshby mWooshBy;
    bool mPlayedWhoosh;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1550
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_TrafficWoosh::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_TrafficWoosh();

    virtual ~SFXObj_TrafficWoosh();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

private:
    virtual void Destroy();

    bool CanPlayWhoosh();

    void WhooshPlayed();

    void WhooshDestroyed();

    void UpdateWhooshes();

    SFXObj_TrafficWoosh::eWhooshBy GetWhooshIndex(float value);

    void CheckForWhooshes(float t);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_TRAFFICWOOSH_HPP
