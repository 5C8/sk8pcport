// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_mc_speechtuning: generated accessors for the "aud_mc_speechtuning" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_MC_SPEECHTUNING_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_MC_SPEECHTUNING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/voicereflections.h"
#include "challenge/challengestatus.h"

namespace Attrib {
namespace Gen {

/// Main cast speech tuning (kEnableMCSpeech; the pro skaters, Sk8::Audio::eMCSpeechCharacter): the
/// minimum line and trick scores for the big line and big trick seen speech, the Gonz gallery
/// distance and repeat time, the minimum time between events, the volume scaler, and the tuning of
/// each speech event (Event_Tuning: Sk8::Audio::MCSpeechRefSpec); created by
/// Sk8::Audio::Sk8SpeechSystem and Sk8::GlobalAttributeCollection (aud_mc_speechtuning_default),
/// read by Sk8SpeechSystem and Sk8::Audio::SFXObj_PlayerSpeech.
class aud_mc_speechtuning : private Attrib::Instance
{
    typedef Sk8::Audio::MCSpeechRefSpec TypeOf_Event_Tuning;
    typedef int TypeOf_GetMinLineScore;
    typedef int TypeOf_GetMinTrickScore;
    typedef float TypeOf_GonzGalleryDistance;
    typedef float TypeOf_GonzRepeatTime;
    typedef float TypeOf_Min_Time_Between_Events;
    typedef float TypeOf_Volume_Scaler;

public:
    // 0x828B87F0
    static unsigned __int64 ClassKey()
    {
        return 0x62BD79E5134EAD89ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ACAA8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_mc_speechtuning");
    }

    static void operator delete(void *, void *);

    // 0x830ACB20
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_mc_speechtuning");
    }

    // 0x830ACBA0
    aud_mc_speechtuning(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_mc_speechtuning(const Attrib::RefSpec &, unsigned int);

    aud_mc_speechtuning(const Attrib::Instance &);

    // 0x828B87A0
    aud_mc_speechtuning(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828B87E0
    ~aud_mc_speechtuning()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CC938
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828B87E8
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_mc_speechtuning &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_mc_speechtuning &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_mc_speechtuning &) const;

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

    // 0x828B8810
    const Sk8::Audio::MCSpeechRefSpec &Event_Tuning(unsigned int index) const
    {
        const TypeOf_Event_Tuning *value = static_cast<const TypeOf_Event_Tuning *>(GetAttributePointer(0x6921FD8EB71E5E8Full, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Event_Tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_Event_Tuning)));
    }

    bool Event_Tuning(Sk8::Audio::MCSpeechRefSpec &, unsigned int) const;

    bool Event_Tuning(Attrib::TAttrib<Sk8::Audio::MCSpeechRefSpec> &) const;

    // 0x828B8870
    unsigned int Num_Event_Tuning() const
    {
        return Get(0x6921FD8EB71E5E8Full).GetLength();
    }

    bool Set_Event_Tuning(const Sk8::Audio::MCSpeechRefSpec &, unsigned int);

    // 0x82907708
    const int &GetMinLineScore(unsigned int index) const
    {
        const TypeOf_GetMinLineScore *value = static_cast<const TypeOf_GetMinLineScore *>(GetAttributePointer(0xAFB98DED08EFC63Bull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GetMinLineScore *>(Attrib::DefaultDataArea(sizeof(TypeOf_GetMinLineScore)));
    }

    bool GetMinLineScore(int &, unsigned int) const;

    bool GetMinLineScore(Attrib::TAttrib<int> &) const;

    // 0x82907768
    unsigned int Num_GetMinLineScore() const
    {
        return Get(0xAFB98DED08EFC63Bull).GetLength();
    }

    bool Set_GetMinLineScore(const int &, unsigned int);

    // 0x829077D8
    const int &GetMinTrickScore(unsigned int index) const
    {
        const TypeOf_GetMinTrickScore *value = static_cast<const TypeOf_GetMinTrickScore *>(GetAttributePointer(0x6AA363EECC880C4Bull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GetMinTrickScore *>(Attrib::DefaultDataArea(sizeof(TypeOf_GetMinTrickScore)));
    }

    bool GetMinTrickScore(int &, unsigned int) const;

    bool GetMinTrickScore(Attrib::TAttrib<int> &) const;

    // 0x82907838
    unsigned int Num_GetMinTrickScore() const
    {
        return Get(0x6AA363EECC880C4Bull).GetLength();
    }

    bool Set_GetMinTrickScore(const int &, unsigned int);

    // 0x829078A8
    const float &GonzGalleryDistance() const
    {
        const TypeOf_GonzGalleryDistance *value = static_cast<const TypeOf_GonzGalleryDistance *>(GetAttributePointer(0xF10EF62B7CC92662ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GonzGalleryDistance *>(Attrib::DefaultDataArea(sizeof(TypeOf_GonzGalleryDistance)));
    }

    bool GonzGalleryDistance(float &) const;

    bool GonzGalleryDistance(Attrib::TAttrib<float> &) const;

    bool Set_GonzGalleryDistance(const float &);

    // 0x82907908
    const float &GonzRepeatTime() const
    {
        const TypeOf_GonzRepeatTime *value = static_cast<const TypeOf_GonzRepeatTime *>(GetAttributePointer(0x27E44398FCA65CDCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_GonzRepeatTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_GonzRepeatTime)));
    }

    bool GonzRepeatTime(float &) const;

    bool GonzRepeatTime(Attrib::TAttrib<float> &) const;

    bool Set_GonzRepeatTime(const float &);

    // 0x82907968
    const float &Min_Time_Between_Events() const
    {
        const TypeOf_Min_Time_Between_Events *value = static_cast<const TypeOf_Min_Time_Between_Events *>(GetAttributePointer(0x82B1B622ED8FCBFFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Min_Time_Between_Events *>(Attrib::DefaultDataArea(sizeof(TypeOf_Min_Time_Between_Events)));
    }

    bool Min_Time_Between_Events(float &) const;

    bool Min_Time_Between_Events(Attrib::TAttrib<float> &) const;

    bool Set_Min_Time_Between_Events(const float &);

    // 0x829079C8
    const float &Volume_Scaler() const
    {
        const TypeOf_Volume_Scaler *value = static_cast<const TypeOf_Volume_Scaler *>(GetAttributePointer(0x5FB10773981B7921ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Volume_Scaler *>(Attrib::DefaultDataArea(sizeof(TypeOf_Volume_Scaler)));
    }

    bool Volume_Scaler(float &) const;

    bool Volume_Scaler(Attrib::TAttrib<float> &) const;

    bool Set_Volume_Scaler(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_mc_speechtuning &ConvertFromInstance(const Attrib::Instance &);

    static aud_mc_speechtuning &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_MC_SPEECHTUNING_H
