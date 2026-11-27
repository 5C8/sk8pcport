// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::PlayNowOptionsSerializer: reads the text form of the Play Now options and writes it back.

#include "fesl/debug.h"
#include "fesl/gamebrowser/playnowoptionsfilter.h"
#include "fesl/gamebrowser/playnowoptionsthreshold.h"
#include "fesl/internal/allocimpl.h"
#include "fesl/internal/gamebrowser/playnowoptionsserializer.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

namespace Fesl {
const char *PlayNowOptionsSerializer::sSingleCharTokens = "=,:{}";  // tokens of one character

/// Logs a syntax error at pos (line and character) and fails a Fesl assert.
// 0x832C2340
void PlayNowOptionsSerializer::SyntaxError(const char *msg, const PlayNowOptionsSerializer::ParsePosition &pos)
{
    Debug::Instance()->Logf(256, "PlayNowOptions::InitFromString syntax error (line %d, char %d): \n\t%s\n\n", pos.lineNum, pos.charNum, msg);
    FESL_ASSERT(false && "PlayNowOptionsSerializer::SyntaxError - see log for details");
}

/**
  \brief Logs a warning at pos (line and character); parsing goes on.
  \param msg  The warning.
  \param pos  Where it is.
*/
// 0x832C2400
void PlayNowOptionsSerializer::SyntaxWarning(const char *msg, const PlayNowOptionsSerializer::ParsePosition &pos)
{
    Debug::Instance()->Logf(256, "PlayNowOptions::InitFromString Warning (line %d, char %d): \n\t%s\n\n", pos.lineNum, pos.charNum, msg);
}

/**
  \brief Moves pos past the end of the current line (a // comment).
  \param pos  The parse position.
*/
// 0x832C2470
void PlayNowOptionsSerializer::SkipToNextLine(PlayNowOptionsSerializer::ParsePosition &pos)
{
    char c = *pos.bufferPos;
    while (pos.bufferPos < pos.bufferEndPos)
    {
        if (c == '\n')
        {
            ++pos.bufferPos;
            ++pos.lineNum;
            pos.charNum = 1;
            return;
        }
        c = *++pos.bufferPos;
        ++pos.charNum;
    }
}

/**
  \brief Moves pos past the end of a multi-line comment (the closing star-slash).
  \param pos  The parse position, just after the comment's opening.
  \return  false (after a syntax error) when the text ends inside the comment.
*/
// 0x832C2548
bool PlayNowOptionsSerializer::SkipToMultiLineCommentClose(PlayNowOptionsSerializer::ParsePosition &pos)
{
    ParsePosition origPos = pos;
    char c = *pos.bufferPos;
    while (pos.bufferPos < pos.bufferEndPos)
    {
        if (c == '*')
        {
            char n = pos.bufferPos[1];
            if (n == '/')
            {
                pos.bufferPos += 2;
                pos.charNum += 2;
                return true;
            }
        }
        else if (c == '\n')
        {
            ++pos.lineNum;
            pos.charNum = 1;
        }
        c = *++pos.bufferPos;
        ++pos.charNum;
    }

    // The error points at the start of the comment.
    SyntaxError("Multi-line comment not terminated.", origPos);
    return false;
}

/**
  \brief Reads the next token: one of sSingleCharTokens, or a run of characters up to white space
         or one of those. White space and comments are skipped. (A '/' that starts no comment is
         neither skipped nor read: the loop does not advance; kept as in the binary.)
  \param pos              The parse position, moved past the token.
  \param token            Receives the token.
  \param stopAtLineBreak  Stop (with no token) at the end of the line.
  \return                 false when there is no token (end of the text, of the line, or an
                          unterminated comment).
*/
// 0x832C26F8
bool PlayNowOptionsSerializer::GetNextToken(PlayNowOptionsSerializer::ParsePosition &pos, plasma_eastl::fixed_string<char,64,1> &token, bool stopAtLineBreak)
{
    token.clear();

    char c = *pos.bufferPos;
    while (pos.bufferPos < pos.bufferEndPos && c != '\0')
    {
        // White space (a line break counts a line), comments, then the token itself.
        if (isspace(c))
        {
            if (c == '\n')
            {
                ++pos.lineNum;
                pos.charNum = 1;
                ++pos.bufferPos;
                if (stopAtLineBreak)
                    return false;
            }
            else
            {
                ++pos.bufferPos;
                ++pos.charNum;
            }
        }
        // A // comment runs to the end of the line, a /* comment to its close.
        else if (c == '/')
        {
            char n = pos.bufferPos[1];
            if (n == '/')
            {
                SkipToNextLine(pos);
            }
            else if (n == '*')
            {
                if (!SkipToMultiLineCommentClose(pos))
                    return false;
            }
        }
        // A token of one character.
        else if (strchr(sSingleCharTokens, c) != NULL)
        {
            token.push_back(c);
            ++pos.charNum;
            ++pos.bufferPos;
            return true;
        }
        else
        {
            // A token of several characters, up to white space or a one-character token.
            do
            {
                token.push_back(c);
                c = *++pos.bufferPos;
                ++pos.charNum;
            }
            while (!isspace(c) && strchr(sSingleCharTokens, c) == NULL && pos.bufferPos < pos.bufferEndPos);
            return true;
        }

        c = *pos.bufferPos;
    }

    return false;
}

/**
  \brief Tells whether a token is a value (not one of sSingleCharTokens).
  \param token  The token.
*/
// 0x832C2978
bool PlayNowOptionsSerializer::IsStringLiteral(const plasma_eastl::fixed_string<char,64,1> &token)
{
    return strchr(sSingleCharTokens, token[0]) == NULL;
}

/**
  \brief Parses the left-hand side of an assignment, "<lhsLiteral> =" (case-insensitive).
  \param pos          The parse position; moved past the '=' only when the statement is there.
  \param lhsLiteral   The expected left-hand side.
  \param requirement  STATEMENT_OPTIONAL: a missing statement is no error.
  \return             STATEMENT_OUTCOME_PARSED, STATEMENT_OUTCOME_OMITTED or (after a syntax error)
                      STATEMENT_OUTCOME_ERROR.
*/
// 0x832C29D0
PlayNowOptionsSerializer::StatementParseOutcome PlayNowOptionsSerializer::ParseAssignmentLHS(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, PlayNowOptionsSerializer::StatementRequirement requirement)
{
    PlayNowTokenString lhsToken;
    PlayNowTokenString equalToken;
    // Read ahead on a copy: pos moves only when the statement is there.
    ParsePosition parsePosition = pos;
    GetNextToken(parsePosition, lhsToken, false);
    GetNextToken(parsePosition, equalToken, false);

    bool foundLHS = stricmp(lhsLiteral, lhsToken.c_str()) == 0;
    bool foundEqual = equalToken[0] == '=';
    if (!foundLHS || !foundEqual)
    {
        if (requirement == STATEMENT_OPTIONAL)
        {
            return STATEMENT_OUTCOME_OMITTED;
        }
        else
        {
            char err[256];
            sprintf(err, "Expected assignment statement ('%s =')...", lhsLiteral);
            SyntaxError(err, parsePosition);
            return STATEMENT_OUTCOME_ERROR;
        }
    }

    pos = parsePosition;
    return STATEMENT_OUTCOME_PARSED;
}

/**
  \brief Parses "<lhsLiteral> = <value>" with a single value token.
  \param pos          The parse position, moved past the statement unless it is an error.
  \param lhsLiteral   The expected left-hand side.
  \param rhsValue     Receives the value (cleared first).
  \param requirement  What may be left out: the statement (STATEMENT_OPTIONAL) or the value
                      (STATEMENT_OPTIONAL_RHS and STATEMENT_OPTIONAL).
  \return             The outcome; STATEMENT_OUTCOME_RHS_OMITTED when the value is missing.
*/
// 0x832C2BF8
PlayNowOptionsSerializer::StatementParseOutcome PlayNowOptionsSerializer::ParseStringAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, plasma_eastl::fixed_string<char,64,1> &rhsValue, PlayNowOptionsSerializer::StatementRequirement requirement)
{
    rhsValue.clear();
    ParsePosition parsePos = pos;
    StatementParseOutcome outcome = ParseAssignmentLHS(parsePos, lhsLiteral, requirement);

    // The value must be on the statement's line.
    if (outcome == STATEMENT_OUTCOME_PARSED && (!GetNextToken(parsePos, rhsValue, true) || !IsStringLiteral(rhsValue)))
    {
        if (requirement == STATEMENT_REQUIRED)
        {
            char err[256];
            sprintf(err, "Expected string assignment statement for %s (cannot leave rhs empty)...", lhsLiteral);
            SyntaxError(err, parsePos);
            return STATEMENT_OUTCOME_ERROR;
        }
        else
        {
            pos = parsePos;
            return STATEMENT_OUTCOME_RHS_OMITTED;
        }
    }

    pos = parsePos;
    return outcome;
}

