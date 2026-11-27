// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock TelemetryApi: the client API for the telemetry server. Events (module id, group id,
/// timestamp, short string) are filtered and kept in a ring buffer, and sent to the server over
/// ProtoAries as a tagfield when the buffer passes a threshold or the timeout expires; also buffer
/// snapshots and server transactions.

#include <string.h>

#include "dirtydefs.h"
#include "dirtymem.h"
#include "lobbytagfield.h"
#include "protoaries.h"
#include "telemetryapi.h"
#include "platform/platform.h"

/*** Defines **********************************************************************************/

#define TELEMETRYAPI_MEMID                    ('telm')  //!< memory module id of the module state

#define TELEMETRY_SENDBUFFERSIZE              (1024)  //!< The size of the lobby send buffer
#define TELEMETRY_SENDBUFFER_EVENTSIZEMAX     ((TELEMETRY_SENDBUFFERSIZE * 4)/5) //!< This is how much space can be used by events

//! Event setup information
#define TELEMETRY_NUMEVENTS_DEFAULT           (64)     //!< Default # of events to create

//! If connected, the logger will send data to the server
//!  at specific intervals if there's an event in the buffer
#define TELEMETRY_SENDBUFFER_EVENTTIMEOUT_DEFAULT         (15*1000)   //! Default value for event sending (in milliseconds)

//! If connected, the logger will send data to the server
//!  if the buffer fills beyond this point (in percentage of the buffer size)
#define TELEMETRY_SENDBUFFER_EVENTTHRESHOLDPCT_DEFAULT   (75)         //! Default value for event sending (in buffer full %)

//! Filter macros
#define TELEMETRY_FILTERRULES_MAX             (32)        //! maximum number of filter rules to apply
#define TELEMETRY_FILTERRULES_WILDCARD        ('****')    //!< Filter rule wildcard token

//! TelemetryApi Event Buffer State macros
#define TELEMETRY_EVENTBUFFERSTATE_EMPTY          (1<<0)  //!< signifies that the buffer is empty
#define TELEMETRY_EVENTBUFFERSTATE_FULL           (1<<1)  //!< signifies that the buffer is full
#define TELEMETRY_EVENTBUFFERSTATE_SENDHALTED     (1<<2)  //!< temporarily halt sending to the server

//! This macro checks incoming event characters for validity.
#define TELEMETRY_EVENT_TOKENCHAR_VALID(cChar)  ( ((cChar >= '0') && (cChar <= '9')) || \
                                                    ((cChar >= 'A') && (cChar <= 'Z')) || \
                                                    ((cChar >= 'a') && (cChar <= 'z')) )
//! Check an entire event token
#define TELEMETRY_EVENT_TOKEN_VALID(uToken) \
        (TELEMETRY_EVENT_TOKENCHAR_VALID((char)(((uToken)>>24)&0xFF)) && \
         TELEMETRY_EVENT_TOKENCHAR_VALID((char)(((uToken)>>16)&0xFF)) && \
         TELEMETRY_EVENT_TOKENCHAR_VALID((char)(((uToken)>>8)&0xFF))  && \
         TELEMETRY_EVENT_TOKENCHAR_VALID((char)((uToken)&0xFF)))

//! This macro checks FILTER rules, which differ because they can use a wildcard.
#define TELEMETRY_FILTER_TOKENCHAR_VALID(cChar)  \
        ( (cChar == '*') || TELEMETRY_EVENT_TOKENCHAR_VALID(cChar) )

//! we allow some other characters as prepend characters in the server log
#define TELEMETRY_SERVERLOGPREPENDCHAR_VALID(cChar)  \
    ( (cChar == '+') || (cChar == '-') || (cChar == '~') || (cChar == '=') || TELEMETRY_EVENT_TOKENCHAR_VALID(cChar) )

//! we allow some non-alpha-numerics in the string - this is used by TelemetryApiEventStringFormat
#define TELEMETRY_EVENTSTRINGCHAR_VALID(cChar) \
            ( TELEMETRY_EVENT_TOKENCHAR_VALID(cChar) || \
                (cChar == '.') || \
                (cChar == '/') || \
                (cChar == '+') || \
                (cChar == '-') || \
                (cChar == '=') || \
                (cChar == '_') || \
                (cChar == '~') )

//! define the event string format we'll use to transfer the data to the server
#define TELEMETRY_EVENTSTRING_FORMAT                  ("%08X/%c/%c%c%c%c/%c%c%c%c/%s")

//! Each event entry is a maximum of this long, and will be truncated if necessary
//!                                     timestamp / prependchar / token / token / 16 byte string (NULL)
#define TELEMETRY_EVENTSTRING_LENGTH      (8   +1     +1     +1  +4  +1  +4  +1  +16             +1)

//! This calculates the number of entries we can fit into the buffer, once we know the string size
#define TELEMETRY_ENTRIESTOSEND_MAX       (TELEMETRY_SENDBUFFER_EVENTSIZEMAX / TELEMETRY_EVENTSTRING_LENGTH)

//! this is the string used when the event string (sent to TelemetryApiEvent) is NULL or 0 length
#define TELEMETRY_EVENTSTRING_EMPTY                   ("-")

//! this is the character used to denote the telemetry buffer type (character prepender)
#define TELEMETRY_EVENTSTRING_BUFFERTYPECHARACTER     ('-')

//! when an illegal character is encountered in a log message, this character will replace it
#define TELEMETRY_ILLEGALEVENTSTRINGCHAR_REPLACEMENT  ('_')

// result codes (TelemetryApiAuthent and the transaction functions)
#define TC_OKAY                0
#define TC_MISSING_PARAM       'miss'       //!< Missing parameter(s)
#define TC_INV_PARAM           'invp'       //!< Invalid parameter(s)
#define TC_BUSY                'busy'       //!< Server is busy
#define TC_NOT_CONNECTED       'econ'       //!< Client not connected

//! ProtoAries 'stat' value of an online connection (ProtoAriesStateE, private to protoaries.c)
#define PROTOARIES_STATE_ONLN  (3)

/*** Macros ***********************************************************************************/

//! Macro to provide and easy way to display the token in character format
#define TELEMETRY_LocalizerTokenPrintCharArray(uToken)  \
    (char)(((uToken)>>24)&0xFF), (char)(((uToken)>>16)&0xFF), (char)(((uToken)>>8)&0xFF), (char)((uToken)&0xFF)

/*** Type Definitions *************************************************************************/

/// Filter rule: iEnable 1=add, -1=subtract (0=empty rule); module and group id, or the wildcard
/// '****' (no partial wildcards).
typedef struct TelemetryApiFilterRuleT
{
    int iEnable;
    unsigned int uModuleID;
    unsigned int uGroupID;
} TelemetryApiFilterRuleT;

/// A registered callback and the user data passed to it.
typedef struct TelemetryApiCallbackDataT
{
    void (*pCallback)(TelemetryApiRefT *, void *);
    void *pUserData;
} TelemetryApiCallbackDataT;

/// Module state (allocated by TelemetryApiCreate with the server string, the tagfield string and the
/// event buffer behind it): ProtoAries connection, authent data (server address and port, user
/// locale, auth string), the disabled-country list, the pending transaction, the filter rules, the
/// callbacks and the event ring buffer.
struct TelemetryApiRefT
{
    ProtoAriesRefT *pAries;
    int iMemGroup;
    char strAuth[128];
    unsigned int uAddr;
    int iPort;
    int bCanConnect;
    int bFullSendPending;
    char strUserLocale[4];
    char strDisabledCountries[1024];
    int bCountryDisabled;
    int bUserDisabled;
    int bTransactionBegPending;
    void (*pTransactionBegCB)(TelemetryApiRefT *, void *, int);
    void *pTransactionBegUserData;
    unsigned int uTickStartTime;
    unsigned int uLastServerSendTime;
    char *pServerString;
    unsigned int uServerStringSize;
    char *pTagString;
    unsigned int uTagStringSize;
    char cEntryPrepender;
    char cPad1;
    char cPad2;
    char cPad3;
    unsigned int uNumFilters;
    TelemetryApiFilterRuleT Filters[32];
    TelemetryApiCallbackDataT callbacks[3];
    TelemetryApiBufferTypeE eBufferType;
    unsigned int uEventBufSize;
    unsigned int uEventHead;
    unsigned int uEventTail;
    unsigned int uEventState;
    unsigned int uEventThreshold;
    unsigned int uEventTimeout;
    TelemetryApiEventT *Events;
};

/// Header of a snapshot (TelemetryApiSnapshotSave), followed by the events.
typedef struct TelemetryApiSnapshotHeaderT
{
    unsigned int uBufferSize;
    unsigned int uEventsChecksum;
    unsigned int uNumEvents;
} TelemetryApiSnapshotHeaderT;

/*** Private Functions ************************************************************************/

/**
  \brief Trigger a callback if possible for the given callback type.
  \param pTelemetryRef  Module state.
  \param eType          Callback type to trigger.
*/
// 0x83A69638
static void _TelemetryApiTriggerCallback(TelemetryApiRefT *pTelemetryRef, TelemetryApiCBTypeE eType)
{
    // if we've got a callback for that type, call it
    if (pTelemetryRef->callbacks[eType].pCallback)
    {
        pTelemetryRef->callbacks[eType].pCallback(pTelemetryRef, pTelemetryRef->callbacks[eType].pUserData);
    }
}

/**
  \brief Wipe out all events in the buffer.
  \param pTelemetryRef  Module to wipe events in.
*/
// 0x83A6C810
static void _TelemetryApiClearEvents(TelemetryApiRefT *pTelemetryRef)
{
    if (pTelemetryRef)
    {
        pTelemetryRef->uEventHead     = 0;
        pTelemetryRef->uEventTail     = 0;
        pTelemetryRef->uEventState    |= TELEMETRY_EVENTBUFFERSTATE_EMPTY;
        pTelemetryRef->uEventState    &= (~TELEMETRY_EVENTBUFFERSTATE_FULL);
        _TelemetryApiTriggerCallback(pTelemetryRef, TELEMETRY_CBTYPE_BUFFEREMPTY);
    }
}

