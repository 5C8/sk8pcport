// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_plugintest: generated accessors for the "aud_plugintest" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_PLUGINTEST_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_PLUGINTEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Settings of the audio plug-in test (Sk8::Audio::SFXObj_PlugInTest): the test sound and the
/// parameters of each DSP plug-in it tries (band-pass, high-pass, low-pass and shelf filters,
/// peaking EQ, delay, gain, limiter, resampler, reverb), start_test to start it; all its attributes
/// but test_sound_sns are layout attributes.
class aud_plugintest : private Attrib::Instance
{
    typedef float TypeOf_bandpassfir64_setbandwidth;
    typedef float TypeOf_bandpassfir64_setfrequency;
    typedef float TypeOf_bandpasslir2_setbandwidth;
    typedef float TypeOf_bandpasslir2_setfrequency;
    typedef float TypeOf_delay_setdelaytime;
    typedef float TypeOf_delay_setfeedback;
    typedef float TypeOf_delay_wetlevel;
    typedef float TypeOf_gain_setgain;
    typedef float TypeOf_highpassfir64_setfrequency;
    typedef float TypeOf_highpasslir2_setfrequency;
    typedef float TypeOf_highshelflir2_setfrequency;
    typedef float TypeOf_highshelflir2_setgain;
    typedef float TypeOf_limiter_setreleasetime;
    typedef float TypeOf_limiter_setthreshold;
    typedef float TypeOf_lowpassfir64_setfrequency;
    typedef float TypeOf_lowpasslir2_setfrequency;
    typedef float TypeOf_lowshelflir2_setfrequency;
    typedef float TypeOf_lowshelflir2_setgain;
    typedef float TypeOf_peakinglir2_setfrequency;
    typedef float TypeOf_peakinglir2_setgain;
    typedef float TypeOf_peakinglir2_setq;
    typedef float TypeOf_resample_setpitch;
    typedef float TypeOf_reverb_setbrightness;
    typedef float TypeOf_reverb_setreverbtime;
    typedef float TypeOf_reverb_setspacesize;
    typedef float TypeOf_reverb_wetlevel;
    typedef bool TypeOf_start_test;
    typedef const char *TypeOf_test_sound;
    typedef const char *TypeOf_test_sound_sns;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        const char *test_sound;
        float highshelflir2_setfrequency;
        float bandpassfir64_setbandwidth;
        float gain_setgain;
        float peakinglir2_setq;
        float bandpassfir64_setfrequency;
        float resample_setpitch;
        float lowpasslir2_setfrequency;
        float peakinglir2_setgain;
        float bandpasslir2_setfrequency;
        float lowshelflir2_setfrequency;
        float delay_wetlevel;
        float limiter_setthreshold;
        float lowpassfir64_setfrequency;
        float highpassfir64_setfrequency;
        float bandpasslir2_setbandwidth;
        bool start_test;
        float lowshelflir2_setgain;
        float reverb_setbrightness;
        float limiter_setreleasetime;
        float delay_setdelaytime;
        float reverb_setspacesize;
        float peakinglir2_setfrequency;
        float reverb_wetlevel;
        float highpasslir2_setfrequency;
        float reverb_setreverbtime;
        float highshelflir2_setgain;
        float delay_setfeedback;
    };

    // 0x8291A010
    static unsigned __int64 ClassKey()
    {
        return 0xA40614618A2BDC31ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_plugintest(unsigned __int64, unsigned int);

    aud_plugintest(const Attrib::RefSpec &, unsigned int);

    aud_plugintest(const Attrib::Instance &);

    // 0x82919FA0
    aud_plugintest(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x8291A000
    ~aud_plugintest()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82927128
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x8291A008
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_plugintest &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_plugintest &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_plugintest &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    // 0x8291A030
    const float &bandpassfir64_setbandwidth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->bandpassfir64_setbandwidth;
    }

    bool bandpassfir64_setbandwidth(float &) const;

    bool bandpassfir64_setbandwidth(Attrib::TAttrib<float> &) const;

    bool Set_bandpassfir64_setbandwidth(const float &);

    // 0x8291A040
    const float &bandpassfir64_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->bandpassfir64_setfrequency;
    }

    bool bandpassfir64_setfrequency(float &) const;

    bool bandpassfir64_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_bandpassfir64_setfrequency(const float &);

    // 0x8291A050
    const float &bandpasslir2_setbandwidth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->bandpasslir2_setbandwidth;
    }

    bool bandpasslir2_setbandwidth(float &) const;

    bool bandpasslir2_setbandwidth(Attrib::TAttrib<float> &) const;

    bool Set_bandpasslir2_setbandwidth(const float &);

    // 0x8291A060
    const float &bandpasslir2_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->bandpasslir2_setfrequency;
    }

    bool bandpasslir2_setfrequency(float &) const;

    bool bandpasslir2_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_bandpasslir2_setfrequency(const float &);

    // 0x8291A070
    const float &delay_setdelaytime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->delay_setdelaytime;
    }

    bool delay_setdelaytime(float &) const;

    bool delay_setdelaytime(Attrib::TAttrib<float> &) const;

    bool Set_delay_setdelaytime(const float &);

    // 0x8291A080
    const float &delay_setfeedback() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->delay_setfeedback;
    }

    bool delay_setfeedback(float &) const;

    bool delay_setfeedback(Attrib::TAttrib<float> &) const;

    bool Set_delay_setfeedback(const float &);

    // 0x8291A090
    const float &delay_wetlevel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->delay_wetlevel;
    }

    bool delay_wetlevel(float &) const;

    bool delay_wetlevel(Attrib::TAttrib<float> &) const;

    bool Set_delay_wetlevel(const float &);

    // 0x8291A0A0
    const float &gain_setgain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->gain_setgain;
    }

    bool gain_setgain(float &) const;

    bool gain_setgain(Attrib::TAttrib<float> &) const;

    bool Set_gain_setgain(const float &);

    // 0x8291A0B0
    const float &highpassfir64_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->highpassfir64_setfrequency;
    }

    bool highpassfir64_setfrequency(float &) const;

    bool highpassfir64_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_highpassfir64_setfrequency(const float &);

    // 0x8291A0C0
    const float &highpasslir2_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->highpasslir2_setfrequency;
    }

    bool highpasslir2_setfrequency(float &) const;

    bool highpasslir2_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_highpasslir2_setfrequency(const float &);

    // 0x8291A0D0
    const float &highshelflir2_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->highshelflir2_setfrequency;
    }

    bool highshelflir2_setfrequency(float &) const;

    bool highshelflir2_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_highshelflir2_setfrequency(const float &);

    // 0x8291A0E0
    const float &highshelflir2_setgain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->highshelflir2_setgain;
    }

    bool highshelflir2_setgain(float &) const;

    bool highshelflir2_setgain(Attrib::TAttrib<float> &) const;

    bool Set_highshelflir2_setgain(const float &);

    // 0x8291A0F0
    const float &limiter_setreleasetime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->limiter_setreleasetime;
    }

    bool limiter_setreleasetime(float &) const;

    bool limiter_setreleasetime(Attrib::TAttrib<float> &) const;

    bool Set_limiter_setreleasetime(const float &);

    // 0x8291A100
    const float &limiter_setthreshold() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->limiter_setthreshold;
    }

    bool limiter_setthreshold(float &) const;

    bool limiter_setthreshold(Attrib::TAttrib<float> &) const;

    bool Set_limiter_setthreshold(const float &);

    // 0x8291A110
    const float &lowpassfir64_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->lowpassfir64_setfrequency;
    }

    bool lowpassfir64_setfrequency(float &) const;

    bool lowpassfir64_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_lowpassfir64_setfrequency(const float &);

    // 0x8291A120
    const float &lowpasslir2_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->lowpasslir2_setfrequency;
    }

    bool lowpasslir2_setfrequency(float &) const;

    bool lowpasslir2_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_lowpasslir2_setfrequency(const float &);

    // 0x8291A130
    const float &lowshelflir2_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->lowshelflir2_setfrequency;
    }

    bool lowshelflir2_setfrequency(float &) const;

    bool lowshelflir2_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_lowshelflir2_setfrequency(const float &);

    // 0x8291A140
    const float &lowshelflir2_setgain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->lowshelflir2_setgain;
    }

    bool lowshelflir2_setgain(float &) const;

    bool lowshelflir2_setgain(Attrib::TAttrib<float> &) const;

    bool Set_lowshelflir2_setgain(const float &);

    // 0x8291A150
    const float &peakinglir2_setfrequency() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->peakinglir2_setfrequency;
    }

    bool peakinglir2_setfrequency(float &) const;

    bool peakinglir2_setfrequency(Attrib::TAttrib<float> &) const;

    bool Set_peakinglir2_setfrequency(const float &);

    // 0x8291A160
    const float &peakinglir2_setgain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->peakinglir2_setgain;
    }

    bool peakinglir2_setgain(float &) const;

    bool peakinglir2_setgain(Attrib::TAttrib<float> &) const;

    bool Set_peakinglir2_setgain(const float &);

    // 0x8291A170
    const float &peakinglir2_setq() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->peakinglir2_setq;
    }

    bool peakinglir2_setq(float &) const;

    bool peakinglir2_setq(Attrib::TAttrib<float> &) const;

    bool Set_peakinglir2_setq(const float &);

    // 0x8291A180
    const float &resample_setpitch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->resample_setpitch;
    }

    bool resample_setpitch(float &) const;

    bool resample_setpitch(Attrib::TAttrib<float> &) const;

    bool Set_resample_setpitch(const float &);

    const float &reverb_setbrightness() const;

    bool reverb_setbrightness(float &) const;

    bool reverb_setbrightness(Attrib::TAttrib<float> &) const;

    bool Set_reverb_setbrightness(const float &);

    // 0x8291A190
    const float &reverb_setreverbtime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->reverb_setreverbtime;
    }

    bool reverb_setreverbtime(float &) const;

    bool reverb_setreverbtime(Attrib::TAttrib<float> &) const;

    bool Set_reverb_setreverbtime(const float &);

    const float &reverb_setspacesize() const;

    bool reverb_setspacesize(float &) const;

    bool reverb_setspacesize(Attrib::TAttrib<float> &) const;

    bool Set_reverb_setspacesize(const float &);

    // 0x8291A1A0
    const float &reverb_wetlevel() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->reverb_wetlevel;
    }

    bool reverb_wetlevel(float &) const;

    bool reverb_wetlevel(Attrib::TAttrib<float> &) const;

    bool Set_reverb_wetlevel(const float &);

    // 0x8291A1B0
    const bool &start_test() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->start_test;
    }

    bool start_test(bool &) const;

    bool start_test(Attrib::TAttrib<bool> &) const;

    bool Set_start_test(const bool &);

    // 0x8291A1C0
    const char *const &test_sound() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->test_sound;
    }

    bool test_sound(const char *&) const;

    bool test_sound(Attrib::TAttrib<char const *> &) const;

    bool Set_test_sound(const char *const &);

    // 0x8291A1D0
    const char *const &test_sound_sns() const
    {
        const TypeOf_test_sound_sns *value = static_cast<const TypeOf_test_sound_sns *>(GetAttributePointer(0xD6282A2B4BCD15E3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_test_sound_sns *>(Attrib::DefaultDataArea(sizeof(TypeOf_test_sound_sns)));
    }

    bool test_sound_sns(const char *&) const;

    bool test_sound_sns(Attrib::TAttrib<char const *> &) const;

    bool Set_test_sound_sns(const char *const &);

private:
    static unsigned int GetLayoutSize();

    static const aud_plugintest &ConvertFromInstance(const Attrib::Instance &);

    static aud_plugintest &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_PLUGINTEST_H
