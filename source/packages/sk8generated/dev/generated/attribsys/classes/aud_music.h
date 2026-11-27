// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_music: generated accessors for the "aud_music" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_MUSIC_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_MUSIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"
#include "scaffold/singletons/thefileloader.h"
#include "generated/attribsys/classes/aud_music_hash.h"
namespace Attrib {
namespace Gen {

/// Music tuning: the music tweaks, locational tweaks and iPod song info, the chase and race
/// intensity thresholds, the rock star level driven by the fun meter (adjusted range, maximum
/// increase and decrease per frame, also when bailing, the fall before a decrease, a test value),
/// the pitch, time-stretch and volume ramp limits, and the DSP settings of a music voice (delay,
/// low-pass, high-pass and peaking IIR filters, pitch, time stretch, reverb and send gains);
/// created by Sk8::Audio::MusicSystem, Sk8::Audio::MusicDspVoice and Sk8::GlobalAttributeCollection
/// (aud_music_default), read by MusicSystem and MusicDspVoice::CheckAttribulator.
class aud_music : private Attrib::Instance
{
    typedef float TypeOf_Adjusted_Max;
    typedef float TypeOf_Adjusted_Min;
    typedef signed char TypeOf_chase_intensity_thresholds;
    typedef float TypeOf_delayFeedback;
    typedef float TypeOf_delayTime;
    typedef float TypeOf_highPassIirFrequency;
    typedef Sk8::Audio::IPodSongInfo TypeOf_ipod_song_info;
    typedef Sk8::Audio::LocationalTweaks TypeOf_locationTweaks;
    typedef float TypeOf_lowPassIirFrequency;
    typedef float TypeOf_lowPassScalar;
    typedef float TypeOf_Max_Decrease_Per_Frame;
    typedef float TypeOf_Max_Decrease_Per_Frame_When_Bail;
    typedef float TypeOf_Max_Increase_Per_Frame;
    typedef Sk8::Audio::MusicTweaks TypeOf_musicTweaks;
    typedef float TypeOf_peakingIirFrequency;
    typedef float TypeOf_peakingIirGain;
    typedef float TypeOf_peakingIirQFactor;
    typedef float TypeOf_Percentage_Fall_Before_Decrease;
    typedef float TypeOf_pitch_ramp_limit;
    typedef float TypeOf_pitchScalar;
    typedef signed char TypeOf_race_intensity_thresholds;
    typedef float TypeOf_reverbGain;
    typedef float TypeOf_rockStarTest;
    typedef float TypeOf_sendGain;
    typedef float TypeOf_timeStretch;
    typedef float TypeOf_timestretch_ramp_limit;
    typedef float TypeOf_timeStretchScalar;
    typedef float TypeOf_volume_ramp_limit;

public:
    // 0x828BDC60
    static unsigned __int64 ClassKey()
    {
        return 0x87EC8C46B85E1D98ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ABF28
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_music");
    }

    static void operator delete(void *, void *);

    // 0x830ABFA0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_music");
    }

    // 0x830AC020
    aud_music(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_music(const Attrib::RefSpec &, unsigned int);

    aud_music(const Attrib::Instance &);

    // 0x828BDC10
    aud_music(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828BDC50
    ~aud_music()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CD490
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828BDC58
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_music &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_music &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_music &) const;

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

    // 0x828BDC80
    const float &Adjusted_Max() const
    {
        const TypeOf_Adjusted_Max *value = static_cast<const TypeOf_Adjusted_Max *>(GetAttributePointer(0x4AC9A39C85EDFFE1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Adjusted_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_Adjusted_Max)));
    }

    bool Adjusted_Max(float &) const;

    bool Adjusted_Max(Attrib::TAttrib<float> &) const;

    bool Set_Adjusted_Max(const float &);

    // 0x828BDCE0
    const float &Adjusted_Min() const
    {
        const TypeOf_Adjusted_Min *value = static_cast<const TypeOf_Adjusted_Min *>(GetAttributePointer(0x54684E3CA182241Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Adjusted_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_Adjusted_Min)));
    }