/**
  \brief Generate a checksum for a chunk of memory.
  \param pBuf   The buffer to check.
  \param uSize  Size of buffer to check.
  \return       Checksum.
*/
// 0x83A6C488
static unsigned int _TelemetryApiChecksum(const void *pBuf, unsigned int uSize)
{
    unsigned int uChecksum = 0;
    const char *pCharBuf = (const char *)pBuf;

    // quick calc on data
    while (uSize > 0)
    {
        uChecksum = (uChecksum * 13) + *pCharBuf;
        --uSize; pCharBuf++;
    }

    // return the value
    return(uChecksum);
}

/**
  \brief Return the current number of events in the buffer.
  \param pTelemetryRef  Module state.
  \return               Current number of events in the buffer.
*/
// 0x83A696B0
static unsigned int _TelemetryApiNumEvents(TelemetryApiRefT *pTelemetryRef)
{
    // check for errors
    if (pTelemetryRef == NULL)
        return(0);

    // first check the easy stuff
    if (pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_EMPTY)
    {
        return(0);
    }
    else if (pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_FULL)
    {
        return(pTelemetryRef->uEventBufSize);
    }
    // now do the more complex checks
    else if (pTelemetryRef->uEventTail >= pTelemetryRef->uEventHead)
    {
        // we haven't wrapped
        return((pTelemetryRef->uEventTail - pTelemetryRef->uEventHead) + 1);
    }
    else
    {
        // we have wrapped around
        return((pTelemetryRef->uEventBufSize - pTelemetryRef->uEventHead) + pTelemetryRef->uEventTail + 1);
    }
}

/**
  \brief Return 1 if the event can stay, or 0 if the event has been filtered.
  \param pTelemetryRef  Module state (contains filter rules).
  \param uModuleID      Module ID of incoming event.
  \param uGroupID       Group ID of incoming event.
  \return               1=event OK, 0=event filtered (should not be recorded).
*/
// 0x83A6B3D8
static unsigned int _TelemetryApiFilterEvent(TelemetryApiRefT *pTelemetryRef, unsigned int uModuleID, unsigned int uGroupID)
{
    TelemetryApiFilterRuleT *pRule;
    int bEnabled = 1;           // all events start out as "enabled"
    unsigned int uLoop;

    // run through the rules and determine if we can keep this event
    for (uLoop = 0; uLoop < pTelemetryRef->uNumFilters; uLoop++)
    {
        pRule = &(pTelemetryRef->Filters[uLoop]);

        // if (((the module rule is wild) OR (the module ID matches)) AND ((the group ID is wild) or (the group id matches)))
        if (((pRule->uModuleID == TELEMETRY_FILTERRULES_WILDCARD) || (pRule->uModuleID == uModuleID)) &&
            ((pRule->uGroupID  == TELEMETRY_FILTERRULES_WILDCARD) || (pRule->uGroupID  == uGroupID)))
        {
            // the rule applies, so set the flag
            bEnabled = pRule->iEnable;
        }
    }

    // remember that the rules are (+1, -1)
    //  and we need to return (0, 1)
    return((bEnabled == 1) ? 1 : 0);
}

/**
  \brief Send data to the server, reconnecting and adding the AUTH data if necessary.
  \param pTelemetryRef  Module state.
  \param iMsgType       The message code.
*/
// 0x83A69AE8
static void _TelemetryApiSendData(TelemetryApiRefT *pTelemetryRef, int iMsgType)
{
    // if ProtoAries isn't connected
    if (ProtoAriesStatus(pTelemetryRef->pAries, 'stat', NULL, 0) != PROTOARIES_STATE_ONLN)
    {
        // we're disconnected so we need to add the AUTH data to the message and reconnect
        TagFieldSetString(pTelemetryRef->pTagString, pTelemetryRef->uTagStringSize, "AUTH", pTelemetryRef->strAuth);

        // connect to the server if we aren't already
        ProtoAriesConnect(pTelemetryRef->pAries, NULL, pTelemetryRef->uAddr, pTelemetryRef->iPort);
    }

    // send the request
    ProtoAriesSend(pTelemetryRef->pAries, iMsgType, 0, pTelemetryRef->pTagString, -1);
}

/**
  \brief The meat of the sending functionality: check that it's OK to send to the telemetry
         server, package up the events (up to TELEMETRY_ENTRIESTOSEND_MAX) and send them along.
  \param pTelemetryRef  Module state.
*/
// 0x83A69790
static void _TelemetryApiTrySendToServer(TelemetryApiRefT *pTelemetryRef)
{
    unsigned int uLoop, uCurrentTime, uCurrentNumOfMessages, uCharsWritten;
    TelemetryApiEventT TempEvent;
    char *pBufPtr;

    if (pTelemetryRef == NULL)
    {
        NetPrintfCode("TelemetryApi: error - module reference is NULL\n");
        return;
    }

    // nothing is sent before TelemetryApiAuthent
    if (strlen(pTelemetryRef->strAuth) == 0)
    {
        return;
    }

    // get the time
    uCurrentTime = NetTick();

    // update the time if there's no data so the first data starts the timer
    if ((uCurrentNumOfMessages = _TelemetryApiNumEvents(pTelemetryRef)) == 0)
    {
        pTelemetryRef->uLastServerSendTime = uCurrentTime;
        return;
    }

    // check to make sure we've receieved configuration data
    if ((pTelemetryRef->uAddr == 0) || (pTelemetryRef->iPort == 0))
    {
        return;
    }

    // check to make sure we're allowed to connect
    if ((!pTelemetryRef->bCanConnect) || (pTelemetryRef->pAries == NULL))
    {
        NetPrintfCode("telemetryapi: TrySendToServer not allowed to connect; try calling TelemetryApiConnect");
        return;
    }

    // now create the string to send
    pBufPtr = pTelemetryRef->pServerString;
    for (uLoop = 0; uLoop < TELEMETRY_ENTRIESTOSEND_MAX; uLoop++)
    {
        unsigned int uServerTimeStart = pTelemetryRef->uTickStartTime/1000;
        unsigned int uCurrentLocalTime =  NetTick() / 1000;
        int iDiffTime;

        if (TelemetryApiPopFront(pTelemetryRef, &TempEvent) == NULL)
        {
            // we're out of entries to send
            break;
        }

        // send the timestamp relative to the authent time
        iDiffTime = uCurrentLocalTime - TempEvent.iTimestamp;
        TempEvent.iTimestamp = (uCurrentLocalTime - iDiffTime) - uServerTimeStart;

        uCharsWritten = ds_snzprintf(
            pBufPtr,
            TELEMETRY_EVENTSTRING_LENGTH,
            TELEMETRY_EVENTSTRING_FORMAT,
            TempEvent.iTimestamp,
            (pTelemetryRef->cEntryPrepender == 0) ? TELEMETRY_EVENTSTRING_BUFFERTYPECHARACTER : pTelemetryRef->cEntryPrepender,
            TELEMETRY_LocalizerTokenPrintCharArray(TempEvent.uModuleID),
            TELEMETRY_LocalizerTokenPrintCharArray(TempEvent.uGroupID),
            (strlen(TempEvent.strEvent) == 0) ? TELEMETRY_EVENTSTRING_EMPTY : TempEvent.strEvent );

        // increment the pointer we're writing at
        pBufPtr += uCharsWritten;

        // add a delimiter
        *pBufPtr++ = ',';
    }

    // done writing - don't forget to dump the last comma and NULL terminate
    *(pBufPtr-1) = '\0';

    // use the string buffer now as a tagfield
    pTelemetryRef->pTagString[0] = '\0';
    TagFieldSetString(pTelemetryRef->pTagString, pTelemetryRef->uTagStringSize, "STR", pTelemetryRef->pServerString);

    _TelemetryApiSendData(pTelemetryRef, '&lgr');

    NetPrintfCode("telemetryapi: sending [%u] telemetry entries to the server.\n", uLoop);

    // set the last send time to the current time
    pTelemetryRef->uLastServerSendTime = uCurrentTime;
}

/**
  \brief Get a token from a list of four characters.
  \param pChars      Character string.
  \param pDestToken  Destination token slot (set to zero on error).
  \return            0=success, -1=a NULL character, -2=an invalid character, -3=a partial
                     wildcard (only the complete wildcard '****' is acceptable).
*/
// 0x83A6ADD8
static int _TelemetryApiGetFilterTokenFromChars(const char *pChars, unsigned int *pDestToken)
{
    const char *pChar1 = pChars;
    const char *pChar2 = (pChars+1);
    const char *pChar3 = (pChars+2);
    const char *pChar4 = (pChars+3);

    // always set the destination token to 0
    *pDestToken = 0;

    // check for NULL and return error if necessary
    if ((*pChar1 == '\0') || (*pChar2 == '\0') || (*pChar3 == '\0') || (*pChar4 == '\0'))
    {
        return(-1);
    }

    // only process if there are no invalid chars
    if (TELEMETRY_FILTER_TOKENCHAR_VALID(*pChar1) && TELEMETRY_FILTER_TOKENCHAR_VALID(*pChar2) &&
       TELEMETRY_FILTER_TOKENCHAR_VALID(*pChar3) && TELEMETRY_FILTER_TOKENCHAR_VALID(*pChar4))
    {
        // process just like normal
        *pDestToken = ((unsigned int)(*pChar1) << 24) +
                      ((unsigned int)(*pChar2) << 16) +
                      ((unsigned int)(*pChar3) <<  8) +
                      ((unsigned int)(*pChar4));

        // check for invalid (partial) filter wildcards
        // if any of the characters are '*' and the token is not a complete wildcard, fail.
        if ( ((*pChar1 == '*') || (*pChar2 == '*') || (*pChar3 == '*') || (*pChar4 == '*'))
            && (*pDestToken != '****') )
        {
            return(-3);
        }

        // otherwise, everything seemingly OK - return success code
        return(0);
    }
    else
    {
        // invalid character encountered - return error
        return(-2);
    }
}

