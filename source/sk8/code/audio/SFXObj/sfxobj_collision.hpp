// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Collision: the sound object that plays a collision (impact) sound.

#ifndef AUDIO_SFXOBJ_SFXOBJ_COLLISION_HPP
#define AUDIO_SFXOBJ_SFXOBJ_COLLISION_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Collision;
class SFXCTL;
class SFXCTL_3DColPos;
struct tCollisionInfo;

} // namespace Audio
} // namespace Sk8

class Splice;

namespace Sk8 {
namespace Audio {

/// Plays one collision: two spliced impact samples whose volume and pitch come from the collision
/// state, positioned by its 3D collision position controller.
class SFXObj_Collision : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    SFXCTL_3DColPos *mpSFXCTLPosition;
    CSTATE_Collision *mpCollisionState;
    tCollisionInfo *mpCollisionInfo;
    Splice *mpSplice1;
    Splice *mpSplice2;
    int mVol1;
    int mVol2;
    int mPitch1;
    int mPitch2;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1510
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Collision::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Collision();

    virtual ~SFXObj_Collision();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

private:
    virtual void Destroy();

    void StartCollision();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_COLLISION_HPP