    bool Adjusted_Min(float &) const;

    bool Adjusted_Min(Attrib::TAttrib<float> &) const;

    bool Set_Adjusted_Min(const float &);

    // 0x828BDD40
    const signed char &chase_intensity_thresholds(unsigned int index) const
    {
        const TypeOf_chase_intensity_thresholds *value = static_cast<const TypeOf_chase_intensity_thresholds *>(GetAttributePointer(0xA8A0F38E15BE962Cull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_chase_intensity_thresholds *>(Attrib::DefaultDataArea(sizeof(TypeOf_chase_intensity_thresholds)));
    }

    bool chase_intensity_thresholds(signed char &, unsigned int) const;

    bool chase_intensity_thresholds(Attrib::TAttrib<signed char> &) const;

    unsigned int Num_chase_intensity_thresholds() const;

    bool Set_chase_intensity_thresholds(const signed char &, unsigned int);

    const float &delayFeedback() const;

    // 0x828BDDA0
    bool delayFeedback(float &result) const
    {
        const void *value = GetAttributePointer(0x7E632FCB211D78F5ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_delayFeedback *>(value);
            return true;
        }
        return false;
    }

    bool delayFeedback(Attrib::TAttrib<float> &) const;

    bool Set_delayFeedback(const float &);

    const float &delayTime() const;

    // 0x828BDE30
    bool delayTime(float &result) const
    {
        const void *value = GetAttributePointer(0x7514E44C0D9B597Aull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_delayTime *>(value);
            return true;
        }
        return false;
    }

    bool delayTime(Attrib::TAttrib<float> &) const;

    bool Set_delayTime(const float &);

    const float &highPassIirFrequency() const;

    // 0x828BDEC0
    bool highPassIirFrequency(float &result) const
    {
        const void *value = GetAttributePointer(0x7AAA94C20E7F3756ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_highPassIirFrequency *>(value);
            return true;
        }
        return false;
    }

    bool highPassIirFrequency(Attrib::TAttrib<float> &) const;

    bool Set_highPassIirFrequency(const float &);

    const Sk8::Audio::IPodSongInfo &ipod_song_info(unsigned int) const;

    bool ipod_song_info(Sk8::Audio::IPodSongInfo &, unsigned int) const;

    bool ipod_song_info(Attrib::TAttrib<Sk8::Audio::IPodSongInfo> &) const;

    unsigned int Num_ipod_song_info() const;

    bool Set_ipod_song_info(const Sk8::Audio::IPodSongInfo &, unsigned int);

    const Sk8::Audio::LocationalTweaks &locationTweaks() const;

    bool locationTweaks(Sk8::Audio::LocationalTweaks &) const;

    bool locationTweaks(Attrib::TAttrib<Sk8::Audio::LocationalTweaks> &) const;

    bool Set_locationTweaks(const Sk8::Audio::LocationalTweaks &);

    const float &lowPassIirFrequency() const;

    // 0x828BDF50
    bool lowPassIirFrequency(float &result) const
    {
        const void *value = GetAttributePointer(0x71829E43B5108341ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_lowPassIirFrequency *>(value);
            return true;
        }
        return false;
    }

    bool lowPassIirFrequency(Attrib::TAttrib<float> &) const;

    bool Set_lowPassIirFrequency(const float &);

    const float &lowPassScalar() const;

    bool lowPassScalar(float &) const;

    bool lowPassScalar(Attrib::TAttrib<float> &) const;

    bool Set_lowPassScalar(const float &);

    // 0x828BDFE0
    const float &Max_Decrease_Per_Frame() const
    {
        const TypeOf_Max_Decrease_Per_Frame *value = static_cast<const TypeOf_Max_Decrease_Per_Frame *>(GetAttributePointer(0x05CBD44D138EE0B1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Decrease_Per_Frame *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Decrease_Per_Frame)));
    }

    bool Max_Decrease_Per_Frame(float &) const;

    bool Max_Decrease_Per_Frame(Attrib::TAttrib<float> &) const;

    bool Set_Max_Decrease_Per_Frame(const float &);

    // 0x828BE040
    const float &Max_Decrease_Per_Frame_When_Bail() const
    {
        const TypeOf_Max_Decrease_Per_Frame_When_Bail *value = static_cast<const TypeOf_Max_Decrease_Per_Frame_When_Bail *>(GetAttributePointer(0xA3D47D7474F1895Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Decrease_Per_Frame_When_Bail *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Decrease_Per_Frame_When_Bail)));
    }

