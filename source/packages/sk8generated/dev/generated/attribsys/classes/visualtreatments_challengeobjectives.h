// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::visualtreatments_challengeobjectives: generated accessors for the "visualtreatments_challengeobjectives" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_CHALLENGEOBJECTIVES_H
#define GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_CHALLENGEOBJECTIVES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Visual treatment of challenge results: the graphs over time played when an objective is
/// completed and when a challenge is won; held by Sk8::VisualDirector::VDWriter
/// (mChallengeObjectivesAttribs, built by its constructor, read by _PrepareChallengeData).
class visualtreatments_challengeobjectives : private Attrib::Instance
{
    typedef Sk8::PointNegGraphData16 TypeOf_challenge_won_over_time;
    typedef Sk8::PointNegGraphData16 TypeOf_objective_complete_over_time;

public:
    // 0x82E841C0
    static unsigned __int64 ClassKey()
    {
        return 0xF332E7155560FC55ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82E855F0
    visualtreatments_challengeobjectives(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    visualtreatments_challengeobjectives(const Attrib::RefSpec &, unsigned int);

    visualtreatments_challengeobjectives(const Attrib::Instance &);

    visualtreatments_challengeobjectives(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82E841B8
    ~visualtreatments_challengeobjectives()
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

    const visualtreatments_challengeobjectives &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const visualtreatments_challengeobjectives &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const visualtreatments_challengeobjectives &) const;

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

    // 0x82E841E0
    const Sk8::PointNegGraphData16 &challenge_won_over_time() const
    {
        const TypeOf_challenge_won_over_time *value = static_cast<const TypeOf_challenge_won_over_time *>(GetAttributePointer(0x3470740ACC176507ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_challenge_won_over_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_challenge_won_over_time)));
    }

    bool challenge_won_over_time(Sk8::PointNegGraphData16 &) const;

    bool challenge_won_over_time(Attrib::TAttrib<Sk8::PointNegGraphData16> &) const;

    bool Set_challenge_won_over_time(const Sk8::PointNegGraphData16 &);

    // 0x82E84240
    const Sk8::PointNegGraphData16 &objective_complete_over_time() const
    {
        const TypeOf_objective_complete_over_time *value = static_cast<const TypeOf_objective_complete_over_time *>(GetAttributePointer(0x4F36D46878B3A902ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_objective_complete_over_time *>(Attrib::DefaultDataArea(sizeof(TypeOf_objective_complete_over_time)));
    }

    bool objective_complete_over_time(Sk8::PointNegGraphData16 &) const;

    bool objective_complete_over_time(Attrib::TAttrib<Sk8::PointNegGraphData16> &) const;

    bool Set_objective_complete_over_time(const Sk8::PointNegGraphData16 &);

private:
    static unsigned int GetLayoutSize();

    static const visualtreatments_challengeobjectives &ConvertFromInstance(const Attrib::Instance &);

    static visualtreatments_challengeobjectives &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_VISUALTREATMENTS_CHALLENGEOBJECTIVES_H
