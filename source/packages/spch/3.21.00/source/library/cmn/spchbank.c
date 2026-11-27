// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH sample banks: the table of banks the game added (sorted by bank type and sub ID), the bank search, the
/// sample repeat queue and the cycle bits that pick which samples of a bank a game may play.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; parameter
/// names from the Skate 2 PDB, spch 3.21.00; local names are reconstructions).

#include "Spchlib.h"

/// The bank header a sorts before / after the bank header b (by type, then sub ID).
#define BANKHDR_LESS(a, b)    (((a)->type == (b)->type && (a)->subID < (b)->subID) || (a)->type < (b)->type)
#define BANKHDR_GREATER(a, b) ((a)->type > (b)->type || ((a)->type == (b)->type && (a)->subID > (b)->subID))

/**
  \brief Clears the bank table.
*/
// 0x831B1AE8
void iSPCH_InitBanks()
{
    gVoxBanks = NULL;
    gNumBanks = 0;
    gBankCount = 0;
    gUniqueBankHandle = 0;
}

/**
  \brief Forgets the bank table (the game owns its memory).
*/
// 0x831B1B10
void iSPCH_DisposeBanks()
{
    gVoxBanks = NULL;
    gNumBanks = 0;
    gBankCount = 0;
    gUniqueBankHandle = 0;
}

/**
  \brief Bytes the game must give SPCH_InitBankMem for a table of numBanks banks.
*/
// 0x831B1B38
int SPCH_GetBankPtrMemSize(int numBanks)
{
    return numBanks * sizeof(VoxBankInfo);
}

/**
  \brief Sets the memory of the bank table and clears its entries.
  \param numBanks  Entries of the table.
  \param bankMem   SPCH_GetBankPtrMemSize(numBanks) bytes.
*/
// 0x831B1B40
void SPCH_InitBankMem(int numBanks, char *bankMem)
{
    int bankIndex;

    gNumBanks = numBanks;
    gVoxBanks = (VoxBankInfo *)bankMem;

    if (gVoxBanks)
    {
        for (bankIndex = 0; bankIndex < gNumBanks; bankIndex++)
        {
            gVoxBanks[bankIndex].bankHandle = 0;
            gVoxBanks[bankIndex].voxHdr = NULL;
        }
    }
}

/**
  \brief Binary search for where a bank goes in the sorted bank table.
  \param hdr  The bank to add.
  \return     Its index, or -1 when the table already has it (aborts) or no place was found.
*/
// 0x831B1BA0
static short iSPCH_FindInsertPosition(VOXBANKHDR *hdr)
{
    int low = 0;
    int high = gBankCount - 1;

    if (gBankCount == 0)
    {
        return 0;
    }

    while (low <= high)
    {
        int mid = (low + high) / 2;
        VOXBANKHDR *midHdr = gVoxBanks[mid].voxHdr;

        if (hdr->type == midHdr->type && hdr->subID == midHdr->subID)
        {
            SPCHDBG_abortmessage("FindInsertPosition - Item already exists!!\n");
            return -1;
        }

        // Before the first bank.
        if (mid == 0 && BANKHDR_LESS(hdr, gVoxBanks[0].voxHdr))
        {
            return 0;
        }

        // Between the bank before mid and mid.
        if (BANKHDR_LESS(hdr, midHdr) && BANKHDR_GREATER(hdr, gVoxBanks[mid - 1].voxHdr))
        {
            return (short)mid;
        }

        if (BANKHDR_GREATER(hdr, midHdr))
        {
            low = mid + 1;

            // After the last bank.
            if (gVoxBanks[low].voxHdr == NULL)
            {
                return (short)low;
            }
        }
        else
        {
            high = mid - 1;
        }
    }

    return -1;
}

/**
  \brief Binary search of the bank table for a bank type.
  \param bankType    The bank's type.
  \param bankHandle  Set to the bank's handle when found.
  \return            The bank's index, or -1.
*/
// 0x831B1D10
short iSPCH_FindBank(unsigned short bankType, int &bankHandle)
{
    int low = 0;
    int high = gBankCount - 1;

    if (!gVoxBanks)
    {
        SPCHDBG_abortmessage("iSPCH_FindBank - bank mem not initialized.");
        return -1;
    }

    if (gBankCount == 0)
    {
        SPCHDBG_abortmessage("iSPCH_FindBank - array is empty.");
        return -1;
    }

    while (low <= high)
    {
        int mid = (low + high) / 2;
        unsigned short midType = gVoxBanks[mid].voxHdr->type;

        if (bankType == midType)
        {
            bankHandle = gVoxBanks[mid].bankHandle;
            return (short)mid;
        }

        if (bankType > midType)
        {
            low = mid + 1;
        }
        else
        {
            high = mid - 1;
        }
    }

    return -1;
}

