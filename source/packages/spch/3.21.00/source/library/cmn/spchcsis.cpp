// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SPCH CSIS events: an event database can subscribe its events to CSIS functions, so that a call of the
/// function from the game adds the event with the call's parameters.
/// The library shipped without debug info, so this file was rebuilt from the binary (function and local names
/// from the Skate 2 PDB, spch 3.21.00; the subscription layout is reconstructed).

#include <stdio.h>
#include <string.h>

#include "Spchlib.h"
#include "csis/csis.h"

/// A CSIS subscription of an event database (one per event, at VoxData::csisOffset): the function's interface
/// (its name an offset into the strings after the subscriptions until resolved), its handle and the client
/// that adds the event (reconstructed name).
struct SPCHCsisSubscription
{
    Csis::InterfaceId interfaceId;
    Csis::FunctionHandle handle;
    Csis::FunctionClient client;
};

#if defined(EA_SYSTEM_LITTLE_ENDIAN)
// The PC converter (port/converter fmt_aud_spch.cpp) steps over the file's 32-byte subscriptions (shipped stride,
// spch_check.py csis_stride); the subscriptions are read in place, so the struct must keep that size.
static_assert(sizeof(SPCHCsisSubscription) == 32, "SPCHCsisSubscription must keep the file's 32 bytes");
#endif

/**
  \brief CSIS callback: adds the subscribed event with the function's parameters as its parameters.
  \param pParameters  The function's parameters.
  \param pClientData  The event (an EventSpec in the pointer).
*/
// 0x831B7F68
static void iSPCH_CsisCb(Csis::Parameter *pParameters, void *pClientData)
{
    EventSpec spec = *(EventSpec *)&pClientData;
    char message[256];
    VoxEvent *event = iSPCH_FindEvent(&spec);

    if (event == NULL)
    {
        sprintf(message, "SPCH_AddCsisEvent - Event not found.");
        SPCHLOG_SaveMessage(message);
        return;
    }

    // The event's parameters, after its spec.
    const unsigned int numBytes = (event->numParms + 1) * sizeof(unsigned int);
    unsigned int *parms = (unsigned int *)iSPCH_MemAlloc(numBytes);

    if (parms == NULL)
    {
        SPCHLOG_SaveMessage("SPCH_AddEventV failed.");
        return;
    }

    parms[0] = *(unsigned int *)&spec;
    memcpy(parms + 1, pParameters, numBytes - sizeof(unsigned int));

    if (iSPCH_AddEvent(parms) == 0)
    {
        iSPCH_MemFree(parms);
    }
}

/**
  \brief Subscribes the events of an event database to their CSIS functions (once per database).
  \param evtFile  The event database.
*/
// 0x831B8020
void iSPCH_InitCsis(void *evtFile)
{
    VoxData *voxData = (VoxData *)evtFile;
    char message[256];

    if (evtFile == NULL)
    {
        SPCHDBG_abortmessage("SPCH_InitCsis evtFile input = 0");
        return;
    }

    if (voxData->csisOffset == 0)
    {
        return;
    }

    if (voxData->csisResolved)
    {
        sprintf(message, "iSPCH_InitCsis - Tried to init csis data in .evt file twice");
        SPCHLOG_SaveMessage(message);
        SPCHDBG_print("iSPCH_InitCsis - Tried to init csis data in .evt file twice");
        return;
    }

    SPCHCsisSubscription *subscription = (SPCHCsisSubscription *)((char *)voxData + voxData->csisOffset);
    char *names = (char *)(subscription + voxData->numEvents);
    unsigned short *eventOffsets = (unsigned short *)(voxData + 1);

    for (int n = 0; n < voxData->numEvents; ++n, ++subscription)
    {
        VoxEvent *event = (VoxEvent *)iSPCH_GetOffset16((unsigned char *)voxData, eventOffsets, n);
        EventSpec spec;

        *(int *)&spec = SPCH_MakeEventSpec(voxData->projectID, voxData->datID, event->ID);

        subscription->interfaceId.pString += (int)names;
        subscription->handle.Set(&subscription->interfaceId);
        subscription->client.pClientData = *(void **)&spec;
        subscription->client.pClientFunc = iSPCH_CsisCb;
        Csis::Function::Subscribe(&subscription->handle, &subscription->client);
    }

    voxData->csisResolved = 1;
}
