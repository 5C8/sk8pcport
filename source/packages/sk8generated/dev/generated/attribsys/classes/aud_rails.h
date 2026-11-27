// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_rails: generated accessors for the "aud_rails" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_RAILS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_RAILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Audio tuning of rail grinds: enter, exit, slide and sweetener volumes per level, contact
/// intensities and the maximum speed, with debug rail and grind types; read by
/// Sk8::Audio::SFXObj_Rail.
class aud_rails : private Attrib::Instance
{
    typedef int TypeOf_Debug_GrindType;
    typedef int TypeOf_Debug_RailType;
    typedef float TypeOf_EnterVol0;
    typedef float TypeOf_EnterVol1;
    typedef float TypeOf_EnterVol2;
    typedef float TypeOf_ExitVol0;
    typedef float TypeOf_ExitVol1;
    typedef float TypeOf_ExitVol2;
    typedef float TypeOf_MaxSpeed;
    typedef float TypeOf_RailContactHighIntensity;
    typedef float TypeOf_RailContactMaxIntensity;
    typedef float TypeOf_RailVol0;
    typedef float TypeOf_RailVol1;
    typedef float TypeOf_RailVol2;
    typedef float TypeOf_SweetenerVol0;
    typedef float TypeOf_SweetenerVol1;
    typedef float TypeOf_SweetenerVol2;

public:
    // 0x82912350
    static unsigned __int64 ClassKey()
    {
        return 0x049861E8F9A8D16Bull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ACEF8
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_rails");
    }

    static void operator delete(void *, void *);

