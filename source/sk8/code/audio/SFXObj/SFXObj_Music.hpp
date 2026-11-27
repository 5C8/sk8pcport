// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXObj_Music: the sound object of the music system (volumes, low-pass filters,
/// azimuth, twist and distance of the music from the listener).

#ifndef AUDIO_SFXOBJ_SFXOBJ_MUSIC_HPP
#define AUDIO_SFXOBJ_SFXOBJ_MUSIC_HPP

#if defined _MSC_VER
    #pragma once
#endif
#include "sfxobjbase.hpp"
#include "audio/music/musictasks.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Audio {
class SFXCTL;
class SFXCTL_MusicPos;
/// The music's sound object: per music volume type a volume and low-pass filter, and where the music
/// plays from (its position controller). The inline members sit on the lines the binary's asserts name.
class SFXObj_Music : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    int mVol[10]; int mAzi; int mTwist; int mDist; int mLPF[10]; SFXCTL_MusicPos *mpMusicPosition; bool mbWasInInnerSphere;
public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    static SndBase::TypeInfo *GetStaticTypeInfo() { return &SFXObj_Music::s_TypeInfo; }    // 0x828BDAE0
    static SndBase *CreateObject(unsigned int allocator);
    SFXObj_Music();
    virtual ~SFXObj_Music();
    virtual int GetController(int Index);
    virtual void AttachController(SFXCTL *psfxctl);
    virtual void InitSFX();
    virtual void UpdateParams(float t);
    virtual void ProcessUpdate();

    // 0x828BDAF0: GetVol; 0x828BDB70: GetAzim; 0x828BDB80: GetTwist; 0x828BDB90: GetLPF

    /// The volume, azimuth, distance, twist and low-pass filter the music plays with.
    int GetVol(eMusicVolType type) { XCORE_ASSERT(type < eMusicVolType_Max); return mVol[type]; }
    int GetAzim() { return mAzi; }
    int GetDist();
    int GetTwist() { return mTwist; }
    int GetLPF(eMusicVolType type) { XCORE_ASSERT(type < eMusicVolType_Max); return mLPF[type]; }

    virtual void AssignDirectionVector(const rw::math::vpu::Vector3 *pV3ObjDir);

    virtual void AssignPositionVector(rw::math::vpu::Vector3 *pV3ObjDir);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_MUSIC_HPP
