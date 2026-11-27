// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The clothing foley sound object of the player: cloth flapping, falls, push-up/push-down and body slides.

#ifndef AUDIO_SFXOBJ_SFXOBJ_CLOTHING_HPP
#define AUDIO_SFXOBJ_SFXOBJ_CLOTHING_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/sk8_aems_foley.h"
#include "generated/attribsys/classes/aud_clothing.h"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_PlayerPhysics;

// Defined in audio/music/musictasks.h, whose include chain is far heavier than this header: declared
// ahead (MSVC forward-declared enum) for GetBodySlideInfo.
enum eFootStepSurface : int;

/// Sound object of the player's clothing foley: flapping in the air, falls on wipe-outs, push-up and
/// push-down while pushing, the leg foley and body slides along the ground.

class SFXObj_Clothing : public SFXObjBase
{
public:
    /// One body slide sound in progress and how long it has been playing.
    struct tBodySlide
    {
        Csis::C_body_slide *mpBodySlide;
        int duration;

        // 0x8291ED20
        void Init()
        {
            mpBodySlide = NULL;
            duration = 0;
        }

        // 0x82928198
        void SafeDestroy()
        {
            if (mpBodySlide != NULL)
            {
                delete mpBodySlide;
                mpBodySlide = NULL;
                duration = 0;
            }
        }
    };

protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Player *mpPlayerState;
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    Csis::C_cloth_flapping *mpFlapping;
    Csis::C_cloth_falls *mpClothFalls;
    bool mbWasWipingOut;
    Csis::C_cloth_push_up *mpPushUp;
    bool mbWasGenerallyPushing;
    Csis::C_cloth_Push_down *mpPushDown;
    Attrib::Gen::aud_clothing mClothingAttrib;
    SFXObj_Clothing::tBodySlide mTheBodySlide;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C14E0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Clothing::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Clothing();

    virtual ~SFXObj_Clothing();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void Detach();

    virtual void Destroy();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

private:
    virtual int GetAzimuthFromMixer(int enumval);

    virtual int GetPitchFromMixer(int enumval);

    void HandleFlapping();

    void HandleFalls();

    void HandleLegFoley();

    void CheckForBodySlides();

    void UpdateBodySlides();

    void UpdateFalls();

    void UpdateFlapping();

    void UpdateLegFoley();

    void GetBodySlideInfo(eFootStepSurface &material, int &speed, bool &incollision);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_CLOTHING_HPP
