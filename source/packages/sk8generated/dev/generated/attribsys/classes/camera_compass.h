// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera_compass: generated accessors for the "camera_compass" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAMERA_COMPASS_H
#define GENERATED_ATTRIBSYS_CLASSES_CAMERA_COMPASS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/output/data/physout_camera.h"
#include "state/content/skaterphysattnames.h"
#include "state/stateconditionfactory.h"
#include "entity/actiongraph.h"
#line 17

namespace Attrib {
namespace Gen {

/// Tuning of the camera's compass (heading) behaviour: dead-zone size, smoothing and speeds,
/// minimum yaw speed and the automatic line-up (delay and speed); held by
/// Sk8::Camera::CameraAttribManager (mAttribsCameraCompass); all its attributes are layout
/// attributes.
class camera_compass : private Attrib::Instance
{
    typedef float TypeOf_AutoLineupSpeed;
    typedef float TypeOf_DeadzoneSizeSmoothing;
    typedef float TypeOf_MaxDeadzoneSize;
    typedef float TypeOf_MaxDeadzoneSpeed;
    typedef float TypeOf_MinDeadzoneSpeed;
    typedef float TypeOf_MinYawSpeed;
    typedef float TypeOf_TimeBeforeAutoLineup;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float DeadzoneSizeSmoothing;
        float MinDeadzoneSpeed;
        float MaxDeadzoneSpeed;
        float TimeBeforeAutoLineup;
        float MaxDeadzoneSize;
        float AutoLineupSpeed;
        float MinYawSpeed;
    };

    // 0x82962048
    static unsigned __int64 ClassKey()
    {
        return 0x901ABC79A7DB1E0Aull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82971E28
    camera_compass(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    camera_compass(const Attrib::RefSpec &, unsigned int);

    camera_compass(const Attrib::Instance &);

    // 0x82971DC8
    camera_compass(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82961FF0
    ~camera_compass()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x82962000
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x82961FF8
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

    // 0x82962008
    const camera_compass &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x82971EC8
    const camera_compass &operator=(const camera_compass &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const camera_compass &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const camera_compass &) const;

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

    // 0x82971F08
    const float &AutoLineupSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->AutoLineupSpeed;
    }

    bool AutoLineupSpeed(float &) const;

    bool AutoLineupSpeed(Attrib::TAttrib<float> &) const;

    bool Set_AutoLineupSpeed(const float &);

    // 0x82971F18
    const float &DeadzoneSizeSmoothing() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeadzoneSizeSmoothing;
    }

    bool DeadzoneSizeSmoothing(float &) const;

    bool DeadzoneSizeSmoothing(Attrib::TAttrib<float> &) const;

    bool Set_DeadzoneSizeSmoothing(const float &);

    // 0x82971F28
    const float &MaxDeadzoneSize() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDeadzoneSize;
    }

    bool MaxDeadzoneSize(float &) const;

    bool MaxDeadzoneSize(Attrib::TAttrib<float> &) const;

    bool Set_MaxDeadzoneSize(const float &);

    // 0x82971F38
    const float &MaxDeadzoneSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDeadzoneSpeed;
    }

    bool MaxDeadzoneSpeed(float &) const;

    bool MaxDeadzoneSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MaxDeadzoneSpeed(const float &);

    // 0x82971F48
    const float &MinDeadzoneSpeed() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinDeadzoneSpeed;
    }

    bool MinDeadzoneSpeed(float &) const;

    bool MinDeadzoneSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MinDeadzoneSpeed(const float &);

    const float &MinYawSpeed() const;

    bool MinYawSpeed(float &) const;

    bool MinYawSpeed(Attrib::TAttrib<float> &) const;

    bool Set_MinYawSpeed(const float &);

    // 0x82971F58
    const float &TimeBeforeAutoLineup() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TimeBeforeAutoLineup;
    }

    bool TimeBeforeAutoLineup(float &) const;

    bool TimeBeforeAutoLineup(Attrib::TAttrib<float> &) const;

    bool Set_TimeBeforeAutoLineup(const float &);

private:
    static unsigned int GetLayoutSize();

    static const camera_compass &ConvertFromInstance(const Attrib::Instance &);

    static camera_compass &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAMERA_COMPASS_H
