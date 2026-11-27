// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_models: generated accessors for the "livingworld_models" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_MODELS_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_MODELS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "livingworld/datatypes.h"
#include "rw/math/vpu/vector3.h"
#include "generated/attribsys/classes/livingworld_hash.h"
namespace Attrib {
namespace Gen {

/// A Living World entity model: its file name, category, dimensions and colours, the LOD, line-of-
/// sight and opaque or transparent draw radii, the wheel radius, and the extended collision, load
/// and cell phone flags; read by Sk8::LivingWorld::CensusMan::SpawnByType.
class livingworld_models : private Attrib::Instance
{
    typedef float TypeOf_Close_Opaque_Radius;
    typedef float TypeOf_Close_Transparent_Radius;
    typedef Attrib::Types::Vector4 TypeOf_Colors1;
    typedef Attrib::Types::Vector4 TypeOf_Colors2;
    typedef bool TypeOf_Has_CellPhone;
    typedef float TypeOf_Hi_LOD_Radius;
    typedef float TypeOf_Hi_LOS_Radius;
    typedef float TypeOf_Lo_LOD_Radius;
    typedef float TypeOf_Lo_LOS_Radius;
    typedef bool TypeOf_Load_Model;
    typedef rw::math::vpu::Vector3 TypeOf_Model_Dimensions;
    typedef const char *TypeOf_Model_File_Name;
    typedef Sk8::LivingWorld::eLivingWorldModelCategory TypeOf_Model_Type;
    typedef float TypeOf_Opaque_Radius;
    typedef float TypeOf_Transparent_Radius;
    typedef bool TypeOf_Use_Extended_Collisions;
    typedef float TypeOf_Wheel_Radius;

public:
    // 0x82AC65B0
    static unsigned __int64 ClassKey()
    {
        return 0x4E740A6670F241A7ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82AD3EA0
    livingworld_models(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    // 0x829B2888
    livingworld_models(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    livingworld_models(const Attrib::Instance &);

    livingworld_models(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x829B28C8
    ~livingworld_models()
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

    const livingworld_models &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_models &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_models &) const;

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

    // 0x82E8C350
    const float &Close_Opaque_Radius() const
    {
        const TypeOf_Close_Opaque_Radius *value = static_cast<const TypeOf_Close_Opaque_Radius *>(GetAttributePointer(0x7AB41DDF2D6D45BAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Close_Opaque_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Close_Opaque_Radius)));
    }

    bool Close_Opaque_Radius(float &) const;

    bool Close_Opaque_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Close_Opaque_Radius(const float &);

    // 0x82E8C3B0
    const float &Close_Transparent_Radius() const
    {
        const TypeOf_Close_Transparent_Radius *value = static_cast<const TypeOf_Close_Transparent_Radius *>(GetAttributePointer(0x0D2F891CB0BFA5F4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Close_Transparent_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Close_Transparent_Radius)));
    }

    bool Close_Transparent_Radius(float &) const;

    bool Close_Transparent_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Close_Transparent_Radius(const float &);

    // 0x82E8C410
    const Attrib::Types::Vector4 &Colors1(unsigned int index) const
    {
        const TypeOf_Colors1 *value = static_cast<const TypeOf_Colors1 *>(GetAttributePointer(0xDF76D7D773857EDBull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Colors1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Colors1)));
    }

    bool Colors1(Attrib::Types::Vector4 &, unsigned int) const;

    bool Colors1(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    // 0x82B20000
    unsigned int Num_Colors1() const
    {
        return Get(0xDF76D7D773857EDBull).GetLength();
    }

    bool Set_Colors1(const Attrib::Types::Vector4 &, unsigned int);

    // 0x82E8C470
    const Attrib::Types::Vector4 &Colors2(unsigned int index) const
    {
        const TypeOf_Colors2 *value = static_cast<const TypeOf_Colors2 *>(GetAttributePointer(0x12026E2EED18CC8Dull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Colors2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Colors2)));
    }

    bool Colors2(Attrib::Types::Vector4 &, unsigned int) const;

    bool Colors2(Attrib::TAttrib<Attrib::Types::Vector4> &) const;

    // 0x82B20070
    unsigned int Num_Colors2() const
    {
        return Get(0x12026E2EED18CC8Dull).GetLength();
    }

    bool Set_Colors2(const Attrib::Types::Vector4 &, unsigned int);

    // 0x82B53CB8
    const bool &Has_CellPhone() const
    {
        const TypeOf_Has_CellPhone *value = static_cast<const TypeOf_Has_CellPhone *>(GetAttributePointer(0x87E5C06A86732D95ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Has_CellPhone *>(Attrib::DefaultDataArea(sizeof(TypeOf_Has_CellPhone)));
    }

    bool Has_CellPhone(bool &) const;

    bool Has_CellPhone(Attrib::TAttrib<bool> &) const;

    bool Set_Has_CellPhone(const bool &);

    // 0x82AC65D0
    const float &Hi_LOD_Radius() const
    {
        const TypeOf_Hi_LOD_Radius *value = static_cast<const TypeOf_Hi_LOD_Radius *>(GetAttributePointer(0x99DD8F0F82269171ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Hi_LOD_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Hi_LOD_Radius)));
    }

    bool Hi_LOD_Radius(float &) const;

    bool Hi_LOD_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Hi_LOD_Radius(const float &);

    // 0x82AC6630
    const float &Hi_LOS_Radius() const
    {
        const TypeOf_Hi_LOS_Radius *value = static_cast<const TypeOf_Hi_LOS_Radius *>(GetAttributePointer(0x1023CAADFC90B0A1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Hi_LOS_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Hi_LOS_Radius)));
    }

