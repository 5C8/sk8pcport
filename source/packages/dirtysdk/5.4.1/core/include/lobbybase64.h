// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock LobbyBase64 (C linkage): Base64 encoding and decoding of binary data to and from text.

#ifndef LOBBYBASE64_H
#define LOBBYBASE64_H

#if defined _MSC_VER
    #pragma once
#endif

/// The Base64 alphabet LobbyBase64Encode indexes. Internal linkage in C as well as C++ (static; the PDB has it as
/// a local symbol of lobbybase64.c, and PlasmaSDK's transaction.cpp has its own copy): every source file including
/// this header has its own copy.
static const char _LobbyBase64_strEncode[65] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

#ifdef __cplusplus
extern "C" {
#endif

void LobbyBase64Encode(int iInputLen, const char *pInput, char *pOutput);

int LobbyBase64Decode(int iInputLen, const char *pInput, char *pOutput);

#ifdef __cplusplus
}
#endif

#endif // LOBBYBASE64_H
