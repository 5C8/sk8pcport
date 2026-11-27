// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::drivetest: generated accessors for the "drivetest" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_DRIVETEST_H
#define GENERATED_ATTRIBSYS_CLASSES_DRIVETEST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "rw/math/vpu/vector3.h"

namespace Attrib {
namespace Gen {

/// Test settings of a physics drive: linear and angular strength, spring and damping, whether each
/// is soft, and a load force. The PDB records the class, but no function or data symbol of the
/// binary refers to it: every member is only declared.
class drivetest : private Attrib::Instance
{
    typedef float TypeOf_Angular_Damp;
    typedef float TypeOf_Angular_Spring;
    typedef float TypeOf_Angular_Strength;
    typedef float TypeOf_Linear_Damp;
    typedef float TypeOf_Linear_Spring;
    typedef float TypeOf_Linear_Strength;
    typedef rw::math::vpu::Vector3 TypeOf_Load_Force;
    typedef bool TypeOf_Soft_Angular;
    typedef bool TypeOf_Soft_Linear;

public:
    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    drivetest(unsigned __int64, unsigned int);

    drivetest(const Attrib::RefSpec &, unsigned int);

    drivetest(const Attrib::Instance &);

    drivetest(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~drivetest();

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

    const drivetest &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const drivetest &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const drivetest &) const;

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

    const float &Angular_Damp() const;

    bool Angular_Damp(float &) const;

    bool Angular_Damp(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Damp(const float &);

    const float &Angular_Spring() const;

    bool Angular_Spring(float &) const;

    bool Angular_Spring(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Spring(const float &);

    const float &Angular_Strength() const;

    bool Angular_Strength(float &) const;

    bool Angular_Strength(Attrib::TAttrib<float> &) const;

    bool Set_Angular_Strength(const float &);

    const float &Linear_Damp() const;

    bool Linear_Damp(float &) const;

    bool Linear_Damp(Attrib::TAttrib<float> &) const;

    bool Set_Linear_Damp(const float &);

    const float &Linear_Spring() const;

    bool Linear_Spring(float &) const;

    bool Linear_Spring(Attrib::TAttrib<float> &) const;

    bool Set_Linear_Spring(const float &);

    const float &Linear_Strength() const;

    bool Linear_Strength(float &) const;

    bool Linear_Strength(Attrib::TAttrib<float> &) const;

    bool Set_Linear_Strength(const float &);

    const rw::math::vpu::Vector3 &Load_Force() const;

    bool Load_Force(rw::math::vpu::Vector3 &) const;

    bool Load_Force(Attrib::TAttrib<rw::math::vpu::Vector3> &) const;

    bool Set_Load_Force(const rw::math::vpu::Vector3 &);

    const bool &Soft_Angular() const;

    bool Soft_Angular(bool &) const;

    bool Soft_Angular(Attrib::TAttrib<bool> &) const;

    bool Set_Soft_Angular(const bool &);

    const bool &Soft_Linear() const;

    bool Soft_Linear(bool &) const;

    bool Soft_Linear(Attrib::TAttrib<bool> &) const;

    bool Set_Soft_Linear(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const drivetest &ConvertFromInstance(const Attrib::Instance &);

    static drivetest &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_DRIVETEST_H
