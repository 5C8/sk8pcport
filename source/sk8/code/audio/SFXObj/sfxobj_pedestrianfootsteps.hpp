// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The pedestrian sound object: a pedestrian's footsteps, cell phone and the whoosh-by of the skater passing close.

#ifndef AUDIO_SFXOBJ_SFXOBJ_PEDESTRIANFOOTSTEPS_HPP
#define AUDIO_SFXOBJ_SFXOBJ_PEDESTRIANFOOTSTEPS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/splicer/spliceobjects.h"
#include "generated/attribsys/classes/aud_whooshby.h"
#include "xcore/impl/memory.h"

namespace Csis {

class C_cellphone;
class C_foot;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Pedestrian;
class SFXCTL;
class SFXCTL_PedestrianPhysics;

/// Sound object of a pedestrian: footsteps from its foot-down state, its cell phone, and a fast,
/// medium or slow whoosh-by splice (tWhooshby, delayed) when the skater passes, tuned from aud_whooshby.
class SFXObj_PedestrianSFX : public SFXObjBase
{
public:
    enum eWhooshBy
    {
        eWhooshBy_Fast = 0,
        eWhooshBy_Medium = 1,
        eWhooshBy_Slow = 2,
        eWhooshBy_NumWhooshes = 3,
    };

    struct tWhooshby
    {
        Splice *mpSplice;
        SFXObj_PedestrianSFX::eWhooshBy whoosh;
        int index;
        bool toBePlayed;
        float delay;

        // 0x8291E3F8
        void Init()
        {
            delay = 0.0f;
            toBePlayed = false;
            mpSplice = NULL;
            index = 0;
            whoosh = eWhooshBy_NumWhooshes;
        }

        // 0x8291E430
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
    Attrib::Gen::aud_whooshby mWhooshAttrib;
    SFXCTL_PedestrianPhysics *mpPhysicsCtrl;
    CSTATE_Pedestrian *mpPedestrianState;
    bool mWasLeftFootDown;
    bool mWasRightFootDown;
    Csis::C_foot *mpFootStepRight;
    Csis::C_foot *mpFootStepLeft;
    float mTimeLeft;
    float mTimeRight;
    SFXObj_PedestrianSFX::tWhooshby mWooshBy;
    bool mPlayedWhoosh;
    Csis::C_cellphone *mpCellPhone;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1560
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_PedestrianSFX::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_PedestrianSFX();

    virtual ~SFXObj_PedestrianSFX();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void Detach();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

private:
    void CheckForFootSteps(float t);

    void ProcessFootSteps();

    SFXObj_PedestrianSFX::eWhooshBy GetWhooshIndex(float value);

    void CheckForWhooshes(float t);

    bool CanPlayWhoosh();

    void WhooshPlayed();

    void WhooshDestroyed();

    void ProcessWooshes();

    virtual void Destroy();

    void CheckForCellPhone();

    void UpdateCellPhone();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_PEDESTRIANFOOTSTEPS_HPP
