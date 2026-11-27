// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH sentence choice: orders an event's sentences by weight, tests them (frequency, context, rules, exact
/// parameter match, short rule), picks a sample for each phrase from the banks (match parameters, sample repeat,
/// cycle bits, length filter), keeps the choice per channel and turns it into sample requests.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; function and
/// parameter names from the Skate 2 PDB and the Skate It DWARF, spch 3.21.00; the static functions are in the
/// binary in this order, those never called being emitted anyway; local names are reconstructions where neither
/// game has them).

#include <stdio.h>

#include "Spchlib.h"

/// Phrases of a sentence and sentences of an event (reconstructed names).
#define SPCH_MAX_PHRASES 12
#define SPCH_MAX_SENTENCES 255

/// PhraseParmInfo::eventParmIndex values other than an event parameter (reconstructed names).
#define PHRASEPARM_POST_MATCHPARM 0xFE  ///< The filter posts the chosen sample's parameter to a match parameter.
#define PHRASEPARM_TEST_MATCHPARM 0xFF  ///< The filter tests the sample's parameter against a match parameter.

/// PhraseParmInfo::matchParmIndex: none, or (bit 7) a sentence match parameter in the sentence's match parameter
/// IO, else a global match parameter of the event database (reconstructed names).
#define PHRASEPARM_NO_MATCHPARM 0xFF
#define PHRASEPARM_SENTENCE_MATCHPARM 0x80

/// Channel filter settings (gFilterSetting, SPCH_SetFilter; reconstructed names).
enum
{
    kSPCH_Filter_None = 0,
    kSPCH_Filter_Length = 1,    ///< Events with the filter length flag only play sentences up to their filter length.
    kSPCH_Filter_Short = 2      ///< Sentences with a short rule play by it.
};

/// Parameter type a context rule tests (the only one the library takes).
#define SPCH_CONTEXT_PARMTYPE_FLAGS 4

/// The sentence chosen for a channel and the sample of each of its phrases, kept until it is played.
struct EventChoice
{
    VoxEvent *event;
    VoxSentence *sentence;
    unsigned char sentenceNum;
    unsigned char validChoice;
    unsigned char numPhrases;
    unsigned char pad1;
    unsigned int *memParms;
    PhraseChoice phrases[SPCH_MAX_PHRASES];
};

/// The bank of a phrase being chosen and its valid samples (a run of SentencePickInfo::validSamples).
struct PhrasePickInfo
{
    int bankHandle;
    unsigned int subBankIndex;
    short bankIndex;
    unsigned char pickStart;
    unsigned char numPicks;
    unsigned char pickedIndex;
    unsigned char done;
    unsigned char pad1;
    unsigned char pad2;
};

/// The phrases of a sentence being chosen and the valid samples of all of them.
struct SentencePickInfo
{
    PhrasePickInfo phraseInfo[SPCH_MAX_PHRASES];
    unsigned char numPhrases;
    unsigned char pickIndex;
    unsigned char validSamples[255];
};

/// Multipliers of the weight exponent (bits 5-7 of an encoded weight).
static int multiple[8] = { 1, 4, 16, 64, 256, 1024, 4096, 16384 };

/// The choice per channel.
static EventChoice gEventChoice[SPCH_MAX_CHANNELS];

/// Which samples were tested and why they failed, for the event log (written in parts of up to 240 characters).
char *gChooseErrP;
char gChooseErrs[256];

/**
  \brief The project and dat IDs of an event database.
*/
// 0x831B50E0
void SPCH_GetEventDatInfo(char *eventData, int *projID, int *datID)
{
    *projID = ((VoxData *)eventData)->projectID;
    *datID = ((VoxData *)eventData)->datID;
}

/**
  \brief Posts a chosen sample's parameters to the sentence match parameters its phrase's filters post to.
  \param sampleParms  The sample's parameters (one per filter).
*/
// 0x831B50F8
static void iSPCH_PostMatchParmValue(VoxSentence *sentence, VoxPhrase *phrase, unsigned char *sampleParms)
{
    int filterIndex = 0;
    int numFilters = phrase->numFilters;
    int *matchParmIO = VoxSentence_GetMatchParmIO(sentence);

    for (; filterIndex < numFilters; filterIndex++)
    {
        PhraseParmInfo *parmInfo = iSPCH_GetPhraseParmInfo(phrase, filterIndex);

        if (parmInfo->eventParmIndex == PHRASEPARM_POST_MATCHPARM)
        {
            int matchParmIndex = parmInfo->matchParmIndex;

            if (matchParmIndex & PHRASEPARM_SENTENCE_MATCHPARM)
            {
                matchParmIO[matchParmIndex & 0x7F] |= 1 << sampleParms[filterIndex];
            }
        }
    }
}

/**
  \brief Whether a phrase has a filter that posts a match parameter.
*/
// 0x831B5188
static int iSPCH_HasMatchParmToPost(VoxPhrase *phrase)
{
    int hasPost = 0;
    int filterIndex;

    for (filterIndex = 0; filterIndex < phrase->numFilters; filterIndex++)
    {
        if (iSPCH_GetPhraseParmInfo(phrase, filterIndex)->eventParmIndex == PHRASEPARM_POST_MATCHPARM)
        {
            hasPost = 1;
            break;
        }
    }

    return hasPost;
}

/**
  \brief Tests a sample's parameters against a phrase's filters: each must be one of the filter's match values,
         and match the event parameter or match parameter the filter names. Failures are noted in gChooseErrs.
  \param parms        The event's parameters (parms[0] is the EventSpec).
  \param sampleParms  The sample's parameters (one per filter).
  \return             1 if the sample matches, else 0.
*/
// 0x831B51D0
static int iSPCH_MatchSample(VoxSentence *sentence, VoxPhrase *phrase, unsigned int *parms, unsigned char *sampleParms)
{
    int match = 1;
    int numFilters = phrase->numFilters;
    int filterIndex;

    for (filterIndex = 0; filterIndex < numFilters; filterIndex++)
    {
        PhraseParmInfo *parmInfo = iSPCH_GetPhraseParmInfo(phrase, filterIndex);
        unsigned int sampleValue = sampleParms[filterIndex];
        unsigned int valueBit;
        int eventParmIndex;

        match = 0;

        if (sampleValue > 31)
        {
            SPCHDBG_abortmessage("iSPCH_MatchSample error. bankID: %d\n", phrase->bankID);
            return match;
        }

        valueBit = 1 << sampleValue;

        if (!(parmInfo->matchValues & valueBit))
        {
            gChooseErrP += sprintf(gChooseErrP, "BV,");
            return match;
        }

        eventParmIndex = parmInfo->eventParmIndex;

        // Event parameter 0 is the event spec itself: no filter.
        if (eventParmIndex != 0 && eventParmIndex != PHRASEPARM_POST_MATCHPARM)
        {
            if (eventParmIndex == PHRASEPARM_TEST_MATCHPARM)
            {
                int matchParmIndex = parmInfo->matchParmIndex;

                if (matchParmIndex & PHRASEPARM_SENTENCE_MATCHPARM)
                {
                    if (!(VoxSentence_GetMatchParmIO(sentence)[matchParmIndex & 0x7F] & valueBit))
                    {
                        gChooseErrP += sprintf(gChooseErrP, "FL,");
                        return match;
                    }
                }
                else
                {
                    EventSpec eventSpec = *(EventSpec *)parms;
                    unsigned char *globalMatchParmArray;

                    if (!iSPCH_GetGlobalMatchParmsArray(&eventSpec, &globalMatchParmArray))
                    {
                        return match;
                    }

                    if (sampleParms[filterIndex] != globalMatchParmArray[matchParmIndex])
                    {
                        gChooseErrP += sprintf(gChooseErrP, "FG,");
                        return match;
                    }
                }
            }
            else if (!(parms[eventParmIndex] & valueBit))
            {
                gChooseErrP += sprintf(gChooseErrP, "NM,");
                return match;
            }
        }

        match = 1;
    }

    return match;
}

