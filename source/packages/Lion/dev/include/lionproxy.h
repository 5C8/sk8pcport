// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LIONPROXY: keys that stand for pointers (a key table).
/// The Lion library shipped without debug information: this header was rebuilt from the binary
/// (mangled names of the functions; data members only where the code shows them).

#ifndef LIONPROXY_H
#define LIONPROXY_H

#if defined _MSC_VER
    #pragma once
#endif


/// Free functions mapping pointers to keys and back.
namespace LIONPROXY
{

void AppInit();

void AppDeInit();

unsigned int KeyCreate(void *);

void KeyDelete(unsigned int);

void KeySet(unsigned int, void *);

unsigned int KeyFind(void *);

void *KeyGetValue(unsigned int);

} // namespace LIONPROXY

#endif // LIONPROXY_H
