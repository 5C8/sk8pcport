// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::camera_tether_behaviour: generated accessors for the "camera_tether_behaviour" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAMERA_TETHER_BEHAVIOUR_H
#define GENERATED_ATTRIBSYS_CLASSES_CAMERA_TETHER_BEHAVIOUR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"

namespace Attrib {
namespace Gen {

/// Tuning of the camera tether: the initial relative orientation and whether the camera is locked
/// to the skateboard and positioned strictly. The PDB records the class, but no function or data
/// symbol of the binary refers to it: every member is only declared.
class camera_tether_behaviour : private Attrib::Instance
{
    typedef rw::math::vpu::Vector3 TypeOf_initial_relative_orientation;
    typedef bool TypeOf_lock_camera_to_skateboard;
    typedef bool TypeOf_strict_camera_positioning;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        bool lock_camera_to_skateboard;
        bool strict_camera_positioning;
    };

    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    camera_tether_behaviour(unsigned __int64, unsigned int);

    camera_tether_behaviour(const Attrib::RefSpec &, unsigned int);

    camera_tether_behaviour(const Attrib::Instance &);

    camera_tether_behaviour(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~camera_tether_behaviour();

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

    const camera_tether_behaviour &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const camera_tether_behaviour &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const camera_tether_behaviour &) const;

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

    const rw::math::vpu::Vector3 &initial_relative_orientation() const;

    bool initial_relative_orientation(rw::math::vpu::Vector3 &) const;

    bool initial_relative_orientation(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_initial_relative_orientation(const rw::math::vpu::Vector3 &);

    const bool &lock_camera_to_skateboard() const;

    bool lock_camera_to_skateboard(bool &) const;

    bool lock_camera_to_skateboard(Attrib::TAttrib<bool> &) const;

    bool Set_lock_camera_to_skateboard(const bool &);

    const bool &strict_camera_positioning() const;

    bool strict_camera_positioning(bool &) const;

    bool strict_camera_positioning(Attrib::TAttrib<bool> &) const;

    bool Set_strict_camera_positioning(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const camera_tether_behaviour &ConvertFromInstance(const Attrib::Instance &);

    static camera_tether_behaviour &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAMERA_TETHER_BEHAVIOUR_H
