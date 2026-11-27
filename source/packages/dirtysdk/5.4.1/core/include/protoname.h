// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock ProtoName (C linkage): DNS name lookup, asynchronous (returns a HostentT to poll) or
/// synchronous (blocks until the address is resolved or the timeout expires).

#ifndef PROTONAME_H
#define PROTONAME_H

#if defined _MSC_VER
    #pragma once
#endif

/// Host name lookup record (defined with the socket layer, dirtynet).
typedef struct HostentT HostentT;

#ifdef __cplusplus
extern "C" {
#endif

HostentT *ProtoNameAsync(const char *pName, int iTimeout);

unsigned int ProtoNameSync(const char *pName, int iTimeout);

#ifdef __cplusplus
}
#endif

#endif // PROTONAME_H
