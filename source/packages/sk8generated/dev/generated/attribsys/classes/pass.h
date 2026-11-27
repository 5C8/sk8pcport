// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::pass: generated accessors for the "pass" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PASS_H
#define GENERATED_ATTRIBSYS_CLASSES_PASS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "render/RenderView.h"
#include "generated/attribsys/classes/material_model_hash.h"

namespace Attrib {
namespace Gen {

/// A render pass: its GUID, its viewport parameters (Sk8::Render::tViewportData) and a Test value.
/// The PDB records the class, but no function or data symbol of the binary refers to it: every
/// member is only declared.
class pass : private Attrib::Instance
{
    typedef int TypeOf_GUID;
    typedef float TypeOf_Test;
    typedef Sk8::Render::tViewportData TypeOf_viewport_params;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    pass(unsigned __int64, unsigned int);

    pass(const Attrib::RefSpec &, unsigned int);

    pass(const Attrib::Instance &);

    pass(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~pass();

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

    const pass &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const pass &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const pass &) const;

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

    const int &GUID() const;

    bool GUID(int &) const;

    bool GUID(Attrib::TAttrib<int> &) const;

    bool Set_GUID(const int &);

    const float &Test() const;

    bool Test(float &) const;

    bool Test(Attrib::TAttrib<float> &) const;

    bool Set_Test(const float &);

    const Sk8::Render::tViewportData &viewport_params() const;

    bool viewport_params(Sk8::Render::tViewportData &) const;

    bool viewport_params(Attrib::TAttrib<Sk8::Render::tViewportData> &) const;

    bool Set_viewport_params(const Sk8::Render::tViewportData &);

private:
    static unsigned int GetLayoutSize();

    static const pass &ConvertFromInstance(const Attrib::Instance &);

    static pass &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PASS_H
