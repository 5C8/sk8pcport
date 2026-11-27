// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::sponsor: generated accessors for the "sponsor" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_SPONSOR_H
#define GENERATED_ATTRIBSYS_CLASSES_SPONSOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"

namespace Attrib {
namespace Gen {

/// A sponsor: its index (SponsorIndex) and the bonus for its signs (SponsorSignBonus). The PDB
/// records the class, but no function or data symbol of the binary refers to it: every member is
/// only declared.
class sponsor : private Attrib::Instance
{
    typedef int TypeOf_SponsorIndex;
    typedef const char *TypeOf_SponsorName;
    typedef const char *TypeOf_SponsorNameHal;
    typedef float TypeOf_SponsorSignBonus;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        const char *SponsorName;
        const char *SponsorNameHal;
        int SponsorIndex;
        float SponsorSignBonus;
    };

    static unsigned __int64 ClassKey();

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    sponsor(unsigned __int64, unsigned int);

    sponsor(const Attrib::RefSpec &, unsigned int);

    sponsor(const Attrib::Instance &);

    sponsor(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    ~sponsor();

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

    const sponsor &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const sponsor &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const sponsor &) const;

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

    const int &SponsorIndex() const;

    bool SponsorIndex(int &) const;

    bool SponsorIndex(Attrib::TAttrib<int> &) const;

    bool Set_SponsorIndex(const int &);

    const char *const &SponsorName() const;

    bool SponsorName(const char *&) const;

    bool SponsorName(Attrib::TAttrib<char const *> &) const;

    bool Set_SponsorName(const char *const &);

    const char *const &SponsorNameHal() const;

    bool SponsorNameHal(const char *&) const;

    bool SponsorNameHal(Attrib::TAttrib<char const *> &) const;

    bool Set_SponsorNameHal(const char *const &);

    const float &SponsorSignBonus() const;

    bool SponsorSignBonus(float &) const;

    bool SponsorSignBonus(Attrib::TAttrib<float> &) const;

    bool Set_SponsorSignBonus(const float &);

private:
    static unsigned int GetLayoutSize();

    static const sponsor &ConvertFromInstance(const Attrib::Instance &);

    static sponsor &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_SPONSOR_H
