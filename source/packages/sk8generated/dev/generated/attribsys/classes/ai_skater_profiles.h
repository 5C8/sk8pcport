// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::ai_skater_profiles: generated accessors for the "ai_skater_profiles" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AI_SKATER_PROFILES_H
#define GENERATED_ATTRIBSYS_CLASSES_AI_SKATER_PROFILES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/codegen.h"
#include "sk8extern/challenge/profiletrickentry.h"

namespace Attrib {
namespace Gen {

/// Trick profile of an AI skater: the weighted ollie and nollie trick lists
/// (Sk8::AI::ProfileTrickEntry arrays) and the ollie and nollie weights, whether it grabs and does
/// back or front flips, landing percentages by difficulty and per 180 degrees of spin, celebration
/// percentage and speed adjustment; read by the Sk8::AI::SkaterProfile constructor; all its
/// attributes are layout attributes.
class ai_skater_profiles : private Attrib::Instance
{
    typedef bool TypeOf_canBackOrFrontFlip;
    typedef bool TypeOf_canGrab;
    typedef float TypeOf_celebrationPercentage;
    typedef float TypeOf_landingPercentageBasic;
    typedef float TypeOf_landingPercentageHard;
    typedef float TypeOf_landingPercentageMedium;
    typedef float TypeOf_landingPercentagePer180SpinScalar;
    typedef const char *TypeOf_name;
    typedef float TypeOf_nollie;
    typedef Sk8::AI::ProfileTrickEntry TypeOf_nollieTrickWeights;
    typedef float TypeOf_ollie;
    typedef Sk8::AI::ProfileTrickEntry TypeOf_ollieTrickWeights;
    typedef float TypeOf_speedAdjustment;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        const char *name;
        Attrib::Private _Array_nollieTrickWeights;
        Sk8::AI::ProfileTrickEntry nollieTrickWeights[25];
        Attrib::Private _Array_ollieTrickWeights;
        Sk8::AI::ProfileTrickEntry ollieTrickWeights[19];
        float celebrationPercentage;
        bool canBackOrFrontFlip;
        float nollie;
        float landingPercentageBasic;
        float landingPercentageMedium;
        float landingPercentagePer180SpinScalar;
        float ollie;
        bool canGrab;
        float speedAdjustment;
        float landingPercentageHard;
    };

    // 0x827EE2B8
    static unsigned __int64 ClassKey()
    {
        return 0xE9407D230E506420ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x827FEC10
    ai_skater_profiles(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x829EAAF8
    ai_skater_profiles(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    ai_skater_profiles(const Attrib::Instance &);

    ai_skater_profiles(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x827EE260
    ~ai_skater_profiles()
    {
    }

    unsigned __int64 GetClass() const;

    // 0x827EE270
    const Attrib::Instance &GetBase() const
    {
        return *this;
    }

    // 0x827EE268
    Attrib::Instance &GetBase()
    {
        return *this;
    }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    // 0x827EE278
    const ai_skater_profiles &operator=(const Attrib::Instance &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    // 0x827FECB0
    const ai_skater_profiles &operator=(const ai_skater_profiles &rhs)
    {
        Attrib::Instance::operator=(rhs);
        return *this;
    }

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const ai_skater_profiles &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const ai_skater_profiles &) const;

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

    const bool &canBackOrFrontFlip() const;

    bool canBackOrFrontFlip(bool &) const;

    bool canBackOrFrontFlip(Attrib::TAttrib<bool> &) const;

    bool Set_canBackOrFrontFlip(const bool &);

    // 0x827FECF0
    const bool &canGrab() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->canGrab;
    }

    bool canGrab(bool &) const;

    bool canGrab(Attrib::TAttrib<bool> &) const;

    bool Set_canGrab(const bool &);

    // 0x827FED00
    const float &celebrationPercentage() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->celebrationPercentage;
    }

    bool celebrationPercentage(float &) const;

    bool celebrationPercentage(Attrib::TAttrib<float> &) const;

    bool Set_celebrationPercentage(const float &);

    // 0x827FED10
    const float &landingPercentageBasic() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landingPercentageBasic;
    }

    bool landingPercentageBasic(float &) const;

    bool landingPercentageBasic(Attrib::TAttrib<float> &) const;

    bool Set_landingPercentageBasic(const float &);

    // 0x827FED20
    const float &landingPercentageHard() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landingPercentageHard;
    }