/**
  \brief Finds the bank a phrase plays from: a single bank by ID, a multi bank by ID and the sub bank ID in an
         event parameter, or an array bank by ID with the sub bank index in an event parameter.
  \param phrasePick  Gets the bank's handle, index and sub bank index (-1 where none).
  \return            1 if the bank was found, else 0 (the event log says why).
*/
// 0x831B53E8
static int iSPCH_GetPhraseBank(VoxPhrase *phrase, unsigned int *parms, PhrasePickInfo *phrasePick)
{
    char message[96];
    int bankHandle = -1;
    unsigned short bankID = phrase->bankID;
    int parmIndex = phrase->bankIDIndex;
    short bankIndex;

    phrasePick->bankHandle = -1;
    phrasePick->subBankIndex = (unsigned int)-1;
    phrasePick->bankIndex = -1;

    switch (phrase->bankType)
    {
    case kBankType_Single:
        phrasePick->bankIndex = iSPCH_FindBank(bankID, bankHandle);
        phrasePick->bankHandle = bankHandle;

        if (phrasePick->bankIndex < 0)
        {
            sprintf(message, "bank not found.  bankID = %d", bankID);
            SPCHLOG_SaveMessage(message);
        }
        break;

    case kBankType_Multi:
    {
        unsigned int subBankID = parms[parmIndex];

        phrasePick->bankIndex = iSPCH_FindSubBank(bankID, subBankID, bankHandle);
        phrasePick->bankHandle = bankHandle;

        if (phrasePick->bankIndex < 0)
        {
            sprintf(message, "bankID %d, subbank ID %d not found. parmIndex=%d", bankID, subBankID, parmIndex);
            SPCHLOG_SaveMessage(message);
        }
        break;
    }

    case kBankType_Array:
        bankIndex = iSPCH_FindBank(bankID, bankHandle);

        if (iSPCH_TestSubBankBounds(bankIndex, parms[parmIndex]))
        {
            phrasePick->subBankIndex = parms[parmIndex];
        }
        else
        {
            bankHandle = -1;
            sprintf(message, "failed to find sub bank. bankID %d, subbank %d parmIndex=%d", bankID, parms[parmIndex],
                    parmIndex);
            SPCHLOG_SaveMessage(message);
        }

        phrasePick->bankHandle = bankHandle;
        phrasePick->bankIndex = bankIndex;

        if (bankIndex < 0)
        {
            sprintf(message, "array bank not found. bankID = %d", bankID);
            SPCHLOG_SaveMessage(message);
        }
        break;

    default:
        return 0;
    }

    return phrasePick->bankHandle >= 0;
}

/**
  \brief Clears a sample's cycle bit (the sample was played).
*/
// 0x831B5578
static void iSPCH_ClearCycleBit(VOXBANKHDR *bank, int sampleIndex)
{
    unsigned char *cycleBits = BANKHDR_GetCycleBitsAddr(bank);

    cycleBits[1 + sampleIndex / 8] &= ~(1 << (sampleIndex % 8));
}

/**
  \brief A bit of a bit array (non-zero if set).
*/
// 0x831B55D8
static int iSPCH_TestBit(unsigned char *bits, int bit)
{
    return bits[bit / 8] & (unsigned char)(1 << (bit % 8));
}

/**
  \brief Whether an array bank's sub bank (the phrase's) has a sample (array bank bits: numSamples per sub bank).
*/
// 0x831B5608
static int iSPCH_CheckTemplateSample(PhrasePickInfo *phraseInfo, VOXBANKHDR *bank, int sampleIndex)
{
    if (bank->numSubBanks <= phraseInfo->subBankIndex)
    {
        SPCHDBG_abortmessage("iSPCH_CheckTemplateSample - subBankIndex out of bounds. bankID: %d", bank->type);
        return 0;
    }

    return iSPCH_TestBit(BANKHDR_GetArrayBankBitsAddr(bank), bank->numSamples * phraseInfo->subBankIndex + sampleIndex);
}

/**
  \brief Whether a sample may play: it is in the phrase's sub bank of an array bank, and its cycle bit is set in
         a bank with cycle bits. Failures are noted in gChooseErrs.
*/
// 0x831B56A8
static int iSPCH_SampleExists(PhrasePickInfo *phraseInfo, VOXBANKHDR *bank, int sampleIndex)
{
    int exists = 1;

    if (sampleIndex > bank->numSamples)
    {
        exists = 0;
        SPCHDBG_abortmessage("iSPCH_SampleExists - sampleIndex out of bounds.");
    }
    else
    {
        if (phraseInfo->subBankIndex != (unsigned int)-1)
        {
            exists = iSPCH_CheckTemplateSample(phraseInfo, bank, sampleIndex);

            if (!exists)
            {
                gChooseErrP += sprintf(gChooseErrP, "AS,");
            }
        }

        if (exists && (bank->parmFlags & BANKHDR_CYCLEBITS_FLAG))
        {
            exists = iSPCH_TestBit(BANKHDR_GetCycleBitsAddr(bank) + 1, sampleIndex);

            if (!exists)
            {
                gChooseErrP += sprintf(gChooseErrP, "CY,");
            }
        }
    }

    return exists;
}

/**
  \brief Adds a sample to the sentence's valid samples.
  \return  1, or 0 when they are full.
*/
// 0x831B5830
static int iSPCH_AddSampleToValidPicks(SentencePickInfo *info, int sampleIndex)
{
    int added = 0;

    if (info->pickIndex < 255)
    {
        info->validSamples[info->pickIndex] = (unsigned char)sampleIndex;
        info->pickIndex++;
        added = 1;
    }
    else
    {
        SPCHDBG_abortmessage("iSPCH_AddSampleToValidPicks - ran out of pick space\n");
    }

    return added;
}

/**
  \brief Whether a bank can have samples for the event: for each of its parameters tested against an event
         parameter, the bank's valid parameter mask must share a bit with the event parameter.
*/
// 0x831B58A8
static int iSPCH_BankHasValidSamples(VoxPhrase *phrase, VOXBANKHDR *bank, unsigned int *parms)
{
    char maskmsg[128];
    int valid = 1;
    int numParms = BANKHDR_NUMPARMS(bank);
    unsigned int *validParmMask = (unsigned int *)BANKHDR_GetValidParmMask(bank);
    int parmIndex;

    for (parmIndex = 0; parmIndex < numParms; parmIndex++)
    {
        PhraseParmInfo *parmInfo = iSPCH_GetPhraseParmInfo(phrase, parmIndex);
        int eventParmIndex = parmInfo->eventParmIndex;

        if (eventParmIndex != 0 && eventParmIndex != PHRASEPARM_TEST_MATCHPARM &&
            eventParmIndex != PHRASEPARM_POST_MATCHPARM && !(parms[eventParmIndex] & validParmMask[parmIndex]))
        {
            valid = 0;
            sprintf(maskmsg, "bank mask shows no samples match event parm #%d.", eventParmIndex);
            SPCHLOG_SaveMessage(maskmsg);
            break;
        }
    }

    return valid;
}