/**
  \brief Set the filter rules from the filter string (see TelemetryApiFilter).
  \param pTelemetryRef  Module state.
  \param pFilterRule    The filter rule to use.
*/
// 0x83A6A940
static void _TelemetryApiSetFilter(TelemetryApiRefT *pTelemetryRef, const char *pFilterRule)
{
    TelemetryApiFilterRuleT TempRule;
    const char *pRule = pFilterRule;
    unsigned int uToken, uDone=0;

    // define parsing states for the rules
    enum TelemetryApiFilterParseStateE
    {
        TELEMETRY_FILTERPARSE_IDLE = 0,
        TELEMETRY_FILTERPARSE_PLUSMINUS,
        TELEMETRY_FILTERPARSE_MODULEID,
        TELEMETRY_FILTERPARSE_SLASH,
        TELEMETRY_FILTERPARSE_GROUPID,
        TELEMETRY_FILTERPARSE_BUFFERFULL
    };
    enum TelemetryApiFilterParseStateE eState = TELEMETRY_FILTERPARSE_IDLE;

    // check for errors
    if (pTelemetryRef == NULL)
    {
        return;
    }

    // see if we just want to wipe out the filter rules
    if ((pFilterRule == NULL) || (strlen(pFilterRule) == 0))
    {
        pTelemetryRef->uNumFilters = 0;
        memset(pTelemetryRef->Filters, 0, sizeof(pTelemetryRef->Filters));
    }

    // otherwise, process the filters starting at zero.
    pTelemetryRef->uNumFilters = 0;
    while ((*pRule != '\0') && (!uDone))
    {
        switch (eState)
        {
        case TELEMETRY_FILTERPARSE_IDLE:
            // keep moving until we find a plus or minus
            while (*pRule != '\0')
            {
                if ((*pRule == '+') || (*pRule == '-'))
                {
                    // check to make sure we haven't run out of rule space
                    if (pTelemetryRef->uNumFilters >= TELEMETRY_FILTERRULES_MAX)
                    {
                        // we do this check here because we want to make sure
                        // there aren't any actual rules left - not just
                        // empty space, etc. at the end of the rule
                        eState = TELEMETRY_FILTERPARSE_BUFFERFULL;
                    }
                    // otherwise, continue processing
                    else
                    {
                        memset(&TempRule, 0, sizeof(TempRule));
                        eState = TELEMETRY_FILTERPARSE_PLUSMINUS;
                    }
                    break;
                }
                pRule++;
            }
            break;

        case TELEMETRY_FILTERPARSE_PLUSMINUS:
            // we've found a plus or minus.
            TempRule.iEnable = (*pRule == '+') ? 1 : -1;
            // now loop until we find a valid char (or the end of the string)
            while (*pRule != '\0')
            {
                if (TELEMETRY_FILTER_TOKENCHAR_VALID(*pRule))
                {
                    eState = TELEMETRY_FILTERPARSE_MODULEID;
                    break;
                }
                pRule++;
            }
            break;

        case TELEMETRY_FILTERPARSE_MODULEID:
            // suck in the moduleID
            if (_TelemetryApiGetFilterTokenFromChars(pRule, &uToken) == 0)
            {
                // if we got a valid token, take this rule.
                TempRule.uModuleID = uToken;
                pRule+=4;
                // find a slash (this test is always true: any character ends the search)
                while (*pRule != '\0')
                {
                    if ((*pRule != '/') || (*pRule != '\\'))
                    {
                        eState = TELEMETRY_FILTERPARSE_SLASH;
                        break;
                    }
                    pRule++;
                }
            }
            // otherwise wait for the next valid rule
            else
            {
                eState = TELEMETRY_FILTERPARSE_IDLE;
            }
            break;

        case TELEMETRY_FILTERPARSE_SLASH:
            // we've found a slash.
            // now loop until we find a valid char (or the end of the string)
            while (*pRule != '\0')
            {
                if (TELEMETRY_FILTER_TOKENCHAR_VALID(*pRule))
                {
                    eState = TELEMETRY_FILTERPARSE_GROUPID;
                    break;
                }
                pRule++;
            }
            break;

        case TELEMETRY_FILTERPARSE_GROUPID:
            // suck in the groupID
            if (_TelemetryApiGetFilterTokenFromChars(pRule, &uToken) == 0)
            {
                // if we got a valid token, take this rule.
                TempRule.uGroupID = uToken;
                pRule+=4;
                // copy the TempRule to the permanent rules
                memcpy(&(pTelemetryRef->Filters[pTelemetryRef->uNumFilters]), &TempRule, sizeof(TempRule));
                pTelemetryRef->uNumFilters++;
                // find a possible next entry
                while (*pRule != '\0')
                {
                    if ((*pRule == ','))
                    {
                        // move past the comma and start over
                        pRule++;
                        eState = TELEMETRY_FILTERPARSE_IDLE;
                        break;
                    }
                    pRule++;
                }
            }
            // otherwise wait for the next valid rule
            else
            {
                eState = TELEMETRY_FILTERPARSE_IDLE;
            }
            break;

        case TELEMETRY_FILTERPARSE_BUFFERFULL:
            // the filter buffer is full
            NetPrintfCode("Too many server rules.  Remaining rules dropped: [%s]\n", pRule);
            uDone=1;
            break;
        }
    }

    // done
    return;
}

/**
  \brief Apply the current filter rules to all of the entries in the event buffer: drop the
         filtered entries and close the gaps.
  \param pTelemetryRef  Module state.
*/
// 0x83A6B180
static void _TelemetryApiEventBufferApplyFilter(TelemetryApiRefT *pTelemetryRef)
{
    TelemetryApiEventT *pEvent;
    unsigned int uLoop, uEntry, uCopyToSlot, bKeptAnEntry = 0, bKilledAnEntry = 0;

    // first loop through all the entries and wipe out the ones which don't apply
    uCopyToSlot = pTelemetryRef->uEventBufSize;
    uEntry      = pTelemetryRef->uEventHead;
    for (uLoop = 0; uLoop < pTelemetryRef->uEventBufSize; uLoop++)
    {
        pEvent = &(pTelemetryRef->Events[uEntry]);
        if (_TelemetryApiFilterEvent(pTelemetryRef, pEvent->uModuleID, pEvent->uGroupID) == 0)
        {
            // wipe out this event
            if (uCopyToSlot == pTelemetryRef->uEventBufSize)
                uCopyToSlot = uEntry;
            bKilledAnEntry = 1;
            // this makes it easier to see the wiped out event (debug build)
            memset(pEvent, 0, sizeof(*pEvent));
        }
        else
        {
            // the event is OK, but we might need to move it
            if (uCopyToSlot != pTelemetryRef->uEventBufSize)
            {
                memcpy(&(pTelemetryRef->Events[uCopyToSlot]), pEvent, sizeof(TelemetryApiEventT));
                uCopyToSlot++;
                if (uCopyToSlot == pTelemetryRef->uEventBufSize)
                    uCopyToSlot = 0;
                // this makes it easier to see the wiped out event (debug build)
                memset(pEvent, 0, sizeof(*pEvent));
            }
            bKeptAnEntry = 1;
        }

        // and determine if we are done
        if (uEntry == pTelemetryRef->uEventTail)
        {
            // done
            break;
        }
        else
        {
            //continue processing
            uEntry++;
            // handle the wrap-around case
            if (uEntry == pTelemetryRef->uEventBufSize)
                uEntry = 0;
        }
    }

    // the head pointer hasn't changed, but the tail pointer might have
    if (bKilledAnEntry)
    {
        // if we killed an entry, we're definitely not full
        pTelemetryRef->uEventState &= (~TELEMETRY_EVENTBUFFERSTATE_FULL);
        // and the tail pointer has changed
        //  (to the entry previous to the "copy to slot")
        if (uCopyToSlot == 0)
            uCopyToSlot = pTelemetryRef->uEventBufSize;
        uCopyToSlot--;
        pTelemetryRef->uEventTail = uCopyToSlot;
    }

    // check for empty
    if (bKeptAnEntry == 0)
    {
        pTelemetryRef->uEventTail = pTelemetryRef->uEventHead = 0;
        pTelemetryRef->uEventState |= TELEMETRY_EVENTBUFFERSTATE_EMPTY;
        _TelemetryApiTriggerCallback(pTelemetryRef, TELEMETRY_CBTYPE_BUFFEREMPTY);
    }
}

/**
  \brief Compare the user's locale with the list of disabled locales to determine if the current
         user's logging should be disabled.
  \param pTelemetryRef  Module state.
*/
// 0x83A692A0
static void _TelemetryApiSetCountryDisabledFlag(TelemetryApiRefT *pTelemetryRef)
{
    char *pCountry = pTelemetryRef->strDisabledCountries;
    char strCountry[3];

    if (strlen(pTelemetryRef->strUserLocale) == 0)
    {
        // user locale hasn't been set so there is nothing to check.
        NetPrintfCode("telemetryapi: user locale has not been set.\n");
        pTelemetryRef->bCountryDisabled = FALSE;
        return;
    }

    while ((pCountry != NULL) && (*pCountry != 0))
    {
        // get the next country
        TagFieldGetString(pCountry, strCountry, sizeof(strCountry), "");

        // compare to our country
        if (ds_strnicmp(pTelemetryRef->strUserLocale, strCountry, 2) == 0)
        {
            NetPrintfCode("telemetryapi: user locale found in list of disabled countries; telemetry is disabled.\n");
            pTelemetryRef->bCountryDisabled = TRUE;
            return;
        }

        // move to the next country in the list
        pCountry += 3;
    }

    // if we made it through the list without returning then set to false.
    NetPrintfCode("telemetryapi: user locale is not restricted.\n");
    pTelemetryRef->bCountryDisabled = FALSE;
    return;
}

/**
  \brief Look at the 'halt' control, the disabled countries set with 'cdbl' and the user enable
         flag set with 'unbl' to determine whether or not we can send telemetry to the server.
  \param pTelemetryRef  Module state.
  \return               0=we cannot send, 1=we can send.
*/
// 0x83A69B98
static int _TelemetryApiCanSendTelemetry(TelemetryApiRefT *pTelemetryRef)
{
    if ((pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_SENDHALTED) ||
        (pTelemetryRef->bCountryDisabled == TRUE) ||
        (pTelemetryRef->bUserDisabled == TRUE))
    {
        return(0);
    }

    return(1);
}

/**
  \brief Get message data from ProtoAries if we have a ProtoAries reference.
  \param pTelemetryRef  Module state.
  \param pKind          [out] The message kind from ProtoAries.
  \param pCode          [out] The message code from ProtoAries.
  \param pData          [out] The message data from ProtoAries.
  \return               -1 if there is no ProtoAries connection, else the ProtoAriesPeek result.
*/
// 0x83A69C00
static int _TelemetryApiGetMessage(TelemetryApiRefT *pTelemetryRef, int *pKind, int *pCode, char **pData)
{
    int iRetVal;

    if (pTelemetryRef->pAries == NULL)
    {
        return(-1);
    }

    iRetVal = ProtoAriesPeek(pTelemetryRef->pAries, pKind, pCode, pData);
    if (iRetVal >= 0)
    {
        ProtoAriesRecv(pTelemetryRef->pAries, NULL, NULL, NULL, 0);
    }

    return iRetVal;
}

