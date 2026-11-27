// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The cracks sound object: the clacks of the skateboard wheels rolling over pavement cracks and seams.

#ifndef AUDIO_SFXOBJ_SFXOBJ_CRACKS_HPP
#define AUDIO_SFXOBJ_SFXOBJ_CRACKS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/music/musictasks.h"
#include "generated/attribsys/classes/aud_cracks.h"
#include "physics/physdata.h"

namespace Csis {

class Class_Seams;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_PlayerPhysics;

} // namespace Audio
} // namespace Sk8

class Splice;

namespace Sk8 {
namespace Audio {

/// Sound object of the pavement cracks: tracks each wheel over the surface pattern (X and Z slat
/// directions) and plays a seam splice when one crosses a crack, tuned from the aud_cracks attributes.
class SFXObj_Cracks : public SFXObjBase
{
public:
    enum eDirection
    {
        eDirection_X = 0,
        eDirection_Z = 1,
        eDirection_MaxDirections = 2,
    };

protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Player *mpPlayerState;
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    Attrib::Gen::aud_cracks mCracksAttrib;
    Attrib::Gen::aud_cracks mDefaultCracksAttrib;
    Csis::Class_Seams *mpSeam[4];
    bool mSeamFlipper[4];
    int mLastCrackInDirection[2][4];
    float mDistanceSinceLastSlat[2];
    eAudioMaterialTypes mPreviousWheelMaterial[4];
    bool mbValidPreviousData;
    int mCurrentTick;
    int mSeamTick[4];
    int mLastTurn;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C14C0
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Cracks::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Cracks();

    virtual ~SFXObj_Cracks();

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

    void ProcessWheels(SFXObj_Cracks::eDirection direction);

    rw::math::vpu::Vector3 GetRotatedWheelPos(rw::math::vpu::Vector3 pos, int angle);

    bool InContactWithCrack(Sk8::Physics::eWheelIndex wheel, SFXObj_Cracks::eDirection direction);

    void PlaySeam(Sk8::Physics::eWheelIndex wheel, bool bAngle, bool bTransition);

    void UpdateSplice(Splice *pSplice);

    int GetCrackSurface(Sk8::Physics::eWheelIndex wheel, bool bTransition);

    int GetWheelType();

    bool CheckForSurfaceChanges();

    void PrintPattern(pegasus::tSurfacePatternType pattern);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_CRACKS_HPP
