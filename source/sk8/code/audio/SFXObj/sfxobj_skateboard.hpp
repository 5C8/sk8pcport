// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The skateboard sound object: rolling (grain players and AEMS patches), pushes, carves, braking, skids, squeaks,
/// rattles, grit and rocks, spider cracks and surface-pattern ducking.

#ifndef AUDIO_SFXOBJ_SFXOBJ_SKATEBOARD_HPP
#define AUDIO_SFXOBJ_SFXOBJ_SKATEBOARD_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "generated/attribsys/classes/aud_aems_rolling.h"
#include "generated/attribsys/classes/aud_cracks.h"
#include "generated/attribsys/classes/aud_flange.h"
#include "generated/attribsys/classes/aud_skateboard.h"
#include "pegasus/collisionsurfacetypes.h"

namespace Attrib {
namespace Types {

struct Matrix;

} // namespace Types
} // namespace Attrib

class AudBoard;
namespace Csis {

class Class_Squeaks;
class Class_rolling;
class Class_wheels_skid;
class Rolling_Rattle_Class;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_3DObjPos;
class SFXCTL_PlayerPhysics;

} // namespace Audio
} // namespace Sk8

namespace rw {
namespace audio {
namespace core {

class Voice;

} // namespace core
} // namespace audio
} // namespace rw

namespace Sk8 {
namespace Audio {

/// The skateboard sound object of a skater: the rolling sound of each wheel pair (two grain players, "load" and
/// "no load", on hard surfaces; an AEMS rolling patch on grass, dirt, metal, ...), with push, carve, foot-brake,
/// manual and g-force changes, plus skids, deck squeaks, rattles, grit and rocks, spider cracks and the ducking of
/// surface patterns.
class SFXObj_SkateBoard : public SFXObjBase
{
public:
    /// The two grain players of a wheel pair.
    enum eGrainType
    {
        eNormal = 0,
        eNoLoad = 1,
        eMaxTypes = 2,
    };

protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Player *mpPlayerState;
    SFXCTL_3DObjPos *mpSFXCTLPlayerPosition;
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    char *pBoardData[35];
    Attrib::Gen::aud_skateboard mSkateboardAttrib[35];
    unsigned __int64 mSurfaceKey;
    eSurfaceTypes mSurfaceType[35];
    Attrib::Gen::aud_aems_rolling mAEMSRollingAttrib;
    Attrib::Gen::aud_flange mFlangeAttrib;
    Attrib::Class *mFlangeClass;
    unsigned __int64 mFlangeKey;
    Utils::PathLine mPushScale;
    Utils::PathLine mPushFrequency;
    float mfLastTurnIntensity;
    float mfTurnIntensity;
    float mfBreakingIntensity;
    Utils::Slope mSlopeFootBreak;
    int mCurrentGrainPlayer;
    AudBoard *mBoardGrainPlayer[2][2];
    rw::audio::core::PlugIn **voicePlugInPtrs[2][2];
    rw::audio::core::Voice *pVoice[2][2];
    Csis::Class_wheels_skid *mpWheelSkid;
    Csis::Class_Squeaks *mpSqueaks;
    bool mPrevSign;
    Csis::Rolling_Rattle_Class *mpRattle;
    Csis::Class_rolling *mpGrit;
    Csis::Class_rolling *mpRocks;
    Csis::Class_rolling *mpRolling[2];
    eRollingType mCurrentRollingType[2];
    bool mbGrainsInitialized[2];
    Csis::Class_rolling *mpSpiderCracks;
    Attrib::Gen::aud_cracks mDefaultCracksAttrib;
    pegasus::tSurfacePatternType mCurrentSurfacePattern;
    Utils::PathLine mPatternScale;
    bool mbDuckingForSurfacePattern;
    float mDuckingTarget;
    float mVolumeDuckerMin;
    float mVolumeDuckerMax;
    int mVolumeDuckerMinTime;
    int mVolumeDuckerMaxTime;
    int mAEMSRollingID[2];
    bool mbIsRolling[2];
    eRollingWheel mFrontLeft;
    bool mbWasInManual;
    Attrib::Gen::aud_skateboard mDefaultRollingAttrib;
    float mGForceBowl;
    float mGForceHill;
    int mAddToAngle;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_SkateBoard::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_SkateBoard();

    virtual ~SFXObj_SkateBoard();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void SetupSFX(CSTATE_Base *StateBase);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    virtual void Detach();

private:
    virtual void Destroy();

    virtual int GetAzimuthFromMixer(int enumval);

    virtual int GetPitchFromMixer(int enumval);

    int GetAngularValue(float value, float max, int lowvalue);

    void LoadDataForSurface(unsigned __int64 key, eSkateBoardSFX Load, eSkateBoardSFX NoLoad);

    void UpdateRolling(float t);

    bool IsWheelSlide();

    void CheckForSkids();

    void UpdateSkids();

    void CheckForSqueaks();

    void UpdateSqueaks();

    void UpdateRattle();

    eRattleSurface GetRattleSurface();

    eSurfaceTypes GetSurfaceType(eRollingWheel wheel);

    const unsigned __int64 GetSurfaceKey(eSurfaceTypes surface, int *pLoad, int *pNoLoad);

    void UpdateSurfaceType();

    ePSMaterial GetPowerSlideSurface();

    float GetTurnIntensity();

    void InitVoices();

    void CreateSkateBoardVoice(int grain, int type);

    void FreeSkateBoardVoice(int grain, int type);

    void UpdateVoices();

    float SmoothData(float current, float target, float maxChange);

    void StartActiveSounds();

    void UpdateActiveSounds();

    void EndActiveSounds();

    float GetMaxRollingSpeed(unsigned int material);

    eRollingType GetRollingType(eSurfaceTypes surfaceType);

    int RollingSurfaceToAEMSIndex(eSurfaceTypes surfaceType);

    void CheckForSpiderCracks();

    void UpdateSpiderCracks();

    int GetAEMSSpeed(int surface);

    void CheckForPatternScaling(float t);

    void UpdatePatternScaling();

    void CalcDuckerValues(float &duckerValue, int &timerValue);

    bool IsInManual();

    eWheelType GetWheelType();

    void UpdateGForce();
};

float GetValueFromSpline(float value, const Attrib::Types::Matrix *curve);

extern const char *gSurfaceTypes[84];

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_SKATEBOARD_HPP