/*** Public Functions *************************************************************************/

/**
  \brief Create a new instance of the telemetry module.
  \param uNumEvents   Number of events to use (0=use default).
  \param eBufferType  Type of buffer to use.
  \return             State pointer (pass to other functions), NULL=failed.
*/
// 0x83A68E50
TelemetryApiRefT *TelemetryApiCreate(unsigned int uNumEvents, TelemetryApiBufferTypeE eBufferType)
{
    TelemetryApiRefT *pTelemetryRef;
    int iMemGroup;
    unsigned int uMemAllocSize;

    // query current mem group data
    iMemGroup = DirtyMemGroupQuery();

    NetPrintfCode("telemetryapi: create %d events buffertype %d\n", uNumEvents, eBufferType);

    // calculate the size for the contiguous block of memory to allocate, and allocate
    uNumEvents = ((uNumEvents==0) ? TELEMETRY_NUMEVENTS_DEFAULT : uNumEvents);
    uMemAllocSize = sizeof(TelemetryApiRefT);                    // for the TelemetryApiRefT control structure
    uMemAllocSize += (uNumEvents * sizeof(TelemetryApiEventT));  // for the event buffer
    uMemAllocSize += TELEMETRY_SENDBUFFERSIZE;                   // for the string used to format data
    uMemAllocSize += TELEMETRY_SENDBUFFERSIZE;                   // for the tagfield string used for comm
    pTelemetryRef = (TelemetryApiRefT *)DirtyMemAlloc(uMemAllocSize, TELEMETRYAPI_MEMID, iMemGroup);
    if (pTelemetryRef != NULL)
    {
        memset(pTelemetryRef, 0, uMemAllocSize);
        pTelemetryRef->iMemGroup         = iMemGroup;
        pTelemetryRef->pServerString     = ((char *)(pTelemetryRef) + sizeof(TelemetryApiRefT));
        pTelemetryRef->uServerStringSize = TELEMETRY_SENDBUFFERSIZE;
        pTelemetryRef->pTagString        = (char *)(pTelemetryRef->pServerString + pTelemetryRef->uServerStringSize);
        pTelemetryRef->uTagStringSize    = TELEMETRY_SENDBUFFERSIZE;
        pTelemetryRef->Events            = (TelemetryApiEventT *)(pTelemetryRef->pTagString + pTelemetryRef->uTagStringSize);
        pTelemetryRef->uEventBufSize     = uNumEvents;
        pTelemetryRef->eBufferType       = eBufferType;
        pTelemetryRef->uEventState       = TELEMETRY_EVENTBUFFERSTATE_EMPTY | TELEMETRY_EVENTBUFFERSTATE_SENDHALTED;
        pTelemetryRef->uEventTimeout     = TELEMETRY_SENDBUFFER_EVENTTIMEOUT_DEFAULT;
        pTelemetryRef->uEventThreshold   = (uNumEvents * TELEMETRY_SENDBUFFER_EVENTTHRESHOLDPCT_DEFAULT) / 100;
    }

    // return reference pointer
    return(pTelemetryRef);
}

/**
  \brief Destroy an existing client (disconnecting first if still connected).
  \param pTelemetryRef  Module reference pointer.
*/
// 0x83A68FF8
void TelemetryApiDestroy(TelemetryApiRefT *pTelemetryRef)
{
    NetPrintfCode("telemetryapi: destroy [0x%08x]\n", pTelemetryRef);

    // shutdown the ProtoAries connection if we haven't already
    if (pTelemetryRef->pAries != NULL)
    {
        // we haven't disconnected!  do that now.
        NetPrintfCode("telemetryapi: Warning - Destroy called before Disconnecting.  Calling Disconnect automatically.\n");
        TelemetryApiDisconnect(pTelemetryRef);
    }

    // done with memory
    DirtyMemFree(pTelemetryRef, TELEMETRYAPI_MEMID, pTelemetryRef->iMemGroup);
}

/**
  \brief Disconnect from the telemetry server (flushing the buffer to it first).
  \param pTelemetryRef  Module reference pointer.
*/
// 0x83A69068
void TelemetryApiDisconnect(TelemetryApiRefT *pTelemetryRef)
{
    NetPrintfCode("telemetryapi: disconnect [0x%08x]\n", pTelemetryRef);

    // force an upload of data from the buffer (flush it to the server)
    pTelemetryRef->uLastServerSendTime = 0;
    TelemetryApiUpdate(pTelemetryRef);

    // flag that we are no longer allowed to connect
    pTelemetryRef->bCanConnect = FALSE;

    if (pTelemetryRef->pAries)
    {
        // Disconnect socket
        ProtoAriesUnconnect(pTelemetryRef->pAries);

        // done with protocol
        ProtoAriesDestroy(pTelemetryRef->pAries);
        pTelemetryRef->pAries = NULL;
    }
}

/**
  \brief Set up the request to authenticate the user with the server, from the authent string
         "address,port,locale,auth".
  \param pTelemetryRef  Reference pointer.
  \param pAuth          Authorization string.
  \return               TC_OKAY, or TC_MISSING_PARAM when a part is missing.
*/
// 0x83A690F0
int TelemetryApiAuthent(TelemetryApiRefT *pTelemetryRef, const char *pAuth)
{
    const char *pDelimiter;
    char *pEnd;

    NetPrintfCode("telemetryapi: AuthEnt [0x%08x] (%s)\n", pTelemetryRef, pAuth);

    // extract address
    pTelemetryRef->uAddr = TagFieldGetAddress(pAuth, 0);

    // extract port
    pDelimiter = strchr(pAuth, ',');
    if (pDelimiter == NULL)
    {
        NetPrintfCode("telemetryapi: AuthEnt data does not contain port number\n");
        return(TC_MISSING_PARAM);
    }
    else
    {
        pTelemetryRef->iPort = TagFieldGetNumber(pDelimiter+1, 0);
    }

    // extract the user's locality
    pDelimiter = strchr(pDelimiter+1, ',');
    if (pDelimiter == NULL)
    {
        NetPrintfCode("telemetryapi: AuthEnt data does not contain user locale\n");
        return(TC_MISSING_PARAM);
    }
    else
    {
        // just get the 3rd and 4th characters of the string as this contains the country code
        TagFieldGetString(pDelimiter+3, pTelemetryRef->strUserLocale, sizeof(pTelemetryRef->strUserLocale), "");

        // end the locale string at the right spot.
        pEnd = strchr(pTelemetryRef->strUserLocale,',');
        if (pEnd != NULL)
        {
            *pEnd = 0;
        }

        // set the country disabled flag appropriately
        _TelemetryApiSetCountryDisabledFlag(pTelemetryRef);
    }

    // save authent
    pDelimiter = strchr(pDelimiter+1, ',');
    if (pDelimiter == NULL)
    {
        NetPrintfCode("telemetryapi: AuthEnt data does not contain auth string\n");
        return(TC_MISSING_PARAM);
    }
    else
    {
        TagFieldGetString(pDelimiter+1, pTelemetryRef->strAuth, sizeof(pTelemetryRef->strAuth), "");

        // register the time we received the Authentication string - all events are
        // logged as a offset of this time.
        pTelemetryRef->uTickStartTime = NetTick();
    }

    // return local result
    return(TC_OKAY);
}

/**
  \brief Perform needed background processing: ProtoAries messages (send results, transaction
         ids), the full-send callback, and a send when the buffer passed its threshold or the
         oldest data timed out.
  \param pTelemetryRef  Module reference pointer.
*/
// 0x83A693B8
void TelemetryApiUpdate(TelemetryApiRefT *pTelemetryRef)
{
    int iKind;
    int iCode;
    char *pData;
    unsigned int uCurrentTime, uCurrentNumOfMessages;

    if ((!pTelemetryRef->bCanConnect) || (pTelemetryRef->pAries == NULL))
    {
        // we can't do anything right now
        return;
    }

    // give time to aries
    ProtoAriesUpdate(pTelemetryRef->pAries);

    // while there are messages in the queue
    while (_TelemetryApiGetMessage(pTelemetryRef, &iKind, &iCode, &pData) >= 0)
    {
        switch (iKind)
        {
            case '&lgr':
                {
                    if (iCode == 0)
                    {
                        // the send was successful
                        NetPrintfCode("telemetryapi: TelemetryApi successfully completed send of telemetry data to server.\n");
                    }
                    else
                    {
                        // failed send - error recovery
                        NetPrintfCode("telemetryapi: TelemetryApi failed to send data to the telemetry server, result code '%c%c%c%c'\n",
                            (char)(iCode >> 24), (char)(iCode >> 16), (char)(iCode >> 8), (char)iCode);
                    }

                    if (_TelemetryApiNumEvents(pTelemetryRef) != 0)
                    {
                        // try sending again, in case there's more data
                        _TelemetryApiTrySendToServer(pTelemetryRef);
                    }
                }
                break;

            case '&beg':
                {
                    int iTransactionId;

                    // read the transaction id out of the response
                    iTransactionId = TagFieldGetNumber(TagFieldFind(pData, "IDENT"), -1);

                    // make sure the callback is valid
                    if ((pTelemetryRef->bTransactionBegPending) && (pTelemetryRef->pTransactionBegCB != NULL))
                    {
                        // return the transaction id to the caller
                        pTelemetryRef->bTransactionBegPending = FALSE;
                        pTelemetryRef->pTransactionBegCB(pTelemetryRef, pTelemetryRef->pTransactionBegUserData, iTransactionId);
                    }
                }
                break;
        }
    }

    // determine if we've just completed a full send
    if ((pTelemetryRef->bFullSendPending) &&
        (_TelemetryApiNumEvents(pTelemetryRef) == 0) &&
        (ProtoAriesStatus(pTelemetryRef->pAries, 'obuf', NULL, 0) == 0))
    {
        pTelemetryRef->bFullSendPending = FALSE;
        // if we're done sending everything, trigger the "I sent everything" callback
        _TelemetryApiTriggerCallback(pTelemetryRef, TELEMETRY_CBTYPE_FULLSENDCOMPLETE);
    }

    // be sure the send isn't disabled
    if (!_TelemetryApiCanSendTelemetry(pTelemetryRef))
    {
        return;
    }

    // get the time
    uCurrentTime = NetTick();
    uCurrentNumOfMessages = _TelemetryApiNumEvents(pTelemetryRef);

    // check sending conditions -
    // see if the buffer is 3/4 full
    // or the data in it is older than the timeout value.
    if ( (uCurrentNumOfMessages < pTelemetryRef->uEventThreshold) &&
        ((uCurrentTime - pTelemetryRef->uLastServerSendTime) <= pTelemetryRef->uEventTimeout) )
    {
        // no send just yet
    }
    else
    {
        // then check to see if we should send to the server
        _TelemetryApiTrySendToServer(pTelemetryRef);
    }
}

