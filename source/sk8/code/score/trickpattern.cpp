// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Trick patterns: sequences of tricks (exact tricks or trick types) to land in order, and the
/// matchers that follow the active patterns as the skater's tricks come in.

#include "trickpattern.h"

#include "scoredebug.h"
#include "trickentry.h"
#include "trickscoringsettings.h"
#include "ai/pathcontroller.h"
#include "debug/debugoverlay.h"
#include "score/score2/types/scorable.h"
#include "util/stringutils.h"

static const int MAX_TRICKS_RECORDED_PER_SEQUENCE = 4;

namespace Sk8 {
namespace Score {








// A trick pattern is a sequence of up to MAX_TRICKS_IN_TRICK_PATTERN items, each an exact trick
// (its index in the trick database) or any trick of a type, to be landed in that order within a
// sequence. A TrickPatternMatcher follows one active pattern as the skater's tricks come in, and a
// TrickPatternMatcherGroup holds the MAX_TRICK_PATTERNS_ACTIVE patterns active at once (mission
// objectives and AI path tricks).

/// An item that matches nothing (eTrickPatterMatchTypeInvalid).
// 0x82F81400
TrickPatternItem::TrickPatternItem()
    : mMatchType(eTrickPatterMatchTypeInvalid)
    , mValue(0)
{
}

// 0x82F81418
TrickPatternItem::~TrickPatternItem()
{
}

// 0x82F83A10
bool TrickPatternItem::MatchesTrick(ETrickType trickType, int trickIndex, bool allowTrickSubstitution) const
{
    if (mMatchType == eTrickPatterMatchTypeExactTrick)
    {
        if (trickIndex == mValue.mTrickIndex)
        {
            return true;
        }

        if (allowTrickSubstitution && Sk8::AI::PathController::CanSubstituteTricks(trickIndex, mValue.mTrickIndex))
        {
            return true;
        }
    }
    else if (mMatchType == eTrickPatterMatchTypeTrickType)
    {
        if (trickType == mValue.mTrickType)
        {
            return true;
        }
    }
    else
    {
        XCORE_ASSERT(0);    // an item that was never set
    }

    return false;
}

// 0x82F83AF0
bool TrickPatternItem::MatchesTrick(const TrickEntry *trick) const
{
    return MatchesTrick(trick->GetTrickType(), trick->GetTrickIndex(), false);
}

// 0x82F83B48
bool TrickPatternItem::MatchesTrick(const Scorable &scorable) const
{
    return MatchesTrick(scorable.GetTrickType(), scorable.GetTrickIndex(), false);
}

// 0x82F81420
bool TrickPatternItem::CanSubstituteTrick(int trickIndex) const
{
    if (mMatchType == eTrickPatterMatchTypeExactTrick)
    {
        return Sk8::AI::PathController::CanSubstituteTricks(trickIndex, mValue.mTrickIndex);
    }

    return false;
}

// 0x82F85CE8
ETrickType TrickPatternItem::GetTrickTypeRegardlessOfMatchType() const
{
    if (mMatchType == eTrickPatterMatchTypeTrickType)
    {
        return mValue.mTrickType;
    }
    else if (mMatchType == eTrickPatterMatchTypeExactTrick)
    {
        TrickScoringSettings trickScoringSettings(mValue.mTrickIndex);
        if (trickScoringSettings.IsValid())
        {
            return trickScoringSettings.GetTrickType();
        }
        else
        {
            XCORE_PRINT("Scoring", "[Scoring] Warning TrickPatternItem trick index %d is invalid\n", mValue.mTrickIndex);
        }
    }
    else
    {
        XCORE_PRINT("Scoring", "[Scoring] Warning TrickPatternItem matchtype = %d\n", mMatchType);
    }

    return eTrickTypeNone;
}

/// Writes the item's text (its trick's name, or its trick type's name) to outText.
// 0x82F85E08
void TrickPatternItem::GetString(char *outText, unsigned int outTextLength) const
{
    if (mMatchType == eTrickPatterMatchTypeExactTrick)
    {
        TrickScoringSettings trickSettings(mValue.mTrickIndex);
        if (trickSettings.IsValid())
        {
            rw::core::stdc::Snprintf(outText, outTextLength, "%s", trickSettings.GetTrickName());
        }
        else
        {
            rw::core::stdc::Snprintf(outText, outTextLength, "InvalIdx");
        }
    }
    else if (mMatchType == eTrickPatterMatchTypeTrickType)
    {
        rw::core::stdc::Snprintf(outText, outTextLength, "%s", TrickTypeToString(mValue.mTrickType));
    }
    else
    {
        // An item that was never set: no text.
        XCORE_ASSERT(0);
        outText[0] = '\0';
    }
}





/// An empty pattern.
// 0x82F83BE0
TrickPattern::TrickPattern()
    : mLength(0)
{
}

// 0x82F83C18
TrickPattern::TrickPattern(const TrickPattern &rhs)
{
    *this = rhs;
}

// 0x82F83C78
TrickPattern::~TrickPattern()
{
}

// 0x82F85F70
bool TrickPattern::DoesContainTrickType(ETrickType trickType) const
{
    for (int i = 0; i < mLength; ++i)
    {
        if (mItems[i].GetTrickTypeRegardlessOfMatchType() == trickType)
        {
            return true;
        }
    }

    return false;
}

/// Prints the pattern on one debug line: "<patternIndex>: <item> to <item> ...".
// 0x82F85FF0
void TrickPattern::DebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, int x, int &outY, unsigned int patternIndex) const
{
    char patternText[256];
    char *remainingOutString = patternText;
    unsigned int remainingOutStringLength = sizeof(patternText);

    for (int i = 0; i < mLength; ++i)
    {
        const TrickPatternItem &item = GetItem(i);
        char itemText[64];

        item.GetString(itemText, sizeof(itemText));
        Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "%s%s", itemText, (i < mLength - 1) ? " to " : "");
    }

