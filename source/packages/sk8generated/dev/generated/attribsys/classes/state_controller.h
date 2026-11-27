// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::state_controller: generated accessors for the "state_controller" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_STATE_CONTROLLER_H
#define GENERATED_ATTRIBSYS_CLASSES_STATE_CONTROLLER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Debug setting of the state controller: whether the states are displayed (DisplayStates). The PDB
/// records the class, but no function or data symbol of the binary refers to it: every member is
/// only declared.
class state_controller : private Attrib::Instance
{
    typedef bool TypeOf_DisplayStates;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    state_controller(unsigned __int64, unsigned int);

    state_controller(const Attrib::RefSpec &, unsigned int);

    state_controller(const Attrib::Instance &);

    state_controller(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~state_controller();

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

    const state_controller &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const state_controller &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const state_controller &) const;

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

    const bool &DisplayStates() const;

    bool DisplayStates(bool &) const;

    bool DisplayStates(Attrib::TAttrib<bool> &) const;

    bool Set_DisplayStates(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const state_controller &ConvertFromInstance(const Attrib::Instance &);

    static state_controller &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_STATE_CONTROLLER_H