/**
  \brief Print a telemetry event.
  \param pEvent     Event reference.
  \param uEventNum  Event number to print.
*/
// 0x83A69CA0
void TelemetryApiEventPrint(TelemetryApiEventT *pEvent, unsigned int uEventNum)
{
    if (pEvent == NULL)
    {
        NetPrintfCode("\t[----][    /    ][ts:        ][ %16s ]\n", "<NULL PTR>");
    }
    else if ((pEvent->uGroupID == 0) && (pEvent->uModuleID == 0))
    {
        NetPrintfCode("\t[%04u][    /    ][ts:        ][ %16s ]\n", uEventNum, "<no entry>");
    }
    else if (pEvent->strEvent[0] == '\0')
    {
        NetPrintfCode("\t[%04u][%c%c%c%c/%c%c%c%c][ts:%08X][ %16s ]\n", uEventNum,
            TELEMETRY_LocalizerTokenPrintCharArray(pEvent->uModuleID),
            TELEMETRY_LocalizerTokenPrintCharArray(pEvent->uGroupID),
            pEvent->iTimestamp, "<empty string>");
    }
    else
    {
        NetPrintfCode("\t[%04u][%c%c%c%c/%c%c%c%c][ts:%08X][ %16s ]\n", uEventNum,
            TELEMETRY_LocalizerTokenPrintCharArray(pEvent->uModuleID),
            TELEMETRY_LocalizerTokenPrintCharArray(pEvent->uGroupID),
            pEvent->iTimestamp, pEvent->strEvent);
    }
}

/**
  \brief Print all telemetry events.
  \param pTelemetryRef  Module reference.
*/
// 0x83A69F08
void TelemetryApiEventsPrint(TelemetryApiRefT *pTelemetryRef)
{
    unsigned int uLoop;

    if (pTelemetryRef)
    {
        for (uLoop = 0; uLoop < pTelemetryRef->uEventBufSize; uLoop++)
        {
            TelemetryApiEventPrint(&(pTelemetryRef->Events[uLoop]), uLoop);
        }
    }
}

/**
  \brief Print the filter rules.
  \param pTelemetryRef  Module reference.
*/
// 0x83A69F90
void TelemetryApiFiltersPrint(TelemetryApiRefT *pTelemetryRef)
{
    unsigned int uLoop;
    char cEnable;
    const TelemetryApiFilterRuleT *pRule;

    if (pTelemetryRef)
    {
        // print all the filter rules
        for (uLoop = 0; uLoop < pTelemetryRef->uNumFilters; uLoop++)
        {
            pRule = &(pTelemetryRef->Filters[uLoop]);
            switch (pRule->iEnable)
            {
            case  1:    cEnable = '+';  break;
            case -1:    cEnable = '-';  break;
            default:    cEnable = '?';
            }
            NetPrintfCode("\t[%02u][ %c %c%c%c%c / %c%c%c%c ]\n", uLoop, cEnable,
                TELEMETRY_LocalizerTokenPrintCharArray(pRule->uModuleID),
                TELEMETRY_LocalizerTokenPrintCharArray(pRule->uGroupID));
        }
    }
}

/**
  \brief Register a callback. Only one callback per type: a new callback replaces the old one;
         a NULL function pointer cancels the callback for a type.
  \param pTelemetryRef  Module state.
  \param eType          The event type we're registering a callback for.
  \param pCallback      Callback pointer, NULL to cancel a callback for a type.
  \param pUserData      User data field to send with the callback.
*/
// 0x83A6A140
void TelemetryApiSetCallback(TelemetryApiRefT *pTelemetryRef, TelemetryApiCBTypeE eType, TelemetryApiCallbackT *pCallback, void *pUserData)
{
    NetPrintfCode("telemetryapi: setcallback [0x%08x] type=%d callback=[0x%08x]\n", pTelemetryRef, eType, pCallback);

    // check for errors
    if (pTelemetryRef == NULL)
        return;

    // assign the callback if possible
    if (eType < TELEMETRY_CBTYPE_TOTAL)
    {
        pTelemetryRef->callbacks[eType].pCallback = pCallback;
        pTelemetryRef->callbacks[eType].pUserData = pUserData;
    }
    else
    {
        NetPrintfCode("TelemetryApi: Unhandled telemtry callback type [%d]\n", (int)eType);
    }
}

/**
  \brief "Connect" the API to the telemetry server so data can be uploaded: create the
         ProtoAries session in the module's memory group.
  \param pTelemetryRef  Module state.
  \return               TRUE if we can now connect, FALSE if not.
*/
// 0x83A6A1E8
int TelemetryApiConnect(TelemetryApiRefT *pTelemetryRef)
{
    NetPrintfCode("telemetryapi: connect [0x%08x]\n", pTelemetryRef);

    // create virtual session handler
    DirtyMemGroupEnter(pTelemetryRef->iMemGroup);
    pTelemetryRef->pAries = ProtoAriesCreate(8192);
    DirtyMemGroupLeave();

    // if Aries creation fails, bail
    if (pTelemetryRef->pAries == NULL)
    {
        return(FALSE);
    }

    // note that it is now okay to connect
    pTelemetryRef->bCanConnect = TRUE;
    return(TRUE);
}

/**
  \brief Return telemetry information.
  \param pTelemetryRef  Module state.
  \param iSelect        Output selector: 'ctry' telemetry enabled based on locale, 'locl' copy the
                        user locale into pBuf (negative=error), 'evth'/'evtt' event buffer head/tail,
                        'full'/'mpty'/'halt' 1 if full/empty/sending halted, 'maxe' maximum number of
                        events, 'mflt'/'nflt' maximum/current number of filter rules, 'nabl' can
                        telemetry be sent, 'nume' current number of events, 'ssiz' maximum
                        snapshot size, 'time' timeout for sending data (milliseconds).
  \param pBuf           [out] Pointer to output buffer.
  \param iBufSize       Size of output buffer.
  \return               Selector specific (-1 for an unknown selector).
*/
// 0x83A6A268
int TelemetryApiStatus(TelemetryApiRefT *pTelemetryRef, int iSelect, void *pBuf, int iBufSize)
{
    // there are no states which allow the pTelemetryRef to be set to NULL
    // so return an error condition
    if (pTelemetryRef == NULL)
    {
        return(-1);
    }

    switch (iSelect)
    {
        case 'maxe':    return((int)pTelemetryRef->uEventBufSize);
        case 'nume':    return((int)_TelemetryApiNumEvents(pTelemetryRef));
        case 'full':    return((int)(pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_FULL)  ? 1 : 0);
        case 'mpty':    return((int)(pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_EMPTY) ? 1 : 0);
        case 'halt':    return((int)(pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_SENDHALTED) ? 1 : 0);
        case 'nflt':    return((int)pTelemetryRef->uNumFilters);
        case 'mflt':    return((int)TELEMETRY_FILTERRULES_MAX);
        case 'evth':    return((int)pTelemetryRef->uEventHead);
        case 'evtt':    return((int)pTelemetryRef->uEventTail);
        case 'time':    return((int)pTelemetryRef->uEventTimeout);
        case 'nabl':    return(_TelemetryApiCanSendTelemetry(pTelemetryRef));
        case 'ssiz':    return(sizeof(TelemetryApiSnapshotHeaderT) + (sizeof(TelemetryApiEventT) * pTelemetryRef->uEventBufSize));
        case 'ctry':    return(!pTelemetryRef->bCountryDisabled);
        case 'locl':
        {
            if ((pBuf != NULL) && (pTelemetryRef->strUserLocale[0] != '\0'))
            {
                ds_strnzcpy((char *)pBuf, pTelemetryRef->strUserLocale, iBufSize);
                return(0);
            }
            break;
        }
    }

    // unhandled
    return(-1);
}