    debugOverlay.PrintTextLine(x, outY, "%u: %s", patternIndex, patternText);
}






/// An inactive matcher with an empty pattern.
// 0x82F83C80
TrickPatternMatcher::TrickPatternMatcher()
    : mIsActive(false)
{
    Reset();
}

// 0x82F83CD0
TrickPatternMatcher::TrickPatternMatcher(const TrickPattern &trickPattern)
    : mPattern(trickPattern)
    , mIsActive(true)
{
    Reset();
}

// 0x82F83D48
void TrickPatternMatcher::ActivatePattern(const TrickPattern &trickPattern)
{
    mPattern = trickPattern;
    mIsActive = true;

    Reset();
}

// 0x82F81450
void TrickPatternMatcher::DeactivatePattern()
{
    mIsActive = false;
}

// 0x82F83D98
TrickPatternMatcher::~TrickPatternMatcher()
{
}

// 0x82F81460
void TrickPatternMatcher::Reset()
{
    for (unsigned int i = 0; i < MAX_MATCHES_TRACKED; ++i)
    {
        mMatches[i] = false;
    }
}

// 0x82F86E28
bool TrickPatternMatcher::AddTrick(const TrickEntry *trick, bool allowTrickSubstitution)
{
    return AddTrick(trick->GetTrickType(), trick->GetTrickIndex(), allowTrickSubstitution);
}

