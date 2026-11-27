// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::scoring_general: generated accessors for the "scoring_general" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_SCORING_GENERAL_H
#define GENERATED_ATTRIBSYS_CLASSES_SCORING_GENERAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// General scoring settings: the line timer (maximum seconds, seconds rewarded per point) and the
/// board flip, player flip and player twist recognition allowances; held by
/// Sk8::GlobalAttributeCollection (scoring_general_default), the line timer read by
/// Sk8::Score::LineScorer::AddSequence.
class scoring_general : private Attrib::Instance
{
    typedef short TypeOf_BoardFlipRecognitionAllowance;
    typedef float TypeOf_LineTimerMaxSeconds;
    typedef float TypeOf_LineTimerSecondsRewarderPerPoint;
    typedef short TypeOf_PlayerFlipRecognitionAllowance;
    typedef short TypeOf_PlayerTwistRecognitionAllowance;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        short PlayerTwistRecognitionAllowance;
        short BoardFlipRecognitionAllowance;
        short PlayerFlipRecognitionAllowance;
    };

    // 0x830A25B0
    static unsigned __int64 ClassKey()
    {
        return 0x1DCC22E6719A5C48ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AD798
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::scoring_general");
    }

    static void operator delete(void *, void *);

    // 0x830AD810
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::scoring_general");
    }

    // 0x830AD890
    scoring_general(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    scoring_general(const Attrib::RefSpec &, unsigned int);

    scoring_general(const Attrib::Instance &);

    scoring_general(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A25A8
    ~scoring_general()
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

    const scoring_general &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const scoring_general &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const scoring_general &) const;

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

    // 0x82D564F0
    const short &BoardFlipRecognitionAllowance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BoardFlipRecognitionAllowance;
    }

    bool BoardFlipRecognitionAllowance(short &) const;

    bool BoardFlipRecognitionAllowance(Attrib::TAttrib<short> &) const;

    bool Set_BoardFlipRecognitionAllowance(const short &);

    // 0x82F7F9E0
    const float &LineTimerMaxSeconds() const
    {
        const TypeOf_LineTimerMaxSeconds *value = static_cast<const TypeOf_LineTimerMaxSeconds *>(GetAttributePointer(0x626722B60D882DA8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LineTimerMaxSeconds *>(Attrib::DefaultDataArea(sizeof(TypeOf_LineTimerMaxSeconds)));
    }

    bool LineTimerMaxSeconds(float &) const;

    bool LineTimerMaxSeconds(Attrib::TAttrib<float> &) const;

    bool Set_LineTimerMaxSeconds(const float &);

    // 0x82F7FA40
    const float &LineTimerSecondsRewarderPerPoint() const
    {
        const TypeOf_LineTimerSecondsRewarderPerPoint *value = static_cast<const TypeOf_LineTimerSecondsRewarderPerPoint *>(GetAttributePointer(0x7E90E653CF6C2ACFull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LineTimerSecondsRewarderPerPoint *>(Attrib::DefaultDataArea(sizeof(TypeOf_LineTimerSecondsRewarderPerPoint)));
    }

    bool LineTimerSecondsRewarderPerPoint(float &) const;

    bool LineTimerSecondsRewarderPerPoint(Attrib::TAttrib<float> &) const;

    bool Set_LineTimerSecondsRewarderPerPoint(const float &);

    // 0x82D56500
    const short &PlayerFlipRecognitionAllowance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PlayerFlipRecognitionAllowance;
    }

    bool PlayerFlipRecognitionAllowance(short &) const;

    bool PlayerFlipRecognitionAllowance(Attrib::TAttrib<short> &) const;

    bool Set_PlayerFlipRecognitionAllowance(const short &);

    // 0x82D56510
    const short &PlayerTwistRecognitionAllowance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->PlayerTwistRecognitionAllowance;
    }

    bool PlayerTwistRecognitionAllowance(short &) const;

    bool PlayerTwistRecognitionAllowance(Attrib::TAttrib<short> &) const;

    bool Set_PlayerTwistRecognitionAllowance(const short &);

private:
    static unsigned int GetLayoutSize();

    static const scoring_general &ConvertFromInstance(const Attrib::Instance &);

    static scoring_general &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_SCORING_GENERAL_H