/**
  \brief TelemetryApi control function. Different selectors control different behaviors.
  \param pTelemetryRef  Module ref.
  \param iKind          Control selector: 'cdbl' list of countries for which telemetry is
                        disabled (pValue), 'halt' temporarily halt sending to the server
                        (0=not halted, ok to send), 'logc' prepend all entries in the server log
                        with the character (char)iValue, 'thrs' set the threshold for sending data
                        (in percentage, 0..100), 'time' set the timeout for sending data
                        (milliseconds), 'unbl' whether or not the user is enabled for telemetry
                        (0=disabled, 1=enabled).
  \param iValue         Selector-specific data.
  \param pValue         Selector-specific data.
  \return               Selector-specific.
*/
// 0x83A6A550
int TelemetryApiControl(TelemetryApiRefT *pTelemetryRef, int iKind, int iValue, void *pValue)
{
    int iReturn = 0;

    // there's nothing we can set without a logger reference,
    //  so this is an error
    if (pTelemetryRef == NULL)
    {
        return(iReturn);
    }

    NetPrintfCode("telemetryapi: control [0x%08x] %c%c%c%c %d\n", pTelemetryRef,
        (char)(iKind >> 24), (char)(iKind >> 16), (char)(iKind >> 8), (char)iKind, iValue);

    switch (iKind)
    {
        case 'cdbl':
            if (pValue != NULL)
            {
                // store the list of countries
                strncpy(pTelemetryRef->strDisabledCountries, (const char *)pValue, sizeof(pTelemetryRef->strDisabledCountries));

                // compute the value of the disabled flag
                _TelemetryApiSetCountryDisabledFlag(pTelemetryRef);
            }
            break;
        case 'halt':
            if (iValue == 0)
            {
                NetPrintfCode("telemetryapi: telemetry has been un-halted.\n");
                pTelemetryRef->uEventState &= (~TELEMETRY_EVENTBUFFERSTATE_SENDHALTED);
            }
            else
            {
                NetPrintfCode("telemetryapi: telemetry has been halted.\n");
                pTelemetryRef->uEventState |= TELEMETRY_EVENTBUFFERSTATE_SENDHALTED;
            }
            break;
        case 'logc':
            if (iValue == 0)
            {
                pTelemetryRef->cEntryPrepender = 0;
            }
            else if (TELEMETRY_SERVERLOGPREPENDCHAR_VALID((char)iValue))
            {
                pTelemetryRef->cEntryPrepender = (char)(iValue);
            }
            else
            {
                NetPrintfCode("Illegal prepend character [%c]\n", (char)(iValue));
                iReturn = -1;
            }
            break;
        case 'time':
            if (iValue >= 0)
            {
                pTelemetryRef->uEventTimeout = (unsigned int)iValue;
            }
            break;
        case 'thrs':
            if ((iValue <= 100) && (iValue >= 0))
            {
                pTelemetryRef->uEventThreshold = (pTelemetryRef->uEventBufSize * ((unsigned int)(iValue))) / 100;
            }

            // we've gotta have at least one event to send to the server
            if (pTelemetryRef->uEventThreshold == 0)
            {
                pTelemetryRef->uEventThreshold++;
            }
            break;
        case 'unbl':
            // store the user setting
            if (iValue > 0)
            {
                NetPrintfCode("telemetryapi: telemetry user-setting set to enabled.\n");
                pTelemetryRef->bUserDisabled = FALSE;
            }
            else
            {
                NetPrintfCode("telemetryapi: telemetry user-setting set to disabled; telemetry data is suspended.\n");
                pTelemetryRef->bUserDisabled = TRUE;
            }
            break;
    }

    return(iReturn);
}

/**
  \brief Set up the filtering rule, typically coming in from the news file, and apply it to the
         events already in the buffer. A NULL string removes all filters.
  \param pTelemetryRef  Module state.
  \param pFilterRule    The filter rule to use: "<+/-><moduleID>/<groupID>," entries; module and
                        group ids use [0..9, A..Z, a..z] or the full wildcard '****' (no partial
                        wildcards), e.g. "+XXXX/XXXX, -XXXX/XXXX".
*/
// 0x83A6A8F8
void TelemetryApiFilter(TelemetryApiRefT *pTelemetryRef, const char *pFilterRule)
{
    // check for errors
    if (pTelemetryRef == NULL)
        return;

    // set the filter rule
    _TelemetryApiSetFilter(pTelemetryRef, pFilterRule);

    // finally apply the rule to all the entries already in the buffer
    _TelemetryApiEventBufferApplyFilter(pTelemetryRef);
}

/**
  \brief Log an event string to the local buffer, to be sent to the telemetry server later. The
         module and group ids must be valid tokens and the event must pass the filter rules;
         invalid characters in the event string are replaced.
  \param pTelemetryRef  Module state.
  \param uModuleID      The module ID in which the event occurred.
  \param uGroupID       Group within the module where the event occurred.
  \param pEvent         Action string to be logged (null terminated).
*/
// 0x83A6B4E0
void TelemetryApiEvent(TelemetryApiRefT *pTelemetryRef, unsigned int uModuleID, unsigned int uGroupID, const char *pEvent)
{
    NetPrintfCode("telemetryapi: event [0x%08x] %c%c%c%c/%c%c%c%c %s\n", pTelemetryRef,
        (char)(uModuleID >> 24), (char)(uModuleID >> 16), (char)(uModuleID >> 8), (char)uModuleID,
        (char)(uGroupID >> 24), (char)(uGroupID >> 16), (char)(uGroupID >> 8), (char)uGroupID,
        pEvent);

    // check to make sure we have a valid telemetry pointer
    if (pTelemetryRef == NULL)
    {
        // print an error message and return.
        NetPrintfCode("WARNING: TelemetryApiEvent() - must provide a valid telemetry pointer with the event.  No event logged.\n");
        return;
    }

    // to be successfully added to the internal buffer, three conditions must be met
    //    1. must have a valid module ID
    //    2. must have a valid group ID
    //    3. must not be currently disabled by any filter rules
    if (TELEMETRY_EVENT_TOKEN_VALID(uModuleID) &&
        TELEMETRY_EVENT_TOKEN_VALID(uGroupID) &&
        (_TelemetryApiFilterEvent(pTelemetryRef, uModuleID, uGroupID) == 1))
    {
        TelemetryApiEventT NewEvent;
        memset(&NewEvent, 0, sizeof(NewEvent));

        // if we have a legal event, log it
        if (pEvent)
        {
            unsigned int uLoop;
            char cTemp;

            // copy all the valid characters, replacing the invalid ones with the
            // specified replacement character, and leaving room for a NULL terminator
            for (uLoop = 0; uLoop < (TELEMETRY_EVENTSTRINGSIZE_DEFAULT - 1); uLoop++)
            {
                cTemp = *pEvent++;
                if (cTemp == '\0')
                {
                    // first do the easy check - are we out?
                    break;
                }
                else if (!TELEMETRY_EVENTSTRINGCHAR_VALID(cTemp))
                {
                    // if it's illegal, replace it
                    cTemp = TELEMETRY_ILLEGALEVENTSTRINGCHAR_REPLACEMENT;
                }
                // now copy it to the new buffer
                NewEvent.strEvent[uLoop] = cTemp;
            }
        }

        // copy in the module and group
        NewEvent.uModuleID = uModuleID;
        NewEvent.uGroupID  = uGroupID;

        // set the timestamp: the local time in seconds, sent relative to the authent time
        NewEvent.iTimestamp = NetTick()/1000;

        // finally add the new event to the buffer
        TelemetryApiPushBack(pTelemetryRef, &NewEvent);
    }
}

/**
  \brief Remove an entry from the front of the buffer (typically the oldest entry), if possible.
  \param pTelemetryRef  Module state.
  \param pEvent         Buffer to store the popped event, NULL if not needed.
  \return               pEvent, or NULL if no entry was popped.
*/
// 0x83A6BC80
TelemetryApiEventT *TelemetryApiPopFront(TelemetryApiRefT *pTelemetryRef, TelemetryApiEventT *pEvent)
{
    TelemetryApiEventT *pPoppedEvent;

    // this is an externally-exposed function, so check for errors
    if (pTelemetryRef == NULL)
        return(NULL);

    // see if we're already empty
    if (pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_EMPTY)
        return(NULL);

    // mark the buffer as "not full"
    pTelemetryRef->uEventState &= (~TELEMETRY_EVENTBUFFERSTATE_FULL);

    // remove something from the buffer
    pPoppedEvent = &(pTelemetryRef->Events[pTelemetryRef->uEventHead]);
    if (pEvent)
    {
        // copy the popped entry into the destination buffer if one was provided
        memcpy(pEvent, pPoppedEvent, sizeof(*pEvent));
    }

    // see if the buffer is empty
    if (pTelemetryRef->uEventTail == pTelemetryRef->uEventHead)
    {
        pTelemetryRef->uEventState |= TELEMETRY_EVENTBUFFERSTATE_EMPTY;
        _TelemetryApiTriggerCallback(pTelemetryRef, TELEMETRY_CBTYPE_BUFFEREMPTY);
    }
    else
    {
        // adjust the head pointer
        pTelemetryRef->uEventHead++;
        if (pTelemetryRef->uEventHead == pTelemetryRef->uEventBufSize)
            pTelemetryRef->uEventHead = 0;
    }

    // return the event pointer, NULL or not
    return(pEvent);
}

/**
  \brief Remove an entry from the back of the buffer (typically the newest entry), if possible.
  \param pTelemetryRef  Module state.
  \param pEvent         Buffer to store the popped event, NULL if not needed.
  \return               pEvent, or NULL if no entry was popped.
*/
// 0x83A6BDB0
TelemetryApiEventT *TelemetryApiPopBack(TelemetryApiRefT *pTelemetryRef, TelemetryApiEventT *pEvent)
{
    TelemetryApiEventT *pPoppedEvent;

    // this is an externally-exposed function, so check for errors
    if (pTelemetryRef == NULL)
        return(NULL);

    // see if we're already empty
    if (pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_EMPTY)
        return(NULL);

    // mark the buffer as "not full"
    pTelemetryRef->uEventState &= (~TELEMETRY_EVENTBUFFERSTATE_FULL);

    // remove something from the buffer
    pPoppedEvent = &(pTelemetryRef->Events[pTelemetryRef->uEventTail]);
    if (pEvent)
    {
        // copy the popped entry into the destination buffer if one was provided
        memcpy(pEvent, pPoppedEvent, sizeof(*pEvent));
    }

    // see if the buffer is empty
    if (pTelemetryRef->uEventTail == pTelemetryRef->uEventHead)
    {
        pTelemetryRef->uEventState |= TELEMETRY_EVENTBUFFERSTATE_EMPTY;
        _TelemetryApiTriggerCallback(pTelemetryRef, TELEMETRY_CBTYPE_BUFFEREMPTY);
    }
    else
    {
        // adjust the tail pointer
        if (pTelemetryRef->uEventTail == 0)
            pTelemetryRef->uEventTail = pTelemetryRef->uEventBufSize;
        pTelemetryRef->uEventTail--;
    }

    // return the event pointer, NULL or not
    return(pEvent);
}