    bool Hi_LOS_Radius(float &) const;

    bool Hi_LOS_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Hi_LOS_Radius(const float &);

    // 0x82AC6690
    const float &Lo_LOD_Radius() const
    {
        const TypeOf_Lo_LOD_Radius *value = static_cast<const TypeOf_Lo_LOD_Radius *>(GetAttributePointer(0xF918C4555E23B93Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Lo_LOD_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Lo_LOD_Radius)));
    }

    bool Lo_LOD_Radius(float &) const;

    bool Lo_LOD_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Lo_LOD_Radius(const float &);

    // 0x82AC66F0
    const float &Lo_LOS_Radius() const
    {
        const TypeOf_Lo_LOS_Radius *value = static_cast<const TypeOf_Lo_LOS_Radius *>(GetAttributePointer(0x1B9D7CDEC5BAD784ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Lo_LOS_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Lo_LOS_Radius)));
    }

    bool Lo_LOS_Radius(float &) const;

    bool Lo_LOS_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Lo_LOS_Radius(const float &);

    // 0x82AC6750
    const bool &Load_Model() const
    {
        const TypeOf_Load_Model *value = static_cast<const TypeOf_Load_Model *>(GetAttributePointer(0xA75AF7F3CFABE6E1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Load_Model *>(Attrib::DefaultDataArea(sizeof(TypeOf_Load_Model)));
    }

    bool Load_Model(bool &) const;

    bool Load_Model(Attrib::TAttrib<bool> &) const;

    bool Set_Load_Model(const bool &);

    // 0x82B53D18
    const rw::math::vpu::Vector3 &Model_Dimensions() const
    {
        const TypeOf_Model_Dimensions *value = static_cast<const TypeOf_Model_Dimensions *>(GetAttributePointer(0xF983F2518B335286ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Model_Dimensions *>(Attrib::DefaultDataArea(sizeof(TypeOf_Model_Dimensions)));
    }

    bool Model_Dimensions(rw::math::vpu::Vector3 &) const;

    bool Model_Dimensions(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_Model_Dimensions(const rw::math::vpu::Vector3 &);

    // 0x82AC67B0
    const char *const &Model_File_Name() const
    {
        const TypeOf_Model_File_Name *value = static_cast<const TypeOf_Model_File_Name *>(GetAttributePointer(0x62F7C585686F3371ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Model_File_Name *>(Attrib::DefaultDataArea(sizeof(TypeOf_Model_File_Name)));
    }

    bool Model_File_Name(const char *&) const;

    bool Model_File_Name(Attrib::TAttrib<char const *> &) const;

    bool Set_Model_File_Name(const char *const &);

    // 0x829B28D0
    const Sk8::LivingWorld::eLivingWorldModelCategory &Model_Type() const
    {
        const TypeOf_Model_Type *value = static_cast<const TypeOf_Model_Type *>(GetAttributePointer(0xF6897CC7B637850Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Model_Type *>(Attrib::DefaultDataArea(sizeof(TypeOf_Model_Type)));
    }

    bool Model_Type(Sk8::LivingWorld::eLivingWorldModelCategory &) const;

    bool Model_Type(Attrib::TAttrib<enum Sk8::LivingWorld::eLivingWorldModelCategory> &) const;

    bool Set_Model_Type(const Sk8::LivingWorld::eLivingWorldModelCategory &);

    // 0x82E8C4D0
    const float &Opaque_Radius() const
    {
        const TypeOf_Opaque_Radius *value = static_cast<const TypeOf_Opaque_Radius *>(GetAttributePointer(0x4F0DF2BE24A4FA3Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Opaque_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Opaque_Radius)));
    }

    bool Opaque_Radius(float &) const;

    bool Opaque_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Opaque_Radius(const float &);

    // 0x82E8C530
    const float &Transparent_Radius() const
    {
        const TypeOf_Transparent_Radius *value = static_cast<const TypeOf_Transparent_Radius *>(GetAttributePointer(0x526DAC2D945BF8F9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Transparent_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Transparent_Radius)));
    }

    bool Transparent_Radius(float &) const;

    bool Transparent_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Transparent_Radius(const float &);

    // 0x82AC6810
    const bool &Use_Extended_Collisions() const
    {
        const TypeOf_Use_Extended_Collisions *value = static_cast<const TypeOf_Use_Extended_Collisions *>(GetAttributePointer(0xA98950FBA718DC07ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Use_Extended_Collisions *>(Attrib::DefaultDataArea(sizeof(TypeOf_Use_Extended_Collisions)));
    }

    bool Use_Extended_Collisions(bool &) const;

    bool Use_Extended_Collisions(Attrib::TAttrib<bool> &) const;

    bool Set_Use_Extended_Collisions(const bool &);

    // 0x82B53D78
    const float &Wheel_Radius() const
    {
        const TypeOf_Wheel_Radius *value = static_cast<const TypeOf_Wheel_Radius *>(GetAttributePointer(0xFD7A66142F16B9CCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Wheel_Radius *>(Attrib::DefaultDataArea(sizeof(TypeOf_Wheel_Radius)));
    }

    bool Wheel_Radius(float &) const;

    bool Wheel_Radius(Attrib::TAttrib<float> &) const;

    bool Set_Wheel_Radius(const float &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_models &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_models &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_MODELS_H