    bool Max_Decrease_Per_Frame_When_Bail(float &) const;

    bool Max_Decrease_Per_Frame_When_Bail(Attrib::TAttrib<float> &) const;

    bool Set_Max_Decrease_Per_Frame_When_Bail(const float &);

    // 0x828BE0A0
    const float &Max_Increase_Per_Frame() const
    {
        const TypeOf_Max_Increase_Per_Frame *value = static_cast<const TypeOf_Max_Increase_Per_Frame *>(GetAttributePointer(0xE86D4D4BD9FBD733ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Max_Increase_Per_Frame *>(Attrib::DefaultDataArea(sizeof(TypeOf_Max_Increase_Per_Frame)));
    }

    bool Max_Increase_Per_Frame(float &) const;

    bool Max_Increase_Per_Frame(Attrib::TAttrib<float> &) const;

    bool Set_Max_Increase_Per_Frame(const float &);

    // 0x828BE100
    const Sk8::Audio::MusicTweaks &musicTweaks() const
    {
        const TypeOf_musicTweaks *value = static_cast<const TypeOf_musicTweaks *>(GetAttributePointer(0xF30DA7C3D67C2BC6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_musicTweaks *>(Attrib::DefaultDataArea(sizeof(TypeOf_musicTweaks)));
    }

    bool musicTweaks(Sk8::Audio::MusicTweaks &) const;

    bool musicTweaks(Attrib::TAttrib<Sk8::Audio::MusicTweaks> &) const;

    bool Set_musicTweaks(const Sk8::Audio::MusicTweaks &);

    const float &peakingIirFrequency() const;

    // 0x828BE160
    bool peakingIirFrequency(float &result) const
    {
        const void *value = GetAttributePointer(0x96C8544EDDC0DB7Bull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_peakingIirFrequency *>(value);
            return true;
        }
        return false;
    }

    bool peakingIirFrequency(Attrib::TAttrib<float> &) const;

    bool Set_peakingIirFrequency(const float &);

    const float &peakingIirGain() const;

    // 0x828BE1F0
    bool peakingIirGain(float &result) const
    {
        const void *value = GetAttributePointer(0xA5E10810CFAE6E1Eull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_peakingIirGain *>(value);
            return true;
        }
        return false;
    }

    bool peakingIirGain(Attrib::TAttrib<float> &) const;

    bool Set_peakingIirGain(const float &);

    const float &peakingIirQFactor() const;

    // 0x828BE280
    bool peakingIirQFactor(float &result) const
    {
        const void *value = GetAttributePointer(0x985DC109B854428Bull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_peakingIirQFactor *>(value);
            return true;
        }
        return false;
    }

    bool peakingIirQFactor(Attrib::TAttrib<float> &) const;

    bool Set_peakingIirQFactor(const float &);

    // 0x828BE310
    const float &Percentage_Fall_Before_Decrease() const
    {
        const TypeOf_Percentage_Fall_Before_Decrease *value = static_cast<const TypeOf_Percentage_Fall_Before_Decrease *>(GetAttributePointer(0xB2682F29984F8C89ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Percentage_Fall_Before_Decrease *>(Attrib::DefaultDataArea(sizeof(TypeOf_Percentage_Fall_Before_Decrease)));
    }

    bool Percentage_Fall_Before_Decrease(float &) const;

    bool Percentage_Fall_Before_Decrease(Attrib::TAttrib<float> &) const;

    bool Set_Percentage_Fall_Before_Decrease(const float &);

    const float &pitch_ramp_limit() const;

    // 0x828BE370
    bool pitch_ramp_limit(float &result) const
    {
        const void *value = GetAttributePointer(0x3265D5585CC4B8E5ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_pitch_ramp_limit *>(value);
            return true;
        }
        return false;
    }

    bool pitch_ramp_limit(Attrib::TAttrib<float> &) const;

    bool Set_pitch_ramp_limit(const float &);

    const float &pitchScalar() const;

    // 0x828BE400
    bool pitchScalar(float &result) const
    {
        const void *value = GetAttributePointer(0x272C88455CBAE742ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_pitchScalar *>(value);
            return true;
        }
        return false;
    }

    bool pitchScalar(Attrib::TAttrib<float> &) const;

    bool Set_pitchScalar(const float &);

    // 0x828BE490
    const signed char &race_intensity_thresholds(unsigned int index) const
    {
        const TypeOf_race_intensity_thresholds *value = static_cast<const TypeOf_race_intensity_thresholds *>(GetAttributePointer(0x2A68316609F717C5ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_race_intensity_thresholds *>(Attrib::DefaultDataArea(sizeof(TypeOf_race_intensity_thresholds)));
    }

    bool race_intensity_thresholds(signed char &, unsigned int) const;

    bool race_intensity_thresholds(Attrib::TAttrib<signed char> &) const;

    unsigned int Num_race_intensity_thresholds() const;

    bool Set_race_intensity_thresholds(const signed char &, unsigned int);

    const float &reverbGain() const;

    // 0x828BE4F0
    bool reverbGain(float &result) const
    {
        const void *value = GetAttributePointer(0x8DC6C943FF51468Full, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_reverbGain *>(value);
            return true;
        }
        return false;
    }

    bool reverbGain(Attrib::TAttrib<float> &) const;

    bool Set_reverbGain(const float &);

    const float &rockStarTest() const;

    // 0x828BE580
    bool rockStarTest(float &result) const
    {
        const void *value = GetAttributePointer(0x612006FBB330D79Dull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_rockStarTest *>(value);
            return true;
        }
        return false;
    }

    bool rockStarTest(Attrib::TAttrib<float> &) const;

    bool Set_rockStarTest(const float &);

    const float &sendGain() const;

    // 0x828BE610
    bool sendGain(float &result) const
    {
        const void *value = GetAttributePointer(0x878ED00F8B7D461Eull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_sendGain *>(value);
            return true;
        }
        return false;
    }

    bool sendGain(Attrib::TAttrib<float> &) const;

    bool Set_sendGain(const float &);

    const float &timeStretch() const;

    // 0x828BE6A0
    bool timeStretch(float &result) const
    {
        const void *value = GetAttributePointer(0xDE8A8BF146FEE36Bull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_timeStretch *>(value);
            return true;
        }
        return false;
    }

    bool timeStretch(Attrib::TAttrib<float> &) const;

    bool Set_timeStretch(const float &);

    const float &timestretch_ramp_limit() const;

    bool timestretch_ramp_limit(float &) const;

    bool timestretch_ramp_limit(Attrib::TAttrib<float> &) const;

    bool Set_timestretch_ramp_limit(const float &);

    const float &timeStretchScalar() const;

    bool timeStretchScalar(float &) const;

    bool timeStretchScalar(Attrib::TAttrib<float> &) const;

    bool Set_timeStretchScalar(const float &);

    const float &volume_ramp_limit() const;

    bool volume_ramp_limit(float &) const;

    bool volume_ramp_limit(Attrib::TAttrib<float> &) const;

    bool Set_volume_ramp_limit(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_music &ConvertFromInstance(const Attrib::Instance &);

    static aud_music &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_MUSIC_H
