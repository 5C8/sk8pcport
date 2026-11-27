// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The flip trick sound object of the local skater.

#ifndef AUDIO_SFXOBJ_SFXOBJ_TRICKS_HPP
#define AUDIO_SFXOBJ_SFXOBJ_TRICKS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "generated/attribsys/classes/aud_flange.h"
#include "generated/attribsys/classes/aud_tricks.h"

namespace Csis {

class C_pc_foley;
class Class_Flips;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_PlayerPhysics;

/// Sound object of the local skater's flip tricks: the board flip sound (by the deck's angular speed)
/// and the trick's clothing foley.
class SFXObj_Tricks : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Player *mpPlayerState;
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    Attrib::Gen::aud_tricks mTricksAttrib;
    Attrib::Gen::aud_flange mFlangeAttrib;
    Attrib::Class *mFlangeClass;
    unsigned __int64 mFlangeKey;
    Csis::Class_Flips *mpBoardFlip;
    Csis::C_pc_foley *mpPCTricksFoley;
    int mCurTrick;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C14D0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Tricks::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Tricks();

    virtual ~SFXObj_Tricks();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

    static int GetAngularValue(float value, float max, int lowvalue);

private:
    virtual int GetAzimuthFromMixer(int enumval);

    virtual int GetPitchFromMixer(int enumval);

    virtual void Destroy();

    void CheckForBoardFlips();

    void CheckForTricks(float t);

    void UpdateBoardFlips();

    void UpdateTricks();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_TRICKS_HPP
