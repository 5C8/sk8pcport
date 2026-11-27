// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_entity_headtracking: generated accessors for the "livingworld_entity_headtracking" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_HEADTRACKING_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_HEADTRACKING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "challenge/locationparser.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "state/statefactory.h"
#include "livingworld/spatialadjust/livingworldspatialadjust.h"
namespace Attrib {
namespace Gen {

/// Whether a living-world entity tracks targets with its head (DoHeadTracking); read by
/// Sk8::LivingWorld::cLivingWorldHeadTracking::IsHeadTracking.
class livingworld_entity_headtracking : private Attrib::Instance
{
    typedef bool TypeOf_DoHeadTracking;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    livingworld_entity_headtracking(unsigned __int64, unsigned int);

    // 0x82AC7378
    livingworld_entity_headtracking(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    livingworld_entity_headtracking(const Attrib::Instance &);

    livingworld_entity_headtracking(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82AC73B8
    ~livingworld_entity_headtracking()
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

    const livingworld_entity_headtracking &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_entity_headtracking &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_entity_headtracking &) const;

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

    // 0x82AC73C0
    const bool &DoHeadTracking() const
    {
        const TypeOf_DoHeadTracking *value = static_cast<const TypeOf_DoHeadTracking *>(GetAttributePointer(0xC518C7E7445ED8E7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DoHeadTracking *>(Attrib::DefaultDataArea(sizeof(TypeOf_DoHeadTracking)));
    }

    bool DoHeadTracking(bool &) const;

    bool DoHeadTracking(Attrib::TAttrib<bool> &) const;

    bool Set_DoHeadTracking(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_entity_headtracking &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_entity_headtracking &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_ENTITY_HEADTRACKING_H
