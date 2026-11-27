// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physics_speed_conservation: generated accessors for the "physics_speed_conservation" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SPEED_CONSERVATION_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SPEED_CONSERVATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/physics_manual.h"
namespace Attrib {
namespace Gen {

/// Tuning of how the board keeps its speed: gravity and the maximum gravity acceleration, the
/// maximum friction acceleration, the general (and negative general) conservation amounts, the
/// minimum speed and the coffin acceleration; held by Sk8::GlobalAttributeCollection
/// (physics_speed_conservation_default).
class physics_speed_conservation : private Attrib::Instance
{
    typedef float TypeOf_CoffinAcceleration;
    typedef float TypeOf_GeneralAmount;
    typedef float TypeOf_Gravity;
    typedef float TypeOf_MaxFrictionAcc;
    typedef float TypeOf_MaxGravityAcceleration;
    typedef float TypeOf_MinSpeed;
    typedef float TypeOf_NegativeGeneralAmount;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float NegativeGeneralAmount;
        float MinSpeed;
        float CoffinAcceleration;
        float GeneralAmount;
        float MaxGravityAcceleration;
        float Gravity;
        float MaxFrictionAcc;
    };

    // 0x830A2290
    static unsigned __int64 ClassKey()
    {
        return 0xA099C166F4BE639Full;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AAA88
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physics_speed_conservation");
    }

    static void operator delete(void *, void *);

    // 0x830AAB00
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physics_speed_conservation");
    }

    // 0x830AAB80
    physics_speed_conservation(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physics_speed_conservation(const Attrib::RefSpec &, unsigned int);

    physics_speed_conservation(const Attrib::Instance &);

    physics_speed_conservation(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2288
    ~physics_speed_conservation()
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

    const physics_speed_conservation &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physics_speed_conservation &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physics_speed_conservation &) const;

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

    // 0x82D71050
    const float &CoffinAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CoffinAcceleration;
    }

    bool CoffinAcceleration(float &) const;

    bool CoffinAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_CoffinAcceleration(const float &);

    // 0x82D71060
    const float &GeneralAmount() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GeneralAmount;
    }

    bool GeneralAmount(float &) const;

    bool GeneralAmount(Attrib::TAttrib<float> &) const;

    bool Set_GeneralAmount(const float &);

    // 0x82D71070
    const float &Gravity() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->Gravity;
    }

    bool Gravity(float &) const;

    bool Gravity(Attrib::TAttrib<float> &) const;

    bool Set_Gravity(const float &);

    const float &MaxFrictionAcc() const;

    bool MaxFrictionAcc(float &) const;

    bool MaxFrictionAcc(Attrib::TAttrib<float> &) const;

    bool Set_MaxFrictionAcc(const float &);

    // 0x82D71080
    const float &MaxGravityAcceleration() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxGravityAcceleration;
    }

    bool MaxGravityAcceleration(float &) const;

    bool MaxGravityAcceleration(Attrib::TAttrib<float> &) const;

    bool Set_MaxGravityAcceleration(const float &);

    const float &MinSpeed() const;

    bool MinSpeed(float &) const;

    bool MinSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MinSpeed(const float &);

    // 0x82D71090
    const float &NegativeGeneralAmount() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->NegativeGeneralAmount;
    }

    bool NegativeGeneralAmount(float &) const;

    bool NegativeGeneralAmount(Attrib::TAttrib<float> &) const;

    bool Set_NegativeGeneralAmount(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physics_speed_conservation &ConvertFromInstance(const Attrib::Instance &);

    static physics_speed_conservation &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICS_SPEED_CONSERVATION_H
