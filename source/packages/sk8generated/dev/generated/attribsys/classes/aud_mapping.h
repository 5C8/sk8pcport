// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_mapping: generated accessors for the "aud_mapping" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_MAPPING_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_MAPPING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "command/commanddata.h"

namespace Attrib {
namespace Gen {

/// Audio surface mapping (sfx_map, a Sk8::AudioSurfaceMap): the footstep, grind, ollie and land,
/// power slide, rolling and stopping materials, hardness and seam type of each audio material type;
/// read by the Sk8::Audio::AudioSystem material lookups (GetFootStepMaterial, GetGrindMaterial,
/// ...), class key built by the AudioSystem and Sk8::Input::RumbleDataMapper constructors.
class aud_mapping : private Attrib::Instance
{
    typedef Sk8::AudioSurfaceMap TypeOf_sfx_map;

public:
    // 0x828BB078
    static unsigned __int64 ClassKey()
    {
        return 0x1D03DAB67062B474ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_mapping(unsigned __int64, unsigned int);

    aud_mapping(const Attrib::RefSpec &, unsigned int);

    aud_mapping(const Attrib::Instance &);

    // 0x828BB028
    aud_mapping(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828BB068
    ~aud_mapping()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CCDF0
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828BB070
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_mapping &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_mapping &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_mapping &) const;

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

    // 0x828BB098
    const Sk8::AudioSurfaceMap &sfx_map(unsigned int index) const
    {
        const TypeOf_sfx_map *value = static_cast<const TypeOf_sfx_map *>(GetAttributePointer(0x4CA607558B1CF440ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_sfx_map *>(Attrib::DefaultDataArea(sizeof(TypeOf_sfx_map)));
    }

    bool sfx_map(Sk8::AudioSurfaceMap &, unsigned int) const;

    bool sfx_map(Attrib::TAttrib<Sk8::AudioSurfaceMap> &) const;

    unsigned int Num_sfx_map() const;

    bool Set_sfx_map(const Sk8::AudioSurfaceMap &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const aud_mapping &ConvertFromInstance(const Attrib::Instance &);

    static aud_mapping &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_MAPPING_H
