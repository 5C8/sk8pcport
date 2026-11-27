// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 banks: SNDbankadd, which adds a bank image to the bank list, and SNDBANKI_userdatacallback, which tells the
/// user data clients about the user data blocks of a patch.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists sbadd.cpp; Skate 2 dropped the code);
/// SNDBANKI_userdatacallback sits between sattrdef.cpp's and sclcptch.cpp's code, which fits the ALPHA order (UNPROVEN);
/// SNDbankadd is here by its name (strip96, UNPROVEN). Names of parameters and locals are reconstructions.

#include "sndcmn.h"

/**
  \brief Passes each user data block of a patch to every user data client, from the last block to the first;
         the patch's block count is used up (left at 0).
  \param pPatch   The parsed patch.
  \param shandle  The sound the data belongs to (-1 when none).
  \param type     The event (SNDUSERDATACBINFO::type).
*/
// 0x8312A670
void SNDBANKI_userdatacallback(SNDIPATCHHEADER *pPatch, int shandle, int type)
{
    SNDUSERDATACBINFO info;
    while (pPatch->numuserdata > 0)
    {
        info.type = type;
        info.shandle = shandle;
        pPatch->numuserdata--;
        info.pdata = pPatch->puserdata[pPatch->numuserdata];
        info.size = pPatch->userdatasize[pPatch->numuserdata];
        // info.sndstrmrequest is not set (as in the binary).
        for (int client = 0; client < sndgs.numuserdataclients; ++client)
        {
            sndgs.userdataclient[client](&info);
        }
    }
}

/**
  \brief Adds a bank image to the bank list and tells the user data clients about the user data of its patches'
         timbres. The bank becomes removable through sndgs.bankremove.
  \param pbhandle  Receives the bank handle, kSndErrorNoMemory when the bank list is full.
  \param pBank     The bank image (BANKVER5).
  \return          8 (the binary returns this constant; its meaning is unknown).
*/
// 0x8318E150
int SNDbankadd(int *pbhandle, void *pBank)
{
    sndgs.bankremove = SNDbankremove;
    int bank = SNDBANKI_alloc();
    *pbhandle = bank;
    // Binary bug, kept: the slot is written even when the list is full (bank = kSndErrorNoMemory).
    sndgs.banklist[bank].phdr = static_cast<BANKVER5 *>(pBank);

    if (sndgs.numuserdataclients > 0)
    {
        BANKVER5 *pHdr = static_cast<BANKVER5 *>(pBank);
        for (int patch = 0; patch < pHdr->numpatches; ++patch)
        {
            TAGGEDPATCH *pPatch = SNDBANKI_getppatch(pHdr, patch);
            if (pPatch)
            {
                // The timbres follow the patch's "PT" tag.
                void *pData = reinterpret_cast<char *>(pPatch) + 4;
                SNDIPATCHHEADER timbre;
                int moretimbres;
                do
                {
                    moretimbres = SNDI_parsetimbre(&pData, &timbre);
                    SNDBANKI_userdatacallback(&timbre, -1, kUserDataBankAdded);
                } while (moretimbres);
            }
        }
    }
    return 8;
}
