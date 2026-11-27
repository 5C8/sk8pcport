// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::visualtreatments_personalbests: generated accessors for the "visualtreatments_personalbests" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_PERSONALBESTS_H
#define GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_PERSONALBESTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Visual treatment of personal bests: the percentages of a record (basic, grind length, manual
/// length, longest power slide) needed to trigger it and the slow-down after a new personal best
/// (graph, percent on a broken record); held by Sk8::VisualDirector::VDWriter
/// (mPersonalBestsAttribs, built by its constructor, read by _UpdatePBs_And_Slow_Motion).
class visualtreatments_personalbests : private Attrib::Instance
{
    typedef float TypeOf_percentage_basic_required;
    typedef float TypeOf_percentage_grindlength_required;
    typedef float TypeOf_percentage_longestpowerslide_required;
    typedef float TypeOf_percentage_manuallength_required;
    typedef Sk8::PointNegGraphData16 TypeOf_slow_down_after_new_pb;
    typedef float TypeOf_slow_down_percent_on_broken_record;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float percentage_longestpowerslide_required;
        float slow_down_percent_on_broken_record;
        float percentage_manuallength_required;
        float percentage_grindlength_required;
        float percentage_basic_required;
    };

    // 0x82E84138
    static unsigned __int64 ClassKey()
    {
        return 0x720D40B3C3844C87ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82E85510
    visualtreatments_personalbests(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    visualtreatments_personalbests(const Attrib::RefSpec &, unsigned int);

    visualtreatments_personalbests(const Attrib::Instance &);

    visualtreatments_personalbests(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82E84130
    ~visualtreatments_personalbests()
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

    const visualtreatments_personalbests &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const visualtreatments_personalbests &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const visualtreatments_personalbests &) const;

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

    // 0x82E855B0
    const float &percentage_basic_required() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->percentage_basic_required;
    }

    bool percentage_basic_required(float &) const;

    bool percentage_basic_required(Attrib::TAttrib<float> &) const;

    bool Set_percentage_basic_required(const float &);

    const float &percentage_grindlength_required() const;

    bool percentage_grindlength_required(float &) const;

    bool percentage_grindlength_required(Attrib::TAttrib<float> &) const;

    bool Set_percentage_grindlength_required(const float &);

    // 0x82E855C0
    const float &percentage_longestpowerslide_required() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->percentage_longestpowerslide_required;
    }

    bool percentage_longestpowerslide_required(float &) const;

    bool percentage_longestpowerslide_required(Attrib::TAttrib<float> &) const;

    bool Set_percentage_longestpowerslide_required(const float &);

    // 0x82E855D0
    const float &percentage_manuallength_required() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->percentage_manuallength_required;
    }

    bool percentage_manuallength_required(float &) const;

    bool percentage_manuallength_required(Attrib::TAttrib<float> &) const;

    bool Set_percentage_manuallength_required(const float &);

    // 0x82E84158
    const Sk8::PointNegGraphData16 &slow_down_after_new_pb() const
    {
        const TypeOf_slow_down_after_new_pb *value = static_cast<const TypeOf_slow_down_after_new_pb *>(GetAttributePointer(0x49CE852A2094C19Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_slow_down_after_new_pb *>(Attrib::DefaultDataArea(sizeof(TypeOf_slow_down_after_new_pb)));
    }

    bool slow_down_after_new_pb(Sk8::PointNegGraphData16 &) const;

    bool slow_down_after_new_pb(Attrib::TAttrib<Sk8::PointNegGraphData16> &) const;

    bool Set_slow_down_after_new_pb(const Sk8::PointNegGraphData16 &);

    // 0x82E855E0
    const float &slow_down_percent_on_broken_record() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->slow_down_percent_on_broken_record;
    }

    bool slow_down_percent_on_broken_record(float &) const;

    bool slow_down_percent_on_broken_record(Attrib::TAttrib<float> &) const;

    bool Set_slow_down_percent_on_broken_record(const float &);

private:
    static unsigned int GetLayoutSize();

    static const visualtreatments_personalbests &ConvertFromInstance(const Attrib::Instance &);

    static visualtreatments_personalbests &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_PERSONALBESTS_H
