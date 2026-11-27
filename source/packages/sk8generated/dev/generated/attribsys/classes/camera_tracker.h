// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera_tracker: generated accessors for the "camera_tracker" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAMERA_TRACKER_H
#define GENERATED_ATTRIBSYS_CLASSES_CAMERA_TRACKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Tuning of one camera tracker (elevation, heading, pan or tilt): the smoothing range, the umbra
/// and penumbra deltas and the speed and acceleration clamps; held by
/// Sk8::Camera::CameraAttribManager (mAttribsTrackerElevation, mAttribsTrackerHeading,
/// mAttribsTrackerPan, mAttribsTrackerTilt; built by Init, read by ReadAttribs).
class camera_tracker : private Attrib::Instance
{
    typedef float TypeOf_AccelerationClampMax;
    typedef float TypeOf_AccelerationClampMin;
    typedef float TypeOf_DeltaPenumbra;
    typedef float TypeOf_DeltaUmbra;
    typedef float TypeOf_SmoothingMax;
    typedef float TypeOf_SmoothingMin;
    typedef float TypeOf_SpeedClamp;

public:
    // 0x82962A60
    static unsigned __int64 ClassKey()
    {
        return 0x6491AAC7665A9703ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82972390
    camera_tracker(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    camera_tracker(const Attrib::RefSpec &, unsigned int);

    camera_tracker(const Attrib::Instance &);

    // 0x829629C8
    camera_tracker(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x82962A08
    ~camera_tracker()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82962A18
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82962A10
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

    // 0x82962A20
    const camera_tracker &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82972408
    const camera_tracker &operator=(const camera_tracker &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const camera_tracker &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const camera_tracker &) const;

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

    // 0x82962A80
    const float &AccelerationClampMax() const
    {
        const TypeOf_AccelerationClampMax *value = static_cast<const TypeOf_AccelerationClampMax *>(GetAttributePointer(0x241877F9F55C972Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AccelerationClampMax *>(Attrib::DefaultDataArea(sizeof(TypeOf_AccelerationClampMax)));
    }

    bool AccelerationClampMax(float &) const;

    bool AccelerationClampMax(Attrib::TAttrib<float> &) const;

    bool Set_AccelerationClampMax(const float &);

    // 0x82962AE0
    const float &AccelerationClampMin() const
    {
        const TypeOf_AccelerationClampMin *value = static_cast<const TypeOf_AccelerationClampMin *>(GetAttributePointer(0xE27EEE7EEE645025ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_AccelerationClampMin *>(Attrib::DefaultDataArea(sizeof(TypeOf_AccelerationClampMin)));
    }

    bool AccelerationClampMin(float &) const;

    bool AccelerationClampMin(Attrib::TAttrib<float> &) const;

    bool Set_AccelerationClampMin(const float &);

    // 0x82962B40
    const float &DeltaPenumbra() const
    {
        const TypeOf_DeltaPenumbra *value = static_cast<const TypeOf_DeltaPenumbra *>(GetAttributePointer(0x26F90C8C1342F411ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DeltaPenumbra *>(Attrib::DefaultDataArea(sizeof(TypeOf_DeltaPenumbra)));
    }

    bool DeltaPenumbra(float &) const;

    bool DeltaPenumbra(Attrib::TAttrib<float> &) const;

    bool Set_DeltaPenumbra(const float &);

    // 0x82962BA0
    const float &DeltaUmbra() const
    {
        const TypeOf_DeltaUmbra *value = static_cast<const TypeOf_DeltaUmbra *>(GetAttributePointer(0xA10900C5091E368Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DeltaUmbra *>(Attrib::DefaultDataArea(sizeof(TypeOf_DeltaUmbra)));
    }

    bool DeltaUmbra(float &) const;

    bool DeltaUmbra(Attrib::TAttrib<float> &) const;

    bool Set_DeltaUmbra(const float &);

    // 0x82962C00
    const float &SmoothingMax() const
    {
        const TypeOf_SmoothingMax *value = static_cast<const TypeOf_SmoothingMax *>(GetAttributePointer(0x6BE67DC9F6B92478ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SmoothingMax *>(Attrib::DefaultDataArea(sizeof(TypeOf_SmoothingMax)));
    }

    bool SmoothingMax(float &) const;

    bool SmoothingMax(Attrib::TAttrib<float> &) const;

    bool Set_SmoothingMax(const float &);

    // 0x82962C60
    const float &SmoothingMin() const
    {
        const TypeOf_SmoothingMin *value = static_cast<const TypeOf_SmoothingMin *>(GetAttributePointer(0xA1734944D1CA9582ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SmoothingMin *>(Attrib::DefaultDataArea(sizeof(TypeOf_SmoothingMin)));
    }

    bool SmoothingMin(float &) const;

    bool SmoothingMin(Attrib::TAttrib<float> &) const;

    bool Set_SmoothingMin(const float &);

    // 0x82962CC0
    const float &SpeedClamp() const
    {
        const TypeOf_SpeedClamp *value = static_cast<const TypeOf_SpeedClamp *>(GetAttributePointer(0xE534151CE154739Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_SpeedClamp *>(Attrib::DefaultDataArea(sizeof(TypeOf_SpeedClamp)));
    }

    bool SpeedClamp(float &) const;

    bool SpeedClamp(Attrib::TAttrib<float> &) const;

    bool Set_SpeedClamp(const float &);

private:
    static unsigned int GetLayoutSize();

    static const camera_tracker &ConvertFromInstance(const Attrib::Instance &);

    static camera_tracker &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAMERA_TRACKER_H
