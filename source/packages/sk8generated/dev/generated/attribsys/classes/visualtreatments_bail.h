// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::visualtreatments_bail: generated accessors for the "visualtreatments_bail" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_BAIL_H
#define GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_BAIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_state.h"
namespace Attrib {
namespace Gen {

/// Visual treatment of a bail: how many seconds of head impact data are kept; held by
/// Sk8::VisualDirector::VDWriter (mBailAttribs, built by its constructor).
class visualtreatments_bail : private Attrib::Instance
{
    typedef float TypeOf_secondsofheadimpactdata;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float secondsofheadimpactdata;
    };

    // 0x82E842A8
    static unsigned __int64 ClassKey()
    {
        return 0xD552E0B10A9A104Full;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82E85668
    visualtreatments_bail(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    visualtreatments_bail(const Attrib::RefSpec &, unsigned int);

    visualtreatments_bail(const Attrib::Instance &);

    visualtreatments_bail(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82E842A0
    ~visualtreatments_bail()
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

    const visualtreatments_bail &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const visualtreatments_bail &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const visualtreatments_bail &) const;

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

    // 0x82E85708
    const float &secondsofheadimpactdata() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->secondsofheadimpactdata;
    }

    bool secondsofheadimpactdata(float &) const;

    bool secondsofheadimpactdata(Attrib::TAttrib<float> &) const;

    bool Set_secondsofheadimpactdata(const float &);

private:
    static unsigned int GetLayoutSize();

    static const visualtreatments_bail &ConvertFromInstance(const Attrib::Instance &);

    static visualtreatments_bail &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_BAIL_H
