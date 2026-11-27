// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH event databases: binding the game's event.dat files to channels and resetting their global match
/// parameters.
/// The library shipped without debug info, so this file was rebuilt from the binary (built as C++; names and
/// source order from the Skate 2 PDB and the Skate It DWARF, spch 3.21.00; SPCH_ResolveData is Skate 1's own).

#include "Spchlib.h"

/// The SED (speech event database tool) version event.dat files must come from: 3.21, the library's (reconstructed
/// names).
#define SPCH_SED_MAJOR_REV 3
#define SPCH_SED_MINOR_REV 21

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
/// The marker VoxData::pad1 holds in a database the PC converter wrote little-endian (shipped files have 0).
#define SPCH_HOSTORDER_MARK 0x48

/**
  \brief PC: the event databases are little-endian on disk (port/converter fmt_aud_spch.cpp, which marks
         VoxData::pad1); logs a database that was not converted (its fields would be read byte-reversed).
*/
static void iSPCH_CheckEventDBConverted(char *evtFile)
{
    if (((VoxData *)evtFile)->pad1 != SPCH_HOSTORDER_MARK)
        SPCHDBG_print("SPCH: event database not converted to little-endian (run the converter on the data)\n");
}
#endif

/**
  \brief Resets the global match parameters of every event database bound to a channel (to 0xFF, unset).
*/
// 0x831B3D60
void SPCH_ClearMatchParmSettings(unsigned long inChannel)
{
    int datNum;

    for (datNum = 0; datNum < SPCH_MAX_CHANNELS; datNum++)
    {
        if (gEventDats[datNum].eventDat && gEventDats[datNum].channel == inChannel)
        {
            unsigned char *matchParms = iSPCH_GetGlobalMatchParmAddr(gEventDats[datNum].eventDat);
            int parmNum;

            for (parmNum = 0; parmNum < gEventDats[datNum].eventDat->numGlobalMatchParms; parmNum++)
            {
                matchParms[parmNum] = 0xFF;
            }
        }
    }
}

/**
  \brief Binds an event.dat file to a channel: checks its SED version and that no database with its project and
         dat IDs is bound, takes a free entry and resets the channel's match parameters.
  \return  1 if it was bound, else 0.
*/
// 0x831B3DE0
static int iSPCH_BindData(char *evtFile, unsigned int channel)
{
    VoxData *eventDat = (VoxData *)evtFile;
    int bound = 0;

    if (eventDat->majorRev == SPCH_SED_MAJOR_REV && eventDat->minorRev == SPCH_SED_MINOR_REV)
    {
        int projID;
        int datID;
        int datNum;

        SPCH_GetEventDatInfo(evtFile, &projID, &datID);

        for (datNum = 0; datNum < SPCH_MAX_CHANNELS; datNum++)
        {
            if (gEventDats[datNum].eventDat && gEventDats[datNum].eventDat->datID == datID &&
                gEventDats[datNum].eventDat->projectID == projID)
            {
                SPCHDBG_abortmessage("iSPCH_BindData - tried to load 2 event.dat files with the same project and "
                                     "dat IDs.");
                return bound;
            }
        }

        for (datNum = 0; datNum < SPCH_MAX_CHANNELS; datNum++)
        {
            if (!gEventDats[datNum].eventDat)
            {
                gEventDats[datNum].eventDat = eventDat;
                gEventDats[datNum].channel = channel;
                bound = 1;
                SPCH_ClearMatchParmSettings(channel);
                return bound;
            }
        }

        SPCHDBG_abortmessage("iSPCH_BindData - tried to load more than the maximum (%d) event.dat files.",
                             SPCH_MAX_CHANNELS);
    }
    else
    {
        SPCHDBG_abortmessage("event.dat version mismatch.  This event dat goes with SED %d.%d", eventDat->majorRev,
                             eventDat->minorRev);
    }

    return bound;
}

/**
  \brief Adds an event database (an event.dat file in memory) on a channel and its CSIS subscriptions.
  \return  1 if it was added, else 0.
*/
// 0x831B3F18
int SPCH_AddEventDB(char *dataFile, unsigned int channel)
{
    int added = 0;

    if (channel >= SPCH_MAX_CHANNELS)
    {
        SPCHDBG_abortmessage("channel must be 0..%ld.", SPCH_MAX_CHANNELS);
    }
    else
    {
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
        iSPCH_CheckEventDBConverted(dataFile);
#endif
        added = iSPCH_BindData(dataFile, channel);
        iSPCH_InitCsis(dataFile);
    }

    return added;
}

/**
  \brief Removes an event database from a channel.
  \return  1 if it was bound there, else 0.
*/
// 0x831B3F80
int SPCH_RemoveEventDB(char *dataFile, unsigned int channel)
{
    int datNum;

    if (dataFile)
    {
        for (datNum = 0; datNum < SPCH_MAX_CHANNELS; datNum++)
        {
            if (gEventDats[datNum].eventDat == (VoxData *)dataFile && gEventDats[datNum].channel == channel)
            {
                gEventDats[datNum].eventDat = NULL;
                return 1;
            }
        }
    }

    return 0;
}

/**
  \brief Adds an event database on channel 0 (SPCH_AddEventDB without the channel check).
  \return  1 if it was added, else 0.
*/
// 0x831B3FE0
int SPCH_ResolveData(char *dataFile)
{
#if defined(EA_SYSTEM_LITTLE_ENDIAN)
    iSPCH_CheckEventDBConverted(dataFile);
#endif
    int added = iSPCH_BindData(dataFile, 0);

    iSPCH_InitCsis(dataFile);
    return added;
}
