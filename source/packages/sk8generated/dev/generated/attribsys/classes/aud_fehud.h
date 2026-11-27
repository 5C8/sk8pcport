// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_fehud: generated accessors for the "aud_fehud" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_FEHUD_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_FEHUD_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of the front end and HUD: the front-end music and SFX volumes, the HUD and pause
/// menu volumes (the SFX, HUD and pause menu volumes are arrays, read by
/// Sk8::Audio::AudioSystem::PlayMenuSoundImp), the loading screen volume and fade-out and the
/// press-start loop volume; created by Sk8::Audio::AudioSystem and Sk8::GlobalAttributeCollection
/// (aud_fehud_default), read by AudioSystem (PlayMenuSoundImp, UpdateLoadScreen,
/// UpdateStartScreenLoop) and Sk8::Audio::MusicSystem::CalcVolume.
class aud_fehud : private Attrib::Instance
{
    typedef int TypeOf_FEMusicVol;
    typedef int TypeOf_FESFXVol;
    typedef int TypeOf_HUDVolume;
    typedef float TypeOf_Load_Screen_FadeOut;
    typedef int TypeOf_Load_Screen_Volume;
    typedef int TypeOf_PauseMenuVolume;
    typedef int TypeOf_Press_Start_Loop_Volume;

public:
    // 0x828BB148
    static unsigned __int64 ClassKey()
    {
        return 0x9446103455BA357Dull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AC098
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_fehud");
    }

    static void operator delete(void *, void *);

    // 0x830AC110
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_fehud");
    }

    // 0x830AC190
    aud_fehud(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_fehud(const Attrib::RefSpec &, unsigned int);

    aud_fehud(const Attrib::Instance &);

    // 0x828BB0F8
    aud_fehud(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828BB138
    ~aud_fehud()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CCE50
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828BB140
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_fehud &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_fehud &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_fehud &) const;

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

    // 0x828BB168
    const int &FEMusicVol() const
    {
        const TypeOf_FEMusicVol *value = static_cast<const TypeOf_FEMusicVol *>(GetAttributePointer(0x0E1FED694210E7D1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FEMusicVol *>(Attrib::DefaultDataArea(sizeof(TypeOf_FEMusicVol)));
    }

    bool FEMusicVol(int &) const;

    bool FEMusicVol(Attrib::TAttrib<int> &) const;

    bool Set_FEMusicVol(const int &);

    // 0x828BB1C8
    const int &FESFXVol(unsigned int index) const
    {
        const TypeOf_FESFXVol *value = static_cast<const TypeOf_FESFXVol *>(GetAttributePointer(0x43749C2175753AE4ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FESFXVol *>(Attrib::DefaultDataArea(sizeof(TypeOf_FESFXVol)));
    }

    bool FESFXVol(int &, unsigned int) const;

    bool FESFXVol(Attrib::TAttrib<int> &) const;

    // 0x828BB228
    unsigned int Num_FESFXVol() const
    {
        return Get(0x43749C2175753AE4ull).GetLength();
    }

    bool Set_FESFXVol(const int &, unsigned int);

    // 0x828BB298
    const int &HUDVolume(unsigned int index) const
    {
        const TypeOf_HUDVolume *value = static_cast<const TypeOf_HUDVolume *>(GetAttributePointer(0x07394CD7811ED401ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HUDVolume *>(Attrib::DefaultDataArea(sizeof(TypeOf_HUDVolume)));
    }

    bool HUDVolume(int &, unsigned int) const;

    bool HUDVolume(Attrib::TAttrib<int> &) const;

    // 0x828BB2F8
    unsigned int Num_HUDVolume() const
    {
        return Get(0x07394CD7811ED401ull).GetLength();
    }

    bool Set_HUDVolume(const int &, unsigned int);

    // 0x828BB368
    const float &Load_Screen_FadeOut() const
    {
        const TypeOf_Load_Screen_FadeOut *value = static_cast<const TypeOf_Load_Screen_FadeOut *>(GetAttributePointer(0x0FC276F276181670ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Load_Screen_FadeOut *>(Attrib::DefaultDataArea(sizeof(TypeOf_Load_Screen_FadeOut)));
    }

    bool Load_Screen_FadeOut(float &) const;

    bool Load_Screen_FadeOut(Attrib::TAttrib<float> &) const;

    bool Set_Load_Screen_FadeOut(const float &);

    // 0x828BB3C8
    const int &Load_Screen_Volume() const
    {
        const TypeOf_Load_Screen_Volume *value = static_cast<const TypeOf_Load_Screen_Volume *>(GetAttributePointer(0x0C24B84D38C2A48Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Load_Screen_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Load_Screen_Volume)));
    }

    bool Load_Screen_Volume(int &) const;

    bool Load_Screen_Volume(Attrib::TAttrib<int> &) const;

    bool Set_Load_Screen_Volume(const int &);

    // 0x828BB428
    const int &PauseMenuVolume(unsigned int index) const
    {
        const TypeOf_PauseMenuVolume *value = static_cast<const TypeOf_PauseMenuVolume *>(GetAttributePointer(0x502690DE7E58331Cull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_PauseMenuVolume *>(Attrib::DefaultDataArea(sizeof(TypeOf_PauseMenuVolume)));
    }

    bool PauseMenuVolume(int &, unsigned int) const;

    bool PauseMenuVolume(Attrib::TAttrib<int> &) const;

    // 0x828BB488
    unsigned int Num_PauseMenuVolume() const
    {
        return Get(0x502690DE7E58331Cull).GetLength();
    }

    bool Set_PauseMenuVolume(const int &, unsigned int);

    // 0x828BB4F8
    const int &Press_Start_Loop_Volume() const
    {
        const TypeOf_Press_Start_Loop_Volume *value = static_cast<const TypeOf_Press_Start_Loop_Volume *>(GetAttributePointer(0xE2C8E1BFBFC78F5Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Press_Start_Loop_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Press_Start_Loop_Volume)));
    }

    bool Press_Start_Loop_Volume(int &) const;

    bool Press_Start_Loop_Volume(Attrib::TAttrib<int> &) const;

    bool Set_Press_Start_Loop_Volume(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_fehud &ConvertFromInstance(const Attrib::Instance &);

    static aud_fehud &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_FEHUD_H