    bool landingPercentageHard(float &) const;

    bool landingPercentageHard(Attrib::TAttrib<float> &) const;

    bool Set_landingPercentageHard(const float &);

    // 0x827FED30
    const float &landingPercentageMedium() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landingPercentageMedium;
    }

    bool landingPercentageMedium(float &) const;

    bool landingPercentageMedium(Attrib::TAttrib<float> &) const;

    bool Set_landingPercentageMedium(const float &);

    // 0x827FED40
    const float &landingPercentagePer180SpinScalar() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landingPercentagePer180SpinScalar;
    }

    bool landingPercentagePer180SpinScalar(float &) const;

    bool landingPercentagePer180SpinScalar(Attrib::TAttrib<float> &) const;

    bool Set_landingPercentagePer180SpinScalar(const float &);

    // 0x829EAB58
    const char *const &name() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->name;
    }

    // 0x829EAB68
    bool name(const char *&result) const
    {
        result = static_cast<const _LayoutStruct *>(GetLayoutPointer())->name;
        return true;
    }

    bool name(Attrib::TAttrib<char const *> &) const;

    bool Set_name(const char *const &);

    // 0x827FED50
    const float &nollie() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->nollie;
    }

    bool nollie(float &) const;

    bool nollie(Attrib::TAttrib<float> &) const;

    bool Set_nollie(const float &);

    // 0x827FED60
    const Sk8::AI::ProfileTrickEntry &nollieTrickWeights(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_nollieTrickWeights.GetLength())
            return layout->nollieTrickWeights[index];
        return *static_cast<const TypeOf_nollieTrickWeights *>(Attrib::DefaultDataArea(sizeof(TypeOf_nollieTrickWeights)));
    }

    bool nollieTrickWeights(Sk8::AI::ProfileTrickEntry &, unsigned int) const;

    bool nollieTrickWeights(Attrib::TAttrib<Sk8::AI::ProfileTrickEntry> &) const;

    // 0x827FEDD8
    unsigned int Num_nollieTrickWeights() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->_Array_nollieTrickWeights.GetLength();
    }

    bool Set_nollieTrickWeights(const Sk8::AI::ProfileTrickEntry &, unsigned int);

    // 0x827FEDE8
    const float &ollie() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ollie;
    }

    bool ollie(float &) const;

    bool ollie(Attrib::TAttrib<float> &) const;

    bool Set_ollie(const float &);

    // 0x827FEDF8
    const Sk8::AI::ProfileTrickEntry &ollieTrickWeights(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_ollieTrickWeights.GetLength())
            return layout->ollieTrickWeights[index];
        return *static_cast<const TypeOf_ollieTrickWeights *>(Attrib::DefaultDataArea(sizeof(TypeOf_ollieTrickWeights)));
    }

    bool ollieTrickWeights(Sk8::AI::ProfileTrickEntry &, unsigned int) const;

    bool ollieTrickWeights(Attrib::TAttrib<Sk8::AI::ProfileTrickEntry> &) const;

    // 0x827FEE70
    unsigned int Num_ollieTrickWeights() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->_Array_ollieTrickWeights.GetLength();
    }

    bool Set_ollieTrickWeights(const Sk8::AI::ProfileTrickEntry &, unsigned int);

    // 0x827FEE80
    const float &speedAdjustment() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->speedAdjustment;
    }

    bool speedAdjustment(float &) const;

    bool speedAdjustment(Attrib::TAttrib<float> &) const;

    bool Set_speedAdjustment(const float &);

private:
    static unsigned int GetLayoutSize();

    static const ai_skater_profiles &ConvertFromInstance(const Attrib::Instance &);

    static ai_skater_profiles &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AI_SKATER_PROFILES_H