/**
  \brief Binary search of the bank table for a bank type and sub ID.
  \param bankID      The bank's type.
  \param subBankID   The bank's sub ID.
  \param bankHandle  Set to the bank's handle when found.
  \return            The bank's index, or -1.
*/
// 0x831B1DF0
short iSPCH_FindSubBank(unsigned short bankID, unsigned int subBankID, int &bankHandle)
{
    int low = 0;
    int high = gBankCount - 1;

    if (!gVoxBanks)
    {
        // The library's message names iSPCH_FindBank here too.
        SPCHDBG_abortmessage("iSPCH_FindBank - bank mem not initialized.");
        return -1;
    }

    if (gBankCount == 0)
    {
        SPCHDBG_abortmessage("iSPCH_FindSubBank - array is empty.");
        return -1;
    }

    while (low <= high)
    {
        int mid = (low + high) / 2;
        VOXBANKHDR *midHdr = gVoxBanks[mid].voxHdr;

        if (bankID == midHdr->type && subBankID == midHdr->subID)
        {
            bankHandle = gVoxBanks[mid].bankHandle;
            return (short)mid;
        }

        if (bankID > midHdr->type || (bankID == midHdr->type && subBankID > midHdr->subID))
        {
            low = mid + 1;
        }
        else
        {
            high = mid - 1;
        }
    }

    return -1;
}

/**
  \brief Whether a sub bank index is within a bank's sub banks (0xFFFF sub banks: none).
  \return  1 if it is, else 0.
*/
// 0x831B1EF0
int iSPCH_TestSubBankBounds(int bankIndex, int subBankIndex)
{
    int inBounds = 0;

    if (!gVoxBanks)
    {
        SPCHDBG_abortmessage("iSPCH_TestSubBankBounds - bank mem not initialized.");
    }
    else if (bankIndex >= 0)
    {
        int numSubBanks = gVoxBanks[bankIndex].voxHdr->numSubBanks;

        if (numSubBanks != 0xFFFF && subBankIndex >= 0 && numSubBanks > subBankIndex)
        {
            inBounds = 1;
        }
    }

    return inBounds;
}

/**
  \brief The bank table index of a bank handle.
  \return  The index, or -1.
*/
// 0x831B1F70
int iSPCH_FindBankIndexFromHandle(int bankHandle)
{
    int bankIndex;

    for (bankIndex = 0; bankIndex < gBankCount; bankIndex++)
    {
        if (gVoxBanks[bankIndex].bankHandle == bankHandle)
        {
            return bankIndex;
        }
    }

    return -1;
}

/**
  \brief Removes a bank from the bank table (the entries after it move down).
*/
// 0x831B1FB8
void SPCH_FreeBank(int bankHandle)
{
    int bankIndex;
    int entry;

    if (!gVoxBanks)
    {
        SPCHDBG_abortmessage("iSPCH_FreeBank - bank mem not initialized.");
        return;
    }

    bankIndex = iSPCH_FindBankIndexFromHandle(bankHandle);

    if (bankIndex < 0)
    {
        SPCHDBG_abortmessage("SPCH_FreeBank: The bank was not found and so could not be removed.");
        return;
    }

    for (entry = bankIndex; entry < gBankCount; entry++)
    {
        if (entry == gBankCount - 1)
        {
            gVoxBanks[entry].bankHandle = 0;
            gVoxBanks[entry].voxHdr = NULL;
        }
        else
        {
            gVoxBanks[entry].bankHandle = gVoxBanks[entry + 1].bankHandle;
        }

        // Binary bug, kept: done for the last entry too (missing braces in the original), so its cleared
        // voxHdr is overwritten with the one past the last bank.
        gVoxBanks[entry].voxHdr = gVoxBanks[entry + 1].voxHdr;
    }

    gBankCount--;
}

/**
  \brief Records a played sample in the bank's sample repeat queue (a ring of the last sampleRepeat samples).
*/
// 0x831B20A8
void iSPCHBank_AddToQueue(VOXBANKHDR *hdr, int sampleIndex)
{
    if (hdr->sampleRepeat)
    {
        // Byte 0 is the next queue index, the queue follows it.
        unsigned char *queue = BANKHDR_GetSampleRepeatAddr(hdr);
        unsigned char queueIndex = queue[0];

        if (queueIndex < hdr->sampleRepeat)
        {
            queue[queueIndex + 1] = (unsigned char)sampleIndex;
        }
        else
        {
            SPCHDBG_abortmessage("iSPCHBank_AddToQueue: queue index out of bounds.");
        }

        queueIndex++;

        if (queueIndex >= hdr->sampleRepeat)
        {
            queueIndex = 0;
        }

        queue[0] = queueIndex;
    }
}

