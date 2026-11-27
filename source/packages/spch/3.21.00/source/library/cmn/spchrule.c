// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH rules: asking the game's rule callback about an event's rules, telling it the rules a played sentence
/// sets, and testing a sentence's rules against the answers.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; names and
/// source order from the Skate 2 PDB and the Skate It DWARF, spch 3.21.00).

#include "Spchlib.h"

/// Bytes of an event's rule entry (iSPCH_GetRuleDataAddr): the rule ID, the event parameter it takes (0 for
/// none) and the rule's type (reconstructed names).
enum
{
    kRuleEntry_ID = 0,
    kRuleEntry_ParmIndex = 1,
    kRuleEntry_Type = 2,
    kRuleEntry_Bytes = 3
};

/// Most bytes of a sentence's rule bits (one bit per rule): 32 rules.
#define SPCH_MAX_RULE_BYTES 4

/**
  \brief Whether a sentence uses an event parameter: a phrase plays from the bank it selects, or a phrase's filter
         tests it.
  \return  1 if it does, else 0.
*/
// 0x831B8328
static int iSPCH_SentenceUsesParm(VoxSentence *sentence, int parm)
{
    int used = 0;
    int numPhrases = VoxSentence_GetNumPhrases(sentence);
    int phraseNum;

    for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
    {
        VoxPhrase *phrase = (VoxPhrase *)iSPCH_GetOffset8((unsigned char *)sentence, (unsigned char *)(sentence + 1),
                                                          phraseNum);
        int filterNum;

        if (phrase->bankIDIndex == parm)
        {
            return 1;
        }

        for (filterNum = 0; filterNum < phrase->numFilters; filterNum++)
        {
            if (iSPCH_GetPhraseParmInfo(phrase, filterNum)->eventParmIndex == parm)
            {
                used = 1;
                break;
            }
        }
    }

    return used;
}

/**
  \brief The ID of one of an event's rules.
*/
// 0x831B83C0
int iSPCH_GetRuleID(VoxEvent *event, int ruleIndex)
{
    return iSPCH_GetRuleDataAddr(event)[ruleIndex * kRuleEntry_Bytes + kRuleEntry_ID];
}

/**
  \brief Tells the game's set-rule callback the rules a chosen sentence sets: each rule of type 0 or 3 whose event
         parameter the sentence uses, with that parameter's value.
*/
// 0x831B83E8
void iSPCH_RuleSet(EventSpec *eventSpec, VoxEvent *event, int sentenceNum, unsigned int *parms)
{
    unsigned int datID;

    if (gCallbacks.setRule)
    {
        unsigned char *ruleData;
        VoxSentence *sentence;
        int numRules;
        int ruleNum;

        iSPCH_GetDatID(eventSpec, &datID);
        ruleData = iSPCH_GetRuleDataAddr(event);
        sentence = (VoxSentence *)iSPCH_GetOffset16((unsigned char *)event, (unsigned short *)(event + 1),
                                                    sentenceNum);
        numRules = VoxEvent_GetNumRules(event);

        for (ruleNum = 0; ruleNum < numRules; ruleNum++)
        {
            unsigned char *rule = ruleData + ruleNum * kRuleEntry_Bytes;
            int ruleType = rule[kRuleEntry_Type];
            int ruleID = rule[kRuleEntry_ID];
            int parmIndex = rule[kRuleEntry_ParmIndex];

            // Only these rule types are set by the sentences that play (the meaning of the values is unknown).
            if (ruleType == 0 || ruleType == 3)
            {
                if (iSPCH_SentenceUsesParm(sentence, parmIndex))
                {
                    gCallbacks.setRule(eventSpec, ruleID, parms[parmIndex], datID);
                }
            }
        }
    }
}