/**
  \brief Adds the samples of a phrase's bank that match the phrase's filters and may play to the sentence's
         valid samples. Samples in the repeat queue are left out; if that leaves none, the oldest of them is taken.
         Each sample tested is noted in gChooseErrs.
  \return  The number of valid samples added.
*/
// 0x831B5988
static int iSPCH_ChooseSamples(SentencePickInfo *sentenceInfo, VoxSentence *sentence, PhrasePickInfo *phraseInfo,
                               VoxPhrase *phrase, unsigned int *parms)
{
    int postMatchParm = iSPCH_HasMatchParmToPost(phrase);
    int numValid = 0;
    int oldestTime = 0;
    int oldestSample = -1;
    VOXBANKHDR *bank = gVoxBanks[phraseInfo->bankIndex].voxHdr;
    int numSamples = bank->numSamples;

    if (iSPCH_BankHasValidSamples(phrase, bank, parms))
    {
        // The sample entries follow the header: two bytes and a byte per parameter each.
        unsigned char *sampleParms = (unsigned char *)(bank + 1) + 2;
        int sampleBytes = BANKHDR_NUMPARMS(bank) + 2;
        int sampleIndex;

        for (sampleIndex = 0; sampleIndex < numSamples; sampleIndex++)
        {
            int sampleTime;

            if (gChooseErrP + phrase->numFilters * 3 + 16 >= gChooseErrs + sizeof(gChooseErrs))
            {
                SPCHLOG_SaveMessage(gChooseErrs);
                gChooseErrP = gChooseErrs;
            }

            gChooseErrP += sprintf(gChooseErrP, " %d=", sampleIndex);

            if (iSPCH_MatchSample(sentence, phrase, parms, sampleParms) &&
                iSPCH_SampleExists(phraseInfo, bank, sampleIndex))
            {
                sampleTime = iSPCHBank_GetSampleTimeInQueue(bank, sampleIndex);

                if (sampleTime <= 0)
                {
                    gChooseErrP += sprintf(gChooseErrP, "OK,");

                    if (iSPCH_AddSampleToValidPicks(sentenceInfo, sampleIndex))
                    {
                        numValid++;
                    }

                    if (postMatchParm)
                    {
                        iSPCH_PostMatchParmValue(sentence, phrase, sampleParms);
                    }
                }
                else if (sampleTime > oldestTime)
                {
                    oldestTime = sampleTime;
                    oldestSample = sampleIndex;
                }
            }

            sampleParms += sampleBytes;

            // Drop the last comma; five samples a line.
            if (gChooseErrP[-1] == ',')
            {
                *--gChooseErrP = 0;

                if (sampleIndex != 0 && sampleIndex % 5 == 0)
                {
                    gChooseErrP += sprintf(gChooseErrP, "\n");
                }

                if (gChooseErrP - gChooseErrs > 240)
                {
                    SPCHLOG_SaveMessage(gChooseErrs);
                    gChooseErrP = gChooseErrs;
                }
            }
        }

        if (numValid == 0 && oldestSample != -1)
        {
            if (iSPCH_AddSampleToValidPicks(sentenceInfo, oldestSample))
            {
                numValid = 1;
            }

            if (postMatchParm)
            {
                iSPCH_PostMatchParmValue(sentence, phrase, (unsigned char *)(bank + 1) + 2 + oldestSample * sampleBytes);
            }
        }
    }

    return numValid;
}

/**
  \brief Converts a sample data size to a time (bytes * 100 / gDataRate).
*/
// 0x831B5C50
static int iSPCH_ConvertTime(int numBytes)
{
    int time = 0;

    if (!gDataRate)
    {
        SPCHDBG_abortmessage("ConvertTime - sample data rate not initialized.");
    }
    else
    {
        time = numBytes * 100 / gDataRate;
    }

    return time;
}

/**
  \brief The play time of a sentence's chosen samples (iSPCH_ConvertTime units).
*/
// 0x831B5CC8
static int iSPCH_SentenceLength(VoxSentence *sentence, SentencePickInfo *sentenceInfo)
{
    unsigned int sampleBytes;
    unsigned int sampleOffset;
    int totalBytes = 0;
    int numPhrases = VoxSentence_GetNumPhrases(sentence);
    int phraseNum;

    for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
    {
        PhrasePickInfo *phraseInfo = &sentenceInfo->phraseInfo[phraseNum];

        if (iSPCH_GetSampleSizeData(gVoxBanks[phraseInfo->bankIndex].voxHdr,
                                    sentenceInfo->validSamples[phraseInfo->pickedIndex], &sampleOffset, &sampleBytes))
        {
            totalBytes += sampleBytes;
        }
    }

    return iSPCH_ConvertTime(totalBytes);
}

/**
  \brief Decodes a weight: bits 0-4 times 4 to the power of bits 5-7.
*/
// 0x831B5D98
unsigned int iSPCH_DecodeWeight(unsigned char weight)
{
    return multiple[weight >> 5] * (weight & 0x1F);
}

/**
  \brief A sentence's weight.
*/
// 0x831B5DB8
inline unsigned int VOXSENTENCE_GetWeight(VoxSentence *sentence)
{
    return iSPCH_DecodeWeight(sentence->expWeight);
}

/**
  \brief Orders an event's sentences at random by weight (a sentence with twice the weight comes earlier twice as
         often); sentences of weight 0 come last.
  \param sentenceOrder  Gets the sentence numbers.
*/
// 0x831B5DD8
static void iSPCH_OrderSentences(VoxEvent *event, unsigned char *sentenceOrder)
{
    unsigned int weight[SPCH_MAX_SENTENCES];
    unsigned short *sentenceOffsets = (unsigned short *)(event + 1);
    int numSentences = event->numSentences;
    int totalWeight = 0;
    int numOrdered = 0;
    int sentenceNum;

    if (numSentences > SPCH_MAX_SENTENCES)
    {
        SPCHDBG_abortmessage("iSPCH_OrderSentences - too many sentences in event.\n");
        numSentences = SPCH_MAX_SENTENCES;
    }

    for (sentenceNum = 0; sentenceNum < numSentences; sentenceNum++)
    {
        VoxSentence *sentence = (VoxSentence *)iSPCH_GetOffset16((unsigned char *)event, sentenceOffsets, sentenceNum);

        weight[sentenceNum] = VOXSENTENCE_GetWeight(sentence);
        totalWeight += VOXSENTENCE_GetWeight(sentence);
    }

    while (totalWeight > 0)
    {
        int pick = iSPCH_Rand(totalWeight, -1);

        for (sentenceNum = 0; sentenceNum < numSentences; sentenceNum++)
        {
            pick -= weight[sentenceNum];

            if (pick < 0)
            {
                break;
            }
        }

        sentenceOrder[numOrdered++] = (unsigned char)sentenceNum;
        totalWeight -= weight[sentenceNum];
        weight[sentenceNum] = 0;
    }

    for (sentenceNum = 0; sentenceNum < numSentences; sentenceNum++)
    {
        VoxSentence *sentence = (VoxSentence *)iSPCH_GetOffset16((unsigned char *)event, sentenceOffsets, sentenceNum);

        if (VOXSENTENCE_GetWeight(sentence) == 0)
        {
            sentenceOrder[numOrdered++] = (unsigned char)sentenceNum;
        }
    }
}

/**
  \brief Whether an event may repeat on a channel (always, in this version).
*/
// 0x831B5F40
static int iSPCH_RepeatEvent(VoxEvent *event, unsigned int channel)
{
    return 1;
}

