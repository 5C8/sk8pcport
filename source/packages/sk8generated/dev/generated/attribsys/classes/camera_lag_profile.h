// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera_lag_profile: generated accessors for the "camera_lag_profile" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAMERA_LAG_PROFILE_H
#define GENERATED_ATTRIBSYS_CLASSES_CAMERA_LAG_PROFILE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// A camera lag profile: its duration, the curve (Sk8::PointGraphData8) and the minimum and maximum
/// smoothing; held by Sk8::Camera::CameraAttribManager (mAttribsPushLag and mAttribsPumpLag, built
/// by Init, read by ReadAttribs).
class camera_lag_profile : private Attrib::Instance
{
    typedef Sk8::PointGraphData8 TypeOf_Curve;
    typedef float TypeOf_Duration;
    typedef float TypeOf_MaxSmoothing;
    typedef float TypeOf_MinSmoothing;

public:
    // 0x82962888
    static unsigned __int64 ClassKey()
    {
        return 0xDA09886B36315041ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x829722D8
    camera_lag_profile(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    camera_lag_profile(const Attrib::RefSpec &, unsigned int);

    camera_lag_profile(const Attrib::Instance &);

    // 0x829627F0
    camera_lag_profile(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x82962830
    ~camera_lag_profile()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82962840
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82962838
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

    // 0x82962848
    const camera_lag_profile &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82972350
    const camera_lag_profile &operator=(const camera_lag_profile &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const camera_lag_profile &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const camera_lag_profile &) const;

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

    // 0x829628A8
    const Sk8::PointGraphData8 &Curve() const
    {
        const TypeOf_Curve *value = static_cast<const TypeOf_Curve *>(GetAttributePointer(0x9647402E1E01DE42ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Curve *>(Attrib::DefaultDataArea(sizeof(TypeOf_Curve)));
    }

    bool Curve(Sk8::PointGraphData8 &) const;

    bool Curve(Attrib::TAttrib<Sk8::PointGraphData8> &) const;

    bool Set_Curve(const Sk8::PointGraphData8 &);

    // 0x82962908
    const float &Duration() const
    {
        const TypeOf_Duration *value = static_cast<const TypeOf_Duration *>(GetAttributePointer(0x89B7E273C1F0382Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Duration *>(Attrib::DefaultDataArea(sizeof(TypeOf_Duration)));
    }

    bool Duration(float &) const;

    bool Duration(Attrib::TAttrib<float> &) const;

    bool Set_Duration(const float &);

    // 0x82962968
    const float &MaxSmoothing() const
    {
        const TypeOf_MaxSmoothing *value = static_cast<const TypeOf_MaxSmoothing *>(GetAttributePointer(0x73BB61F7E12350A6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_MaxSmoothing *>(Attrib::DefaultDataArea(sizeof(TypeOf_MaxSmoothing)));
    }

    bool MaxSmoothing(float &) const;

    bool MaxSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_MaxSmoothing(const float &);

    const float &MinSmoothing() const;

    bool MinSmoothing(float &) const;

    bool MinSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_MinSmoothing(const float &);

private:
    static unsigned int GetLayoutSize();

    static const camera_lag_profile &ConvertFromInstance(const Attrib::Instance &);

    static camera_lag_profile &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAMERA_LAG_PROFILE_H
