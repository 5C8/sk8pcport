// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera_grinddetector: generated accessors for the "camera_grinddetector" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAMERA_GRINDDETECTOR_H
#define GENERATED_ATTRIBSYS_CLASSES_CAMERA_GRINDDETECTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Tuning of the camera's grind detector: the look-ahead time and distances (minimum, maximum), the
/// maximum relative angle and the horizontal and vertical frustum angles within which a grind is
/// looked for; held by Sk8::Camera::CameraAttribManager (mAttribsGrindDetector, built by Init, read
/// by ReadAttribs).
class camera_grinddetector : private Attrib::Instance
{
    typedef float TypeOf_FrustumAngleHorizontal;
    typedef float TypeOf_FrustumAngleVertical;
    typedef float TypeOf_LookaheadTime;
    typedef float TypeOf_MaxLookaheadDistance;
    typedef float TypeOf_MaxRelativeAngle;
    typedef float TypeOf_MinLookaheadDistance;

public:
    // 0x82962100
    static unsigned __int64 ClassKey()
    {
        return 0x54315EF6B7F51C87ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82971F68
    camera_grinddetector(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    camera_grinddetector(const Attrib::RefSpec &, unsigned int);

    camera_grinddetector(const Attrib::Instance &);

    // 0x82962068
    camera_grinddetector(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x829620A8
    ~camera_grinddetector()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x829620B8
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x829620B0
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

    // 0x829620C0
    const camera_grinddetector &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82971FE0
    const camera_grinddetector &operator=(const camera_grinddetector &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const camera_grinddetector &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const camera_grinddetector &) const;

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

    // 0x82962120
    const float &FrustumAngleHorizontal() const
    {
        const TypeOf_FrustumAngleHorizontal *value = static_cast<const TypeOf_FrustumAngleHorizontal *>(GetAttributePointer(0x6DC29E7809390251ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FrustumAngleHorizontal *>(Attrib::DefaultDataArea(sizeof(TypeOf_FrustumAngleHorizontal)));
    }

    bool FrustumAngleHorizontal(float &) const;

    bool FrustumAngleHorizontal(Attrib::TAttrib<float> &) const;

    bool Set_FrustumAngleHorizontal(const float &);

    // 0x82962180
    const float &FrustumAngleVertical() const
    {
        const TypeOf_FrustumAngleVertical *value = static_cast<const TypeOf_FrustumAngleVertical *>(GetAttributePointer(0x734CA81919A3D264ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_FrustumAngleVertical *>(Attrib::DefaultDataArea(sizeof(TypeOf_FrustumAngleVertical)));
    }

    bool FrustumAngleVertical(float &) const;

    bool FrustumAngleVertical(Attrib::TAttrib<float> &) const;

    bool Set_FrustumAngleVertical(const float &);

    // 0x829621E0
    const float &LookaheadTime() const
    {
        const TypeOf_LookaheadTime *value = static_cast<const TypeOf_LookaheadTime *>(GetAttributePointer(0xBC4726E19AC1FF18ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_LookaheadTime *>(Attrib::DefaultDataArea(sizeof(TypeOf_LookaheadTime)));
    }

    bool LookaheadTime(float &) const;

    bool LookaheadTime(Attrib::TAttrib<float> &) const;

    bool Set_LookaheadTime(const float &);

    // 0x82962240
    const float &MaxLookaheadDistance() const
    {
        const TypeOf_MaxLookaheadDistance *value = static_cast<const TypeOf_MaxLookaheadDistance *>(GetAttributePointer(0xC702FCF41C677A1Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxLookaheadDistance *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxLookaheadDistance)));
    }

    bool MaxLookaheadDistance(float &) const;

    bool MaxLookaheadDistance(Attrib::TAttrib<float> &) const;

    bool Set_MaxLookaheadDistance(const float &);

    // 0x829622A0
    const float &MaxRelativeAngle() const
    {
        const TypeOf_MaxRelativeAngle *value = static_cast<const TypeOf_MaxRelativeAngle *>(GetAttributePointer(0x9AEF6F1CFDBDFE56ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxRelativeAngle *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxRelativeAngle)));
    }

    bool MaxRelativeAngle(float &) const;

    bool MaxRelativeAngle(Attrib::TAttrib<float> &) const;

    bool Set_MaxRelativeAngle(const float &);

    // 0x82962300
    const float &MinLookaheadDistance() const
    {
        const TypeOf_MinLookaheadDistance *value = static_cast<const TypeOf_MinLookaheadDistance *>(GetAttributePointer(0x66F3D603EC7E7547ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MinLookaheadDistance *>(Attrib::DefaultDataArea(sizeof(TypeOf_MinLookaheadDistance)));
    }

    bool MinLookaheadDistance(float &) const;

    bool MinLookaheadDistance(Attrib::TAttrib<float> &) const;

    bool Set_MinLookaheadDistance(const float &);

private:
    static unsigned int GetLayoutSize();

    static const camera_grinddetector &ConvertFromInstance(const Attrib::Instance &);

    static camera_grinddetector &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAMERA_GRINDDETECTOR_H
