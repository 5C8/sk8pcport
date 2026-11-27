// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::six_axis: generated accessors for the "six_axis" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_SIX_AXIS_H
#define GENERATED_ATTRIBSYS_CLASSES_SIX_AXIS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Six-axis (motion sensing) controller mapping: the X and Z rotation maps (graphs); class key
/// built by the Sk8::GlobalAttributeCollection constructor (six_axis_default).
class six_axis : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData8 TypeOf_x_rot_map;
    typedef Sk8::PointNegGraphData4 TypeOf_z_rot_map;

public:
    // 0x830A2670
    static unsigned __int64 ClassKey()
    {
        return 0x95E42E5D54AAF833ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830AE180
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::six_axis");
    }

    static void operator delete(void *, void *);

    // 0x830AE1F8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::six_axis");
    }

    // 0x830AE278
    six_axis(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    six_axis(const Attrib::RefSpec &, unsigned int);

    six_axis(const Attrib::Instance &);

    six_axis(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x830A2668
    ~six_axis()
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

    const six_axis &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const six_axis &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const six_axis &) const;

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

    const Sk8::PointNegGraphData8 &x_rot_map() const;

    bool x_rot_map(Sk8::PointNegGraphData8 &) const;

    bool x_rot_map(Attrib::TAttrib<Sk8::PointNegGraphData8> &) const;

    bool Set_x_rot_map(const Sk8::PointNegGraphData8 &);

    const Sk8::PointNegGraphData4 &z_rot_map() const;

    bool z_rot_map(Sk8::PointNegGraphData4 &) const;

    bool z_rot_map(Attrib::TAttrib<Sk8::PointNegGraphData4> &) const;

    bool Set_z_rot_map(const Sk8::PointNegGraphData4 &);

private:
    static unsigned int GetLayoutSize();

    static const six_axis &ConvertFromInstance(const Attrib::Instance &);

    static six_axis &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_SIX_AXIS_H
