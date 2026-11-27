// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_speech: generated accessors for the "aud_speech" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_SPEECH_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_SPEECH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"

namespace Attrib {
namespace Gen {

/// Speech setup: the living world and main cast character maps (Sk8::Audio::LWSpeechMap,
/// MCSpeechMap: voice of each speech character), the player grunt index and number of random
/// grunts, the special announcer voice's delay and rear volume, and the conversation lengths of the
/// Converse behaviour; created by Sk8::Audio::AudioSystem::Initialize and
/// Sk8::GlobalAttributeCollection (aud_speech_default), read by Sk8::Audio::AudioSystem,
/// Sk8::Audio::Sk8SpeechSystem and Sk8::Behaviours::Converse.
class aud_speech : private Attrib::Instance
{
    typedef int TypeOf_Announcer_Delay_Time;
    typedef float TypeOf_Announcer_Rear_Volume;
    typedef float TypeOf_ConversationLengths;
    typedef Sk8::Audio::LWSpeechMap TypeOf_LW_Character_Map;
    typedef Sk8::Audio::MCSpeechMap TypeOf_MC_Character_Map;
    typedef int TypeOf_Player_Grunt_Index;
    typedef int TypeOf_Player_Grunt_Num_Rands;

public:
    // 0x828BB5A8
    static unsigned __int64 ClassKey()
    {
        return 0xB29C3B2C13D96482ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AD068
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_speech");
    }

    static void operator delete(void *, void *);

    // 0x830AD0E0
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_speech");
    }

    // 0x830AD160
    aud_speech(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_speech(const Attrib::RefSpec &, unsigned int);

    aud_speech(const Attrib::Instance &);

    // 0x828BB558
    aud_speech(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828BB598
    ~aud_speech()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CCEB0
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828BB5A0
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_speech &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_speech &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_speech &) const;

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

    // 0x828BB5C8
    const int &Announcer_Delay_Time() const
    {
        const TypeOf_Announcer_Delay_Time *value = static_cast<const TypeOf_Announcer_Delay_Time *>(GetAttributePointer(0x8D96EB0CD8BB19ADull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Announcer_Delay_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Announcer_Delay_Time)));
    }

    bool Announcer_Delay_Time(int &) const;

    bool Announcer_Delay_Time(Attrib::TAttrib<int> &) const;

    bool Set_Announcer_Delay_Time(const int &);

    // 0x828BB628
    const float &Announcer_Rear_Volume() const
    {
        const TypeOf_Announcer_Rear_Volume *value = static_cast<const TypeOf_Announcer_Rear_Volume *>(GetAttributePointer(0x3444C4FA2FE8F62Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Announcer_Rear_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Announcer_Rear_Volume)));
    }

    bool Announcer_Rear_Volume(float &) const;

    bool Announcer_Rear_Volume(Attrib::TAttrib<float> &) const;

    bool Set_Announcer_Rear_Volume(const float &);

    // 0x82B75A28
    const float &ConversationLengths(unsigned int index) const
    {
        const TypeOf_ConversationLengths *value = static_cast<const TypeOf_ConversationLengths *>(GetAttributePointer(0xBA7F8A548850DCE4ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ConversationLengths *>(Attrib::DefaultDataArea(sizeof(TypeOf_ConversationLengths)));
    }

    bool ConversationLengths(float &, unsigned int) const;

    bool ConversationLengths(Attrib::TAttrib<float> &) const;

    unsigned int Num_ConversationLengths() const;

    bool Set_ConversationLengths(const float &, unsigned int);

    // 0x828BB688
    const Sk8::Audio::LWSpeechMap &LW_Character_Map(unsigned int index) const
    {
        const TypeOf_LW_Character_Map *value = static_cast<const TypeOf_LW_Character_Map *>(GetAttributePointer(0x3D0768E11DCC5486ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LW_Character_Map *>(Attrib::DefaultDataArea(sizeof(TypeOf_LW_Character_Map)));
    }

    bool LW_Character_Map(Sk8::Audio::LWSpeechMap &, unsigned int) const;

    bool LW_Character_Map(Attrib::TAttrib<Sk8::Audio::LWSpeechMap> &) const;

    // 0x828BB6E8
    unsigned int Num_LW_Character_Map() const
    {
        return Get(0x3D0768E11DCC5486ull).GetLength();
    }

    bool Set_LW_Character_Map(const Sk8::Audio::LWSpeechMap &, unsigned int);

    // 0x828BB758
    const Sk8::Audio::MCSpeechMap &MC_Character_Map(unsigned int index) const
    {
        const TypeOf_MC_Character_Map *value = static_cast<const TypeOf_MC_Character_Map *>(GetAttributePointer(0x2FF5AA5D715E3824ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MC_Character_Map *>(Attrib::DefaultDataArea(sizeof(TypeOf_MC_Character_Map)));
    }

    bool MC_Character_Map(Sk8::Audio::MCSpeechMap &, unsigned int) const;

    bool MC_Character_Map(Attrib::TAttrib<Sk8::Audio::MCSpeechMap> &) const;

    // 0x828BB7B8
    unsigned int Num_MC_Character_Map() const
    {
        return Get(0x2FF5AA5D715E3824ull).GetLength();
    }

    bool Set_MC_Character_Map(const Sk8::Audio::MCSpeechMap &, unsigned int);

    // 0x82909298
    const int &Player_Grunt_Index() const
    {
        const TypeOf_Player_Grunt_Index *value = static_cast<const TypeOf_Player_Grunt_Index *>(GetAttributePointer(0x6F939CD9609D1F01ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Player_Grunt_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Player_Grunt_Index)));
    }

    bool Player_Grunt_Index(int &) const;

    bool Player_Grunt_Index(Attrib::TAttrib<int> &) const;

    bool Set_Player_Grunt_Index(const int &);

    // 0x829092F8
    const int &Player_Grunt_Num_Rands() const
    {
        const TypeOf_Player_Grunt_Num_Rands *value = static_cast<const TypeOf_Player_Grunt_Num_Rands *>(GetAttributePointer(0xFE13A211CF3C8F7Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Player_Grunt_Num_Rands *>(Attrib::DefaultDataArea(sizeof(TypeOf_Player_Grunt_Num_Rands)));
    }

    bool Player_Grunt_Num_Rands(int &) const;

    bool Player_Grunt_Num_Rands(Attrib::TAttrib<int> &) const;

    bool Set_Player_Grunt_Num_Rands(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_speech &ConvertFromInstance(const Attrib::Instance &);

    static aud_speech &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_SPEECH_H
