// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Intents, the named control intents (and their strengths) of a skater for one frame.

#ifndef ENTITY_INTENTS_H
#define ENTITY_INTENTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_hash_map.h"
#include "scaffold/util/FastString.h"

namespace Sk8 {

class SyncLog;

/// The intents of a skater for one frame (skater intent names, e.g. from state/content/skaterintentnames.h,
/// mapped to their values), in a fixed hash map of up to 64 entries.
class Intents : public eastl::fixed_hash_map<Util::FastString<36>,float,64,65,0,Util::FastString<36>::Hash,eastl::equal_to<Util::FastString<36> >,0,eastl::allocator>
{
public:
    /**
      \brief Looks an intent up.
      \param intentName  The intent.
      \param outVal      Set to the intent's value when it is present (unchanged otherwise).
      \return            Whether the intent is present.
    */
    // 0x82A565A8
    bool HasIntent(const Util::FastString<36> &intentName, float &outVal) const
    {
        const_iterator it = find(intentName);

        if (it != end())
        {
            outVal = it->second;
            return true;
        }

        return false;
    }

    // 0x82834A80
    bool HasIntent(const Util::FastString<36> &intentName) const
    {
        return find(intentName) != end();
    }

    /**
      \brief Adds an intent with its value; an intent already present keeps its value.
      \param intentName  The intent.
      \param val         Its value.
    */
    // 0x82835AE8
    void Insert(const Util::FastString<36> &intentName, float val)
    {
        insert(value_type(intentName, val));
    }

    void GetSyncLog(SyncLog &log) const;
};

} // namespace Sk8

#endif // ENTITY_INTENTS_H
