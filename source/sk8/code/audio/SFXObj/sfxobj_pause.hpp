// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The pause sound object: game audio while the game is paused.

#ifndef AUDIO_SFXOBJ_SFXOBJ_PAUSE_HPP
#define AUDIO_SFXOBJ_SFXOBJ_PAUSE_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"

namespace Sk8 {
namespace Audio {

class SFXCTL;

/// Sound object of the pause state: mutes and restores game audio around pauses and film replays.
class SFXObj_Pause : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    bool mbIgnoreFirstOther;
    bool mFilmReplayFinished;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_Pause::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_Pause();

    virtual ~SFXObj_Pause();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

    virtual void ProcessUpdate();

    void FilmReplayFinished();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_PAUSE_HPP
