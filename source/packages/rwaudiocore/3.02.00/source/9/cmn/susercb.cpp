// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SNDSYS_adduserdataclient and SNDSYS_removeuserdataclient: the clients told about patches' and streams' user data.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists susercb.cpp; Skate 2 dropped the code);
/// SNDSYS_adduserdataclient sits between ssysserv.cpp's and lbmpeg.cpp's code, SNDSYS_removeuserdataclient in a later run between sreallocbuf.cpp's and svol.cpp's; both fit the ALPHA order (UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Adds a user data client, once the system is installed. No check for a full client list.
  \param pClient  The client.
*/
// 0x8312E870
void SNDSYS_adduserdataclient(void (*pClient)(SNDUSERDATACBINFO *))
{
    if (sndgs.installed)
    {
        sndgs.userdataclient[sndgs.numuserdataclients] = pClient;
        sndgs.numuserdataclients++;
    }
}

/**
  \brief Removes a user data client (under the sound system's lock), moving the clients after it down.
  \param pClient  The client; nothing happens when it is not in the list.
*/
// 0x83167D50
void SNDSYS_removeuserdataclient(void (*pClient)(SNDUSERDATACBINFO *))
{
    rw::audio::core::System::GetInstance()->Lock();
    for (int client = 0; client < sndgs.numuserdataclients; ++client)
    {
        if (sndgs.userdataclient[client] == pClient)
        {
            --sndgs.numuserdataclients;
            for (; client < sndgs.numuserdataclients; ++client)
            {
                sndgs.userdataclient[client] = sndgs.userdataclient[client + 1];
            }
            break;
        }
    }
    rw::audio::core::System::GetInstance()->Unlock();
}
