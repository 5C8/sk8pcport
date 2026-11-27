// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::livingworld_props: generated accessors for the "livingworld_props" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_PROPS_H
#define GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_PROPS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Flags of a living-world prop: whether it is active by default and whether it has an action
/// graph, a source plug-in or a transferable; ActiveByDefault, HasActionGraph and HasTransferable
/// read by the Sk8::Prop constructor.
class livingworld_props : private Attrib::Instance
{
    typedef const char *TypeOf_ActionGraphFileName;
    typedef bool TypeOf_ActiveByDefault;
    typedef bool TypeOf_HasActionGraph;
    typedef bool TypeOf_HasSourcePlugin;
    typedef bool TypeOf_HasTransferable;
    typedef const char *TypeOf_SourcePluginFileName;
    typedef const char *TypeOf_TransferableBehaviourFileName;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    livingworld_props(unsigned __int64, unsigned int);

    // 0x82B24210
    livingworld_props(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
    }

    livingworld_props(const Attrib::Instance &);

    livingworld_props(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82B24250
    ~livingworld_props()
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

    const livingworld_props &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const livingworld_props &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const livingworld_props &) const;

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

    // 0x82B24258
    const char *const &ActionGraphFileName() const
    {
        const TypeOf_ActionGraphFileName *value = static_cast<const TypeOf_ActionGraphFileName *>(GetAttributePointer(0xBC6CBC8E57518374ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ActionGraphFileName *>(Attrib::DefaultDataArea(sizeof(TypeOf_ActionGraphFileName)));
    }

    bool ActionGraphFileName(const char *&) const;

    bool ActionGraphFileName(Attrib::TAttrib<char const *> &) const;

    bool Set_ActionGraphFileName(const char *const &);

    // 0x82B242B8
    const bool &ActiveByDefault() const
    {
        const TypeOf_ActiveByDefault *value = static_cast<const TypeOf_ActiveByDefault *>(GetAttributePointer(0xEE83AF041D2A7661ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_ActiveByDefault *>(Attrib::DefaultDataArea(sizeof(TypeOf_ActiveByDefault)));
    }

    bool ActiveByDefault(bool &) const;

    bool ActiveByDefault(Attrib::TAttrib<bool> &) const;

    bool Set_ActiveByDefault(const bool &);

    // 0x82B24318
    const bool &HasActionGraph() const
    {
        const TypeOf_HasActionGraph *value = static_cast<const TypeOf_HasActionGraph *>(GetAttributePointer(0x9C946211BEB7673Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HasActionGraph *>(Attrib::DefaultDataArea(sizeof(TypeOf_HasActionGraph)));
    }

    bool HasActionGraph(bool &) const;

    bool HasActionGraph(Attrib::TAttrib<bool> &) const;

    bool Set_HasActionGraph(const bool &);

    const bool &HasSourcePlugin() const;

    bool HasSourcePlugin(bool &) const;

    bool HasSourcePlugin(Attrib::TAttrib<bool> &) const;

    bool Set_HasSourcePlugin(const bool &);

    // 0x82B24378
    const bool &HasTransferable() const
    {
        const TypeOf_HasTransferable *value = static_cast<const TypeOf_HasTransferable *>(GetAttributePointer(0x954F0A0CA319CDC2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_HasTransferable *>(Attrib::DefaultDataArea(sizeof(TypeOf_HasTransferable)));
    }

    bool HasTransferable(bool &) const;

    bool HasTransferable(Attrib::TAttrib<bool> &) const;

    bool Set_HasTransferable(const bool &);

    const char *const &SourcePluginFileName() const;

    bool SourcePluginFileName(const char *&) const;

    bool SourcePluginFileName(Attrib::TAttrib<char const *> &) const;

    bool Set_SourcePluginFileName(const char *const &);

    // 0x82B243D8
    const char *const &TransferableBehaviourFileName() const
    {
        const TypeOf_TransferableBehaviourFileName *value = static_cast<const TypeOf_TransferableBehaviourFileName *>(GetAttributePointer(0x48BD5E5A1C5EE7A1ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TransferableBehaviourFileName *>(Attrib::DefaultDataArea(sizeof(TypeOf_TransferableBehaviourFileName)));
    }

    bool TransferableBehaviourFileName(const char *&) const;

    bool TransferableBehaviourFileName(Attrib::TAttrib<char const *> &) const;

    bool Set_TransferableBehaviourFileName(const char *const &);

private:
    static unsigned int GetLayoutSize();

    static const livingworld_props &ConvertFromInstance(const Attrib::Instance &);

    static livingworld_props &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_LIVINGWORLD_PROPS_H
