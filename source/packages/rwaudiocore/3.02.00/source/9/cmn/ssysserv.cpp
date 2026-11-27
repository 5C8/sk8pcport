// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The sound system's service clients: adding and removing them (iSNDserveraddclient / iSNDserverremoveclient) and
/// SNDSYS_service, which calls them once per mixer frame (Snd9Service::RwacTimerClient).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// SNDSYS_service is in the Skate 2 ssysserv.cpp (line 46); the two client functions were placed here by the bulk
/// unit's emission order (they are emitted right before it, UNPROVEN).

#include "snd/sndo.h"
#include "sndcmn.h"

/**
  \brief Adds a service client: SNDSYS_service calls it once per mixer frame. No check for a full client list.
  \param pClient  The client.
*/
// 0x8312E1A8
void iSNDserveraddclient(void (*pClient)())
{
    sndgs.serverclient[sndgs.numserverclients] = pClient;
    sndgs.numserverclients++;
}

/**
  \brief Removes a service client added with iSNDserveraddclient, moving the clients after it down.
  \param pClient  The client; nothing happens when it is not in the list.
*/
// 0x8312E1D8
void iSNDserverremoveclient(void (*pClient)())
{
    for (int client = 0; client < sndgs.numserverclients; ++client)
    {
        if (sndgs.serverclient[client] == pClient)
        {
            --sndgs.numserverclients;
            for (; client < sndgs.numserverclients; ++client)
            {
                sndgs.serverclient[client] = sndgs.serverclient[client + 1];
            }
            return;
        }
    }
}

/**
  \brief Services the sound system: calls every service client, once the system is installed.
*/
// 0x8312E260
void SNDSYS_service()
{
    if (sndgs.installed)
    {
        for (int client = 0; client < sndgs.numserverclients; ++client)
        {
            sndgs.serverclient[client]();
        }
    }
}
