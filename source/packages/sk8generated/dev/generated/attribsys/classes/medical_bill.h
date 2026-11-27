// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::medical_bill: generated accessors for the "medical_bill" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_MEDICAL_BILL_H
#define GENERATED_ATTRIBSYS_CLASSES_MEDICAL_BILL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// The medical bill of the skater's injuries: the cost per bone, broken bone, bruise and sprain,
/// and the faceplant and ouch costs; read by Sk8::BackEndState_MedicalBill (GetInjuryBaseCost,
/// GetInjuryCost, GetFacePlantCost, GetOuchCost) and the HUD's
/// Sk8::FE::HUDCmdTranslator::sMethod_GetMedicalBillAmount.
class medical_bill : private Attrib::Instance
{
    typedef int TypeOf_cost_faceplant;
    typedef int TypeOf_cost_ouch;
    typedef int TypeOf_cost_per_bone;
    typedef int TypeOf_cost_per_broken_bone;
    typedef int TypeOf_cost_per_bruise;
    typedef int TypeOf_cost_per_sprain;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        int cost_per_sprain;
        int cost_faceplant;
        int cost_ouch;
        int cost_per_broken_bone;
        int cost_per_bruise;
    };

    // 0x83837950
    static unsigned __int64 ClassKey()
    {
        return 0x503C5FB50AE024B9ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x838378B8
    medical_bill(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    medical_bill(const Attrib::RefSpec &, unsigned int);

    medical_bill(const Attrib::Instance &);

    medical_bill(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x83837928
    ~medical_bill()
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

    const medical_bill &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const medical_bill &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const medical_bill &) const;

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

    // 0x838ED280
    const int &cost_faceplant() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cost_faceplant;
    }

    bool cost_faceplant(int &) const;

    bool cost_faceplant(Attrib::TAttrib<int> &) const;

    bool Set_cost_faceplant(const int &);

    // 0x838ED2B0
    const int &cost_ouch() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cost_ouch;
    }

    bool cost_ouch(int &) const;

    bool cost_ouch(Attrib::TAttrib<int> &) const;

    bool Set_cost_ouch(const int &);

    // 0x83837968
    const int &cost_per_bone() const
    {
        const TypeOf_cost_per_bone *value = static_cast<const TypeOf_cost_per_bone *>(GetAttributePointer(0xC65C90FBE785D8ECull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cost_per_bone *>(Attrib::DefaultDataArea(sizeof(TypeOf_cost_per_bone)));
    }

    bool cost_per_bone(int &) const;

    bool cost_per_bone(Attrib::TAttrib<int> &) const;

    bool Set_cost_per_bone(const int &);

    // 0x838ED1F8
    const int &cost_per_broken_bone() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cost_per_broken_bone;
    }

    bool cost_per_broken_bone(int &) const;

    bool cost_per_broken_bone(Attrib::TAttrib<int> &) const;

    bool Set_cost_per_broken_bone(const int &);

    // 0x838ED228
    const int &cost_per_bruise() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cost_per_bruise;
    }

    bool cost_per_bruise(int &) const;

    bool cost_per_bruise(Attrib::TAttrib<int> &) const;

    bool Set_cost_per_bruise(const int &);

    // 0x838ED258
    const int &cost_per_sprain() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->cost_per_sprain;
    }

    bool cost_per_sprain(int &) const;

    bool cost_per_sprain(Attrib::TAttrib<int> &) const;

    bool Set_cost_per_sprain(const int &);

private:
    static unsigned int GetLayoutSize();

    static const medical_bill &ConvertFromInstance(const Attrib::Instance &);

    static medical_bill &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_MEDICAL_BILL_H
