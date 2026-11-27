// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_emitter: generated accessors for the "aud_emitter" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_EMITTER_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_EMITTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"

namespace Attrib {
namespace Gen {

/// An audio emitter: what it plays (AEMS id, file, song, playlist, variations), how (volume and
/// volume type, falloff and mid radius, pan size, channel map, reverb type, DSP info, duration,
/// rendering) and its debug colour; read by Sk8::Audio::EmitterSystem, MusicSystem and
/// SFXObj_Reverb.
class aud_emitter : private Attrib::Instance
{
    typedef int TypeOf_aemsID;
    typedef Sk8::Audio::eChannelMapPreset TypeOf_channelmaptype;
    typedef Sk8::Audio::eVolumeColor TypeOf_color;
    typedef Attrib::RefSpec TypeOf_dsp_info;
    typedef float TypeOf_duration;
    typedef Sk8::Audio::eVolumeFalloffType TypeOf_falloff;
    typedef const char *TypeOf_filename;
    typedef Sk8::Audio::LocationalTweaks TypeOf_locationalTweaks;
    typedef float TypeOf_midradius;
    typedef Sk8::Audio::eNotifyType TypeOf_notifyValue;
    typedef float TypeOf_pansize;
    typedef Attrib::RefSpec TypeOf_playlist;
    typedef Sk8::Audio::eRendering TypeOf_rendering;
    typedef Attrib::RefSpec TypeOf_reverbType;
    typedef ePart_env6chan TypeOf_song;
    typedef Attrib::RefSpec TypeOf_variations;
    typedef float TypeOf_volume;
    typedef Sk8::Audio::eVolumeType TypeOf_volumeType;

public:
    // 0x828C3800
    static unsigned __int64 ClassKey()
    {
        return 0xF0CEF367088EFFF8ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x828D00C0
    aud_emitter(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_emitter(const Attrib::RefSpec &, unsigned int);

    aud_emitter(const Attrib::Instance &);

    aud_emitter(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x828C37F8
    ~aud_emitter()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_emitter &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_emitter &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_emitter &) const;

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

    // 0x828C3820
    const int &aemsID() const
    {
        const TypeOf_aemsID *value = static_cast<const TypeOf_aemsID *>(GetAttributePointer(0xC493ED34D1D32521ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_aemsID *>(Attrib::DefaultDataArea(sizeof(TypeOf_aemsID)));
    }

    bool aemsID(int &) const;

    bool aemsID(Attrib::TAttrib<int> &) const;

    bool Set_aemsID(const int &);

    // 0x828C3880
    const Sk8::Audio::eChannelMapPreset &channelmaptype() const
    {
        const TypeOf_channelmaptype *value = static_cast<const TypeOf_channelmaptype *>(GetAttributePointer(0xFC6C57A267A28231ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_channelmaptype *>(Attrib::DefaultDataArea(sizeof(TypeOf_channelmaptype)));
    }

    bool channelmaptype(Sk8::Audio::eChannelMapPreset &) const;

    bool channelmaptype(Attrib::TAttrib<enum Sk8::Audio::eChannelMapPreset> &) const;

    bool Set_channelmaptype(const Sk8::Audio::eChannelMapPreset &);

    // 0x828C38E0
    const Sk8::Audio::eVolumeColor &color() const
    {
        const TypeOf_color *value = static_cast<const TypeOf_color *>(GetAttributePointer(0xEDD3DDD21D2AE865ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_color *>(Attrib::DefaultDataArea(sizeof(TypeOf_color)));
    }

    bool color(Sk8::Audio::eVolumeColor &) const;

    bool color(Attrib::TAttrib<enum Sk8::Audio::eVolumeColor> &) const;

    bool Set_color(const Sk8::Audio::eVolumeColor &);

    const Attrib::RefSpec &dsp_info() const;

    // 0x828C3940
    bool dsp_info(Attrib::RefSpec &result) const
    {
        const void *value = GetAttributePointer(0x0805BEC9C8BADDF4ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_dsp_info *>(value);
            return true;
        }
        return false;
    }

    bool dsp_info(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_dsp_info(const Attrib::RefSpec &);

    // 0x828C39D8
    const float &duration() const
    {
        const TypeOf_duration *value = static_cast<const TypeOf_duration *>(GetAttributePointer(0x9908F2D75D7381BDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_duration *>(Attrib::DefaultDataArea(sizeof(TypeOf_duration)));
    }

    bool duration(float &) const;

    bool duration(Attrib::TAttrib<float> &) const;

    bool Set_duration(const float &);

    // 0x828C3A38
    const Sk8::Audio::eVolumeFalloffType &falloff() const
    {
        const TypeOf_falloff *value = static_cast<const TypeOf_falloff *>(GetAttributePointer(0xF209C093F40A4CCCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_falloff *>(Attrib::DefaultDataArea(sizeof(TypeOf_falloff)));
    }

    bool falloff(Sk8::Audio::eVolumeFalloffType &) const;

    bool falloff(Attrib::TAttrib<enum Sk8::Audio::eVolumeFalloffType> &) const;

    bool Set_falloff(const Sk8::Audio::eVolumeFalloffType &);

    // 0x828C3A98
    const char *const &filename() const
    {
        const TypeOf_filename *value = static_cast<const TypeOf_filename *>(GetAttributePointer(0xBE88128A30BE926Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_filename *>(Attrib::DefaultDataArea(sizeof(TypeOf_filename)));
    }

    bool filename(const char *&) const;

    bool filename(Attrib::TAttrib<char const *> &) const;

    bool Set_filename(const char *const &);

    // 0x828C3AF8
    const Sk8::Audio::LocationalTweaks &locationalTweaks() const
    {
        const TypeOf_locationalTweaks *value = static_cast<const TypeOf_locationalTweaks *>(GetAttributePointer(0xF3775479B97D9485ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_locationalTweaks *>(Attrib::DefaultDataArea(sizeof(TypeOf_locationalTweaks)));
    }

    bool locationalTweaks(Sk8::Audio::LocationalTweaks &) const;

    bool locationalTweaks(Attrib::TAttrib<Sk8::Audio::LocationalTweaks> &) const;

    bool Set_locationalTweaks(const Sk8::Audio::LocationalTweaks &);

    // 0x828C3B58
    const float &midradius() const
    {
        const TypeOf_midradius *value = static_cast<const TypeOf_midradius *>(GetAttributePointer(0x463B21BB46415616ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_midradius *>(Attrib::DefaultDataArea(sizeof(TypeOf_midradius)));
    }

    bool midradius(float &) const;

    bool midradius(Attrib::TAttrib<float> &) const;

    bool Set_midradius(const float &);

    // 0x828C3BB8
    const Sk8::Audio::eNotifyType &notifyValue() const
    {
        const TypeOf_notifyValue *value = static_cast<const TypeOf_notifyValue *>(GetAttributePointer(0xF28CC0255D7D4898ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_notifyValue *>(Attrib::DefaultDataArea(sizeof(TypeOf_notifyValue)));
    }

    bool notifyValue(Sk8::Audio::eNotifyType &) const;

    bool notifyValue(Attrib::TAttrib<enum Sk8::Audio::eNotifyType> &) const;

    bool Set_notifyValue(const Sk8::Audio::eNotifyType &);

    // 0x828C3C18
    const float &pansize() const
    {
        const TypeOf_pansize *value = static_cast<const TypeOf_pansize *>(GetAttributePointer(0x6391FF22F96A4AD6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_pansize *>(Attrib::DefaultDataArea(sizeof(TypeOf_pansize)));
    }

    bool pansize(float &) const;

    bool pansize(Attrib::TAttrib<float> &) const;

    bool Set_pansize(const float &);

    // 0x828C3C78
    const Attrib::RefSpec &playlist() const
    {
        const TypeOf_playlist *value = static_cast<const TypeOf_playlist *>(GetAttributePointer(0x442A158E27F2B5ADull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_playlist *>(Attrib::DefaultDataArea(sizeof(TypeOf_playlist)));
    }

    bool playlist(Attrib::RefSpec &) const;

    bool playlist(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_playlist(const Attrib::RefSpec &);

    // 0x828C3CD8
    const Sk8::Audio::eRendering &rendering() const
    {
        const TypeOf_rendering *value = static_cast<const TypeOf_rendering *>(GetAttributePointer(0x1FFDC8E3ACA07C1Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_rendering *>(Attrib::DefaultDataArea(sizeof(TypeOf_rendering)));
    }

    bool rendering(Sk8::Audio::eRendering &) const;

    bool rendering(Attrib::TAttrib<enum Sk8::Audio::eRendering> &) const;

    bool Set_rendering(const Sk8::Audio::eRendering &);

    // 0x828C3D38
    const Attrib::RefSpec &reverbType() const
    {
        const TypeOf_reverbType *value = static_cast<const TypeOf_reverbType *>(GetAttributePointer(0x99FD793BC30CF0FAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_reverbType *>(Attrib::DefaultDataArea(sizeof(TypeOf_reverbType)));
    }

    bool reverbType(Attrib::RefSpec &) const;

    bool reverbType(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_reverbType(const Attrib::RefSpec &);

    const ePart_env6chan &song() const;

    bool song(ePart_env6chan &) const;

    bool song(Attrib::TAttrib<enum ePart_env6chan> &) const;

    bool Set_song(const ePart_env6chan &);

    // 0x828C3D98
    const Attrib::RefSpec &variations(unsigned int index) const
    {
        const TypeOf_variations *value = static_cast<const TypeOf_variations *>(GetAttributePointer(0xC48AB73A227B3B00ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_variations *>(Attrib::DefaultDataArea(sizeof(TypeOf_variations)));
    }

    bool variations(Attrib::RefSpec &, unsigned int) const;

    bool variations(Attrib::TAttrib<Attrib::RefSpec> &) const;

    // 0x828C3DF8
    unsigned int Num_variations() const
    {
        return Get(0xC48AB73A227B3B00ull).GetLength();
    }

    bool Set_variations(const Attrib::RefSpec &, unsigned int);

    // 0x828C3E68
    const float &volume() const
    {
        const TypeOf_volume *value = static_cast<const TypeOf_volume *>(GetAttributePointer(0x4D518FDEBF91B7FEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_volume)));
    }

    bool volume(float &) const;

    bool volume(Attrib::TAttrib<float> &) const;

    bool Set_volume(const float &);

    // 0x828C3EC8
    const Sk8::Audio::eVolumeType &volumeType() const
    {
        const TypeOf_volumeType *value = static_cast<const TypeOf_volumeType *>(GetAttributePointer(0x6D18B8674D7E5337ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_volumeType *>(Attrib::DefaultDataArea(sizeof(TypeOf_volumeType)));
    }

    bool volumeType(Sk8::Audio::eVolumeType &) const;

    bool volumeType(Attrib::TAttrib<enum Sk8::Audio::eVolumeType> &) const;

    bool Set_volumeType(const Sk8::Audio::eVolumeType &);

private:
    static unsigned int GetLayoutSize();

    static const aud_emitter &ConvertFromInstance(const Attrib::Instance &);

    static aud_emitter &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_EMITTER_H
