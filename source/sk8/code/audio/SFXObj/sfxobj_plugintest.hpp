// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The plug-in test sound object: a debug voice chain that tests the audio core filter, reverb and delay plug-ins.

#ifndef AUDIO_SFXOBJ_SFXOBJ_PLUGINTEST_HPP
#define AUDIO_SFXOBJ_SFXOBJ_PLUGINTEST_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxobjbase.hpp"
#include "generated/attribsys/classes/aud_plugintest.h"

namespace Sk8 {
namespace Audio {

class SFXCTL;

} // namespace Audio
} // namespace Sk8

namespace rw {
namespace audio {
namespace core {

class PlugIn;
class StreamPool;
class Voice;

} // namespace core
} // namespace audio
} // namespace rw

namespace Sk8 {
namespace Audio {

/// Debug sound object: while aud_plugintest start_test is set, plays the test sound through a voice of every
/// tested plug-in (with sends to a test reverb and a delay voice) tuned from the aud_plugintest attributes.
class SFXObj_PlugInTest : public SFXObjBase
{
protected:
    static SndBase::TypeInfo s_TypeInfo;
private:
    Attrib::Gen::aud_plugintest mPlugInTestAttrib;
    int mbInit;
    char *mpTestData;
    rw::audio::core::PlugIn **testVoicePlugInPtrs;
    rw::audio::core::Voice *pTestVoice;
    rw::audio::core::PlugIn **reverbVoicePlugInPtrs;
    rw::audio::core::Voice *pReverbVoice;
    rw::audio::core::PlugIn **delayVoicePlugInPtrs;
    rw::audio::core::Voice *pDelayVoice;
    rw::audio::core::StreamPool *mpStreamPool;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXObj_PlugInTest::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXObj_PlugInTest();

    virtual ~SFXObj_PlugInTest();

    virtual int GetController(int Index);

    virtual void AttachController(SFXCTL *psfxctl);

    virtual void InitSFX();

    virtual void UpdateParams(float t);

private:
    void CreateVoice();

    void PlayTestSample();

    void ReleaseVoice();

    void UpdateTestSample();
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXOBJ_SFXOBJ_PLUGINTEST_HPP
