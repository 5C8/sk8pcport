// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physicswheels: generated accessors for the "physicswheels" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICSWHEELS_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICSWHEELS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/classes/physicstrucks_drives.h"
namespace Attrib {
namespace Gen {

/// Physics tuning of the skateboard wheels: mass, radius, capsule length, X distance, restitution,
/// static and dynamic friction, swing limit, whether wheel drives are used, and the softest wheel's
/// power slide, power slide spin, side friction and straighten-out scalars; held by
/// Sk8::GlobalAttributeCollection (physicswheels_default), watched for changes by
/// Sk8::Physics::World::AttribWatcherTask; all its attributes are layout attributes.
class physicswheels : private Attrib::Instance
{
    typedef float TypeOf_SoftestWheelPowerslideFactor;
    typedef float TypeOf_SoftestWheelPowerslideSpinFactor;
    typedef float TypeOf_SoftestWheelSideFrictionScalar;
    typedef float TypeOf_SoftestWheelStraightenOutTimeScalar;
    typedef bool TypeOf_UseWheelDrives;
    typedef float TypeOf_WheelCapsuleLength;
    typedef float TypeOf_WheelDynamicFriction;
    typedef float TypeOf_WheelMass;
    typedef float TypeOf_WheelRadius;
    typedef float TypeOf_WheelRestitution;
    typedef float TypeOf_WheelStaticFriction;
    typedef float TypeOf_WheelSwingLimit;
    typedef float TypeOf_WheelXDist;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float WheelStaticFriction;
        float WheelXDist;
        float SoftestWheelSideFrictionScalar;
        float SoftestWheelStraightenOutTimeScalar;
        float WheelSwingLimit;
        float WheelDynamicFriction;
        float WheelRestitution;
        float WheelRadius;
        float WheelCapsuleLength;
        bool UseWheelDrives;
        float WheelMass;
        float SoftestWheelPowerslideSpinFactor;
        float SoftestWheelPowerslideFactor;
    };

    // 0x830A2100
    static unsigned __int64 ClassKey()
    {
        return 0x46ADD2EEA90CC062ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9A98
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physicswheels");
    }

    static void operator delete(void *, void *);

    // 0x830A9B10
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physicswheels");
    }

    // 0x830A9B90
    physicswheels(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physicswheels(const Attrib::RefSpec &, unsigned int);

    physicswheels(const Attrib::Instance &);

    physicswheels(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A20F8
    ~physicswheels()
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

    const physicswheels &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physicswheels &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physicswheels &) const;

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

    // 0x82D70D20
    const float &SoftestWheelPowerslideFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SoftestWheelPowerslideFactor;
    }

    bool SoftestWheelPowerslideFactor(float &) const;

    bool SoftestWheelPowerslideFactor(Attrib::TAttrib<float> &) const;

    bool Set_SoftestWheelPowerslideFactor(const float &);

    // 0x82DBEC20
    const float &SoftestWheelPowerslideSpinFactor() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SoftestWheelPowerslideSpinFactor;
    }

    bool SoftestWheelPowerslideSpinFactor(float &) const;

    bool SoftestWheelPowerslideSpinFactor(Attrib::TAttrib<float> &) const;

    bool Set_SoftestWheelPowerslideSpinFactor(const float &);

    // 0x82D70D30
    const float &SoftestWheelSideFrictionScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SoftestWheelSideFrictionScalar;
    }

    bool SoftestWheelSideFrictionScalar(float &) const;

    bool SoftestWheelSideFrictionScalar(Attrib::TAttrib<float> &) const;

    bool Set_SoftestWheelSideFrictionScalar(const float &);

    // 0x82D70D40
    const float &SoftestWheelStraightenOutTimeScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SoftestWheelStraightenOutTimeScalar;
    }

    bool SoftestWheelStraightenOutTimeScalar(float &) const;

    bool SoftestWheelStraightenOutTimeScalar(Attrib::TAttrib<float> &) const;

    bool Set_SoftestWheelStraightenOutTimeScalar(const float &);

    // 0x82D70D50
    const bool &UseWheelDrives() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UseWheelDrives;
    }

    bool UseWheelDrives(bool &) const;

    bool UseWheelDrives(Attrib::TAttrib<bool> &) const;

    bool Set_UseWheelDrives(const bool &);

    // 0x82D70D60
    const float &WheelCapsuleLength() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelCapsuleLength;
    }

    bool WheelCapsuleLength(float &) const;

    bool WheelCapsuleLength(Attrib::TAttrib<float> &) const;

    bool Set_WheelCapsuleLength(const float &);

    // 0x82D70D70
    const float &WheelDynamicFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelDynamicFriction;
    }

    bool WheelDynamicFriction(float &) const;

    bool WheelDynamicFriction(Attrib::TAttrib<float> &) const;

    bool Set_WheelDynamicFriction(const float &);

    // 0x82D70D80
    const float &WheelMass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelMass;
    }

    bool WheelMass(float &) const;

    bool WheelMass(Attrib::TAttrib<float> &) const;

    bool Set_WheelMass(const float &);

    // 0x82D70D90
    const float &WheelRadius() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelRadius;
    }

    bool WheelRadius(float &) const;

    bool WheelRadius(Attrib::TAttrib<float> &) const;

    bool Set_WheelRadius(const float &);

    // 0x82D70DA0
    const float &WheelRestitution() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelRestitution;
    }

    bool WheelRestitution(float &) const;

    bool WheelRestitution(Attrib::TAttrib<float> &) const;

    bool Set_WheelRestitution(const float &);

    // 0x82D70DB0
    const float &WheelStaticFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelStaticFriction;
    }

    bool WheelStaticFriction(float &) const;

    bool WheelStaticFriction(Attrib::TAttrib<float> &) const;

    bool Set_WheelStaticFriction(const float &);

    // 0x82D70DC0
    const float &WheelSwingLimit() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelSwingLimit;
    }

    bool WheelSwingLimit(float &) const;

    bool WheelSwingLimit(Attrib::TAttrib<float> &) const;

    bool Set_WheelSwingLimit(const float &);

    // 0x82D70DD0
    const float &WheelXDist() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->WheelXDist;
    }

    bool WheelXDist(float &) const;

    bool WheelXDist(Attrib::TAttrib<float> &) const;

    bool Set_WheelXDist(const float &);

private:
    static unsigned int GetLayoutSize();

    static const physicswheels &ConvertFromInstance(const Attrib::Instance &);

    static physicswheels &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICSWHEELS_H
