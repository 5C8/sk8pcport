// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowOptionsSerializer: reads and writes the text form of the play now options.

#ifndef FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSSERIALIZER_H
#define FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSSERIALIZER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eastl/fixed_string.h"
#include "eastl/fixed_vector.h"
#include "fesl/gamebrowser/playnowoptions.h"

namespace Fesl {

class PlayNowFilter;
class PlayNowThresholdPairList;

/// Static reader and writer of the text form of the play now options: Filter, IntegerPreference and StringPreference
/// definitions and the rules (ListServers, FindServer, AssignHost, ...) with their settings. InitPlayNowOptionsFromBuffer
/// parses a buffer into a PlayNowOptions and reports syntax errors and warnings with the line and character;
/// WriteToBuffer writes the options back as text.
class PlayNowOptionsSerializer
{
public:
    /// Parse position in the text buffer: current and end pointer, line and character number (for the messages).
    class ParsePosition
    {
    public:
        const char *bufferPos;
        const char *bufferEndPos;
        int lineNum;
        int charNum;
    };

    typedef plasma_eastl::fixed_string<char,64,1> PlayNowTokenString;
    typedef plasma_eastl::fixed_vector<plasma_eastl::fixed_string<char,64,1>,8,1> PlayNowTokenVector;
    typedef plasma_eastl::fixed_vector<float,12,1> PlayNowFloatVector;
    typedef plasma_eastl::fixed_string<char,4096,1> PlayNowParserBuffer;
    /// What a statement must contain: all of it, or its right-hand side may be left out, or all of it may be omitted.
    enum StatementRequirement
    {
        STATEMENT_REQUIRED = 0,
        STATEMENT_OPTIONAL_RHS = 1,
        STATEMENT_OPTIONAL = 2,
    };

    /// Result of parsing a statement: parsed, omitted, right-hand side omitted, or a syntax error.
    enum StatementParseOutcome
    {
        STATEMENT_OUTCOME_PARSED = 0,
        STATEMENT_OUTCOME_OMITTED = 1,
        STATEMENT_OUTCOME_RHS_OMITTED = 2,
        STATEMENT_OUTCOME_ERROR = 3,
    };

private:
    static const char *sSingleCharTokens;

public:
    static bool InitPlayNowOptionsFromBuffer(PlayNowOptions *options, const char *buffer, unsigned int bufferSize);

private:
    static bool WriteToBuffer(PlayNowOptions *options, plasma_eastl::fixed_string<char,4096,1> &str);

public:
    static bool WriteToBuffer(char *buffer, unsigned int bufferSize, PlayNowOptions *options);

    static unsigned int GetWriteToBufferSize(PlayNowOptions *options);

private:
    static void WriteFilter(plasma_eastl::fixed_string<char,4096,1> &buf, PlayNowFilter *filter);

    static void WriteIntegerPreference(plasma_eastl::fixed_string<char,4096,1> &buf, PlayNowIntegerPreference *pref, unsigned int playNowOptionsVersion);

    static void WriteStringPreference(plasma_eastl::fixed_string<char,4096,1> &buf, PlayNowStringPreference *pref, unsigned int playNowOptionsVersion);

    static void WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, const bool rhs);

    static void WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, PlayNowThresholdPairList *rhs);

    static void WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, const unsigned int rhs);

    static void WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, const int rhs);

    static void WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, const char *rhs);

    static const char *GetMatchingOptionString(PlayNowPreferenceMatchingOption option);

    static bool ParseGeneralSettings(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options);

    static bool ParseRules(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options);

    static bool ParseFilterDefinition(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options);

    static bool ParseIntegerPreferenceDefinition(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options);

    static bool ParseStringPreferenceDefinition(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options);

    static bool ParsePoolPlayerTimeout(PlayNowOptionsSerializer::ParsePosition &pos, unsigned int &poolTimeout);

    static bool ParseRuleHeader(PlayNowOptionsSerializer::ParsePosition &pos, const char *ruleLabel, plasma_eastl::fixed_string<char,64,1> &name, plasma_eastl::fixed_string<char,64,1> &matchingGameAttrib);

    static bool ParseRuleFooter(PlayNowOptionsSerializer::ParsePosition &pos, const char *ruleLabel);

    static void SyntaxError(const char *msg, const PlayNowOptionsSerializer::ParsePosition &pos);

    static void SyntaxWarning(const char *msg, const PlayNowOptionsSerializer::ParsePosition &pos);

    static PlayNowOptionsSerializer::StatementParseOutcome ParseStringAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, plasma_eastl::fixed_string<char,64,1> &rhsValue, PlayNowOptionsSerializer::StatementRequirement requirement);

    static bool ParseIntAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, int &rhsValue);

    static PlayNowOptionsSerializer::StatementParseOutcome ParseUnsignedIntAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, unsigned int &rhsValue, PlayNowOptionsSerializer::StatementRequirement requirement);

    static bool ParseFloatVectorAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, plasma_eastl::fixed_vector<float,12,1> &rhsValue);

    static bool ParseStringVectorAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, plasma_eastl::fixed_vector<plasma_eastl::fixed_string<char,64,1>,8,1> &rhsValue, bool valueRequired);

    static bool ParseBoolAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, bool &rhsValue);

    static PlayNowOptionsSerializer::StatementParseOutcome ParseThresholdAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, PlayNowThresholdPairList *thresholdPairList, PlayNowOptionsSerializer::StatementRequirement requirement);

    static PlayNowOptionsSerializer::StatementParseOutcome ParseAssignmentLHS(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, PlayNowOptionsSerializer::StatementRequirement requirement);

    static bool ParseInt(const plasma_eastl::fixed_string<char,64,1> &strToken, int &value);

    static bool ParseUnsignedInt(const plasma_eastl::fixed_string<char,64,1> &strToken, unsigned int &value);

    static bool ParseFloat(const plasma_eastl::fixed_string<char,64,1> &strToken, float &value);

    static bool ParseSessionType(plasma_eastl::fixed_string<char,64,1> &strToken, PlayNowOptions::SessionType &value);

    static bool ParseVotingMethod(plasma_eastl::fixed_string<char,64,1> &strToken, PlayNowStringPreference::VotingMethod &value);

    static bool ParseMatchingOption(plasma_eastl::fixed_string<char,64,1> &strToken, PlayNowPreferenceMatchingOption &option);

    static bool IsStringLiteral(const plasma_eastl::fixed_string<char,64,1> &token);

    static bool GetNextToken(PlayNowOptionsSerializer::ParsePosition &pos, plasma_eastl::fixed_string<char,64,1> &token, bool stopAtLineBreak);

    static void SkipToNextLine(PlayNowOptionsSerializer::ParsePosition &pos);

    static bool SkipToMultiLineCommentClose(PlayNowOptionsSerializer::ParsePosition &pos);
};

} // namespace Fesl

#endif // FESL_INTERNAL_GAMEBROWSER_PLAYNOWOPTIONSSERIALIZER_H