/**
  \brief How many plays ago a sample was played, from the bank's sample repeat queue.
  \return  1 for the last sample played, 2 for the one before ..., 0 if it is not in the queue.
*/
// 0x831B2160
int iSPCHBank_GetSampleTimeInQueue(VOXBANKHDR *hdr, int sampleIndex)
{
    int queueLength = hdr->sampleRepeat;
    int sampleTime = 0;

    if (queueLength > 0)
    {
        unsigned char *queue = BANKHDR_GetSampleRepeatAddr(hdr);
        int queueIndex = queue[0];
        int age;

        // Walk back from the newest entry.
        for (age = 0; age < queueLength; age++)
        {
            if (--queueIndex < 0)
            {
                queueIndex = queueLength - 1;
            }

            if (queue[queueIndex + 1] == sampleIndex)
            {
                sampleTime = age + 1;
                break;
            }
        }
    }

    return sampleTime;
}

/**
  \brief Clears a bank's cycle bits (byte 0 of the cycle bits is the number of cycles, one bit per sample follows).
*/
// 0x831B2208
void iSPCH_ClearCycleBits(VOXBANKHDR *bank)
{
    unsigned char *cycleBits = BANKHDR_GetCycleBitsAddr(bank);
    int numSamples = bank->numSamples;
    unsigned int cycleLength = cycleBits[0];

    if (cycleLength < 1)
    {
        SPCHDBG_abortmessage("iSPCH_ClearCycleBits - cycleLength = 0 bankType: %lu", bank->type);
    }
    else
    {
        int numBytes = (numSamples + 7) / 8;
        int byteIndex;

        for (byteIndex = 1; byteIndex <= numBytes; byteIndex++)
        {
            cycleBits[byteIndex] = 0;
        }
    }
}

/**
  \brief The first sample of a cycle when numSamples samples are split into numCycles cycles (the first
         numSamples % numCycles cycles get one sample more).
*/
// 0x831B2288
unsigned int iSPCH_GetStartSample(unsigned int cycle, int numSamples, int numCycles)
{
    int samplesPerCycle = numSamples / numCycles;
    int extraSamples = numSamples % numCycles;

    if (cycle > extraSamples)
    {
        return samplesPerCycle * cycle + extraSamples;
    }

    return (samplesPerCycle + 1) * cycle;
}

/**
  \brief Sets the cycle bits of the samples of this game's cycle (gGameNum % number of cycles), so each game
         plays another part of the bank.
*/
// 0x831B22E0
void iSPCH_SetCycleBits(VOXBANKHDR *bank)
{
    unsigned char *cycleBits = BANKHDR_GetCycleBitsAddr(bank);
    int numCycles = cycleBits[0];

    if (numCycles < 1)
    {
        SPCHDBG_abortmessage("iSPCH_SetCycleBits - cycleLength = 0 bankType: %lu", bank->type);
    }
    else
    {
        // As iSPCH_GetStartSample, for this cycle and the next (the binary divides once).
        int numSamples = bank->numSamples;
        int samplesPerCycle = numSamples / numCycles;
        unsigned int cycle = gGameNum % numCycles;
        int extraSamples = numSamples % numCycles;
        unsigned int startSample = cycle > extraSamples ? samplesPerCycle * cycle + extraSamples
                                                        : (samplesPerCycle + 1) * cycle;
        unsigned int endSample = cycle + 1 > extraSamples ? samplesPerCycle * (cycle + 1) + extraSamples
                                                          : (samplesPerCycle + 1) * (cycle + 1);
        int numCycleSamples = endSample - startSample;
        unsigned char *bits = cycleBits + ((startSample >> 3) + 1);
        unsigned int bit = startSample & 7;
        int sample;

        for (sample = 0; sample < numCycleSamples; sample++)
        {
            *bits |= 1 << bit;
            bit++;

            if (bit == 8)
            {
                bit = 0;
                bits++;
            }
        }
    }
}