// 0x82F86128
bool TrickPatternMatcher::AddTrick(ETrickType trickType, int trickIndex, bool allowTrickSubstitution)
{
    // mMatches[i] records that items 0 to i have matched consecutive tricks. The trick may continue
    // each such run (item i + 1 matches it) or start a new one (item 0); a run it does not continue
    // is broken. The result says whether the trick completed the pattern (matched its last item).

    if (!mIsActive)
    {
        return false;
    }

    // A grab only counts in a pattern that contains a grab: in any other pattern it is ignored
    // rather than breaking the runs.
    if (trickType == eTrickTypeGrab && !mPattern.DoesContainTrickType(eTrickTypeGrab))
    {
        return false;
    }

    // The items are tried from the last one down, so that one trick moves each run on by one item
    // only.
    for (int i = mPattern.GetLength() - 1; i >= 0; --i)
    {
        // Item i can only follow on from a run of the items before it.
        if (i == 0 || GetMatch(i - 1))
        {
            if (mPattern.GetItem(i).MatchesTrick(trickType, trickIndex, allowTrickSubstitution))
            {
                if (i == mPattern.GetLength() - 1)
                {
                    // The last item: the whole pattern has matched.
                    return true;
                }

                SetMatch(i, true);
            }
            else if (i < mPattern.GetLength() - 1)
            {
                // The run up to item i is broken (the last item has no match flag).
                SetMatch(i, false);
            }
        }
    }

    return false;
}










/// Prints the matcher (when active) on one debug line: "Matcher <matcherIndex>: <item> (X) to
/// <item> ( ) ...", (X) marking the items matched so far.
// 0x82F862A0
void TrickPatternMatcher::DebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, int x, int &outY, unsigned int matcherIndex) const
{
    char patternText[256];
    char *remainingOutString = patternText;
    unsigned int remainingOutStringLength = sizeof(patternText);

    if (mIsActive)
    {
        int length = mPattern.GetLength();

        for (int i = 0; i < length; ++i)
        {
            const TrickPatternItem &item = mPattern.GetItem(i);
            char itemText[64];

            item.GetString(itemText, sizeof(itemText));

            // The last item has no match flag.
            bool matched = (i < length - 1) ? GetMatch(i) : false;

            const char *matchText = matched ? " (X)" : " ( )";
            const char *separator = (i < length - 1) ? " to " : "";

            Sk8::StringUtils::SequentialStringOutput(remainingOutString, remainingOutStringLength, "%s%s%s", itemText, matchText, separator);
        }

        debugOverlay.PrintTextLine(x, outY, "Matcher %u: %s", matcherIndex, patternText);
    }
}

// 0x82F81480
ETrickPatterMatchType GetMatchTypeEnum(int intMatchType)
{
    if (intMatchType == eTrickPatterMatchTypeExactTrick)
    {
        return eTrickPatterMatchTypeExactTrick;
    }
    else if (intMatchType == eTrickPatterMatchTypeTrickType)
    {
        return eTrickPatterMatchTypeTrickType;
    }

    return eTrickPatterMatchTypeInvalid;
}

/// The trick type of a trick class name ("AIR_CLASS" ...); eTrickTypeNone for an unknown one.
// 0x82F814A8
ETrickType GetTypeTrickPatternEnum(const char *TrickName)
{
    if (strcmp(TrickName, "AIR_CLASS") == 0)
    {
        return eTrickTypeAir;
    }
    if (strcmp(TrickName, "FLIP_CLASS") == 0)
    {
        return eTrickTypeFlip;
    }
    if (strcmp(TrickName, "GAP_CLASS") == 0)
    {
        return eTrickTypeGap;
    }
    if (strcmp(TrickName, "GRAB_CLASS") == 0)
    {
        return eTrickTypeGrab;
    }
    if (strcmp(TrickName, "GRIND_CLASS") == 0)
    {
        return eTrickTypeGrind;
    }
    if (strcmp(TrickName, "INVERT_CLASS") == 0)
    {
        return eTrickTypeInvert;
    }
    if (strcmp(TrickName, "LIP_CLASS") == 0)
    {
        return eTrickTypeLip;
    }
    if (strcmp(TrickName, "MANUAL_CLASS") == 0)
    {
        return eTrickTypeManual;
    }
    if (strcmp(TrickName, "SLIDE_CLASS") == 0)
    {
        return eTrickTypeSlide;
    }
    if (strcmp(TrickName, "SPIN_CLASS") == 0)
    {
        return eTrickTypeSpin;
    }
    if (strcmp(TrickName, "REVERT_CLASS") == 0)
    {
        return eTrickTypeRevert;
    }

    return eTrickTypeNone;
}

