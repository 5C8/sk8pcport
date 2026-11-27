// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::presentationmanager: generated accessors for the "presentationmanager" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PRESENTATIONMANAGER_H
#define GENERATED_ATTRIBSYS_CLASSES_PRESENTATIONMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "util/pointgraph.h"

namespace Attrib {
namespace Gen {

/// Presentation tuning of manual time control (replay scrubbing): the fastest and slowest time
/// steps, the trigger to time step ratio curve and whether the replay camera heading follows the
/// velocity; created by Sk8::Camera::CameraManager and Sk8::ManualTimeController::Implementation,
/// read by ManualTimeController::Implementation::ReadStickInput.
class presentationmanager : private Attrib::Instance
{
    typedef float TypeOf_FastestdT;
    typedef float TypeOf_SlowestdT;
    typedef Sk8::PointGraphData16 TypeOf_TriggerToDTRatio;
    typedef bool TypeOf_UseVelocityForReplayCameraHeading;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        bool UseVelocityForReplayCameraHeading;
        float SlowestdT;
        float FastestdT;
    };

    // 0x82962D88
    static unsigned __int64 ClassKey()
    {
        return 0xD39481FD2BBB40BEull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x829724D0
    presentationmanager(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    presentationmanager(const Attrib::RefSpec &, unsigned int);

    presentationmanager(const Attrib::Instance &);

    presentationmanager(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82962D80
    ~presentationmanager()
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

    const presentationmanager &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const presentationmanager &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const presentationmanager &) const;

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

    // 0x82CAD9E8
    const float &FastestdT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FastestdT;
    }

    bool FastestdT(float &) const;

    bool FastestdT(Attrib::TAttrib<float> &) const;

    bool Set_FastestdT(const float &);

    // 0x82CAD9F8
    const float &SlowestdT() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SlowestdT;
    }

    bool SlowestdT(float &) const;

    bool SlowestdT(Attrib::TAttrib<float> &) const;

    bool Set_SlowestdT(const float &);

    // 0x82CADA08
    const Sk8::PointGraphData16 &TriggerToDTRatio() const
    {
        const TypeOf_TriggerToDTRatio *value = static_cast<const TypeOf_TriggerToDTRatio *>(GetAttributePointer(0xD7A7E0B7E0AC66DBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TriggerToDTRatio *>(Attrib::DefaultDataArea(sizeof(TypeOf_TriggerToDTRatio)));
    }

    bool TriggerToDTRatio(Sk8::PointGraphData16 &) const;

    bool TriggerToDTRatio(Attrib::TAttrib<Sk8::PointGraphData16> &) const;

    bool Set_TriggerToDTRatio(const Sk8::PointGraphData16 &);

    const bool &UseVelocityForReplayCameraHeading() const;

    bool UseVelocityForReplayCameraHeading(bool &) const;

    bool UseVelocityForReplayCameraHeading(Attrib::TAttrib<bool> &) const;

    bool Set_UseVelocityForReplayCameraHeading(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const presentationmanager &ConvertFromInstance(const Attrib::Instance &);

    static presentationmanager &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PRESENTATIONMANAGER_H
