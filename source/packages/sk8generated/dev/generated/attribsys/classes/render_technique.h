// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::render_technique: generated accessors for the "render_technique" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_RENDER_TECHNIQUE_H
#define GENERATED_ATTRIBSYS_CLASSES_RENDER_TECHNIQUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// A render technique, identified by its GUID. The PDB records the class, but no function or data
/// symbol of the binary refers to it: every member is only declared.
class render_technique : private Attrib::Instance
{
    typedef unsigned int TypeOf_GUID;
    typedef const char *TypeOf_name;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    render_technique(unsigned __int64, unsigned int);

    render_technique(const Attrib::RefSpec &, unsigned int);

    render_technique(const Attrib::Instance &);

    render_technique(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~render_technique();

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

    const render_technique &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const render_technique &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const render_technique &) const;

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

    const unsigned int &GUID() const;

    bool GUID(unsigned int &) const;

    bool GUID(Attrib::TAttrib<unsigned int> &) const;

    bool Set_GUID(const unsigned int &);

    const char *const &name() const;

    bool name(const char *&) const;

    bool name(Attrib::TAttrib<char const *> &) const;

    bool Set_name(const char *const &);

private:
    static unsigned int GetLayoutSize();

    static const render_technique &ConvertFromInstance(const Attrib::Instance &);

    static render_technique &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_RENDER_TECHNIQUE_H
