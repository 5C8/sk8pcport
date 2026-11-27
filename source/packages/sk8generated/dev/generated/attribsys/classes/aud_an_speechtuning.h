// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_an_speechtuning: generated accessors for the "aud_an_speechtuning" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_AN_SPEECHTUNING_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_AN_SPEECHTUNING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/voicereflections.h"
#include "challenge/challengestatus.h"
#include "generated/attribsys/classes/aud_an_speechtuning_hash.h"
#include "generated/attribsys/classes/aud_cm_speechtuning_hash.h"
#include "generated/attribsys/classes/aud_fehud_hash.h"
#include "generated/attribsys/classes/aud_lw_speechtuning_hash.h"
#include "generated/attribsys/classes/aud_mc_speechtuning_hash.h"
#include "generated/attribsys/classes/aud_speech_hash.h"
namespace Attrib {
namespace Gen {

/// Announcer speech tuning (kEnableANSpeech; the announcer's speech events are SPCHType_3_EventID):
/// the minimum trick scores for community and X Games events, the no-lead-change times of contests
/// and X Games events (read by Sk8::Audio::Sk8SpeechSystem::CheckForTimedEvents), and the tuning of
/// each speech event (Event_Tuning: Sk8::Audio::ANSpeechRefSpec, an event and its tuning
/// collection); created by Sk8::Audio::Sk8SpeechSystem and Sk8::GlobalAttributeCollection
/// (aud_an_speechtuning_default).
class aud_an_speechtuning : private Attrib::Instance
{
    typedef float TypeOf_Community_Trick_Score_Min;
    typedef float TypeOf_Contest_NoLeadChange_Time;
    typedef Sk8::Audio::ANSpeechRefSpec TypeOf_Event_Tuning;
    typedef float TypeOf_XGames_NoLeadChange_Time;
    typedef float TypeOf_XGames_Trick_Score_Min;

public:
    // 0x828B8C50
    static unsigned __int64 ClassKey()
    {
        return 0x8500343A0B83D289ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ACD88
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_an_speechtuning");
    }

    static void operator delete(void *, void *);

    // 0x830ACE00
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_an_speechtuning");
    }

    // 0x830ACE80
    aud_an_speechtuning(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_an_speechtuning(const Attrib::RefSpec &, unsigned int);

    aud_an_speechtuning(const Attrib::Instance &);

    // 0x828B8C00
    aud_an_speechtuning(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828B8C40
    ~aud_an_speechtuning()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CC9F8
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828B8C48
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_an_speechtuning &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_an_speechtuning &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_an_speechtuning &) const;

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

    const float &Community_Trick_Score_Min() const;

    bool Community_Trick_Score_Min(float &) const;

    bool Community_Trick_Score_Min(Attrib::TAttrib<float> &) const;

    bool Set_Community_Trick_Score_Min(const float &);

    // 0x828B8C70
    const float &Contest_NoLeadChange_Time() const
    {
        const TypeOf_Contest_NoLeadChange_Time *value = static_cast<const TypeOf_Contest_NoLeadChange_Time *>(GetAttributePointer(0x2BC6B4DCB13F1E70ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Contest_NoLeadChange_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Contest_NoLeadChange_Time)));
    }

    bool Contest_NoLeadChange_Time(float &) const;

    bool Contest_NoLeadChange_Time(Attrib::TAttrib<float> &) const;

    bool Set_Contest_NoLeadChange_Time(const float &);

    // 0x828B8CD0
    const Sk8::Audio::ANSpeechRefSpec &Event_Tuning(unsigned int index) const
    {
        const TypeOf_Event_Tuning *value = static_cast<const TypeOf_Event_Tuning *>(GetAttributePointer(0x6921FD8EB71E5E8Full, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Event_Tuning *>(Attrib::DefaultDataArea(sizeof(TypeOf_Event_Tuning)));
    }

    bool Event_Tuning(Sk8::Audio::ANSpeechRefSpec &, unsigned int) const;

    bool Event_Tuning(Attrib::TAttrib<Sk8::Audio::ANSpeechRefSpec> &) const;

    // 0x828B8D30
    unsigned int Num_Event_Tuning() const
    {
        return Get(0x6921FD8EB71E5E8Full).GetLength();
    }

    bool Set_Event_Tuning(const Sk8::Audio::ANSpeechRefSpec &, unsigned int);

    // 0x828B8DA0
    const float &XGames_NoLeadChange_Time() const
    {
        const TypeOf_XGames_NoLeadChange_Time *value = static_cast<const TypeOf_XGames_NoLeadChange_Time *>(GetAttributePointer(0x3922E8559BF9470Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_XGames_NoLeadChange_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_XGames_NoLeadChange_Time)));
    }

    bool XGames_NoLeadChange_Time(float &) const;

    bool XGames_NoLeadChange_Time(Attrib::TAttrib<float> &) const;

    bool Set_XGames_NoLeadChange_Time(const float &);

    const float &XGames_Trick_Score_Min() const;

    bool XGames_Trick_Score_Min(float &) const;

    bool XGames_Trick_Score_Min(Attrib::TAttrib<float> &) const;

    bool Set_XGames_Trick_Score_Min(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_an_speechtuning &ConvertFromInstance(const Attrib::Instance &);

    static aud_an_speechtuning &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_AN_SPEECHTUNING_H