/**
  \brief Asks the game's test-rule callback about each of an event's rules, first those on an event parameter
         (with its value), then those without (with 0). Rule n is bit 31 - n.
  \param userSettingsMask  Receives the rules the game leaves open (no callback, or a negative answer).
  \return                  The rules the game holds true (a positive answer).
*/
// 0x831B8538
unsigned int iSPCH_GetRuleSettings(EventSpec *eventSpec, VoxEvent *event, unsigned int *parms,
                                   unsigned int *userSettingsMask)
{
    unsigned int eventSettings = 0;
    unsigned int userMask = 0;
    unsigned int datID;
    unsigned char *ruleData;
    unsigned char *rule;
    int numRules;
    int ruleNum;

    iSPCH_GetDatID(eventSpec, &datID);
    numRules = VoxEvent_GetNumRules(event);
    ruleData = iSPCH_GetRuleDataAddr(event);

    for (ruleNum = 0, rule = ruleData; ruleNum < numRules; ruleNum++, rule += kRuleEntry_Bytes)
    {
        int ruleID = rule[kRuleEntry_ID];
        int parmIndex = rule[kRuleEntry_ParmIndex];
        unsigned int setting = 0;

        if (parmIndex)
        {
            unsigned int ruleBit = 1 << (31 - ruleNum);
            unsigned int parm = parms[parmIndex];

            if (gCallbacks.testRule)
            {
                int result = gCallbacks.testRule(eventSpec, ruleID, parm, datID);

                // Positive: the rule holds; negative: the game leaves it open.
                if (result != 0)
                {
                    if (result > 0)
                    {
                        setting = ruleBit;
                    }
                    else
                    {
                        userMask |= ruleBit;
                    }
                }
            }
            else
            {
                userMask |= ruleBit;
            }

            eventSettings |= setting;
        }
    }

    for (ruleNum = 0, rule = ruleData; ruleNum < numRules; ruleNum++, rule += kRuleEntry_Bytes)
    {
        int ruleID = rule[kRuleEntry_ID];
        int parmIndex = rule[kRuleEntry_ParmIndex];
        unsigned int setting = 0;

        if (!parmIndex)
        {
            unsigned int ruleBit = 1 << (31 - ruleNum);

            if (gCallbacks.testRule)
            {
                int result = gCallbacks.testRule(eventSpec, ruleID, 0, datID);

                if (result != 0)
                {
                    if (result > 0)
                    {
                        setting = ruleBit;
                    }
                    else
                    {
                        userMask |= ruleBit;
                    }
                }
            }
            else
            {
                userMask |= ruleBit;
            }

            eventSettings |= setting;
        }
    }

    *userSettingsMask = userMask;
    return eventSettings;
}

/**
  \brief A sentence's rule bits (rule n is bit 31 - n): the values its rules require, and which rules it tests.
         Both are arrays of (numRules + 7) / 8 bytes per sentence, the second after the first's for all sentences.
*/
// 0x831B8698
static void iSPCH_GetSentenceRuleSettings(VoxEvent *event, int sentenceNum, unsigned int *ruleValues,
                                          unsigned int *ruleMask)
{
    int bytesPerRule;
    unsigned char *values;
    unsigned char *mask;

    *ruleValues = 0;
    *ruleMask = 0;
    bytesPerRule = (event->numRules + 7) / 8;
    values = iSPCH_GetSentenceRulesAddr(event) + sentenceNum * bytesPerRule;
    mask = values + event->numSentences * bytesPerRule;

    if (bytesPerRule > SPCH_MAX_RULE_BYTES)
    {
        SPCHDBG_abortmessage("iSPCH_GetSentenceRuleSettings - bytesPerRule > 4 not allowed.  Rule ignored.");
    }
    else
    {
        int byteNum;

        // The bytes are high byte first.
        for (byteNum = 0; byteNum < bytesPerRule; byteNum++)
        {
            *ruleValues += values[byteNum] << ((SPCH_MAX_RULE_BYTES - 1 - byteNum) * 8);
            *ruleMask += mask[byteNum] << ((SPCH_MAX_RULE_BYTES - 1 - byteNum) * 8);
        }
    }
}

/**
  \brief Whether a sentence's rules pass: every rule it tests that the game answered has the value it requires.
  \param eventSettings     The rules the game holds true (iSPCH_GetRuleSettings).
  \param userSettingsMask  The rules the game left open, which pass either way.
  \return                  1 if they pass, else 0.
*/
// 0x831B8758
int iSPCH_CheckSentenceRules(VoxEvent *event, int sentenceNum, unsigned int eventSettings,
                             unsigned int userSettingsMask)
{
    unsigned int ruleValues;
    unsigned int ruleMask;
    unsigned int testMask;

    iSPCH_GetSentenceRuleSettings(event, sentenceNum, &ruleValues, &ruleMask);
    testMask = ruleMask & ~userSettingsMask;
    return (eventSettings & testMask) == (ruleValues & testMask);
}
