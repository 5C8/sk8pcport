// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_mc_speechevent: generated accessors for the "aud_mc_speechevent" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_MC_SPEECHEVENT_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_MC_SPEECHEVENT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"

namespace Attrib {
namespace Gen {

/// One main cast speech event: its tuning (Params, a Sk8::Audio::tMCSpeechTuning); class key built
/// by Sk8::Audio::Sk8SpeechSystem (PlayMainCastSpeech, CheckForInterruptMC,
/// UpdateTuning(SPCHType_SK8_EventID)).
class aud_mc_speechevent : private Attrib::Instance
{
    typedef Sk8::Audio::tMCSpeechTuning TypeOf_Params;

public:
    // 0x828C8678
    static unsigned __int64 ClassKey()
    {
        return 0xA4830AAFC03D0B5Cull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_mc_speechevent(unsigned __int64, unsigned int);

    aud_mc_speechevent(const Attrib::RefSpec &, unsigned int);

    aud_mc_speechevent(const Attrib::Instance &);

    // 0x828C8628
    aud_mc_speechevent(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828C8668
    ~aud_mc_speechevent()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828D2020
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828C8670
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_mc_speechevent &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_mc_speechevent &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_mc_speechevent &) const;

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

    // 0x828C8698
    const Sk8::Audio::tMCSpeechTuning &Params() const
    {
        const TypeOf_Params *value = static_cast<const TypeOf_Params *>(GetAttributePointer(0x75E0969A8CEDB8EBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Params *>(Attrib::DefaultDataArea(sizeof(TypeOf_Params)));
    }

    bool Params(Sk8::Audio::tMCSpeechTuning &) const;

    bool Params(Attrib::TAttrib<Sk8::Audio::tMCSpeechTuning> &) const;

    bool Set_Params(const Sk8::Audio::tMCSpeechTuning &);

private:
    static unsigned int GetLayoutSize();

    static const aud_mc_speechevent &ConvertFromInstance(const Attrib::Instance &);

    static aud_mc_speechevent &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_MC_SPEECHEVENT_H
