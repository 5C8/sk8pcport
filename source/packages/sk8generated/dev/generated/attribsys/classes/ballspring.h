// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::ballspring: generated accessors for the "ballspring" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_BALLSPRING_H
#define GENERATED_ATTRIBSYS_CLASSES_BALLSPRING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Tuning of a ball spring: the ball's mass, the displacement, velocity and maximum offset factors,
/// whether drives are used with their linear drive type, strength and displacement, and a debug
/// display switch. The PDB records the class, but no function or data symbol of the binary refers
/// to it: every member is only declared.
class ballspring : private Attrib::Instance
{
    typedef float TypeOf_CalcDisplacementFactor;
    typedef float TypeOf_CalcMaxOffset;
    typedef float TypeOf_CalcVelFactor;
    typedef float TypeOf_DriveDsp;
    typedef float TypeOf_DriveStr;
    typedef unsigned int TypeOf_LinearDriveType;
    typedef float TypeOf_MassOfBall;
    typedef bool TypeOf_ShowBallSpring;
    typedef bool TypeOf_UseDrives;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float CalcVelFactor;
        float DriveDsp;
        float CalcDisplacementFactor;
        unsigned int LinearDriveType;
        bool ShowBallSpring;
        bool UseDrives;
        float MassOfBall;
        float DriveStr;
        float CalcMaxOffset;
    };

    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    ballspring(unsigned __int64, unsigned int);

    ballspring(const Attrib::RefSpec &, unsigned int);

    ballspring(const Attrib::Instance &);

    ballspring(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~ballspring();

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

    const ballspring &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const ballspring &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const ballspring &) const;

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

    const float &CalcDisplacementFactor() const;

    bool CalcDisplacementFactor(float &) const;

    bool CalcDisplacementFactor(Attrib::TAttrib<float> &) const;

    bool Set_CalcDisplacementFactor(const float &);

    const float &CalcMaxOffset() const;

    bool CalcMaxOffset(float &) const;

    bool CalcMaxOffset(Attrib::TAttrib<float> &) const;

    bool Set_CalcMaxOffset(const float &);

    const float &CalcVelFactor() const;

    bool CalcVelFactor(float &) const;

    bool CalcVelFactor(Attrib::TAttrib<float> &) const;

    bool Set_CalcVelFactor(const float &);

    const float &DriveDsp() const;

    bool DriveDsp(float &) const;

    bool DriveDsp(Attrib::TAttrib<float> &) const;

    bool Set_DriveDsp(const float &);

    const float &DriveStr() const;

    bool DriveStr(float &) const;

    bool DriveStr(Attrib::TAttrib<float> &) const;

    bool Set_DriveStr(const float &);

    const unsigned int &LinearDriveType() const;

    bool LinearDriveType(unsigned int &) const;

    bool LinearDriveType(Attrib::TAttrib<unsigned int> &) const;

    bool Set_LinearDriveType(const unsigned int &);

    const float &MassOfBall() const;

    bool MassOfBall(float &) const;

    bool MassOfBall(Attrib::TAttrib<float> &) const;

    bool Set_MassOfBall(const float &);

    const bool &ShowBallSpring() const;

    bool ShowBallSpring(bool &) const;

    bool ShowBallSpring(Attrib::TAttrib<bool> &) const;

    bool Set_ShowBallSpring(const bool &);

    const bool &UseDrives() const;

    bool UseDrives(bool &) const;

    bool UseDrives(Attrib::TAttrib<bool> &) const;

    bool Set_UseDrives(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const ballspring &ConvertFromInstance(const Attrib::Instance &);

    static ballspring &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_BALLSPRING_H
