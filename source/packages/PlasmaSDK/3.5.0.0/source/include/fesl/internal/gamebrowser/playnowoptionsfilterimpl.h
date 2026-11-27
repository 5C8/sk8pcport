// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowFilterImpl: the Play Now filter implementation.

#ifndef FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSFILTERIMPL_H
#define FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSFILTERIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/vector_set.h"
#include "fesl/gamebrowser/playnowoptionsfilter.h"
#include "fesl/internal/gamebrowser/playnowoptionsruleimpl.h"
#include "fesl/internal/heapstore.h"

namespace Fesl {

/// A filter: the values a game attribute may have (mPossibleValues, copied at construction) and the subset
/// of them the request accepts (mValues), with the iterators of GetNextPossibleValue/GetNextValue. Created by
/// PlayNowOptionsImpl::AddFilter.
class PlayNowFilterImpl : public PlayNowRuleImpl, public PlayNowFilter, public HeapStore
{
    typedef plasma_eastl::vector_set<char const *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<char const *,plasma_eastl::allocator> > FilterValueCollection;
    bool mInitialized;
    plasma_eastl::vector_set<char const *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<char const *,plasma_eastl::allocator> > mPossibleValues;
    const char **mPossibleValuesIter;
    plasma_eastl::vector_set<char const *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<char const *,plasma_eastl::allocator> > mValues;
    const char **mValueIter;

public:
    PlayNowFilterImpl(const char *name, const char *possibleValues[], const unsigned int numPossibleValues, const char *matchingGameAttrib);

    virtual ~PlayNowFilterImpl();

    // 0x832CADD8
    bool IsInitialized() const
    {
        return mInitialized;
    }

    // 0x832CB028
    virtual const char *GetName() const
    {
        return PlayNowRuleImpl::GetName();
    }

    // 0x832CB090
    virtual const char *GetMatchingGameAttrib() const
    {
        return PlayNowRuleImpl::GetMatchingGameAttrib();
    }

    // 0x832CB0F8
    virtual void ResetPossibleValueIterator()
    {
        mPossibleValuesIter = mPossibleValues.begin();
    }

    virtual const char *GetNextPossibleValue();

    virtual void ClearValues();

    virtual bool AddValue(const char *value);

    virtual void RemoveValue(const char *value);

    virtual bool IsValueSet(const char *value) const;

    virtual void ResetValueIterator();

    virtual const char *GetNextValue();

    unsigned int GetPossibleValueCount() const;

    unsigned int GetValueCount() const;

    bool Validate() const;

protected:
    void DeleteFilterValues(plasma_eastl::vector_set<char const *,CaseSensitiveString_less,plasma_eastl::allocator,plasma_eastl::vector<char const *,plasma_eastl::allocator> > &collection);
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSFILTERIMPL_H