/**
  \brief Whether a sentence passes its short rule for the channel's filter setting: IfTrue sentences play only with
         the short filter, IfFalse ones only without it.
*/
// 0x831B5F48
static int iSPCH_ShortRuleStatus(VoxSentence *sentence, int filterSetting)
{
    int status = 0;
    RuleStatus shortRule = VoxSentence_GetShortRule(sentence);

    if (shortRule == kRuleState_IfTrue)
    {
        if (filterSetting == kSPCH_Filter_Short)
        {
            status = 1;
        }
    }
    else if (shortRule == kRuleState_IfFalse)
    {
        if (filterSetting != kSPCH_Filter_Short)
        {
            status = 1;
        }
    }
    else if (shortRule == kRuleState_Ignore)
    {
        status = 1;
    }

    return status;
}

/**
  \brief Clears a sentence's match parameter IO.
*/
// 0x831B5F90
static void iSPCH_InitMatchParmIO(VoxSentence *sentence)
{
    int *matchParmIO = VoxSentence_GetMatchParmIO(sentence);
    int matchParm;

    for (matchParm = 0; matchParm < sentence->numMatchParms; matchParm++)
    {
        matchParmIO[matchParm] = 0;
    }
}

/**
  \brief Whether the sentence match parameters a phrase tests have been posted by another phrase.
*/
// 0x831B5FF0
static int iSPCH_MatchParmInputsSet(VoxSentence *sentence, VoxPhrase *phrase)
{
    int inputsSet = 1;
    int numFilters = phrase->numFilters;
    int filterIndex;

    for (filterIndex = 0; filterIndex < numFilters; filterIndex++)
    {
        PhraseParmInfo *parmInfo = iSPCH_GetPhraseParmInfo(phrase, filterIndex);

        if (parmInfo->eventParmIndex == PHRASEPARM_TEST_MATCHPARM)
        {
            int matchParmIndex = parmInfo->matchParmIndex;

            if (matchParmIndex != PHRASEPARM_NO_MATCHPARM && (matchParmIndex & PHRASEPARM_SENTENCE_MATCHPARM))
            {
                int *matchParmIO = VoxSentence_GetMatchParmIO(sentence);

                if (matchParmIO && matchParmIO[matchParmIndex & 0x7F] == 0)
                {
                    inputsSet = 0;
                    break;
                }
            }
        }
    }

    return inputsSet;
}

/**
  \brief Tests the chosen samples of a sentence against its sentence match parameters: phrases post their sample's
         parameter, phrases that test one wait until it is posted.
  \return  1 if every test passes, else 0.
*/
// 0x831B6098
static int iSPCH_TestMatchParms(SentencePickInfo *sentenceInfo, VoxSentence *sentence)
{
    int *matchParmIO = VoxSentence_GetMatchParmIO(sentence);
    int numPhrases;
    int phraseNum;
    int allDone;

    iSPCH_InitMatchParmIO(sentence);

    for (phraseNum = 0; phraseNum < SPCH_MAX_PHRASES; phraseNum++)
    {
        sentenceInfo->phraseInfo[phraseNum].done = 0;
    }

    numPhrases = VoxSentence_GetNumPhrases(sentence);

    do
    {
        allDone = 1;

        for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
        {
            PhrasePickInfo *phraseInfo = &sentenceInfo->phraseInfo[phraseNum];

            if (!phraseInfo->done)
            {
                VoxPhrase *phrase;
                unsigned char *sampleParms;
                int numFilters;
                int filterIndex;

                phraseInfo->done = 1;
                phrase = (VoxPhrase *)iSPCH_GetOffset8((unsigned char *)sentence, (unsigned char *)(sentence + 1), phraseNum);
                numFilters = phrase->numFilters;
                sampleParms = iSPCH_GetSampleParmAddr(gVoxBanks[phraseInfo->bankIndex].voxHdr,
                                                      sentenceInfo->validSamples[phraseInfo->pickedIndex]);

                if (!sampleParms)
                {
                    SPCHDBG_abortmessage("iSPCH_TestMatchParms - sampleIndex out of bounds.\n");
                    return 0;
                }

                for (filterIndex = 0; filterIndex < numFilters; filterIndex++)
                {
                    PhraseParmInfo *parmInfo = iSPCH_GetPhraseParmInfo(phrase, filterIndex);
                    int matchParmIndex = parmInfo->matchParmIndex;

                    if (matchParmIndex != PHRASEPARM_NO_MATCHPARM && (matchParmIndex & PHRASEPARM_SENTENCE_MATCHPARM))
                    {
                        int eventParmIndex = parmInfo->eventParmIndex;
                        int matchParm = matchParmIndex & 0x7F;

                        if (eventParmIndex == PHRASEPARM_TEST_MATCHPARM)
                        {
                            if (matchParmIO[matchParm])
                            {
                                if (!((1 << sampleParms[filterIndex]) & matchParmIO[matchParm]))
                                {
                                    return 0;
                                }
                            }
                            else
                            {
                                // Not posted yet: test this phrase again on the next pass.
                                allDone = 0;
                                phraseInfo->done = 0;
                            }
                        }
                        else if (eventParmIndex == PHRASEPARM_POST_MATCHPARM)
                        {
                            matchParmIO[matchParm] = 1 << sampleParms[filterIndex];
                        }
                    }
                }
            }
        }
    } while (!allDone);

    return 1;
}

/**
  \brief Finds the bank and the valid samples of each phrase of a sentence. Phrases that test sentence match
         parameters wait until the phrases that post them are done (at most 200 passes).
  \return  1 if every phrase has valid samples, else 0.
*/
// 0x831B6250
static int iSPCH_SentenceGetChoices(SentencePickInfo *sentenceInfo, VoxSentence *sentence, unsigned int *parms,
                                    int filterSetting)
{
    int passesLeft = 200;
    int numPhrases = VoxSentence_GetNumPhrases(sentence);
    int allSet;

    if (numPhrases > SPCH_MAX_PHRASES)
    {
        SPCHLOG_SaveMessage("Sentence has too many phrases.");
        SPCHDBG_abortmessage("Sentence has too many phrases.\n");
        return 0;
    }

    if (!iSPCH_ShortRuleStatus(sentence, filterSetting))
    {
        SPCHLOG_SaveSentenceBadFilter(sentence, filterSetting);
        SPCHLOG_SaveMessage("Rejected by short rule.");
        return 0;
    }

    iSPCH_InitMatchParmIO(sentence);
    sentenceInfo->numPhrases = (unsigned char)numPhrases;

    while (passesLeft > 0)
    {
        int phraseNum;

        allSet = 1;
        passesLeft--;

        for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
        {
            PhrasePickInfo *phraseInfo = &sentenceInfo->phraseInfo[phraseNum];
            VoxPhrase *phrase = (VoxPhrase *)iSPCH_GetOffset8((unsigned char *)sentence, (unsigned char *)(sentence + 1), phraseNum);

            if (!iSPCH_MatchParmInputsSet(sentence, phrase))
            {
                allSet = 0;
            }
            else if (!phraseInfo->done)
            {
                int numValid;

                phraseInfo->pickStart = sentenceInfo->pickIndex;

                if (!iSPCH_GetPhraseBank(phrase, parms, phraseInfo))
                {
                    return 0;
                }

                gChooseErrP = gChooseErrs;
                gChooseErrP += sprintf(gChooseErrP, "samples tested in phrase %d:\n", phraseNum);
                numValid = iSPCH_ChooseSamples(sentenceInfo, sentence, phraseInfo, phrase, parms);

                if (gChooseErrP[-1] != '\n')
                {
                    gChooseErrP += sprintf(gChooseErrP, "\n");
                }

                if (gChooseErrP > gChooseErrs + 240)
                {
                    SPCHLOG_SaveMessage(gChooseErrs);
                    gChooseErrP = gChooseErrs;
                }

                gChooseErrP += sprintf(gChooseErrP, "%d VALID\n", numValid);
                SPCHLOG_SaveMessage(gChooseErrs);

                if (!numValid)
                {
                    return 0;
                }

                phraseInfo->numPicks = (unsigned char)numValid;
                phraseInfo->done = 1;
            }
        }

        if (allSet)
        {
            break;
        }
    }

    if (passesLeft == 0)
    {
        SPCHDBG_print("iSPCH_SentenceGetChoices - Match Parms inputs not set - had to force exit from while loop.\n");
        return 0;
    }

    return 1;
}

