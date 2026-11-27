// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowFilterImpl: a Play Now filter, the values a game attribute may have and the ones a
/// request accepts.

#include "fesl/internal/gamebrowser/playnowoptionsfilterimpl.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/util.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

/**
  \brief Creates a filter; it is initialized (IsInitialized) only when its name, game attribute and at
         least two of the possible values are valid.
  \param name                The filter's name.
  \param possibleValues      The numPossibleValues values the game attribute may have (copied). NULL,
                             empty and '|' values are logged and skipped ('|' separates values in the
                             options text).
  \param matchingGameAttrib  The game attribute the filter applies to.
*/
// 0x832BF010
PlayNowFilterImpl::PlayNowFilterImpl(const char *name, const char *possibleValues[], const unsigned int numPossibleValues, const char *matchingGameAttrib)
    : PlayNowRuleImpl(name, matchingGameAttrib, "PlayNowFilter")
    , mInitialized(false)
{
    if (!PlayNowRuleImpl::IsInitialized())
        return;

    if (possibleValues == NULL || numPossibleValues < 2)
    {
        LogError("PossibleValues must contain at least two entries!");
        return;
    }

    if (numPossibleValues > 8)
        LogWarning("Filters with more than 8 possibleValues could cause too many filter permutations...");

    mPossibleValues.reserve(numPossibleValues);
    mValues.reserve(numPossibleValues);

    for (unsigned int i = 0; i < numPossibleValues; ++i)
    {
        const char *value = possibleValues[i];
        if (value != NULL && value[0] != '\0' && strchr(value, '|') == NULL)
        {
            mPossibleValues.insert(Utilities::StringDup(value));
        }
        else
        {
            char errMsg[256];
            sprintf(errMsg, "Illegal PlayNowFilter possibleValue.  PossibleValues cannot be NULL, \"\", or contain the '|' "
                            "character.  Ignoring entry \"%s\".", value == NULL ? "NULL" : value);
            LogError(errMsg);
        }
    }

    if (mPossibleValues.size() < 2)
    {
        LogError("PossibleValues must contain at least two entries!");
        return;
    }

    ResetPossibleValueIterator();
    mInitialized = true;
}

/**
  \brief Destroys the filter and frees the copies of its values.
*/
// 0x832BF280
PlayNowFilterImpl::~PlayNowFilterImpl()
{
    ClearValues();
    DeleteFilterValues(mPossibleValues);
}

/**
  \brief Returns the next possible value (ResetPossibleValueIterator starts over), NULL after the last.
*/
// 0x832BF338
const char *PlayNowFilterImpl::GetNextPossibleValue()
{
    if (mPossibleValuesIter == mPossibleValues.end())
        return NULL;

    const char *value = *mPossibleValuesIter;
    ++mPossibleValuesIter;
    return value;
}

/**
  \brief Removes every accepted value.
*/
// 0x832BF3C8
void PlayNowFilterImpl::ClearValues()
{
    DeleteFilterValues(mValues);
    ResetValueIterator();
}

/**
  \brief Accepts value, one of the possible values (a copy is kept; accepting it again changes nothing).
  \return  false when value is NULL, empty or not a possible value.
*/
// 0x832BF420
bool PlayNowFilterImpl::AddValue(const char *value)
{
    if (value == NULL || value[0] == '\0')
    {
        LogError("AddValue: value cannot be NULL or an empty string");
        ResetValueIterator();
        return false;
    }

    FilterValueCollection::iterator iter = mPossibleValues.find(value);
    if (iter == mPossibleValues.end())
    {
        char msg[128];
        sprintf(msg, "AddValue: \"%.32s\" doesn't exist in this filter's possibleValue array...", value);
        LogError(msg);
        ResetValueIterator();
        return false;
    }

    iter = mValues.find(value);
    if (iter == mValues.end())
        mValues.insert(Utilities::StringDup(value));
    ResetValueIterator();
    return true;
}

/**
  \brief Stops accepting value (its copy is freed); a value that is not accepted is logged.
*/
// 0x832BF5D8
void PlayNowFilterImpl::RemoveValue(const char *value)
{
    if (value == NULL || value[0] == '\0')
    {
        LogError("RemoveValue: value cannot be NULL or an empty string");
        ResetValueIterator();
        return;
    }

    FilterValueCollection::iterator iter = mValues.find(value);
    if (iter != mValues.end())
    {
        AllocatorImpl::InternalInstance()->Free((void *)*iter, ALLOCATION_TYPE_DEFAULT);
        mValues.erase(iter);
    }
    else
    {
        LogWarning("Attempting to remove a PlayNowFilterValue that wasn't set.");
    }
    ResetValueIterator();
}

/**
  \brief Whether value is accepted (false, logged, for a NULL or empty value).
*/
// 0x832BF710
bool PlayNowFilterImpl::IsValueSet(const char *value) const
{
    if (value == NULL || value[0] == '\0')
    {
        LogError("IsValueSet: value cannot be NULL or an empty string");
        return false;
    }

    return mValues.find(value) != mValues.end();
}

/**
  \brief Makes GetNextValue start at the first accepted value.
*/
// 0x832BF7B8
void PlayNowFilterImpl::ResetValueIterator()
{
    mValueIter = mValues.begin();
}

/**
  \brief Returns the next accepted value (ResetValueIterator starts over), NULL after the last.
*/
// 0x832BF7F0
const char *PlayNowFilterImpl::GetNextValue()
{
    if (mValueIter == mValues.end())
        return NULL;

    const char *value = *mValueIter;
    ++mValueIter;
    return value;
}

/**
  \brief The number of possible values.
*/
// 0x832BF880
unsigned int PlayNowFilterImpl::GetPossibleValueCount() const
{
    unsigned int count = 0;
    FilterValueCollection::const_iterator iter;
    FilterValueCollection::const_iterator end = mPossibleValues.end();
    for (iter = mPossibleValues.begin(); iter != end; ++iter)
        ++count;
    return count;
}

/**
  \brief The number of accepted values.
*/
// 0x832BF918
unsigned int PlayNowFilterImpl::GetValueCount() const
{
    unsigned int count = 0;
    FilterValueCollection::const_iterator iter;
    FilterValueCollection::const_iterator end = mValues.end();
    for (iter = mValues.begin(); iter != end; ++iter)
        ++count;
    return count;
}

/**
  \brief Frees the value copies in collection and empties it.
*/
// 0x832BF9B0
void PlayNowFilterImpl::DeleteFilterValues(FilterValueCollection &collection)
{
    FilterValueCollection::iterator iter;
    FilterValueCollection::iterator end = collection.end();
    for (iter = collection.begin(); iter != end; ++iter)
    {
        const char *filterValue = *iter;
        AllocatorImpl::InternalInstance()->Free((void *)filterValue, ALLOCATION_TYPE_DEFAULT);
    }
    collection.clear();
}

/**
  \brief Checks that the filter accepts at least one value (logged otherwise).
*/
// 0x832BFA68
bool PlayNowFilterImpl::Validate() const
{
    if (mValues.empty())
    {
        LogError("Filter is Empty. (Filters must have at least 1 value.)");
        return false;
    }
    return true;
}

} // namespace Fesl
