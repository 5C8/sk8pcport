// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::slowmotion_controller: generated accessors for the "slowmotion_controller" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_SLOWMOTION_CONTROLLER_H
#define GENERATED_ATTRIBSYS_CLASSES_SLOWMOTION_CONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"
#include "generated/attribsys/classes/physics_slide_hash.h"
#include "anim/animtree/mirror.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_systemreckoning.h"
#include "physics/output/data/physout_trick.h"
#include "singletons/thejuiceskatesimmanager.h"
#include "singletons/themusicsystem.h"
#include "physics/skateboard/physicsskateboard.h"
namespace Attrib {
namespace Gen {

/// Tuning of the slow-motion controller: the time scale graph and the frame rate at time scale one;
/// read by the Sk8::Behaviours::SlowMotionController constructor.
class slowmotion_controller : private Attrib::Instance
{
    typedef float TypeOf_fps_at_scale_one;
    typedef Sk8::PointGraphData16 TypeOf_timescale;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Sk8::PointGraphData16 timescale;
        float fps_at_scale_one;
    };

    // 0x82FE5650
    static unsigned __int64 ClassKey()
    {
        return 0x0A12455A15069596ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82FE9210
    slowmotion_controller(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    slowmotion_controller(const Attrib::RefSpec &, unsigned int);

    slowmotion_controller(const Attrib::Instance &);

    slowmotion_controller(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82FE5648
    ~slowmotion_controller()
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

    const slowmotion_controller &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const slowmotion_controller &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const slowmotion_controller &) const;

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

    // 0x83048C20
    const float &fps_at_scale_one() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->fps_at_scale_one;
    }

    bool fps_at_scale_one(float &) const;

    bool fps_at_scale_one(Attrib::TAttrib<float> &) const;

    bool Set_fps_at_scale_one(const float &);

    // 0x83048C30
    const Sk8::PointGraphData16 &timescale() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->timescale;
    }

    bool timescale(Sk8::PointGraphData16 &) const;

    bool timescale(Attrib::TAttrib<Sk8::PointGraphData16> &) const;

    bool Set_timescale(const Sk8::PointGraphData16 &);

private:
    static unsigned int GetLayoutSize();

    static const slowmotion_controller &ConvertFromInstance(const Attrib::Instance &);

    static slowmotion_controller &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_SLOWMOTION_CONTROLLER_H
