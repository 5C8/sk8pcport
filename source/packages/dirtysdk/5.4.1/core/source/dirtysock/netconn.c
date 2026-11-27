// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock NetConn platform-independent routines: the MAC address string, elapsed time and the
/// table of idle handlers that NetConnIdle calls (the platform part is in xenon/netconnxenon.c).

#include "dirtydefs.h"
#include "netconn.h"
#include "platform/platform.h"

/*** Defines **********************************************************************************/

#define NETCONN_MAXIDLEHANDLERS     (32)    //!< size of the idle handler table
#define NETCONN_IDLEPERIOD          (5)     //!< minimum ms between two calls of the idle handlers

/*** Variables ********************************************************************************/

//! idle handler table
static struct
{
    void (*proc)(void *pData, unsigned int uTick);
    void *data;
} _NETidle[NETCONN_MAXIDLEHANDLERS];

//! tick at or after which NetConnIdle calls the idle handlers again
static unsigned int _NetConn_uNextIdleTick;

/*** Private Functions ************************************************************************/

/**
  \brief Call the registered idle handlers.
  \param uCurTick  Current millisecond tick count.
*/
// 0x8320B718
static void _NetConnIdleProcs(unsigned int uCurTick)
{
    int iProc;

    // call other idle handlers
    for (iProc = 0; iProc < NETCONN_MAXIDLEHANDLERS; iProc++)
    {
        if (_NETidle[iProc].proc != NULL)
        {
            (_NETidle[iProc].proc)(_NETidle[iProc].data, uCurTick);
        }
    }
}

/*** Public Functions *************************************************************************/

/**
  \brief Return the network MAC address string ("$" and twelve hex digits; queried once with the
         'macx' status selector, empty while the query fails).
  \return  The MAC address string.
*/
// 0x8320B1E8
const char *NetConnMAC(void)
{
    static union
    {
        unsigned char uMac[16];
    } Stack;
    static char strMAC[16];

    // see if we need to query mac address
    if (strMAC[0] == 0)
    {
        // get MAC address
        if (NetConnStatus('macx', 0, &Stack, sizeof(Stack)) > 0)
        {
            // format into string
            strMAC[0] = '$';
            strMAC[1] = _NetConn_HexEncode[Stack.uMac[0]>>4];
            strMAC[2] = _NetConn_HexEncode[Stack.uMac[0]&15];
            strMAC[3] = _NetConn_HexEncode[Stack.uMac[1]>>4];
            strMAC[4] = _NetConn_HexEncode[Stack.uMac[1]&15];
            strMAC[5] = _NetConn_HexEncode[Stack.uMac[2]>>4];
            strMAC[6] = _NetConn_HexEncode[Stack.uMac[2]&15];
            strMAC[7] = _NetConn_HexEncode[Stack.uMac[3]>>4];
            strMAC[8] = _NetConn_HexEncode[Stack.uMac[3]&15];
            strMAC[9] = _NetConn_HexEncode[Stack.uMac[4]>>4];
            strMAC[10] = _NetConn_HexEncode[Stack.uMac[4]&15];
            strMAC[11] = _NetConn_HexEncode[Stack.uMac[5]>>4];
            strMAC[12] = _NetConn_HexEncode[Stack.uMac[5]&15];
            strMAC[13] = 0;
        }
    }
    return(strMAC);
}

/**
  \brief Return elapsed time in milliseconds (the epoch is not defined: subtract two results).
  \return  Elapsed milliseconds.
*/
// 0x8320B450
unsigned int NetConnElapsed(void)
{
    return(NetTick());
}

/**
  \brief Add an idle handler, called from NetConnIdle.
  \param proc  Callback function.
  \param data  Reference data passed to the callback.
  \return      0 on success, -1 if already registered, -2 if the table is full.
*/
// 0x8320B478
int NetConnIdleAdd(void (*proc)(void *, unsigned int), void *data)
{
    int i;

    // locate slot and add
    for (i = 0; i < NETCONN_MAXIDLEHANDLERS; ++i)
    {
        // make sure it's not already added
        if ((_NETidle[i].proc == proc) && (_NETidle[i].data == data))
        {
            NetPrintfCode("netconn: ignoring add of an idle handler that is already registered\n");
            return(-1);
        }

        // if there's space in the table, add the function
        if (_NETidle[i].proc == NULL)
        {
            _NETidle[i].proc = proc;
            _NETidle[i].data = data;
            return(0);
        }
    }

    // warn the user that the add failed
    NetPrintfCode("netconn: unable to add new idle handler as table is full\n");

    // no space in table
    return(-2);
}

/**
  \brief Remove a previously added idle handler (the data must match what was given when it was
         added).
  \param proc  Callback function.
  \param data  Reference data given to NetConnIdleAdd.
  \return      0 on success, -1 if not registered.
*/
// 0x8320B598
int NetConnIdleDel(void (*proc)(void *, unsigned int), void *data)
{
    int i;

    // locate slot and del
    for (i = 0; i < NETCONN_MAXIDLEHANDLERS; ++i)
    {
        if ((_NETidle[i].proc == proc) && (_NETidle[i].data == data))
        {
            _NETidle[i].proc = NULL;
            _NETidle[i].data = NULL;
            return(0);
        }
    }

    // warn the user the handler did not exist
    NetPrintfCode("netconn: ignoring delete of an idle handler that is not registered\n");

    // not in table
    return(-1);
}

/**
  \brief Provide "life" to the network code: calls the idle handlers, at most once every
         NETCONN_IDLEPERIOD ms, while the module is open. Needs to be called periodically.
*/
// 0x8320B688
void NetConnIdle(void)
{
    unsigned int uCurTick;

    // make sure module is available
    if (NetConnStatus('open', 0, NULL, 0) == 0)
    {
        return;
    }

    // get current tick count
    uCurTick = NetTick();

    // not yet time for the next call?
    if (uCurTick < _NetConn_uNextIdleTick)
    {
        return;
    }
    _NetConn_uNextIdleTick = uCurTick + NETCONN_IDLEPERIOD;

    // call registered idle handlers
    _NetConnIdleProcs(uCurTick);
}

/**
  \brief Shut down the idle handling: removes all idle handlers (with a warning for each) and
         resets the idle timer. For internal use only.
*/
// 0x8320B7C0
void NetConnIdleShutdown(void)
{
    int iProc;

    for (iProc = 0; iProc < NETCONN_MAXIDLEHANDLERS; iProc++)
    {
        if (_NETidle[iProc].proc != NULL)
        {
            NetPrintfCode("netconn: removing idle handler at shutdown\n");
            _NETidle[iProc].proc = NULL;
            _NETidle[iProc].data = NULL;
        }
    }

    _NetConn_uNextIdleTick = 0;
}
