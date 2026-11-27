// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::colour_cube: generated accessors for the "colour_cube" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_COLOUR_CUBE_H
#define GENERATED_ATTRIBSYS_CLASSES_COLOUR_CUBE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Attribute class with one signed char value (value). The PDB records the class, but no function
/// or data symbol of the binary refers to it: every member is only declared.
class colour_cube : private Attrib::Instance
{
    typedef signed char TypeOf_value;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    colour_cube(unsigned __int64, unsigned int);

    colour_cube(const Attrib::RefSpec &, unsigned int);

    colour_cube(const Attrib::Instance &);

    colour_cube(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~colour_cube();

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

    const colour_cube &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const colour_cube &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const colour_cube &) const;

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

    const signed char &value() const;

    bool value(signed char &) const;

    bool value(Attrib::TAttrib<signed char> &) const;

    bool Set_value(const signed char &);

private:
    static unsigned int GetLayoutSize();

    static const colour_cube &ConvertFromInstance(const Attrib::Instance &);

    static colour_cube &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_COLOUR_CUBE_H