/**
  \brief Shuffles the valid samples of each phrase of a sentence.
*/
// 0x831B6510
static void iSPCH_RandomizeSentencePicks(VoxSentence *sentence, SentencePickInfo *sentenceInfo)
{
    int numPhrases = VoxSentence_GetNumPhrases(sentence);
    int phraseNum;

    for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
    {
        PhrasePickInfo *phraseInfo = &sentenceInfo->phraseInfo[phraseNum];
        unsigned char *picks = &sentenceInfo->validSamples[phraseInfo->pickStart];
        int numLeft;

        for (numLeft = phraseInfo->numPicks; numLeft > 1; numLeft--)
        {
            int swapIndex = iSPCH_Rand(numLeft, -1);
            unsigned char swap = picks[numLeft - 1];

            picks[numLeft - 1] = picks[swapIndex];
            picks[swapIndex] = swap;
        }
    }
}

/**
  \brief Steps to the next combination of the phrases' valid samples (the last phrase counts fastest).
  \return  1 when every combination has been tried, else 0.
*/
// 0x831B65A0
static int iSPCH_IterateChoice(VoxSentence *sentence, SentencePickInfo *sentenceInfo)
{
    int phraseNum = VoxSentence_GetNumPhrases(sentence) - 1;
    int done = 0;
    int lastChoice = 0;

    PhrasePickInfo *phraseInfo = &sentenceInfo->phraseInfo[phraseNum];

    while (!done)
    {
        phraseInfo->pickedIndex++;

        if (phraseInfo->pickedIndex < phraseInfo->pickStart + phraseInfo->numPicks)
        {
            break;
        }

        // This phrase wrapped round: step the one before it.
        phraseInfo->pickedIndex = phraseInfo->pickStart;
        phraseNum--;

        if (phraseNum < 0)
        {
            done = 1;
            lastChoice = 1;
        }

        phraseInfo = &sentenceInfo->phraseInfo[phraseNum];
    }

    return lastChoice;
}

/**
  \brief Tries the combinations of the phrases' valid samples until one passes the length filter and the
         sentence match parameters.
  \param filterLength  The longest sentence allowed (iSPCH_ConvertTime units), or 0.
  \return              1 if a combination passed, else 0.
*/
// 0x831B6630
static int iSPCH_ChooseSentenceIteratively(VoxSentence *sentence, SentencePickInfo *sentenceInfo, int filterLength)
{
    int lastChoice = 0;
    int valid = 0;
    int numPhrases = VoxSentence_GetNumPhrases(sentence);
    int phraseNum;

    for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
    {
        sentenceInfo->phraseInfo[phraseNum].pickedIndex = sentenceInfo->phraseInfo[phraseNum].pickStart;
    }

    while (!valid && !lastChoice)
    {
        valid = 1;

        if ((filterLength && iSPCH_SentenceLength(sentence, sentenceInfo) > filterLength) ||
            (sentence->numMatchParms && !iSPCH_TestMatchParms(sentenceInfo, sentence)))
        {
            valid = 0;
            lastChoice = iSPCH_IterateChoice(sentence, sentenceInfo);
        }
    }

    return valid;
}

/**
  \brief Picks one of a phrase's valid samples at random.
*/
// 0x831B6768
static int iSPCH_PickPhraseSample(PhrasePickInfo *phraseInfo)
{
    phraseInfo->pickedIndex = iSPCH_Rand(phraseInfo->numPicks, phraseInfo->bankIndex) + phraseInfo->pickStart;
    return 1;
}

/**
  \brief Posts the chosen samples' parameters to the global match parameters their phrases' filters post to.
*/
// 0x831B67B8
static void iSPCH_PostGlobalMatchParms(EventSpec *eventSpec, SentencePickInfo *sentenceInfo, VoxSentence *sentence)
{
    unsigned char *globalMatchParmsArray;
    int numPhrases;
    int phraseNum;

    if (!iSPCH_GetGlobalMatchParmsArray(eventSpec, &globalMatchParmsArray))
    {
        SPCHDBG_abortmessage("iSPCH_PostGlobalMatchParms - no global match parms array.\n");
        return;
    }

    numPhrases = VoxSentence_GetNumPhrases(sentence);

    for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
    {
        VoxPhrase *phrase = (VoxPhrase *)iSPCH_GetOffset8((unsigned char *)sentence, (unsigned char *)(sentence + 1), phraseNum);
        PhrasePickInfo *phraseInfo = &sentenceInfo->phraseInfo[phraseNum];
        int filterIndex;

        for (filterIndex = 0; filterIndex < phrase->numFilters; filterIndex++)
        {
            PhraseParmInfo *parmInfo = iSPCH_GetPhraseParmInfo(phrase, filterIndex);

            if (parmInfo->eventParmIndex == PHRASEPARM_POST_MATCHPARM &&
                !(parmInfo->matchParmIndex & PHRASEPARM_SENTENCE_MATCHPARM))
            {
                unsigned char *sampleParms = iSPCH_GetSampleParmAddr(gVoxBanks[phraseInfo->bankIndex].voxHdr,
                                                                     sentenceInfo->validSamples[phraseInfo->pickedIndex]);

                if (sampleParms)
                {
                    globalMatchParmsArray[parmInfo->matchParmIndex] = sampleParms[filterIndex];
                }
            }
        }
    }
}

/**
  \brief Picks a sample for each phrase of a sentence: at random, or with a length filter or sentence match
         parameters, the first passing combination of the shuffled valid samples. Then posts the global match
         parameters.
  \return  1 if a choice was made, else 0.
*/
// 0x831B68C0
static int iSPCH_SentenceMakeChoice(EventSpec *eventSpec, SentencePickInfo *sentenceInfo, VoxSentence *sentence,
                                    int filterSetting, int filterLength)
{
    int valid;

    if (filterLength > 0 || sentence->numMatchParms)
    {
        iSPCH_RandomizeSentencePicks(sentence, sentenceInfo);
        valid = iSPCH_ChooseSentenceIteratively(sentence, sentenceInfo, filterLength);

        if (!valid)
        {
            SPCHLOG_SaveMessage("sentence failed length filter or match parms.");
        }
    }
    else
    {
        int numPhrases = VoxSentence_GetNumPhrases(sentence);
        int phraseNum;

        valid = 1;

        for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
        {
            PhrasePickInfo *phraseInfo = &sentenceInfo->phraseInfo[phraseNum];

            if (phraseInfo->numPicks == 0)
            {
                SPCHDBG_abortmessage("iSPCH_SentenceMakeChoice - numPicks = 0\n");
                return 0;
            }

            iSPCH_PickPhraseSample(phraseInfo);
        }
    }

    iSPCH_PostGlobalMatchParms(eventSpec, sentenceInfo, sentence);
    return valid;
}

