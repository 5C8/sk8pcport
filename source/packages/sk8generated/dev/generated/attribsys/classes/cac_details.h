// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::cac_details: generated accessors for the "cac_details" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_CAC_DETAILS_H
#define GENERATED_ATTRIBSYS_CLASSES_CAC_DETAILS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/codegen.h"

namespace Attrib {
namespace Gen {

/// The gesture sets, stances and styles a created character (CAC) can choose from (string arrays);
/// read by Sk8::BE::CACBackEnd (GetCharacterGestureSetsAvailable, GetCharacterStancesAvailable,
/// GetCharacterStylesAvailable); all its attributes are layout attributes, its functions /Od code.
class cac_details : private Attrib::Instance
{
    typedef const char *TypeOf_mGestureSets;
    typedef const char *TypeOf_mStances;
    typedef const char *TypeOf_mStyles;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Attrib::Private _Array_mStances;
        const char *mStances[5];
        Attrib::Private _Array_mGestureSets;
        const char *mGestureSets[5];
        Attrib::Private _Array_mStyles;
        const char *mStyles[10];
    };

    // 0x838E7C08
    static unsigned __int64 ClassKey()
    {
        return 0xC5A9B94508B2D97Cull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x838E7B70
    cac_details(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    cac_details(const Attrib::RefSpec &, unsigned int);

    cac_details(const Attrib::Instance &);

    cac_details(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x838E7BE0
    ~cac_details()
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

    const cac_details &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const cac_details &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const cac_details &) const;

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

    // 0x838E7D58
    const char *const &mGestureSets(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_mGestureSets.GetLength())
            return layout->mGestureSets[index];
        return *static_cast<const TypeOf_mGestureSets *>(Attrib::DefaultDataArea(sizeof(TypeOf_mGestureSets)));
    }

    bool mGestureSets(const char *&, unsigned int) const;

    bool mGestureSets(Attrib::TAttrib<char const *> &) const;

    // 0x838E7DC8
    unsigned int Num_mGestureSets() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->_Array_mGestureSets.GetLength();
    }

    bool Set_mGestureSets(const char *const &, unsigned int);

    // 0x838E7C20
    const char *const &mStances(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_mStances.GetLength())
            return layout->mStances[index];
        return *static_cast<const TypeOf_mStances *>(Attrib::DefaultDataArea(sizeof(TypeOf_mStances)));
    }

    bool mStances(const char *&, unsigned int) const;

    bool mStances(Attrib::TAttrib<char const *> &) const;

    // 0x838E7C88
    unsigned int Num_mStances() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->_Array_mStances.GetLength();
    }

    bool Set_mStances(const char *const &, unsigned int);

    // 0x838E7CB8
    const char *const &mStyles(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_mStyles.GetLength())
            return layout->mStyles[index];
        return *static_cast<const TypeOf_mStyles *>(Attrib::DefaultDataArea(sizeof(TypeOf_mStyles)));
    }

    bool mStyles(const char *&, unsigned int) const;

    bool mStyles(Attrib::TAttrib<char const *> &) const;

    // 0x838E7D28
    unsigned int Num_mStyles() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->_Array_mStyles.GetLength();
    }

    bool Set_mStyles(const char *const &, unsigned int);

private:
    static unsigned int GetLayoutSize();

    static const cac_details &ConvertFromInstance(const Attrib::Instance &);

    static cac_details &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_CAC_DETAILS_H
