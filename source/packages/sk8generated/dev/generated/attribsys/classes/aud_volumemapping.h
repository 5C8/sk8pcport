// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_volumemapping: generated accessors for the "aud_volumemapping" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_VOLUMEMAPPING_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_VOLUMEMAPPING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Collision volume ranges: the minimum and maximum volume of soft, medium and hard collisions at
/// levels 1 and 3 and of level 4 collisions; read by
/// Sk8::Audio::AudioSystem::CalculateCollisionVolume.
class aud_volumemapping : private Attrib::Instance
{
    typedef int TypeOf_HardL1_Max;
    typedef int TypeOf_HardL1_Min;
    typedef int TypeOf_HardL3_Max;
    typedef int TypeOf_HardL3_Min;
    typedef int TypeOf_L4_Max;
    typedef int TypeOf_L4_Min;
    typedef int TypeOf_MediumL1_Max;
    typedef int TypeOf_MediumL1_Min;
    typedef int TypeOf_MediumL3_Max;
    typedef int TypeOf_MediumL3_Min;
    typedef int TypeOf_SoftL1_Max;
    typedef int TypeOf_SoftL1_Min;
    typedef int TypeOf_SoftL3_Max;
    typedef int TypeOf_SoftL3_Min;

public:
    // 0x828BF470
    static unsigned __int64 ClassKey()
    {
        return 0x13E20D398E385A56ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x828CD860
    aud_volumemapping(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_volumemapping(const Attrib::RefSpec &, unsigned int);

    aud_volumemapping(const Attrib::Instance &);

    aud_volumemapping(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x828BF468
    ~aud_volumemapping()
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

    const aud_volumemapping &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_volumemapping &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_volumemapping &) const;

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

    // 0x828BF490
    const int &HardL1_Max() const
    {
        const TypeOf_HardL1_Max *value = static_cast<const TypeOf_HardL1_Max *>(GetAttributePointer(0x0D6EF57A39AF0C93ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HardL1_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_HardL1_Max)));
    }

    bool HardL1_Max(int &) const;

    bool HardL1_Max(Attrib::TAttrib<int> &) const;

    bool Set_HardL1_Max(const int &);

    // 0x828BF4F0
    const int &HardL1_Min() const
    {
        const TypeOf_HardL1_Min *value = static_cast<const TypeOf_HardL1_Min *>(GetAttributePointer(0x166BAB2FD5B60560ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HardL1_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_HardL1_Min)));
    }

    bool HardL1_Min(int &) const;

    bool HardL1_Min(Attrib::TAttrib<int> &) const;

    bool Set_HardL1_Min(const int &);

