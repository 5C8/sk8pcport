// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::worldpainter_district: generated accessors for the "worldpainter_district" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_WORLDPAINTER_DISTRICT_H
#define GENERATED_ATTRIBSYS_CLASSES_WORLDPAINTER_DISTRICT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// A world-painter district; the class has no attributes. The PDB records the class, but no
/// function or data symbol of the binary refers to it: every member is only declared.
class worldpainter_district : private Attrib::Instance
{
    typedef const char *TypeOf_district_name;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    worldpainter_district(unsigned __int64, unsigned int);

    worldpainter_district(const Attrib::RefSpec &, unsigned int);

    worldpainter_district(const Attrib::Instance &);

    worldpainter_district(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~worldpainter_district();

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

    const worldpainter_district &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const worldpainter_district &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const worldpainter_district &) const;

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

    const char *const &district_name() const;

    bool district_name(const char *&) const;

    bool district_name(Attrib::TAttrib<char const *> &) const;

    bool Set_district_name(const char *const &);

private:
    static unsigned int GetLayoutSize();

    static const worldpainter_district &ConvertFromInstance(const Attrib::Instance &);

    static worldpainter_district &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_WORLDPAINTER_DISTRICT_H
