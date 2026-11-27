// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::effects: generated accessors for the "effects" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_EFFECTS_H
#define GENERATED_ATTRIBSYS_CLASSES_EFFECTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// A render effect: the names of its vertex shader, pixel shader and depth-stencil state. The PDB
/// records the class, but no function or data symbol of the binary refers to it: every member is
/// only declared.
class effects : private Attrib::Instance
{
    typedef const char *TypeOf_DepthStencilStateName;
    typedef const char *TypeOf_PixelShaderName;
    typedef const char *TypeOf_VertexShaderName;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    effects(unsigned __int64, unsigned int);

    effects(const Attrib::RefSpec &, unsigned int);

    effects(const Attrib::Instance &);

    effects(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~effects();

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

    const effects &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const effects &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const effects &) const;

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

    const char *const &DepthStencilStateName() const;

    bool DepthStencilStateName(const char *&) const;

    bool DepthStencilStateName(Attrib::TAttrib<char const *> &) const;

    bool Set_DepthStencilStateName(const char *const &);

    const char *const &PixelShaderName() const;

    bool PixelShaderName(const char *&) const;

    bool PixelShaderName(Attrib::TAttrib<char const *> &) const;

    bool Set_PixelShaderName(const char *const &);

    const char *const &VertexShaderName() const;

    bool VertexShaderName(const char *&) const;

    bool VertexShaderName(Attrib::TAttrib<char const *> &) const;

    bool Set_VertexShaderName(const char *const &);

private:
    static unsigned int GetLayoutSize();

    static const effects &ConvertFromInstance(const Attrib::Instance &);

    static effects &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_EFFECTS_H
