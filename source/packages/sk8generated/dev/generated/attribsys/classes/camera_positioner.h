// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera_positioner: generated accessors for the "camera_positioner" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAMERA_POSITIONER_H
#define GENERATED_ATTRIBSYS_CLASSES_CAMERA_POSITIONER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Tuning of the camera positioner: the minimum distance (also during a wipeout), distance
/// smoothing and maximum distance acceleration, the arm and camera radii and the collision offset;
/// held by Sk8::Camera::CameraAttribManager (mAttribsCameraPositioner, built by Init, read by
/// ReadAttribs).
class camera_positioner : private Attrib::Instance
{
    typedef float TypeOf_ArmRadius;
    typedef float TypeOf_CameraRadius;
    typedef float TypeOf_CollisionOffset;
    typedef float TypeOf_DistanceSmoothing;
    typedef float TypeOf_MaxDistanceAcc;
    typedef float TypeOf_MinDistance;
    typedef float TypeOf_MinDistanceDuringWipeout;

public:
    // 0x829623F8
    static unsigned __int64 ClassKey()
    {
        return 0x4CF64378945FA4DDull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82972020
    camera_positioner(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    camera_positioner(const Attrib::RefSpec &, unsigned int);

    camera_positioner(const Attrib::Instance &);

    // 0x82962360
    camera_positioner(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x829623A0
    ~camera_positioner()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x829623B0
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x829623A8
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x829623B8
    const camera_positioner &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82972098
    const camera_positioner &operator=(const camera_positioner &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const camera_positioner &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const camera_positioner &) const;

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

    const float &ArmRadius() const;

    bool ArmRadius(float &) const;

    bool ArmRadius(Attrib::TAttrib<float> &) const;

    bool Set_ArmRadius(const float &);

    const float &CameraRadius() const;

    bool CameraRadius(float &) const;

    bool CameraRadius(Attrib::TAttrib<float> &) const;

    bool Set_CameraRadius(const float &);

    const float &CollisionOffset() const;

    bool CollisionOffset(float &) const;

    bool CollisionOffset(Attrib::TAttrib<float> &) const;

    bool Set_CollisionOffset(const float &);

    // 0x82962418
    const float &DistanceSmoothing() const
    {
        const TypeOf_DistanceSmoothing *value = static_cast<const TypeOf_DistanceSmoothing *>(GetAttributePointer(0x5DA7A3AB955AA369ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DistanceSmoothing *>(Attrib::DefaultDataArea(sizeof(TypeOf_DistanceSmoothing)));
    }

    bool DistanceSmoothing(float &) const;

    bool DistanceSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_DistanceSmoothing(const float &);

    const float &MaxDistanceAcc() const;

    bool MaxDistanceAcc(float &) const;

    bool MaxDistanceAcc(Attrib::TAttrib<float> &) const;

    bool Set_MaxDistanceAcc(const float &);

    // 0x82962478
    const float &MinDistance() const
    {
        const TypeOf_MinDistance *value = static_cast<const TypeOf_MinDistance *>(GetAttributePointer(0x1B45309EC3F9D7A9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinDistance *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinDistance)));
    }

    bool MinDistance(float &) const;

    bool MinDistance(Attrib::TAttrib<float> &) const;

    bool Set_MinDistance(const float &);

    // 0x829624D8
    const float &MinDistanceDuringWipeout() const
    {
        const TypeOf_MinDistanceDuringWipeout *value = static_cast<const TypeOf_MinDistanceDuringWipeout *>(GetAttributePointer(0x84C33901B78DF25Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinDistanceDuringWipeout *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinDistanceDuringWipeout)));
    }

    bool MinDistanceDuringWipeout(float &) const;

    bool MinDistanceDuringWipeout(Attrib::TAttrib<float> &) const;

    bool Set_MinDistanceDuringWipeout(const float &);

private:
    static unsigned int GetLayoutSize();

    static const camera_positioner &ConvertFromInstance(const Attrib::Instance &);

    static camera_positioner &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAMERA_POSITIONER_H
