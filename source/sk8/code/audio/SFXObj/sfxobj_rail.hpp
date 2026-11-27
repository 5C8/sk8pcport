// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The grind (rail) sound object of the player.

#ifndef AUDIO_SFXOBJ_SFXOBJ_RAIL_HPP
#define AUDIO_SFXOBJ_SFXOBJ_RAIL_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "generated/attribsys/classes/aud_flange.h"
#include "generated/attribsys/classes/aud_rails.h"
#include "physics/physdata.h"

namespace Csis {

class Class_grind;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_PlayerPhysics;

// Defined in audio/music/musictasks.h, whose include chain is far heavier than this header: declared
// ahead (MSVC forward-declared enum) for GetSurfaceType.
enum eGrindMaterial : int;

/// Sound object of the player's grinds: the Csis grind sound(s) while the board grinds a rail, ledge
/// or coping, by grind type and grind material.
class SFXObj_Rail : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Player *mpPlayerState;
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    Csis::Class_grind *mpRailSound[2];
    Attrib::Gen::aud_rails mRailsAttrib;
    Attrib::Gen::aud_flange mFlangeAttrib;
    Attrib::Class *mFlangeClass;
    unsigned __int64 mFlangeKey;
    Sk8::Physics::eGrindType mCurrentGrindType;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1480
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Rail::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Rail();

    virtual ~SFXObj_Rail();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

private:
    virtual int GetAzimuthFromMixer(int enumval);

    virtual int GetPitchFromMixer(int enumval);

    virtual void Destroy();

    float GetRailVolumeMultiplier(int surface, int parts);

    int GetSweetenerVolume(int surface, int parts);

    int GetEnterVolume(int surface, int parts);

    int GetExitVolume(int surface, int parts);

    eGrindMaterial GetSurfaceType(Sk8::Physics::eGrindType grindType);

    int CalcPartsFromType(Sk8::Physics::eGrindType type);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_RAIL_HPP