/**
  \brief Tells the game (setRule callback) the rule settings of the chosen samples: for each filter of a phrase
         that names a rule, the rule's ID and the bit of the sample's parameter.
*/
// 0x831B6A20
static void iSPCH_ConstantRuleSet(EventSpec *eventSpec, VoxEvent *event, VoxSentence *sentence)
{
    EventDatInfo *datInfo;

    if (gCallbacks.setRule)
    {
        if (!iSPCH_FindEventDatInfo(eventSpec, &datInfo))
        {
            SPCHDBG_abortmessage("iSPCH_ConstantRuleSet - cannot find eventdat.");
        }
        else
        {
            unsigned int channel = datInfo->channel;
            int datID = datInfo->eventDat->datID;
            int numPhrases = VoxSentence_GetNumPhrases(sentence);
            int phraseNum;

            for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
            {
                VoxPhrase *phrase = (VoxPhrase *)iSPCH_GetOffset8((unsigned char *)sentence, (unsigned char *)(sentence + 1), phraseNum);
                int numFilters = phrase->numFilters;
                int filterIndex;

                for (filterIndex = 0; filterIndex < numFilters; filterIndex++)
                {
                    int ruleIndex = iSPCH_GetPhraseParmInfo(phrase, filterIndex)->ruleIndex;

                    if (ruleIndex != 0xFF)
                    {
                        int ruleID = iSPCH_GetRuleID(event, ruleIndex);
                        unsigned char *sampleParms =
                            iSPCH_GetSampleParmAddr(gVoxBanks[gEventChoice[channel].phrases[phraseNum].bankIndex].voxHdr,
                                                    gEventChoice[channel].phrases[phraseNum].sampleIndex);

                        if (sampleParms)
                        {
                            gCallbacks.setRule(eventSpec, ruleID, 1 << sampleParms[filterIndex], datID);
                        }
                    }
                }
            }
        }
    }
}

/**
  \brief Requests the chosen samples of a sentence from the game (request callback), clears their cycle bits
         (with gClearCycle) and adds them to the sample repeat queues.
  \return  The sentence's play time (iSPCH_ConvertTime units), or 0.
*/
// 0x831B6B70
static int iSPCH_MakeSampleRequests(VoxEvent *event, VoxSentence *sentence, EventSpec *eventSpec)
{
    EventDatInfo *datInfo;
    SPCHType_SampleRequestData sampleRequestData;
    unsigned int sampleBytes;
    unsigned int sampleOffset;
    int totalBytes = 0;
    int numPhrases;
    unsigned int channel;
    int datID;
    int phraseNum;

    if (!gCallbacks.request)
    {
        SPCHDBG_abortmessage("iSPCH_MakeSampleRequest - sample request callback not initialized.");
        return 0;
    }

    if (!iSPCH_FindEventDatInfo(eventSpec, &datInfo))
    {
        SPCHDBG_abortmessage("iSPCH_MakeSampleRequests - cannot find eventdat.");
        return 0;
    }

    numPhrases = VoxSentence_GetNumPhrases(sentence);
    channel = datInfo->channel;
    datID = datInfo->eventDat->datID;

    // The bank table may have changed since the choice: find the banks again by handle.
    for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
    {
        PhraseChoice *choice = &gEventChoice[channel].phrases[phraseNum];

        if (gVoxBanks[choice->bankIndex].bankHandle != choice->bankHandle)
        {
            choice->bankIndex = (short)iSPCH_FindBankIndexFromHandle(choice->bankHandle);

            if (choice->bankIndex < 0)
            {
                SPCHDBG_abortmessage("iSPCH_MakeSampleRequest - A bank has mistakenly been removed been time of "
                                     "ChoiceSentence and MakeSampleRequest.");
                return 0;
            }
        }
    }

    for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
    {
        PhraseChoice *choice = &gEventChoice[channel].phrases[phraseNum];
        int sampleIndex = choice->sampleIndex;
        int bankHandle = choice->bankHandle;
        VOXBANKHDR *bank = gVoxBanks[choice->bankIndex].voxHdr;

        if ((bank->parmFlags & BANKHDR_CYCLEBITS_FLAG) && gClearCycle)
        {
            iSPCH_ClearCycleBit(bank, sampleIndex);
        }

        if (iSPCH_GetSampleSizeData(bank, sampleIndex, &sampleOffset, &sampleBytes))
        {
            unsigned int requestOffset = sampleOffset;

            // A sub bank of an array bank: skip the sub banks before it (bankBlocks blocks of blockSize + 1 times
            // 256 bytes each).
            if (choice->subBankIndex != (unsigned int)-1)
            {
                requestOffset += ((bank->blockSize + 1) * bank->bankBlocks * choice->subBankIndex) << 8;
            }

            sampleRequestData.bankNum = bankHandle;
            sampleRequestData.sampleOffset = requestOffset;
            sampleRequestData.numBytes = sampleBytes;
            sampleRequestData.eventSpec = *eventSpec;
            sampleRequestData.channel = channel;
            sampleRequestData.subID = bank->subID;
            sampleRequestData.datID = datID;
            sampleRequestData.interruptFlag = phraseNum == 0 && VoxEvent_GetInterruptFlag(event);
            totalBytes += sampleBytes;

            gCallbacks.request(&sampleRequestData);
            iSPCHBank_AddToQueue(bank, sampleIndex);
            SPCHLOG_SaveSampleRequest(bank, choice, &sampleRequestData);
        }
    }

    return iSPCH_ConvertTime(totalBytes);
}

/**
  \brief Clears a SentencePickInfo.
*/
// 0x831B6E78
static void iSPCH_InitSentencePickInfo(SentencePickInfo *sentenceInfo)
{
    int phraseNum;

    sentenceInfo->pickIndex = 0;
    sentenceInfo->numPhrases = 0;

    for (phraseNum = 0; phraseNum < SPCH_MAX_PHRASES; phraseNum++)
    {
        sentenceInfo->phraseInfo[phraseNum].done = 0;
    }
}

/**
  \brief Forgets the choice of a channel (frees its copy of the event parameters).
*/
// 0x831B6EA8
void iSPCH_ClearSentenceChoiceChannel(unsigned int channel)
{
    int phraseNum;

    if (gEventChoice[channel].memParms)
    {
        iSPCH_MemFree(gEventChoice[channel].memParms);
        gEventChoice[channel].memParms = NULL;
    }

    gEventChoice[channel].event = NULL;
    gEventChoice[channel].memParms = NULL;
    gEventChoice[channel].sentence = NULL;
    gEventChoice[channel].sentenceNum = 0;
    gEventChoice[channel].validChoice = 0;
    gEventChoice[channel].numPhrases = 0;
    gEventChoice[channel].pad1 = 0;

    for (phraseNum = 0; phraseNum < SPCH_MAX_PHRASES; phraseNum++)
    {
        gEventChoice[channel].phrases[phraseNum].bankHandle = -1;
        gEventChoice[channel].phrases[phraseNum].bankIndex = -1;
        gEventChoice[channel].phrases[phraseNum].subBankIndex = (unsigned int)-1;
        gEventChoice[channel].phrases[phraseNum].sampleIndex = 0;
    }
}