/**
  \brief Adds a bank (its header, loaded by the game) to the bank table, sorted by type and sub ID.
  \param bankHdr  The bank header.
  \return         The bank's handle, or -1.
*/
// 0x831B2408
int SPCH_AddBank(char *bankHdr)
{
    VOXBANKHDR *hdr = (VOXBANKHDR *)bankHdr;
    int bankHandle = -1;

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    // PC: the header is little-endian on disk (port/converter fmt_aud_spch.cpp marks pad2 with 0x48).
    if (hdr->pad2 != 0x48)
        SPCHDBG_print("SPCH: bank header not converted to little-endian (run the converter on the data)\n");
#endif

    if (!gVoxBanks)
    {
        SPCHDBG_abortmessage("iSPCH_AddBank - bank mem not initialized.");
    }
    else
    {
        int insertPos = iSPCH_FindInsertPosition(hdr);

        if (insertPos >= gNumBanks)
        {
            SPCHDBG_abortmessage("SPCH_addbank - too many banks: out of bank mem.\n");
        }
        else if (insertPos < 0)
        {
            SPCHDBG_abortmessage("SPCH_addbank - bank insert point not found.\n");
        }
        else
        {
            int bankIndex;

            if (hdr->parmFlags & BANKHDR_CYCLEBITS_FLAG)
            {
                iSPCH_SetCycleBits(hdr);
            }

            // Make room: the entries from insertPos move up one.
            for (bankIndex = gBankCount; bankIndex > insertPos; bankIndex--)
            {
                gVoxBanks[bankIndex] = gVoxBanks[bankIndex - 1];
            }

            gVoxBanks[insertPos].voxHdr = hdr;
            bankHandle = gUniqueBankHandle;
            gVoxBanks[insertPos].bankHandle = bankHandle;
            gUniqueBankHandle++;
            gBankCount++;
        }
    }

    return bankHandle;
}

/**
  \brief Starts a new game: sets the game number and re-picks the cycle samples of every bank with cycle bits.
  \param gameNum  The game number (gGameNum).
*/
// 0x831B2540
void SPCH_ReinitBanks(unsigned int gameNum)
{
    int bankIndex;

    if (!gSPCH_Initialized)
    {
        SPCHDBG_abortmessage("SPCH_Reinit - Call SPCH_Init first.");
        return;
    }

    gGameNum = gameNum;

    if (!gVoxBanks)
    {
        SPCHDBG_abortmessage("SPCH_Reinit - No bank .hdr files loaded. Nothing to Reinit.");
        return;
    }

    for (bankIndex = 0; bankIndex < gNumBanks; bankIndex++)
    {
        VOXBANKHDR *hdr = gVoxBanks[bankIndex].voxHdr;

        if (hdr && (hdr->parmFlags & BANKHDR_CYCLEBITS_FLAG))
        {
            iSPCH_ClearCycleBits(hdr);
            iSPCH_SetCycleBits(hdr);
        }
    }
}

/**
  \brief The header of a bank the game added.
  \return  The header, or NULL (library not initialized, no banks, or not found).
*/
// 0x831B2608
char *SPCH_GetBankPtr(int bankHandle)
{
    char *bankPtr = NULL;

    if (gSPCH_Initialized == SPCH_INITIALIZED && gVoxBanks)
    {
        int bankIndex = iSPCH_FindBankIndexFromHandle(bankHandle);

        if (bankIndex < 0)
        {
            SPCHDBG_abortmessage("SPCH_GetBankPtr - bank not found.");
        }
        else
        {
            bankPtr = (char *)gVoxBanks[bankIndex].voxHdr;
        }
    }

    return bankPtr;
}

/**
  \brief Empties a bank's sample repeat queue (every entry 0xFF, no sample).
  \param bankHandle  The bank.
*/
// 0x831B2698
void SPCH_InitSampleRepeat(int bankHandle)
{
    int bankIndex;

    if (!gVoxBanks)
    {
        SPCHDBG_abortmessage("SPCH_InitSampleRepeat - bank mem not initialized.");
        return;
    }

    bankIndex = iSPCH_FindBankIndexFromHandle(bankHandle);

    if (bankIndex < 0)
    {
        SPCHDBG_abortmessage("SPCH_InitSampleRepeat: bank not found.");
    }
    else
    {
        VOXBANKHDR *hdr = gVoxBanks[bankIndex].voxHdr;

        if (hdr->sampleRepeat)
        {
            unsigned char *queue = BANKHDR_GetSampleRepeatAddr(hdr);
            int queueIndex;

            queue[0] = 0;

            for (queueIndex = 0; queueIndex < hdr->sampleRepeat; queueIndex++)
            {
                queue[queueIndex + 1] = 0xFF;
            }
        }
    }
}
