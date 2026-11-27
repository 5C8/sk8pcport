// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowIntegerPreferenceImpl and Fesl::PlayNowStringPreferenceImpl: the Play Now preferences.

#include "fesl/internal/gamebrowser/playnowoptionspreferenceimpl.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/util.h"
#include "fesl/communicator/plasmauser.h"
#include "fesl/playgroupmanager/playgroup.h"
#include "fesl/playgroupmanager/playgroupmanager.h"
#include "fesl/playgroupmanager/playgroupmember.h"

#include <stdio.h>
#include <string.h>

namespace Fesl {

/**
  \brief Creates an integer preference; it is initialized (IsInitialized) when its name and game
         attribute are valid. Makes room for a value per member of the current play group.
  \param name                The preference's name.
  \param weight              Its weight in the fit score.
  \param scale               The value difference that costs the whole weight (0 becomes 1).
  \param matchingGameAttrib  The game attribute it is matched against.
  \param option              Whether it also matches unused servers.
*/
// 0x832BFAC8
PlayNowIntegerPreferenceImpl::PlayNowIntegerPreferenceImpl(const char *name, unsigned int weight, unsigned int scale, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option)
    : PlayNowRuleImpl(name, matchingGameAttrib, "PlayNowIntegerPreference")
    , mInitialized(false)
    , mValue(0)
{
    if (!PlayNowRuleImpl::IsInitialized())
        return;

    SetScale(scale);
    SetWeight(weight);

    if (ServiceHubImpl::Instance() != NULL)
    {
        PlayGroup *group = NULL;
        PlayGroupManager *playGroupManager = static_cast<PlayGroupManager *>(ServiceHubImpl::Instance()->GetPlayGroupManagerBase());
        if (playGroupManager != NULL)
            group = playGroupManager->GetCurrentPlayGroup();
        if (group != NULL)
            mGroupValueMap.reserve(group->GetMaxMemberCount());
    }

    mOption = option;
    mInitialized = true;
}

/**
  \brief Sets the value of a play group member: the owner's is the preference's own value.
*/
// 0x832BFC58
void PlayNowIntegerPreferenceImpl::SetValue(const PlayGroupMember *member, int value)
{
    if (member == NULL)
    {
        FESL_ASSERT(member != NULL && "Error: member cannot be NULL");
        return;
    }

    // The owner's value is the preference's own; the other members' are kept by user id.
    if (member->IsOwner())
        SetValue(value);
    else
        mGroupValueMap[member->GetUser()->GetUserId()] = value;
}

/**
  \brief The value of a play group member: a member without a value of its own has the owner's.
  \return  0 (asserted) for a NULL member.
*/
// 0x832BFDB0
int PlayNowIntegerPreferenceImpl::GetValue(const PlayGroupMember *member) const
{
    if (member == NULL)
    {
        FESL_ASSERT(member != NULL && "Error: member cannot be NULL");
        return 0;
    }

    // The owner's value, unless the member has one of its own.
    int result = GetValue();
    if (!member->IsOwner())
    {
        GroupValueMap::const_iterator itr = mGroupValueMap.find(member->GetUser()->GetUserId());
        if (itr != mGroupValueMap.end())
            result = itr->second;
    }
    return result;
}

/**
  \brief Sets the weight; a weightless rule is logged (it does not count).
  \param weight  The preference's weight in the fit score.
*/
// 0x832BFF38
void PlayNowIntegerPreferenceImpl::SetWeight(unsigned int weight)
{
    if (weight == 0)
        Debug::Instance()->Logf(128, "Warning: PlayNowIntegerFilter %.32s:\n\tThis rule has no weight, and should be removed...\n",
                                mName.c_str());
    mWeight = weight;
}

/**
  \brief Sets the scale; 0 (a division by zero in the fit) is logged and becomes 1.
  \param scale  The value difference that costs the whole weight.
*/
// 0x832BFFC0
void PlayNowIntegerPreferenceImpl::SetScale(unsigned int scale)
{
    if (scale == 0)
    {
        LogError("Scale must be > 0 to avoid divide by zero.  Defaulting Scale to 1.");
        mScale = 1;
    }
    else
    {
        mScale = scale;
    }
}

// The special values of a string preference (see ValidateLabel and ValidateValue). Plain (non-const)
// pointers, as their symbols say (?NAME@PlayNowStringPreference@Fesl@@2PBDB).
const char *PlayNowStringPreference::ABSTAIN_VALUE = "ABSTAIN";
const char *PlayNowStringPreference::RANDOM_VALUE = "RANDOM";
const char *PlayNowStringPreference::ANY_VALUE = "ANY";

/**
  \brief Checks the weight (0 is logged) and, from options version 1 on, the fit thresholds against the
         pool timeout and the weight; version 0 options cannot have them.
  \param playNowOptionsVersion  The version of the options the preference belongs to.
  \param maxFitThresholdTime    The pool timeout, the latest time a threshold may have.
  \return                       false when the fit thresholds are invalid.
*/
// 0x832C0020
bool PlayNowIntegerPreferenceImpl::Validate(unsigned int playNowOptionsVersion, unsigned int maxFitThresholdTime) const
{
    if (mWeight == 0)
        LogWarning("Preference's weight is 0!");

    // Version 0 options have no per-preference fit thresholds.
    if (playNowOptionsVersion > 0)
    {
        char label[128];
        sprintf(label, "IntegerPref %s FitThresholds", mName.c_str());
        if (!mFitThresholdList.Validate(maxFitThresholdTime, mWeight, label,
                                        "PoolPlayerTimeout", "'preference weight'"))
            return false;
    }
    else if (mFitThresholdList.GetCount() != 0)
    {
        LogError("Error: preference fitThresholds are only valid for PlayNowOptions versions >= 1.");
        return false;
    }
    return true;
}

/**
  \brief Creates a string preference; it is initialized (IsInitialized) only when its name, game
         attribute, labels and fit table are valid.
  \param name                The preference's name.
  \param weight              Its weight in the fit score.
  \param labels              The labelCount values it may take (copied); RANDOM_VALUE and ABSTAIN_VALUE
                             may be among them but do not count towards the two labels it needs.
  \param fitTable            The labelCount x labelCount fits of each label (row) against each other
                             label (column), or NULL for the default table.
  \param fitTableCount       The number of entries of fitTable (0 with NULL).
  \param matchingGameAttrib  The game attribute it is matched against.
  \param option              Whether it also matches unused servers.
  \param votingMethod        How the play group's value is chosen.
*/
// 0x832C0148
PlayNowStringPreferenceImpl::PlayNowStringPreferenceImpl(const char *name, unsigned int weight, const char *labels[], unsigned int labelCount, const float fitTable[], unsigned int fitTableCount, const char *matchingGameAttrib, PlayNowPreferenceMatchingOption option, PlayNowStringPreference::VotingMethod votingMethod)
    : PlayNowRuleImpl(name, matchingGameAttrib, "PlayNowStringPreference")
    , mInitialized(false)
    , mVotingMethod(votingMethod)
{
    if (!PlayNowRuleImpl::IsInitialized())
        return;

    SetWeight(weight);
    mOption = option;

    if (labels == NULL || labelCount < 2)
    {
        LogError("Cannot Construct PlayNowStringPreference: Label array must have at least 2 labels in it (NOTE: "
                 "ABSTAIN_VALUE and RANDOM_VALUE do not count towards this number).");
        return;
    }

    // Copy the labels, noting where the special RANDOM_VALUE and ABSTAIN_VALUE labels are.
    int randomLabelIndex = -1;
    int abstainLabelIndex = -1;
    int numUserLabels = labelCount;  // without RANDOM_VALUE and ABSTAIN_VALUE
    mLabels.reserve(labelCount);

    unsigned int i;
    const char *label;
    for (i = 0; i < labelCount; ++i)
    {
        label = labels[i];
        // An invalid label leaves the preference uninitialized.
        if (!ValidateLabel(label, i))
            return;

        mLabels.push_back(label);
        if (strcmp(label, PlayNowStringPreference::RANDOM_VALUE) == 0)
        {
            randomLabelIndex = i;
            --numUserLabels;
        }
        else if (strcmp(label, PlayNowStringPreference::ABSTAIN_VALUE) == 0)
        {
            abstainLabelIndex = i;
            --numUserLabels;
        }
    }
    ResetLabelIterator();

    if (numUserLabels < 2)
    {
        LogError("Cannot Construct PlayNowStringPreference: Label array must have at least 2 labels in it (NOTE: "
                 "ABSTAIN_VALUE and RANDOM_VALUE do not count towards this number).");
        return;
    }

    // Without a fit table the default one is built; a given one must have labelCount x labelCount fits.
    bool useDefaultTable = fitTable == NULL && fitTableCount == 0;
    bool useCustomTable = fitTable != NULL && fitTableCount == labelCount * labelCount;
    if (!useDefaultTable && !useCustomTable)
    {
        char msg[256];
        sprintf(msg, "Cannot Construct PlayNowStringPreference: Invalid fitTable.  Float fitTable[] and size_t fitTableCount "
                     "must be either (NULL, 0), or a valid array with %d entries. (Note: found %d labels).",
                labelCount * labelCount, labelCount);
        LogError(msg);
        return;
    }

    // The table is kept row by row: label i's fit against label j is at i * labelCount + j.
    mFits.reserve(labelCount * labelCount);
    if (useCustomTable)
    {
        // The caller's table, copied.
        for (i = 0; i < labelCount; ++i)
        {
            for (unsigned int j = 0; j < labelCount; ++j)
                mFits.push_back(fitTable[i * labelCount + j]);
        }
    }
    else
    {
        // The default table: a label fits only itself (1), but RANDOM_VALUE and ABSTAIN_VALUE fit everything.
        for (i = 0; i < labelCount; ++i)
        {
            for (unsigned int j = 0; j < labelCount; ++j)
            {
                bool isRandomRowOrCol = randomLabelIndex >= 0 && (i == randomLabelIndex || j == randomLabelIndex);
                bool isAbstainRowOrCol = abstainLabelIndex >= 0 && (i == abstainLabelIndex || j == abstainLabelIndex);
                bool isExactMatch = i == j || isRandomRowOrCol || isAbstainRowOrCol;
                mFits.push_back(isExactMatch ? 1.0f : 0.0f);
            }
        }
    }

    mInitialized = true;
}

/**
  \brief Destroys the preference and frees the copies of its values.
*/
// 0x832C0710
PlayNowStringPreferenceImpl::~PlayNowStringPreferenceImpl()
{
    ClearValues();
}

/**
  \brief Sets value (a copy is kept; setting it again changes nothing).
  \param value  One of the labels.
  \return       false when ValidateValue rejects it.
*/
// 0x832C07D0
bool PlayNowStringPreferenceImpl::AddValue(const char *value)
{
    if (!ValidateValue(value))
    {
        ResetValueIterator();
        return false;
    }

    // The preference keeps its own copy of the value.
    ValueContainer::iterator iter = mValues.find(value);
    if (iter == mValues.end())
        mValues.insert(Utilities::StringDup(value));
    ResetValueIterator();
    return true;
}

/**
  \brief Removes value (its copy is freed); a value that is not set is reported.
  \param value  One of the set values.
*/
// 0x832C08D8
void PlayNowStringPreferenceImpl::RemoveValue(const char *value)
{
    if (value == NULL || value[0] == '\0')
    {
        LogError("PlayNowStringPreference::RemoveValue: value cannot be NULL or an empty string");
        ResetValueIterator();
        return;
    }

    ValueContainer::iterator iter = mValues.find(value);
    if (iter != mValues.end())
    {
        AllocatorImpl::InternalInstance()->Free((void *)*iter, ALLOCATION_TYPE_DEFAULT);
        mValues.erase(iter);
    }
    else
    {
        FESL_VERIFY(false && "Warning: attempting to remove a PlayNowStringPreference value that wasn't set.");
    }
    ResetValueIterator();
}

/// Whether value is set (false, logged, for a NULL or empty value).
// 0x832C0A48
bool PlayNowStringPreferenceImpl::IsValueSet(const char *value) const
{
    if (value == NULL || value[0] == '\0')
    {
        LogError("PlayNowStringPreference::IsValueSet: value cannot be NULL or an empty string");
        return false;
    }

    ValueContainer::const_iterator iter = mValues.find(value);
    return iter != mValues.end();
}

/// Sets the weight; a weightless rule is logged (it does not count).
// 0x832C0AF8
void PlayNowStringPreferenceImpl::SetWeight(unsigned int weight)
{
    if (weight == 0)
        Debug::Instance()->Logf(128, "Warning: PlayNowStringFilter %.32s:\n\tThis rule has no weight, and should be removed...\n",
                                mName.c_str());
    mWeight = weight;
}

/**
  \brief Sets the fit of myLabel against otherLabel (and the reverse when symmetric): 0 to 1, or -1 (never).
*/
// 0x832C0B80
void PlayNowStringPreferenceImpl::SetFit(const char *myLabel, const char *otherLabel, float fit, bool symmetric)
{
    int i;
    int j;
    FESL_ASSERT(fit == -1 || (fit >= 0 && fit <= 1.0f) && "Warning: PlayNowStringPreference fit value should be between 0 and 1.0 (a regular fit value), or -1 (to indicate never match)...");

    // Anything negative means never match.
    if (fit < 0)
        fit = -1;
    else if (fit > 1.0f)
        fit = 1.0f;

    if (!GetLabelIndices(myLabel, otherLabel, i, j))
        return;

    int index = GetFitIndex(i, j);
    mFits[index] = fit;
    if (symmetric)
    {
        index = GetFitIndex(j, i);
        mFits[index] = fit;
    }
}

/**
  \brief The fit of myLabel against otherLabel (0 when either is not a label).
  \return  The fit: 0 to 1, or -1 for never.
*/
// 0x832C0D70
float PlayNowStringPreferenceImpl::GetFit(const char *myLabel, const char *otherLabel) const
{
    int index = GetFitIndex(myLabel, otherLabel);
    if (index < 0)
        return 0.0f;
    return mFits[index];
}

/**
  \brief Writes the set values, separated by '|', into valueString (no value is logged).
  \param valueString  Receives the values.
*/
// 0x832C0DF8
void PlayNowStringPreferenceImpl::GetValueString(plasma_eastl::basic_string<char, plasma_eastl::allocator> &valueString) const
{
    valueString.clear();
    ValueContainer::const_iterator iter = mValues.begin();
    ValueContainer::const_iterator end = mValues.end();
    while (iter != end)
    {
        valueString.append(*iter++);
        if (iter != end)
            valueString.append("|");
    }

    if (valueString.empty())
        LogError("A String Preference must have at least 1 value!");
}

/**
  \brief Returns the next label (ResetLabelIterator starts over), NULL after the last.
*/
// 0x832C0ED8
const char *PlayNowStringPreferenceImpl::GetNextLabel()
{
    if (mLabelIter != mLabels.end())
    {
        const char *label = (mLabelIter++)->c_str();
        return label;
    }
    else
    {
        return NULL;
    }
}

/**
  \brief Returns the next set value (ResetValueIterator starts over), NULL after the last.
*/
// 0x832C0F78
const char *PlayNowStringPreferenceImpl::GetNextValue()
{
    if (mValueIter != mValues.end())
    {
        const char *value = *mValueIter;
        ++mValueIter;
        return value;
    }
    else
    {
        return NULL;
    }
}

/**
  \brief Removes every set value (their copies are freed).
*/
// 0x832C1008
void PlayNowStringPreferenceImpl::ClearValues()
{
    ValueContainer::iterator iter;
    ValueContainer::iterator end = mValues.end();
    // The set owns the copies AddValue made.
    for (iter = mValues.begin(); iter != end; ++iter)
    {
        const char *value = *iter;
        AllocatorImpl::InternalInstance()->Free((void *)value, ALLOCATION_TYPE_DEFAULT);
    }
    mValues.clear();
    ResetValueIterator();
}

/**
  \brief Writes the labels, separated by ',', into labelString.
  \param labelString  Receives the labels.
*/
// 0x832C10F0
void PlayNowStringPreferenceImpl::GetLabelString(plasma_eastl::basic_string<char, plasma_eastl::allocator> &labelString)
{
    labelString = "";
    unsigned int numLabels = mLabels.size();
    for (unsigned int i = 0; i < numLabels; ++i)
    {
        labelString.append(mLabels[i].c_str());
        if (i + 1 < mLabels.size())
            labelString.append(",");
    }
}

/**
  \brief Writes the fit table into tableString: the fits of a row separated by ';', the rows by '|'.
         -1, 0 and 1 are written without decimals, other fits with up to three.
*/
// 0x832C11C8
void PlayNowStringPreferenceImpl::GetTableString(plasma_eastl::basic_string<char, plasma_eastl::allocator> &tableString)
{
    char buf[32];
    tableString.clear();
    unsigned int rowLength = mLabels.size();
    unsigned int fitTableSize = mFits.size();
    tableString.reserve(fitTableSize * 7);  // the longest fit with its separator: "-0.125;"

    unsigned int i = 0;
    while (i < fitTableSize)
    {
        if (mFits[i] == -1.0f || mFits[i] == 1.0f || mFits[i] == 0.0f)
        {
            sprintf(buf, "%.f", mFits[i]);
            tableString.append(buf);
        }
        else
        {
            // Three decimals without the trailing zeros.
            int j = sprintf(buf, "%.3f", mFits[i]);
            --j;
            while (j >= 0 && buf[j] == '0')
            {
                buf[j] = '\0';
                --j;
            }
            tableString.append(buf);
        }

        // ';' between the fits of a row, '|' between rows.
        if (++i < fitTableSize)
        {
            if (i % rowLength == 0)
                tableString.append("|");
            else
                tableString.append(";");
        }
    }
}

/**
  \brief Checks that value can be set: one of the labels, not set yet, RANDOM_VALUE or ABSTAIN_VALUE only
         as the single value, and RANDOM_VALUE, ANY_VALUE or several values only without negative fits.
  \return  false (logged) when it cannot.
*/
// 0x832C1408
bool PlayNowStringPreferenceImpl::ValidateValue(const char *value) const
{
    if (value == NULL || value[0] == '\0')
    {
        LogError("Cannot set value to NULL, or \"\" (values must exist in this preference's label array).");
        return false;
    }

    // The value must be one of the labels.
    bool validLabel = false;
    for (unsigned int index = 0; index < mLabels.size() && !validLabel; ++index)
    {
        if (strcmp(mLabels[index].c_str(), value) == 0)
            validLabel = true;
    }

    if (!validLabel)
    {
        char msg[128];
        sprintf(msg, "Invalid Value: \"%.64s\" doesn't exist in this preference's label array!", value);
        LogError(msg);
        return false;
    }

    if (!mValues.empty() && mValues.find(value) != mValues.end())
    {
        char msg[128];
        sprintf(msg, "Invalid Value: \"%.64s\" already in the value array!", value);
        LogError(msg);
        return false;
    }

    // RANDOM_VALUE and ABSTAIN_VALUE can only be the single value.
    bool isRandom = strcmp(value, PlayNowStringPreference::RANDOM_VALUE) == 0;
    if (!mValues.empty() && (strcmp(value, PlayNowStringPreference::ABSTAIN_VALUE) == 0 || isRandom))
    {
        LogError("Invalid Value: You cannot use ABSTAIN_VALUE or RANDOM_VALUE when other values are present/set!");
        return false;
    }

    // A negative fit (never match) needs a single, concrete value.
    bool isAny = !isRandom && strcmp(value, PlayNowStringPreference::ANY_VALUE) == 0;
    if (isRandom || isAny || !mValues.empty())
    {
        for (unsigned int i = 0; i < mFits.size(); ++i)
        {
            if (mFits[i] < 0)
            {
                if (isRandom)
                    LogError("Invalid Value: RANDOM_VALUE cannot be used when negative fitValues are in the fitTable!");
                else if (isAny)
                    LogError("Invalid Value: ANY_VALUE cannot be used when negative fitValues are in the fitTable!");
                else
                    LogError("Invalid Value: Cannot use multiple values when negative fitValues are in the fitTable!");
                return false;
            }
        }
    }
    return true;
}

/**
  \brief The index into the fit table of myLabel's fit against otherLabel, -1 when either is not a label.
*/
// 0x832C1768
int PlayNowStringPreferenceImpl::GetFitIndex(const char *myLabel, const char *otherLabel) const
{
    int i;
    int j;
    if (!GetLabelIndices(myLabel, otherLabel, i, j))
        return -1;
    return GetFitIndex(i, j);
}

/**
  \brief The index into the fit table (row myLabelIndex, column otherLabelIndex).
*/
// 0x832C1810
int PlayNowStringPreferenceImpl::GetFitIndex(int myLabelIndex, int otherLabelIndex) const
{
    return myLabelIndex * mLabels.size() + otherLabelIndex;
}

/**
  \brief Finds the indices of myLabel and otherLabel among the labels.
  \param myLabelIndex     Receives myLabel's index.
  \param otherLabelIndex  Receives otherLabel's index.
  \return                 false (asserted) when either is NULL or not a label.
*/
// 0x832C1860
bool PlayNowStringPreferenceImpl::GetLabelIndices(const char *myLabel, const char *otherLabel, int &myLabelIndex, int &otherLabelIndex) const
{
    if (myLabel == NULL || otherLabel == NULL)
    {
        FESL_ASSERT(myLabel != NULL);
        FESL_ASSERT(otherLabel != NULL);
        return false;
    }

    // The labels' indices, -1 until found.
    int i = -1;
    int j = -1;

    for (unsigned int index = 0; index < mLabels.size(); ++index)
    {
        if (strcmp(mLabels[index].c_str(), myLabel) == 0)
            i = index;
        if (strcmp(mLabels[index].c_str(), otherLabel) == 0)
            j = index;
    }

    // Both labels must exist.
    if (i == -1 || j == -1)
    {
        FESL_ASSERT(false && "Error: unknown PlayNowStringPreference Label...");
        return false;
    }

    myLabelIndex = i;
    otherLabelIndex = j;
    return true;
}

/**
  \brief Checks a label (labelIndex is its position, for the log): not NULL, not empty, no '|' (the
         separator of the options text). A different case of RANDOM_VALUE or ABSTAIN_VALUE only warns.
*/
// 0x832C1AA8
bool PlayNowStringPreferenceImpl::ValidateLabel(const char *label, unsigned int labelIndex) const
{
    if (label == NULL || label[0] == '\0')
    {
        char msg[128];
        sprintf(msg, "Found NULL or \"\" label at index %d.", labelIndex);
        LogError(msg);
        return false;
    }

    if (strchr(label, '|') != NULL)
    {
        char msg[128];
        sprintf(msg, "Found invalid character '|' in label \"%.32s\".", label);
        LogError(msg);
        return false;
    }

    // The special labels are case-sensitive.
    if (stricmp(label, PlayNowStringPreference::RANDOM_VALUE) == 0 && strcmp(label, PlayNowStringPreference::RANDOM_VALUE) != 0)
    {
        char msg[128];
        sprintf(msg, "Warning: labels and values are case-sensitive.  Found label \"%.32s\", which is NOT the same as the "
                     "special-case \"%.32s\" label.", label, PlayNowStringPreference::RANDOM_VALUE);
        LogWarning(msg);
    }
    else if (stricmp(label, PlayNowStringPreference::ABSTAIN_VALUE) == 0 && strcmp(label, PlayNowStringPreference::ABSTAIN_VALUE) != 0)
    {
        char msg[180];
        sprintf(msg, "Warning: labels and values are case-sensitive.  Found label \"%.32s\", which is NOT the same as the "
                     "special-case \"%.32s\" label.", label, PlayNowStringPreference::ABSTAIN_VALUE);
        LogWarning(msg);
    }
    return true;
}

/**
  \brief Checks the preference: a weight (0 is logged), at least one value, a fit table that is not all
         negative and whose negative fits (never match) meet a single concrete value, and the fit
         thresholds (from options version 1 on, against the pool timeout and the weight).
  \return  true when the preference is usable.
*/
// 0x832C1C60
bool PlayNowStringPreferenceImpl::Validate(unsigned int playNowOptionsVersion, unsigned int maxFitThresholdTime) const
{
    if (mWeight == 0)
        LogWarning("Preference's weight is 0!");

    if (mValues.empty())
    {
        LogError("Preference's value cannot be empty!");
        return false;
    }

    bool hasNegativeFitValue = false;
    bool hasPositiveFitValue = false;
    unsigned int fitTableSize = mFits.size();
    for (unsigned int i = 0; i < fitTableSize; ++i)
    {
        if (mFits[i] < 0)
        {
            hasNegativeFitValue = true;
            if (hasPositiveFitValue)
                break;
        }
        else
        {
            hasPositiveFitValue = true;
            if (hasNegativeFitValue)
                break;
        }
    }

    if (hasNegativeFitValue)
    {
        int numValues = 0;
        ValueContainer::const_iterator iter;
        ValueContainer::const_iterator end = mValues.end();
        for (iter = mValues.begin(); iter != end; ++iter)
            ++numValues;
        if (numValues > 1)
        {
            LogError("String Preferences with multiple values cannot have negative fitValues in the fitTable!");
            return false;
        }

        bool valueIsRandom = strcmp(*mValues.begin(), PlayNowStringPreference::RANDOM_VALUE) == 0;
        if (valueIsRandom)
        {
            LogError("String Preferences set to RANDOM cannot have negative fitValues in the fitTable!");
            return false;
        }
    }

    if (!hasPositiveFitValue)
    {
        LogError("String Preferences cannot have all negative fitValues in the fitTable!");
        return false;
    }

    if (playNowOptionsVersion > 0)
    {
        // The label says "IntegerPref" for string preferences too.
        char label[128];
        sprintf(label, "IntegerPref %s FitThresholds", mName.c_str());
        if (!mFitThresholdList.Validate(maxFitThresholdTime, mWeight, label, "PoolPlayerTimeout", "'preference weight'"))
            return false;
    }
    else if (mFitThresholdList.GetCount() != 0)
    {
        LogError("Error: preference fitThresholds are only valid for PlayNowOptions versions >= 1.");
        return false;
    }
    return true;
}

} // namespace Fesl
