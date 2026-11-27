// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::scoring_trick: generated accessors for the "scoring_trick" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_SCORING_TRICK_H
#define GENERATED_ATTRIBSYS_CLASSES_SCORING_TRICK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "be/be_online.h"
#include "generated/attribsys/codegen.h"
#include "score/trickpattern.h"
#include "sk8extern/script/luascript_t.h"
namespace Attrib {
namespace Gen {

/// A trick of the trick database, one collection per trick: scorable ID and category, trick type
/// and difficulty, base score, minimum trick time, trick metric types and points, fakie and switch
/// variants, substitute trick group, button inputs (regular and goofy), controller gesture, sorting
/// index and tutorial index and type; read by Sk8::Score::TrickDatabase (ConstructFromAttribSys,
/// CollectTrickData, VerifyTrickData, GetTrickHALName) and
/// Sk8::Score::TrickScoringSettings::LookupTrick.
class scoring_trick : private Attrib::Instance
{
    typedef int TypeOf_BaseScore;
    typedef Sk8::BE::eSk8ControllerGesture TypeOf_ControllerGesture;
    typedef Sk8::Score::EScorableID TypeOf_FakieVariant;
    typedef float TypeOf_MinTrickTime;
    typedef Sk8::Score::TrickMetricPoints TypeOf_mTrickMetricPoints;
    typedef Sk8::Score::TrickMetricTypes TypeOf_mTrickMetricTypes;
    typedef const char *TypeOf_name;
    typedef Sk8::Score::EScorableID TypeOf_ScorableID;
    typedef Sk8::Score::EScorableIDCategory TypeOf_ScorableType;
    typedef int TypeOf_SortingIndex;
    typedef unsigned int TypeOf_SubstituteTrickGroup;
    typedef Sk8::Score::EScorableID TypeOf_SwitchVariant;
    typedef Sk8::Score::ETrickInput TypeOf_TrickButtonInputs;
    typedef Sk8::Score::ETrickInput TypeOf_TrickButtonInputsGoofy;
    typedef const char *TypeOf_TrickDescription_HAL;
    typedef Sk8::Score::ETrickDifficulty TypeOf_TrickDifficulty;
    typedef const char *TypeOf_TrickName;
    typedef const char *TypeOf_TrickName_HAL;
    typedef int TypeOf_TrickTutorialIndex;
    typedef Sk8::Score::ETrickType TypeOf_TrickTutorialType;
    typedef Sk8::Score::ETrickType TypeOf_TrickType;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        const char *TrickName_HAL;
        const char *TrickDescription_HAL;
        const char *name;
        const char *TrickName;
        Sk8::Score::TrickMetricPoints mTrickMetricPoints;
        Sk8::Score::TrickMetricTypes mTrickMetricTypes;
        Attrib::Private _Array_TrickButtonInputsGoofy;
        Sk8::Score::ETrickInput TrickButtonInputsGoofy[7];
        Attrib::Private _Array_TrickButtonInputs;
        Sk8::Score::ETrickInput TrickButtonInputs[7];
        int BaseScore;
        int SortingIndex;
        Sk8::Score::EScorableID FakieVariant;
        Sk8::BE::eSk8ControllerGesture ControllerGesture;
        float MinTrickTime;
        Sk8::Score::EScorableID SwitchVariant;
        unsigned int SubstituteTrickGroup;
        Sk8::Score::EScorableIDCategory ScorableType;
        Sk8::Score::ETrickDifficulty TrickDifficulty;
        Sk8::Score::EScorableID ScorableID;
        Sk8::Score::ETrickType TrickType;
    };

