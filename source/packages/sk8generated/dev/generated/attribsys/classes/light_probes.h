// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::light_probes: generated accessors for the "light_probes" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIGHT_PROBES_H
#define GENERATED_ATTRIBSYS_CLASSES_LIGHT_PROBES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "render/renderreflecttypes.h"

namespace Attrib {
namespace Gen {

/// Global scene lighting: the ambient colour and magnitude, the key, fill, rim and secondary
/// directional lights (Sk8::Render::cDirectionalLightData), the simple lights (cSimpleLightData)
/// and the overall directional magnitude scale; created by Sk8::Render::RenderMan, read by
/// RenderMan::UpdateLighting and Sk8::Render::cLightMan::UpdateGlobalLighting.
class light_probes : private Attrib::Instance
{
    typedef Attrib::Types::Vector4 TypeOf_ambient;
    typedef float TypeOf_ambient_magnitude;
    typedef Sk8::Render::cDirectionalLightData TypeOf_fill_light;
    typedef Sk8::Render::cDirectionalLightData TypeOf_key_light;
    typedef Sk8::Render::cSimpleLightData TypeOf_lights;
    typedef float TypeOf_overall_directional_magnitude_scale;
    typedef Sk8::Render::cDirectionalLightData TypeOf_rim_light;
    typedef Sk8::Render::cDirectionalLightData TypeOf_sec_light;

public:
    // 0x82EDD170
    static unsigned __int64 ClassKey()
    {
        return 0x0E902F3F038A483Cull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82EF2090
    light_probes(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    light_probes(const Attrib::RefSpec &, unsigned int);

    light_probes(const Attrib::Instance &);

    light_probes(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82EDD158
    ~light_probes()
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

    const light_probes &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const light_probes &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const light_probes &) const;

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

    // 0x82EDD190
    const Attrib::Types::Vector4 &ambient() const
    {
        const TypeOf_ambient *value = static_cast<const TypeOf_ambient *>(GetAttributePointer(0x1B34D44664756573ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ambient *>(Attrib::DefaultDataArea(sizeof(TypeOf_ambient)));
    }

    bool ambient(Attrib::Types::Vector4 &) const;

    bool ambient(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_ambient(const Attrib::Types::Vector4 &);

    // 0x82EDD240
    const float &ambient_magnitude() const
    {
        const TypeOf_ambient_magnitude *value = static_cast<const TypeOf_ambient_magnitude *>(GetAttributePointer(0x4684DF4B15B025F6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ambient_magnitude *>(Attrib::DefaultDataArea(sizeof(TypeOf_ambient_magnitude)));
    }

    bool ambient_magnitude(float &) const;

    bool ambient_magnitude(Attrib::TAttrib<float> &) const;

    bool Set_ambient_magnitude(const float &);

    // 0x82EDD2A0
    const Sk8::Render::cDirectionalLightData &fill_light() const
    {
        const TypeOf_fill_light *value = static_cast<const TypeOf_fill_light *>(GetAttributePointer(0xECCE91860D280BECull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_fill_light *>(Attrib::DefaultDataArea(sizeof(TypeOf_fill_light)));
    }

    bool fill_light(Sk8::Render::cDirectionalLightData &) const;

    bool fill_light(Attrib::TAttrib<Sk8::Render::cDirectionalLightData> &) const;

    bool Set_fill_light(const Sk8::Render::cDirectionalLightData &);

    // 0x82EDD300
    const Sk8::Render::cDirectionalLightData &key_light() const
    {
        const TypeOf_key_light *value = static_cast<const TypeOf_key_light *>(GetAttributePointer(0xB1261BB0C94BA9A1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_key_light *>(Attrib::DefaultDataArea(sizeof(TypeOf_key_light)));
    }

    bool key_light(Sk8::Render::cDirectionalLightData &) const;

    bool key_light(Attrib::TAttrib<Sk8::Render::cDirectionalLightData> &) const;

    bool Set_key_light(const Sk8::Render::cDirectionalLightData &);

    // 0x82EDD360
    const Sk8::Render::cSimpleLightData &lights(unsigned int index) const
    {
        const TypeOf_lights *value = static_cast<const TypeOf_lights *>(GetAttributePointer(0x6128A9BAA744D164ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_lights *>(Attrib::DefaultDataArea(sizeof(TypeOf_lights)));
    }

    bool lights(Sk8::Render::cSimpleLightData &, unsigned int) const;

    bool lights(Attrib::TAttrib<Sk8::Render::cSimpleLightData> &) const;

    // 0x82EDD3C0
    unsigned int Num_lights() const
    {
        return Get(0x6128A9BAA744D164ull).GetLength();
    }

    bool Set_lights(const Sk8::Render::cSimpleLightData &, unsigned int);

    // 0x82EDD430
    const float &overall_directional_magnitude_scale() const
    {
        const TypeOf_overall_directional_magnitude_scale *value = static_cast<const TypeOf_overall_directional_magnitude_scale *>(GetAttributePointer(0xDC323CC83E3E72C1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_overall_directional_magnitude_scale *>(Attrib::DefaultDataArea(sizeof(TypeOf_overall_directional_magnitude_scale)));
    }

    bool overall_directional_magnitude_scale(float &) const;

    bool overall_directional_magnitude_scale(Attrib::TAttrib<float> &) const;

    bool Set_overall_directional_magnitude_scale(const float &);

    // 0x82EDD490
    const Sk8::Render::cDirectionalLightData &rim_light() const
    {
        const TypeOf_rim_light *value = static_cast<const TypeOf_rim_light *>(GetAttributePointer(0xDCB0C194989F2F6Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_rim_light *>(Attrib::DefaultDataArea(sizeof(TypeOf_rim_light)));
    }

    bool rim_light(Sk8::Render::cDirectionalLightData &) const;

    bool rim_light(Attrib::TAttrib<Sk8::Render::cDirectionalLightData> &) const;

    bool Set_rim_light(const Sk8::Render::cDirectionalLightData &);

    // 0x82EDD4F0
    const Sk8::Render::cDirectionalLightData &sec_light() const
    {
        const TypeOf_sec_light *value = static_cast<const TypeOf_sec_light *>(GetAttributePointer(0xBFA87E9115ADE68Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_sec_light *>(Attrib::DefaultDataArea(sizeof(TypeOf_sec_light)));
    }

    bool sec_light(Sk8::Render::cDirectionalLightData &) const;

    bool sec_light(Attrib::TAttrib<Sk8::Render::cDirectionalLightData> &) const;

    bool Set_sec_light(const Sk8::Render::cDirectionalLightData &);

private:
    static unsigned int GetLayoutSize();

    static const light_probes &ConvertFromInstance(const Attrib::Instance &);

    static light_probes &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIGHT_PROBES_H
