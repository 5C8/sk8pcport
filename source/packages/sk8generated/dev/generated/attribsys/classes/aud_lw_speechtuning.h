// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_lw_speechtuning: generated accessors for the "aud_lw_speechtuning" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_LW_SPEECHTUNING_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_LW_SPEECHTUNING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/voicereflections.h"
#include "challenge/challengestatus.h"

namespace Attrib {
namespace Gen {

/// Living world speech tuning (kEnableLWSpeech; pedestrians, security and photographers,
/// Sk8::Audio::eLWSpeechCharacter): the conversation state, photographer idle and radio chatter
/// repeat times, the photographer greet distance, the very positive spectate score, and the tuning
/// of each speech event (Event_Tuning: Sk8::Audio::LWSpeechRefSpec); created by
/// Sk8::Audio::Sk8SpeechSystem and Sk8::GlobalAttributeCollection (aud_lw_speechtuning_default),
/// read by Sk8::Audio::SFXObj_PedestrianSpeech::UpdateSpeech.
class aud_lw_speechtuning : private Attrib::Instance
{
    typedef float TypeOf_ConversationStateRepeatTime;
    typedef Sk8::Audio::LWSpeechRefSpec TypeOf_Event_Tuning;
    typedef float TypeOf_Photographer_Greet_Distance;
    typedef float TypeOf_Photographer_Idle_Repeat_Time;
    typedef float TypeOf_RadioChatter_RepeatTime;
    typedef float TypeOf_Spectate_Very_Positive_Score;

public:
    // 0x828B86B0
    static unsigned __int64 ClassKey()
    {
        return 0x939145C7117673A2ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ACC18
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_lw_speechtuning");
    }

    static void operator delete(void *, void *);

    // 0x830ACC90
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_lw_speechtuning");
    }

    // 0x830ACD10
    aud_lw_speechtuning(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_lw_speechtuning(const Attrib::RefSpec &, unsigned int);

    aud_lw_speechtuning(const Attrib::Instance &);

    // 0x828B8660
    aud_lw_speechtuning(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828B86A0
    ~aud_lw_speechtuning()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CC8D8
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828B86A8
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_lw_speechtuning &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_lw_speechtuning &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_lw_speechtuning &) const;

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

    // 0x829075E8
    const float &ConversationStateRepeatTime() const
    {
        const TypeOf_ConversationStateRepeatTime *value = static_cast<const TypeOf_ConversationStateRepeatTime *>(GetAttributePointer(0x6F9C71DFE4E69FECull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ConversationStateRepeatTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_ConversationStateRepeatTime)));
    }

    bool ConversationStateRepeatTime(float &) const;

    bool ConversationStateRepeatTime(Attrib::TAttrib<float> &) const;

    bool Set_ConversationStateRepeatTime(const float &);

    // 0x828B86D0
    const Sk8::Audio::LWSpeechRefSpec &Event_Tuning(unsigned int index) const
    {
        const TypeOf_Event_Tuning *value = static_cast<const TypeOf_Event_Tuning *>(GetAttributePointer(0x6921FD8EB71E5E8Full, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Event_Tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_Event_Tuning)));
    }

    bool Event_Tuning(Sk8::Audio::LWSpeechRefSpec &, unsigned int) const;

    bool Event_Tuning(Attrib::TAttrib<Sk8::Audio::LWSpeechRefSpec> &) const;

    // 0x828B8730
    unsigned int Num_Event_Tuning() const
    {
        return Get(0x6921FD8EB71E5E8Full).GetLength();
    }

    bool Set_Event_Tuning(const Sk8::Audio::LWSpeechRefSpec &, unsigned int);

    const float &Photographer_Greet_Distance() const;

    bool Photographer_Greet_Distance(float &) const;

    bool Photographer_Greet_Distance(Attrib::TAttrib<float> &) const;

    bool Set_Photographer_Greet_Distance(const float &);

    // 0x82907648
    const float &Photographer_Idle_Repeat_Time() const
    {
        const TypeOf_Photographer_Idle_Repeat_Time *value = static_cast<const TypeOf_Photographer_Idle_Repeat_Time *>(GetAttributePointer(0xBFE0A9B3994B9BA8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Photographer_Idle_Repeat_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Photographer_Idle_Repeat_Time)));
    }

    bool Photographer_Idle_Repeat_Time(float &) const;

    bool Photographer_Idle_Repeat_Time(Attrib::TAttrib<float> &) const;

    bool Set_Photographer_Idle_Repeat_Time(const float &);

    // 0x829076A8
    const float &RadioChatter_RepeatTime() const
    {
        const TypeOf_RadioChatter_RepeatTime *value = static_cast<const TypeOf_RadioChatter_RepeatTime *>(GetAttributePointer(0xBE711FE9CF99639Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RadioChatter_RepeatTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_RadioChatter_RepeatTime)));
    }

    bool RadioChatter_RepeatTime(float &) const;

    bool RadioChatter_RepeatTime(Attrib::TAttrib<float> &) const;

    bool Set_RadioChatter_RepeatTime(const float &);

    const float &Spectate_Very_Positive_Score() const;

    bool Spectate_Very_Positive_Score(float &) const;

    bool Spectate_Very_Positive_Score(Attrib::TAttrib<float> &) const;

    bool Set_Spectate_Very_Positive_Score(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_lw_speechtuning &ConvertFromInstance(const Attrib::Instance &);

    static aud_lw_speechtuning &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_LW_SPEECHTUNING_H