/// The value of a trick type item for trick class name TrickName.
// 0x82F817F8
TrickPatternItemValue GetTypeTrickPattern(const char *TrickName)
{
    return TrickPatternItemValue(GetTypeTrickPatternEnum(TrickName));
}

// 0x82F87EF8
TrickPatternItemValue GetSpecificTrickPattern(const char *TrickName)
{
    TrickScoringSettings specificTrick(TrickName);
    return TrickPatternItemValue(specificTrick.GetTrickIndex());
}

// 0x82F87F78
TrickPatternItemValue GetTrickPatternItemValue(int intMatchType, const char *TrickName)
{
    if (intMatchType == eTrickPatterMatchTypeExactTrick)
    {
        return GetSpecificTrickPattern(TrickName);
    }
    else
    {
        return GetTypeTrickPattern(TrickName);
    }
}

/// No pattern matched.
// 0x82F83DA0
TrickPatternMatcherGroup::MatchResults::MatchResults()
{
    Reset();
}

// 0x82F81840
void TrickPatternMatcherGroup::MatchResults::Reset()
{
    for (unsigned int i = 0; i < MAX_TRICK_PATTERNS_ACTIVE; ++i)
    {
        DidMatch[i] = false;
    }
}

// 0x82F83DC0
TrickPatternMatcherGroup::TrickPatternMatcherGroup()
{
}

// 0x82F83E48
TrickPatternMatcherGroup::~TrickPatternMatcherGroup()
{
}

// 0x82F81860
void TrickPatternMatcherGroup::ResetAll()
{
    for (unsigned int i = 0; i < MAX_TRICK_PATTERNS_ACTIVE; ++i)
    {
        mTrickPatternMatchers[i].Reset();
    }
}

// 0x82F86418
TrickPatternMatcherGroup::MatchResults TrickPatternMatcherGroup::AddTrick(ETrickType trickType, int trickIndex, bool allowTrickSubstitution)
{
    MatchResults matchResults;

    for (unsigned int i = 0; i < MAX_TRICK_PATTERNS_ACTIVE; ++i)
    {
        if (mTrickPatternMatchers[i].AddTrick(trickType, trickIndex, allowTrickSubstitution))
        {
            matchResults.DidMatch[i] = true;
        }
    }

    return matchResults;
}

// 0x82F87FE0
TrickPatternMatcherGroup::MatchResults TrickPatternMatcherGroup::AddScorable(EScorableID scorableId, bool allowTrickSubstitution)
{
    const char *trickName = GetScorableIDString(scorableId);
    ETrickType trickType = GetTrickType(scorableId);
    TrickScoringSettings trickScoringSettings(trickName);

    return AddTrick(trickType, trickScoringSettings.GetTrickIndexAsInt(), allowTrickSubstitution);
}

// 0x82F83E50
void TrickPatternMatcherGroup::ActivatePattern(unsigned int index, const TrickPattern &trickPattern)
{
    XCORE_ASSERT(index < MAX_TRICK_PATTERNS_ACTIVE);
    mTrickPatternMatchers[index].ActivatePattern(trickPattern);
}

// 0x82F818A0
void TrickPatternMatcherGroup::DeactivatePattern(unsigned int index)
{
    XCORE_ASSERT(index < MAX_TRICK_PATTERNS_ACTIVE);
    mTrickPatternMatchers[index].DeactivatePattern();
}

/// Prints every matcher, one debug line each.
// 0x82F864B0
void TrickPatternMatcherGroup::DebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, int x, int &outY) const
{
    for (unsigned int i = 0; i < MAX_TRICK_PATTERNS_ACTIVE; ++i)
    {
        mTrickPatternMatchers[i].DebugDraw(debugOverlay, x, outY, i);
    }
}

} // namespace Score
} // namespace Sk8
