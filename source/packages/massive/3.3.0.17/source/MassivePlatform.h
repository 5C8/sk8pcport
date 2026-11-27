// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 platform layer: default file paths, the memory hooks every library class allocates through, and
/// the C file and string helpers of the platform implementation.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (declarations, names
/// and the file name are reconstructions).

#ifndef MASSIVEPLATFORM_H
#define MASSIVEPLATFORM_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stdio.h>

// Default paths of the client's output files. Defined in the header in an unnamed namespace: every C++ object of
// mac3.lib has its own copy of the four pointers (?DEFAULT_LOG_NAME@?A0x...@@3PBDB, in this order), whether it uses
// them or not, so every library source includes this header.
namespace {
const char *DEFAULT_LOG_NAME = "game:\\AdClientLog.txt";
const char *DEFAULT_CSV_NAME = "game:\\AdClient.csv";
const char *DEFAULT_SAVE_PATH = "game:\\";
const char *DEFAULT_MEMORY_LOG_NAME = "game:\\AdClientMemoryUsage.csv";
}

namespace MassiveAdClient3 {

// Allocation hooks (defined in MassivePlatform.cpp; CMassiveClientCore::SetCustomMemoryFunctions replaces them).
// The operator new/delete of every library class call through these.
extern void *(*InternalMalloc)(unsigned int size);
extern void (*InternalFree)(void *pMemory);

class CMassiveList;

} // namespace MassiveAdClient3

// Platform helpers with C names (MassivePlatformX360.cpp). The file functions do nothing on a NULL file and
// otherwise forward to the C runtime.
extern "C" {

// Compares two strings without case: 0 if equal, (unsigned) -1 for a NULL string, -2 for different lengths, else
// strncmp of the lowered copies. Unsigned: every caller tests the result with cmplwi.
unsigned int CompareStrings(const char *szString1, const char *szString2);

FILE *MassiveFileOpen(const char *szFileName, const char *szMode);

int MassiveFileClose(FILE *pFile);

int MassiveFileFlush(FILE *pFile);

unsigned int MassiveFileWrite(const void *pBuffer, unsigned int uSize, unsigned int uCount, FILE *pFile);

int MassiveFilePrintf(FILE *pFile, const char *szFormat, ...);

unsigned int MassiveFileRead(void *pBuffer, unsigned int uSize, unsigned int uCount, FILE *pFile);

// Hands the server ports of a locate service response (a list of CPortIndexPair) to CNetworkManager, then deletes
// the pairs and the list (MassiveDNSX360Secure.cpp).
void MassiveSetServerPorts(MassiveAdClient3::CMassiveList *pPorts);

// The DNS thread (CNetworkManager::ResolveAddresses starts it with the locate service's address list): on the Xbox 360
// the server address comes from the title's LSP servers, not from the list, which it only deletes. Returns 0
// (MassiveDNSX360Secure.cpp).
int MassiveDNS(void *pAddresses);

// Formats an IPv4 address (af is not checked) as dotted decimal into szDst; NULL if pSrc or szDst is NULL or iSize is
// less than 16, else szDst (MassiveDNSX360Secure.cpp).
const char *MassiveInet_ntop(int af, const void *pSrc, char *szDst, int iSize);

// Releases what the DNS lookup holds: nothing on the Xbox 360 (MassiveDNSX360Secure.cpp).
void MassiveDNSCleanUp();

// Byte order of floats and 64-bit values in the request protocol (network order is big-endian, as the Xbox 360:
// identities). Used by CRequestObject's Read/Write functions (MassivePlatform.cpp).
float htonf(float fValue);

float ntohf(float fValue);

unsigned __int64 htonll(unsigned __int64 uValue);

unsigned __int64 ntohll(unsigned __int64 uValue);

// MD5 of uLength bytes as 32 lowercase hex digits, in a static buffer the next call overwrites (MassiveMD5.cpp).
char *CalculateMD5Hash(const char *pData, unsigned int uLength);

// Fills szToken (33 bytes) with a random 128-bit hex string from the Mersenne Twister seeded by the client and
// server times; returns szToken (MassivePRNG.cpp).
char *MassivePRNG(char *szToken);

} // extern "C"

// HMAC-SHA1 of iLength bytes of pData keyed with iKeyLength bytes of pKey: the 20-byte digest in a buffer allocated
// with InternalMalloc, which the caller frees; NULL if the allocation fails (MassiveSHA1.cpp). A C++ name, unlike the
// helpers above.
const void *CalculateSHA1HMac(unsigned char *pData, int iLength, unsigned char *pKey, int iKeyLength);

#endif // MASSIVEPLATFORM_H
