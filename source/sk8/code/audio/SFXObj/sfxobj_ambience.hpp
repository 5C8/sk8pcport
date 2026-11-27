// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The world ambience sound object: streams and crossfades the ambience loop of the area the player is in.

#ifndef AUDIO_SFXOBJ_SFXOBJ_AMBIENCE_HPP
#define AUDIO_SFXOBJ_SFXOBJ_AMBIENCE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "audio/music/musictasks.h"

namespace Csis {

class C_main_ambience_crossfade;

} // namespace Csis

namespace Sk8 {
namespace Audio {

class SFXCTL;

} // namespace Audio
} // namespace Sk8

namespace rw {
namespace audio {
namespace core {

class StreamPool;
class Voice;

} // namespace core
} // namespace audio
} // namespace rw

namespace Sk8 {
namespace Audio {

/// Sound object that plays the ambience stream of the current area and crossfades between ambiences.
class SFXObj_Ambience : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    rw::audio::core::StreamPool *mpAmbienceStreamPool;
    char *mpResidentData;
    int mNumAmbiences;
    AmbienceInfo *mpAmbienceInfo;
    unsigned __int64 mAmbienceKey;
    rw::audio::core::PlugIn **ambiencePlugInPtrs;
    rw::audio::core::Voice *pAmbience;
    eAmbienceState mAmbienceState;
    float mFadeOutTime;
    float mFadeInTime;
    Csis::C_main_ambience_crossfade *mpCrossFade;
    int mCurrentAmbience;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x828C1520
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Ambience::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Ambience();

    virtual ~SFXObj_Ambience();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

private:
    void PlayAmbience(int id);

    void StopAmbience();

    void LoadResidentData();

    void PurgeResidentData();

    unsigned __int64 GetAmbienceKey();

    void ChangeAmbience(unsigned __int64 t, float);

    void UpdateAmbience(float t);

    AmbienceInfo *GetAmbienceInfo(int id);
};

extern const char *pAmbienceNames[27];

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_AMBIENCE_HPP