/**
  \brief Clears the choices of all channels.
*/
// 0x831B6F50
void iSPCH_InitSentenceChoice()
{
    int channel;

    for (channel = 0; channel < SPCH_MAX_CHANNELS; channel++)
    {
        int phraseNum;

        gEventChoice[channel].event = NULL;
        gEventChoice[channel].sentence = NULL;
        gEventChoice[channel].sentenceNum = 0;
        gEventChoice[channel].validChoice = 0;
        gEventChoice[channel].numPhrases = 0;
        gEventChoice[channel].pad1 = 0;
        gEventChoice[channel].memParms = NULL;

        for (phraseNum = 0; phraseNum < SPCH_MAX_PHRASES; phraseNum++)
        {
            gEventChoice[channel].phrases[phraseNum].bankHandle = -1;
            gEventChoice[channel].phrases[phraseNum].bankIndex = -1;
            gEventChoice[channel].phrases[phraseNum].subBankIndex = (unsigned int)-1;
            gEventChoice[channel].phrases[phraseNum].sampleIndex = 0;
        }
    }
}

/**
  \brief Keeps a channel's chosen sentence until it is played: the event, a copy of its parameters and the bank
         and sample of each phrase.
*/
// 0x831B6FC0
static void iSPCH_SaveChosenSentence(SentencePickInfo *sentenceInfo, unsigned int inChannel, VoxEvent *event,
                                     VoxSentence *sentence, int sentenceNum, unsigned int *parms)
{
    int numPhrases;
    int phraseNum;
    int parmIndex;

    if (gEventChoice[inChannel].memParms)
    {
        iSPCH_MemFree(gEventChoice[inChannel].memParms);
    }

    gEventChoice[inChannel].memParms = (unsigned int *)iSPCH_MemAlloc((event->numParms + 1) * sizeof(unsigned int));

    if (!gEventChoice[inChannel].memParms)
    {
        SPCHLOG_SaveMessage("SaveSentenceChoice - failed to allocate memory for parms.");
        return;
    }

    gEventChoice[inChannel].event = event;
    gEventChoice[inChannel].sentence = sentence;
    gEventChoice[inChannel].sentenceNum = (unsigned char)sentenceNum;

    for (parmIndex = 0; parmIndex <= event->numParms; parmIndex++)
    {
        gEventChoice[inChannel].memParms[parmIndex] = parms[parmIndex];
    }

    gEventChoice[inChannel].validChoice = 1;
    numPhrases = VoxSentence_GetNumPhrases(sentence);

    for (phraseNum = 0; phraseNum < numPhrases; phraseNum++)
    {
        PhrasePickInfo *phraseInfo = &sentenceInfo->phraseInfo[phraseNum];

        gEventChoice[inChannel].phrases[phraseNum].bankIndex = phraseInfo->bankIndex;
        gEventChoice[inChannel].phrases[phraseNum].bankHandle = phraseInfo->bankHandle;
        gEventChoice[inChannel].phrases[phraseNum].subBankIndex = phraseInfo->subBankIndex;
        gEventChoice[inChannel].phrases[phraseNum].sampleIndex = sentenceInfo->validSamples[phraseInfo->pickedIndex];
    }

    gEventChoice[inChannel].numPhrases = (unsigned char)numPhrases;
}

/**
  \brief Whether a channel has a chosen sentence.
*/
// 0x831B7100
int iSPCH_OneChosen(unsigned int inChannel)
{
    return gEventChoice[inChannel].validChoice;
}

/**
  \brief Plays a channel's chosen sentence: sets its rules, requests its samples, counts the event's repeats
         (gVoxInGame) and forgets the choice.
  \return  The sentence's phrase count, or 0.
*/
// 0x831B7120
int iSPCH_PlayChosen(unsigned int inChannel)
{
    int numPhrases = 0;

    if (inChannel >= SPCH_MAX_CHANNELS)
    {
        SPCHDBG_abortmessage("iSPCH_OneChosen - channel out of bounds.");
        iSPCH_ClearSentenceChoiceChannel(inChannel);
        return numPhrases;
    }

    if (gEventChoice[inChannel].validChoice)
    {
        EventSpec eventSpec;
        int sentenceLength;

        if (!gEventChoice[inChannel].memParms)
        {
            SPCHDBG_abortmessage("Trying to play sentence with no memParms.");
            iSPCH_ClearSentenceChoiceChannel(inChannel);
            return numPhrases;
        }

        eventSpec = *(EventSpec *)gEventChoice[inChannel].memParms;
        iSPCH_RuleSet(&eventSpec, gEventChoice[inChannel].event, gEventChoice[inChannel].sentenceNum, gEventChoice[inChannel].memParms);
        iSPCH_ConstantRuleSet(&eventSpec, gEventChoice[inChannel].event, gEventChoice[inChannel].sentence);
        sentenceLength = iSPCH_MakeSampleRequests(gEventChoice[inChannel].event, gEventChoice[inChannel].sentence, &eventSpec);
        numPhrases = VoxSentence_GetNumPhrases(gEventChoice[inChannel].sentence);
        SPCHLOG_SaveSentenceLength(gEventChoice[inChannel].sentence, sentenceLength);

        if (eventSpec.eventID == gVoxInGame[inChannel].lastEventSpec.eventID)
        {
            gVoxInGame[inChannel].numEventTimes++;
        }
        else
        {
            gVoxInGame[inChannel].lastEventSpec = eventSpec;
            gVoxInGame[inChannel].numEventTimes = 1;
        }
    }

    iSPCH_ClearSentenceChoiceChannel(inChannel);
    return numPhrases;
}

/**
  \brief Whether an event parameter is set, by its type (two bits per parameter): type 1 is unset at 0, type 2 at
         -1; other types are never set.
*/
// 0x831B7260
static int iSPCH_TestValidParm(unsigned int parmTypes, unsigned int parm, int parmNum)
{
    int valid = 0;

    switch ((parmTypes >> (parmNum * 2)) & 3)
    {
    case 1:
        if (parm != 0)
        {
            valid = 1;
        }
        break;

    case 2:
        if (parm != (unsigned int)-1)
        {
            valid = 1;
        }
        break;
    }

    return valid;
}

/**
  \brief The mask of an event's set parameters (bit n for parms[n + 1]), compared with each sentence's parameter
         mask for an exact parameter match event.
*/
// 0x831B72A0
inline unsigned short iSPCH_MakeValidParmsMask(VoxEvent *event, unsigned int *parms)
{
    unsigned int parmTypesMask = VoxEvent_GetParmTypesMask(event);
    unsigned short mask = 0;
    unsigned short parmBit = 1;
    int parmNum;

    for (parmNum = 0; parmNum < 16; parmNum++)
    {
        if (iSPCH_TestValidParm(parmTypesMask, parms[parmNum + 1], parmNum))
        {
            mask |= parmBit;
        }

        parmBit <<= 1;
    }

    return mask;
}

/**
  \brief Whether a sentence's contexts match the event: each context rule's flags must share a bit with the event
         parameter it names.
  \param inParms  The event's parameters.
*/
// 0x831B7450
static int iSPCH_SentenceIsContextMatch(VoxEvent *event, VoxSentence *sentence, unsigned int *inParms)
{
    int match = 1;
    int numContexts = VoxEvent_GetNumContexts(event);

    if (numContexts)
    {
        int *contextFlags = VoxSentence_GetContextFlagsAddr(sentence);
        unsigned char *contextData = iSPCH_GetContextDataAddr(event);
        int contextNum;

        // Three bytes per context: the parameter index and type in bytes 1 and 2.
        for (contextNum = 0; contextNum < numContexts; contextNum++)
        {
            unsigned char *context = contextData + contextNum * 3;
            int parmType = context[2];
            int parmIndex = context[1];

            if (parmType != SPCH_CONTEXT_PARMTYPE_FLAGS)
            {
                SPCHDBG_abortmessage("Context rule has wrong parm type.");
                return 0;
            }

            if (parmIndex == 0xFF)
            {
                SPCHDBG_abortmessage("Context rule has no input parm index.");
                return 0;
            }

            if (contextFlags[contextNum] && !(inParms[parmIndex] & contextFlags[contextNum]))
            {
                match = 0;
                break;
            }
        }
    }

    return match;
}

