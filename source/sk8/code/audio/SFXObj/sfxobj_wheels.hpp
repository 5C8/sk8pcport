// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The free-spinning wheels sound object of the player's board.

#ifndef AUDIO_SFXOBJ_SFXOBJ_WHEELS_HPP
#define AUDIO_SFXOBJ_SFXOBJ_WHEELS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "generated/attribsys/classes/aud_wheels.h"

class AudBoard;
namespace Sk8 {
namespace Audio {

class CSTATE_Base;
class CSTATE_Player;
class SFXCTL;
class SFXCTL_PlayerPhysics;

} // namespace Audio
} // namespace Sk8

namespace rw {
namespace audio {
namespace core {

class PlugIn;
class Voice;

} // namespace core
} // namespace audio
} // namespace rw

namespace Sk8 {
namespace Audio {

/// Sound object of the board's free-spinning wheels in the air and in manuals: AudBoard grain players
/// on one rwaudiocore voice (notch, high shelf, sends, panner).
class SFXObj_Wheels : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    CSTATE_Player *mpPlayerState;
    SFXCTL_PlayerPhysics *mpPhysicsCtrl;
    char *mpAirWheelsData;
    char *mpManualWheelsData;
    Attrib::Gen::aud_wheels mWheelsAttrib;
    AudBoard *mpAirWheelsGrainPlayer;
    AudBoard *mpManualWheelsGrainPlayer;
    bool mbPlayingAirWheels;
    float mAirWheelsIntensity;
    float mAirWheelsDuration;
    bool mbPlayingManualWheels;
    float mManualWheelsIntensity;
    float mManualWheelsDuration;
    rw::audio::core::PlugIn **voicePlugInPtrs;
    rw::audio::core::Voice *pWheelsVoice;
    bool mbPlayData1;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1470
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Wheels::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Wheels();

    virtual ~SFXObj_Wheels();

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

    void ProcessAir();

    void ProcessManual();

    void ProcessWheels(bool play, char *pData, char *pData2, bool &playing, float &intensity, float &duration, AudBoard *&grainPlayer);

    void CreateWheelsVoice();

    void FreeWheelsVoice();

    void UpdateVoices();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_WHEELS_HPP