    // 0x830ACF70
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_rails");
    }

    // 0x830ACFF0
    aud_rails(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_rails(const Attrib::RefSpec &, unsigned int);

    aud_rails(const Attrib::Instance &);

    // 0x82912300
    aud_rails(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x82912340
    ~aud_rails()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82924E30
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82912348
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_rails &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_rails &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_rails &) const;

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

    // 0x82912370
    const int &Debug_GrindType() const
    {
        const TypeOf_Debug_GrindType *value = static_cast<const TypeOf_Debug_GrindType *>(GetAttributePointer(0x6710834AD5E0847Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Debug_GrindType *>(Attrib::DefaultDataArea(sizeof(TypeOf_Debug_GrindType)));
    }

    bool Debug_GrindType(int &) const;

    bool Debug_GrindType(Attrib::TAttrib<int> &) const;

    bool Set_Debug_GrindType(const int &);

    // 0x829123D0
    const int &Debug_RailType() const
    {
        const TypeOf_Debug_RailType *value = static_cast<const TypeOf_Debug_RailType *>(GetAttributePointer(0xEFE14F97F7F8FF18ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Debug_RailType *>(Attrib::DefaultDataArea(sizeof(TypeOf_Debug_RailType)));
    }

    bool Debug_RailType(int &) const;

    bool Debug_RailType(Attrib::TAttrib<int> &) const;

    bool Set_Debug_RailType(const int &);

    // 0x82912430
    const float &EnterVol0(unsigned int index) const
    {
        const TypeOf_EnterVol0 *value = static_cast<const TypeOf_EnterVol0 *>(GetAttributePointer(0x3D63FBC14F6A6CEAull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_EnterVol0 *>(Attrib::DefaultDataArea(sizeof(TypeOf_EnterVol0)));
    }

    bool EnterVol0(float &, unsigned int) const;

    bool EnterVol0(Attrib::TAttrib<float> &) const;

    // 0x82912490
    unsigned int Num_EnterVol0() const
    {
        return Get(0x3D63FBC14F6A6CEAull).GetLength();
    }

    bool Set_EnterVol0(const float &, unsigned int);

    // 0x82912500
    const float &EnterVol1(unsigned int index) const
    {
        const TypeOf_EnterVol1 *value = static_cast<const TypeOf_EnterVol1 *>(GetAttributePointer(0x0BD0F347C3AC6D00ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_EnterVol1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_EnterVol1)));
    }

    bool EnterVol1(float &, unsigned int) const;

    bool EnterVol1(Attrib::TAttrib<float> &) const;

    // 0x82912560
    unsigned int Num_EnterVol1() const
    {
        return Get(0x0BD0F347C3AC6D00ull).GetLength();
    }

    bool Set_EnterVol1(const float &, unsigned int);

    // 0x829125D0
    const float &EnterVol2(unsigned int index) const
    {
        const TypeOf_EnterVol2 *value = static_cast<const TypeOf_EnterVol2 *>(GetAttributePointer(0x18A94AE8DEED0D27ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_EnterVol2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_EnterVol2)));
    }

    bool EnterVol2(float &, unsigned int) const;

    bool EnterVol2(Attrib::TAttrib<float> &) const;

    // 0x82912630
    unsigned int Num_EnterVol2() const
    {
        return Get(0x18A94AE8DEED0D27ull).GetLength();
    }

    bool Set_EnterVol2(const float &, unsigned int);

    // 0x829126A0
    const float &ExitVol0(unsigned int index) const
    {
        const TypeOf_ExitVol0 *value = static_cast<const TypeOf_ExitVol0 *>(GetAttributePointer(0x958D61F2EC118BFFull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ExitVol0 *>(Attrib::DefaultDataArea(sizeof(TypeOf_ExitVol0)));
    }

    bool ExitVol0(float &, unsigned int) const;

    bool ExitVol0(Attrib::TAttrib<float> &) const;

    // 0x82912700
    unsigned int Num_ExitVol0() const
    {
        return Get(0x958D61F2EC118BFFull).GetLength();
    }

    bool Set_ExitVol0(const float &, unsigned int);

    // 0x82912770
    const float &ExitVol1(unsigned int index) const
    {
        const TypeOf_ExitVol1 *value = static_cast<const TypeOf_ExitVol1 *>(GetAttributePointer(0x94E3254CD727BEA6ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ExitVol1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_ExitVol1)));
    }

    bool ExitVol1(float &, unsigned int) const;

    bool ExitVol1(Attrib::TAttrib<float> &) const;

    // 0x829127D0
    unsigned int Num_ExitVol1() const
    {
        return Get(0x94E3254CD727BEA6ull).GetLength();
    }

    bool Set_ExitVol1(const float &, unsigned int);

    // 0x82912840
    const float &ExitVol2(unsigned int index) const
    {
        const TypeOf_ExitVol2 *value = static_cast<const TypeOf_ExitVol2 *>(GetAttributePointer(0x751C968D0992C231ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ExitVol2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_ExitVol2)));
    }

    bool ExitVol2(float &, unsigned int) const;

    bool ExitVol2(Attrib::TAttrib<float> &) const;

    // 0x829128A0
    unsigned int Num_ExitVol2() const
    {
        return Get(0x751C968D0992C231ull).GetLength();
    }

    bool Set_ExitVol2(const float &, unsigned int);

    // 0x82912910
    const float &MaxSpeed() const
    {
        const TypeOf_MaxSpeed *value = static_cast<const TypeOf_MaxSpeed *>(GetAttributePointer(0x4890392C91829954ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSpeed *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSpeed)));
    }

    bool MaxSpeed(float &) const;

    bool MaxSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxSpeed(const float &);

    // 0x82912970
    const float &RailContactHighIntensity() const
    {
        const TypeOf_RailContactHighIntensity *value = static_cast<const TypeOf_RailContactHighIntensity *>(GetAttributePointer(0x086B66C3D4FFEE8Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RailContactHighIntensity *>(Attrib::DefaultDataArea(sizeof(TypeOf_RailContactHighIntensity)));
    }

    bool RailContactHighIntensity(float &) const;

    bool RailContactHighIntensity(Attrib::TAttrib<float> &) const;

    bool Set_RailContactHighIntensity(const float &);

    // 0x829129D0
    const float &RailContactMaxIntensity() const
    {
        const TypeOf_RailContactMaxIntensity *value = static_cast<const TypeOf_RailContactMaxIntensity *>(GetAttributePointer(0xB2ACAFDBCD963C93ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RailContactMaxIntensity *>(Attrib::DefaultDataArea(sizeof(TypeOf_RailContactMaxIntensity)));
    }

    bool RailContactMaxIntensity(float &) const;

    bool RailContactMaxIntensity(Attrib::TAttrib<float> &) const;

    bool Set_RailContactMaxIntensity(const float &);

    // 0x82912A30
    const float &RailVol0(unsigned int index) const
    {
        const TypeOf_RailVol0 *value = static_cast<const TypeOf_RailVol0 *>(GetAttributePointer(0x69969AF1BE6BB367ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RailVol0 *>(Attrib::DefaultDataArea(sizeof(TypeOf_RailVol0)));
    }

    bool RailVol0(float &, unsigned int) const;

    bool RailVol0(Attrib::TAttrib<float> &) const;

    // 0x82912A90
    unsigned int Num_RailVol0() const
    {
        return Get(0x69969AF1BE6BB367ull).GetLength();
    }

    bool Set_RailVol0(const float &, unsigned int);

    // 0x82912B00
    const float &RailVol1(unsigned int index) const
    {
        const TypeOf_RailVol1 *value = static_cast<const TypeOf_RailVol1 *>(GetAttributePointer(0x0555484D6D4A3128ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RailVol1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_RailVol1)));
    }

    bool RailVol1(float &, unsigned int) const;

    bool RailVol1(Attrib::TAttrib<float> &) const;

    // 0x82912B60
    unsigned int Num_RailVol1() const
    {
        return Get(0x0555484D6D4A3128ull).GetLength();
    }

    bool Set_RailVol1(const float &, unsigned int);

    // 0x82912BD0
    const float &RailVol2(unsigned int index) const
    {
        const TypeOf_RailVol2 *value = static_cast<const TypeOf_RailVol2 *>(GetAttributePointer(0xC21983A2160ED3ACull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_RailVol2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_RailVol2)));
    }

    bool RailVol2(float &, unsigned int) const;

    bool RailVol2(Attrib::TAttrib<float> &) const;

    // 0x82912C30
    unsigned int Num_RailVol2() const
    {
        return Get(0xC21983A2160ED3ACull).GetLength();
    }

    bool Set_RailVol2(const float &, unsigned int);

    // 0x82912CA0
    const float &SweetenerVol0(unsigned int index) const
    {
        const TypeOf_SweetenerVol0 *value = static_cast<const TypeOf_SweetenerVol0 *>(GetAttributePointer(0x0ECECDAC28B2B979ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SweetenerVol0 *>(Attrib::DefaultDataArea(sizeof(TypeOf_SweetenerVol0)));
    }

    bool SweetenerVol0(float &, unsigned int) const;

    bool SweetenerVol0(Attrib::TAttrib<float> &) const;

    // 0x82912D00
    unsigned int Num_SweetenerVol0() const
    {
        return Get(0x0ECECDAC28B2B979ull).GetLength();
    }

    bool Set_SweetenerVol0(const float &, unsigned int);

    // 0x82912D70
    const float &SweetenerVol1(unsigned int index) const
    {
        const TypeOf_SweetenerVol1 *value = static_cast<const TypeOf_SweetenerVol1 *>(GetAttributePointer(0x58070BF511809903ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SweetenerVol1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_SweetenerVol1)));
    }

    bool SweetenerVol1(float &, unsigned int) const;

    bool SweetenerVol1(Attrib::TAttrib<float> &) const;

    // 0x82912DD0
    unsigned int Num_SweetenerVol1() const
    {
        return Get(0x58070BF511809903ull).GetLength();
    }

    bool Set_SweetenerVol1(const float &, unsigned int);

    // 0x82912E40
    const float &SweetenerVol2(unsigned int index) const
    {
        const TypeOf_SweetenerVol2 *value = static_cast<const TypeOf_SweetenerVol2 *>(GetAttributePointer(0x72BA0780A8FA25D6ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SweetenerVol2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_SweetenerVol2)));
    }

    bool SweetenerVol2(float &, unsigned int) const;

    bool SweetenerVol2(Attrib::TAttrib<float> &) const;

    // 0x82912EA0
    unsigned int Num_SweetenerVol2() const
    {
        return Get(0x72BA0780A8FA25D6ull).GetLength();
    }

    bool Set_SweetenerVol2(const float &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const aud_rails &ConvertFromInstance(const Attrib::Instance &);

    static aud_rails &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_RAILS_H