/**
  \brief Whether a sentence plays this time, by its frequency (percent).
*/
// 0x831B7580
static int iSPCH_CheckFrequency(VoxSentence *sentence)
{
    int chance = iSPCH_Rand(100, -1);

    if (chance < sentence->frequency)
    {
        return 1;
    }

    return 0;
}

/**
  \brief Chooses a sentence of an event and its samples, and keeps the choice for the event's channel. The
         sentences are tried in random weighted order; each must pass its frequency, context, rules, the exact
         parameter match (for such events), the short rule and the bank and sample choice.
  \param parms  The event's parameters (parms[0] is the EventSpec).
  \return       1 if a sentence was chosen, 0 if none, -1 for an event without sentences.
*/
// 0x831B75D0
int iSPCH_ChooseSentence(unsigned int *parms)
{
    char message[64];
    unsigned int channel;
    SentencePickInfo pickInfo;
    unsigned char sentenceOrder[256];
    unsigned int userSettingsMask;
    EventSpec eventSpec;
    int sentenceIndex = 0;
    unsigned short validParmsMask = 0;
    int filterLength = 0;
    int validSentence = 0;
    VoxEvent *event;
    int filterSetting;
    unsigned int ruleSettings;
    int numSentences;
    int exactMatch;

    eventSpec = *(EventSpec *)parms;
    userSettingsMask = 0;
    event = iSPCH_FindEvent(&eventSpec);

    if (!event || !iSPCH_FindEventChannel(&eventSpec, &channel))
    {
        return 0;
    }

    // Always passes in this version (the binary keeps iSPCH_RepeatEvent; where it was called is a reconstruction).
    if (!iSPCH_RepeatEvent(event, channel))
    {
        return 0;
    }

    SPCHLOG_SaveTryEvent(event, parms, 0);
    filterSetting = gFilterSetting[channel];

    if (filterSetting == kSPCH_Filter_Length)
    {
        if (!VoxEvent_GetFilterLengthFlag(event))
        {
            filterSetting = kSPCH_Filter_None;
        }
        else
        {
            filterLength = iSPCH_GetFilterLength(&eventSpec);
        }
    }

    ruleSettings = iSPCH_GetRuleSettings(&eventSpec, event, parms, &userSettingsMask);
    iSPCH_OrderSentences(event, sentenceOrder);
    numSentences = event->numSentences;

    if (numSentences <= 0)
    {
        SPCHLOG_SaveMessage("numSentences = -1");
        return -1;
    }

    exactMatch = VoxEvent_GetExactParmMatchFlag(event);

    if (exactMatch)
    {
        validParmsMask = iSPCH_MakeValidParmsMask(event, parms);
    }

    for (sentenceIndex = 0; sentenceIndex < numSentences; sentenceIndex++)
    {
        int sentenceNum = sentenceOrder[sentenceIndex];
        VoxSentence *sentence;

        if (sentenceNum < 0 || sentenceNum >= numSentences)
        {
            SPCHDBG_abortmessage("iSPCH_Event - invalid sentence num\n");
            break;
        }

        sprintf(message, "Trying sentence %d", sentenceOrder[sentenceIndex]);
        SPCHLOG_SaveMessage(message);
        sentence = (VoxSentence *)iSPCH_GetOffset16((unsigned char *)event, (unsigned short *)(event + 1), sentenceNum);

        if (iSPCH_CheckFrequency(sentence))
        {
            if (iSPCH_SentenceIsContextMatch(event, sentence, parms))
            {
                if (iSPCH_CheckSentenceRules(event, sentenceNum, ruleSettings, userSettingsMask))
                {
                    int exactMatchPassed = 1;

                    if (exactMatch)
                    {
                        SPCHLOG_SaveMessage("Test Exact Match Parms");

                        if (VoxEvent_GetSentenceParmMask(event, sentenceNum) == validParmsMask)
                        {
                            SPCHLOG_SaveMessage("Passed.");
                        }
                        else
                        {
                            SPCHLOG_SaveMessage("Failed.");
                            exactMatchPassed = 0;
                        }
                    }

                    if (exactMatchPassed)
                    {
                        int numChoices;

                        SPCHLOG_SaveSentenceAttempt(sentence, sentenceNum);
                        iSPCH_InitSentencePickInfo(&pickInfo);
                        numChoices = iSPCH_SentenceGetChoices(&pickInfo, sentence, parms, filterSetting);

                        if (numChoices > 0)
                        {
                            validSentence = iSPCH_SentenceMakeChoice(&eventSpec, &pickInfo, sentence, filterSetting,
                                                                     filterLength);

                            if (validSentence)
                            {
                                iSPCH_SaveChosenSentence(&pickInfo, channel, event, sentence, sentenceNum, parms);
                                SPCHLOG_SaveEventChoice(event, sentenceNum, validSentence);
                                SPCHLOG_SaveSentenceChoice(event, sentence, parms);
                                SPCHLOG_SaveRuleSettings(ruleSettings);
                            }
                        }
                        else if (numChoices < 0)
                        {
                            SPCHDBG_abortmessage("iSPCH_ChooseSentence multibank error (see debug print message). "
                                                 "sentence: %d, event ID %d\n", sentenceNum, eventSpec.eventID);
                        }
                    }
                }
                else
                {
                    SPCHLOG_SaveSentenceFailRule(sentence, ruleSettings, userSettingsMask);
                    SPCHLOG_SaveMessage("Failed sentence rules.");
                }
            }
            else
            {
                SPCHLOG_SaveMessage("Rejected by Context.");
            }
        }
        else
        {
            SPCHLOG_SaveMessage("Rejected by Sentence Frequency.");
        }

        if (validSentence)
        {
            break;
        }
    }

    return validSentence;
}

/**
  \brief Chooses a sentence for a queued event; with no sentence, lets the game re-parameterize the event (reparm
         callback) and tries again while it offers more.
  \param choice  The event queue entry.
  \return        1 if a sentence was chosen, else 0.
*/
// 0x831B7960
int iSPCH_ChooseSingleSentence(int choice)
{
    unsigned int *parms = gVoxEvents.events[choice].memParms;
    int chosen;

    if (!parms)
    {
        SPCHDBG_abortmessage("iSPCH_ChooseSingleSentence - event choice has *memParms == 0");
        return 0;
    }

    chosen = iSPCH_ChooseSentence(parms);

    if (chosen == 0 && gCallbacks.reparm)
    {
        int reparmNum = 0;
        int reparmResult;

        do
        {
            reparmResult = gCallbacks.reparm(reparmNum, parms);

            if (reparmResult >= 0)
            {
                chosen = iSPCH_ChooseSentence(parms);
            }

            reparmNum++;
        } while (!chosen && reparmResult > 0);
    }

    return chosen < 0 ? 0 : chosen;
}

/**
  \brief Sets gPreLoadTicks.
*/
// 0x831B7A38
void SPCH_SetPreLoadTicks(int ticks)
{
    gPreLoadTicks = ticks;
}
