// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowFilter: a filter of a Play Now request (game attribute values a game must have).

#ifndef FESL_GAMEBROWSER_PLAYNOWOPTIONSFILTER_H
#define FESL_GAMEBROWSER_PLAYNOWOPTIONSFILTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "playnowoptionsrule.h"

namespace Fesl {

/// A filter of the Play Now options (PlayNowOptions::AddFilter): the set of values the matched game
/// attribute must take, with iterators over the values set and over the filter's possible values.
/// Implemented by PlayNowFilterImpl.
class PlayNowFilter : public PlayNowRule
{
public:
    virtual bool AddValue(const char *value) = 0;

    virtual void RemoveValue(const char *value) = 0;

    virtual void ClearValues() = 0;

    virtual bool IsValueSet(const char *value) const = 0;

    virtual void ResetValueIterator() = 0;

    virtual const char *GetNextValue() = 0;

    virtual void ResetPossibleValueIterator() = 0;

    virtual const char *GetNextPossibleValue() = 0;

protected:
    // 0x832CAE68
    PlayNowFilter()
    {
    }

    // 0x832CAFC0
    virtual ~PlayNowFilter()
    {
    }
};

} // namespace Fesl

#endif // FESL_GAMEBROWSER_PLAYNOWOPTIONSFILTER_H