/**
  \brief Parses "<lhsLiteral> = true|false" (case-insensitive).
  \param pos         The parse position, moved past the statement when it parses.
  \param lhsLiteral  The expected left-hand side.
  \param rhsValue    Receives the value.
  \return  false when the statement is missing or the value is neither (a syntax error).
*/
// 0x832C2DF0
bool PlayNowOptionsSerializer::ParseBoolAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, bool &rhsValue)
{
    PlayNowTokenString strValue;
    ParsePosition parsePos = pos;
    if (ParseStringAssignment(parsePos, lhsLiteral, strValue, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;

    const char *boolStr = strValue.c_str();
    if (stricmp(boolStr, "true") == 0)
    {
        rhsValue = true;
    }
    else if (stricmp(boolStr, "false") == 0)
    {
        rhsValue = false;
    }
    else
    {
        char err[256];
        sprintf(err, "Expected bool assignment statement for %s ('true' or 'false')...", lhsLiteral);
        SyntaxError(err, parsePos);
        return false;
    }

    pos = parsePos;
    return true;
}

/**
  \brief Reads a token as an integer that is not negative.
  \param strToken  The token.
  \param value     Receives the integer.
  \return          false when the token is no integer or a negative one.
*/
// 0x832C2FD8
bool PlayNowOptionsSerializer::ParseUnsignedInt(const plasma_eastl::fixed_string<char,64,1> &strToken, unsigned int &value)
{
    int intValue = 0;
    if (!ParseInt(strToken, intValue) || intValue < 0)
        return false;
    value = intValue;
    return true;
}

/**
  \brief Reads a token as an integer; anything after the number makes it fail.
  \param strToken  The token.
  \param value     Receives the integer.
  \return          false when the token is no integer.
*/
// 0x832C3078
bool PlayNowOptionsSerializer::ParseInt(const plasma_eastl::fixed_string<char,64,1> &strToken, int &value)
{
    char dummy[2];  // a character after the number makes sscanf return 2
    return sscanf(strToken.c_str(), "%d%1s", &value, dummy) == 1;
}

/**
  \brief Parses "<lhsLiteral> = <unsigned int>".
  \param pos          The parse position, moved past the statement when it parses.
  \param lhsLiteral   The expected left-hand side.
  \param rhsValue     Receives the value.
  \param requirement  What may be left out (see ParseStringAssignment).
  \return  The outcome of ParseStringAssignment, or STATEMENT_OUTCOME_ERROR when the value is no
           unsigned integer.
*/
// 0x832C30F8
PlayNowOptionsSerializer::StatementParseOutcome PlayNowOptionsSerializer::ParseUnsignedIntAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, unsigned int &rhsValue, PlayNowOptionsSerializer::StatementRequirement requirement)
{
    PlayNowTokenString strValue;
    StatementParseOutcome outcome = ParseStringAssignment(pos, lhsLiteral, strValue, requirement);
    if (outcome == STATEMENT_OUTCOME_PARSED && !ParseUnsignedInt(strValue, rhsValue))
    {
        char err[256];
        sprintf(err, "Expected unsigned integer assignment statement for %s...", lhsLiteral);
        SyntaxError(err, pos);
        return STATEMENT_OUTCOME_ERROR;
    }
    return outcome;
}

/**
  \brief Parses "<lhsLiteral> = <int>".
  \param pos         The parse position, moved past the statement when it parses.
  \param lhsLiteral  The expected left-hand side.
  \param rhsValue    Receives the value.
  \return  false when the statement is missing or the value is no integer.
*/
// 0x832C31F0
bool PlayNowOptionsSerializer::ParseIntAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, int &rhsValue)
{
    PlayNowTokenString strValue;
    if (ParseStringAssignment(pos, lhsLiteral, strValue, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;
    if (!ParseInt(strValue, rhsValue))
    {
        char err[256];
        sprintf(err, "Expected integer assignment statement for %s...", lhsLiteral);
        SyntaxError(err, pos);
        return false;
    }
    return true;
}

/**
  \brief Reads a token as a float; anything after the number makes it fail.
  \param strToken  The token.
  \param value     Receives the float.
  \return          false when the token is no float.
*/
// 0x832C32F8
bool PlayNowOptionsSerializer::ParseFloat(const plasma_eastl::fixed_string<char,64,1> &strToken, float &value)
{
    char dummy[2];  // a character after the number makes sscanf return 2
    return sscanf(strToken.c_str(), "%f%1s", &value, dummy) == 1;
}

/**
  \brief Parses "<lhsLiteral> = <float>, <float>, ...".
  \param pos         The parse position, moved past the values read.
  \param lhsLiteral  The expected left-hand side.
  \param rhsValue    Receives the values (cleared first).
  \return  false when the statement is missing or a value is no float.
*/
// 0x832C3378
bool PlayNowOptionsSerializer::ParseFloatVectorAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, plasma_eastl::fixed_vector<float,12,1> &rhsValue)
{
    rhsValue.clear();
    if (ParseAssignmentLHS(pos, lhsLiteral, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;

    PlayNowTokenString strToken;
    ParsePosition parsePos = pos;
    // Read ahead on a copy: pos moves past each value read.
    float value;
    do
    {
        if (!GetNextToken(parsePos, strToken, false) || !ParseFloat(strToken, value))
        {
            char err[256];
            sprintf(err, "Expected a float value for %s...", lhsLiteral);
            SyntaxError(err, parsePos);
            return false;
        }
        rhsValue.push_back(value);
        pos = parsePos;

        // More values follow a ','.
        if (!GetNextToken(parsePos, strToken, false))
            break;
    }
    while (strToken[0] == ',');

    return true;
}

/**
  \brief Parses "<lhsLiteral> = <string>, <string>, ..." (the values on the statement's line).
  \param pos            The parse position, moved past the values read.
  \param lhsLiteral     The expected left-hand side.
  \param rhsValue       Receives the values (cleared first).
  \param valueRequired  An empty list is a syntax error.
  \return               false when the statement is missing or a required value is.
*/
// 0x832C3570
bool PlayNowOptionsSerializer::ParseStringVectorAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, plasma_eastl::fixed_vector<plasma_eastl::fixed_string<char,64,1>,8,1> &rhsValue, bool valueRequired)
{
    rhsValue.clear();
    if (ParseAssignmentLHS(pos, lhsLiteral, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;

    PlayNowTokenString strToken;
    // Read ahead on a copy: pos moves past each value read.
    ParsePosition parsePos = pos;
    do
    {
        if (!GetNextToken(parsePos, strToken, true) || !IsStringLiteral(strToken))
        {
            if (valueRequired)
            {
                char err[256];
                sprintf(err, "Expected a string value for %s...", lhsLiteral);
                SyntaxError(err, parsePos);
                return false;
            }
            return true;
        }
        rhsValue.push_back(strToken);
        pos = parsePos;

        // More values follow a ','.
        if (!GetNextToken(parsePos, strToken, false))
            break;
    }
    while (strToken[0] == ',');

    return true;
}

/**
  \brief Parses "PoolPlayer_TimeoutSeconds = NO_POOL_TIMEOUT|<unsigned int>".
  \param pos          The parse position, moved past the statement when it parses.
  \param poolTimeout  Receives the timeout in seconds (PlayNowOptions::NO_POOL_TIMEOUT for none).
  \return  false (after a syntax error) when the statement is missing or the value is neither.
*/
// 0x832C3790
bool PlayNowOptionsSerializer::ParsePoolPlayerTimeout(PlayNowOptionsSerializer::ParsePosition &pos, unsigned int &poolTimeout)
{
    PlayNowTokenString strToken;
    if (ParseStringAssignment(pos, "PoolPlayer_TimeoutSeconds", strToken, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
    {
        SyntaxError(" RightHandSide of PoolPlayer_TimeoutSeconds should be either NO_POOL_TIMEOUT, or an unsigned integer...\n", pos);
        return false;
    }
    else if (stricmp("NO_POOL_TIMEOUT", strToken.c_str()) == 0)
    {
        poolTimeout = PlayNowOptions::NO_POOL_TIMEOUT;
    }
    else if (!ParseUnsignedInt(strToken, poolTimeout))
    {
        SyntaxError(" RightHandSide of PoolPlayer_TimeoutSeconds should be either NO_POOL_TIMEOUT, or an unsigned integer...\n", pos);
        return false;
    }
    return true;
}

/**
  \brief Parses "<lhsLiteral> = <seconds>:<value>, <seconds>:<value>, ..." into a threshold list.
  \param pos                The parse position, moved past the pairs read.
  \param lhsLiteral         The expected left-hand side.
  \param thresholdPairList  Receives the pairs (cleared first).
  \return                   The outcome of the left-hand side, or STATEMENT_OUTCOME_ERROR when a
                            pair is malformed.
*/
// 0x832C38D0
PlayNowOptionsSerializer::StatementParseOutcome PlayNowOptionsSerializer::ParseThresholdAssignment(PlayNowOptionsSerializer::ParsePosition &pos, const char *lhsLiteral, PlayNowThresholdPairList *thresholdPairList, PlayNowOptionsSerializer::StatementRequirement requirement)
{
    thresholdPairList->Clear();
    StatementParseOutcome outcome = ParseAssignmentLHS(pos, lhsLiteral, requirement);
    if (outcome == STATEMENT_OUTCOME_PARSED)
    {
        PlayNowTokenString secondsStr;
        PlayNowTokenString thresholdStr;
        PlayNowTokenString separatorToken;
        ParsePosition parsePos = pos;
        unsigned int seconds;
        unsigned int threshold;
        do
        {
            // <seconds> ':' <value>
            bool foundTokens = GetNextToken(parsePos, secondsStr, false) &&
                               GetNextToken(parsePos, separatorToken, false) &&
                               GetNextToken(parsePos, thresholdStr, false);
            if (!foundTokens || separatorToken[0] != ':')
            {
                SyntaxError("Expected PlayNowThresholdPair List assignment statement.  Format: <uint seconds>:<uint thresholdValue>, ...", parsePos);
                return STATEMENT_OUTCOME_ERROR;
            }
            if (!ParseUnsignedInt(secondsStr, seconds) || !ParseUnsignedInt(thresholdStr, threshold))
                return STATEMENT_OUTCOME_ERROR;

            // The pair is taken: the statement now ends after it.
            thresholdPairList->Add(seconds, threshold);
            pos = parsePos;
        }
        while (GetNextToken(parsePos, separatorToken, false) && separatorToken[0] == ',');
    }

    return outcome;
}

/**
  \brief Reads a session type name (FindServer, AssignHost, ResetServer, ListServers).
  \param strToken  The token (case-insensitive).
  \param value     Receives the session type.
  \return          false for another name.
*/
// 0x832C3BC0
bool PlayNowOptionsSerializer::ParseSessionType(plasma_eastl::fixed_string<char,64,1> &strToken, PlayNowOptions::SessionType &value)
{
    const char *sessionType = strToken.c_str();
    if (stricmp(sessionType, "FindServer") == 0)
        value = PlayNowOptions::SESSION_TYPE_FIND_SERVER;
    else if (stricmp(sessionType, "AssignHost") == 0)
        value = PlayNowOptions::SESSION_TYPE_ASSIGN_HOST;
    else if (stricmp(sessionType, "ResetServer") == 0)
        value = PlayNowOptions::SESSION_TYPE_RESET_SERVER;
    else if (stricmp(sessionType, "ListServers") == 0)
        value = PlayNowOptions::SESSION_TYPE_LIST_SERVERS;
    else
        return false;
    return true;
}

/**
  \brief Reads a voting method name (Plurality, Lottery); another name asserts.
  \param strToken  The token (case-insensitive).
  \param value     Receives the voting method.
  \return          false for another name.
*/
// 0x832C3CB0
bool PlayNowOptionsSerializer::ParseVotingMethod(plasma_eastl::fixed_string<char,64,1> &strToken, PlayNowStringPreference::VotingMethod &value)
{
    const char *votingMethod = strToken.c_str();
    if (stricmp(votingMethod, "Plurality") == 0)
    {
        value = PlayNowStringPreference::VOTING_METHOD_PLURALITY;
    }
    else if (stricmp(votingMethod, "Lottery") == 0)
    {
        value = PlayNowStringPreference::VOTING_METHOD_LOTTERY;
    }
    else
    {
        FESL_ASSERT(false && "Unknown voting method.");
        return false;
    }
    return true;
}

/**
  \brief Reads a matching option name (Normal, MatchUnusedServer); another name asserts.
  \param strToken  The token (case-insensitive).
  \param option    Receives the matching option.
  \return          false for another name.
*/
// 0x832C3DA0
bool PlayNowOptionsSerializer::ParseMatchingOption(plasma_eastl::fixed_string<char,64,1> &strToken, PlayNowPreferenceMatchingOption &option)
{
    const char *matchingOption = strToken.c_str();
    if (stricmp(matchingOption, "Normal") == 0)
    {
        option = PNOWPREF_MATCHING_OPTION_NORMAL;
    }
    else if (stricmp(matchingOption, "MatchUnusedServer") == 0)
    {
        // MatchUnusedServer is the match-only option.
        option = PNOWPREF_MATCHING_OPTION_MATCH_ONLY;
    }
    else
    {
        FESL_ASSERT(false && "Unknown matching option.");
        return false;
    }
    return true;
}

/**
  \brief Parses the start of a rule definition after its label: "{", "Name = <name>" and
         "MatchingGameAttrib = [<attribute>]".
  \param pos                 The parse position, moved past the header when it parses.
  \param ruleLabel           The rule's label, for the messages.
  \param name                Receives the rule's name.
  \param matchingGameAttrib  Receives the matched game attribute ("" for none).
  \return  false when any of them is missing (the attribute's value may be).
*/
// 0x832C3E90
bool PlayNowOptionsSerializer::ParseRuleHeader(PlayNowOptionsSerializer::ParsePosition &pos, const char *ruleLabel, plasma_eastl::fixed_string<char,64,1> &name, plasma_eastl::fixed_string<char,64,1> &matchingGameAttrib)
{
    ParsePosition parsePos = pos;
    PlayNowTokenString strToken;
    if (!GetNextToken(parsePos, strToken, false) || strToken[0] != '{')
    {
        char err[256];
        sprintf(err, "Expected '{' to follow %s...", ruleLabel);
        SyntaxError(err, pos);
        return false;
    }

    if (ParseStringAssignment(parsePos, "Name", name, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;

    StatementParseOutcome outcome = ParseStringAssignment(parsePos, "MatchingGameAttrib", matchingGameAttrib, STATEMENT_OPTIONAL_RHS);
    if (outcome == STATEMENT_OUTCOME_ERROR || outcome == STATEMENT_OUTCOME_OMITTED)
        return false;

    pos = parsePos;
    return true;
}

/**
  \brief Parses the "}" that ends a rule definition.
  \param pos        The parse position, moved past the brace when it is there.
  \param ruleLabel  The rule's label, for the message.
  \return           false (after a syntax error) without the brace.
*/
// 0x832C40A8
bool PlayNowOptionsSerializer::ParseRuleFooter(PlayNowOptionsSerializer::ParsePosition &pos, const char *ruleLabel)
{
    PlayNowTokenString closingBrace;
    ParsePosition parsePos = pos;
    if (!GetNextToken(parsePos, closingBrace, false) || closingBrace[0] != '}')
    {
        char err[256];
        sprintf(err, "Expected closing bracket to end the %s definition...", ruleLabel);
        SyntaxError(err, pos);
        return false;
    }

    pos = parsePos;
    return true;
}

/**
  \brief Parses a Filter definition (after its label) and adds the filter to the options:
         header, "PossibleValues = <values>" (at least one), "DefaultValue = [<values>]", "}".
  \param pos      The parse position, moved past the definition.
  \param options  The options the filter is added to.
  \return         false when the definition does not parse or the filter cannot be added.
*/
// 0x832C4230
bool PlayNowOptionsSerializer::ParseFilterDefinition(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options)
{
    AllocNamePusher tempMemPusher("PlayNowOptionsSerializer::ParseFilterDefinition");
    const char *ruleLabel = "Filter";
    PlayNowTokenString name;
    PlayNowTokenString matchingGameAttrib;
    if (!ParseRuleHeader(pos, ruleLabel, name, matchingGameAttrib))
        return false;

    PlayNowTokenVector possibleValueTokens;
    if (!ParseStringVectorAssignment(pos, "PossibleValues", possibleValueTokens, true))
        return false;

    const char **possibleValues = NULL;
    unsigned int numPossibleValues = possibleValueTokens.size();
    if (possibleValueTokens.empty())
    {
        SyntaxError("Expected at least one string value for Filter's PossibleValues array", pos);
        return false;
    }
    else
    {
        // AddFilter takes the values as an array of strings (it copies them).
        possibleValues = static_cast<const char **>(AllocatorImpl::InternalInstance()->Alloc(numPossibleValues * sizeof(const char *), ALLOCATION_TYPE_TEMPORARY_USE));
        for (unsigned int i = 0; i < numPossibleValues; ++i)
            possibleValues[i] = possibleValueTokens[i].c_str();
    }

    PlayNowTokenVector valueTokens;
    if (!ParseStringVectorAssignment(pos, "DefaultValue", valueTokens, false))
        return false;

    PlayNowFilter *filter = options->AddFilter(name.c_str(), possibleValues, numPossibleValues, matchingGameAttrib.c_str());
    AllocatorImpl::InternalInstance()->Free(possibleValues, ALLOCATION_TYPE_TEMPORARY_USE);
    possibleValues = NULL;

    if (filter == NULL)
    {
        char msg[128];
        sprintf(msg, "Couldn't add filter named \"%.32s\"...", name.c_str());
        SyntaxError(msg, pos);
        return false;
    }

    PlayNowTokenVector::iterator valueIter = valueTokens.begin();
    PlayNowTokenVector::iterator valueEnd = valueTokens.end();
    while (valueIter != valueEnd)
    {
        if (!filter->AddValue(valueIter->c_str()))
            return false;
        ++valueIter;
    }

    if (!ParseRuleFooter(pos, ruleLabel))
        return false;
    return true;
}

/**
  \brief Parses an IntegerPreference definition (after its label) and adds the preference to the
         options: header, "MatchingOption = [Normal|MatchUnusedServer]" (optional), "Weight",
         "Scale", "DefaultValue", from options version 1 on "FitThresholds" (optional), "}".
  \param pos      The parse position, moved past the definition.
  \param options  The options the preference is added to.
  \return         false when the definition does not parse or the preference cannot be added.
*/
// 0x832C46A8
bool PlayNowOptionsSerializer::ParseIntegerPreferenceDefinition(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options)
{
    const char *ruleLabel = "IntegerPreference";
    PlayNowTokenString name;
    PlayNowTokenString matchingGameAttrib;
    PlayNowTokenString matchingOptionToken;
    if (!ParseRuleHeader(pos, ruleLabel, name, matchingGameAttrib))
        return false;

    PlayNowPreferenceMatchingOption matchingOption = PNOWPREF_MATCHING_OPTION_NORMAL;
    if (ParseStringAssignment(pos, "MatchingOption", matchingOptionToken, STATEMENT_OPTIONAL) == STATEMENT_OUTCOME_PARSED)
    {
        if (!ParseMatchingOption(matchingOptionToken, matchingOption))
        {
            SyntaxError("MatchingOption must be Normal or MatchUnusedServer or blank (normal)", pos);
            return false;
        }
    }
    else
    {
        SyntaxWarning("MatchingOption omitted; using 'Normal' as the value.", pos);
    }

    unsigned int weight;
    if (ParseUnsignedIntAssignment(pos, "Weight", weight, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;
    unsigned int scale;
    if (ParseUnsignedIntAssignment(pos, "Scale", scale, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;
    int defaultValue;
    if (!ParseIntAssignment(pos, "DefaultValue", defaultValue))
        return false;

    PlayNowIntegerPreference *intPref = options->AddIntegerPreference(name.c_str(), weight, scale, matchingGameAttrib.c_str(), matchingOption);
    if (intPref == NULL)
    {
        char msg[128];
        sprintf(msg, "Couldn't add integer preference named \"%.32s\"...", name.c_str());
        SyntaxError(msg, pos);
        return false;
    }

    // Version 0 options have no fit thresholds.
    if (options->GetVersion() != 0)
    {
        StatementParseOutcome outcome = ParseThresholdAssignment(pos, "FitThresholds", intPref->GetFitThresholdList(), STATEMENT_OPTIONAL);
        if (outcome == STATEMENT_OUTCOME_ERROR || outcome == STATEMENT_OUTCOME_RHS_OMITTED)
            return false;
    }

    intPref->SetValue(defaultValue);
    if (!ParseRuleFooter(pos, ruleLabel))
        return false;
    return true;
}

/**
  \brief Parses a StringPreference definition (after its label) and adds the preference to the
         options: header, "MatchingOption" (optional), "VotingMethod", "Weight", "Labels", an
         optional fit table (one "FitTable_My_<label> = <fits>" row per label), "DefaultValue",
         from options version 1 on "FitThresholds" (optional), "}".
  \param pos      The parse position, moved past the definition.
  \param options  The options the preference is added to.
  \return         false when the definition does not parse or the preference cannot be added.
*/
// 0x832C4A88
bool PlayNowOptionsSerializer::ParseStringPreferenceDefinition(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options)
{
    AllocNamePusher tempMemPusher("PlayNowOptionsSerializer::ParseStringPreferenceDefinition");
    const char *ruleLabel = "StringPreference";
    PlayNowTokenString name;
    PlayNowTokenString matchingGameAttrib;
    PlayNowTokenString matchingOptionToken;
    PlayNowTokenString valueSet;  // unused
    PlayNowTokenString votingMethodToken;
    if (!ParseRuleHeader(pos, ruleLabel, name, matchingGameAttrib))
        return false;

    PlayNowPreferenceMatchingOption matchingOption = PNOWPREF_MATCHING_OPTION_NORMAL;
    if (ParseStringAssignment(pos, "MatchingOption", matchingOptionToken, STATEMENT_OPTIONAL) == STATEMENT_OUTCOME_PARSED)
    {
        if (!ParseMatchingOption(matchingOptionToken, matchingOption))
        {
            SyntaxError("MatchingOption must be Normal or MatchUnusedServer or blank (normal)", pos);
            return false;
        }
    }
    else
    {
        SyntaxWarning("MatchingOption omitted; using 'Normal' as the value.", pos);
    }

    PlayNowStringPreference::VotingMethod votingMethod;
    if (ParseStringAssignment(pos, "VotingMethod", votingMethodToken, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;
    if (!ParseVotingMethod(votingMethodToken, votingMethod))
    {
        SyntaxError("VotingMethod must be either Lottery or Plurality", pos);
        return false;
    }

    unsigned int weight;
    if (ParseUnsignedIntAssignment(pos, "Weight", weight, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;

    PlayNowTokenVector labels;
    if (!ParseStringVectorAssignment(pos, "Labels", labels, true))
        return false;

    // AddStringPreference takes the labels as an array of strings (it copies them).
    unsigned int i;
    unsigned int numLabels = labels.size();
    const char **labelArray = static_cast<const char **>(AllocatorImpl::InternalInstance()->Alloc(numLabels * sizeof(const char *), ALLOCATION_TYPE_DEFAULT));
    for (i = 0; i < numLabels; ++i)
        labelArray[i] = labels[i].c_str();

    // The fit table is optional: the next statement is either its first row or DefaultValue.
    unsigned int fitTableCount = 0;
    float *fitTable = NULL;
    PlayNowTokenString token;
    ParsePosition parsePos = pos;
    if (!GetNextToken(parsePos, token, false))
    {
        SyntaxError("Error: Expected either FitTable defn or DefaultValue...", pos);
        return false;
    }

    if (stricmp("DefaultValue", token.c_str()) != 0)
    {
        // One row per label, "FitTable_My_<label> = <fit with label 1>, <fit with label 2>, ...".
        fitTableCount = numLabels * numLabels;
        fitTable = static_cast<float *>(AllocatorImpl::InternalInstance()->Alloc(fitTableCount * sizeof(float), ALLOCATION_TYPE_DEFAULT));
        PlayNowTokenString rowLabel;
        PlayNowFloatVector row;
        for (i = 0; i < numLabels; ++i)
        {
            rowLabel = "FitTable_My_";
            rowLabel.append(labels[i]);
            if (!ParseFloatVectorAssignment(pos, rowLabel.c_str(), row))
                return false;
            if (row.size() != numLabels)
            {
                char err[256];
                sprintf(err, "%s has invalid fitTable values (expected %d fit values, but found %d)...", rowLabel.c_str(), numLabels, row.size());
                SyntaxError(err, pos);
                return false;
            }
            for (unsigned int j = 0; j < numLabels; ++j)
                fitTable[i * numLabels + j] = row[j];
        }
    }

    PlayNowTokenVector defaultValues;
    if (!ParseStringVectorAssignment(pos, "DefaultValue", defaultValues, true))
        return false;

    // The binary passes VOTING_METHOD_LOTTERY here (perhaps a default argument the PDB does not
    // record); the parsed voting method is set below.
    PlayNowStringPreference *stringPref = options->AddStringPreference(name.c_str(), weight, labelArray, numLabels, fitTable, fitTableCount,
                                                                       matchingGameAttrib.c_str(), matchingOption,
                                                                       PlayNowStringPreference::VOTING_METHOD_LOTTERY);
    AllocatorImpl::InternalInstance()->Free(labelArray, ALLOCATION_TYPE_DEFAULT);
    labelArray = NULL;
    AllocatorImpl::InternalInstance()->Free(fitTable, ALLOCATION_TYPE_DEFAULT);
    fitTable = NULL;

    if (stringPref == NULL)
    {
        char msg[128];
        sprintf(msg, "Couldn't add String preference named \"%.32s\"...", name.c_str());
        SyntaxError(msg, pos);
        return false;
    }

    // Version 0 options have no fit thresholds.
    if (options->GetVersion() != 0)
    {
        StatementParseOutcome outcome = ParseThresholdAssignment(pos, "FitThresholds", stringPref->GetFitThresholdList(), STATEMENT_OPTIONAL);
        if (outcome == STATEMENT_OUTCOME_ERROR || outcome == STATEMENT_OUTCOME_RHS_OMITTED)
            return false;
    }

    stringPref->SetVotingMethod(votingMethod);
    PlayNowTokenVector::iterator valueIter = defaultValues.begin();
    PlayNowTokenVector::iterator valueEnd = defaultValues.end();
    while (valueIter != valueEnd)
    {
        if (!stringPref->AddValue(valueIter->c_str()))
            return false;
        ++valueIter;
    }

    if (!ParseRuleFooter(pos, ruleLabel))
        return false;
    return true;
}

/**
  \brief Parses the rule definitions (Filter, StringPreference, IntegerPreference) up to the end
         of the text.
  \param pos      The parse position, moved to the end of the text.
  \param options  The options the rules are added to.
  \return  false at the first definition that does not parse, or at an unknown label.
*/
// 0x832C55D8
bool PlayNowOptionsSerializer::ParseRules(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options)
{
    ParsePosition parsePos = pos;
    PlayNowTokenString ruleName;
    while (GetNextToken(parsePos, ruleName, false))
    {
        // Each definition starts with its label.
        if (stricmp(ruleName.c_str(), "Filter") == 0)
        {
            if (!ParseFilterDefinition(parsePos, options))
                return false;
        }
        else if (stricmp(ruleName.c_str(), "StringPreference") == 0)
        {
            if (!ParseStringPreferenceDefinition(parsePos, options))
                return false;
        }
        else if (stricmp(ruleName.c_str(), "IntegerPreference") == 0)
        {
            if (!ParseIntegerPreferenceDefinition(parsePos, options))
                return false;
        }
        else
        {
            SyntaxError("Expected a Filter or Preference definition...", parsePos);
            return false;
        }
    }

    pos = parsePos;
    return true;
}

/**
  \brief Replaces options' settings with the ones of a Play Now options text: the general
         settings, then the rule definitions.
  \param options     The options to set.
  \param buffer      The text.
  \param bufferSize  The length of the text.
  \return            false at the first syntax error (logged and asserted).
*/
// 0x832C5840
bool PlayNowOptionsSerializer::InitPlayNowOptionsFromBuffer(PlayNowOptions *options, const char *buffer, unsigned int bufferSize)
{
    ParsePosition pos;
    pos.bufferPos = buffer;
    pos.bufferEndPos = buffer + bufferSize;
    pos.lineNum = 1;
    pos.charNum = 1;
    if (!ParseGeneralSettings(pos, options))
        return false;
    return ParseRules(pos, options);
}

/**
  \brief Parses the general settings at the start of the text: PlayNowOptionsVersion (optional),
         SessionType, GameProtocolVersion, DebugThreshold, the ListServers_* settings (ListServers
         sessions), HostSetupTimeoutSeconds (ResetServer and AssignHost sessions) and the
         PoolPlayer_* settings; each one is set on options as it is read.
  \param pos      The parse position, moved past the settings.
  \param options  The options to set.
  \return         false (after a syntax error) when a setting is missing or invalid.
*/
// 0x832C58F8
bool PlayNowOptionsSerializer::ParseGeneralSettings(PlayNowOptionsSerializer::ParsePosition &pos, PlayNowOptions *options)
{
    unsigned int version = 0;
    StatementParseOutcome outcome = ParseUnsignedIntAssignment(pos, "PlayNowOptionsVersion", version, STATEMENT_OPTIONAL);
    if (outcome != STATEMENT_OUTCOME_PARSED)
    {
        if (outcome == STATEMENT_OUTCOME_OMITTED)
            SyntaxWarning("PlayNowOptionsVersion not found; setting version to zero.", pos);
        else
            return false;
    }
    options->SetVersion(version);

    PlayNowTokenString strToken;
    if (ParseStringAssignment(pos, "SessionType", strToken, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;

    PlayNowOptions::SessionType sessionType;
    if (!ParseSessionType(strToken, sessionType))
    {
        SyntaxError("SessionType must be one of: FindServer, AssignHost, ResetServer, or ListServers...", pos);
        return false;
    }
    else
    {
        options->SetSessionType(sessionType);
    }

    if (ParseStringAssignment(pos, "GameProtocolVersion", strToken, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;
    else
        options->SetGameProtocolVersion(strToken.c_str());

    PlayNowOptions::DebugThreshold threshold = PlayNowOptions::DEBUG_THRESHOLD_OFF;
    if (ParseStringAssignment(pos, "DebugThreshold", strToken, STATEMENT_REQUIRED) == STATEMENT_OUTCOME_PARSED)
    {
        if (stricmp(strToken.c_str(), "off") == 0)
        {
            threshold = PlayNowOptions::DEBUG_THRESHOLD_OFF;
        }
        else if (stricmp(strToken.c_str(), "high") == 0)
        {
            threshold = PlayNowOptions::DEBUG_THRESHOLD_HIGH;
        }
        else if (stricmp(strToken.c_str(), "med") == 0)
        {
            threshold = PlayNowOptions::DEBUG_THRESHOLD_MED;
        }
        else if (stricmp(strToken.c_str(), "low") == 0)
        {
            threshold = PlayNowOptions::DEBUG_THRESHOLD_LOW;
        }
        else
        {
            SyntaxError("DebugThreshold must be one of: off, high, med, low.", pos);
            return false;
        }
    }
    options->SetDebugThreshold(threshold);

    if (sessionType == PlayNowOptions::SESSION_TYPE_LIST_SERVERS)
    {
        bool countServers;
        if (!ParseBoolAssignment(pos, "ListServers_CountServersAvailableForReset", countServers))
            return false;
        else
            options->SetCountServersAvailableForReset(countServers);

        unsigned int maxServers;
        if (ParseUnsignedIntAssignment(pos, "ListServers_MaxCount", maxServers, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
            return false;
        else
            options->SetListServersMaxCount(maxServers);
    }

    if (sessionType == PlayNowOptions::SESSION_TYPE_RESET_SERVER || sessionType == PlayNowOptions::SESSION_TYPE_ASSIGN_HOST)
    {
        unsigned int hostSetupTimeout;
        if (ParseUnsignedIntAssignment(pos, "HostSetupTimeoutSeconds", hostSetupTimeout, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
            return false;
        else
            options->SetHostSetupTimeout(hostSetupTimeout);
    }

    unsigned int intValue;
    if (!ParsePoolPlayerTimeout(pos, intValue))
        return false;
    else
        options->SetPoolPlayerTimeout(intValue);

    if (ParseUnsignedIntAssignment(pos, "PoolPlayer_MaxPlayers", intValue, STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;
    else
        options->SetPoolMaxPlayers(intValue);

    if (ParseThresholdAssignment(pos, "PoolPlayer_PlayerCountThresholds", options->GetPoolPlayerCountThresholdList(), STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;

    // Version 0 options have pool fit thresholds; later versions have them per preference.
    if (options->GetVersion() == 0 &&
        ParseThresholdAssignment(pos, "PoolPlayer_PlayerFitThresholds", options->GetPoolPlayerFitThresholdList(), STATEMENT_REQUIRED) != STATEMENT_OUTCOME_PARSED)
        return false;
    return true;
}

/**
  \brief Writes "<lhs> = <rhs>" and a line break.
  \param buf  The text to append to.
  \param lhs  The setting's name.
  \param rhs  Its value.
*/
// 0x832C5E98
void PlayNowOptionsSerializer::WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, const char *rhs)
{
    buf.append(lhs);
    buf.append(" = ");
    buf.append(rhs);
    buf.append("\n");
}

/**
  \brief Writes "<lhs> = <rhs>" with an unsigned value.
*/
// 0x832C5EF8
void PlayNowOptionsSerializer::WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, const unsigned int rhs)
{
    char str[32];
    sprintf(str, "%u", rhs);
    WriteAssignment(buf, lhs, str);
}

/**
  \brief Writes "<lhs> = <rhs>" with a signed value.
*/
// 0x832C5F70
void PlayNowOptionsSerializer::WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, const int rhs)
{
    char str[32];
    sprintf(str, "%d", rhs);
    WriteAssignment(buf, lhs, str);
}

/**
  \brief Writes "<lhs> = true|false".
*/
// 0x832C5FE8
void PlayNowOptionsSerializer::WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, const bool rhs)
{
    WriteAssignment(buf, lhs, rhs ? "true" : "false");
}

/**
  \brief Writes a threshold list assignment, "<lhs> = <seconds>:<value>, ..." ("0:0" for an
         empty list).
  \param rhs  The list (its iteration is reset).
*/
// 0x832C6058
void PlayNowOptionsSerializer::WriteAssignment(plasma_eastl::fixed_string<char,4096,1> &buf, const char *lhs, PlayNowThresholdPairList *rhs)
{
    PlayNowTokenString str;
    char pairStr[32];
    rhs->Reset();
    PlayNowThresholdPair *pair = rhs->GetNext();
    if (pair == NULL)
    {
        str.append("0:0");
    }
    else
    {
        while (pair != NULL)
        {
            sprintf(pairStr, "%u:%u", pair->GetSeconds(), pair->GetThresholdValue());
            str.append(pairStr);
            pair = rhs->GetNext();
            if (pair != NULL)
                str.append(", ");
        }
    }
    WriteAssignment(buf, lhs, str.c_str());
}

/**
  \brief Writes a Filter definition.
  \param buf     The text to append to.
  \param filter  The filter.
*/
// 0x832C61D0
void PlayNowOptionsSerializer::WriteFilter(plasma_eastl::fixed_string<char,4096,1> &buf, PlayNowFilter *filter)
{
    buf.append("\nFilter {\n");
    WriteAssignment(buf, "\tName", filter->GetName());
    WriteAssignment(buf, "\tMatchingGameAttrib", filter->GetMatchingGameAttrib());

    buf.append("\tPossibleValues = ");
    filter->ResetPossibleValueIterator();
    const char *value = filter->GetNextPossibleValue();
    while (value != NULL)
    {
        buf.append(value);
        value = filter->GetNextPossibleValue();
        if (value != NULL)
            buf.append(", ");
    }
    buf.append("\n");

    buf.append("\tDefaultValue = ");
    filter->ResetValueIterator();
    value = filter->GetNextValue();
    while (value != NULL)
    {
        buf.append(value);
        value = filter->GetNextValue();
        if (value != NULL)
            buf.append(", ");
    }
    buf.append("\n");
    buf.append("}\n");
}

/**
  \brief Returns the text name of a matching option; an unknown option asserts and gives "".
  \param option  The matching option.
*/
// 0x832C63C8
const char *PlayNowOptionsSerializer::GetMatchingOptionString(PlayNowPreferenceMatchingOption option)
{
    switch (option)
    {
        case PNOWPREF_MATCHING_OPTION_NORMAL:
            return "Normal";
        case PNOWPREF_MATCHING_OPTION_MATCH_ONLY:
            return "MatchUnusedServer";
        default:
            FESL_ASSERT(false && "Unknown MatchingOption");
            return "";
    }
}

/// Writes an IntegerPreference definition (FitThresholds from options version 1 on).
// 0x832C64A0
void PlayNowOptionsSerializer::WriteIntegerPreference(plasma_eastl::fixed_string<char,4096,1> &buf, PlayNowIntegerPreference *pref, unsigned int playNowOptionsVersion)
{
    buf.append("\nIntegerPreference {\n");
    WriteAssignment(buf, "\tName", pref->GetName());
    WriteAssignment(buf, "\tMatchingGameAttrib", pref->GetMatchingGameAttrib());
    WriteAssignment(buf, "\tMatchingOption", GetMatchingOptionString(pref->GetMatchingOption()));
    WriteAssignment(buf, "\tWeight", pref->GetWeight());
    WriteAssignment(buf, "\tScale", pref->GetScale());
    WriteAssignment(buf, "\tDefaultValue", pref->GetValue());
    if (playNowOptionsVersion > 0)
        WriteAssignment(buf, "\tFitThresholds", pref->GetFitThresholdList());
    buf.append("}\n");
}

/// Writes a StringPreference definition: the settings, the labels, the fit table (one row per label, the
/// values aligned past the longest label) and the default values (FitThresholds from options version 1 on).
// 0x832C6630
void PlayNowOptionsSerializer::WriteStringPreference(plasma_eastl::fixed_string<char,4096,1> &buf, PlayNowStringPreference *pref, unsigned int playNowOptionsVersion)
{
    buf.append("\nStringPreference {\n");
    WriteAssignment(buf, "\tName", pref->GetName());
    WriteAssignment(buf, "\tMatchingGameAttrib", pref->GetMatchingGameAttrib());
    WriteAssignment(buf, "\tMatchingOption", GetMatchingOptionString(pref->GetMatchingOption()));
    const char *votingMethod = "";
    switch (pref->GetVotingMethod())
    {
        case PlayNowStringPreference::VOTING_METHOD_LOTTERY:   votingMethod = "Lottery"; break;
        case PlayNowStringPreference::VOTING_METHOD_PLURALITY: votingMethod = "Plurality"; break;
        default:
            FESL_ASSERT(false && "Unknown voting method.");
            break;
    }
    WriteAssignment(buf, "\tVotingMethod", votingMethod);
    WriteAssignment(buf, "\tWeight", pref->GetWeight());

    plasma_eastl::fixed_vector<const char *, 16> labels;
    buf.append("\tLabels = ");
    pref->ResetLabelIterator();
    const char *label = pref->GetNextLabel();
    unsigned int maxLabelLength = 0;
    while (label != NULL)
    {
        labels.push_back(label);
        buf.append(label);
        unsigned int len = strlen(label);
        if (len > maxLabelLength)
            maxLabelLength = len;
        label = pref->GetNextLabel();
        if (label != NULL)
            buf.append(", ");
    }
    buf.append("\n");

    unsigned int labelCount = labels.size();
    for (unsigned int i = 0; i < labelCount; ++i)
    {
        buf.append("\n\tFitTable_My_");
        buf.append(labels[i]);
        buf.append(" = ");
        // Pad to two spaces past the longest label so that the rows line up.
        buf.append(maxLabelLength - strlen(labels[i]) + 2, ' ');
        for (unsigned int j = 0; j < labelCount; ++j)
        {
            char fitScoreStr[16];
            sprintf(fitScoreStr, "%.3f", pref->GetFit(labels[i], labels[j]));
            buf.append(fitScoreStr);
            if (j < labelCount - 1)
                buf.append(",  ");
        }
    }
    buf.append("\n\n");

    buf.append("\tDefaultValue = ");
    pref->ResetValueIterator();
    const char *value = pref->GetNextValue();
    while (value != NULL)
    {
        buf.append(value);
        value = pref->GetNextValue();
        if (value != NULL)
            buf.append(", ");
    }
    buf.append("\n");

    if (playNowOptionsVersion > 0)
        WriteAssignment(buf, "\tFitThresholds", pref->GetFitThresholdList());
    buf.append("}\n");
}

/**
  \brief Returns the size of the buffer WriteToBuffer needs for the options (with the
         terminating 0).
*/
// 0x832C6B58
unsigned int PlayNowOptionsSerializer::GetWriteToBufferSize(PlayNowOptions *options)
{
    PlayNowParserBuffer str;
    WriteToBuffer(options, str);
    return str.length() + 1;
}

/**
  \brief Writes the options as text into buffer.
  \return  false when the options cannot be written or buffer is too small (asserts).
*/
// 0x832C6BE8
bool PlayNowOptionsSerializer::WriteToBuffer(char *buffer, unsigned int bufferSize, PlayNowOptions *options)
{
    PlayNowParserBuffer str;
    if (!WriteToBuffer(options, str))
        return false;

    if (str.length() < bufferSize)
    {
        strcpy(buffer, str.c_str());
    }
    else
    {
        FESL_ASSERT(false && "provided buffer is too small to hold PlayNowOptions...");
        return false;
    }
    return true;
}

/// Writes the options as text: the general settings (the ones the session type does not use inside a
/// comment), then the filters and the preferences; false (after an assert) for an unknown session type.
// 0x832C6D28
bool PlayNowOptionsSerializer::WriteToBuffer(PlayNowOptions *options, plasma_eastl::fixed_string<char,4096,1> &str)
{
    unsigned int playNowOptionsVersion = options->GetVersion();
    WriteAssignment(str, "PlayNowOptionsVersion", playNowOptionsVersion);

    // The session type decides which of the settings below apply.
    PlayNowOptions::SessionType sessionType = options->GetSessionType();
    switch (sessionType)
    {
        case PlayNowOptions::SESSION_TYPE_ASSIGN_HOST:
            WriteAssignment(str, "SessionType", "AssignHost");
            break;
        case PlayNowOptions::SESSION_TYPE_RESET_SERVER:
            WriteAssignment(str, "SessionType", "ResetServer");
            break;
        case PlayNowOptions::SESSION_TYPE_LIST_SERVERS:
            WriteAssignment(str, "SessionType", "ListServers");
            break;
        case PlayNowOptions::SESSION_TYPE_FIND_SERVER:
            WriteAssignment(str, "SessionType", "FindServer");
            break;
        default:
            FESL_ASSERT(false && "Unknown session type");
            return false;
    }

    // The game protocol version a game must have to be matched.
    WriteAssignment(str, "GameProtocolVersion", options->GetGameProtocolVersion());

    // How much the Play Now service logs about the matching: off, or high, med or low detail. An
    // unknown value is a programming error: it asserts and nothing more is written (the text is
    // then incomplete, and the caller gets false).
    switch (options->GetDebugThreshold())
    {
        case PlayNowOptions::DEBUG_THRESHOLD_OFF:
            WriteAssignment(str, "DebugThreshold", "off");
            break;
        case PlayNowOptions::DEBUG_THRESHOLD_HIGH:
            WriteAssignment(str, "DebugThreshold", "high");
            break;
        case PlayNowOptions::DEBUG_THRESHOLD_MED:
            WriteAssignment(str, "DebugThreshold", "med");
            break;
        case PlayNowOptions::DEBUG_THRESHOLD_LOW:
            WriteAssignment(str, "DebugThreshold", "low");
            break;
        // Any other value is invalid.
        default:
            FESL_ASSERT(false && "Unknown DebugThreshold...");
            return false;
    }

    // The settings another session type does not use are written inside a comment.
    if (sessionType != PlayNowOptions::SESSION_TYPE_LIST_SERVERS)
        str.append("\n/* //ListServer_* is only valid for ListServers sessionType...\n");
    WriteAssignment(str, "ListServers_CountServersAvailableForReset", options->GetCountServersAvailableForReset());
    WriteAssignment(str, "ListServers_MaxCount", options->GetListServersMaxCount());
    if (sessionType != PlayNowOptions::SESSION_TYPE_LIST_SERVERS)
        str.append("*/\n\n");

    bool hostSetupRequired = sessionType == PlayNowOptions::SESSION_TYPE_RESET_SERVER || sessionType == PlayNowOptions::SESSION_TYPE_ASSIGN_HOST;
    if (!hostSetupRequired)
        str.append("\n/* //HostSetupTimeoutSeconds is only valid for ResetServer or AssignHost session Types...\n");
    WriteAssignment(str, "HostSetupTimeoutSeconds", options->GetHostSetupTimeout());
    if (!hostSetupRequired)
        str.append("*/\n\n");

    if (options->GetPoolPlayerTimeout() == PlayNowOptions::NO_POOL_TIMEOUT)
        WriteAssignment(str, "PoolPlayer_TimeoutSeconds", "NO_POOL_TIMEOUT");
    else
        WriteAssignment(str, "PoolPlayer_TimeoutSeconds", options->GetPoolPlayerTimeout());
    WriteAssignment(str, "PoolPlayer_MaxPlayers", options->GetPoolMaxPlayers());
    WriteAssignment(str, "PoolPlayer_PlayerCountThresholds", options->GetPoolPlayerCountThresholdList());
    if (playNowOptionsVersion == 0)
        WriteAssignment(str, "PoolPlayer_PlayerFitThresholds", options->GetPoolPlayerFitThresholdList());

    options->ResetFilterIterator();
    PlayNowFilter *filter = options->GetNextFilter();
    while (filter != NULL)
    {
        WriteFilter(str, filter);
        filter = options->GetNextFilter();
    }

    options->ResetIntegerPreferenceIterator();
    PlayNowIntegerPreference *intPref = options->GetNextIntegerPreference();
    while (intPref != NULL)
    {
        WriteIntegerPreference(str, intPref, playNowOptionsVersion);
        intPref = options->GetNextIntegerPreference();
    }

    options->ResetStringPreferenceIterator();
    PlayNowStringPreference *strPref = options->GetNextStringPreference();
    while (strPref != NULL)
    {
        WriteStringPreference(str, strPref, playNowOptionsVersion);
        strPref = options->GetNextStringPreference();
    }

    return true;
}

} // namespace Fesl
