// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::skater_breadcrumbs: generated accessors for the "skater_breadcrumbs" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_SKATER_BREADCRUMBS_H
#define GENERATED_ATTRIBSYS_CLASSES_SKATER_BREADCRUMBS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// Tuning of the skater's breadcrumbs (respawn points): the minimum distance and ticks in a state
/// before a new breadcrumb, the collision test capsule, the minimum Y slope, the maximum nav mesh
/// score and ground distance, and the minimum distances to pedestrians and vehicles for a respawn;
/// read by the Sk8::Skater::BreadCrumbManager::Implementation constructor.
class skater_breadcrumbs : private Attrib::Instance
{
    typedef float TypeOf_CapsuleHeightForCollisionTest;
    typedef float TypeOf_CapsuleRadiusForCollisionTest;
    typedef float TypeOf_MaxDistToGroundForRespawn;
    typedef float TypeOf_MaxNavMeshScoreForBreadCrumb;
    typedef float TypeOf_MinAllowedYAxisYSlope;
    typedef float TypeOf_MinDistBeforeNewBreadCrumb;
    typedef float TypeOf_MinDistToPedestriansForRespawn;
    typedef float TypeOf_MinDistToVehicleForRespawn;
    typedef int TypeOf_MinTicksInStateBeforeBreadCrumb;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float MinDistToPedestriansForRespawn;
        float MaxNavMeshScoreForBreadCrumb;
        float MaxDistToGroundForRespawn;
        float CapsuleRadiusForCollisionTest;
        float CapsuleHeightForCollisionTest;
        float MinDistBeforeNewBreadCrumb;
        float MinDistToVehicleForRespawn;
        float MinAllowedYAxisYSlope;
        int MinTicksInStateBeforeBreadCrumb;
    };

    // 0x82A3CEB8
    static unsigned __int64 ClassKey()
    {
        return 0x12B64C0E804B0853ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82A41B38
    skater_breadcrumbs(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    skater_breadcrumbs(const Attrib::RefSpec &, unsigned int);

    skater_breadcrumbs(const Attrib::Instance &);

    skater_breadcrumbs(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82A3CEB0
    ~skater_breadcrumbs()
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

    const skater_breadcrumbs &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const skater_breadcrumbs &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const skater_breadcrumbs &) const;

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

    // 0x82A3CED8
    const float &CapsuleHeightForCollisionTest() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CapsuleHeightForCollisionTest;
    }

    bool CapsuleHeightForCollisionTest(float &) const;

    bool CapsuleHeightForCollisionTest(Attrib::TAttrib<float> &) const;

    bool Set_CapsuleHeightForCollisionTest(const float &);

    // 0x82A3CEE8
    const float &CapsuleRadiusForCollisionTest() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->CapsuleRadiusForCollisionTest;
    }

    bool CapsuleRadiusForCollisionTest(float &) const;

    bool CapsuleRadiusForCollisionTest(Attrib::TAttrib<float> &) const;

    bool Set_CapsuleRadiusForCollisionTest(const float &);

    // 0x82A3CEF8
    const float &MaxDistToGroundForRespawn() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxDistToGroundForRespawn;
    }

    bool MaxDistToGroundForRespawn(float &) const;

    bool MaxDistToGroundForRespawn(Attrib::TAttrib<float> &) const;

    bool Set_MaxDistToGroundForRespawn(const float &);

    // 0x82A3CF08
    const float &MaxNavMeshScoreForBreadCrumb() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MaxNavMeshScoreForBreadCrumb;
    }

    bool MaxNavMeshScoreForBreadCrumb(float &) const;

    bool MaxNavMeshScoreForBreadCrumb(Attrib::TAttrib<float> &) const;

    bool Set_MaxNavMeshScoreForBreadCrumb(const float &);

    // 0x82A3CF18
    const float &MinAllowedYAxisYSlope() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinAllowedYAxisYSlope;
    }

    bool MinAllowedYAxisYSlope(float &) const;

    bool MinAllowedYAxisYSlope(Attrib::TAttrib<float> &) const;

    bool Set_MinAllowedYAxisYSlope(const float &);

    // 0x82A3CF28
    const float &MinDistBeforeNewBreadCrumb() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinDistBeforeNewBreadCrumb;
    }

    bool MinDistBeforeNewBreadCrumb(float &) const;

    bool MinDistBeforeNewBreadCrumb(Attrib::TAttrib<float> &) const;

    bool Set_MinDistBeforeNewBreadCrumb(const float &);

    // 0x82A3CF38
    const float &MinDistToPedestriansForRespawn() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinDistToPedestriansForRespawn;
    }

    bool MinDistToPedestriansForRespawn(float &) const;

    bool MinDistToPedestriansForRespawn(Attrib::TAttrib<float> &) const;

    bool Set_MinDistToPedestriansForRespawn(const float &);

    // 0x82A3CF48
    const float &MinDistToVehicleForRespawn() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinDistToVehicleForRespawn;
    }

    bool MinDistToVehicleForRespawn(float &) const;

    bool MinDistToVehicleForRespawn(Attrib::TAttrib<float> &) const;

    bool Set_MinDistToVehicleForRespawn(const float &);

    // 0x82A3CF58
    const int &MinTicksInStateBeforeBreadCrumb() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinTicksInStateBeforeBreadCrumb;
    }

    bool MinTicksInStateBeforeBreadCrumb(int &) const;

    bool MinTicksInStateBeforeBreadCrumb(Attrib::TAttrib<int> &) const;

    bool Set_MinTicksInStateBeforeBreadCrumb(const int &);

private:
    static unsigned int GetLayoutSize();

    static const skater_breadcrumbs &ConvertFromInstance(const Attrib::Instance &);

    static skater_breadcrumbs &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_SKATER_BREADCRUMBS_H