/**
  \brief Push an entry onto the front of the buffer (where the oldest entries live), if possible.
         Nothing is added to a full "fill and stop" buffer; a full circular buffer drops its newest
         entry.
  \param pTelemetryRef  Module state.
  \param pEvent         Event to push.
  \return               0=success, TELEMETRY_ERROR_UNKNOWN or TELEMETRY_ERROR_BUFFERFULL.
*/
// 0x83A6BED8
int TelemetryApiPushFront(TelemetryApiRefT *pTelemetryRef, const TelemetryApiEventT *pEvent)
{
    // this is an externally-exposed function, so check for errors
    if ((pTelemetryRef == NULL) || (pEvent == NULL))
        return(TELEMETRY_ERROR_UNKNOWN);

    // check for full
    if (pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_FULL)
    {
        // if we're a "fill and then stop" buffer, don't do anything
        if (pTelemetryRef->eBufferType == TELEMETRY_BUFFERTYPE_FILLANDSTOP)
        {
            return(TELEMETRY_ERROR_BUFFERFULL);
        }
        // if we're a circular overwrite butter and we're full,
        //  decrement the tail pointer to make room for a new entry
        else
        {
            if (pTelemetryRef->uEventTail == 0)
                pTelemetryRef->uEventTail = pTelemetryRef->uEventBufSize;
            pTelemetryRef->uEventTail--;
        }
    }

    // check for non-empty
    if (pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_EMPTY)
    {
        pTelemetryRef->uEventTail = 0;
        pTelemetryRef->uEventHead = 0;
        pTelemetryRef->uEventState &= (~TELEMETRY_EVENTBUFFERSTATE_EMPTY);
        memcpy(&(pTelemetryRef->Events[pTelemetryRef->uEventHead]), pEvent, sizeof(*pEvent));
    }
    // if not empty, do a normal buffer insertion
    else
    {
        // decrement the head pointer
        if (pTelemetryRef->uEventHead == 0)
            pTelemetryRef->uEventHead = pTelemetryRef->uEventBufSize;
        pTelemetryRef->uEventHead--;

        // copy the event
        memcpy(&(pTelemetryRef->Events[pTelemetryRef->uEventHead]), pEvent, sizeof(*pEvent));
    }

    // we have new data so we will eventually send the client a FULLSEND event
    pTelemetryRef->bFullSendPending = TRUE;

    // check for full and take action if necessary
    if (((pTelemetryRef->uEventTail+1) % pTelemetryRef->uEventBufSize) == pTelemetryRef->uEventHead)
    {
        // set the state to FULL and call the callback, if it exists
        pTelemetryRef->uEventState |= TELEMETRY_EVENTBUFFERSTATE_FULL;
        _TelemetryApiTriggerCallback(pTelemetryRef, TELEMETRY_CBTYPE_BUFFERFULL);
    }

    // success
    return(0);
}

/**
  \brief Push an entry onto the back of the buffer (where the newest entries live), if possible.
         Nothing is added to a full "fill and stop" buffer; a full circular buffer drops its oldest
         entry.
  \param pTelemetryRef  Module state.
  \param pEvent         Event to push.
  \return               0=success, TELEMETRY_ERROR_UNKNOWN or TELEMETRY_ERROR_BUFFERFULL.
*/
// 0x83A6C0B0
int TelemetryApiPushBack(TelemetryApiRefT *pTelemetryRef, const TelemetryApiEventT *pEvent)
{
    // this is an externally-exposed function, so check for errors
    if ((pTelemetryRef == NULL) || (pEvent == NULL))
        return(TELEMETRY_ERROR_UNKNOWN);

    // check for full
    if (pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_FULL)
    {
        // if we're a "fill and then stop" buffer, don't do anything
        if (pTelemetryRef->eBufferType == TELEMETRY_BUFFERTYPE_FILLANDSTOP)
        {
            return(TELEMETRY_ERROR_BUFFERFULL);
        }
        // if we're a circular overwrite butter and we're full,
        //  increment the head pointer to make room for a new entry
        else
        {
            pTelemetryRef->uEventHead++;
            if (pTelemetryRef->uEventHead == pTelemetryRef->uEventBufSize)
                pTelemetryRef->uEventHead = 0;
        }
    }

    // check for non-empty
    if (pTelemetryRef->uEventState & TELEMETRY_EVENTBUFFERSTATE_EMPTY)
    {
        pTelemetryRef->uEventTail = 0;
        pTelemetryRef->uEventHead = 0;
        pTelemetryRef->uEventState &= (~TELEMETRY_EVENTBUFFERSTATE_EMPTY);
        memcpy(&(pTelemetryRef->Events[pTelemetryRef->uEventTail]), pEvent, sizeof(*pEvent));
    }
    // if not empty, do a normal buffer insertion
    else
    {
        // increment the tail pointer
        pTelemetryRef->uEventTail++;
        if (pTelemetryRef->uEventTail == pTelemetryRef->uEventBufSize)
            pTelemetryRef->uEventTail = 0;

        // copy the event
        memcpy(&(pTelemetryRef->Events[pTelemetryRef->uEventTail]), pEvent, sizeof(*pEvent));
    }

    // we have new data so we will eventually send the client a FULLSEND event
    pTelemetryRef->bFullSendPending = TRUE;

    // check for full and take action if necessary
    if (((pTelemetryRef->uEventTail+1) % pTelemetryRef->uEventBufSize) == pTelemetryRef->uEventHead)
    {
        // set the state to FULL and call the callback, if it exists
        pTelemetryRef->uEventState |= TELEMETRY_EVENTBUFFERSTATE_FULL;
        _TelemetryApiTriggerCallback(pTelemetryRef, TELEMETRY_CBTYPE_BUFFERFULL);
    }

    // success
    return(0);
}

/**
  \brief Store the telemetry events in a snapshot buffer: a TelemetryApiSnapshotHeaderT (buffer
         length, checksum and number of the events) followed by the events. Pass NULL as the
         destination buffer to get the required size.
  \param pTelemetryRef  Module state.
  \param pDestBuf       Buffer to save to (or NULL for size).
  \param uDestSize      Size of the buffer to save to.
  \return               Number of bytes saved, 0 if nothing saved (or error).
*/
// 0x83A6C290
unsigned int TelemetryApiSnapshotSave(TelemetryApiRefT *pTelemetryRef, void *pDestBuf, unsigned int uDestSize)
{
    unsigned int uBufferSaveSize, uNumEvents, uAmtToCopy;
    TelemetryApiSnapshotHeaderT *pHeader;
    TelemetryApiEventT *pEvents;

    // check for error
    if (pTelemetryRef == NULL)
    {
        return(0);
    }

    // calculate the size of the buffer needed
    uNumEvents      = _TelemetryApiNumEvents(pTelemetryRef);
    uBufferSaveSize = sizeof(TelemetryApiSnapshotHeaderT) + (sizeof(TelemetryApiEventT) * uNumEvents);
    if (uNumEvents == 0)
    {
        // no events to save
        return(0);
    }
    else if (pDestBuf == NULL)
    {
        // simply return the size required
        return(uBufferSaveSize);
    }
    else if (uDestSize < uBufferSaveSize)
    {
        // the buffer isn't big enough - return nothing
        return(0);
    }

    // determine where to put the events
    pHeader = (TelemetryApiSnapshotHeaderT *)pDestBuf;
    pEvents = (TelemetryApiEventT *)(pHeader+1);

    // save the events
    if (pTelemetryRef->uEventHead <= pTelemetryRef->uEventTail)
    {
        uAmtToCopy = (pTelemetryRef->uEventTail - pTelemetryRef->uEventHead + 1);
        memcpy(pEvents, &(pTelemetryRef->Events[pTelemetryRef->uEventHead]), uAmtToCopy * sizeof(TelemetryApiEventT));
    }
    else
    {
        TelemetryApiEventT *pEventsPtr = pEvents;
        uAmtToCopy = (pTelemetryRef->uEventBufSize - pTelemetryRef->uEventHead);
        memcpy(pEventsPtr, &(pTelemetryRef->Events[pTelemetryRef->uEventHead]), uAmtToCopy * sizeof(TelemetryApiEventT));
        pEventsPtr += uAmtToCopy;
        uAmtToCopy = (pTelemetryRef->uEventTail) + 1;
        memcpy(pEventsPtr, &(pTelemetryRef->Events[0]), uAmtToCopy * sizeof(TelemetryApiEventT));
    }

    // calculate the header data and store it
    pHeader->uBufferSize = uBufferSaveSize;
    pHeader->uNumEvents  = uNumEvents;
    pHeader->uEventsChecksum = _TelemetryApiChecksum((void *)pEvents, uNumEvents * sizeof(TelemetryApiEventT));

    // return the size of the buffer we saved
    return(uBufferSaveSize);
}

/**
  \brief Determine the number of events contained in a previously saved buffer.
  \param pSourceBuf   Buffer to load from.
  \param uSourceSize  Size of the buffer to load from.
  \return             Number of entries in the buffer.
*/
// 0x83A6C520
unsigned int TelemetryApiSnapshotSize(const void *pSourceBuf, unsigned int uSourceSize)
{
    const TelemetryApiSnapshotHeaderT *pHeader;
    unsigned int uHeaderMemSize, uEventMemSize;

    if (pSourceBuf == NULL)
    {
        return(0);
    }

    // calculate the convenience pointers
    pHeader = (const TelemetryApiSnapshotHeaderT *)pSourceBuf;

    // make sure the events haven't grown or shrunk
    uEventMemSize  = pHeader->uNumEvents * sizeof(TelemetryApiEventT);
    uHeaderMemSize = sizeof(TelemetryApiSnapshotHeaderT);
    if ((uHeaderMemSize + uEventMemSize != pHeader->uBufferSize) || (pHeader->uBufferSize > uSourceSize))
    {
        NetPrintfCode("TelemetryApi: Snapshot data is incorrect size - incoming [%u] expected [%u] source [%u] - cannot parse.\n", pHeader->uBufferSize, uEventMemSize, uSourceSize);
        return(0);
    }

    return(pHeader->uNumEvents);
}

