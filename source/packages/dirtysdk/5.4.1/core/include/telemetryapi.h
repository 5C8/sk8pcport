// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock TelemetryApi (C linkage): buffers telemetry events (module id, group id, timestamp and a
/// short event string), filters them and sends them to the telemetry server over ProtoAries; also
/// event buffer snapshots and server transactions.

#ifndef TELEMETRYAPI_H
#define TELEMETRYAPI_H

#if defined _MSC_VER
    #pragma once
#endif

/*** Defines **********************************************************************************/

//! size of an event string, including the NULL terminator
#define TELEMETRY_EVENTSTRINGSIZE_DEFAULT     (16)

// errors (TelemetryApiPushFront/TelemetryApiPushBack)
#define TELEMETRY_ERROR_UNKNOWN               (-1)    //!< unknown error
#define TELEMETRY_ERROR_BUFFERFULL            (-2)    //!< an entry was dropped b/c of full buffer

/*** Type Definitions *************************************************************************/

/// Opaque module state (private to telemetryapi.c).
typedef struct TelemetryApiRefT TelemetryApiRefT;

/// One buffered telemetry event (28 bytes).
typedef struct TelemetryApiEventT
{
    unsigned int uModuleID;
    unsigned int uGroupID;
    int iTimestamp;
    char strEvent[16];
} TelemetryApiEventT;

/// Event buffer behavior when it is full.
typedef enum TelemetryApiBufferTypeE
{
    TELEMETRY_BUFFERTYPE_FILLANDSTOP = 0,
    TELEMETRY_BUFFERTYPE_CIRCULAROVERWRITE
} TelemetryApiBufferTypeE;

/// Callback slots of TelemetryApiSetCallback.
typedef enum TelemetryApiCBTypeE
{
    TELEMETRY_CBTYPE_BUFFERFULL = 0,
    TELEMETRY_CBTYPE_BUFFEREMPTY,
    TELEMETRY_CBTYPE_FULLSENDCOMPLETE,
    TELEMETRY_CBTYPE_TOTAL
} TelemetryApiCBTypeE;

/// Buffer event callback.
typedef void (TelemetryApiCallbackT)(TelemetryApiRefT *pRef, void *pUserData);

/// Transaction start callback: receives the id of the new transaction.
typedef void (TelemetryApiBeginTransactionCBT)(TelemetryApiRefT *pRef, void *pUserData, int iTransactionId);

/*** Functions ********************************************************************************/

#ifdef __cplusplus
extern "C" {
#endif

TelemetryApiRefT *TelemetryApiCreate(unsigned int uNumEvents, TelemetryApiBufferTypeE eBufferType);

void TelemetryApiDestroy(TelemetryApiRefT *pTelemetryRef);

void TelemetryApiDisconnect(TelemetryApiRefT *pTelemetryRef);

int TelemetryApiAuthent(TelemetryApiRefT *pTelemetryRef, const char *pAuth);

void TelemetryApiUpdate(TelemetryApiRefT *pTelemetryRef);

void TelemetryApiEventPrint(TelemetryApiEventT *pEvent, unsigned int uEventNum);

void TelemetryApiEventsPrint(TelemetryApiRefT *pTelemetryRef);

void TelemetryApiFiltersPrint(TelemetryApiRefT *pTelemetryRef);

void TelemetryApiSetCallback(TelemetryApiRefT *pTelemetryRef, TelemetryApiCBTypeE eType, TelemetryApiCallbackT *pCallback, void *pUserData);

int TelemetryApiConnect(TelemetryApiRefT *pTelemetryRef);

int TelemetryApiStatus(TelemetryApiRefT *pTelemetryRef, int iSelect, void *pBuf, int iBufSize);

int TelemetryApiControl(TelemetryApiRefT *pTelemetryRef, int iKind, int iValue, void *pValue);

void TelemetryApiFilter(TelemetryApiRefT *pTelemetryRef, const char *pFilterRule);

void TelemetryApiEvent(TelemetryApiRefT *pTelemetryRef, unsigned int uModuleID, unsigned int uGroupID, const char *pEvent);

TelemetryApiEventT *TelemetryApiPopFront(TelemetryApiRefT *pTelemetryRef, TelemetryApiEventT *pEvent);

TelemetryApiEventT *TelemetryApiPopBack(TelemetryApiRefT *pTelemetryRef, TelemetryApiEventT *pEvent);

int TelemetryApiPushFront(TelemetryApiRefT *pTelemetryRef, const TelemetryApiEventT *pEvent);

int TelemetryApiPushBack(TelemetryApiRefT *pTelemetryRef, const TelemetryApiEventT *pEvent);

unsigned int TelemetryApiSnapshotSave(TelemetryApiRefT *pTelemetryRef, void *pDestBuf, unsigned int uDestSize);

unsigned int TelemetryApiSnapshotSize(const void *pSourceBuf, unsigned int uSourceSize);

unsigned int TelemetryApiSnapshotLoad(TelemetryApiRefT *pTelemetryRef, const void *pSourceBuf, unsigned int uSourceSize);

char *TelemetryApiEventStringFormat(char *pDest, const char *pSource);

const char *TelemetryApiStringRight(const char *pString);

int TelemetryApiBeginTransaction(TelemetryApiRefT *pTelemetryRef, TelemetryApiBeginTransactionCBT *pCallback, void *pUserData);

int TelemetryApiSendTransactionData(TelemetryApiRefT *pTelemetryRef, int iTransactionId, const char *strData, int iDataLength);

int TelemetryApiCancelTransaction(TelemetryApiRefT *pTelemetryRef, int iTransactionId);

int TelemetryApiEndTransaction(TelemetryApiRefT *pTelemetryRef, int iTransactionId);

#ifdef __cplusplus
}
#endif

#endif // TELEMETRYAPI_H
