// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::cac_snapshot: generated accessors for the "cac_snapshot" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAC_SNAPSHOT_H
#define GENERATED_ATTRIBSYS_CLASSES_CAC_SNAPSHOT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "ext-include/maths/matrix.h"
#include "rw/math/vpu/vector3.h"

namespace Attrib {
namespace Gen {

/// Camera and background of the character creation (CAC) snapshot: camera position, rotation,
/// pitch, field of view and clip planes, and the background colour; read by Sk8::CACPresEntity
/// (SetupSnapshotCamera, GetSnapShotBGColour); all its attributes are layout attributes.
class cac_snapshot : private Attrib::Instance
{
    typedef float TypeOf_cameraFarPlane;
    typedef float TypeOf_cameraFieldOfView;
    typedef float TypeOf_cameraNearPlane;
    typedef float TypeOf_cameraPitch;
    typedef rw::math::vpu::Vector3 TypeOf_cameraPosition;
    typedef float TypeOf_cameraRotation;
    typedef Attrib::Types::FloatColour TypeOf_snapshotBGColour;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        rw::math::vpu::Vector3 cameraPosition;
        Attrib::Types::FloatColour snapshotBGColour;
        float cameraRotation;
        float cameraFarPlane;
        float cameraPitch;
        float cameraFieldOfView;
        float cameraNearPlane;

        _LayoutStruct();
    };

    // 0x82DF2498
    static unsigned __int64 ClassKey()
    {
        return 0x514FDC5627EC1BDEull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82DFA820
    cac_snapshot(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    cac_snapshot(const Attrib::RefSpec &, unsigned int);

    cac_snapshot(const Attrib::Instance &);

    cac_snapshot(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82DF2490
    ~cac_snapshot()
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

    const cac_snapshot &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const cac_snapshot &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const cac_snapshot &) const;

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

    // 0x82DF24B8
    const float &cameraFarPlane() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cameraFarPlane;
    }

    bool cameraFarPlane(float &) const;

    bool cameraFarPlane(Attrib::TAttrib<float> &) const;

    bool Set_cameraFarPlane(const float &);

    // 0x82DF24C8
    const float &cameraFieldOfView() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cameraFieldOfView;
    }

    bool cameraFieldOfView(float &) const;

    bool cameraFieldOfView(Attrib::TAttrib<float> &) const;

    bool Set_cameraFieldOfView(const float &);

    // 0x82DF24D8
    const float &cameraNearPlane() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cameraNearPlane;
    }

    bool cameraNearPlane(float &) const;

    bool cameraNearPlane(Attrib::TAttrib<float> &) const;

    bool Set_cameraNearPlane(const float &);

    // 0x82DF24E8
    const float &cameraPitch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cameraPitch;
    }

    bool cameraPitch(float &) const;

    bool cameraPitch(Attrib::TAttrib<float> &) const;

    bool Set_cameraPitch(const float &);

    // 0x82DF24F8
    const rw::math::vpu::Vector3 &cameraPosition() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cameraPosition;
    }

    bool cameraPosition(rw::math::vpu::Vector3 &) const;

    bool cameraPosition(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_cameraPosition(const rw::math::vpu::Vector3 &);

    // 0x82DF2508
    const float &cameraRotation() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cameraRotation;
    }

    bool cameraRotation(float &) const;

    bool cameraRotation(Attrib::TAttrib<float> &) const;

    bool Set_cameraRotation(const float &);

    // 0x82DF2518
    const Attrib::Types::FloatColour &snapshotBGColour() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->snapshotBGColour;
    }

    bool snapshotBGColour(Attrib::Types::FloatColour &) const;

    bool snapshotBGColour(Attrib::TAttrib<Attrib::Types::FloatColour> &) const;

    bool Set_snapshotBGColour(const Attrib::Types::FloatColour &);

private:
    static unsigned int GetLayoutSize();

    static const cac_snapshot &ConvertFromInstance(const Attrib::Instance &);

    static cac_snapshot &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAC_SNAPSHOT_H
