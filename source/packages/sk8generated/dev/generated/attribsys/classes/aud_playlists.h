// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_playlists: generated accessors for the "aud_playlists" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_PLAYLISTS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_PLAYLISTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"
#include "generated/attribsys/classes/aud_playlists_hash.h"
namespace Attrib {
namespace Gen {

/// A music playlist: its DJ, garage band, iPod, location and quad playlists (song info arrays), how
/// songs are selected (song_select), the channel map type and its DSP and auxiliary DSP settings;
/// read by Sk8::Audio::MusicSystem (song choice and lookup, playlists, environment zones and state,
/// volume), Sk8::FE::MusicPlayerManager (the player's iPod playlist) and
/// Sk8::BE::ProfileBackEnd::ResetProfile.
class aud_playlists : private Attrib::Instance
{
    typedef Attrib::RefSpec TypeOf_aux_dsp_info;
    typedef Sk8::Audio::eChannelMapPreset TypeOf_channelmaptype;
    typedef Sk8::Audio::DJSongInfo TypeOf_dj_playlist;
    typedef Attrib::RefSpec TypeOf_dsp_info;
    typedef Sk8::Audio::GarageBandSongInfo TypeOf_garageband_playlist;
    typedef Sk8::Audio::IPodSongInfo TypeOf_ipod_playlist;
    typedef Sk8::Audio::LocationSongInfo TypeOf_location_playlist;
    typedef Sk8::Audio::QuadSongInfo TypeOf_quad_playlist;
    typedef Sk8::Audio::ePlayListMode TypeOf_song_select;

public:
    // 0x828BE7C0
    static unsigned __int64 ClassKey()
    {
        return 0xE93ABF17955A5264ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x828CD4F0
    aud_playlists(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_playlists(const Attrib::RefSpec &, unsigned int);

    aud_playlists(const Attrib::Instance &);

    // 0x828BE770
    aud_playlists(const aud_playlists &src)
        : Attrib::Instance(src)
    {
    }

    // 0x828BE730
    aud_playlists(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828BE7B0
    ~aud_playlists()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CD568
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828BE7B8
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_playlists &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_playlists &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_playlists &) const;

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

    const Attrib::RefSpec &aux_dsp_info() const;

    // 0x828BE7E0
    bool aux_dsp_info(Attrib::RefSpec &result) const
    {
        const void *value = GetAttributePointer(0xC71AD9EFF39E1EA2ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_aux_dsp_info *>(value);
            return true;
        }
        return false;
    }

    bool aux_dsp_info(Attrib::TAttrib<Attrib::RefSpec> &) const;

    bool Set_aux_dsp_info(const Attrib::RefSpec &);

    // 0x828BE878
    const Sk8::Audio::eChannelMapPreset &channelmaptype() const
    {
        const TypeOf_channelmaptype *value = static_cast<const TypeOf_channelmaptype *>(GetAttributePointer(0xFC6C57A267A28231ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_channelmaptype *>(Attrib::DefaultDataArea(sizeof(TypeOf_channelmaptype)));
    }

    // 0x828BE8D8
    bool channelmaptype(Sk8::Audio::eChannelMapPreset &result) const
    {
        const void *value = GetAttributePointer(0xFC6C57A267A28231ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_channelmaptype *>(value);
            return true;
        }
        return false;
    }

    bool channelmaptype(Attrib::TAttrib<enum Sk8::Audio::eChannelMapPreset> &) const;

    bool Set_channelmaptype(const Sk8::Audio::eChannelMapPreset &);

    // 0x828BE968
    const Sk8::Audio::DJSongInfo &dj_playlist(unsigned int index) const
    {
        const TypeOf_dj_playlist *value = static_cast<const TypeOf_dj_playlist *>(GetAttributePointer(0xF41187C8E3599333ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_dj_playlist *>(Attrib::DefaultDataArea(sizeof(TypeOf_dj_playlist)));
    }

    bool dj_playlist(Sk8::Audio::DJSongInfo &, unsigned int) const;

    bool dj_playlist(Attrib::TAttrib<Sk8::Audio::DJSongInfo> &) const;

    // 0x828BE9C8
    unsigned int Num_dj_playlist() const
    {
        return Get(0xF41187C8E3599333ull).GetLength();
    }

    bool Set_dj_playlist(const Sk8::Audio::DJSongInfo &, unsigned int);

    const Attrib::RefSpec &dsp_info() const;

    // 0x828BEA38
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

    // 0x828BEAD0
    const Sk8::Audio::GarageBandSongInfo &garageband_playlist(unsigned int index) const
    {
        const TypeOf_garageband_playlist *value = static_cast<const TypeOf_garageband_playlist *>(GetAttributePointer(0x076064BC600B5BCAull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_garageband_playlist *>(Attrib::DefaultDataArea(sizeof(TypeOf_garageband_playlist)));
    }

    bool garageband_playlist(Sk8::Audio::GarageBandSongInfo &, unsigned int) const;

    bool garageband_playlist(Attrib::TAttrib<Sk8::Audio::GarageBandSongInfo> &) const;

    // 0x828BEB30
    unsigned int Num_garageband_playlist() const
    {
        return Get(0x076064BC600B5BCAull).GetLength();
    }

    bool Set_garageband_playlist(const Sk8::Audio::GarageBandSongInfo &, unsigned int);

    // 0x828BEBA0
    const Sk8::Audio::IPodSongInfo &ipod_playlist(unsigned int index) const
    {
        const TypeOf_ipod_playlist *value = static_cast<const TypeOf_ipod_playlist *>(GetAttributePointer(0xE7CC11BB107155ECull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ipod_playlist *>(Attrib::DefaultDataArea(sizeof(TypeOf_ipod_playlist)));
    }

    bool ipod_playlist(Sk8::Audio::IPodSongInfo &, unsigned int) const;

    bool ipod_playlist(Attrib::TAttrib<Sk8::Audio::IPodSongInfo> &) const;

    // 0x828BEC00
    unsigned int Num_ipod_playlist() const
    {
        return Get(0xE7CC11BB107155ECull).GetLength();
    }

    bool Set_ipod_playlist(const Sk8::Audio::IPodSongInfo &, unsigned int);

    // 0x828BEC70
    const Sk8::Audio::LocationSongInfo &location_playlist(unsigned int index) const
    {
        const TypeOf_location_playlist *value = static_cast<const TypeOf_location_playlist *>(GetAttributePointer(0x264E2EE2651A1712ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_location_playlist *>(Attrib::DefaultDataArea(sizeof(TypeOf_location_playlist)));
    }

    bool location_playlist(Sk8::Audio::LocationSongInfo &, unsigned int) const;

    bool location_playlist(Attrib::TAttrib<Sk8::Audio::LocationSongInfo> &) const;

    // 0x828BECD0
    unsigned int Num_location_playlist() const
    {
        return Get(0x264E2EE2651A1712ull).GetLength();
    }

    bool Set_location_playlist(const Sk8::Audio::LocationSongInfo &, unsigned int);

    // 0x828BED40
    const Sk8::Audio::QuadSongInfo &quad_playlist(unsigned int index) const
    {
        const TypeOf_quad_playlist *value = static_cast<const TypeOf_quad_playlist *>(GetAttributePointer(0xBE771B299AD827CDull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_quad_playlist *>(Attrib::DefaultDataArea(sizeof(TypeOf_quad_playlist)));
    }

    bool quad_playlist(Sk8::Audio::QuadSongInfo &, unsigned int) const;

    bool quad_playlist(Attrib::TAttrib<Sk8::Audio::QuadSongInfo> &) const;

    // 0x828BEDA0
    unsigned int Num_quad_playlist() const
    {
        return Get(0xBE771B299AD827CDull).GetLength();
    }

    bool Set_quad_playlist(const Sk8::Audio::QuadSongInfo &, unsigned int);

    const Sk8::Audio::ePlayListMode &song_select() const;

    // 0x828BEE10
    bool song_select(Sk8::Audio::ePlayListMode &result) const
    {
        const void *value = GetAttributePointer(0x99B1389B44C64809ull, 0);
        if (value != NULL)
        {
            result = *static_cast<const TypeOf_song_select *>(value);
            return true;
        }
        return false;
    }

    bool song_select(Attrib::TAttrib<enum Sk8::Audio::ePlayListMode> &) const;

    bool Set_song_select(const Sk8::Audio::ePlayListMode &);

private:
    static unsigned int GetLayoutSize();

    static const aud_playlists &ConvertFromInstance(const Attrib::Instance &);

    static aud_playlists &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_PLAYLISTS_H
