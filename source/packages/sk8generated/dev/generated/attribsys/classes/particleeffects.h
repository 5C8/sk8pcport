// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::particleeffects: generated accessors for the "particleeffects" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PARTICLEEFFECTS_H
#define GENERATED_ATTRIBSYS_CLASSES_PARTICLEEFFECTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "presentation/particle/particleenums.h"
#include "rw/math/vpu/vector4.h"

namespace Attrib {
namespace Gen {

/// One preloaded particle effect: its effect index (Sk8::Particle::eParticleDef), life time,
/// diffuse tint and transparency; class key built by
/// Sk8::Particle::cParticleDefManager::InitPreloadedParticleEffects (which reads effectindex and
/// life_time) and the Sk8::Particle::cParticleManager constructor.
class particleeffects : private Attrib::Instance
{
    typedef Attrib::Types::Vector4 TypeOf_diffuse_tint;
    typedef Sk8::Particle::eParticleDef TypeOf_effectindex;
    typedef const char *TypeOf_EffectName;
    typedef float TypeOf_life_time;
    typedef rw::math::vpu::Vector4 TypeOf_transparency;

public:
    // 0x82E3B958
    static unsigned __int64 ClassKey()
    {
        return 0x492ACCE7FBC7CFDFull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82E3D998
    particleeffects(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    particleeffects(const Attrib::RefSpec &, unsigned int);

    particleeffects(const Attrib::Instance &);

    particleeffects(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82E3B950
    ~particleeffects()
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

    const particleeffects &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const particleeffects &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const particleeffects &) const;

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

    const Attrib::Types::Vector4 &diffuse_tint() const;

    bool diffuse_tint(Attrib::Types::Vector4 &) const;

    bool diffuse_tint(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    bool Set_diffuse_tint(const Attrib::Types::Vector4 &);

    // 0x82E3B978
    const Sk8::Particle::eParticleDef &effectindex() const
    {
        const TypeOf_effectindex *value = static_cast<const TypeOf_effectindex *>(GetAttributePointer(0x88DAC67F10342449ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_effectindex *>(Attrib::DefaultDataArea(sizeof(TypeOf_effectindex)));
    }

    bool effectindex(Sk8::Particle::eParticleDef &) const;

    bool effectindex(Attrib::TAttrib<enum Sk8::Particle::eParticleDef> &) const;

    bool Set_effectindex(const Sk8::Particle::eParticleDef &);

    // 0x82E3B9D8
    const char *const &EffectName() const
    {
        const TypeOf_EffectName *value = static_cast<const TypeOf_EffectName *>(GetAttributePointer(0x634DE91DCFFC56BEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_EffectName *>(Attrib::DefaultDataArea(sizeof(TypeOf_EffectName)));
    }

    bool EffectName(const char *&) const;

    bool EffectName(Attrib::TAttrib<char const *> &) const;

    bool Set_EffectName(const char *const &);

    // 0x82E3BA38
    const float &life_time() const
    {
        const TypeOf_life_time *value = static_cast<const TypeOf_life_time *>(GetAttributePointer(0xC3EA65B4E34349A9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_life_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_life_time)));
    }

    bool life_time(float &) const;

    bool life_time(Attrib::TAttrib<float> &) const;

    bool Set_life_time(const float &);

    const rw::math::vpu::Vector4 &transparency() const;

    bool transparency(rw::math::vpu::Vector4 &) const;

    bool transparency(Attrib::TAttrib<rw::math::vpu::Vector4> &) const;

    bool Set_transparency(const rw::math::vpu::Vector4 &);

private:
    static unsigned int GetLayoutSize();

    static const particleeffects &ConvertFromInstance(const Attrib::Instance &);

    static particleeffects &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PARTICLEEFFECTS_H