    // 0x828BF550
    const int &HardL3_Max() const
    {
        const TypeOf_HardL3_Max *value = static_cast<const TypeOf_HardL3_Max *>(GetAttributePointer(0x2638FF12C8FBBCCBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HardL3_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_HardL3_Max)));
    }

    bool HardL3_Max(int &) const;

    bool HardL3_Max(Attrib::TAttrib<int> &) const;

    bool Set_HardL3_Max(const int &);

    // 0x828BF5B0
    const int &HardL3_Min() const
    {
        const TypeOf_HardL3_Min *value = static_cast<const TypeOf_HardL3_Min *>(GetAttributePointer(0x41F2E2456A97752Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HardL3_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_HardL3_Min)));
    }

    bool HardL3_Min(int &) const;

    bool HardL3_Min(Attrib::TAttrib<int> &) const;

    bool Set_HardL3_Min(const int &);

    // 0x828BF610
    const int &L4_Max() const
    {
        const TypeOf_L4_Max *value = static_cast<const TypeOf_L4_Max *>(GetAttributePointer(0xB8870D2001033E0Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_L4_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_L4_Max)));
    }

    bool L4_Max(int &) const;

    bool L4_Max(Attrib::TAttrib<int> &) const;

    bool Set_L4_Max(const int &);

    // 0x828BF670
    const int &L4_Min() const
    {
        const TypeOf_L4_Min *value = static_cast<const TypeOf_L4_Min *>(GetAttributePointer(0xC8DED1BC20B9D6A5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_L4_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_L4_Min)));
    }

    bool L4_Min(int &) const;

    bool L4_Min(Attrib::TAttrib<int> &) const;

    bool Set_L4_Min(const int &);

    // 0x828BF6D0
    const int &MediumL1_Max() const
    {
        const TypeOf_MediumL1_Max *value = static_cast<const TypeOf_MediumL1_Max *>(GetAttributePointer(0x711F1F54903E76C9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MediumL1_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_MediumL1_Max)));
    }

    bool MediumL1_Max(int &) const;

    bool MediumL1_Max(Attrib::TAttrib<int> &) const;

    bool Set_MediumL1_Max(const int &);

    // 0x828BF730
    const int &MediumL1_Min() const
    {
        const TypeOf_MediumL1_Min *value = static_cast<const TypeOf_MediumL1_Min *>(GetAttributePointer(0x75DC915E876A9DC9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MediumL1_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_MediumL1_Min)));
    }

    bool MediumL1_Min(int &) const;

    bool MediumL1_Min(Attrib::TAttrib<int> &) const;

    bool Set_MediumL1_Min(const int &);

    // 0x828BF790
    const int &MediumL3_Max() const
    {
        const TypeOf_MediumL3_Max *value = static_cast<const TypeOf_MediumL3_Max *>(GetAttributePointer(0xCBBB19E302CE1A17ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MediumL3_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_MediumL3_Max)));
    }

    bool MediumL3_Max(int &) const;

    bool MediumL3_Max(Attrib::TAttrib<int> &) const;

    bool Set_MediumL3_Max(const int &);

    // 0x828BF7F0
    const int &MediumL3_Min() const
    {
        const TypeOf_MediumL3_Min *value = static_cast<const TypeOf_MediumL3_Min *>(GetAttributePointer(0x24B725E05CEB027Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MediumL3_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_MediumL3_Min)));
    }

    bool MediumL3_Min(int &) const;

    bool MediumL3_Min(Attrib::TAttrib<int> &) const;

    bool Set_MediumL3_Min(const int &);

    // 0x828BF850
    const int &SoftL1_Max() const
    {
        const TypeOf_SoftL1_Max *value = static_cast<const TypeOf_SoftL1_Max *>(GetAttributePointer(0x1A83AD0330976744ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SoftL1_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_SoftL1_Max)));
    }

    bool SoftL1_Max(int &) const;

    bool SoftL1_Max(Attrib::TAttrib<int> &) const;

    bool Set_SoftL1_Max(const int &);

    // 0x828BF8B0
    const int &SoftL1_Min() const
    {
        const TypeOf_SoftL1_Min *value = static_cast<const TypeOf_SoftL1_Min *>(GetAttributePointer(0xE24D9CB4000A53ACull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SoftL1_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_SoftL1_Min)));
    }

    bool SoftL1_Min(int &) const;

    bool SoftL1_Min(Attrib::TAttrib<int> &) const;

    bool Set_SoftL1_Min(const int &);

    // 0x828BF910
    const int &SoftL3_Max() const
    {
        const TypeOf_SoftL3_Max *value = static_cast<const TypeOf_SoftL3_Max *>(GetAttributePointer(0x8001982DA2E91D6Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SoftL3_Max *>(Attrib::DefaultDataArea(sizeof(TypeOf_SoftL3_Max)));
    }

    bool SoftL3_Max(int &) const;

    bool SoftL3_Max(Attrib::TAttrib<int> &) const;

    bool Set_SoftL3_Max(const int &);

    // 0x828BF970
    const int &SoftL3_Min() const
    {
        const TypeOf_SoftL3_Min *value = static_cast<const TypeOf_SoftL3_Min *>(GetAttributePointer(0x036F313CEBC664FDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SoftL3_Min *>(Attrib::DefaultDataArea(sizeof(TypeOf_SoftL3_Min)));
    }

    bool SoftL3_Min(int &) const;

    bool SoftL3_Min(Attrib::TAttrib<int> &) const;

    bool Set_SoftL3_Min(const int &);

private:
    static unsigned int GetLayoutSize();

    static const aud_volumemapping &ConvertFromInstance(const Attrib::Instance &);

    static aud_volumemapping &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_VOLUMEMAPPING_H