    // 0x82F80EF0
    static unsigned __int64 ClassKey()
    {
        return 0x6918469984A8C596ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82F829B8
    scoring_trick(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82FAA000
    scoring_trick(const Attrib::RefSpec &refSpec, unsigned int msgPort)
        : Attrib::Instance(refSpec, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    scoring_trick(const Attrib::Instance &);

    // 0x82F82958
    scoring_trick(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    // 0x82F80EE8
    ~scoring_trick()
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

    const scoring_trick &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const scoring_trick &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const scoring_trick &) const;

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

    // 0x82F82A58
    const int &BaseScore() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->BaseScore;
    }

    bool BaseScore(int &) const;

    bool BaseScore(Attrib::TAttrib<int> &) const;

    bool Set_BaseScore(const int &);

    // 0x82F82A68
    const Sk8::BE::eSk8ControllerGesture &ControllerGesture() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ControllerGesture;
    }

    bool ControllerGesture(Sk8::BE::eSk8ControllerGesture &) const;

    bool ControllerGesture(Attrib::TAttrib<enum Sk8::BE::eSk8ControllerGesture> &) const;

    bool Set_ControllerGesture(const Sk8::BE::eSk8ControllerGesture &);

    // 0x82F82A78
    const Sk8::Score::EScorableID &FakieVariant() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->FakieVariant;
    }

    bool FakieVariant(Sk8::Score::EScorableID &) const;

    bool FakieVariant(Attrib::TAttrib<enum Sk8::Score::EScorableID> &) const;

    bool Set_FakieVariant(const Sk8::Score::EScorableID &);

    // 0x82F82A88
    const float &MinTrickTime() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->MinTrickTime;
    }

    bool MinTrickTime(float &) const;

    bool MinTrickTime(Attrib::TAttrib<float> &) const;

    bool Set_MinTrickTime(const float &);