/**
  \brief Load events from a snapshot buffer into the module, replacing the events in the buffer
         (only the oldest ones if the snapshot holds more than the buffer).
  \param pTelemetryRef  Module state.
  \param pSourceBuf     Buffer to load from.
  \param uSourceSize    Size of the buffer to load from.
  \return               Number of entries imported.
*/
// 0x83A6C5F0
unsigned int TelemetryApiSnapshotLoad(TelemetryApiRefT *pTelemetryRef, const void *pSourceBuf, unsigned int uSourceSize)
{
    const TelemetryApiSnapshotHeaderT *pHeader;
    const TelemetryApiEventT *pEvents;
    unsigned int uHeaderMemSize, uEventMemSize, uEventChecksum, uNumEventsToCopy;

    if ((pTelemetryRef == NULL) || (pSourceBuf == NULL))
    {
        return(0);
    }

    // calculate the convenience pointers
    pHeader = (const TelemetryApiSnapshotHeaderT *)pSourceBuf;
    pEvents = (TelemetryApiEventT *)(pHeader+1);

    // make sure the events haven't grown or shrunk
    uEventMemSize  = pHeader->uNumEvents * sizeof(TelemetryApiEventT);
    uHeaderMemSize = sizeof(TelemetryApiSnapshotHeaderT);
    if ((uHeaderMemSize + uEventMemSize != pHeader->uBufferSize) || (pHeader->uBufferSize > uSourceSize))
    {
        NetPrintfCode("TelemetryApi: Snapshot data is incorrect size - incoming [%u] expected [%u] source [%u] - cannot parse.\n", pHeader->uBufferSize, uEventMemSize, uSourceSize);
        return(0);
    }

    // suck the current events into the buffer
    // first check to make sure the checksum is OK
    uEventChecksum = _TelemetryApiChecksum(pEvents, uEventMemSize);
    if (pHeader->uEventsChecksum != uEventChecksum)
    {
        NetPrintfCode("TelemetryApi: Snapshot data checksum does not match - incoming [0x%08X] expected [0x%08X] - cannot parse.\n",
            uEventChecksum, pHeader->uEventsChecksum);
        return(0);
    }

    // determine how many events to copy in (we might have too many!)
    uNumEventsToCopy = pHeader->uNumEvents;
    if (uNumEventsToCopy > pTelemetryRef->uEventBufSize)
    {
        NetPrintfCode("TelemetryApi: Incoming snapshot buffer [%u] is larger than the destination buffer [%u] - taking the oldest entries.\n",
            pHeader->uNumEvents, pTelemetryRef->uEventBufSize);
        uNumEventsToCopy = pTelemetryRef->uEventBufSize;
    }

    // and copy the new stuff in
    if (uNumEventsToCopy > 0)
    {
        // wipe out any entries in the current buffer
        _TelemetryApiClearEvents(pTelemetryRef);
        memcpy(pTelemetryRef->Events, pEvents, uNumEventsToCopy * sizeof(TelemetryApiEventT));
        pTelemetryRef->uEventHead = 0;
        pTelemetryRef->uEventTail = uNumEventsToCopy - 1;

        // we're not empty - remove the flag
        pTelemetryRef->uEventState &= (~TELEMETRY_EVENTBUFFERSTATE_EMPTY);

        // we have new data so we will eventually send the client a FULLSEND event
        pTelemetryRef->bFullSendPending = TRUE;

        // check for full and call the callback if necessary
        if (uNumEventsToCopy == pTelemetryRef->uEventBufSize)
        {
            pTelemetryRef->uEventState |= TELEMETRY_EVENTBUFFERSTATE_FULL;
            _TelemetryApiTriggerCallback(pTelemetryRef, TELEMETRY_CBTYPE_BUFFERFULL);
        }
    }

    return(uNumEventsToCopy);
}

/**
  \brief Copy an arbitrary-length string into an event string buffer
         (TELEMETRY_EVENTSTRINGSIZE_DEFAULT long), leaving out any characters which won't display
         in the telemetry log.
  \param pDest    Where to copy.
  \param pSource  Where to copy from (NULL terminated).
  \return         pDest, so this can be used inline with TelemetryApiEvent().
*/
// 0x83A6C888
char *TelemetryApiEventStringFormat(char *pDest, const char *pSource)
{
    char *pDestPtr = pDest;
    unsigned int uNumCharsCopied = 0;

    // walk through the source until we hit a NULL or we run out of space
    // copying valid characters along the way
    while (*pSource != '\0')
    {
        if (TELEMETRY_EVENTSTRINGCHAR_VALID(*pSource))
        {
            *pDestPtr++ = *pSource;
            uNumCharsCopied++;
            if (uNumCharsCopied == (TELEMETRY_EVENTSTRINGSIZE_DEFAULT-1))
            {
                // we've copied enough - quit now
                break;
            }
        }
        pSource++;
    }

    // don't forget to null terminate
    *pDestPtr = '\0';
    return(pDest);
}

/**
  \brief Return a pointer to the rightmost TELEMETRY_EVENTSTRINGSIZE_DEFAULT-1 characters of a
         string, or the string itself if it is shorter.
  \param pString  String to use.
  \return         Pointer to the rightmost characters of the string, or the string itself.
*/
// 0x83A6CA28
const char *TelemetryApiStringRight(const char *pString)
{
    unsigned int uLength;

    // check for null
    if (pString == NULL)
        return(NULL);

    // see if we need to do anything (leave room for a terminator)
    uLength = (unsigned int)strlen(pString);
    if (uLength < (TELEMETRY_EVENTSTRINGSIZE_DEFAULT-1))
        return(pString); // string fits without adjustment

    // otherwise, return a pointer to a shorter string
    return(pString + uLength - TELEMETRY_EVENTSTRINGSIZE_DEFAULT + 1);
}

/**
  \brief Start a transaction for transferring large data streams to the telemetry server.
  \param pTelemetryRef  Module state.
  \param pCallback      Callback function to notify with the transaction id.
  \param pUserData      Data that will be returned in the call to the callback.
  \return               TC_INV_PARAM if pTelemetryRef is NULL, TC_BUSY if another begin
                        transaction is in progress, TC_MISSING_PARAM if Authent has not been
                        called, TC_NOT_CONNECTED if not connected to the host, TC_OKAY if
                        succeeded.
*/
// 0x83A6CAA8
int TelemetryApiBeginTransaction(TelemetryApiRefT *pTelemetryRef, TelemetryApiBeginTransactionCBT *pCallback, void *pUserData)
{
    if (pTelemetryRef == NULL)
    {
        return(TC_INV_PARAM);
    }

    if (pTelemetryRef->bTransactionBegPending)
    {
        return(TC_BUSY);
    }

    if (strlen(pTelemetryRef->strAuth) == 0)
    {
        NetPrintfCode("TelemetryApi: Auth string not set, try calling TelemetryApiAuthent\n");
        return(TC_MISSING_PARAM);
    }

    if ((!pTelemetryRef->bCanConnect) || (pTelemetryRef->pAries == NULL))
    {
        return(TC_NOT_CONNECTED);
    }

    // make sure we only have 1 outstanding &beg request at a time
    pTelemetryRef->bTransactionBegPending = TRUE;

    // store the user data and callback pointer
    pTelemetryRef->pTransactionBegCB = pCallback;
    pTelemetryRef->pTransactionBegUserData = pUserData;

    // format the &beg request data
    pTelemetryRef->pTagString[0] = '\0';

    // send the data to the server with reconnect/auth logic
    _TelemetryApiSendData(pTelemetryRef, '&beg');

    return(TC_OKAY);
}

/**
  \brief Send data for a transaction that has been started using TelemetryApiBeginTransaction.
  \param pTelemetryRef   Module state.
  \param iTransactionId  The transaction id returned from BeginTransaction.
  \param strData         Data to send.
  \param iDataLength     Amount of data to send (7168 bytes at most are sent).
  \return                Number of bytes sent; 0 if failed (TC_NOT_CONNECTED if not connected).
*/
// 0x83A6CBB0
int TelemetryApiSendTransactionData(TelemetryApiRefT *pTelemetryRef, int iTransactionId, const char *strData, int iDataLength)
{
    int iSendLength;

    NetPrintfCode("TelemetryApi: start TelemetryApiSendTransactionData\n");

    if (pTelemetryRef == NULL)
    {
        return(0);
    }

    if ((!pTelemetryRef->bCanConnect) || (pTelemetryRef->pAries == NULL))
    {
        return(TC_NOT_CONNECTED);
    }

    // determine how much data we will send - 7k max
    iSendLength = (iDataLength > 7168) ? 7168 : iDataLength;

    // send the request
    if (0 == ProtoAriesSend(pTelemetryRef->pAries, '&dat', iTransactionId, strData, iSendLength))
    {
        return(iSendLength);
    }

    return(0);
}

/**
  \brief Cancel the telemetry transaction (an '&end' request with DISCARD set).
  \param pTelemetryRef   Module state.
  \param iTransactionId  The transaction id returned from BeginTransaction.
  \return                TC_INV_PARAM if pTelemetryRef is NULL, TC_NOT_CONNECTED if not connected
                         to the host, TC_OKAY if succeeded.
*/
// 0x83A6CCA0
int TelemetryApiCancelTransaction(TelemetryApiRefT *pTelemetryRef, int iTransactionId)
{
    if (pTelemetryRef == NULL)
    {
        return(TC_INV_PARAM);
    }

    if ((!pTelemetryRef->bCanConnect) || (pTelemetryRef->pAries == NULL))
    {
        return(TC_NOT_CONNECTED);
    }

    // use the string buffer now as a tagfield
    pTelemetryRef->pTagString[0] = '\0';
    TagFieldSetNumber(pTelemetryRef->pTagString, pTelemetryRef->uTagStringSize, "IDENT", iTransactionId);
    TagFieldSetNumber(pTelemetryRef->pTagString, pTelemetryRef->uTagStringSize, "DISCARD", 1);

    // send the request
    ProtoAriesSend(pTelemetryRef->pAries, '&end', 0, pTelemetryRef->pTagString, -1);
    return(TC_OKAY);
}

/**
  \brief Finish the telemetry transaction.
  \param pTelemetryRef   Module state.
  \param iTransactionId  The transaction id returned from BeginTransaction.
  \return                TC_INV_PARAM if pTelemetryRef is NULL, TC_NOT_CONNECTED if not connected
                         to the host, TC_OKAY if succeeded.
*/
// 0x83A6CD88
int TelemetryApiEndTransaction(TelemetryApiRefT *pTelemetryRef, int iTransactionId)
{
    if (pTelemetryRef == NULL)
    {
        return(TC_INV_PARAM);
    }

    if ((!pTelemetryRef->bCanConnect) || (pTelemetryRef->pAries == NULL))
    {
        return(TC_NOT_CONNECTED);
    }

    // use the string buffer now as a tagfield
    pTelemetryRef->pTagString[0] = '\0';
    TagFieldSetNumber(pTelemetryRef->pTagString, pTelemetryRef->uTagStringSize, "IDENT", iTransactionId);

    // send the request
    ProtoAriesSend(pTelemetryRef->pAries, '&end', 0, pTelemetryRef->pTagString, -1);
    return(TC_OKAY);
}
