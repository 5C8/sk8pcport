// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_aems_rolling: generated accessors for the "aud_aems_rolling" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_AEMS_ROLLING_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_AEMS_ROLLING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/aud_grunts.h"
#include "generated/attribsys/classes/aud_reverb_hash.h"
#include "audio/splicer/splicemanager.h"
#include "audio/StateManager/statemgr_main.hpp"
#include "livingworld/rain/iroadterminator.h"
#line 18

namespace Attrib {
namespace Gen {

/// Tuning of the skateboard's rolling sound (AEMS): the maximum speed (MaxSpeed); read by the
/// Sk8::Audio::SFXObj_SkateBoard constructor.
class aud_aems_rolling : private Attrib::Instance
{
    typedef float TypeOf_MaxSpeed;

public:
    // 0x82917B40
    static unsigned __int64 ClassKey()
    {
        return 0x73DE8D0E9EFBB563ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_aems_rolling(unsigned __int64, unsigned int);

    aud_aems_rolling(const Attrib::RefSpec &, unsigned int);

    aud_aems_rolling(const Attrib::Instance &);

    // 0x82917AF0
    aud_aems_rolling(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x82917B30
    ~aud_aems_rolling()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82926078
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82917B38
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_aems_rolling &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_aems_rolling &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_aems_rolling &) const;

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

    // 0x82917B60
    const float &MaxSpeed(unsigned int index) const
    {
        const TypeOf_MaxSpeed *value = static_cast<const TypeOf_MaxSpeed *>(GetAttributePointer(0x4890392C91829954ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSpeed)));
    }

    bool MaxSpeed(float &, unsigned int) const;

    bool MaxSpeed(Attrib::TAttrib<float> &) const;

    unsigned int Num_MaxSpeed() const;

    bool Set_MaxSpeed(const float &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const aud_aems_rolling &ConvertFromInstance(const Attrib::Instance &);

    static aud_aems_rolling &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_AEMS_ROLLING_H