    // 0x82F82A98
    const Sk8::Score::TrickMetricPoints &mTrickMetricPoints() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->mTrickMetricPoints;
    }

    bool mTrickMetricPoints(Sk8::Score::TrickMetricPoints &) const;

    bool mTrickMetricPoints(Attrib::TAttrib<Sk8::Score::TrickMetricPoints> &) const;

    bool Set_mTrickMetricPoints(const Sk8::Score::TrickMetricPoints &);

    // 0x82F82AA8
    const Sk8::Score::TrickMetricTypes &mTrickMetricTypes() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->mTrickMetricTypes;
    }

    bool mTrickMetricTypes(Sk8::Score::TrickMetricTypes &) const;

    bool mTrickMetricTypes(Attrib::TAttrib<Sk8::Score::TrickMetricTypes> &) const;

    bool Set_mTrickMetricTypes(const Sk8::Score::TrickMetricTypes &);

    const char *const &name() const;

    bool name(const char *&) const;

    bool name(Attrib::TAttrib<char const *> &) const;

    bool Set_name(const char *const &);

    // 0x82F82AB8
    const Sk8::Score::EScorableID &ScorableID() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->ScorableID;
    }

    bool ScorableID(Sk8::Score::EScorableID &) const;

    bool ScorableID(Attrib::TAttrib<enum Sk8::Score::EScorableID> &) const;

    bool Set_ScorableID(const Sk8::Score::EScorableID &);

    const Sk8::Score::EScorableIDCategory &ScorableType() const;

    bool ScorableType(Sk8::Score::EScorableIDCategory &) const;

    bool ScorableType(Attrib::TAttrib<enum Sk8::Score::EScorableIDCategory> &) const;

    bool Set_ScorableType(const Sk8::Score::EScorableIDCategory &);

    // 0x82F82AC8
    const int &SortingIndex() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SortingIndex;
    }

    bool SortingIndex(int &) const;

    bool SortingIndex(Attrib::TAttrib<int> &) const;

    bool Set_SortingIndex(const int &);

    // 0x82F82AD8
    const unsigned int &SubstituteTrickGroup() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->SubstituteTrickGroup;
    }

    bool SubstituteTrickGroup(unsigned int &) const;

    bool SubstituteTrickGroup(Attrib::TAttrib<unsigned int> &) const;

    bool Set_SubstituteTrickGroup(const unsigned int &);

    const Sk8::Score::EScorableID &SwitchVariant() const;

    bool SwitchVariant(Sk8::Score::EScorableID &) const;

    bool SwitchVariant(Attrib::TAttrib<enum Sk8::Score::EScorableID> &) const;

    bool Set_SwitchVariant(const Sk8::Score::EScorableID &);

    // 0x82F82AE8
    const Sk8::Score::ETrickInput &TrickButtonInputs(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_TrickButtonInputs.GetLength())
            return layout->TrickButtonInputs[index];
        return *static_cast<const TypeOf_TrickButtonInputs *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrickButtonInputs)));
    }

    bool TrickButtonInputs(Sk8::Score::ETrickInput &, unsigned int) const;

    bool TrickButtonInputs(Attrib::TAttrib<enum Sk8::Score::ETrickInput> &) const;

    unsigned int Num_TrickButtonInputs() const;

    bool Set_TrickButtonInputs(const Sk8::Score::ETrickInput &, unsigned int);

    // 0x82F82B60
    const Sk8::Score::ETrickInput &TrickButtonInputsGoofy(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_TrickButtonInputsGoofy.GetLength())
            return layout->TrickButtonInputsGoofy[index];
        return *static_cast<const TypeOf_TrickButtonInputsGoofy *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrickButtonInputsGoofy)));
    }

    bool TrickButtonInputsGoofy(Sk8::Score::ETrickInput &, unsigned int) const;

    bool TrickButtonInputsGoofy(Attrib::TAttrib<enum Sk8::Score::ETrickInput> &) const;

    unsigned int Num_TrickButtonInputsGoofy() const;

    bool Set_TrickButtonInputsGoofy(const Sk8::Score::ETrickInput &, unsigned int);

    // 0x82F82BD8
    const char *const &TrickDescription_HAL() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrickDescription_HAL;
    }

    bool TrickDescription_HAL(const char *&) const;

    bool TrickDescription_HAL(Attrib::TAttrib<char const *> &) const;

    bool Set_TrickDescription_HAL(const char *const &);

    // 0x82F82BE8
    const Sk8::Score::ETrickDifficulty &TrickDifficulty() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrickDifficulty;
    }

    bool TrickDifficulty(Sk8::Score::ETrickDifficulty &) const;

    bool TrickDifficulty(Attrib::TAttrib<enum Sk8::Score::ETrickDifficulty> &) const;

    bool Set_TrickDifficulty(const Sk8::Score::ETrickDifficulty &);

    // 0x82F82BF8
    const char *const &TrickName() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrickName;
    }

    bool TrickName(const char *&) const;

    bool TrickName(Attrib::TAttrib<char const *> &) const;

    bool Set_TrickName(const char *const &);

    // 0x82F82C08
    const char *const &TrickName_HAL() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrickName_HAL;
    }

    bool TrickName_HAL(const char *&) const;

    bool TrickName_HAL(Attrib::TAttrib<char const *> &) const;

    bool Set_TrickName_HAL(const char *const &);

    const int &TrickTutorialIndex() const;

    bool TrickTutorialIndex(int &) const;

    bool TrickTutorialIndex(Attrib::TAttrib<int> &) const;

    bool Set_TrickTutorialIndex(const int &);

    // 0x82F80F10
    const Sk8::Score::ETrickType &TrickTutorialType() const
    {
        const TypeOf_TrickTutorialType *value = static_cast<const TypeOf_TrickTutorialType *>(GetAttributePointer(0xB7664CB6FF5798EAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_TrickTutorialType *>(Attrib::DefaultDataArea(sizeof(TypeOf_TrickTutorialType)));
    }

    bool TrickTutorialType(Sk8::Score::ETrickType &) const;

    bool TrickTutorialType(Attrib::TAttrib<enum Sk8::Score::ETrickType> &) const;

    bool Set_TrickTutorialType(const Sk8::Score::ETrickType &);

    // 0x82F82C18
    const Sk8::Score::ETrickType &TrickType() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->TrickType;
    }

    bool TrickType(Sk8::Score::ETrickType &) const;

    bool TrickType(Attrib::TAttrib<enum Sk8::Score::ETrickType> &) const;

    bool Set_TrickType(const Sk8::Score::ETrickType &);

private:
    static unsigned int GetLayoutSize();

    static const scoring_trick &ConvertFromInstance(const Attrib::Instance &);

    static scoring_trick &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_SCORING_TRICK_H
