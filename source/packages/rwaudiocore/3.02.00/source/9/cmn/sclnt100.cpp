// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSYS_add100hzclient and SNDSYS_remove100hzclient: the clients of the 100 Hz server.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sclnt100.cpp; Skate 2 dropped the code);
/// Both sit between satospkr.cpp's and sdriver.cpp's code, which fits the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Adds a client the 100 Hz server (SNDSYSI_100hzserver) calls each tick, once the system is installed (under
         the sound system's lock). No check for a full client list.
  \param pClient  The client.
*/
// 0x831793E0
void SNDSYS_add100hzclient(void (*pClient)())
{
    if (sndgs.installed)
    {
        rw::audio::core::System::GetInstance()->Lock();
        sndgs.serverclient100hz[sndgs.numserverclients100hz] = pClient;
        sndgs.numserverclients100hz++;
        rw::audio::core::System::GetInstance()->Unlock();
    }
}

/**
  \brief Removes a 100 Hz client, once the system is installed (under the sound system's lock), moving the clients
         after it down.
  \param pClient  The client; nothing happens when it is not in the list.
*/
// 0x83179488
void SNDSYS_remove100hzclient(void (*pClient)())
{
    if (sndgs.installed)
    {
        rw::audio::core::System::GetInstance()->Lock();
        for (int client = 0; client < sndgs.numserverclients100hz; ++client)
        {
            if (sndgs.serverclient100hz[client] == pClient)
            {
                --sndgs.numserverclients100hz;
                for (; client < sndgs.numserverclients100hz; ++client)
                {
                    sndgs.serverclient100hz[client] = sndgs.serverclient100hz[client + 1];
                }
                break;
            }
        }
        rw::audio::core::System::GetInstance()->Unlock();
    }
}
